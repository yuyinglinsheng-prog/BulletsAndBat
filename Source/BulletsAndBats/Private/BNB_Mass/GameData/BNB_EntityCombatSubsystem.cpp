// BNB Mass Entity — Entity Combat Subsystem Implementation

#include "BNB_Mass/GameData/BNB_EntityCombatSubsystem.h"
#include "BNB_Mass/GameData/BNB_GameDataSettings.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"

void UBNB_EntityCombatSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UBNB_GameDataSettings* Settings = GetDefault<UBNB_GameDataSettings>();
	if (!Settings || Settings->EntityCombatTable.IsNull())
	{
		UE_LOG(LogTemp, Error, TEXT("[BNB_EntityCombat] No DT_EntityCombat path configured in Project Settings → Game → BNB Game Data"));
		return;
	}

	UDataTable* DT = Cast<UDataTable>(Settings->EntityCombatTable.TryLoad());
	if (!DT)
	{
		UE_LOG(LogTemp, Error, TEXT("[BNB_EntityCombat] Failed to load DT_EntityCombat from %s"), *Settings->EntityCombatTable.ToString());
		return;
	}

	LoadCombatTable(DT);

	UE_LOG(LogTemp, Log, TEXT("[BNB_EntityCombat] Loaded and flattened %d combat rows"), CombatDataMap.Num());
}

void UBNB_EntityCombatSubsystem::Deinitialize()
{
	CombatDataMap.Empty();
	Super::Deinitialize();
}

UBNB_EntityCombatSubsystem* UBNB_EntityCombatSubsystem::Get(TNotNull<const UWorld*> World)
{
	return World->GetSubsystem<UBNB_EntityCombatSubsystem>();
}

// ═══════════════════════════════════════════════════════
// 加载 + Tag 继承摊平
// ═══════════════════════════════════════════════════════

void UBNB_EntityCombatSubsystem::LoadCombatTable(UDataTable* DT)
{
	static const FString ContextStr(TEXT("EntityCombatSubsystem::LoadCombatTable"));

	// ── Step 1: 收集所有原始行 ─────────────────────────
	TMap<FGameplayTag, FBNB_EntityCombatRow> RawRows;

	TArray<FName> RowNames = DT->GetRowNames();
	for (const FName& RowName : RowNames)
	{
		const FBNB_EntityCombatRow* Row = DT->FindRow<FBNB_EntityCombatRow>(RowName, ContextStr);
		if (!Row)
		{
			continue;
		}

		if (!Row->MetaTypeTag.IsValid())
		{
			UE_LOG(LogTemp, Warning, TEXT("[BNB_EntityCombat] DT_EntityCombat row '%s' has no MetaTypeTag, skipping"), *RowName.ToString());
			continue;
		}

		RawRows.Add(Row->MetaTypeTag, *Row);
	}

	// ── Step 2: 字段级继承摊平 ─────────────────────────
	// 对每个行，逐级向父 Tag 回退，子行字段 == 默认值 → 继承父行值
	FBNB_EntityCombatRow Defaults;

	for (auto& Pair : RawRows)
	{
		FGameplayTag Tag = Pair.Key;
		FBNB_EntityCombatRow& Row = Pair.Value;

		FGameplayTag Parent = Tag.RequestDirectParent();
		while (Parent.IsValid())
		{
			const FBNB_EntityCombatRow* ParentRow = RawRows.Find(Parent);
			if (ParentRow)
			{
				if (Row.MaxHP == Defaults.MaxHP)
					Row.MaxHP = ParentRow->MaxHP;
				if (Row.AttackPower == Defaults.AttackPower)
					Row.AttackPower = ParentRow->AttackPower;
				if (Row.Defense == Defaults.Defense)
					Row.Defense = ParentRow->Defense;
				if (Row.XPReward == Defaults.XPReward)
					Row.XPReward = ParentRow->XPReward;
				if (Row.MoveSpeed == Defaults.MoveSpeed)
					Row.MoveSpeed = ParentRow->MoveSpeed;
			}
			Parent = Parent.RequestDirectParent();
		}
	}

	// ── Step 3: 写入 CombatDataMap ──────────────────────
	for (auto& Pair : RawRows)
	{
		CombatDataMap.Add(Pair.Key, MoveTemp(Pair.Value));
	}
}

const FBNB_EntityCombatRow* UBNB_EntityCombatSubsystem::FindCombatData(FGameplayTag MetaTypeTag) const
{
	return CombatDataMap.Find(MetaTypeTag);
}
