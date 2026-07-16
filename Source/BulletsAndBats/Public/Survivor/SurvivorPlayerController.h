#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SurvivorPlayerController.generated.h"

class UInputMappingContext;
class UBNB_PrimaryLayout;
class UBNB_ActivatableWidgetBase;
class UBNB_UpgradeSubsystem;

UCLASS()
class BULLETSANDBATS_API ASurvivorPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ASurvivorPlayerController();

	/** 显示 GameOver 界面（由 GameMode 在玩家死亡时调用） */
	void ShowGameOver();

	/** 显示升级选择面板（由 UpgradeSubsystem 调用） */
	void ShowLevelUpPanel();

protected:
	virtual void SetupInputComponent() override;
	virtual void BeginPlay() override;

private:
	void InitUI();

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UBNB_PrimaryLayout> PrimaryLayoutClass;

	UPROPERTY(Transient)
	TObjectPtr<UBNB_ActivatableWidgetBase> GameOverWidget;
};
