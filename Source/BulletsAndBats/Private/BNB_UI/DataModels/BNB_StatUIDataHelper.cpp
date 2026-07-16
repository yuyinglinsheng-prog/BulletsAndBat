#include "BNB_UI/DataModels/BNB_StatUIDataHelper.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "BNB_Mass/EntityBuilders/BNB_CommonFragments.h"
#include "MassEntityManager.h"
#include "MassEntityUtils.h"
#include "Engine/World.h"

float UBNB_StatUIDataHelper::GetPlayerCurrentHP(UObject* WorldContextObject)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World) return 0.f;

	UBNB_SpawnerSubsystem* Spawner = World->GetSubsystem<UBNB_SpawnerSubsystem>();
	if (!Spawner) return 0.f;

	const FMassEntityHandle PlayerEntity = Spawner->GetPlayerEntity();
	if (!PlayerEntity.IsSet()) return 0.f;

	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(*World);
	if (!EntityManager.IsEntityValid(PlayerEntity)) return 0.f;

	const FBNB_CombatStatsFragment* Stats = EntityManager.GetFragmentDataPtr<FBNB_CombatStatsFragment>(PlayerEntity);
	return Stats ? Stats->CurrentHP : 0.f;
}

int32 UBNB_StatUIDataHelper::GetPlayerKillCount(UObject* WorldContextObject)
{
	// TODO: 击杀统计字段尚未实现
	return 0;
}
