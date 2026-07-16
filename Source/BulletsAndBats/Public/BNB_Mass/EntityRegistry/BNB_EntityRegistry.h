// BNB Mass Entity — Entity Registry Subsystem

#pragma once

#include "CoreMinimal.h"
#include "MassSubsystemBase.h"
#include "MassEntityHandle.h"
#include "BNB_Mass/EntityRegistry/BNB_EntityMetaData.h"
#include "BNB_Mass/EntityRegistry/BNB_CombatTrackingTypes.h"
#include "BNB_EntityRegistry.generated.h"

/**
 * FBNB_RegistryTag
 *
 * 标记一个实体将会被 UBNB_EntityRegistrySubsystem 追踪。
 * 当带有此 Tag 的实体被创建或销毁时，ObserverProcessor 会通知 Registry。
 */
USTRUCT()
struct FBNB_RegistryTag : public FMassTag
{
	GENERATED_BODY()
};

/**
 * UBNB_EntityRegistrySubsystem
 *
 * 业务逻辑层的实体生命周期管理和事件分发系统。
 *
 * 职责：
 * - 维护已注册实体的 TMap（EntityHandle → MetaData）
 * - 处理离 GameThread 的 Mass 事件（通过线程安全队列）
 * - 按 MetaTypeTag 查询实体
 * - 广播创建/销毁委托
 * - 不依赖 SpawnerSubsystem（只依赖 Mass 底层）
 */
UCLASS()
class BULLETSANDBATS_API UBNB_EntityRegistrySubsystem : public UMassTickableSubsystemBase
{
	GENERATED_BODY()

public:
	UBNB_EntityRegistrySubsystem();

	//~Begin UWorldSubsystem interface
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~End UWorldSubsystem interface

	//~Begin UTickableWorldSubsystem interface
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	//~End UTickableWorldSubsystem interface

	/** 事件分发的上下文，包含实体引用及其元数据 */
	struct FEntityContext
	{
		FMassEntityHandle Entity;
		FBNB_CS_MetaData MetaData;
	};

	/** 实体创建/销毁事件委托 */
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnEntityContextEvent, const TArray<FEntityContext>& /*EntityContexts*/);

	// ── 单例访问 ───────────────────────────────────────
	static UBNB_EntityRegistrySubsystem* Get(TNotNull<const UWorld*> World);
	static UBNB_EntityRegistrySubsystem& GetChecked(TNotNull<const UWorld*> World);

	// ── 委托订阅/退订 ──────────────────────────────────
	FDelegateHandle SubscribeToEntitiesCreated(FOnEntityContextEvent::FDelegate&& Delegate);
	bool UnsubscribeFromEntitiesCreated(FDelegateHandle DelegateHandle);

	FDelegateHandle SubscribeToEntitiesDestroyed(FOnEntityContextEvent::FDelegate&& Delegate);
	bool UnsubscribeFromEntitiesDestroyed(FDelegateHandle DelegateHandle);

	/**
	 * 按 MetaTypeTag 筛选已注册实体（精确匹配）
	 * @param MetaTypeTag 实体元类型标签
	 * @param OutEntities 输出数组（追加）
	 * @return 追加的实体数量
	 */
	int32 GetEntitiesByMetaType(const FGameplayTag MetaTypeTag, TArray<FMassEntityHandle>& OutEntities) const;

	/**
	 * 按 MetaTypeTag 筛选已注册实体（层级匹配）。
	 * 例如传入 MetaType.Enemy 也会返回 MetaType.Enemy.Runner。
	 * @param MetaTypeTag 父级标签
	 * @param OutEntities 输出数组（追加）
	 * @return 追加的实体数量
	 */
	int32 GetEntitiesByMetaTypeFamily(const FGameplayTag MetaTypeTag, TArray<FMassEntityHandle>& OutEntities) const;

	/**
	 * 直接注册实体（绕过 Observer Processor 的异步队列）
	 * 用于 Spawner 在 GameThread 上即时注册
	 */
	void RegisterEntityDirect(FMassEntityHandle Entity, FGameplayTag MetaTypeTag);

	/**
	 * 检查实体是否属于指定 MetaType（支持层级匹配）。
	 * 例如 MatchesTag(MetaType.Enemy) 对 "MetaType.Enemy.Melee" 也返回 true。
	 */
	bool IsEntityOfMetaType(FMassEntityHandle Entity, FGameplayTag MetaTypeTag) const;

	// ── Mass ObserverProcessor 回调 ────────────────────
	void MassOnEntitiesCreated(const TArray<FEntityContext>& Entities);
	void MassOnEntitiesDestroyed(const TArray<FEntityContext>& Entities);

protected:
	/** 处理离 GameThread 的 Mass 事件队列 */
	void HandleMassQueues();



	void NativeOnEntitiesCreated(const TArray<FEntityContext>& Entities);
	void NativeOnEntitiesDestroyed(const TArray<FEntityContext>& Entities);

	void GameOnEntityCreated(const FEntityContext& EntityContext);
	void GameOnEntityDestroyed(const FEntityContext& EntityContext);

private:
	// ── 已注册实体 ─────────────────────────────────────
	TMap<FMassEntityHandle, FBNB_CS_MetaData> RegisteredEntities;
	mutable FRWLock EntityLockRW;

	// ── 线程安全队列（Mass 线程 → GameThread）──────────
	TQueue<TArray<FEntityContext>, EQueueMode::Mpsc> CreateQueue;
	TQueue<TArray<FEntityContext>, EQueueMode::Mpsc> DestroyQueue;

	// ── 委托 ───────────────────────────────────────────
	FOnEntityContextEvent OnEntitiesCreated;
	FOnEntityContextEvent OnEntitiesDestroyed;

#pragma region DamagedEnemyTracking
	// ── 受伤追踪 ──────────────────────────────────────
public:
	/** 最大同时追踪的受伤敌人数量（FIFO 溢出） */
	static constexpr int32 MaxTrackedDamagedEnemies = 50;

	/** 受伤条目清理间隔（秒） */
	static constexpr float DamagedEnemyPruneInterval = 2.f;

	/**
	 * 记录一个 entity 受伤。
	 * 由 SkillEffectProcessor（GameThread）在伤害应用后调用。
	 * 同 entity 重复受伤只刷新时间戳。
	 */
	void TrackDamagedEnemy(FMassEntityHandle Entity);

	/** 供 UI 只读访问的受伤敌人列表 */
	const TArray<FBNB_DamagedEnemyEntry>& GetDamagedEnemies() const { return DamagedEnemies; }
protected:
	/** 清理失效的受伤条目（HP 已满 / Entity 已销毁） */
	void PruneDamagedEnemies();
private:
	// ── 受伤追踪 ───────────────────────────────────────
	TArray<FBNB_DamagedEnemyEntry> DamagedEnemies;
	float TimeSinceLastDamagedPrune = 0.f;
#pragma endregion
};
