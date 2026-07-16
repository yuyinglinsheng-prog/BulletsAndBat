// BNB Skill System — Cast Area Effect Node Implementation

#include "SkillSystem/Nodes/CastAreaEffectNode.h"
#include "SkillSystem/SkillExecutionContext.h"
#include "BNB_Mass/BNB_SpatialQuerySubsystem.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"

void UCastAreaEffectNode::Execute(FSkillExecutionContext& Context)
{
	if (!Context.SpatialQuery || !Context.SpatialQuery->IsValid() || !Child)
	{
		return;
	}

	// 确定中心点
	FVector EffectCenter = Center;
	if (bUseInstigatorPosition && Context.SpawnerSubsystem)
	{
		EffectCenter = Context.SpawnerSubsystem->GetPlayerLocation();
	}

	// 圆形范围查询
	TArray<FMassEntityHandle> Results;
	Context.SpatialQuery->QueryRadius(EffectCenter, EffectRadius, Results);

	// 对命中的每个 entity 执行子节点
	for (FMassEntityHandle Entity : Results)
	{
		if (Entity.IsSet())
		{
			Context.ResultEntity = Entity;
			Child->Execute(Context);
		}
	}
}
