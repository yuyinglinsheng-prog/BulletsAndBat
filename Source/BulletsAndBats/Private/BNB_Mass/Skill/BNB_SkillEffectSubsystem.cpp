// BNB Mass Entity — Skill Effect Subsystem Implementation

#include "BNB_Mass/Skill/BNB_SkillEffectSubsystem.h"
#include "BNB_Mass/GameData/BNB_GameDataSettings.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"

void UBNB_SkillEffectSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UBNB_GameDataSettings* Settings = GetDefault<UBNB_GameDataSettings>();
	if (!Settings || Settings->SkillEffectTable.IsNull())
	{
		UE_LOG(LogTemp, Error, TEXT("[BNB_SkillEffect] No DT_SkillEffects path configured in Project Settings → Game → BNB Game Data"));
		return;
	}

	UDataTable* DT = Cast<UDataTable>(Settings->SkillEffectTable.TryLoad());
	if (!DT)
	{
		UE_LOG(LogTemp, Error, TEXT("[BNB_SkillEffect] Failed to load DT_SkillEffects from %s"), *Settings->SkillEffectTable.ToString());
		return;
	}

	static const FString ContextStr(TEXT("SkillEffectSubsystem"));
	TArray<FName> RowNames = DT->GetRowNames();
	int32 LoadedCount = 0;

	for (const FName& RowName : RowNames)
	{
		const FBNB_SkillEffectRow* Row = DT->FindRow<FBNB_SkillEffectRow>(RowName, ContextStr);
		if (!Row)
		{
			continue;
		}

		const FString RowNameStr = RowName.ToString();
		if (!RowNameStr.IsNumeric())
		{
			UE_LOG(LogTemp, Warning, TEXT("[BNB_SkillEffect] Skipping row with non-numeric name: %s"), *RowNameStr);
			continue;
		}

		const int32 SkillID = FCString::Atoi(*RowNameStr);

		SkillEffectMap.Add(SkillID, *Row);
		++LoadedCount;
	}

	UE_LOG(LogTemp, Log, TEXT("[BNB_SkillEffect] Loaded %d skill effect entries"), LoadedCount);
}

void UBNB_SkillEffectSubsystem::Deinitialize()
{
	SkillEffectMap.Empty();
	Super::Deinitialize();
}

UBNB_SkillEffectSubsystem* UBNB_SkillEffectSubsystem::Get(TNotNull<const UWorld*> World)
{
	return World->GetSubsystem<UBNB_SkillEffectSubsystem>();
}

const FBNB_SkillEffectRow* UBNB_SkillEffectSubsystem::FindSkillEffect(int32 SkillID) const
{
	return SkillEffectMap.Find(SkillID);
}
