// BNB Mass Entity — Projectile Collision Processor
// 检测投射物 ↔ 可命中 Entity（Enemy / Player）碰撞
// 使用共享空间哈希网格做近邻查询
// 命中时写入目标 Entity 的 FBNB_SkillEffectEventFragment

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "MassCommonTypes.h"
#include "BNB_ProjectileCollisionProcessor.generated.h"

/**
 * UBNB_ProjectileCollisionProcessor
 *
 * EntityQuery：FBNB_ProjectileFragment(RO) + FTransformFragment(RO)。
 *
 * 执行顺序：Movement 组，Builder 之后、Move 之后。
 *
 * 碰撞逻辑：
 *   1. 读共享空间哈希网格
 *   2. 每个投射物通过 HandleToIndex 查自己的 GridIndex
 *   3. ForEachInNearbyCells 遍历邻居
 *   4. 过滤：不是自己、不是投射物（通过查 CombatStats 判断）
 *   5. 命中 → TryAdd(SkillID, SourceSerial) 到目标 SkillEffectEventFragment
 *   6. 非穿透投射物 → 销毁（穿透继续飞）
 */
UCLASS()
class BULLETSANDBATS_API UBNB_ProjectileCollisionProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UBNB_ProjectileCollisionProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery EntityQuery;
};
