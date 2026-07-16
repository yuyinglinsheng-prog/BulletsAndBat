// BNB Mass Entity — Projectile Move Processor
// 每帧移动所有投射物：Position += Velocity * DT，LifeSpan 倒计时，过期销毁

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "MassCommonTypes.h"
#include "BNB_ProjectileMoveProcessor.generated.h"

/**
 * UBNB_ProjectileMoveProcessor
 *
 * EntityQuery：FBNB_ProjectileFragment + FMassVelocityFragment + FTransformFragment。
 *
 * 执行顺序：Movement 组，Builder 之后、Collision 之前。
 *
 * 不依赖 ApplyMovement——自己在 Execute 中写 FTransformFragment。
 */
UCLASS()
class BULLETSANDBATS_API UBNB_ProjectileMoveProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UBNB_ProjectileMoveProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery EntityQuery;
};
