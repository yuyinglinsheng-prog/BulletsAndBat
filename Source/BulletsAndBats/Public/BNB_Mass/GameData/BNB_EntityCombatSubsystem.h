// BNB Mass Entity — Entity Combat Subsystem
// 主线程初始化时从 UBNB_GameDataSettings 读取 DT_EntityCombat 并缓存
// Tag 继承在 Initialize 时一次性摊平，运行时 O(1) 精确查找，零回退开销

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "BNB_Mass/GameData/BNB_GameDataTypes.h"
#include "BNB_EntityCombatSubsystem.generated.h"

/**
 * UBNB_EntityCombatSubsystem
 *
 * 职责：
 *   - Initialize() 时加载 DT_EntityCombat
 *   - 遍历所有行，按 Tag 层级摊平字段继承
 *   - 提供 O(1) 只读查表
 *
 * 不需要 Tick，纯缓存。
 * 战斗数值和可视化分离，调平衡时不需要打开可视化配置表。
 */
UCLASS()
class BULLETSANDBATS_API UBNB_EntityCombatSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// ── USubsystem interface ──────────────────────────
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ── 单例 ───────────────────────────────────────────
	static UBNB_EntityCombatSubsystem* Get(TNotNull<const UWorld*> World);

	// ── 查询 API ───────────────────────────────────────

	/** O(1) 查表。Tag 已在 Initialize 时摊平。 */
	const FBNB_EntityCombatRow* FindCombatData(FGameplayTag MetaTypeTag) const;

private:
	/** 加载 DataTable 并摊平 Tag 继承 */
	void LoadCombatTable(UDataTable* DT);

	/** MetaTypeTag → 战斗属性（已摊平，无继承缺口） */
	TMap<FGameplayTag, FBNB_EntityCombatRow> CombatDataMap;
};
