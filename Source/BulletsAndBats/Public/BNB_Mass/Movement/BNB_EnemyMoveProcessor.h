// BNB Mass Entity — Enemy Move Processor

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "MassCommonFragments.h"
#include "BNB_EnemyMoveProcessor.generated.h"

/**
 * UBNB_EnemyMoveProcessor
 *
 * 每帧读取实体的基础速度、修正因子和当前位置，
 * 计算朝玩家方向的瞬时速度并写入 FMassVelocityFragment。
 *
 * 移动管线：
 *   本 Processor 写 FMassVelocityFragment
 *     → UMassApplyMovementProcessor（引擎自带）读 Velocity → 更新 FTransformFragment
 *       → ISM / Actor / Character 各自同步位置
 *
 * 本 Processor 不依赖战斗系统的任何类，只读 Fragment 数据。
 */
UCLASS()
class BULLETSANDBATS_API UBNB_EnemyMoveProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UBNB_EnemyMoveProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery EntityQuery;
};
