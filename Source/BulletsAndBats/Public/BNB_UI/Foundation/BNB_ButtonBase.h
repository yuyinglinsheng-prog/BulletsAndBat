#pragma once

#include "CoreMinimal.h"
#include "CommonButtonBase.h"
#include "BNB_ButtonBase.generated.h"

class UCommonTextBlock;

UCLASS(BlueprintType, meta = (DisableNativeTick))
class BULLETSANDBATS_API UBNB_ButtonBase : public UCommonButtonBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "BNB UI|Button")
	void SetButtonText(const FText& InText);

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeOnCurrentTextStyleChanged() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "BNB UI|Button")
	void BP_UpdateButtonText(const FText& InText);

	UFUNCTION(BlueprintImplementableEvent, Category = "BNB UI|Button")
	void BP_UpdateButtonStyle();

private:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> TextBlock_Label;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BNB Button", meta = (AllowPrivateAccess))
	FText ButtonText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BNB Button", meta = (AllowPrivateAccess))
	FText ButtonDescriptionText;
};
