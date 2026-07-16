#include "BNB_UI/Widgets/BNB_LevelUpCardWidget.h"
#include "BNB_UI/Widgets/BNB_LevelUpWidget.h"
#include "Survivor/BNB_UpgradeSubsystem.h"
#include "SkillSystem/SkillDataAsset.h"
#include "CommonTextBlock.h"
#include "Components/Image.h"

void UBNB_LevelUpCardWidget::SetCardData(const FUpgradeOption& Option, int32 InCardIndex, UBNB_LevelUpWidget* InOwner)
{
	CardIndex = InCardIndex;
	OwnerPanel = InOwner;

	if (Txt_Title)
	{
		Txt_Title->SetText(Option.Title);
	}
	if (Txt_Description)
	{
		Txt_Description->SetText(Option.Description);
	}
	if (Txt_Level)
	{
		Txt_Level->SetText(FText::AsNumber(Option.CurrentLevel));
	}

	if (Img_WeaponIcon)
	{
		if (Option.SkillAsset.IsNull() || Option.Type == EUpgradeType::Heal)
		{
			Img_WeaponIcon->SetVisibility(ESlateVisibility::Collapsed);
		}
		else if (USkillDataAsset* Skill = Option.SkillAsset.LoadSynchronous())
		{
			Img_WeaponIcon->SetVisibility(ESlateVisibility::Visible);
			Img_WeaponIcon->SetBrushFromSoftTexture(Skill->Icon);
		}
	}
}

void UBNB_LevelUpCardWidget::HandleButtonClicked()
{
	Super::HandleButtonClicked();

	if (UBNB_LevelUpWidget* Panel = OwnerPanel.Get())
	{
		Panel->SelectOption(CardIndex);
	}
}
