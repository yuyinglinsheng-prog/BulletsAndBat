#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "BNB_UIDeveloperSettings.generated.h"

class UBNB_ActivatableWidgetBase;

UCLASS(Config = Game, defaultconfig, meta = (DisplayName = "BNB UI Settings"))
class BULLETSANDBATS_API UBNB_UIDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, Category = "Widget Registry",
		meta = (ForceInlineRow, Categories = "UI.Widget"))
	TMap<FGameplayTag, TSoftClassPtr<UBNB_ActivatableWidgetBase>> WidgetClassMap;
};
