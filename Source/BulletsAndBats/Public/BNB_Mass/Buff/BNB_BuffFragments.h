// BNB Mass Entity — Buff Fragments & Types
// 采纳设计备忘方案：固定槽数组 + Bitmask，零 archetype 迁移

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTypes.h"
#include "BNB_BuffFragments.generated.h"

// ═══════════════════════════════════════════════════════
// Buff 类型枚举（位掩码）
// ═══════════════════════════════════════════════════════

UENUM()
enum class EBNB_BuffType : uint8
{
	None     = 0,
	Burning  = 1 << 0,   // 燃烧 DoT
	Slowed   = 1 << 1,   // 减速
	Poisoned = 1 << 2,   // 中毒 DoT
	// 新增类型在这里加一行即可
};

// ═══════════════════════════════════════════════════════
// 单个 Buff 槽位
// ═══════════════════════════════════════════════════════

USTRUCT()
struct FBNB_BuffSlot
{
	GENERATED_BODY()

	UPROPERTY()
	EBNB_BuffType Type = EBNB_BuffType::None;

	UPROPERTY()
	float RemainingTime = 0.f;   // 剩余时间（秒），<= 0 则 buff 结束

	UPROPERTY()
	float TickInterval = 0.f;    // DoT Tick 间隔（秒），0 = 不是 DoT

	UPROPERTY()
	float TickAccum = 0.f;       // DoT Tick 累积器

	UPROPERTY()
	float ParamA = 0.f;          // 通用参数（伤害值、减速百分比等）

	UPROPERTY()
	float ParamB = 0.f;          // 备用参数
};

// ═══════════════════════════════════════════════════════
// Buff 容器 Fragment
//
// 从 entity 出生就存在。
// Buff 增删只在数组内改值，不涉及 Tag，不触发 archetype 迁移。
// HasAnyBuff() 提供 uint8 bitmask 快速跳过空 entity。
// ═══════════════════════════════════════════════════════

USTRUCT()
struct FBNB_BuffContainerFragment : public FMassFragment
{
	GENERATED_BODY()

	static constexpr int32 MaxBuffs = 4;

	UPROPERTY()
	FBNB_BuffSlot Slots[4];

	FORCEINLINE bool HasAnyBuff() const { return ActiveMask != 0; }
	FORCEINLINE bool HasBuff(EBNB_BuffType Type) const
	{
		return (ActiveMask & static_cast<uint8>(Type)) != 0;
	}
	FORCEINLINE void SetBuffActive(EBNB_BuffType Type)
	{
		ActiveMask |= static_cast<uint8>(Type);
	}
	FORCEINLINE void ClearBuff(EBNB_BuffType Type)
	{
		ActiveMask &= ~static_cast<uint8>(Type);
	}

	/** 添加 Buff。同类型刷新时间（而非占新槽），槽满则忽略。 */
	bool AddBuff(EBNB_BuffType Type, float Duration, float TickInterval, float ParamValue)
	{
		// 同类型刷新：找到已有槽 → 刷新时间
		for (int32 i = 0; i < MaxBuffs; ++i)
		{
			if (Slots[i].Type == Type)
			{
				Slots[i].RemainingTime = FMath::Max(Slots[i].RemainingTime, Duration);
				Slots[i].ParamA = ParamValue;
				return true;
			}
		}

		// 找空槽
		for (int32 i = 0; i < MaxBuffs; ++i)
		{
			if (Slots[i].Type == EBNB_BuffType::None)
			{
				Slots[i].Type = Type;
				Slots[i].RemainingTime = Duration;
				Slots[i].TickInterval = TickInterval;
				Slots[i].TickAccum = 0.f;
				Slots[i].ParamA = ParamValue;
				SetBuffActive(Type);
				return true;
			}
		}

		return false; // 槽满
	}

private:
	UPROPERTY()
	uint8 ActiveMask = 0;   // 最多支持 8 种 buff 类型
};
