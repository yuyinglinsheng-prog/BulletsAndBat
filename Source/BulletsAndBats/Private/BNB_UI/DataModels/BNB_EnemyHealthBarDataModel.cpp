// BNB UI DataModel — Enemy Health Bar Projection Implementation

#include "BNB_UI/DataModels/BNB_EnemyHealthBarDataModel.h"
#include "BNB_Mass/EntityRegistry/BNB_EntityRegistry.h"
#include "BNB_Mass/EntityBuilders/BNB_CommonFragments.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "MassCommonFragments.h"
#include "MassEntityManager.h"
#include "MassEntityUtils.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"

void UBNB_EnemyHealthBarDataModel::Initialize(UObject* WorldContextObject)
{
	CachedWorld = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	HealthBarEntries.Empty();
}

void UBNB_EnemyHealthBarDataModel::TickUpdate()
{
	UWorld* World = CachedWorld.Get();
	if (!World)
	{
		return;
	}

	UBNB_EntityRegistrySubsystem* Registry = World->GetSubsystem<UBNB_EntityRegistrySubsystem>();
	UBNB_SpawnerSubsystem* Spawner = World->GetSubsystem<UBNB_SpawnerSubsystem>();
	if (!Registry || !Spawner)
	{
		return;
	}

	APlayerController* PC = World->GetFirstPlayerController();
	if (!PC)
	{
		return;
	}

	const TArray<FBNB_DamagedEnemyEntry>& DamagedEnemies = Registry->GetDamagedEnemies();
	if (DamagedEnemies.Num() == 0)
	{
		HealthBarEntries.Empty();
		return;
	}

	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(*World);
	const FVector PlayerLocation = Spawner->GetPlayerLocation();
	HealthBarEntries.Reset();

	for (const FBNB_DamagedEnemyEntry& Entry : DamagedEnemies)
	{
		if (!EntityManager.IsEntityValid(Entry.Entity))
		{
			continue;
		}

		const FTransformFragment* Transform = EntityManager.GetFragmentDataPtr<FTransformFragment>(Entry.Entity);
		const FBNB_CombatStatsFragment* Stats = EntityManager.GetFragmentDataPtr<FBNB_CombatStatsFragment>(Entry.Entity);
		if (!Transform || !Stats || Stats->CurrentHP >= Stats->MaxHP)
		{
			continue;
		}

		const FVector WorldPos = Transform->GetTransform().GetLocation();
		const float Dist = FVector::Dist(PlayerLocation, WorldPos);
		if (Dist > MaxDisplayDistance)
		{
			continue;
		}

		FVector2D ScreenPos = FVector2D::ZeroVector;
		bool bOnScreen = false;
		if (ULocalPlayer* LocalPlayer = PC->GetLocalPlayer())
		{
			if (LocalPlayer->ViewportClient)
			{
				const FVector2D ViewportSize = 
					FVector2D(LocalPlayer->ViewportClient->Viewport->GetSizeXY());

				// 用 Entity 原始世界位置投影（不加 Z offset —— Entity 自身 Z 已很高，再加会导致严重偏差）
				bOnScreen = PC->ProjectWorldLocationToScreen(WorldPos, ScreenPos);

				// 屏幕空间向上偏移（避免血条遮挡 unit）
				ScreenPos.Y -= ScreenYOffset;

				// 诊断：前 5 帧打印投影信息
				static int32 DebugFrameCount = 0;
				if (DebugFrameCount < 5)
				{
					UE_LOG(LogTemp, Log, TEXT("[HealthBar] Entity[%d] World=(%.0f,%.0f,%.0f) ScreenYOffset=%.0f Screen=(%.0f,%.0f) Viewport=(%.0f,%.0f) Dist=%.0f"),
						Entry.EntityIndex,
						WorldPos.X, WorldPos.Y, WorldPos.Z,
						ScreenYOffset,
						ScreenPos.X, ScreenPos.Y,
						ViewportSize.X, ViewportSize.Y,
						Dist);
					++DebugFrameCount;
				}

				// 额外检查是否在视口范围内
				if (bOnScreen)
				{
					bOnScreen = ScreenPos.X >= 0.f && ScreenPos.X <= ViewportSize.X
						&& ScreenPos.Y >= 0.f && ScreenPos.Y <= ViewportSize.Y;
				}
			}
		}

		FBNB_HealthBarScreenEntry ScreenEntry;
		ScreenEntry.EntityIndex = Entry.EntityIndex;
		ScreenEntry.EntitySerial = Entry.EntitySerial;
		ScreenEntry.ScreenPosition = ScreenPos;
		ScreenEntry.HPPercent = Stats->CurrentHP / Stats->MaxHP;
		ScreenEntry.bOnScreen = bOnScreen;
		ScreenEntry.DistanceToPlayer = Dist;

		HealthBarEntries.Add(MoveTemp(ScreenEntry));

		if (HealthBarEntries.Num() >= MaxScreenEntries)
		{
			break;
		}
	}
}
