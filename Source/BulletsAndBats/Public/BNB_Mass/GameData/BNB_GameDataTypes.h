// BNB Mass Entity — GameData DataTable Row Types
// DT_EntityCombat: 战斗属性（HP / 攻击力 / 防御 / 经验 / 移动速度）
// DT_EntityVisual: 可视化 + 碰撞 + LOD（Mesh / Actor模板 / 碰撞半径 / 距离）

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Character.h"
#include "BNB_GameDataTypes.generated.h"

// ═══════════════════════════════════════════════════════
// DT_EntityCombat — 战斗属性
// ═══════════════════════════════════════════════════════

/**
 * DT_EntityCombat 的每一行。
 *
 * MetaTypeTag 列使用 FGameplayTag 类型（编辑器原生 Tag 浏览器下拉）。
 * RowName 用人类可读简写（如 "Enemy_Runner"），不承载语义。
 *
 * 子类型（如 MetaType.Enemy.Runner）只需填写差异字段，
 * 其余字段在 UBNB_EntityCombatSubsystem::Initialize() 时从父级行继承摊平。
 */
USTRUCT(BlueprintType)
struct BULLETSANDBATS_API FBNB_EntityCombatRow : public FTableRowBase
{
	GENERATED_BODY()

	/** 对应的 GameplayTag（如 MetaType.Enemy、MetaType.Enemy.Runner） */
	UPROPERTY(EditAnywhere, Category = "Identity", meta = (Categories = "MetaType"))
	FGameplayTag MetaTypeTag;

	UPROPERTY(EditAnywhere, Category = "HP")
	float MaxHP = 100.f;

	UPROPERTY(EditAnywhere, Category = "Attack")
	float AttackPower = 10.f;

	UPROPERTY(EditAnywhere, Category = "Attack")
	float Defense = 0.f;

	/** 击杀时掉落的经验值 */
	UPROPERTY(EditAnywhere, Category = "Reward")
	int32 XPReward = 10;

	/** 基础移动速度（世界单位/秒）。Player=0（由 Actor 的 CharacterMovement 驱动） */
	UPROPERTY(EditAnywhere, Category = "Movement")
	float MoveSpeed = 300.f;

	/** 该敌人首次出现的波次（0 = 从第一波开始；3 = 第三波才出现）。用于波次组合表的加权随机过滤 */
	UPROPERTY(EditAnywhere, Category = "Spawn")
	int32 FirstAppearanceWave = 0;
};

// ═══════════════════════════════════════════════════════
// DT_EntityVisual — 可视化 + 碰撞 + LOD
// ═══════════════════════════════════════════════════════

/**
 * DT_EntityVisual 的每一行。
 *
 * 和 FBNB_EntityCombatRow 相同的 Tag 继承策略：
 * 子类型只填差异字段，其余在 UBNB_RepresentationSubsystem::Initialize() 时摊平。
 */
USTRUCT(BlueprintType)
struct BULLETSANDBATS_API FBNB_EntityVisualRow : public FTableRowBase
{
	GENERATED_BODY()

	/** 对应的 GameplayTag */
	UPROPERTY(EditAnywhere, Category = "Identity", meta = (Categories = "MetaType"))
	FGameplayTag MetaTypeTag;

	// ── ISM 显示（远距离 / 纯 ISM 类型）──────────────
	UPROPERTY(EditAnywhere, Category = "Visual|ISM")
	TSoftObjectPtr<UStaticMesh> Mesh;

	/**
	 * 材质覆写，按数组索引对应 StaticMesh 的 Material Slot。
	 * 数组为空 = 使用 Mesh 自带的默认材质；填了某索引 = 替换对应 Slot。
	 * Tag 继承摊平时：子行数组为空 → 从父行继承；子行有值 → 保留子行自己的。
	 */
	UPROPERTY(EditAnywhere, Category = "Visual|ISM")
	TArray<TSoftObjectPtr<UMaterialInterface>> MaterialOverrides;

	// ── Actor 模板（不需要动画蓝图 + 移动组件时使用，如拾取物）──
	UPROPERTY(EditAnywhere, Category = "Visual|Actor")
	TSoftClassPtr<AActor> ActorTemplateClass;

	// ── Character 模板（需要 SkeletalMesh + 动画蓝图时使用，如主力敌人）──
	UPROPERTY(EditAnywhere, Category = "Visual|Character")
	TSoftClassPtr<ACharacter> CharacterTemplateClass;

	// ── 碰撞 ──────────────────────────────────────────
	UPROPERTY(EditAnywhere, Category = "Collision")
	float CollisionRadius = 30.f;

	// ── LOD 距离阈值（世界单位）───────────────────────
	UPROPERTY(EditAnywhere, Category = "LOD")
	float LODHighDistance = 1500.f;

	UPROPERTY(EditAnywhere, Category = "LOD")
	float LODMediumDistance = 4000.f;

	UPROPERTY(EditAnywhere, Category = "LOD")
	float CullDistance = 5000.f;
};

// ═══════════════════════════════════════════════════════
// DT_WaveComposition — 波次敌人组合权重
// ═══════════════════════════════════════════════════════

/** 单个敌人类型的刷怪权重条目 */
USTRUCT(BlueprintType)
struct BULLETSANDBATS_API FBNB_EnemySpawnWeight
{
	GENERATED_BODY()

	/** 敌人类型（如 MetaType.Enemy.Runner） */
	UPROPERTY(EditAnywhere, meta = (Categories = "MetaType"))
	FGameplayTag EnemyType;

	/** 相对权重（非百分比，和同组其他条目竞争。例如 Runner=0.7, Tank=0.3 → 实际概率 70%/30%） */
	UPROPERTY(EditAnywhere)
	float Weight = 1.0f;
};

/**
 * DT_WaveComposition 的行。
 *
 * 每一行定义一个波次区间的敌人组合：
 *   - WaveMin / WaveMax 定义适用区间（-1 = 无限）
 *   - Composition 列出该区间的敌人类型及相对权重
 *   - CountMultiplier 叠加到难度曲线数量上
 *
 * 运行时按 Weight 加权随机选择敌人类型，自动过滤未解锁（FirstAppearanceWave > 当前波次）的类型。
 */
USTRUCT(BlueprintType)
struct BULLETSANDBATS_API FBNB_WaveCompositionRow : public FTableRowBase
{
	GENERATED_BODY()

	/** 波次区间起点（含） */
	UPROPERTY(EditAnywhere)
	int32 WaveMin = 0;

	/** 波次区间终点（含），-1 = 无限 */
	UPROPERTY(EditAnywhere)
	int32 WaveMax = -1;

	/** 该波段的敌人组合权重列表 */
	UPROPERTY(EditAnywhere)
	TArray<FBNB_EnemySpawnWeight> Composition;

	/** 总数乘数（叠加到难度曲线/公式计算的 TargetEnemyCount 上） */
	UPROPERTY(EditAnywhere)
	float CountMultiplier = 1.0f;
};
