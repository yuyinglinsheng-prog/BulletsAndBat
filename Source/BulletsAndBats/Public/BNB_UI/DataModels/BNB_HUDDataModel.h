#pragma once

#include "CoreMinimal.h"
#include "BNB_HUDDataModel.generated.h"

UCLASS(BlueprintType)
class BULLETSANDBATS_API UBNB_HUDDataModel : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "BNB UI|HUD Data", meta = (WorldContext = "WorldContextObject"))
	void Initialize(UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "BNB UI|HUD Data")
	void TickUpdate();

	// ═══ HUD 展示数据 (NativeTick 每帧刷新) ==================================================

	UPROPERTY(BlueprintReadOnly, Category = "Data")
	int32 PlayerLevel = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Data")
	float CurrentXP = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Data")
	float XPToNextLevel = 20.f;

	UPROPERTY(BlueprintReadOnly, Category = "Data")
	float CurrentHP = 100.f;

	UPROPERTY(BlueprintReadOnly, Category = "Data")
	float MaxHP = 100.f;

	UPROPERTY(BlueprintReadOnly, Category = "Data")
	int32 KillCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Data")
	float SurvivalTime = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Data")
	int32 CurrentWave = 0;

private:
	UPROPERTY(Transient)
	TObjectPtr<UWorld> CachedWorld;
};
