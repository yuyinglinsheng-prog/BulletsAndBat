// BNB Mass Entity — Spawner Subsystem

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "MassEntityHandle.h"
#include "BNB_Mass/BNB_Mass_GameplayTags.h"
#include "BNB_SpawnerSubsystem.generated.h"

class ASurvivorPawn;
class UBNB_EntityCombatSubsystem;
class UBNB_EntityRegistrySubsystem;
class UBNB_RepresentationSubsystem;
class UBNB_WaveCompositionSubsystem;
class UCurveFloat;

// ═══════════════════════════════════════════════════════
// 碰撞事件
// ═══════════════════════════════════════════════════════

/** Entity ↔ Actor 碰撞委托 */
DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnEntityOverlap,
	const FMassEntityHandle& Entity,
	const FVector& OverlapPoint);

/** 玩家死亡委托（由 MarkPlayerDead 触发，GameThread 安全） */
DECLARE_MULTICAST_DELEGATE(FOnPlayerDied);

/**
 * 碰撞兴趣点 —— Actor 侧向 Mass Entity 空间哈希注册的查询点。
 *
 * 使用模式：
 *   1. Actor（如主角 Pawn）在 BeginPlay 时构造 FBNB_CollisionInterest
 *   2. 调用 SpawnerSubsystem->RegisterCollisionInterest() 注册
 *   3. UBNB_CollisionProcessor 每帧遍历所有兴趣点，对空间哈希做 QueryRadius
 *   4. 重叠发生时调用 OnOverlap 委托
 */
struct FBNB_CollisionInterest
{
	/** 每帧获取世界位置的函数（Actor 可能移动） */
	TFunction<FVector()> GetWorldPosition;

	/** 碰撞半径 */
	float Radius = 80.f;

	/** 重叠时触发的回调 */
	FOnEntityOverlap OnOverlap;

	/** 可选：冷却时间（秒），0 = 每帧都触发 */
	float CooldownSec = 0.f;

	/** 冷却剩余 */
	float CooldownRemaining = 0.f;

	/** 调试标签 */
	FName Tag;
};

/**
 * UBNB_SpawnerSubsystem
 *
 * 吸血鬼幸存者式刷怪系统 —— WorldSubsystem。
 *
 * 职责：
 * - 缓存玩家 ASurvivorPawn 的弱引用，提供位置查询
 * - 屏幕边缘位置计算（基于摄像机视口 + 玩家位置）
 * - 波次管理（数量递增、间隔递减）
 * - 生成/销毁 Mass Entity
 *
 * 与 UBNB_EntityRegistrySubsystem 协作：
 * - 通过 Registry 的 GetEntitiesByMetaType 查询存活敌人数量
 * - 通过 Registry 的委托监听实体销毁
 *
 * 通过 UBNB_RepresentationSubsystem 的分层注入函数配置实体能力。
 */
