// BNB Mass Entity — Buff Processor Implementation

#include "BNB_Mass/Buff/BNB_BuffProcessor.h"
#include "BNB_Mass/Buff/BNB_BuffFragments.h"
#include "BNB_Mass/EntityBuilders/BNB_CommonFragments.h"
#include "BNB_Mass/Movement/BNB_MovementFragments.h"
#include "MassExecutionContext.h"
#include "MassSignalSubsystem.h"
#include "Engine/World.h"

// ═══════════════════════════════════════════════════════
// Buff Signal 常量（扩展已有 namespace）
// ═══════════════════════════════════════════════════════
namespace BNB::Mass::Signals
{
	extern const FName SpeedModifierChanged;  // 在 SpeedModifierProcessor.cpp 中定义
}

UBNB_BuffProcessor::UBNB_BuffProcessor()
	: EntityQuery(*this)
{
	ExecutionFlags = static_cast<int32>(EProcessorExecutionFlags::All);
	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Movement;
}

void UBNB_BuffProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FBNB_BuffContainerFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FBNB_CombatStatsFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FBNB_SpeedModifierFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.RegisterWithProcessor(*this);
}

void UBNB_BuffProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	UMassSignalSubsystem* SignalSubsystem = UWorld::GetSubsystem<UMassSignalSubsystem>(EntityManager.GetWorld());

	EntityQuery.ForEachEntityChunk(Context, [&](FMassExecutionContext& Ctx)
	{
		const float DT = Ctx.GetDeltaTimeSeconds();
		auto Buffs          = Ctx.GetMutableFragmentView<FBNB_BuffContainerFragment>();
		auto CombatStats    = Ctx.GetMutableFragmentView<FBNB_CombatStatsFragment>();
		auto SpeedModifiers = Ctx.GetMutableFragmentView<FBNB_SpeedModifierFragment>();

		for (int32 i = 0; i < Ctx.GetNumEntities(); ++i)
		{
			auto& Container = Buffs[i];
			if (!Container.HasAnyBuff())  // ← 一次 uint8 比较，跳过无 Buff 的 entity
			{
				continue;
			}

			bool bAnySlowed = false;

			for (auto& Slot : Container.Slots)
			{
				if (Slot.Type == EBNB_BuffType::None)
					continue;

				// ── DoT Tick ──
				if (Slot.TickInterval > 0.f)
				{
					Slot.TickAccum += DT;
					while (Slot.TickAccum >= Slot.TickInterval)
					{
						Slot.TickAccum -= Slot.TickInterval;
						ProcessBuffTick(EntityManager, Ctx.GetEntity(i), Slot, Ctx);
					}
				}

				// ── 时间衰减 ──
				Slot.RemainingTime -= DT;
				if (Slot.RemainingTime <= 0.f)
				{
					OnBuffExpired(EntityManager, Ctx.GetEntity(i), Slot);
				}
			}

			// ── 根据 Buff 列表重新计算 SpeedModifier ──
			if (SignalSubsystem)
			{
				float Modifier = 1.0f;
				if (Container.HasBuff(EBNB_BuffType::Slowed))
				{
					// 取所有 Slow buff 中最强的（ParamA 存储减速百分比）
					float WorstSlow = 0.f;
					for (const auto& Slot : Container.Slots)
					{
						if (Slot.Type == EBNB_BuffType::Slowed && Slot.ParamA < WorstSlow)
						{
							WorstSlow = Slot.ParamA;
						}
					}
					Modifier = 1.0f + WorstSlow; // ParamA 为负值（如 -0.3），效果是 0.7x 速度
				}
				if (!FMath::IsNearlyEqual(SpeedModifiers[i].Modifier, Modifier))
				{
					SpeedModifiers[i].Modifier = Modifier;
					SignalSubsystem->SignalEntity(BNB::Mass::Signals::SpeedModifierChanged, Ctx.GetEntity(i));
				}
			}
		}
	});
}

void UBNB_BuffProcessor::ProcessBuffTick(FMassEntityManager& EntityManager, const FMassEntityHandle& Entity,
	const FBNB_BuffSlot& Slot, FMassExecutionContext& Context)
{
	// 对当前 Chunk 内 entity 做缓冲写（通过 Context 回调是安全的）
	switch (Slot.Type)
	{
		case EBNB_BuffType::Burning:
		case EBNB_BuffType::Poisoned:
		{
			// 直接写 CombatStats（Phase 7 可改为通过 Signal → SkillEffectProcessor）
			if (FBNB_CombatStatsFragment* Stats = EntityManager.GetFragmentDataPtr<FBNB_CombatStatsFragment>(Entity))
			{
				Stats->CurrentHP = FMath::Max(0.f, Stats->CurrentHP - Slot.ParamA);
			}
			break;
		}
		case EBNB_BuffType::Slowed:
			// 减速效果在 Execute 中统一处理（遍历所有 Slot 找最慢的）
			break;
		default:
			break;
	}
}

void UBNB_BuffProcessor::OnBuffExpired(FMassEntityManager& EntityManager, const FMassEntityHandle& Entity,
	FBNB_BuffSlot& Slot)
{
	// 过期时撤销效果：
	// - Slowed → 下一帧 SpeedModifier 会重新计算（已自然过期）
	// - Burning/Poisoned → 停止造成伤害（DoT 停止，无需额外操作）

	Slot = FBNB_BuffSlot(); // 重置为空槽
}
