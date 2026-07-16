// BNB Skill System — Query Enemy Node
// 空间查询节点：从共享哈希中按条件选出 entity

#pragma once

#include "CoreMinimal.h"
#include "BaseSkillEffectNode.h"
#include "GameplayTagContainer.h"
#include "QueryEnemyNode.generated.h"

/**
 * EQueryType
 *
 * Nearest   — 范围查询 + 距离排序，取最近
 * Random    — 范围查询，随机选
 * AllInRange— 范围查询，全部放入 ResultEntities
 */
UENUM()
enum class EQueryType : uint8
{
	Nearest,
	Random,
	AllInRange,
};

/**
 * UQueryEnemyNode
 *
 * 从 UBNB_SpatialQuerySubsystem 的共享空间哈希网格中查询 entity。
 *
 * 查询结果写入 Context：
 *   - Nearest / Random → Context.ResultEntity
 *   - AllInRange        → Context.ResultEntities
 *
 * 使用 QueryRadius 做圆形范围查询。
 */
UCLASS()
class BULLETSANDBATS_API UQueryEnemyNode : public UBaseSkillEffectNode
{
	GENERATED_BODY()

public:
	virtual void Execute(FSkillExecutionContext& Context) override;

	/** 查询方式 */
	UPROPERTY(EditAnywhere, Category = "Query")
	EQueryType QueryType = EQueryType::Nearest;

	/** 查询半径（世界单位）。0 = 不限制距离 */
	UPROPERTY(EditAnywhere, Category = "Query")
	float SearchRange = 2000.f;

	/** 过滤目标的 MetaTypeTag */
	UPROPERTY(EditAnywhere, Category = "Query")
	FGameplayTag MetaTypeFilter;

	/** 最多返回几个（AllInRange 时生效） */
	UPROPERTY(EditAnywhere, Category = "Query", meta = (ClampMin = "1"))
	int32 MaxResults = 10;

	/** 查询原点 */
	UPROPERTY(EditAnywhere, Category = "Query")
	FVector SearchCenter = FVector::ZeroVector;

	/** 是否以 Instigator（Context 中的 player）位置作为查询原点 */
	UPROPERTY(EditAnywhere, Category = "Query")
	bool bUseInstigatorPosition = true;
};
