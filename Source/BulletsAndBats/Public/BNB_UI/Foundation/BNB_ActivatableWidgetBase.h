#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "BNB_ActivatableWidgetBase.generated.h"

class ASurvivorPlayerController;
class UBNB_UIManagerSubsystem;

UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class BULLETSANDBATS_API UBNB_ActivatableWidgetBase : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "BNB UI")
	ASurvivorPlayerController* GetSurvivorPlayerController() const;

	UFUNCTION(BlueprintPure, Category = "BNB UI")
	UBNB_UIManagerSubsystem* GetUIManager() const;

private:
	mutable TWeakObjectPtr<ASurvivorPlayerController> CachedPC;
	mutable TWeakObjectPtr<UBNB_UIManagerSubsystem> CachedUIManager;
};
