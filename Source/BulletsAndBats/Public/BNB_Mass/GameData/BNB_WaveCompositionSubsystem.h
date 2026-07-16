// BNB Mass Entity — Wave Composition Subsystem
// Initialize 时从 UBNB_GameDataSettings 读取 DT_WaveComposition 并缓存
// 提供 波次→组合行 查找 + 加权随机选择敌人类型

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "BNB_Mass/GameData/BNB_GameDataTypes.h"
#include "BNB_WaveCompositionSubsystem.generated.h"

class UBNB_EntityCombatSubsystem;

/**
 * UBNB_WaveCompositionSubsystem
 *
 * 纯缓存，不需要 Tick。
 *
 * 职责：
 *   - Initialize() 加载 DT_WaveComposition，存入按 WaveMin 排序的数组
 *   - FindComposition(Wave) → 返回该波次对应的组合行
 *   - PickRandomEnemyType(Wave, CombatSubsystem) → 加权随机选择，自动过滤未解锁类型
 *   - GetAllEnemyTypes() → 返回组合表中出现的所有敌人类型（供统计存活数用）
 */
UCLASS()
class BULLETSANDBATS_API UBNB_WaveCompositionSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// ── USubsystem interface ──────────────────────────
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ── 单例 ───────────────────────────────────────────
	static UBNB_WaveCompositionSubsystem* Get(TNotNull<const UWorld*> World);

	/** 根据波次查找对应的组合行。无匹配行返回 nullptr */
	const FBNB_WaveCompositionRow* FindComposition(int32 Wave) const;

	/**
	 * 加权随机选择一个敌人类型。
	 *
	 * @param Wave          当前波次
	 * @param CombatSubsystem 用于检查 FirstAppearanceWave
	 * @return 选中的 EnemyType。组合表为空或无可选类型时返回 MetaType.Enemy（fallback）
	 */
	FGameplayTag PickRandomEnemyType(int32 Wave, const UBNB_EntityCombatSubsystem* CombatSubsystem) const;

private:
	void LoadCompositionTable(UDataTable* DT);

	/** 按 WaveMin 升序排列的组合行数组 */
	TArray<FBNB_WaveCompositionRow> CompositionData;
};
