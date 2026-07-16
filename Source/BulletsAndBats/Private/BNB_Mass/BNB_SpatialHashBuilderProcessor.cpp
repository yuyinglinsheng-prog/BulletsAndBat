// BNB Mass Entity — Spatial Hash Updater Processor Implementation

#include "BNB_Mass/BNB_SpatialHashBuilderProcessor.h"
#include "BNB_Mass/BNB_SpatialQuerySubsystem.h"
#include "BNB_Mass/EntityBuilders/BNB_CommonFragments.h"
#include "MassExecutionContext.h"
#include "Engine/World.h"

UBNB_SpatialHashBuilderProcessor::UBNB_SpatialHashBuilderProcessor()
	: EntityQuery(*this)
{
	bRequiresGameThreadExecution = true; // Grid.Add/Move 写操作不是线程安全的
	ExecutionFlags = static_cast<int32>(EProcessorExecutionFlags::All);
	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Movement;
	ExecutionOrder.ExecuteAfter.Add(TEXT("UBNB_PlayerEntitySyncProcessor"));
	ExecutionOrder.ExecuteBefore.Add(TEXT("UBNB_CollisionProcessor"));
	ExecutionOrder.ExecuteBefore.Add(TEXT("UBNB_ProjectileCollisionProcessor"));
}

void UBNB_SpatialHashBuilderProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FAgentRadiusFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FBNB_GridCellLocationFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.RegisterWithProcessor(*this);
}

void UBNB_SpatialHashBuilderProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	UWorld* World = EntityManager.GetWorld();
	UBNB_SpatialQuerySubsystem* Sq = World ? World->GetSubsystem<UBNB_SpatialQuerySubsystem>() : nullptr;
	if (!Sq || !Sq->IsValid())
	{
		return;
	}

	int32 AddCount = 0;
	int32 MoveCount = 0;

	EntityQuery.ForEachEntityChunk(Context, [&](FMassExecutionContext& Ctx)
	{
		const auto& Transforms = Ctx.GetFragmentView<FTransformFragment>();
		const auto& AgentRadii = Ctx.GetFragmentView<FAgentRadiusFragment>();
		auto CellLocFrags = Ctx.GetMutableFragmentView<FBNB_GridCellLocationFragment>();
		const int32 Count = Ctx.GetNumEntities();

		for (int32 i = 0; i < Count; ++i)
		{
			const FVector CurCenter = Transforms[i].GetTransform().GetLocation();
			const float CurRadius = AgentRadii[i].Radius;
			const FBox CurBounds(
				CurCenter - FVector(CurRadius, CurRadius, 100.f),
				CurCenter + FVector(CurRadius, CurRadius, 100.f));

			auto& CellLoc = CellLocFrags[i];

			if (!CellLoc.bInGrid)
			{
				// 首次注册
				Sq->AddToGrid(Ctx.GetEntity(i), CurBounds);
				CellLoc.LastCenter = FVector3f(CurCenter);
				CellLoc.LastRadius = CurRadius;
				CellLoc.bInGrid = true;
				++AddCount;
			}
			else
			{
				// 已注册：检查位置是否变化
				const FVector OldCenter(CellLoc.LastCenter);
				const float OldRadius = CellLoc.LastRadius;
				const float DistSq = FVector::DistSquared(OldCenter, CurCenter);
				const float RadiusDiff = FMath::Abs(OldRadius - CurRadius);

				if (DistSq > MoveEpsilonSq || RadiusDiff > KINDA_SMALL_NUMBER)
				{
					const FBox OldBounds(
						OldCenter - FVector(OldRadius, OldRadius, 100.f),
						OldCenter + FVector(OldRadius, OldRadius, 100.f));

					Sq->MoveInGrid(Ctx.GetEntity(i), OldBounds, CurBounds);
					CellLoc.LastCenter = FVector3f(CurCenter);
					CellLoc.LastRadius = CurRadius;
					++MoveCount;
				}
				// else: 位置未变，跳过
			}
		}
	});

	UE_LOG(LogTemp, Verbose, TEXT("[SpatialHashUpdater] +%d ~%d"), AddCount, MoveCount);
}
