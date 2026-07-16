// BNB Mass Entity — Entity-to-Actor Transform Sync Processor Implementation

#include "BNB_Mass/Movement/BNB_EntityActorSyncProcessor.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "Survivor/SurvivorPawn.h"
#include "MassActorSubsystem.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "MassEntityManager.h"
#include "MassExecutionContext.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"

UBNB_EntityActorSyncProcessor::UBNB_EntityActorSyncProcessor()
	: EntityQuery(*this)
{
	ExecutionFlags = static_cast<int32>(EProcessorExecutionFlags::All);
	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::UpdateWorldFromMass;
	ExecutionOrder.ExecuteAfter.Add(UE::Mass::ProcessorGroupNames::Movement);
	bRequiresGameThreadExecution = true;
}

void UBNB_EntityActorSyncProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadOnly);
	// ReadWrite 是为了调用 GetMutable()（非 const 方法），不会修改 Fragment 数据
	EntityQuery.AddRequirement<FMassActorFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.RequireMutatingWorldAccess();
	EntityQuery.RegisterWithProcessor(*this);
}

void UBNB_EntityActorSyncProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	UWorld* World = EntityManager.GetWorld();
	UBNB_SpawnerSubsystem* Spawner = World ? World->GetSubsystem<UBNB_SpawnerSubsystem>() : nullptr;
	const FMassEntityHandle PlayerEntity = Spawner ? Spawner->GetPlayerEntity() : FMassEntityHandle();

	// ═══════════════════════════════════════════════════
	// PlayerEntity Proxy：独立处理，不依赖 Mass chunk query
	// 因为 PlayerEntity 没有 FMassVelocityFragment，永远不会被 EntityQuery 匹配到
	// ═══════════════════════════════════════════════════
	if (PlayerEntity.IsSet() && EntityManager.IsEntityValid(PlayerEntity))
	{
		SyncPlayerProxy(EntityManager, PlayerEntity, Spawner);
	}

	// ═══════════════════════════════════════════════════
	// Enemy Entity → Actor 同步
	// ═══════════════════════════════════════════════════
	EntityQuery.ForEachEntityChunk(Context, [](FMassExecutionContext& Ctx)
	{
		const TConstArrayView<FTransformFragment> Transforms = Ctx.GetFragmentView<FTransformFragment>();
		const TConstArrayView<FMassVelocityFragment> Velocities = Ctx.GetFragmentView<FMassVelocityFragment>();
		const TArrayView<FMassActorFragment> ActorFrags = Ctx.GetMutableFragmentView<FMassActorFragment>();
		const int32 Count = Ctx.GetNumEntities();

		for (int32 i = 0; i < Count; ++i)
		{
			const FMassActorFragment& ActorFrag = ActorFrags[i];
			if (!ActorFrag.IsOwnedByMass() || !ActorFrag.IsValid())
			{
				continue;
			}

			AActor* Actor = ActorFrags[i].GetMutable();
			if (!Actor)
			{
				continue;
			}

			const FTransform& EntityTransform = Transforms[i].GetTransform();
			const FVector EntityVelocity = Velocities[i].Value;

			Actor->SetActorLocationAndRotation(
				EntityTransform.GetLocation(),
				EntityTransform.GetRotation(),
				/*bSweep=*/ false,
				/*Teleport=*/ nullptr,
				ETeleportType::None);

			if (ACharacter* Character = Cast<ACharacter>(Actor))
			{
				if (UCharacterMovementComponent* CMC = Character->GetCharacterMovement())
				{
					if (CMC->MovementMode != MOVE_Walking)
					{
						CMC->SetMovementMode(MOVE_Walking);
					}
					CMC->Velocity = EntityVelocity;
					CMC->bOrientRotationToMovement = false;
				}
				Character->AddMovementInput(EntityVelocity.GetSafeNormal(), 1.0f, true);
			}
		}
	});
}

void UBNB_EntityActorSyncProcessor::SyncPlayerProxy(
	FMassEntityManager& EntityManager,
	const FMassEntityHandle PlayerEntity,
	UBNB_SpawnerSubsystem* Spawner) const
{
	if (!Spawner)
	{
		return;
	}

	// 通过 Entity→Actor 映射拿 Proxy Actor（const_cast：只读 Fragment，但需调用非 const SetActorLocation/AddMovementInput）
	FMassActorFragment* ActorFrag = const_cast<FMassActorFragment*>(EntityManager.GetFragmentDataPtr<FMassActorFragment>(PlayerEntity));
	if (!ActorFrag || !ActorFrag->IsOwnedByMass() || !ActorFrag->IsValid())
	{
		return;
	}

	ACharacter* ProxyChar = Cast<ACharacter>(ActorFrag->GetMutable());
	if (!ProxyChar)
	{
		return;
	}

	// 获取真正的 PlayerPawn（需要 SurvivorPawn.h 以保证完整类型）
	ASurvivorPawn* RealPlayerPawn = Spawner->GetPlayerPawn();
	if (!RealPlayerPawn)
	{
		return;
	}

	// ── 位置同步：Proxy 跟随真正的 PlayerPawn ──
	const FVector PlayerPos = RealPlayerPawn->GetActorLocation();
	const FQuat PlayerRot = RealPlayerPawn->GetActorQuat();
	ProxyChar->SetActorLocationAndRotation(
		PlayerPos, PlayerRot,
		/*bSweep=*/ false,
		/*Teleport=*/ nullptr,
		ETeleportType::None);

	// 从 PlayerPawn 的 CMC 获取速度
	FVector PlayerVelocity = FVector::ZeroVector;
	if (UCharacterMovementComponent* PlayerCMC = Cast<UCharacterMovementComponent>(RealPlayerPawn->GetMovementComponent()))
	{
		PlayerVelocity = PlayerCMC->Velocity;
	}

	// ── CMC 配置 ──
	// Proxy 每帧 Teleport 到 PlayerPawn 位置，不需要物理移动。
	// 只需设置 Velocity 让 AnimBP 读取 GetVelocity() 来驱动 Walk 动画。
	if (UCharacterMovementComponent* CMC = ProxyChar->GetCharacterMovement())
	{
		if (CMC->MovementMode != MOVE_Walking)
		{
			CMC->SetMovementMode(MOVE_Walking);
		}
		CMC->Velocity = PlayerVelocity;
		CMC->bOrientRotationToMovement = false;
	}
}
