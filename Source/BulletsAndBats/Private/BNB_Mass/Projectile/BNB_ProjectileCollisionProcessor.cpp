// BNB Mass Entity — Projectile Collision Processor Implementation

#include "BNB_Mass/Projectile/BNB_ProjectileCollisionProcessor.h"
#include "BNB_Mass/EntityBuilders/BNB_CommonFragments.h"
#include "BNB_Mass/BNB_SpatialQuerySubsystem.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "MassCommonFragments.h"
#include "MassEntityManager.h"
#include "MassExecutionContext.h"
#include "MassSignalSubsystem.h"
#include "Engine/World.h"

UBNB_ProjectileCollisionProcessor::UBNB_ProjectileCollisionProcessor()
	: EntityQuery(*this)
{
	ExecutionFlags = static_cast<int32>(EProcessorExecutionFlags::All);
	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Movement;
	ExecutionOrder.ExecuteAfter.Add(TEXT("UBNB_SpatialHashBuilderProcessor"));
	ExecutionOrder.ExecuteAfter.Add(TEXT("UBNB_ProjectileMoveProcessor"));
}

void UBNB_ProjectileCollisionProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FAgentRadiusFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FBNB_ProjectileFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.RegisterWithProcessor(*this);
}

void UBNB_ProjectileCollisionProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	UWorld* World = EntityManager.GetWorld();
	UBNB_SpatialQuerySubsystem* SpatialQuery = World ? World->GetSubsystem<UBNB_SpatialQuerySubsystem>() : nullptr;
	UMassSignalSubsystem* SignalSubsystem = World ? World->GetSubsystem<UMassSignalSubsystem>() : nullptr;
	UBNB_SpawnerSubsystem* Spawner = World ? World->GetSubsystem<UBNB_SpawnerSubsystem>() : nullptr;
	const FMassEntityHandle PlayerEntity = Spawner ? Spawner->GetPlayerEntity() : FMassEntityHandle();
	if (!SpatialQuery || !SpatialQuery->IsValid())
	{
		return;
	}

	const FBNB_HashGrid& HashGrid = SpatialQuery->GetHashGrid();
	static const FName SignalSkillHit(TEXT("BNB.SkillHitReceived"));

	EntityQuery.ForEachEntityChunk(Context, [&](FMassExecutionContext& Ctx)
	{
		auto Projectiles = Ctx.GetMutableFragmentView<FBNB_ProjectileFragment>();
		const auto& Transforms = Ctx.GetFragmentView<FTransformFragment>();
		const auto& AgentRadii = Ctx.GetFragmentView<FAgentRadiusFragment>();
		TArray<FMassEntityHandle> Neighbors;

		for (int32 i = 0; i < Ctx.GetNumEntities(); ++i)
		{
			auto& Projectile = Projectiles[i];
			if (Projectile.LifeSpan <= 0.f)
			{
				continue;
			}

			const FMassEntityHandle ProjectileEntity = Ctx.GetEntity(i);
			const FVector ProjPos = Transforms[i].GetTransform().GetLocation();
			const float ProjRadius = AgentRadii[i].Radius;

			bool bShouldDestroy = false;

			const FBox QueryBox(
				ProjPos - FVector(ProjRadius, ProjRadius, 100.f),
				ProjPos + FVector(ProjRadius, ProjRadius, 100.f));
			Neighbors.Reset();
			HashGrid.QuerySmall(QueryBox, Neighbors);

			for (FMassEntityHandle OtherEntity : Neighbors)
			{
				if (bShouldDestroy)
				{
					break;
				}

				if (!OtherEntity.IsSet() || OtherEntity == ProjectileEntity)
				{
					continue;
				}

				if (PlayerEntity.IsSet() && OtherEntity == PlayerEntity)
				{
					continue;
				}

				// 空间哈希网格是增量维护的无类型容器，Entity 销毁→Remove 存在延迟，
				// QuerySmall 可能返回已销毁 Entity 的过时 Handle，需用 IsEntityValid 过滤。
				if (!EntityManager.IsEntityValid(OtherEntity))
				{
					continue;
				}

				// Narrow Phase: 精确距离检查
				const FTransformFragment* TargetTransform = EntityManager.GetFragmentDataPtr<FTransformFragment>(OtherEntity);
				if (!TargetTransform)
				{
					continue;
				}

				const FAgentRadiusFragment* TargetRadiusFrag = EntityManager.GetFragmentDataPtr<FAgentRadiusFragment>(OtherEntity);
				const float TargetRadius = TargetRadiusFrag ? TargetRadiusFrag->Radius : 30.f;
				const float HitDist = ProjRadius + TargetRadius;
				const float DistSq = FVector::DistSquared(ProjPos, TargetTransform->GetTransform().GetLocation());
				if (DistSq > HitDist * HitDist)
				{
					continue;
				}

				FBNB_CombatStatsFragment* TargetStats = EntityManager.GetFragmentDataPtr<FBNB_CombatStatsFragment>(OtherEntity);
				if (!TargetStats || TargetStats->CurrentHP <= 0.f)
				{
					continue;
				}

				FBNB_SkillEffectEventFragment* TargetEvent = EntityManager.GetFragmentDataPtr<FBNB_SkillEffectEventFragment>(OtherEntity);
				if (!TargetEvent)
				{
					continue;
				}

				if (TargetEvent->TryAdd(Projectile.SkillID, Projectile.SourceEntitySerial, Projectile.DamageScale))
				{
					if (SignalSubsystem)
					{
						SignalSubsystem->SignalEntity(SignalSkillHit, OtherEntity);
					}
					if (!Projectile.bPierce)
					{
						bShouldDestroy = true;
					}
				}
			}

			if (bShouldDestroy)
			{
				// 销毁前从空间网格摘除
				if (SpatialQuery->IsValid())
				{
					if (const FBNB_GridCellLocationFragment* CellLoc = EntityManager.GetFragmentDataPtr<FBNB_GridCellLocationFragment>(ProjectileEntity))
					{
						if (CellLoc->bInGrid)
						{
							const FVector Center(CellLoc->LastCenter);
							const FBox OldBounds(Center - FVector(CellLoc->LastRadius, CellLoc->LastRadius, 100.f),
								Center + FVector(CellLoc->LastRadius, CellLoc->LastRadius, 100.f));
							SpatialQuery->RemoveFromGrid(ProjectileEntity, OldBounds);
						}
					}
				}
				Context.Defer().DestroyEntity(ProjectileEntity);
			}
		}
	});
}
