// BNB Mass Entity — Entity Registry Subsystem Implementation


#include "BNB_Mass/EntityRegistry/BNB_EntityRegistry.h"
#include "BNB_Mass/EntityBuilders/BNB_CommonFragments.h"
#include "MassSimulationSubsystem.h"
#include "MassEntityUtils.h"

UBNB_EntityRegistrySubsystem::UBNB_EntityRegistrySubsystem()
{
}

void UBNB_EntityRegistrySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Mass 的一切依赖于 UMassSimulationSubsystem，显式声明依赖
	auto SimulationSubsystem = Collection.InitializeDependency<UMassSimulationSubsystem>();
	check(SimulationSubsystem);
}

void UBNB_EntityRegistrySubsystem::Deinitialize()
{
	Super::Deinitialize();
}

void UBNB_EntityRegistrySubsystem::Tick(float DeltaTime)
{
	// 不调用 UMassTickableSubsystemBase::Tick —— 它未被实现
	HandleMassQueues();

	// 定时清理失效受伤条目
	TimeSinceLastDamagedPrune += DeltaTime;
	if (TimeSinceLastDamagedPrune >= DamagedEnemyPruneInterval)
	{
		TimeSinceLastDamagedPrune = 0.f;
		PruneDamagedEnemies();
	}
}

TStatId UBNB_EntityRegistrySubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBNB_EntityRegistrySubsystem, STATGROUP_Tickables);
}

UBNB_EntityRegistrySubsystem* UBNB_EntityRegistrySubsystem::Get(TNotNull<const UWorld*> World)
{
	return World->GetSubsystem<UBNB_EntityRegistrySubsystem>();
}

UBNB_EntityRegistrySubsystem& UBNB_EntityRegistrySubsystem::GetChecked(TNotNull<const UWorld*> World)
{
	UBNB_EntityRegistrySubsystem* Result = Get(World);
	check(Result);
	return *Result;
}

// ═══════════════════════════════════════════════════════
// 委托订阅/退订
// ═══════════════════════════════════════════════════════

FDelegateHandle UBNB_EntityRegistrySubsystem::SubscribeToEntitiesCreated(FOnEntityContextEvent::FDelegate&& Delegate)
{
	check(IsInGameThread());
	return OnEntitiesCreated.Add(Delegate);
}

bool UBNB_EntityRegistrySubsystem::UnsubscribeFromEntitiesCreated(FDelegateHandle DelegateHandle)
{
	check(IsInGameThread());
	return OnEntitiesCreated.Remove(DelegateHandle);
}

FDelegateHandle UBNB_EntityRegistrySubsystem::SubscribeToEntitiesDestroyed(FOnEntityContextEvent::FDelegate&& Delegate)
{
	check(IsInGameThread());
	return OnEntitiesDestroyed.Add(Delegate);
}

bool UBNB_EntityRegistrySubsystem::UnsubscribeFromEntitiesDestroyed(FDelegateHandle DelegateHandle)
{
	check(IsInGameThread());
	return OnEntitiesDestroyed.Remove(DelegateHandle);
}

// ═══════════════════════════════════════════════════════
// 查询
// ═══════════════════════════════════════════════════════

int32 UBNB_EntityRegistrySubsystem::GetEntitiesByMetaType(const FGameplayTag MetaTypeTag, TArray<FMassEntityHandle>& OutEntities) const
{
	UE::TReadScopeLock ReadLock(EntityLockRW);

	const int32 OrigNum = OutEntities.Num();
	for (const auto& Tuple : RegisteredEntities)
	{
		if (Tuple.Value.MetaTypeTag == MetaTypeTag)
		{
			OutEntities.Add(Tuple.Key);
		}
	}
	return OutEntities.Num() - OrigNum;
}

