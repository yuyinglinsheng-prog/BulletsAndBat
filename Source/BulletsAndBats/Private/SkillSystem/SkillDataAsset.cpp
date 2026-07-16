// BNB Skill System — Skill Data Asset Implementation

#include "SkillSystem/SkillDataAsset.h"
#include "SkillSystem/Nodes/BaseSkillEffectNode.h"

FPrimaryAssetId USkillDataAsset::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("SkillDataAsset"), FName(*FString::Printf(TEXT("%d"), SkillID)));
}
