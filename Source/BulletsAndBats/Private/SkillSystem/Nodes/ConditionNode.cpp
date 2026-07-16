// BNB Skill System — Condition Node Implementation

#include "SkillSystem/Nodes/ConditionNode.h"
#include "SkillSystem/SkillExecutionContext.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "BNB_Mass/EntityBuilders/BNB_CommonFragments.h"
#include "BNB_Mass/Buff/BNB_BuffFragments.h"
#include "MassEntityManager.h"
#include "MassEntityUtils.h"

void UConditionNode::Execute(FSkillExecutionContext& Context)
{
	if (!Context.World)
	{
		return;
	}

	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(*Context.World);

	bool bConditionMet = false;

	switch (ConditionType)
	{
		case EConditionType::HealthPercentBelow:
		{
			const FMassEntityHandle Target = Context.ResultEntity.IsSet()
				? Context.ResultEntity
				: (Context.SpawnerSubsystem ? Context.SpawnerSubsystem->GetPlayerEntity() : FMassEntityHandle());

			if (Target.IsSet() && EntityManager.IsEntityValid(Target))
			{
				const FBNB_CombatStatsFragment* Stats = EntityManager.GetFragmentDataPtr<FBNB_CombatStatsFragment>(Target);
				if (Stats && Stats->MaxHP > 0.f)
				{
					const float HPPercent = (Stats->CurrentHP / Stats->MaxHP) * 100.f;
					bConditionMet = (HPPercent < Param);
				}
			}
			break;
		}
		case EConditionType::HasBuff:
		{
			const FMassEntityHandle Target = Context.ResultEntity.IsSet()
				? Context.ResultEntity
				: (Context.SpawnerSubsystem ? Context.SpawnerSubsystem->GetPlayerEntity() : FMassEntityHandle());

			if (Target.IsSet() && EntityManager.IsEntityValid(Target))
			{
				const FBNB_BuffContainerFragment* Buffs = EntityManager.GetFragmentDataPtr<FBNB_BuffContainerFragment>(Target);
				if (Buffs)
				{
					const EBNB_BuffType CheckType = static_cast<EBNB_BuffType>(static_cast<int32>(Param));
					bConditionMet = Buffs->HasBuff(CheckType);
				}
			}
			break;
		}
		case EConditionType::RandomChance:
		{
			bConditionMet = (FMath::FRand() < Param);
			break;
		}
	}

	if (bConditionMet && TrueNode)
	{
		TrueNode->Execute(Context);
	}
	else if (!bConditionMet && FalseNode)
	{
		FalseNode->Execute(Context);
	}
}
