// BNB Skill System — Base Skill Effect Node
// 所有技能效果节点的抽象基类
// 继承 UObject（非 Mass Processor），通过 SkillExecutionContext 操作 Mass

#pragma once

#include "CoreMinimal.h"
#include "BaseSkillEffectNode.generated.h"

struct FSkillExecutionContext;

/**
 * UBaseSkillEffectNode
 *
 * 技能效果节点的抽象基类。
 *
 * 子类必须实现：
 *   - Execute(Context) — 执行节点逻辑
 *
 * 使用 EditInlineNew，可在 DataAsset 的 Details 面板中嵌入子类的 UPROPERTY。
 *
 * 节点不依赖 Mass Processor，只通过 Context 中的 Subsystem 引用操作 Mass。
 */
UCLASS(Abstract, EditInlineNew, DefaultToInstanced)
class BULLETSANDBATS_API UBaseSkillEffectNode : public UObject
{
	GENERATED_BODY()

public:
	/**
	 * 执行节点逻辑。
	 * 子类重写此方法，通过 Context 读写 Mass Subsystem。
	 *
	 * @param Context 执行上下文（Subsystem 引用 + 上层节点结果）
	 */
	virtual void Execute(FSkillExecutionContext& Context) {}

	/** 调试用节点名（编辑器中显示） */
	UPROPERTY(EditAnywhere, Category = "Debug")
	FString NodeName;
};
