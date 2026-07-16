#include "BNB_Mass/BNB_PlayerLevelProcessor.h"
#include "BNB_Mass/BNB_Mass_Signals.h"
#include "BNB_Mass/EntityBuilders/BNB_CommonFragments.h"
#include "Survivor/BNB_UpgradeSubsystem.h"
#include "MassExecutionContext.h"
#include "MassSignalSubsystem.h"
#include "MassEntityManager.h"
#include "Engine/World.h"

UBNB_PlayerLevelProcessor::UBNB_PlayerLevelProcessor()
	: EntityQuery(*this)
{
	bRequiresGameThreadExecution = true;
}

void UBNB_PlayerLevelProcessor::InitializeInternal(UObject& Owner, const TSharedRef<FMassEntityManager>& EntityManager)
{
	Super::InitializeInternal(Owner, EntityManager);

	UMassSignalSubsystem* SignalSubsystem = UWorld::GetSubsystem<UMassSignalSubsystem>(Owner.GetWorld());
	SubscribeToSignal(*SignalSubsystem, BNB::Mass::Signals::PlayerLevelUp);
}

void UBNB_PlayerLevelProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FBNB_PlayerLevelFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.RegisterWithProcessor(*this);
}

void UBNB_PlayerLevelProcessor::SignalEntities(FMassEntityManager& EntityManager, FMassExecutionContext& Context, FMassSignalNameLookup& EntitySignals)
{
	UWorld* World = EntityManager.GetWorld();
	UBNB_UpgradeSubsystem* UpgradeSub = World ? World->GetSubsystem<UBNB_UpgradeSubsystem>() : nullptr;

	EntityQuery.ForEachEntityChunk(Context, [&](FMassExecutionContext& Ctx)
	{
		const auto& PlayerLevels = Ctx.GetFragmentView<FBNB_PlayerLevelFragment>();

		for (int32 i = 0; i < Ctx.GetNumEntities(); ++i)
		{
			const int32 Pending = PlayerLevels[i].PendingUpgrades;
			if (Pending <= 0) continue;

			UE_LOG(LogTemp, Warning, TEXT("[PlayerLevelProcessor] Player leveled up! Level=%d, PendingUpgrades=%d"),
				PlayerLevels[i].Level, Pending);

			if (UpgradeSub)
			{
				UpgradeSub->PauseAndShow();
			}
		}
	});
}
