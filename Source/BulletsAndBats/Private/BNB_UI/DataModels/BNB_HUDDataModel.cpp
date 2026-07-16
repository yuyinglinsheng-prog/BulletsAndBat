#include "BNB_UI/DataModels/BNB_HUDDataModel.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "BNB_Mass/EntityBuilders/BNB_CommonFragments.h"
#include "MassEntityManager.h"
#include "MassEntityUtils.h"
#include "Engine/World.h"

void UBNB_HUDDataModel::Initialize(UObject* WorldContextObject)
{
	CachedWorld = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
}

void UBNB_HUDDataModel::TickUpdate()
{
	UWorld* World = CachedWorld.Get();
	if (!World)
	{
		return;
	}

	// ── 计时 ──
	SurvivalTime += World->GetDeltaSeconds();

	// ── 从 Spawner 和 PlayerEntity 读数据 ──
	UBNB_SpawnerSubsystem* Spawner = World->GetSubsystem<UBNB_SpawnerSubsystem>();
	if (!Spawner)
	{
		return;
	}

	// 波次
	CurrentWave = Spawner->CurrentWave;

	// 玩家实体
	const FMassEntityHandle PlayerEntity = Spawner->GetPlayerEntity();
	if (!PlayerEntity.IsSet())
	{
		return;
	}

	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(*World);
	if (!EntityManager.IsEntityValid(PlayerEntity))
	{
		return;
	}

	// HP
	if (const FBNB_CombatStatsFragment* Stats = EntityManager.GetFragmentDataPtr<FBNB_CombatStatsFragment>(PlayerEntity))
	{
		CurrentHP = Stats->CurrentHP;
		MaxHP = Stats->MaxHP;
	}

	// 经验 / 等级 / 击杀
	if (const FBNB_PlayerLevelFragment* LvFrag = EntityManager.GetFragmentDataPtr<FBNB_PlayerLevelFragment>(PlayerEntity))
	{
		PlayerLevel = LvFrag->Level;
		CurrentXP = LvFrag->CurrentXP;
		XPToNextLevel = LvFrag->XPToNextLevel;
		KillCount = LvFrag->TotalKills;
	}
}
