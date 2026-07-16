// BNB Skill System — Direct Buff Node Implementation

#include "SkillSystem/Nodes/DirectBuffNode.h"
#include "SkillSystem/SkillExecutionContext.h"
#include "BNB_Mass/Buff/BNB_BuffFragments.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "MassEntityManager.h"
#include "MassEntityUtils.h"

void UDirectBuffNode::Execute(FSkillExecutionContext& Context)
{
	if (BuffType == EBNB_BuffType::None || !Context.World)
	{
		return;
	}

	// 构建目标列表
	TArray<FMassEntityHandle> Targets;
	if (bApplyToAllContextEntities)
	{
		Targets = Context.ResultEntities;
	}
	else if (Context.ResultEntity.IsSet())
	{
		Targets.Add(Context.ResultEntity);
	}
	else
	{
		// 无目标，可能是自身增益技能 → 对 PlayerEntity 施加
		if (Context.SpawnerSubsystem)
		{
			Targets.Add(Context.SpawnerSubsystem->GetPlayerEntity());
		}
	}

	if (Targets.Num() == 0)
	{
		return;
	}

	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(*Context.World);

	for (const FMassEntityHandle& Target : Targets)
	{
		if (!Target.IsSet() || !EntityManager.IsEntityValid(Target))
		{
			continue;
		}

		FBNB_BuffContainerFragment* BuffContainer = EntityManager.GetFragmentDataPtr<FBNB_BuffContainerFragment>(Target);
		if (BuffContainer)
		{
			BuffContainer->AddBuff(BuffType, Duration, TickInterval, EffectValue);
		}
	}
}
