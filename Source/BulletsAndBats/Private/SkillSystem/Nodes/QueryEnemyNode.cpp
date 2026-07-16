// BNB Skill System — Query Enemy Node Implementation

#include "SkillSystem/Nodes/QueryEnemyNode.h"
#include "SkillSystem/SkillExecutionContext.h"
#include "BNB_Mass/BNB_SpatialQuerySubsystem.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "BNB_Mass/EntityRegistry/BNB_EntityRegistry.h"
#include "MassEntityManager.h"
#include "MassCommonFragments.h"
#include "MassEntityUtils.h"

void UQueryEnemyNode::Execute(FSkillExecutionContext& Context)
{
	if (!Context.SpatialQuery || !Context.SpatialQuery->IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[QueryEnemyNode] SpatialQuery invalid or null"));
		return;
	}

	// 查询原点
	FVector Center = SearchCenter;
	if (bUseInstigatorPosition && Context.SpawnerSubsystem)
	{
		Center = Context.SpawnerSubsystem->GetPlayerLocation();
	}

	// 范围查询
	TArray<FMassEntityHandle> Results;
	if (SearchRange > 0.f)
	{
		Context.SpatialQuery->QueryRadius(Center, SearchRange, Results);
	}
	else
	{
		constexpr float HugeRange = 50000.f;
		Context.SpatialQuery->QueryRadius(Center, HugeRange, Results);
	}

	// 空间哈希网格是增量维护的无类型容器，Entity 销毁→Remove 存在延迟，
	// QueryRadius 可能返回已销毁 Entity 的过时 Handle，需用 IsEntityValid 过滤。
	FMassEntityManager& EM = UE::Mass::Utils::GetEntityManagerChecked(*Context.World);
	Results.RemoveAll([&](const FMassEntityHandle& Entity)
	{
		return !EM.IsEntityValid(Entity);
	});

	if (Results.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[QueryEnemyNode] No results found"));
		Context.ResetResults();
		return;
	}

	// ── MetaType 过滤 ──
	// 利用 EntityRegistry 的按 MetaType 索引做快速过滤
	if (MetaTypeFilter.IsValid() && Context.EntityRegistry)
	{
		TArray<FMassEntityHandle> TypedEntities;
		Context.EntityRegistry->GetEntitiesByMetaType(MetaTypeFilter, TypedEntities);

		TSet<FMassEntityHandle> TypedSet;
		TypedSet.Reserve(TypedEntities.Num());
		for (const FMassEntityHandle& H : TypedEntities)
		{
			TypedSet.Add(H);
		}

		Results.RemoveAll([&](const FMassEntityHandle& Entity)
		{
			return !TypedSet.Contains(Entity);
		});

		if (Results.Num() == 0)
		{
			UE_LOG(LogTemp, Warning, TEXT("[QueryEnemyNode] All results filtered out by MetaType=%s"),
				*MetaTypeFilter.ToString());
			Context.ResetResults();
			return;
		}
	} // MetaType filter end

	// ── 精确距离排序 ──
	Results.Sort([&](const FMassEntityHandle& A, const FMassEntityHandle& B)
	{
		const FTransformFragment* TA = EM.GetFragmentDataPtr<FTransformFragment>(A);
		const FTransformFragment* TB = EM.GetFragmentDataPtr<FTransformFragment>(B);
		const float DistA = TA ? FVector::DistSquared(TA->GetTransform().GetLocation(), Center) : FLT_MAX;
		const float DistB = TB ? FVector::DistSquared(TB->GetTransform().GetLocation(), Center) : FLT_MAX;
		return DistA < DistB;
	});

	Context.ResetResults();

	switch (QueryType)
	{
		case EQueryType::Nearest:
		{
			Context.ResultEntity = Results[0];
			break;
		}
		case EQueryType::Random:
		{
			const int32 PickIndex = FMath::RandRange(0, Results.Num() - 1);
			Context.ResultEntity = Results[PickIndex];
			break;
		}
		case EQueryType::AllInRange:
		{
			const int32 Limit = FMath::Min(Results.Num(), MaxResults);
			Context.ResultEntities.Reserve(Limit);
			for (int32 i = 0; i < Limit; ++i)
			{
				Context.ResultEntities.Add(Results[i]);
			}
			break;
		}
	}
}
