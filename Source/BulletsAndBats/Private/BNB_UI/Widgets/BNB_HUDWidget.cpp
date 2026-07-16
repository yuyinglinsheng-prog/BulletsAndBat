#include "BNB_UI/Widgets/BNB_HUDWidget.h"
#include "BNB_UI/DataModels/BNB_HUDDataModel.h"
#include "CommonTextBlock.h"
#include "Components/ProgressBar.h"

void UBNB_HUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 蓝图没配 DataModel 时自动创建
	if (!DataModel)
	{
		DataModel = NewObject<UBNB_HUDDataModel>(this);
		DataModel->Initialize(this);
	}
}

void UBNB_HUDWidget::NativeOnActivated()
{
	Super::NativeOnActivated();
}

void UBNB_HUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!DataModel)
	{
		return;
	}

	DataModel->TickUpdate();

	// ═══ 刷新 UI =====================================================================

	if (Bar_HP)
	{
		Bar_HP->SetPercent(DataModel->MaxHP > 0.f ? DataModel->CurrentHP / DataModel->MaxHP : 0.f);
	}
	if (Bar_XP)
	{
		Bar_XP->SetPercent(DataModel->XPToNextLevel > 0.f ? DataModel->CurrentXP / DataModel->XPToNextLevel : 0.f);
	}

	if (Txt_HP)
	{
		Txt_HP->SetText(FText::Format(
			FText::FromString(TEXT("{0}/{1}")),
			FText::AsNumber(FMath::CeilToInt(DataModel->CurrentHP)),
			FText::AsNumber(FMath::CeilToInt(DataModel->MaxHP))));
	}
	if (Txt_Level)
	{
		Txt_Level->SetText(FText::AsNumber(DataModel->PlayerLevel));
	}
	if (Txt_Kills)
	{
		Txt_Kills->SetText(FText::AsNumber(DataModel->KillCount));
	}
	if (Txt_SurvivalTime)
	{
		const int32 Minutes = FMath::FloorToInt(DataModel->SurvivalTime / 60.f);
		const int32 Seconds = FMath::FloorToInt(DataModel->SurvivalTime) % 60;
		const FString TimeStr = FString::Printf(TEXT("%d:%02d"), Minutes, Seconds);
		Txt_SurvivalTime->SetText(FText::FromString(TimeStr));
	}
	if (Txt_Wave)
	{
		Txt_Wave->SetText(FText::AsNumber(DataModel->CurrentWave));
	}
}
