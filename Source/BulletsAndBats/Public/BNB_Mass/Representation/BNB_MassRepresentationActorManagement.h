// BNB Mass Entity — Custom Actor Management (No Collision)

#pragma once

#include "CoreMinimal.h"
#include "MassRepresentationActorManagement.h"
#include "BNB_MassRepresentationActorManagement.generated.h"

/**
 * UBNB_MassRepresentationActorManagement
 *
 * 覆盖 SetActorEnabled，不启用碰撞。
 * BNB 项目使用空间哈希系统处理 Entity 间碰撞，
 * Mass 生成的 Actor/Character 仅负责渲染与动画，不需要物理碰撞。
 */
UCLASS()
class BULLETSANDBATS_API UBNB_MassRepresentationActorManagement : public UMassRepresentationActorManagement
{
	GENERATED_BODY()

public:
	virtual void SetActorEnabled(const EMassActorEnabledType EnabledType, AActor& Actor, const int32 EntityIdx, FMassCommandBuffer& CommandBuffer) const override;

	virtual void OnPreActorSpawn(const FMassActorSpawnRequestHandle& SpawnRequestHandle, FConstStructView SpawnRequest, TSharedRef<FMassEntityManager> EntityManager) const override;

	virtual EMassActorSpawnRequestAction OnPostActorSpawn(const FMassActorSpawnRequestHandle& SpawnRequestHandle, FConstStructView SpawnRequest, TSharedRef<FMassEntityManager> EntityManager) const override;
};
