// BNB Mass Entity — Speed Modifier Processor Implementation

#include "BNB_Mass/Movement/BNB_SpeedModifierProcessor.h"
#include "BNB_Mass/Movement/BNB_MovementFragments.h"
#include "MassExecutionContext.h"
#include "MassSignalSubsystem.h"
#include "Engine/World.h"

// ── 信号名称常量定义 ─────────────────────────────────
namespace BNB::Mass::Signals
{
	const FName SpeedModifierChanged(TEXT("BNB.SpeedModifierChanged"));
}

void UBNB_SpeedModifierProcessor::InitializeInternal(UObject& Owner, const TSharedRef<FMassEntityManager>& EntityManager)
{
	Super::InitializeInternal(Owner, EntityManager);

	UMassSignalSubsystem* SignalSubsystem = UWorld::GetSubsystem<UMassSignalSubsystem>(Owner.GetWorld());
	SubscribeToSignal(*SignalSubsystem, BNB::Mass::Signals::SpeedModifierChanged);
}

void UBNB_SpeedModifierProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FBNB_SpeedModifierFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.RegisterWithProcessor(*this);
}

void UBNB_SpeedModifierProcessor::SignalEntities(FMassEntityManager& EntityManager, FMassExecutionContext& Context, FMassSignalNameLookup& EntitySignals)
{
	// 只订阅了单一信号，SignalEntities 触发时直接处理所有匹配实体
	EntityQuery.ForEachEntityChunk(Context, [](FMassExecutionContext& Context)
	{
		const TArrayView<FBNB_SpeedModifierFragment> Modifiers = Context.GetMutableFragmentView<FBNB_SpeedModifierFragment>();

		for (int32 i = 0; i < Context.GetNumEntities(); ++i)
		{
			Modifiers[i].Modifier = FMath::Clamp(Modifiers[i].Modifier, 0.0f, 10.0f);
		}
	});
}
