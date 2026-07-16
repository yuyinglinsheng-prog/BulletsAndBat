#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BNB_StatUIDataHelper.generated.h"

UCLASS()
class BULLETSANDBATS_API UBNB_StatUIDataHelper : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "BNB UI|Combat Data",
		meta = (WorldContext = "WorldContextObject"))
	static float GetPlayerCurrentHP(UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "BNB UI|Combat Data",
		meta = (WorldContext = "WorldContextObject"))
	static int32 GetPlayerKillCount(UObject* WorldContextObject);
};
