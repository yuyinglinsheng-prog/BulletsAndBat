// BNB Mass Entity — Wave Composition Subsystem Implementation

#include "BNB_Mass/GameData/BNB_WaveCompositionSubsystem.h"
#include "BNB_Mass/GameData/BNB_GameDataSettings.h"
#include "BNB_Mass/GameData/BNB_EntityCombatSubsystem.h"
#include "BNB_Mass/BNB_Mass_GameplayTags.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"

void UBNB_WaveCompositionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UBNB_GameDataSettings* Settings = GetDefault<UBNB_GameDataSettings>();
	if (!Settings || Settings->WaveCompositionTable.IsNull())
	{
		UE_LOG(LogTemp, Log, TEXT("[BNB_WaveComposition] No DT_WaveComposition configured. Spawner will use fallback (MetaType.Enemy only)."));
		return;
	}

	UDataTable* DT = Cast<UDataTable>(Settings->WaveCompositionTable.TryLoad());
	if (!DT)
	{
		UE_LOG(LogTemp, Error, TEXT("[BNB_WaveComposition] Failed to load DT_WaveComposition from %s"), *Settings->WaveCompositionTable.ToString());
		return;
	}

	LoadCompositionTable(DT);

	UE_LOG(LogTemp, Log, TEXT("[BNB_WaveComposition] Loaded %d composition rows"), CompositionData.Num());
}

void UBNB_WaveCompositionSubsystem::Deinitialize()
{
	CompositionData.Empty();
	Super::Deinitialize();
}

UBNB_WaveCompositionSubsystem* UBNB_WaveCompositionSubsystem::Get(TNotNull<const UWorld*> World)
{
	return World->GetSubsystem<UBNB_WaveCompositionSubsystem>();
}

// ═══════════════════════════════════════════════════════
// 加载
// ═══════════════════════════════════════════════════════

void UBNB_WaveCompositionSubsystem::LoadCompositionTable(UDataTable* DT)
{
	static const FString ContextStr(TEXT("WaveCompositionSubsystem::LoadCompositionTable"));

	TArray<FName> RowNames = DT->GetRowNames();
	CompositionData.Reserve(RowNames.Num());

	for (const FName& RowName : RowNames)
	{
		const FBNB_WaveCompositionRow* Row = DT->FindRow<FBNB_WaveCompositionRow>(RowName, ContextStr);
		if (Row)
		{
			CompositionData.Add(*Row);
		}
	}

	// 按 WaveMin 升序排序，确保二分查找正确
	CompositionData.Sort([](const FBNB_WaveCompositionRow& A, const FBNB_WaveCompositionRow& B)
	{
		return A.WaveMin < B.WaveMin;
	});
}

// ═══════════════════════════════════════════════════════
// 查询
// ═══════════════════════════════════════════════════════

const FBNB_WaveCompositionRow* UBNB_WaveCompositionSubsystem::FindComposition(int32 Wave) const
{
	if (CompositionData.Num() == 0)
	{
		return nullptr;
	}

	// 倒序遍历（优先匹配最近的区间）
	for (int32 i = CompositionData.Num() - 1; i >= 0; --i)
	{
		const FBNB_WaveCompositionRow& Row = CompositionData[i];
		if (Wave >= Row.WaveMin && (Row.WaveMax < 0 || Wave <= Row.WaveMax))
		{
			return &Row;
		}
	}

	// 如果当前波次小于最小 WaveMin，返回第一行
	if (Wave < CompositionData[0].WaveMin)
	{
		return &CompositionData[0];
	}

	return nullptr;
}

// ═══════════════════════════════════════════════════════
// 加权随机选择
// ═══════════════════════════════════════════════════════

FGameplayTag UBNB_WaveCompositionSubsystem::PickRandomEnemyType(
	int32 Wave, const UBNB_EntityCombatSubsystem* CombatSubsystem) const
{
	const FBNB_WaveCompositionRow* Row = FindComposition(Wave);
	if (!Row || Row->Composition.Num() == 0)
	{
		return BNB_Mass_GameplayTags::MetaType_Enemy;
	}

	// 收集有效条目（过滤未解锁类型）
	TArray<TPair<FGameplayTag, float>> ValidEntries;
	float TotalWeight = 0.f;

	for (const FBNB_EnemySpawnWeight& Entry : Row->Composition)
	{
		if (!Entry.EnemyType.IsValid())
		{
			continue;
		}

		// 检查解锁条件
		if (CombatSubsystem)
		{
			if (const FBNB_EntityCombatRow* CombatRow = CombatSubsystem->FindCombatData(Entry.EnemyType))
			{
				if (CombatRow->FirstAppearanceWave > Wave)
				{
					continue; // 未解锁
				}
			}
		}

		ValidEntries.Add(MakeTuple(Entry.EnemyType, Entry.Weight));
		TotalWeight += Entry.Weight;
	}

	if (ValidEntries.Num() == 0 || TotalWeight <= 0.f)
	{
		return BNB_Mass_GameplayTags::MetaType_Enemy;
	}

	// 加权随机
	const float Roll = FMath::FRandRange(0.f, TotalWeight);
	float Accum = 0.f;
	for (const auto& Pair : ValidEntries)
	{
		Accum += Pair.Value;
		if (Roll <= Accum)
		{
			return Pair.Key;
		}
	}

	return ValidEntries.Last().Key;
}