UCLASS()
class BULLETSANDBATS_API UBNB_SpawnerSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	//~Begin UWorldSubsystem interface
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	//~End UWorldSubsystem interface

	//~Begin FTickableGameObject interface
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	//~End FTickableGameObject interface

	virtual bool IsTickable() const override { return bSpawnerEnabled; }

	// ── 单例 ───────────────────────────────────────────
	static UBNB_SpawnerSubsystem* Get(TNotNull<const UWorld*> World);
	static UBNB_SpawnerSubsystem& GetChecked(TNotNull<const UWorld*> World);

	// ── 玩家引用 ───────────────────────────────────────
	/**
	 * 注册玩家 Pawn（由 GameMode 或 Pawn BeginPlay 调用）
	 * 使用弱引用，避免阻止 GC
	 */
	UFUNCTION(BlueprintCallable, Category = "BNB Spawner")
	void RegisterPlayerPawn(ASurvivorPawn* InPlayerPawn);

	/** 获取玩家当前位置，无效时返回 ZeroVector */
	FVector GetPlayerLocation() const;

	/** 获取玩家当前旋转，无效时返回 ZeroRotator */
	FRotator GetPlayerRotation() const;

	/** 获取真正的 PlayerPawn 引用（可能为 null） */
	ASurvivorPawn* GetPlayerPawn() const { return PlayerPawn.Get(); }

	/** 获取 Player Proxy Entity（所有战斗属性挂在此 Entity 上） */
	FMassEntityHandle GetPlayerEntity() const { return PlayerEntity; }

	/** 玩家是否已死亡（由 UBNB_DeathProcessor 设置） */
	bool IsPlayerDead() const { return bPlayerDead; }

	/** 标记玩家死亡（由 UBNB_DeathProcessor 调用）。防重入，首次调用时 Broadcast OnPlayerDied */
	void MarkPlayerDead();

	/** 玩家死亡事件。GameMode / Pawn / PlayerController 可绑定以响应死亡 */
	FOnPlayerDied OnPlayerDied;

	/** 获取下一个发射者标识（自增 int64，用于投射物归属） */
	int64 NextSourceSerial() { return ++CurrentSourceSerial; }

	// ── 投射物生成 ─────────────────────────────────────

	/**
	 * 立即生成一个投射物 Mass Entity。
	 * 由技能节点（或蓝图）调用。
	 *
	 * @param SpawnPosition  世界坐标
	 * @param Direction      飞行方向（已归一化）
	 * @param SkillID        技能 ID（对应 DT_SkillEffects）
	 * @param SourceSerial   发射者标识（调用 NextSourceSerial() 获取）
	 * @param Speed          飞行速度
	 * @param LifeSpan       存活时间（秒）
	 * @param bPierce        是否穿透
	 * @return 生成的 Entity Handle
	 */
	FMassEntityHandle SpawnProjectile(
		const FVector& SpawnPosition,
		const FVector& Direction,
		int32 SkillID,
		int64 SourceSerial,
		float Speed = 1500.f,
		float LifeSpan = 3.f,
		bool bPierce = false,
		float DamageScale = 1.f);

	// ── 碰撞兴趣点注册 ─────────────────────────────────
	/** 注册碰撞兴趣点（返回 Handle 用于注销） */
	int32 RegisterCollisionInterest(FBNB_CollisionInterest&& Interest);

	/** 注销碰撞兴趣点 */
	void UnregisterCollisionInterest(int32 Handle);

	/** 获取已注册的所有碰撞兴趣点（仅供 CollisionProcessor 读取） */
	TMap<int32, FBNB_CollisionInterest>& GetCollisionInterests()
	{
		return CollisionInterests;
	}

	// ── 生成控制 ───────────────────────────────────────
	UFUNCTION(BlueprintCallable, Category = "BNB Spawner")
	void StartSpawning();

	UFUNCTION(BlueprintCallable, Category = "BNB Spawner")
	void StopSpawning();

	// ── 波次参数 ───────────────────────────────────────
	/** 当前波次 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BNB Spawner")
	int32 CurrentWave = 0;

	/** 初始波次敌人数量 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BNB Spawner|Wave")
	int32 BaseEnemyCount = 20;

	/** 每波增加的敌人数量 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BNB Spawner|Wave")
	int32 EnemyCountIncrementPerWave = 10;

	/** 波次间隔（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BNB Spawner|Wave")
	float WaveIntervalSeconds = 5.0f;

	/** 最大同时存活敌人数量 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BNB Spawner")
	int32 MaxAliveEnemies = 500;

	/** 屏幕边缘外推距离（生成在屏幕之外多远） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BNB Spawner|Spacing")
	float ScreenEdgePadding = 500.0f;

	/** 离玩家超过此距离的实体将被销毁 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BNB Spawner|Spacing")
	float CullDistanceFromPlayer = 5000.0f;

	/** 每 Tick 最大生成数量（防止单帧 spike） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BNB Spawner|Spacing")
	int32 MaxSpawnsPerTick = 5;

protected:
	/** 屏幕边缘位置计算 */
	FVector CalculateSpawnLocation() const;

	/**
	 * 生成单个敌人。
	 * @param EnemyType 敌人子类型 Tag（如 MetaType.Enemy.Runner）
	 */
	FMassEntityHandle SpawnEnemy(FGameplayTag EnemyType = BNB_Mass_GameplayTags::MetaType_Enemy);

	/** 创建 Player Proxy Entity */
	void CreatePlayerEntity();

	/** 清理远离玩家的实体 */
	void CullDistantEntities();

	/** 进入下一波 */
	void AdvanceWave();

	// ── 难度曲线取值 ───────────────────────────────────

	/** 加载所有难度曲线（OnWorldBeginPlay 时调用） */
	void LoadDifficultyCurves();

	/** 从曲线或回退公式取难度值 */
	float GetDifficultyValue(UCurveFloat* Curve, float FallbackValue, float Wave) const;

	/** 各维度的当前波次难度值 */
	float GetEnemyCountMultiplier() const;
	float GetEnemyHPModifier() const;
	float GetEnemyAttackModifier() const;
	float GetEnemySpeedModifier() const;
	float GetSpawnRate() const;
	float GetXPModifier() const;
	float GetWaveInterval() const;

	/** 统计所有存活敌人（所有子类型合计） */
	int32 CountAllEnemies() const;

