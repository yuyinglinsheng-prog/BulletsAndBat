// BNB Mass Entity — Skill Effect Processor Implementation

#include "BNB_Mass/Skill/BNB_SkillEffectProcessor.h"
#include "BNB_Mass/Skill/BNB_SkillEffectRow.h"
#include "BNB_Mass/Skill/BNB_SkillEffectSubsystem.h"
#include "BNB_Mass/EntityBuilders/BNB_CommonFragments.h"
#include "BNB_Mass/EntityRegistry/BNB_EntityRegistry.h"
#include "BNB_Mass/BNB_Mass_GameplayTags.h"
#include "BNB_Mass/Buff/BNB_BuffFragments.h"
#include "BNB_Mass/Movement/BNB_MovementFragments.h"
#include "BNB_Mass/BNB_SpatialQuerySubsystem.h"
#include "BNB_Mass/BNB_Mass_Signals.h"
#include "MassExecutionContext.h"
#include "MassSignalSubsystem.h"
#include "MassEntityManager.h"
#include "Engine/World.h"

UBNB_SkillEffectProcessor::UBNB_SkillEffectProcessor()
	: EntityQuery(*this)
{
	bRequiresGameThreadExecution = true;
}

void UBNB_SkillEffectProcessor::InitializeInternal(UObject& Owner, const TSharedRef<FMassEntityManager>& EntityManager)
{
	Super::InitializeInternal(Owner, EntityManager);

	UMassSignalSubsystem* SignalSubsystem = UWorld::GetSubsystem<UMassSignalSubsystem>(Owner.GetWorld());
	SubscribeToSignal(*SignalSubsystem, BNB::Mass::Signals::SkillHitReceived);
}

void UBNB_SkillEffectProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FBNB_CombatStatsFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FBNB_SkillEffectEventFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FBNB_BuffContainerFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FBNB_SpeedModifierFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.RegisterWithProcessor(*this);
}

void UBNB_SkillEffectProcessor::SignalEntities(FMassEntityManager& EntityManager, FMassExecutionContext& Context, FMassSignalNameLookup& EntitySignals)
{
	UWorld* World = EntityManager.GetWorld();
	UBNB_SkillEffectSubsystem* SkillEffectSubsystem = World
		? World->GetSubsystem<UBNB_SkillEffectSubsystem>()
		: nullptr;

	EntityQuery.ForEachEntityChunk(Context, [&](FMassExecutionContext& Ctx)
	{
		auto CombatStats       = Ctx.GetMutableFragmentView<FBNB_CombatStatsFragment>();
		auto SkillEffectEvents = Ctx.GetMutableFragmentView<FBNB_SkillEffectEventFragment>();
		auto BuffContainers    = Ctx.GetMutableFragmentView<FBNB_BuffContainerFragment>();

		for (int32 i = 0; i < Ctx.GetNumEntities(); ++i)
		{
			auto& Events = SkillEffectEvents[i];
			if (Events.PendingCount == 0)
			{
				continue;
			}

			auto& Stats = CombatStats[i];
			auto& Buffs = BuffContainers[i];
			bool bAlive = Stats.CurrentHP > 0.f;

			const FMassEntityHandle Entity = Ctx.GetEntity(i);
			UE_LOG(LogTemp, Log, TEXT("[SkillEffect] Entity[%d:%d] has %d pending effects, HP=%.0f/%.0f"),
				Entity.Index, Entity.SerialNumber, Events.PendingCount, Stats.CurrentHP, Stats.MaxHP);

			for (int32 e = 0; e < Events.PendingCount; ++e)
			{
				const FBNB_PendingSkillEffect& Pending = Events.PendingEffects[e];

				// ── 1. 查 SkillEffectSubsystem 缓存 ──
				const FBNB_SkillEffectRow* Row = SkillEffectSubsystem
					? SkillEffectSubsystem->FindSkillEffect(Pending.SkillID)
					: nullptr;

				if (!Row)
				{
					UE_LOG(LogTemp, Warning, TEXT("[SkillEffect] Entity[%d:%d] SkillID=%d not found in DT_SkillEffects"),
						Entity.Index, Entity.SerialNumber, Pending.SkillID);
					continue;
				}

				UE_LOG(LogTemp, Log, TEXT("[SkillEffect] Entity[%d:%d] applying SkillID=%d: Damage=%.0f Heal=%.0f"),
					Entity.Index, Entity.SerialNumber, Pending.SkillID, Row->Damage, Row->HealAmount);

				// ── 2. 治疗 ──
				if (Row->HealAmount > 0.f && bAlive)
				{
					Stats.CurrentHP = FMath::Min(Stats.MaxHP, Stats.CurrentHP + Row->HealAmount);
				}

				// ── 3. 伤害（Defense 减免 + 等级缩放） ──
				if (Row->Damage > 0.f && bAlive)
				{
					const float ScaledDamage = Row->Damage * Pending.DamageScale;
					const float FinalDamage = FMath::Max(0.f, ScaledDamage - Stats.Defense);
					Stats.CurrentHP = FMath::Max(0.f, Stats.CurrentHP - FinalDamage);
				}

				// ── 4. Buff ──
				if (Row->BuffType != EBNB_BuffType::None && bAlive)
				{
					Buffs.AddBuff(Row->BuffType, Row->BuffDuration, Row->BuffTickInterval, Row->BuffParam);
				}
			}

			// ── 5. 清空事件 ──
			Events.Reset();

			UE_LOG(LogTemp, Log, TEXT("[SkillEffect] Entity[%d:%d] after effects: HP=%.0f/%.0f"),
				Entity.Index, Entity.SerialNumber, Stats.CurrentHP, Stats.MaxHP);

			// ── 受伤追踪：仅 Enemy 及其子类记录到 EntityRegistry 供血条 UI 使用 ──
			if (Stats.CurrentHP > 0.f && Stats.CurrentHP < Stats.MaxHP)
			{
				if (UBNB_EntityRegistrySubsystem* Registry = World->GetSubsystem<UBNB_EntityRegistrySubsystem>())
				{
					if (Registry->IsEntityOfMetaType(Entity, BNB_Mass_GameplayTags::MetaType_Enemy))
					{
						Registry->TrackDamagedEnemy(Entity);
					}
				}
			}

			// ── 6. 死亡检查 ──
			// 发 Death Signal → UBNB_DeathProcessor 统一处理（移除网格 / 销毁 / 玩家游戏结束）
			if (Stats.CurrentHP <= 0.f)
			{
				if (UMassSignalSubsystem* SigSub = UWorld::GetSubsystem<UMassSignalSubsystem>(World))
				{
					SigSub->SignalEntity(BNB::Mass::Signals::Death, Entity);
					UE_LOG(LogTemp, Log, TEXT("[SkillEffect] Entity[%d:%d] died, Death signal sent. HP=%.0f/%.0f"),
						Entity.Index, Entity.SerialNumber, Stats.CurrentHP, Stats.MaxHP);
				}
			}
		}
	});
}
