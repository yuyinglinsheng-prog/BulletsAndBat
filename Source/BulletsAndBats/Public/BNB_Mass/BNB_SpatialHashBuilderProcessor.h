// BNB Mass Entity — Spatial Hash Updater Processor
// 每帧增量更新空间哈希网格：新增 entity → Add，移动 entity → Move

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "MassCommonFragments.h"
#include "MassCommonTypes.h"
#include "BNB_SpatialHashBuilderProcessor.generated.h"

struct FBNB_GridCellLocationFragment;

/**
 * UBNB_SpatialHashBuilderProcessor
 *
 * 执行顺序：Movement 组内，所有消费者之前。
 *
 * 每帧 ForEachEntityChunk：
 *   - 首次遇到的 entity（bInGrid==false）→ Subsystem->AddToGrid
 *   - 已注册的 entity → 比较新旧位置，变化时 Subsystem->MoveInGrid
 *   - 更新 FBNB_GridCellLocationFragment 记录当前位置/半径
 *
 * 不再做全量 Reset + Build，网格由 Subsystem 终身持有。
 */
UCLASS()
class BULLETSANDBATS_API UBNB_SpatialHashBuilderProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UBNB_SpatialHashBuilderProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery EntityQuery;

	/** 空间哈希 Cell 大小 */
	static constexpr float CellSize = 160.f;

	/** 位置变化阈值（平方），小于此值不触发 Move（减少无效更新） */
	static constexpr float MoveEpsilonSq = 1.f;
};
