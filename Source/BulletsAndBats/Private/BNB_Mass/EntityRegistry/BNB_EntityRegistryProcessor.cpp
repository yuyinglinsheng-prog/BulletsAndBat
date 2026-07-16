// BNB Mass Entity — Registry Observer Processors Implementation


#include "BNB_Mass/EntityRegistry/BNB_EntityRegistryProcessor.h"
#include "BNB_Mass/EntityRegistry/BNB_EntityRegistry.h"
#include "BNB_Mass/EntityRegistry/BNB_EntityMetaData.h"
#include "MassExecutionContext.h"

// ═══════════════════════ Created ═══════════════════════

UBNB_EntityRegistryCreated::UBNB_EntityRegistryCreated()
	: Query(*this)
{
	ObservedType = FBNB_RegistryTag::StaticStruct();
	ObservedOperations = EMassObservedOperationFlags::CreateEntity;
	ExecutionFlags = static_cast<int32>(EProcessorExecutionFlags::Server | EProcessorExecutionFlags::Client);
}

void UBNB_EntityRegistryCreated::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	Query.AddTagRequirement<FBNB_RegistryTag>(EMassFragmentPresence::All);
	Query.AddConstSharedRequirement<FBNB_CS_MetaData>(EMassFragmentPresence::All);
	ProcessorRequirements.AddSubsystemRequirement<UBNB_EntityRegistrySubsystem>(EMassFragmentAccess::ReadWrite);
}

void UBNB_EntityRegistryCreated::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	TArray<UBNB_EntityRegistrySubsystem::FEntityContext> Entities;

	Query.ForEachEntityChunk(Context, [&Entities](FMassExecutionContext& Context)
	{
		const auto& SharedMetaData = Context.GetConstSharedFragment<FBNB_CS_MetaData>();

		Entities.Reserve(Entities.Num() + Context.GetNumEntities());

		for (FMassExecutionContext::FEntityIterator EntityIt = Context.CreateEntityIterator(); EntityIt; ++EntityIt)
		{
			UBNB_EntityRegistrySubsystem::FEntityContext EntityContext;
			EntityContext.Entity = Context.GetEntity(*EntityIt);
			EntityContext.MetaData = SharedMetaData;
			Entities.Emplace(EntityContext);
		}
	});

	if (Entities.Num() > 0)
	{
		// UE_LOG(LogTemp, Log, TEXT("[BNB_Registry] Observer: EntityRegistryCreated fired with %d entities"), Entities.Num());
		Context.GetMutableSubsystemChecked<UBNB_EntityRegistrySubsystem>().MassOnEntitiesCreated(Entities);
	}
}

// ═══════════════════════ Destroyed ═══════════════════════

UBNB_EntityRegistryDestroyed::UBNB_EntityRegistryDestroyed()
	: Query(*this)
{
	ObservedType = FBNB_RegistryTag::StaticStruct();
	ObservedOperations = EMassObservedOperationFlags::DestroyEntity;
	ExecutionFlags = static_cast<int32>(EProcessorExecutionFlags::Server | EProcessorExecutionFlags::Client);
}

void UBNB_EntityRegistryDestroyed::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	Query.AddTagRequirement<FBNB_RegistryTag>(EMassFragmentPresence::All);
	Query.AddConstSharedRequirement<FBNB_CS_MetaData>(EMassFragmentPresence::All);
	ProcessorRequirements.AddSubsystemRequirement<UBNB_EntityRegistrySubsystem>(EMassFragmentAccess::ReadWrite);
}

void UBNB_EntityRegistryDestroyed::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	TArray<UBNB_EntityRegistrySubsystem::FEntityContext> Entities;

	Query.ForEachEntityChunk(Context, [&Entities](FMassExecutionContext& Context)
	{
		const auto& SharedMetaData = Context.GetConstSharedFragment<FBNB_CS_MetaData>();

		Entities.Reserve(Entities.Num() + Context.GetNumEntities());

		for (FMassExecutionContext::FEntityIterator EntityIt = Context.CreateEntityIterator(); EntityIt; ++EntityIt)
		{
			UBNB_EntityRegistrySubsystem::FEntityContext EntityContext;
			EntityContext.Entity = Context.GetEntity(*EntityIt);
			EntityContext.MetaData = SharedMetaData;
			Entities.Emplace(EntityContext);
		}
	});

	if (Entities.Num() > 0)
	{
		Context.GetMutableSubsystemChecked<UBNB_EntityRegistrySubsystem>().MassOnEntitiesDestroyed(Entities);
	}
}
