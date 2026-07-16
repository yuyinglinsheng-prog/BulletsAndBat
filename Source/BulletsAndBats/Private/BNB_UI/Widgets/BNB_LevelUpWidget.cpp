#include "BNB_UI/Widgets/BNB_LevelUpWidget.h"
#include "BNB_UI/Widgets/BNB_LevelUpCardWidget.h"
#include "Survivor/BNB_UpgradeSubsystem.h"
#include "BNB_UI/BNB_UIManagerSubsystem.h"
#include "BNB_UI/BNB_UI_GameplayTags.h"
#include "Engine/World.h"

void UBNB_LevelUpWidget::NativeOnActivated()
{
	Super::NativeOnActivated();

	UWorld* World = GetWorld();
	if (!World) return;

	if (UBNB_UpgradeSubsystem* UpgradeSub = World->GetSubsystem<UBNB_UpgradeSubsystem>())
	{
		CachedOptions = UpgradeSub->GenerateOptions();
		UE_LOG(LogTemp, Log, TEXT("[LevelUpWidget] Generated %d options"), CachedOptions.Num());
	}

	// 填入三张卡片
	auto FillCard = [this](UBNB_LevelUpCardWidget* Card, int32 Index)
	{
		if (Card && CachedOptions.IsValidIndex(Index))
		{
			Card->SetCardData(CachedOptions[Index], Index, this);
		}
	};

	FillCard(Card_0, 0);
	FillCard(Card_1, 1);
	FillCard(Card_2, 2);
}

FUpgradeOption UBNB_LevelUpWidget::GetOption(int32 Index) const
{
	if (CachedOptions.IsValidIndex(Index))
	{
		return CachedOptions[Index];
	}
	return FUpgradeOption();
}

void UBNB_LevelUpWidget::SelectOption(int32 Index)
{
	UE_LOG(LogTemp, Log, TEXT("[LevelUpWidget] SelectOption: Index=%d"), Index);

	if (!CachedOptions.IsValidIndex(Index))
	{
		UE_LOG(LogTemp, Warning, TEXT("[LevelUpWidget] SelectOption: invalid index %d"), Index);
		return;
	}

	// 关闭自身
	if (UBNB_UIManagerSubsystem* Mgr = UBNB_UIManagerSubsystem::Get(this))
	{
		Mgr->PopWidgetFromStack(BNB_UI_GameplayTags::Stack_Model);
	}

	// 执行选项效果
	UWorld* World = GetWorld();
	if (World)
	{
		if (UBNB_UpgradeSubsystem* UpgradeSub = World->GetSubsystem<UBNB_UpgradeSubsystem>())
		{
			UpgradeSub->ExecuteUpgrade(CachedOptions[Index]);
		}
	}
}