int32 UBNB_EntityRegistrySubsystem::GetEntitiesByMetaTypeFamily(const FGameplayTag MetaTypeTag, TArray<FMassEntityHandle>& OutEntities) const
{
	UE::TReadScopeLock ReadLock(EntityLockRW);

	const int32 OrigNum = OutEntities.Num();
	for (const auto& Tuple : RegisteredEntities)
	{
		if (Tuple.Value.MetaTypeTag.MatchesTag(MetaTypeTag))
		{
			OutEntities.Add(Tuple.Key);
		}
	}
	return OutEntities.Num() - OrigNum;
}

void UBNB_EntityRegistrySubsystem::RegisterEntityDirect(FMassEntityHandle Entity, FGameplayTag MetaTypeTag)
{
	check(IsInGameThread());
	check(Entity.IsSet());
	check(MetaTypeTag.IsValid());

	FBNB_CS_MetaData MetaData;
	MetaData.MetaTypeTag = MetaTypeTag;

	{
		UE::TWriteScopeLock WriteLock(EntityLockRW);
		RegisteredEntities.Add(Entity, MetaData);
	}

	// UE_LOG(LogTemp, Log, TEXT("[BNB_Registry] Direct register entity [%d:%d] MetaType=[%s] (Total: %d)"),
	// 	Entity.Index, Entity.SerialNumber, *MetaTypeTag.ToString(), RegisteredEntities.Num());
}

// ═══════════════════════════════════════════════════════
// Mass ObserverProcessor → Registry 入口
// ═══════════════════════════════════════════════════════

void UBNB_EntityRegistrySubsystem::MassOnEntitiesCreated(const TArray<FEntityContext>& Entities)
{
	if (IsInGameThread())
	{
		NativeOnEntitiesCreated(Entities);
		return;
	}

	CreateQueue.Enqueue(Entities);
}

void UBNB_EntityRegistrySubsystem::MassOnEntitiesDestroyed(const TArray<FEntityContext>& Entities)
{
	if (IsInGameThread())
	{
		NativeOnEntitiesDestroyed(Entities);
		return;
	}

	DestroyQueue.Enqueue(Entities);
}

// ═══════════════════════════════════════════════════════
// 队列处理（仅在 GameThread Tick 中调用）
// ═══════════════════════════════════════════════════════

void UBNB_EntityRegistrySubsystem::HandleMassQueues()
{
	checkSlow(IsInGameThread());

	TArray<FEntityContext> Entities;

	while (DestroyQueue.Dequeue(OUT Entities))
	{
		// UE_LOG(LogTemp, Log, TEXT("[BNB_Registry] HandleMassQueues: DestroyQueue got %d entities"), Entities.Num());
		NativeOnEntitiesDestroyed(Entities);
	}

	while (CreateQueue.Dequeue(OUT Entities))
	{
		// UE_LOG(LogTemp, Log, TEXT("[BNB_Registry] HandleMassQueues: CreateQueue got %d entities"), Entities.Num());
		NativeOnEntitiesCreated(Entities);
	}
}

// ═══════════════════════════════════════════════════════
// Native 处理 + 广播
// ═══════════════════════════════════════════════════════

void UBNB_EntityRegistrySubsystem::NativeOnEntitiesCreated(const TArray<FEntityContext>& Entities)
{
	checkSlow(IsInGameThread());

	for (int32 i = 0; i < Entities.Num(); ++i)
	{
		const FEntityContext& EntityContext = Entities[i];
		GameOnEntityCreated(EntityContext);
	}

	OnEntitiesCreated.Broadcast(Entities);
}

void UBNB_EntityRegistrySubsystem::NativeOnEntitiesDestroyed(const TArray<FEntityContext>& Entities)
{
	checkSlow(IsInGameThread());

	for (int32 i = 0; i < Entities.Num(); ++i)
	{
		const FEntityContext& EntityContext = Entities[i];
		GameOnEntityDestroyed(EntityContext);
	}

	OnEntitiesDestroyed.Broadcast(Entities);
}

