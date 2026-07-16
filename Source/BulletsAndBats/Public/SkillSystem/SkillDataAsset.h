// BNB Skill System — Skill Data Asset
// 一个技能的定义：包含元数据、冷却、效果节点树

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SkillDataAsset.generated.h"

class UBaseSkillEffectNode;

/**
 * 每级技能数据（伤害缩放系数 / CD 缩放系数 / 额外投射物数）
 *
 * 索引 0 对应 Lv1，7 级时 LevelScaling 至少需要 7 个元素。
 */
USTRUCT(BlueprintType)
struct BULLETSANDBATS_API FSkillLevelData
{
	GENERATED_BODY()

	/** 伤害缩放（1.0 = 基准，1.5 = 150%） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	float DamageScale = 1.f;

	/** CD 缩放（1.0 = 基准，0.85 = 85%） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	float CooldownScale = 1.f;

	/** 额外投射物数 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	int32 ExtraProjectiles = 0;
};

/**
 * USkillDataAsset
 *
 * 技能的 DataAsset 定义。
 *
 * 使用方式：
 *   1. Content Browser → 右键 → Miscellaneous → Data Asset → 选择此类型
 *   2. 填写 SkillID、DisplayName、CooldownTime
 *   3. 在 EffectRoot 的 Detail 面板中组合节点树
 *
 * 节点树示例（火球技能 "101"）：
 *   CompositeNode
 *   ├── QueryEnemyNode (Nearest, Range=2000)
 *   └── SpawnProjectileNode (SkillID=101, Speed=1500, LifeSpan=3)
 */
UCLASS(BlueprintType)
class BULLETSANDBATS_API USkillDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	//~Begin UPrimaryDataAsset interface
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
	//~End UPrimaryDataAsset interface

	/** 技能 ID（对应 DT_SkillEffects 中的行名） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	int32 SkillID = 0;

	/** 显示名（UI 用） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	FText DisplayName;

	/** 冷却时间（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	float CooldownTime = 1.f;

	/** 是否自动施放（TickComponent 轮询冷却） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	bool bAutoCast = true;

	/** 效果节点树根（顺序执行子节点） */
	UPROPERTY(EditAnywhere, Instanced, Category = "Effects")
	UBaseSkillEffectNode* EffectRoot = nullptr;

	// ── 等级系统 ────────────────────────────────────

	/** 当前等级（1~MaxLevel，运行时修改） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Level")
	int32 CurrentLevel = 1;

	/** 最大等级（7 级满，超武进化版可设更高或替换为新的 DataAsset） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Level")
	int32 MaxLevel = 7;

	/** 每级数据。索引 0 = Lv1，数组长度应 >= MaxLevel */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Level")
	TArray<FSkillLevelData> LevelData;

	// ── 图标 ──────────────────────────────────────────

	/** 武器图标（UI 用） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|UI")
	TSoftObjectPtr<UTexture2D> Icon;
};
