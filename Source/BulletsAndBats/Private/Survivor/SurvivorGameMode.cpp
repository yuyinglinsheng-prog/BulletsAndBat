#include "SurvivorGameMode.h"
#include "SurvivorPawn.h"
#include "SurvivorPlayerController.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

ASurvivorGameMode::ASurvivorGameMode()
{
	DefaultPawnClass = ASurvivorPawn::StaticClass();
	PlayerControllerClass = ASurvivorPlayerController::StaticClass();
}

void ASurvivorGameMode::BeginPlay()
{
	Super::BeginPlay();

	SpawnerSubsystem = GetWorld()->GetSubsystem<UBNB_SpawnerSubsystem>();
	if (SpawnerSubsystem)
	{
		SpawnerSubsystem->OnPlayerDied.AddUObject(this, &ASurvivorGameMode::OnPlayerDeath);
	}
}

void ASurvivorGameMode::OnPlayerDeath()
{
	// 停止刷怪
	if (SpawnerSubsystem)
	{
		SpawnerSubsystem->StopSpawning();
	}

	// 通知 PlayerController 弹出 GameOver UI
	if (ASurvivorPlayerController* PC = Cast<ASurvivorPlayerController>(
		UGameplayStatics::GetPlayerController(this, 0)))
	{
		PC->ShowGameOver();
	}
}

void ASurvivorGameMode::RestartGame()
{
	// 重置鼠标状态（OpenLevel 重建 PC 会恢复默认隐藏，此处显式保证）
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());
	}

	const FName LevelName = FName(*UGameplayStatics::GetCurrentLevelName(this, true));
	UGameplayStatics::OpenLevel(this, LevelName);
}
