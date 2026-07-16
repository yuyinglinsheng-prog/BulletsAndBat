// BNB Skill System — Cast Area Effect Node
// 范围效果：以目标点为中心，QueryRadius → 遍历 → 对每个命中的 entity 执行子节点

#pragma once

#include "CoreMinimal.h"
#include "BaseSkillEffectNode.h"
#include "CastAreaEffectNode.generated.h"

/**
 * UCastAreaEffectNode
 *
 * 对范围内所有 entity 执行子节点。
 *
 * 典型用法：
 *   CastAreaEffectNode(Range=300, Child=DirectBuffNode(Burning, 5s))
 *   → 对 300 范围内的所有敌人施加燃烧 Buff。
 */
UCLASS()
class BULLETSANDBATS_API UCastAreaEffectNode : public UBaseSkillEffectNode
{
	GENERATED_BODY()

public:
	virtual void Execute(FSkillExecutionContext& Context) override;

	/** 效果半径（世界单位） */
	UPROPERTY(EditAnywhere, Category = "Area")
	float EffectRadius = 300.f;

	/** 中心点。默认使用 Context.ResultLocation 或 Instigator 位置 */
	UPROPERTY(EditAnywhere, Category = "Area")
	FVector Center = FVector::ZeroVector;

	/** 是否以 Instigator 位置为中心 */
	UPROPERTY(EditAnywhere, Category = "Area")
	bool bUseInstigatorPosition = true;

	/** 对每个命中的 entity 执行的子节点 */
	UPROPERTY(EditAnywhere, Instanced, Category = "Area")
	UBaseSkillEffectNode* Child = nullptr;
};
