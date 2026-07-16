// BNB Mass Entity — Projectile Move Processor Implementation

#include "BNB_Mass/Projectile/BNB_ProjectileMoveProcessor.h"
#include "BNB_Mass/EntityBuilders/BNB_CommonFragments.h"
#include "BNB_Mass/BNB_SpatialQuerySubsystem.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "MassEntityManager.h"
#include "MassExecutionContext.h"
#include "Engine/World.h"

UBNB_ProjectileMoveProcessor::UBNB_ProjectileMoveProcessor()
	: EntityQuery(*this)
{
	ExecutionFlags = static_cast<int32>(EProcessorExecutionFlags::All);
	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Movement;
	ExecutionOrder.ExecuteAfter.Add(TEXT("UBNB_SpatialHashBuilderProcessor"));
}

void UBNB_ProjectileMoveProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FBNB_ProjectileFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.RegisterWithProcessor(*this);
}

void UBNB_ProjectileMoveProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	UWorld* World = EntityManager.GetWorld();
	UBNB_SpatialQuerySubsystem* SpatialQuery = World ? World->GetSubsystem<UBNB_SpatialQuerySubsystem>() : nullptr;

	EntityQuery.ForEachEntityChunk(Context, [&](FMassExecutionContext& Ctx)
	{
		const float DT = Ctx.GetDeltaTimeSeconds();
		auto Transforms   = Ctx.GetMutableFragmentView<FTransformFragment>();
		auto Projectiles  = Ctx.GetMutableFragmentView<FBNB_ProjectileFragment>();
		auto Velocities   = Ctx.GetMutableFragmentView<FMassVelocityFragment>();

		for (int32 i = 0; i < Ctx.GetNumEntities(); ++i)
		{
			auto& Projectile = Projectiles[i];

			Projectile.LifeSpan -= DT;
			if (Projectile.LifeSpan <= 0.f)
			{
				const FMassEntityHandle Entity = Ctx.GetEntity(i);

				if (SpatialQuery && SpatialQuery->IsValid())
				{
					if (const FBNB_GridCellLocationFragment* CellLoc = EntityManager.GetFragmentDataPtr<FBNB_GridCellLocationFragment>(Entity))
					{
						if (CellLoc->bInGrid)
						{
							const FVector Center(CellLoc->LastCenter);
							const FBox OldBounds(Center - FVector(CellLoc->LastRadius, CellLoc->LastRadius, 100.f),
								Center + FVector(CellLoc->LastRadius, CellLoc->LastRadius, 100.f));
							SpatialQuery->RemoveFromGrid(Entity, OldBounds);
						}
					}
				}

				Context.Defer().DestroyEntity(Entity);
				continue;
			}

			FTransform& Transform = Transforms[i].GetMutableTransform();
			Transform.AddToTranslation(Velocities[i].Value * DT);
		}
	});
}
