// BNB Skill System — Repeat Node
// 循环执行子节点 RepeatCount 次

#pragma once

#include "CoreMinimal.h"
#include "BaseSkillEffectNode.h"
#include "RepeatNode.generated.h"

/**
 * URepeatNode
 *
 * 循环执行子节点，按 RepeatCount 次。
 *
 * 典型用法：发射 3 颗追踪弹 → RepeatNode(Count=3, Child=SpawnProjectileNode)。
 */
UCLASS()
class BULLETSANDBATS_API URepeatNode : public UBaseSkillEffectNode
{
	GENERATED_BODY()

public:
	virtual void Execute(FSkillExecutionContext& Context) override;

	/** 循环次数 */
	UPROPERTY(EditAnywhere, Category = "Repeat")
	int32 RepeatCount = 1;

	/** 循环体 */
	UPROPERTY(EditAnywhere, Instanced, Category = "Repeat")
	UBaseSkillEffectNode* Child = nullptr;
};
