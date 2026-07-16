// BNB Skill System — Composite Node
// 顺序执行子节点的组合节点

#pragma once

#include "CoreMinimal.h"
#include "BaseSkillEffectNode.h"
#include "SkillEffectCompositeNode.generated.h"

/**
 * USkillEffectCompositeNode
 *
 * 顺序执行所有子节点。
 * 子节点通过 Children 数组添加，按索引顺序执行。
 *
 * 典型用法：SkillDataAsset 的 EffectRoot 即此节点。
 *   子节点：QueryEnemyNode → SpawnProjectileNode
 *   → CompositeNode 先查目标，再发射投射物。
 */
UCLASS()
class BULLETSANDBATS_API USkillEffectCompositeNode : public UBaseSkillEffectNode
{
	GENERATED_BODY()

public:
	virtual void Execute(FSkillExecutionContext& Context) override;

	/** 子节点列表，按顺序执行 */
	UPROPERTY(EditAnywhere, Instanced, Category = "Composite")
	TArray<UBaseSkillEffectNode*> Children;
};
