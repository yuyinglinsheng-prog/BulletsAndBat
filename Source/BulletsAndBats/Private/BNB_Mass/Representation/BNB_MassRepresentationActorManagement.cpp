// BNB Mass Entity — Custom Actor Management Implementation

#include "BNB_Mass/Representation/BNB_MassRepresentationActorManagement.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "BNB_Mass/Spawner/BNB_AIControllerPool.h"
#include "MassRepresentationTypes.h"
#include "MassEntityManager.h"
#include "MassEntityView.h"
#include "MassActorSubsystem.h"
#include "MassActorSpawnerSubsystem.h"
#include "MassCommandBuffer.h"
#include "GameFramework/Character.h"
#include "AIController.h"
#include "Engine/World.h"

void UBNB_MassRepresentationActorManagement::SetActorEnabled(const EMassActorEnabledType EnabledType, AActor& Actor, const int32 EntityIdx, FMassCommandBuffer& CommandBuffer) const
{
	const bool bEnabled = EnabledType != EMassActorEnabledType::Disabled;

	if (Actor.IsActorTickEnabled() != bEnabled)
	{
		Actor.SetActorTickEnabled(bEnabled);
	}
}

void UBNB_MassRepresentationActorManagement::OnPreActorSpawn(const FMassActorSpawnRequestHandle& SpawnRequestHandle, FConstStructView SpawnRequest, TSharedRef<FMassEntityManager> EntityManager) const
{
	const FMassActorSpawnRequest& Request = SpawnRequest.Get<const FMassActorSpawnRequest>();

	// 回收旧 Character 的 Controller 到对象池
	// 旧 Actor 通过 Entity 的 FMassActorFragment 获取（SpawnRequest.SpawnedActor 此时为空）
	{
		const FMassEntityView EntityView(*EntityManager, Request.MassAgent);
		const FMassActorFragment& ActorInfo = EntityView.GetFragmentData<FMassActorFragment>();
		if (const ACharacter* OldCharacter = Cast<ACharacter>(ActorInfo.Get()))
		{
			if (AController* OldController = OldCharacter->GetController())
			{
				if (UWorld* World = OldCharacter->GetWorld())
				{
					if (UBNB_SpawnerSubsystem* Spawner = World->GetSubsystem<UBNB_SpawnerSubsystem>())
					{
						if (UBNB_AIControllerPool* Pool = Spawner->GetAIControllerPool())
						{
							Pool->Release(Cast<AAIController>(OldController));
						}
					}
				}
			}
		}
	}

	Super::OnPreActorSpawn(SpawnRequestHandle, SpawnRequest, EntityManager);
}

EMassActorSpawnRequestAction UBNB_MassRepresentationActorManagement::OnPostActorSpawn(const FMassActorSpawnRequestHandle& SpawnRequestHandle, FConstStructView SpawnRequest, TSharedRef<FMassEntityManager> EntityManager) const
{
	const EMassActorSpawnRequestAction Result = Super::OnPostActorSpawn(SpawnRequestHandle, SpawnRequest, EntityManager);

	const FMassActorSpawnRequest& Request = SpawnRequest.Get<const FMassActorSpawnRequest>();
	if (ACharacter* Character = Cast<ACharacter>(Request.SpawnedActor))
	{
		if (!Character->GetController())
		{
			if (UWorld* World = Character->GetWorld())
			{
				if (UBNB_SpawnerSubsystem* Spawner = World->GetSubsystem<UBNB_SpawnerSubsystem>())
				{
					if (UBNB_AIControllerPool* Pool = Spawner->GetAIControllerPool())
					{
						Pool->Acquire(World, Character);
					}
				}
			}
		}
	}

	return Result;
}
