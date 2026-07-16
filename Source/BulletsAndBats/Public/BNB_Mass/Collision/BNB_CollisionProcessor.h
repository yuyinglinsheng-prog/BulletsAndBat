// BNB Mass Entity — Collision Processor

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "MassCommonFragments.h"
#include "MassCommonTypes.h"
#include "BNB_CollisionProcessor.generated.h"

/**
 * UBNB_CollisionProcessor
 *
 * 检测 Enemy Entity ↔ PlayerEntity 碰撞（Entity↔Entity，通过空间哈希网格）。
 * 命中时写入 PlayerEntity 的 FBNB_SkillEffectEventFragment → Signal → SkillEffectProcessor。
 *
 * 旧 Actor Interest 路径已保留在 #if 0 中（将来可用于非战斗碰撞检测）。
 */
UCLASS()
class BULLETSANDBATS_API UBNB_CollisionProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UBNB_CollisionProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery EntityQuery;
};
