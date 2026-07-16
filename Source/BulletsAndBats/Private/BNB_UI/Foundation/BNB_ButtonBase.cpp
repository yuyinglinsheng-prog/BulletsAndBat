#include "BNB_UI/Foundation/BNB_ButtonBase.h"
#include "CommonTextBlock.h"

void UBNB_ButtonBase::SetButtonText(const FText& InText)
{
	ButtonText = InText;
	BP_UpdateButtonText(InText);
}

void UBNB_ButtonBase::NativePreConstruct()
{
	Super::NativePreConstruct();
	BP_UpdateButtonText(ButtonText);
	BP_UpdateButtonStyle();
}

void UBNB_ButtonBase::NativeOnCurrentTextStyleChanged()
{
	Super::NativeOnCurrentTextStyleChanged();
	BP_UpdateButtonStyle();
}
