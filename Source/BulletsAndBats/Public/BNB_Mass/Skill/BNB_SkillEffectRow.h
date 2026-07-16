// BNB Mass Entity — Skill Effect Row (DataTable)
// DT_SkillEffects 的行结构：SkillID → 伤害/Buff/治疗配置
// 策划在编辑器中创建 DataTable 资产，行名即为 SkillID

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "BNB_Mass/Buff/BNB_BuffFragments.h"
#include "BNB_SkillEffectRow.generated.h"

/**
 * DT_SkillEffects 的每一行。
 *
 * 行名（RowName）= SkillID 的数字字符串，如 "101"。
 *
 * 使用方式：
 *   UDataTable* DT = LoadObject<UDataTable>(...);
 *   FBNB_SkillEffectRow* Row = DT->FindRow<FBNB_SkillEffectRow>(FName("101"), TEXT(""));
 */
USTRUCT(BlueprintType)
struct BULLETSANDBATS_API FBNB_SkillEffectRow : public FTableRowBase
{
	GENERATED_BODY()

	/** 直接伤害值（扣 HP）。≥ 0 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Effect")
	float Damage = 0.f;

	/** 附加的 Buff 类型 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Effect")
	EBNB_BuffType BuffType = EBNB_BuffType::None;

	/** Buff 持续时间（秒）。0 = 无 Buff */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Effect|Buff")
	float BuffDuration = 0.f;

	/** Buff DoT Tick 间隔（秒）。0 = 非 DoT */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Effect|Buff")
	float BuffTickInterval = 0.f;

	/** Buff 参数（伤害/减速百分比等） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Effect|Buff")
	float BuffParam = 0.f;

	/** 治疗量（加 HP） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Effect")
	float HealAmount = 0.f;
};
