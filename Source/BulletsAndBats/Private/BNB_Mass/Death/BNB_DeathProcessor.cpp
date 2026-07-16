// BNB Mass Entity — Death Processor Implementation

#include "BNB_Mass/Death/BNB_DeathProcessor.h"
#include "BNB_Mass/BNB_Mass_Signals.h"
#include "BNB_Mass/BNB_Mass_GameplayTags.h"
#include "BNB_Mass/EntityBuilders/BNB_CommonFragments.h"
#include "BNB_Mass/EntityRegistry/BNB_EntityMetaData.h"
#include "BNB_Mass/BNB_SpatialQuerySubsystem.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "MassSimulationSubsystem.h"
#include "MassExecutionContext.h"
#include "MassSignalSubsystem.h"
#include "MassEntityManager.h"
#include "Engine/World.h"

UBNB_DeathProcessor::UBNB_DeathProcessor()
	: EntityQuery(*this)
{
	bRequiresGameThreadExecution = true;
}

void UBNB_DeathProcessor::InitializeInternal(UObject& Owner, const TSharedRef<FMassEntityManager>& EntityManager)
{
	Super::InitializeInternal(Owner, EntityManager);

	UMassSignalSubsystem* SignalSubsystem = UWorld::GetSubsystem<UMassSignalSubsystem>(Owner.GetWorld());
	SubscribeToSignal(*SignalSubsystem, BNB::Mass::Signals::Death);
}

void UBNB_DeathProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FBNB_CombatStatsFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FBNB_GridCellLocationFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddConstSharedRequirement<FBNB_CS_MetaData>(EMassFragmentPresence::All);
	EntityQuery.RegisterWithProcessor(*this);
}

void UBNB_DeathProcessor::SignalEntities(FMassEntityManager& EntityManager, FMassExecutionContext& Context, FMassSignalNameLookup& EntitySignals)
{
	UWorld* World = EntityManager.GetWorld();
	UBNB_SpatialQuerySubsystem* SpatialQuery = World ? World->GetSubsystem<UBNB_SpatialQuerySubsystem>() : nullptr;
	UBNB_SpawnerSubsystem* Spawner = World ? World->GetSubsystem<UBNB_SpawnerSubsystem>() : nullptr;

	EntityQuery.ForEachEntityChunk(Context, [&](FMassExecutionContext& Ctx)
	{
		const auto& MetaDatas = Ctx.GetConstSharedFragment<FBNB_CS_MetaData>();
		auto GridCellLocs = Ctx.GetMutableFragmentView<FBNB_GridCellLocationFragment>();
		const auto& CombatStats = Ctx.GetFragmentView<FBNB_CombatStatsFragment>();

		for (int32 i = 0; i < Ctx.GetNumEntities(); ++i)
		{
			const FMassEntityHandle Entity = Ctx.GetEntity(i);
			const FGameplayTag MetaType = MetaDatas.MetaTypeTag;

			UE_LOG(LogTemp, Log, TEXT("[DeathProcessor] Entity[%d:%d] MetaType=%s, HP=%.0f/%.0f"),
				Entity.Index, Entity.SerialNumber, *MetaType.ToString(), CombatStats[i].CurrentHP, CombatStats[i].MaxHP);

			// ── 从空间网格摘除（Enemy 和 Player 都需要）──
			if (SpatialQuery && SpatialQuery->IsValid())
			{
				auto& CellLoc = GridCellLocs[i];
				if (CellLoc.bInGrid)
				{
					const FVector Center(CellLoc.LastCenter);
					const FBox Bounds(Center - FVector(CellLoc.LastRadius, CellLoc.LastRadius, 100.f),
						Center + FVector(CellLoc.LastRadius, CellLoc.LastRadius, 100.f));
					SpatialQuery->RemoveFromGrid(Entity, Bounds);
					CellLoc.bInGrid = false;
				}
			}

			// ── 分支：玩家 vs 敌人 ──
			if (MetaType == BNB_Mass_GameplayTags::MetaType_Player)
			{
				// 玩家死亡：不销毁 Entity，标记 SpawnerSubsystem + 暂停模拟
				UE_LOG(LogTemp, Warning, TEXT("[DeathProcessor] PLAYER DIED! Entity[%d:%d]"),
					Entity.Index, Entity.SerialNumber);

				// 暂停所有 Mass Processor，防止死后弹丸击杀触发升级
				if (UMassSimulationSubsystem* SimSub = World->GetSubsystem<UMassSimulationSubsystem>())
				{
					SimSub->PauseSimulation();
				}

				if (Spawner)
				{
					Spawner->MarkPlayerDead();
				}
				// 不销毁 Entity — 保留 HP=0 供 HUD 读取
			}
			else if (MetaType == BNB_Mass_GameplayTags::MetaType_Enemy)
			{
				// 敌人死亡：给玩家发经验
				const int32 XPReward = EntityManager.GetFragmentDataPtr<FBNB_XPFragment>(Entity)
					? EntityManager.GetFragmentDataPtr<FBNB_XPFragment>(Entity)->XPValue
					: 0;

				if (Spawner && XPReward > 0)
				{
					const FMassEntityHandle PlayerEnt = Spawner->GetPlayerEntity();
					if (FBNB_PlayerLevelFragment* PlayerLevel = EntityManager.GetFragmentDataPtr<FBNB_PlayerLevelFragment>(PlayerEnt))
					{
						PlayerLevel->CurrentXP += XPReward;
						PlayerLevel->TotalKills++;

						// 可能一次攒够升多级
						while (PlayerLevel->CurrentXP >= PlayerLevel->XPToNextLevel)
						{
							PlayerLevel->CurrentXP -= PlayerLevel->XPToNextLevel;
							PlayerLevel->Level++;
							PlayerLevel->XPToNextLevel = 20.f * (1.f + (PlayerLevel->Level - 1) * 0.5f);
							PlayerLevel->PendingUpgrades++;
						}

						if (PlayerLevel->PendingUpgrades > 0)
						{
							UMassSignalSubsystem* SigSub = UWorld::GetSubsystem<UMassSignalSubsystem>(World);
							if (SigSub)
							{
								SigSub->SignalEntity(BNB::Mass::Signals::PlayerLevelUp, PlayerEnt);
							}
						}
					}
				}

				UE_LOG(LogTemp, Log, TEXT("[DeathProcessor] Enemy[%d:%d] destroyed, XPReward=%d"),
					Entity.Index, Entity.SerialNumber, XPReward);
				Context.Defer().DestroyEntity(Entity);
			}
			else
			{
				// 未知类型（投射物、拾取物等）—— 照常销毁
				UE_LOG(LogTemp, Warning, TEXT("[DeathProcessor] Unknown MetaType[%s] Entity[%d:%d] destroyed"),
					*MetaType.ToString(), Entity.Index, Entity.SerialNumber);
				Context.Defer().DestroyEntity(Entity);
			}
		}
	});
}
