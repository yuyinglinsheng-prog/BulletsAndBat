// BNB Mass Entity — Spatial Query Subsystem Implementation

#include "BNB_Mass/BNB_SpatialQuerySubsystem.h"
#include "BNB_Mass/GameData/BNB_GameDataSettings.h"
#include "Engine/World.h"

void UBNB_SpatialQuerySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UBNB_GameDataSettings* Settings = GetDefault<UBNB_GameDataSettings>();
	const float CellSize = (Settings && !FMath::IsNearlyZero(Settings->SpatialCellSize)) ? Settings->SpatialCellSize : 160.f;
	HashGrid.Initialize(CellSize);
	bInitialized = true;

	UE_LOG(LogTemp, Log, TEXT("[SpatialQuerySubsystem] HashGrid initialized, CellSize=%.0f"), CellSize);
}

UBNB_SpatialQuerySubsystem* UBNB_SpatialQuerySubsystem::Get(TNotNull<const UWorld*> World)
{
	return World->GetSubsystem<UBNB_SpatialQuerySubsystem>();
}

UBNB_SpatialQuerySubsystem& UBNB_SpatialQuerySubsystem::GetChecked(TNotNull<const UWorld*> World)
{
	UBNB_SpatialQuerySubsystem* Result = Get(World);
	check(Result);
	return *Result;
}

// ═══════════════════════════════════════════════════════
// 生产者接口
// ═══════════════════════════════════════════════════════

void UBNB_SpatialQuerySubsystem::AddToGrid(FMassEntityHandle Entity, const FBox& Bounds)
{
	check(bInitialized);
	HashGrid.Add(Entity, Bounds);
}

void UBNB_SpatialQuerySubsystem::RemoveFromGrid(FMassEntityHandle Entity, const FBox& OldBounds)
{
	check(bInitialized);
	HashGrid.Remove(Entity, OldBounds);
}

void UBNB_SpatialQuerySubsystem::MoveInGrid(FMassEntityHandle Entity, const FBox& OldBounds, const FBox& NewBounds)
{
	check(bInitialized);
	HashGrid.Move(Entity, OldBounds, NewBounds);
}

// ═══════════════════════════════════════════════════════
// 消费者接口
// ═══════════════════════════════════════════════════════

void UBNB_SpatialQuerySubsystem::QueryRadius(const FVector& Center, float Radius, TArray<FMassEntityHandle>& OutResults) const
{
	OutResults.Reset();
	if (!bInitialized)
	{
		return;
	}

	// 构建查询 AABB
	const FBox QueryBox(
		Center - FVector(Radius, Radius, 100.f),
		Center + FVector(Radius, Radius, 100.f));

	// QuerySmall 在单层 Grid 下等价于遍历所有相交 Cell 并返回 Items
	HashGrid.QuerySmall(QueryBox, OutResults);
}
