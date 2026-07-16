// BNB Mass Entity — Shared Signal Name Constants
// Unity Build 安全：inline namespace 变量定义在头文件中，多个 cpp include 不会冲突

#pragma once

#include "CoreMinimal.h"

namespace BNB::Mass::Signals
{
	inline const FName SkillHitReceived(TEXT("BNB.SkillHitReceived"));
	inline const FName Death(TEXT("BNB.Death"));
	inline const FName PlayerLevelUp(TEXT("BNB.PlayerLevelUp"));
}
