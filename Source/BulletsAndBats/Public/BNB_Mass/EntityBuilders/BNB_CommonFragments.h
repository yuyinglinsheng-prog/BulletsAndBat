// BNB Mass Entity — Common Gameplay Fragments
// 战斗系统的所有 Fragment 和 Tag 定义集中于此

#pragma once

#include "MassEntityElementTypes.h"
#include "BNB_CommonFragments.generated.h"

// ═══════════════════════════════════════════════════════
// Mass Tags — 零数据标记
// ═══════════════════════════════════════════════════════

/**
 * 标记 Entity 参与群体移动的分离开对齐计算。
 * 只有带此 Tag 的 Entity 会被 EnemyMoveProcessor 的邻居循环考虑。
 * 投射物、拾取物等不应参与群体 Flocking 的 Entity 不添加此 Tag。
 */
USTRUCT()
struct FBNB_FlockingParticipantTag : public FMassTag
{
	GENERATED_BODY()
};

// ═══════════════════════════════════════════════════════
// 战斗属性（持久数据）
// ═══════════════════════════════════════════════════════

USTRUCT()
struct FBNB_CombatStatsFragment : public FMassFragment
{
	GENERATED_BODY()

	UPROPERTY()
	float MaxHP = 100.f;

	UPROPERTY()
	float CurrentHP = 100.f;

	UPROPERTY()
	float AttackPower = 10.f;

	UPROPERTY()
	float Defense = 0.f;
};

// ═══════════════════════════════════════════════════════
// 空间哈希网格定位 — 记录 entity 在网格中的位置
// Builder Processor 用于增量 Add/Move，销毁时用于 Remove
// ═══════════════════════════════════════════════════════

USTRUCT()
struct FBNB_GridCellLocationFragment : public FMassFragment
{
	GENERATED_BODY()

	/** 是否已注册到空间哈希网格 */
	UPROPERTY()
	bool bInGrid = false;

	/** 上次 Add/Move 时的世界中心（FVector 太大，存 FVector3f） */
	UPROPERTY()
	FVector3f LastCenter = FVector3f::ZeroVector;

	/** 上次 Add/Move 时的碰撞半径 */
	UPROPERTY()
	float LastRadius = 0.f;
};

// ═══════════════════════════════════════════════════════
// 投射物数据 — 只携带身份标识，不携带效果数值
// 被命中 Entity 从 DT_SkillEffects 查表解析效果
// ═══════════════════════════════════════════════════════

USTRUCT()
struct FBNB_ProjectileFragment : public FMassFragment
{
	GENERATED_BODY()

	/** 哪个技能发射的 — Entity 据此查 DT_SkillEffects 解析效果 */
	UPROPERTY()
	int32 SkillID = 0;

	/** 发射者的标识（自增 int64，用于 XP 归属） */
	UPROPERTY()
	int64 SourceEntitySerial = 0;

	/** 飞行速度（世界单位/秒） */
	UPROPERTY()
	float Speed = 1500.f;

	/** 剩余存活时间（秒） */
	UPROPERTY()
	float LifeSpan = 3.f;

	/** 命中后是否继续飞行 */
	UPROPERTY()
	bool bPierce = false;

	/** 伤害缩放（来自技能等级 LevelData[Lv].DamageScale，1.0=基准） */
	UPROPERTY()
	float DamageScale = 1.f;
};

// ═══════════════════════════════════════════════════════
// 经验值
// ═══════════════════════════════════════════════════════

USTRUCT()
struct FBNB_XPFragment : public FMassFragment
{
	GENERATED_BODY()

	UPROPERTY()
	int32 XPValue = 10;
};

// ═══════════════════════════════════════════════════════
// 玩家经验与等级（挂在 PlayerProxy Entity 上）
// ═══════════════════════════════════════════════════════

USTRUCT()
struct FBNB_PlayerLevelFragment : public FMassFragment
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Level = 1;

	UPROPERTY()
	float CurrentXP = 0.f;

	UPROPERTY()
	float XPToNextLevel = 20.f;

	/** 待处理升级次数（可能一次攒够升多级） */
	UPROPERTY()
	int32 PendingUpgrades = 0;

	/** 全局击杀计数 */
	UPROPERTY()
	int32 TotalKills = 0;
};

// ═══════════════════════════════════════════════════════
// 技能效果事件 — 内部数据结构
// ═══════════════════════════════════════════════════════

USTRUCT()
struct FBNB_PendingSkillEffect
{
	GENERATED_BODY()

	UPROPERTY()
	int32 SkillID = 0;

	UPROPERTY()
	int64 SourceEntitySerial = 0;

	/** 伤害缩放（来自投射物/技能等级，1.0=基准） */
	UPROPERTY()
	float DamageScale = 1.f;
};

// ═══════════════════════════════════════════════════════
// 技能效果事件 — 效果解析的载体
//
// 从 entity 出生就存在，命中时写入 SkillID + SourceSerial。
// 不触发 archetype 迁移。
// SkillEffectProcessor 处理完毕后调用 Reset()。
// TryAdd() 按 SkillID 去重，保证同帧同技能只命中一次。
// ═══════════════════════════════════════════════════════

USTRUCT()
struct FBNB_SkillEffectEventFragment : public FMassFragment
{
	GENERATED_BODY()

	static constexpr int32 MaxPendingEffects = 4;

	UPROPERTY()
	FBNB_PendingSkillEffect PendingEffects[4];

	UPROPERTY()
	int32 PendingCount = 0;

	/** 尝试添加一个待处理效果。同帧同 SkillID 只添加一次。 */
	bool TryAdd(int32 InSkillID, int64 InSourceSerial)
	{
		return TryAdd(InSkillID, InSourceSerial, 1.f);
	}

	/** 尝试添加一个待处理效果（带伤害缩放）。同帧同 SkillID 只添加一次。 */
	bool TryAdd(int32 InSkillID, int64 InSourceSerial, float InDamageScale)
	{
		for (int32 i = 0; i < PendingCount; ++i)
		{
			if (PendingEffects[i].SkillID == InSkillID)
			{
				return false;
			}
		}
		if (PendingCount >= MaxPendingEffects)
		{
			return false;
		}

		PendingEffects[PendingCount].SkillID = InSkillID;
		PendingEffects[PendingCount].SourceEntitySerial = InSourceSerial;
		PendingEffects[PendingCount].DamageScale = InDamageScale;
		++PendingCount;
		return true;
	}

	/** 由 SkillEffectProcessor 处理完毕后调用 */
	void Reset()
	{
		PendingCount = 0;
	}
};
