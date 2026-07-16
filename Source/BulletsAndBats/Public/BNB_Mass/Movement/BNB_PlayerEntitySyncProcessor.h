// BNB Mass Entity — Player Entity Sync Processor
// 每帧从 PlayerActor 同步位置+旋转到 PlayerEntity（Proxy Entity）的 FTransformFragment。
// 必须在所有读 PlayerEntity 位置的 Processor 之前执行。

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "MassCommonTypes.h"
#include "BNB_PlayerEntitySyncProcessor.generated.h"

/**
 * UBNB_PlayerEntitySyncProcessor
 *
 * 单实体 Processor —— 只操作 SpawnerSubsystem 持有的 PlayerEntity。
 * ConfigureQueries 注册 FTransformFragment 确保 Processor 被 Mass 框架调度执行，
 * Execute 中通过 EntityManager.GetFragmentDataPtr 直接写位置和旋转。
 *
 * 执行顺序：Movement 组内最早。
 * SpatialHashBuilderProcessor 通过 ExecuteAfter 保证在此 Processor 之后运行。
 */
UCLASS()
class BULLETSANDBATS_API UBNB_PlayerEntitySyncProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UBNB_PlayerEntitySyncProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery EntityQuery;
};
