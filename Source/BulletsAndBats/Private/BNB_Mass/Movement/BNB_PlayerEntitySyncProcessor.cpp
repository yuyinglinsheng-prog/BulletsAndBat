// BNB Mass Entity — Player Entity Sync Processor Implementation

#include "BNB_Mass/Movement/BNB_PlayerEntitySyncProcessor.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "MassCommonFragments.h"
#include "MassEntityManager.h"
#include "MassExecutionContext.h"
#include "Engine/World.h"

UBNB_PlayerEntitySyncProcessor::UBNB_PlayerEntitySyncProcessor()
	: EntityQuery(*this)
{
	ExecutionFlags = static_cast<int32>(EProcessorExecutionFlags::All);
	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Movement;
}

void UBNB_PlayerEntitySyncProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	// 注册一个匹配 PlayerEntity archetype 的 query，确保 Mass 框架调度本 Processor 执行
	// PlayerEntity 包含 FTransformFragment，此 query 可匹配上
	EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.RegisterWithProcessor(*this);
}

void UBNB_PlayerEntitySyncProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	UWorld* World = EntityManager.GetWorld();
	if (!World)
	{
		return;
	}

	UBNB_SpawnerSubsystem* Spawner = World->GetSubsystem<UBNB_SpawnerSubsystem>();
	if (!Spawner)
	{
		return;
	}

	const FMassEntityHandle PlayerEntity = Spawner->GetPlayerEntity();
	if (!PlayerEntity.IsSet() || !EntityManager.IsEntityValid(PlayerEntity))
	{
		return;
	}

	const FVector ActorLocation = Spawner->GetPlayerLocation();
	const FRotator ActorRotation = Spawner->GetPlayerRotation();
	if (FTransformFragment* TransformFrag = EntityManager.GetFragmentDataPtr<FTransformFragment>(PlayerEntity))
	{
		TransformFrag->GetMutableTransform().SetLocation(ActorLocation);
		TransformFrag->GetMutableTransform().SetRotation(ActorRotation.Quaternion());
	}
}
