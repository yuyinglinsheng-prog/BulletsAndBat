// BNB Skill System — Condition Node
// 条件分支：评估条件 → 执行 TrueNode 或 FalseNode

#pragma once

#include "CoreMinimal.h"
#include "BaseSkillEffectNode.h"
#include "ConditionNode.generated.h"

/**
 * EConditionType
 */
UENUM()
enum class EConditionType : uint8
{
	HealthPercentBelow,  // 生命百分比低于阈值
	HasBuff,             // 拥有指定 Buff
	RandomChance,        // 随机概率
};

/**
 * UConditionNode
 *
 * 评估指定条件，执行 TrueNode 或 FalseNode。
 *
 * 典型用法：
 *   ConditionNode(HealthPercentBelow 30%, TrueNode=DirectBuff...)
 *   → HP 低于 30% 时执行 TrueNode。
 */
UCLASS()
class BULLETSANDBATS_API UConditionNode : public UBaseSkillEffectNode
{
	GENERATED_BODY()

public:
	virtual void Execute(FSkillExecutionContext& Context) override;

	/** 条件类型 */
	UPROPERTY(EditAnywhere, Category = "Condition")
	EConditionType ConditionType = EConditionType::HealthPercentBelow;

	/** 参数（百分比阈值 0-100、随机概率 0-1、Buff 类型枚举值） */
	UPROPERTY(EditAnywhere, Category = "Condition")
	float Param = 50.f;

	/** 条件为真时执行的子节点 */
	UPROPERTY(EditAnywhere, Instanced, Category = "Condition")
	UBaseSkillEffectNode* TrueNode = nullptr;

	/** 条件为假时执行的子节点（可选） */
	UPROPERTY(EditAnywhere, Instanced, Category = "Condition")
	UBaseSkillEffectNode* FalseNode = nullptr;
};
