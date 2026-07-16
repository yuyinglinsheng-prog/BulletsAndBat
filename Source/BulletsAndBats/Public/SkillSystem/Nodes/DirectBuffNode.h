// BNB Skill System — Direct Buff Node
// 直接对目标 entity 施加 Buff（不走 Signal / SkillEffectProcessor）

#pragma once

#include "CoreMinimal.h"
#include "BaseSkillEffectNode.h"
#include "BNB_Mass/Buff/BNB_BuffFragments.h"
#include "DirectBuffNode.generated.h"

/**
 * UDirectBuffNode
 *
 * 直接写 entity 的 FBNB_BuffContainerFragment。
 * 不走 Signal → SkillEffectProcessor 路径 —— 用于自身增益或无目标技能。
 *
 * TargetMode：
 *   - ContextEntity → 对 Context.ResultEntity 施加
 *   - AllContextEntities → 对 Context.ResultEntities 全部施加
 */
UCLASS()
class BULLETSANDBATS_API UDirectBuffNode : public UBaseSkillEffectNode
{
	GENERATED_BODY()

public:
	virtual void Execute(FSkillExecutionContext& Context) override;

	/** Buff 类型 */
	UPROPERTY(EditAnywhere, Category = "Buff")
	EBNB_BuffType BuffType = EBNB_BuffType::None;

	/** 持续时间（秒） */
	UPROPERTY(EditAnywhere, Category = "Buff")
	float Duration = 3.f;

	/** DoT Tick 间隔（秒）。0 = 非 DoT */
	UPROPERTY(EditAnywhere, Category = "Buff")
	float TickInterval = 0.f;

	/** 效果参数（伤害/减速百分比等） */
	UPROPERTY(EditAnywhere, Category = "Buff")
	float EffectValue = 0.f;

	/** 是否对 Context.ResultEntities 全部施加 */
	UPROPERTY(EditAnywhere, Category = "Buff")
	bool bApplyToAllContextEntities = false;
};
