// BNB Skill System — Composite Node Implementation

#include "SkillSystem/Nodes/SkillEffectCompositeNode.h"
#include "SkillSystem/SkillExecutionContext.h"

void USkillEffectCompositeNode::Execute(FSkillExecutionContext& Context)
{
	for (int32 i = 0; i < Children.Num(); ++i)
	{
		UBaseSkillEffectNode* Child = Children[i];
		if (Child)
		{
			Child->Execute(Context);
		}
	}
}
