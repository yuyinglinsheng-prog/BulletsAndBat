#include "SurvivorPawn.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Components/CapsuleComponent.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"

ASurvivorPawn::ASurvivorPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	// Capsule size
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	// Rotate mesh to align with movement direction
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));

	// Don't rotate character to camera direction
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Character movement - top-down 2D
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 720.f, 0.f);
	GetCharacterMovement()->bConstrainToPlane = true;
	GetCharacterMovement()->bSnapToPlaneAtStart = true;

	// Camera boom (spring arm)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetUsingAbsoluteRotation(true);
	CameraBoom->TargetArmLength = 1200.f;
	CameraBoom->SetRelativeRotation(FRotator(-60.f, 0.f, 0.f));
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 3.0f;

	// Top-down camera
	TopDownCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("TopDownCamera"));
	TopDownCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	TopDownCamera->bUsePawnControlRotation = false;
	TopDownCamera->SetFieldOfView(50.f);
}

void ASurvivorPawn::BeginPlay()
{
	Super::BeginPlay();

	UBNB_SpawnerSubsystem* SpawnerSys = GetWorld()->GetSubsystem<UBNB_SpawnerSubsystem>();
	SpawnerSys->RegisterPlayerPawn(this);
	SpawnerSys->StartSpawning();

	// 监听玩家死亡
	SpawnerSys->OnPlayerDied.AddUObject(this, &ASurvivorPawn::OnPlayerDeath);

	// ── [保留] Actor Interest 碰撞注册（当前由 CollisionProcessor Entity↔Entity 替换）──
	// 恢复使用：取消注释并在 CollisionProcessor 中启用 #if 1
#if 0
	FBNB_CollisionInterest PlayerCollision;
	PlayerCollision.Tag = "PlayerHit";
	PlayerCollision.Radius = 80.f;
	PlayerCollision.GetWorldPosition = [this]()
	{
		return GetActorLocation();
	};

	PlayerCollision.OnOverlap.AddUObject(this, &ASurvivorPawn::OnEnemyOverlap);

	SpawnerSys->RegisterCollisionInterest(MoveTemp(PlayerCollision));
#endif
}

void ASurvivorPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveForwardAction)
		{
			EnhancedInputComponent->BindAction(MoveForwardAction, ETriggerEvent::Triggered, this, &ASurvivorPawn::MoveForward);
		}
		if (MoveRightAction)
		{
			EnhancedInputComponent->BindAction(MoveRightAction, ETriggerEvent::Triggered, this, &ASurvivorPawn::MoveRight);
		}
	}
}

void ASurvivorPawn::MoveForward(const FInputActionValue& Value)
{
	const float AxisValue = Value.Get<float>();

	const FRotator Rotation = GetControlRotation();
	const FRotator YawRotation(0.f, Rotation.Yaw, 0.f);
	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

	AddMovementInput(ForwardDirection, AxisValue);
}

void ASurvivorPawn::MoveRight(const FInputActionValue& Value)
{
	const float AxisValue = Value.Get<float>();

	const FRotator Rotation = GetControlRotation();
	const FRotator YawRotation(0.f, Rotation.Yaw, 0.f);
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(RightDirection, AxisValue);
}

// ═══════════════════════════════════════════════════════
// 碰撞测试
// ═══════════════════════════════════════════════════════

void ASurvivorPawn::OnEnemyOverlap(const FMassEntityHandle& Entity, const FVector& OverlapPoint)
{
	//UE_LOG(LogTemp, Warning, TEXT("[BNB_Collision] Enemy hit player! EntityIndex=%d, OverlapPos=(%.0f, %.0f, %.0f)"),
	//	Entity.Index, OverlapPoint.X, OverlapPoint.Y, OverlapPoint.Z);
}

// ═══════════════════════════════════════════════════════
// 玩家死亡
// ═══════════════════════════════════════════════════════

void ASurvivorPawn::OnPlayerDeath()
{
	// 停止移动输入
	DisableInput(Cast<APlayerController>(GetController()));
	// 停止 CharacterMovement
	GetCharacterMovement()->DisableMovement();
	// 后续 MVP 后可在此处驱动死亡动画
}
