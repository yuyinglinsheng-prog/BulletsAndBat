#include "SurvivorPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "BNB_UI/BNB_PrimaryLayout.h"
#include "BNB_UI/BNB_UIManagerSubsystem.h"
#include "BNB_UI/BNB_UI_GameplayTags.h"
#include "BNB_UI/Foundation/BNB_ActivatableWidgetBase.h"
#include "Survivor/BNB_UpgradeSubsystem.h"

ASurvivorPlayerController::ASurvivorPlayerController()
{
	bShowMouseCursor = false;
	DefaultMouseCursor = EMouseCursor::None;
}

void ASurvivorPlayerController::BeginPlay()
{
	Super::BeginPlay();

	InitUI();
}

void ASurvivorPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (IsLocalPlayerController())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}
}

void ASurvivorPlayerController::InitUI()
{
	if (!PrimaryLayoutClass)
	{
		UE_LOG(LogTemp, Error, TEXT("[SurvivorPC] InitUI: PrimaryLayoutClass is null!"));
		return;
	}

	UBNB_PrimaryLayout* Layout = CreateWidget<UBNB_PrimaryLayout>(this, PrimaryLayoutClass);
	if (!Layout)
	{
		UE_LOG(LogTemp, Error, TEXT("[SurvivorPC] InitUI: CreateWidget<PrimaryLayout> returned null!"));
		return;
	}

	Layout->AddToViewport(0);
	UE_LOG(LogTemp, Log, TEXT("[SurvivorPC] InitUI: PrimaryLayout added to viewport"));

	UBNB_UIManagerSubsystem* Mgr = UBNB_UIManagerSubsystem::Get(this);
	if (!Mgr)
	{
		UE_LOG(LogTemp, Error, TEXT("[SurvivorPC] InitUI: UIManagerSubsystem not found!"));
		return;
	}

	Mgr->RegisterPrimaryLayout(Layout);
	UE_LOG(LogTemp, Log, TEXT("[SurvivorPC] InitUI: PrimaryLayout registered with UIManager"));
}

void ASurvivorPlayerController::ShowGameOver()
{
	UE_LOG(LogTemp, Warning, TEXT("[SurvivorPC] ShowGameOver: pushing GameOver widget to Stack_Model..."));

	// 切换到 UI 模式，禁用 WASD 输入
	SetInputMode(FInputModeUIOnly());
	bShowMouseCursor = true;

	UBNB_UIManagerSubsystem* Mgr = UBNB_UIManagerSubsystem::Get(this);
	if (Mgr)
	{
		Mgr->PushWidgetAsync(
			BNB_UI_GameplayTags::Stack_Model,
			BNB_UI_GameplayTags::Widget_GameOver,
			[this](EBNB_PushWidgetState State, UBNB_ActivatableWidgetBase* Widget)
			{
				if (State == EBNB_PushWidgetState::AfterPush)
				{
					GameOverWidget = Widget;
					UE_LOG(LogTemp, Log, TEXT("[SurvivorPC] ShowGameOver: GameOver widget pushed to stack"));
				}
			});
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[SurvivorPC] ShowGameOver: UIManagerSubsystem not found!"));
	}
}

void ASurvivorPlayerController::ShowLevelUpPanel()
{
	UE_LOG(LogTemp, Warning, TEXT("[SurvivorPC] ShowLevelUpPanel: pushing LevelUp widget to Stack_Model..."));
	SetInputMode(FInputModeUIOnly());
	bShowMouseCursor = true;

	UBNB_UIManagerSubsystem* Mgr = UBNB_UIManagerSubsystem::Get(this);
	if (Mgr)
	{
		Mgr->PushWidgetAsync(
			BNB_UI_GameplayTags::Stack_Model,
			BNB_UI_GameplayTags::Widget_LevelUpPanel,
			[](EBNB_PushWidgetState State, UBNB_ActivatableWidgetBase* Widget)
			{
				if (State == EBNB_PushWidgetState::AfterPush)
				{
					UE_LOG(LogTemp, Log, TEXT("[SurvivorPC] LevelUp panel widget pushed to stack"));
				}
			});
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[SurvivorPC] ShowLevelUpPanel: UIManagerSubsystem not found!"));
	}
}