// ═══════════════════════════════════════════════════════
// 单实体注册/注销
// ═══════════════════════════════════════════════════════

void UBNB_EntityRegistrySubsystem::GameOnEntityCreated(const FEntityContext& EntityContext)
{
	checkSlow(IsInGameThread());

	const FMassEntityHandle& Entity = EntityContext.Entity;
	const FBNB_CS_MetaData& MetaData = EntityContext.MetaData;

	checkf(Entity.IsSet(), TEXT("EntityHandle must be set"));

	if (!MetaData.MetaTypeTag.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[BNB_EntityRegistry] Entity created with invalid MetaTypeTag, skipping registration"));
		return;
	}

	{
		UE::TWriteScopeLock WriteLock(EntityLockRW);
		RegisteredEntities.Add(Entity, MetaData);
	}
}

void UBNB_EntityRegistrySubsystem::GameOnEntityDestroyed(const FEntityContext& EntityContext)
{
	checkSlow(IsInGameThread());

	const FMassEntityHandle& Entity = EntityContext.Entity;
	FBNB_CS_MetaData MetaData;
	bool bWasRemoved;

	{
		UE::TWriteScopeLock WriteLock(EntityLockRW);
		bWasRemoved = RegisteredEntities.RemoveAndCopyValue(Entity, OUT MetaData);
	}

	// 委托广播已在 NativeOnEntitiesDestroyed 中统一完成
}

// ═══════════════════════════════════════════════════════
// MetaType 查询
// ═══════════════════════════════════════════════════════

bool UBNB_EntityRegistrySubsystem::IsEntityOfMetaType(FMassEntityHandle Entity, FGameplayTag MetaTypeTag) const
{
	UE::TReadScopeLock ReadLock(EntityLockRW);
	if (const FBNB_CS_MetaData* MetaData = RegisteredEntities.Find(Entity))
	{
		return MetaData->MetaTypeTag.MatchesTag(MetaTypeTag);
	}
	return false;
}

// ═══════════════════════════════════════════════════════
// 受伤追踪
// ═══════════════════════════════════════════════════════

void UBNB_EntityRegistrySubsystem::TrackDamagedEnemy(FMassEntityHandle Entity)
{
	check(IsInGameThread());
	check(Entity.IsSet());

	// 查找是否已存在
	for (int32 i = 0; i < DamagedEnemies.Num(); ++i)
	{
		if (DamagedEnemies[i].Entity == Entity)
		{
			// 已存在 → 刷新时间戳
			DamagedEnemies[i].LastDamageTimestamp = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
			return;
		}
	}

	// 不存在 → 插入新条目
	FBNB_DamagedEnemyEntry Entry;
	Entry.Entity = Entity;
	Entry.EntityIndex = Entity.Index;
	Entry.EntitySerial = Entity.SerialNumber;
	Entry.LastDamageTimestamp = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

	DamagedEnemies.Add(MoveTemp(Entry));

	// FIFO 溢出：超过最大容量时挤掉最早的（头）
	if (DamagedEnemies.Num() > MaxTrackedDamagedEnemies)
	{
		DamagedEnemies.RemoveAt(0);
	}
}

void UBNB_EntityRegistrySubsystem::PruneDamagedEnemies()
{
	checkSlow(IsInGameThread());

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(*World);

	DamagedEnemies.RemoveAll([&EntityManager](const FBNB_DamagedEnemyEntry& Entry) -> bool
	{
		// Entity 已被销毁 → 摘除
		if (!EntityManager.IsEntityValid(Entry.Entity))
		{
			return true;
		}

		// HP 已回满 → 摘除
		if (const FBNB_CombatStatsFragment* Stats = EntityManager.GetFragmentDataPtr<FBNB_CombatStatsFragment>(Entry.Entity))
		{
			if (Stats->CurrentHP >= Stats->MaxHP)
			{
				return true;
			}
		}

		return false;
	});
}