private:
	// ── 玩家引用 ───────────────────────────────────────
	TWeakObjectPtr<ASurvivorPawn> PlayerPawn;

	/** Player Proxy Entity — 所有战斗计算在此 Entity 上进行 */
	FMassEntityHandle PlayerEntity;

	/** 发射者标识计数器（自增 int64） */
	int64 CurrentSourceSerial = 0;

	// ── 状态 ───────────────────────────────────────────
	bool bSpawnerEnabled = false;
	bool bPlayerDead = false;
	float TimeToNextWave = 0.f;
	float TimeSinceLastCull = 0.f;
	float CullIntervalSec = 2.0f;

	// ── 依赖 Subsystem ─────────────────────────────────
	UPROPERTY(Transient)
	TObjectPtr<UBNB_EntityCombatSubsystem> EntityCombatSubsystem;

	UPROPERTY(Transient)
	TObjectPtr<UBNB_EntityRegistrySubsystem> EntityRegistry;

	UPROPERTY(Transient)
	TObjectPtr<UBNB_RepresentationSubsystem> RepresentationSubsystem;

	UPROPERTY(Transient)
	TObjectPtr<UBNB_WaveCompositionSubsystem> WaveCompositionSubsystem;

	// ── 难度曲线（可选）────────────────────────────────
	UPROPERTY(Transient)
	TObjectPtr<UCurveFloat> EnemyCountCurve;

	UPROPERTY(Transient)
	TObjectPtr<UCurveFloat> EnemyHPModifierCurve;

	UPROPERTY(Transient)
	TObjectPtr<UCurveFloat> EnemyAttackModifierCurve;

	UPROPERTY(Transient)
	TObjectPtr<UCurveFloat> EnemySpeedModifierCurve;

	UPROPERTY(Transient)
	TObjectPtr<UCurveFloat> SpawnRateCurve;

	UPROPERTY(Transient)
	TObjectPtr<UCurveFloat> XPModifierCurve;

	UPROPERTY(Transient)
	TObjectPtr<UCurveFloat> WaveIntervalCurve;

	// ── Controller 对象池 ──────────────────────────────
public:
	/** 获取 Controller 对象池（供 ActorManagement 使用） */
	class UBNB_AIControllerPool* GetAIControllerPool() const { return AIControllerPool; }

	// ── 碰撞兴趣点 ─────────────────────────────────────
	TMap<int32, FBNB_CollisionInterest> CollisionInterests;
	int32 NextInterestHandle = 1;

private:
	UPROPERTY(Transient)
	TObjectPtr<class UBNB_AIControllerPool> AIControllerPool;
};
