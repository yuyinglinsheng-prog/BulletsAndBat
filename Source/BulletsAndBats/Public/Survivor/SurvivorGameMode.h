#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SurvivorGameMode.generated.h"

class UBNB_SpawnerSubsystem;

/**
 * Game mode for the Vampire Survivors-style game.
 * Sets default Pawn and PlayerController classes.
 * Handles player death → GameOver UI and restart flow.
 */
UCLASS()
class BULLETSANDBATS_API ASurvivorGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASurvivorGameMode();

	virtual void BeginPlay() override;

	/** 玩家死亡回调（由 SpawnerSubsystem::OnPlayerDied 触发） */
	void OnPlayerDeath();

	/** 重新开始：重载当前关卡 */
	UFUNCTION(BlueprintCallable, Category = "Game")
	void RestartGame();

private:
	UPROPERTY(Transient)
	TObjectPtr<UBNB_SpawnerSubsystem> SpawnerSubsystem;
};
