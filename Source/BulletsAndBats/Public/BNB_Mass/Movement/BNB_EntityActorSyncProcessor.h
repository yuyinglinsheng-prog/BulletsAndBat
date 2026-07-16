// BNB Mass Entity — Entity-to-Actor Transform Sync Processor
// 每帧将 Entity 的 FTransformFragment 同步到对应的 Actor（Character），
// 解决 Mass 驱动移动时 Actor 实例位置不更新的问题。
//
// 引擎的 UMassUpdateISMProcessor 每帧同步 Entity→ISM 的 Transform，
// 但对 Actor/Character 只在 LOD 切换时 TeleportActor 一次。
// 本 Processor 补齐 Entity→Actor 的持续同步。

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "MassCommonTypes.h"
#include "BNB_EntityActorSyncProcessor.generated.h"

/**
 * UBNB_EntityActorSyncProcessor
 *
 * 执行顺序：UpdateWorldFromMass 组，在 Movement 组之后。
 * 此时 FTransformFragment + FMassVelocityFragment 已被更新完毕。
 *
 * EntityQuery：
 *   - FTransformFragment（ReadOnly）—— 读 Entity 当前的位置和朝向
 *   - FMassVelocityFragment（ReadOnly）—— 读 Entity 当前速度，喂给 CharacterMovementComponent 驱动动画
 *   - FMassActorFragment（ReadWrite）—— 拿 Actor 指针
 *
 * 对 ACharacter（Enemy）：更新 CharacterMovementComponent->Velocity（驱动动画蓝图）+ SetActorLocation + AddMovementInput
 * 对 PlayerEntity Proxy：位置同步到真正的 PlayerPawn，从对象池获取独立 Controller，与 Enemy 同方式驱动动画
 * 对普通 AActor：直接 SetActorLocationAndRotation
 */
UCLASS()
class BULLETSANDBATS_API UBNB_EntityActorSyncProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UBNB_EntityActorSyncProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery EntityQuery;

	/** PlayerEntity Proxy 特殊处理：不依赖 chunk query，直接走 FMassActorFragment 拿 Actor */
	void SyncPlayerProxy(FMassEntityManager& EntityManager, FMassEntityHandle PlayerEntity, class UBNB_SpawnerSubsystem* Spawner) const;
};
