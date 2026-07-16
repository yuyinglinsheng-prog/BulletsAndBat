// BNB Skill System — Skill Component
// 挂 ASurvivorPawn 的 ActorComponent，管理技能实例、冷却、轮询自动施放

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SkillExecutionContext.h"
#include "SkillComponent.generated.h"

class USkillDataAsset;
struct FSkillExecutionContext;

/**
 * FSkillInstance
 */
USTRUCT()
struct FSkillInstance
{
	GENERATED_BODY()

	TSoftObjectPtr<USkillDataAsset> Asset;
	float CooldownRemaining = 0.f;
};

/**
 * USkillComponent
 *
 * 挂 ASurvivorPawn 的 UActorComponent。
 *
 * 职责：
 *   - 持有技能列表
 *   - 初始化时注入 Mass Subsystem 引用到 Context
 *   - TickComponent 中轮询冷却完毕的自动技能 → 执行节点树
 *   - 提供 AddSkill / RemoveSkill 管理接口
 *
 * 使用 TickComponent 而非 Tick（Actor）：
 *   避免和 Actor 自身 Tick 耦合，可独立控制 tick interval。
 */
UCLASS(Blueprintable, ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BULLETSANDBATS_API USkillComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USkillComponent();

protected:
	//~Begin UActorComponent interface
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	//~End UActorComponent interface

public:
	// ── 初始化 ───────────────────────────────────────
	/** 初始化 Mass Subsystem 引用。在 BeginPlay 或外部调用。 */
	void InitExecutionContext();

	// ── 技能管理 ─────────────────────────────────────
	/** 添加一个技能 */
	UFUNCTION(BlueprintCallable, Category = "Skill")
	void AddSkill(USkillDataAsset* InSkillAsset);

	/** 移除指定 SkillID 的技能 */
	UFUNCTION(BlueprintCallable, Category = "Skill")
	void RemoveSkill(int32 InSkillID);

	/** 升级指定技能（+1 Level，更新 CD） */
	UFUNCTION(BlueprintCallable, Category = "Skill")
	void UpgradeSkill(USkillDataAsset* InSkillAsset);

	/** 获取当前装备的所有技能 DA（供 UpgradeSubsystem 读选项池） */
	const TArray<FSkillInstance>& GetEquippedSkills() const { return AutoSkills; }

	/** 当前可添加技能的最大数量 */
	UFUNCTION(BlueprintPure, Category = "Skill")
	int32 GetMaxSkillSlots() const { return 6; }

	/** 获取 CDO 上的技能模板列表，作为全局武器池（UpgradeSubsystem 读此获取可用新武器） */
	const TArray<TSoftObjectPtr<USkillDataAsset>>& GetInitialSkills() const { return InitialSkills; }

	// ── 访问器 ───────────────────────────────────────
	FSkillExecutionContext& GetContext() { return SkillContext; }

private:
	/** 轮询自动技能，冷却完毕则执行 */
	void TickAutoSkills(float DeltaTime);

	/** 执行一个技能的完整节点树 */
	void ExecuteSkill(USkillDataAsset* Skill);

	// ── 数据 ─────────────────────────────────────────
	UPROPERTY(Transient)
	TObjectPtr<AActor> OwnerActor;

	FSkillExecutionContext SkillContext;

	/** 初始技能列表（Blueprint 中拖 DataAsset 配置） */
	UPROPERTY(EditAnywhere, Category = "Skill")
	TArray<TSoftObjectPtr<USkillDataAsset>> InitialSkills;

	/** 当前装备的自动技能（运行时） */
	UPROPERTY(Transient)
	TArray<FSkillInstance> AutoSkills;
};
