// Copyright BNB Project. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MassEntityHandle.h"
#include "SurvivorPawn.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
struct FInputActionValue;

/**
 * Player-controlled character for a Vampire Survivors-style game.
 * Top-down camera with WASD movement.
 */
UCLASS()
class BULLETSANDBATS_API ASurvivorPawn : public ACharacter
{
	GENERATED_BODY()

public:
	ASurvivorPawn();

protected:
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	virtual void BeginPlay() override;

private:
	// Components
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> TopDownCamera;

	// Input actions (set in Blueprint / editor)
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> MoveForwardAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> MoveRightAction;

	// Movement
	void MoveForward(const FInputActionValue& Value);
	void MoveRight(const FInputActionValue& Value);

	// ── 碰撞测试回调 ───────────────────────────────────
	void OnEnemyOverlap(const FMassEntityHandle& Entity, const FVector& OverlapPoint);

	// ── 玩家死亡 ───────────────────────────────────────
	void OnPlayerDeath();
};
