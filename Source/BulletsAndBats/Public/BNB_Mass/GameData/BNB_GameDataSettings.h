// BNB Mass Entity — Game Data Settings (Project Settings)
// 在 Project Settings → Game → BNB Game Data 中配置所有 DataTable 路径

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "BNB_GameDataSettings.generated.h"

/**
 * UBNB_GameDataSettings
 *
 * 统一的游戏数据配置入口，放在 Project Settings → Game → BNB Game Data。
 *
 * DataTable：
 *   DT_EntityCombat      → UBNB_EntityCombatSubsystem 缓存
 *   DT_EntityVisual      → UBNB_RepresentationSubsystem 注册 Mesh
 *   DT_SkillEffects      → UBNB_SkillEffectSubsystem 缓存
 *   DT_WaveComposition   → UBNB_WaveCompositionSubsystem 缓存
 *
 * Difficulty Curves：
 *   可选 UCurveFloat 资产，X=波次 Y=倍率。不填则回退到默认线性公式。
 */
UCLASS(Config = Game, defaultconfig, meta = (DisplayName = "BNB Game Data"))
class BULLETSANDBATS_API UBNB_GameDataSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// ── DataTable 路径 ─────────────────────────────────

	/** DT_EntityCombat DataTable 路径（战斗属性：HP / 攻击力 / 防御 / 经验 / 移动速度） */
	UPROPERTY(EditAnywhere, Config, Category = "Tables", meta = (AllowedClasses = "/Script/Engine.DataTable"))
	FSoftObjectPath EntityCombatTable;

	/** DT_EntityVisual DataTable 路径（可视化：Mesh / Actor模板 / 碰撞半径 / LOD 距离） */
	UPROPERTY(EditAnywhere, Config, Category = "Tables", meta = (AllowedClasses = "/Script/Engine.DataTable"))
	FSoftObjectPath EntityVisualTable;

	/** DT_SkillEffects DataTable 路径（技能效果：伤害 / Buff / 治疗） */
	UPROPERTY(EditAnywhere, Config, Category = "Tables", meta = (AllowedClasses = "/Script/Engine.DataTable"))
	FSoftObjectPath SkillEffectTable;

	/** DT_WaveComposition DataTable 路径（波次敌人组合权重） */
	UPROPERTY(EditAnywhere, Config, Category = "Tables", meta = (AllowedClasses = "/Script/Engine.DataTable"))
	FSoftObjectPath WaveCompositionTable;

	// ── 难度曲线（可选，不填=线性公式回退）────────────

	/** 敌人总数曲线：X=波次, Y=目标敌人数量。不填=BaseEnemyCount + Wave * Increment */
	UPROPERTY(EditAnywhere, Config, Category = "Difficulty", meta = (AllowedClasses = "/Script/Engine.CurveFloat"))
	FSoftObjectPath EnemyCountCurve;

	/** 敌人 HP 倍率曲线：X=波次, Y=乘法系数 */
	UPROPERTY(EditAnywhere, Config, Category = "Difficulty", meta = (AllowedClasses = "/Script/Engine.CurveFloat"))
	FSoftObjectPath EnemyHPModifierCurve;

	/** 敌人攻击力倍率曲线 */
	UPROPERTY(EditAnywhere, Config, Category = "Difficulty", meta = (AllowedClasses = "/Script/Engine.CurveFloat"))
	FSoftObjectPath EnemyAttackModifierCurve;

	/** 敌人移动速度倍率曲线 */
	UPROPERTY(EditAnywhere, Config, Category = "Difficulty", meta = (AllowedClasses = "/Script/Engine.CurveFloat"))
	FSoftObjectPath EnemySpeedModifierCurve;

	/** 生成速率曲线：X=波次, Y=每 Tick 最大生成数 */
	UPROPERTY(EditAnywhere, Config, Category = "Difficulty", meta = (AllowedClasses = "/Script/Engine.CurveFloat"))
	FSoftObjectPath SpawnRateCurve;

	/** 经验倍率曲线：X=波次, Y=经验乘法系数 */
	UPROPERTY(EditAnywhere, Config, Category = "Difficulty", meta = (AllowedClasses = "/Script/Engine.CurveFloat"))
	FSoftObjectPath XPModifierCurve;

	/** 波次间隔曲线：X=波次, Y=间隔秒数。不填=WaveIntervalSeconds */
	UPROPERTY(EditAnywhere, Config, Category = "Difficulty", meta = (AllowedClasses = "/Script/Engine.CurveFloat"))
	FSoftObjectPath WaveIntervalCurve;

	// ── 空间哈希 ───────────────────────────────────────

	/** 空间哈希网格 Cell 边长（世界单位），决定空间查询精度和性能。Entity 直径超过此值将进入溢出列表 */
	UPROPERTY(EditAnywhere, Config, Category = "Spatial", meta = (ClampMin = "50.0", ClampMax = "1000.0"))
	float SpatialCellSize = 160.f;

	// ── UDeveloperSettings interface ────────────────────
	virtual FName GetCategoryName() const override
	{
		return FName("Game");
	}
	virtual FName GetSectionName() const override
	{
		return FName("BNB Game Data");
	}

#if WITH_EDITOR
	virtual FText GetSectionText() const override
	{
		return NSLOCTEXT("BNB", "BNBGameDataSettings", "BNB Game Data");
	}
	virtual FText GetSectionDescription() const override
	{
		return NSLOCTEXT("BNB", "BNBGameDataSettingsDesc",
			"配置 DT_EntityCombat、DT_EntityVisual、DT_SkillEffects 三个 DataTable 的路径。\n"
			"运行时由对应 Subsystem 读取并缓存。");
	}
#endif
};
