// BNB Skill System — Execution Context
// 节点执行时持有的上下文，包含 Mass 子系统引用和结果数据

#pragma once

#include "CoreMinimal.h"
#include "MassEntityHandle.h"
#include "SkillExecutionContext.generated.h"

class UBNB_SpawnerSubsystem;
class UBNB_SpatialQuerySubsystem;
class UMassSignalSubsystem;
class UBNB_EntityRegistrySubsystem;

/**
 * FSkillExecutionContext
 *
 * 每个节点 Execute() 时接收此结构体。
 *
 * 初始化时由 SkillComponent 注入所有 Subsystem 引用。
 * 结果字段由查询/效果节点填充，供后续节点使用。
 */
USTRUCT(BlueprintType)
struct BULLETSANDBATS_API FSkillExecutionContext
{
	GENERATED_BODY()

	// ── 世界引用 ─────────────────────────────────────
	UPROPERTY(Transient)
	UWorld* World = nullptr;

	// ── Mass 子系统引用 ───────────────────────────────
	/** 刷怪/投射物生成 */
	UPROPERTY(Transient)
	UBNB_SpawnerSubsystem* SpawnerSubsystem = nullptr;

	/** 空间查询（找最近敌人/范围敌人） */
	UPROPERTY(Transient)
	UBNB_SpatialQuerySubsystem* SpatialQuery = nullptr;

	/** Mass Signal（后续扩展用） */
	UPROPERTY(Transient)
	UMassSignalSubsystem* SignalSubsystem = nullptr;

	/** Entity Registry */
	UPROPERTY(Transient)
	UBNB_EntityRegistrySubsystem* EntityRegistry = nullptr;

	// ── 查询结果（节点间传递） ─────────────────────────
	/** 查询节点选中的单个 entity */
	FMassEntityHandle ResultEntity;

	/** 查询节点选中的多个 entity */
	TArray<FMassEntityHandle> ResultEntities;

	/** 查询节点计算出的位置 */
	FVector ResultLocation = FVector::ZeroVector;

	// ── 技能等级（SkillComponent 在 ExecuteSkill 时填入） ──
	/** 当前技能的等级（供 SpawnProjectileNode 等读 LevelData） */
	int32 CurrentSkillLevel = 1;

	/** 当前等级的伤害缩放（从 LevelData[Level-1].DamageScale） */
	float CurrentDamageScale = 1.f;

	/** 当前等级的额外投射物（从 LevelData[Level-1].ExtraProjectiles） */
	int32 CurrentExtraProjectiles = 0;

	// ── 工具 ──────────────────────────────────────────
	/** 清空所有查询结果 */
	void ResetResults()
	{
		ResultEntity = FMassEntityHandle();
		ResultEntities.Reset();
		ResultLocation = FVector::ZeroVector;
	}
};
