// BNB Skill System — Repeat Node Implementation

#include "SkillSystem/Nodes/RepeatNode.h"
#include "SkillSystem/SkillExecutionContext.h"

void URepeatNode::Execute(FSkillExecutionContext& Context)
{
	if (!Child)
	{
		return;
	}

	for (int32 i = 0; i < RepeatCount; ++i)
	{
		Child->Execute(Context);
	}
}
