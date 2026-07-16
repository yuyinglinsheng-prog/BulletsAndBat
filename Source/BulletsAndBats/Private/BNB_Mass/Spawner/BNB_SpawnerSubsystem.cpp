// BNB Mass Entity — Spawner Subsystem Implementation


#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "BNB_Mass/Spawner/BNB_AIControllerPool.h"
#include "Survivor/SurvivorPawn.h"
#include "Survivor/BNB_UpgradeSubsystem.h"
#include "BNB_Mass/EntityRegistry/BNB_EntityRegistry.h"
#include "BNB_Mass/Representation/BNB_RepresentationSubsystem.h"
#include "BNB_Mass/GameData/BNB_EntityCombatSubsystem.h"
#include "BNB_Mass/GameData/BNB_WaveCompositionSubsystem.h"
#include "BNB_Mass/GameData/BNB_GameDataSettings.h"
#include "BNB_Mass/EntityBuilders/BNB_EntitySetup.h"
#include "BNB_Mass/BNB_Mass_GameplayTags.h"
#include "BNB_Mass/Movement/BNB_MovementFragments.h"
#include "BNB_Mass/EntityBuilders/BNB_CommonFragments.h"
#include "BNB_Mass/BNB_SpatialQuerySubsystem.h"
#include "MassEntityManager.h"
#include "MassEntityUtils.h"
#include "MassCommonFragments.h"
#include "MassSimulationSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Curves/CurveFloat.h"

void UBNB_SpawnerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	EntityCombatSubsystem = Collection.InitializeDependency<UBNB_EntityCombatSubsystem>();
	EntityRegistry = Collection.InitializeDependency<UBNB_EntityRegistrySubsystem>();
	RepresentationSubsystem = Collection.InitializeDependency<UBNB_RepresentationSubsystem>();
	WaveCompositionSubsystem = Collection.InitializeDependency<UBNB_WaveCompositionSubsystem>();

	check(EntityCombatSubsystem);
	check(EntityRegistry);
	check(RepresentationSubsystem);
	check(WaveCompositionSubsystem);

	AIControllerPool = NewObject<UBNB_AIControllerPool>(this);

	UE_LOG(LogTemp, Log, TEXT("[BNB_Spawner] Initialized"));
}

void UBNB_SpawnerSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	UMassSimulationSubsystem* SimSubsystem = InWorld.GetSubsystem<UMassSimulationSubsystem>();
	if (!SimSubsystem)
	{
		UE_LOG(LogTemp, Error, TEXT("[BNB_Spawner] OnWorldBeginPlay: UMassSimulationSubsystem not found!"));
		return;
	}

	LoadDifficultyCurves();
}

void UBNB_SpawnerSubsystem::Deinitialize()
{
	PlayerPawn.Reset();
	EntityCombatSubsystem = nullptr;
	EntityRegistry = nullptr;
	RepresentationSubsystem = nullptr;
	WaveCompositionSubsystem = nullptr;

	EnemyCountCurve = nullptr;
	EnemyHPModifierCurve = nullptr;
	EnemyAttackModifierCurve = nullptr;
	EnemySpeedModifierCurve = nullptr;
	SpawnRateCurve = nullptr;
	XPModifierCurve = nullptr;
	WaveIntervalCurve = nullptr;

	Super::Deinitialize();
}

TStatId UBNB_SpawnerSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBNB_SpawnerSubsystem, STATGROUP_Tickables);
}

// ═══════════════════════════════════════════════════════
// 单例
// ═══════════════════════════════════════════════════════

UBNB_SpawnerSubsystem* UBNB_SpawnerSubsystem::Get(TNotNull<const UWorld*> World)
{
	return World->GetSubsystem<UBNB_SpawnerSubsystem>();
}

UBNB_SpawnerSubsystem& UBNB_SpawnerSubsystem::GetChecked(TNotNull<const UWorld*> World)
{
	UBNB_SpawnerSubsystem* Result = Get(World);
	check(Result);
	return *Result;
}

// ═══════════════════════════════════════════════════════
// 玩家引用
// ═══════════════════════════════════════════════════════

void UBNB_SpawnerSubsystem::RegisterPlayerPawn(ASurvivorPawn* InPlayerPawn)
{
	if (InPlayerPawn)
	{
		PlayerPawn = InPlayerPawn;
		UE_LOG(LogTemp, Log, TEXT("[BNB_Spawner] Player Pawn registered: %s"), *InPlayerPawn->GetName());

		// 立即创建 Player Proxy Entity
		CreatePlayerEntity();
	}
}

FVector UBNB_SpawnerSubsystem::GetPlayerLocation() const
{
	if (PlayerPawn.IsValid())
	{
		return PlayerPawn->GetActorLocation();
	}
	return FVector::ZeroVector;
}

FRotator UBNB_SpawnerSubsystem::GetPlayerRotation() const
{
	if (PlayerPawn.IsValid())
	{
		return PlayerPawn->GetActorRotation();
	}
	return FRotator::ZeroRotator;
}

// ═══════════════════════════════════════════════════════
// 碰撞兴趣点注册
// ═══════════════════════════════════════════════════════

int32 UBNB_SpawnerSubsystem::RegisterCollisionInterest(FBNB_CollisionInterest&& Interest)
{
	const int32 Handle = NextInterestHandle++;
	CollisionInterests.Add(Handle, MoveTemp(Interest));
	UE_LOG(LogTemp, Log, TEXT("[BNB_Spawner] Collision interest registered: %s (handle=%d)"),
		*Interest.Tag.ToString(), Handle);
	return Handle;
}

void UBNB_SpawnerSubsystem::UnregisterCollisionInterest(int32 Handle)
{
	if (CollisionInterests.Remove(Handle) > 0)
	{
		UE_LOG(LogTemp, Log, TEXT("[BNB_Spawner] Collision interest unregistered: handle=%d"), Handle);
	}
}

// ═══════════════════════════════════════════════════════
// 生成控制
// ═══════════════════════════════════════════════════════

void UBNB_SpawnerSubsystem::StartSpawning()
{
	bSpawnerEnabled = true;
	CurrentWave = 0;
	TimeToNextWave = 0.f; // 立即进入第一波

	UE_LOG(LogTemp, Log, TEXT("[BNB_Spawner] Spawning started"));
}

void UBNB_SpawnerSubsystem::StopSpawning()
{
	bSpawnerEnabled = false;
	UE_LOG(LogTemp, Log, TEXT("[BNB_Spawner] Spawning stopped"));
}

// ═══════════════════════════════════════════════════════
// Tick
// ═══════════════════════════════════════════════════════

void UBNB_SpawnerSubsystem::Tick(float DeltaTime)
{
	if (!bSpawnerEnabled || bPlayerDead)
	{
		return;
	}

	// 升级面板打开时暂停刷怪
	if (UBNB_UpgradeSubsystem* UpgradeSub = GetWorld()->GetSubsystem<UBNB_UpgradeSubsystem>())
	{
		if (UpgradeSub->IsGamePaused())
		{
			return;
		}
	}

	if (!PlayerPawn.IsValid())
	{
		return;
	}

	// ── 波次推进（双条件：计时器到期 或 敌人清空）─────
	TimeToNextWave -= DeltaTime;

	bool bShouldAdvance = (TimeToNextWave <= 0.f);

	// 敌人清空也推进（Wave 0 是预启动状态，不触发此条件）
	if (CurrentWave > 0 && CountAllEnemies() == 0)
	{
		bShouldAdvance = true;
	}

	if (bShouldAdvance)
	{
		AdvanceWave();
	}

	// ── 计算目标数量：曲线 × 组合乘数（无曲线时回退线性公式）────────
	float CountMult = GetEnemyCountMultiplier();
	if (const FBNB_WaveCompositionRow* Comp = WaveCompositionSubsystem->FindComposition(CurrentWave))
	{
		CountMult *= Comp->CountMultiplier;
	}
	int32 TargetEnemyCount = FMath::RoundToInt((float)BaseEnemyCount * CountMult);
	TargetEnemyCount = FMath::Min(TargetEnemyCount, MaxAliveEnemies);

	// 每 Tick 生成数量受曲线控制（无曲线时回退 MaxSpawnsPerTick）
	const int32 MaxSpawningThisTick = FMath::Max(FMath::RoundToInt(GetSpawnRate()), 1);

	const int32 CurrentAlive = CountAllEnemies();
	const int32 NeedToSpawn = TargetEnemyCount - CurrentAlive;
	const int32 SpawnThisTick = FMath::Min(NeedToSpawn, MaxSpawningThisTick);

	for (int32 i = 0; i < SpawnThisTick; ++i)
	{
		const FGameplayTag EnemyType = WaveCompositionSubsystem->PickRandomEnemyType(
			CurrentWave, EntityCombatSubsystem);
		SpawnEnemy(EnemyType);
	}

	// ── 定期清理远离玩家的实体 ─────────────────────────
	TimeSinceLastCull += DeltaTime;
	if (TimeSinceLastCull >= CullIntervalSec)
	{
		TimeSinceLastCull = 0.f;
		CullDistantEntities();
	}
}

// ═══════════════════════════════════════════════════════
// 波次管理
// ═══════════════════════════════════════════════════════

void UBNB_SpawnerSubsystem::AdvanceWave()
{
	++CurrentWave;

	const float Interval = GetWaveInterval();

	UE_LOG(LogTemp, Log, TEXT("[BNB_Spawner] Wave %d started! Interval=%.1fs"),
		CurrentWave, Interval);

	TimeToNextWave = Interval;
}

// ═══════════════════════════════════════════════════════
// 生成
// ═══════════════════════════════════════════════════════

FMassEntityHandle UBNB_SpawnerSubsystem::SpawnEnemy(FGameplayTag EnemyType)
{
	const UWorld* World = GetWorld();
	check(World);

	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(*World);
	UE::Mass::FEntityBuilder Builder = EntityManager.MakeEntityBuilder();

	// ── 一站式配置渲染 Fragment + Tag ──────────────────
	check(RepresentationSubsystem);
	check(EntityCombatSubsystem);
	BNB::EntitySetup::AddRegistry(Builder, EnemyType);
	BNB::EntitySetup::AddMovement(Builder);
	BNB::EntitySetup::AddCombat(Builder);
	Builder.Add<FBNB_GridCellLocationFragment>();
	RepresentationSubsystem->InjectRenderingCapability(Builder, EnemyType);

	const FVector SpawnLocation = CalculateSpawnLocation();

	FTransformFragment TransformFragment;
	TransformFragment.GetMutableTransform() = FTransform(SpawnLocation);
	Builder.Add<FTransformFragment>(TransformFragment);

	const FMassEntityHandle Entity = Builder.Commit();

	if (Entity.IsSet())
	{
		const float HPMod = GetEnemyHPModifier();
		const float AtkMod = GetEnemyAttackModifier();
		const float SpdMod = GetEnemySpeedModifier();
		const float XPMod = GetXPModifier();

		// 战斗属性从 DT_EntityCombat 读取，应用难度倍率
		if (const FBNB_EntityCombatRow* CombatData = EntityCombatSubsystem->FindCombatData(EnemyType))
		{
			if (FBNB_CombatStatsFragment* Stats = EntityManager.GetFragmentDataPtr<FBNB_CombatStatsFragment>(Entity))
			{
				Stats->MaxHP = CombatData->MaxHP * HPMod;
				Stats->CurrentHP = Stats->MaxHP;
				Stats->AttackPower = CombatData->AttackPower * AtkMod;
				Stats->Defense = CombatData->Defense;
			}

			if (FBNB_XPFragment* XP = EntityManager.GetFragmentDataPtr<FBNB_XPFragment>(Entity))
			{
				XP->XPValue = FMath::RoundToInt((float)CombatData->XPReward * XPMod);
			}

			if (FBNB_MoveSpeedFragment* MoveSpeedFrag = EntityManager.GetFragmentDataPtr<FBNB_MoveSpeedFragment>(Entity))
			{
				MoveSpeedFrag->BaseSpeed = CombatData->MoveSpeed * SpdMod;
			}
		}

		// 碰撞半径从 DT_EntityVisual 读取
		if (const FBNB_EntityVisualRow* VisualData = RepresentationSubsystem->GetVisualRow(EnemyType))
		{
			if (FAgentRadiusFragment* RadiusFrag = EntityManager.GetFragmentDataPtr<FAgentRadiusFragment>(Entity))
			{
				RadiusFrag->Radius = VisualData->CollisionRadius;
			}
		}

		EntityRegistry->RegisterEntityDirect(Entity, EnemyType);
	}

	return Entity;
}

FVector UBNB_SpawnerSubsystem::CalculateSpawnLocation() const
{
	if (!PlayerPawn.IsValid())
	{
		return FVector::ZeroVector;
	}

	const FVector PlayerLocation = PlayerPawn->GetActorLocation();

	APlayerController* PC = PlayerPawn->GetController<APlayerController>();
	if (!PC)
	{
		const float Angle = FMath::FRandRange(0.f, 2.f * UE_PI);
		const float Dist = FMath::FRandRange(1000.f, 2000.f);
		return PlayerLocation + FVector(FMath::Cos(Angle) * Dist, FMath::Sin(Angle) * Dist, 0.f);
	}

	ULocalPlayer* LocalPlayer = PC->GetLocalPlayer();
	if (!LocalPlayer || !LocalPlayer->ViewportClient)
	{
		const float Angle = FMath::FRandRange(0.f, 2.f * UE_PI);
		const float Dist = FMath::FRandRange(1000.f, 2000.f);
		return PlayerLocation + FVector(FMath::Cos(Angle) * Dist, FMath::Sin(Angle) * Dist, 0.f);
	}

	FVector2D ViewportSize;
	LocalPlayer->ViewportClient->GetViewportSize(OUT ViewportSize);

	const float PlayerZ = PlayerLocation.Z;

	// 线段-平面求交（与 Z=PlayerZ 水平面）
	auto IntersectZPlane = [PlayerZ](const FVector& Origin, const FVector& Dir) -> FVector
	{
		if (FMath::IsNearlyZero(Dir.Z))
		{
			return Origin;
		}
		const float T = (PlayerZ - Origin.Z) / Dir.Z;
		return Origin + Dir * T;
	};

	// 投影屏幕四角到玩家水平面
	FVector TopLeftDir, BotRightDir;
	FVector TopLeftOrigin, BotRightOrigin;
	if (!PC->DeprojectScreenPositionToWorld(0.f, 0.f, OUT TopLeftOrigin, OUT TopLeftDir) ||
		!PC->DeprojectScreenPositionToWorld(ViewportSize.X, ViewportSize.Y, OUT BotRightOrigin, OUT BotRightDir))
	{
		const float Angle = FMath::FRandRange(0.f, 2.f * UE_PI);
		const float Dist = FMath::FRandRange(1000.f, 2000.f);
		return PlayerLocation + FVector(FMath::Cos(Angle) * Dist, FMath::Sin(Angle) * Dist, 0.f);
	}

	const FVector TopLeftWorld = IntersectZPlane(TopLeftOrigin, TopLeftDir);
	const FVector BotRightWorld = IntersectZPlane(BotRightOrigin, BotRightDir);

	const float HalfViewW = FMath::Abs(BotRightWorld.X - TopLeftWorld.X) * 0.5f + ScreenEdgePadding;
	const float HalfViewH = FMath::Abs(BotRightWorld.Y - TopLeftWorld.Y) * 0.5f + ScreenEdgePadding;

	// 屏幕边缘随机选点
	const int32 Edge = FMath::RandRange(0, 3);
	float OX = 0.f, OY = 0.f;
	switch (Edge)
	{
	case 0: OX = FMath::FRandRange(-HalfViewW, HalfViewW); OY = -HalfViewH; break;
	case 1: OX = FMath::FRandRange(-HalfViewW, HalfViewW); OY =  HalfViewH; break;
	case 2: OX = -HalfViewW; OY = FMath::FRandRange(-HalfViewH, HalfViewH); break;
	case 3: OX =  HalfViewW; OY = FMath::FRandRange(-HalfViewH, HalfViewH); break;
	}

	const FVector CenterWorld = (TopLeftWorld + BotRightWorld) * 0.5f;
	return CenterWorld + FVector(OX, OY, 0.f);
}

// ═══════════════════════════════════════════════════════
// 清理
// ═══════════════════════════════════════════════════════

void UBNB_SpawnerSubsystem::CullDistantEntities()
{
	if (!PlayerPawn.IsValid())
	{
		return;
	}

	const FVector PlayerLocation = PlayerPawn->GetActorLocation();
	const float CullDistSq = CullDistanceFromPlayer * CullDistanceFromPlayer;

	TArray<FMassEntityHandle> Enemies;
	EntityRegistry->GetEntitiesByMetaTypeFamily(BNB_Mass_GameplayTags::MetaType_Enemy, OUT Enemies);

	if (Enemies.Num() == 0)
	{
		return;
	}

	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(*GetWorld());

	for (const FMassEntityHandle& Entity : Enemies)
	{
		if (!EntityManager.IsEntityValid(Entity))
		{
			continue;
		}

		const FTransformFragment* TransformFrag = EntityManager.GetFragmentDataPtr<FTransformFragment>(Entity);
		if (!TransformFrag)
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(TransformFrag->GetTransform().GetLocation(), PlayerLocation);
		if (DistSq > CullDistSq)
		{
			// 销毁前从空间网格摘除
			if (UBNB_SpatialQuerySubsystem* Sq = GetWorld()->GetSubsystem<UBNB_SpatialQuerySubsystem>())
			{
				if (Sq->IsValid())
				{
					if (const FBNB_GridCellLocationFragment* CellLoc = EntityManager.GetFragmentDataPtr<FBNB_GridCellLocationFragment>(Entity))
					{
						if (CellLoc->bInGrid)
						{
							const FVector Center(CellLoc->LastCenter);
							const FBox OldBounds(Center - FVector(CellLoc->LastRadius, CellLoc->LastRadius, 100.f),
								Center + FVector(CellLoc->LastRadius, CellLoc->LastRadius, 100.f));
							Sq->RemoveFromGrid(Entity, OldBounds);
						}
					}
				}
			}
			EntityManager.Defer().DestroyEntity(Entity);
		}
	}
}

// ═══════════════════════════════════════════════════════
// Player Proxy Entity
// ═══════════════════════════════════════════════════════

void UBNB_SpawnerSubsystem::CreatePlayerEntity()
{
	const UWorld* World = GetWorld();
	check(World);

	// 如果已有 PlayerEntity，先销毁旧的（热重载场景）
	if (PlayerEntity.IsSet())
	{
		FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(*World);
		if (EntityManager.IsEntityValid(PlayerEntity))
		{
			EntityManager.Defer().DestroyEntity(PlayerEntity);
		}
		PlayerEntity.Reset();
	}

	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(*World);
	UE::Mass::FEntityBuilder Builder = EntityManager.MakeEntityBuilder();

	// ── PlayerEntity 战斗 Fragment 与 Enemy 完全一致 ──
	// 不需要移动相关 Fragment（由 Actor 的 CharacterMovement 驱动）
	using namespace BNB_Mass_GameplayTags;
	BNB::EntitySetup::AddRegistry(Builder, MetaType_Player);
	BNB::EntitySetup::AddCombat(Builder);
	Builder.Add<FBNB_PlayerLevelFragment>();       // 经验/等级/升级计数
	Builder.Add<FBNB_SpeedModifierFragment>(); // 满足 SkillEffectProcessor Query 要求（信号路由匹配用）
	Builder.Add<FBNB_GridCellLocationFragment>();

	// 碰撞半径（参与空间哈希网格，使 Enemy/Projectile 可通过网格查询到 PlayerEntity）
	FAgentRadiusFragment AgentRadius;
	AgentRadius.Radius = 80.f;
	if (const FBNB_EntityVisualRow* VisualData = RepresentationSubsystem->GetVisualRow(MetaType_Player))
	{
		AgentRadius.Radius = VisualData->CollisionRadius;
	}
	Builder.Add<FAgentRadiusFragment>(AgentRadius);

	RepresentationSubsystem->InjectRenderingCapability(Builder, MetaType_Player);

	const FVector PlayerLoc = GetPlayerLocation();
	FTransformFragment TransformFragment;
	TransformFragment.GetMutableTransform() = FTransform(PlayerLoc);
	Builder.Add<FTransformFragment>(TransformFragment);

	PlayerEntity = Builder.Commit();

	// ── 设定玩家初始战斗属性（从 DT_EntityCombat 读取） ─
	if (PlayerEntity.IsSet())
	{
		if (const FBNB_EntityCombatRow* CombatData = EntityCombatSubsystem->FindCombatData(MetaType_Player))
		{
			if (FBNB_CombatStatsFragment* Stats = EntityManager.GetFragmentDataPtr<FBNB_CombatStatsFragment>(PlayerEntity))
			{
				Stats->MaxHP = CombatData->MaxHP;
				Stats->CurrentHP = CombatData->MaxHP;
				Stats->AttackPower = CombatData->AttackPower;
			}
		}

		EntityRegistry->RegisterEntityDirect(PlayerEntity, MetaType_Player);
	}

	UE_LOG(LogTemp, Log, TEXT("[BNB_Spawner] PlayerEntity created: Index=%d, Serial=%d"),
		PlayerEntity.Index, PlayerEntity.SerialNumber);
}

// ═══════════════════════════════════════════════════════
// 投射物生成
// ═══════════════════════════════════════════════════════

FMassEntityHandle UBNB_SpawnerSubsystem::SpawnProjectile(
	const FVector& SpawnPosition,
	const FVector& Direction,
	int32 SkillID,
	int64 SourceSerial,
	float Speed,
	float LifeSpan,
	bool bPierce,
	float DamageScale)
{
	const UWorld* World = GetWorld();
	check(World);

	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(*World);
	UE::Mass::FEntityBuilder Builder = EntityManager.MakeEntityBuilder();

	using namespace BNB_Mass_GameplayTags;
	check(RepresentationSubsystem);
	BNB::EntitySetup::AddRegistry(Builder, MetaType_Projectile);
	BNB::EntitySetup::AddProjectile(Builder);
	Builder.Add<FBNB_GridCellLocationFragment>();
	RepresentationSubsystem->InjectRenderingCapability(Builder, MetaType_Projectile);

	FTransformFragment TransformFragment;
	TransformFragment.GetMutableTransform() = FTransform(Direction.Rotation(), SpawnPosition);
	Builder.Add<FTransformFragment>(TransformFragment);

	const FMassEntityHandle Entity = Builder.Commit();

	if (Entity.IsSet())
	{
		// 碰撞半径从 DT_EntityVisual 读取
		if (const FBNB_EntityVisualRow* VisualData = RepresentationSubsystem->GetVisualRow(MetaType_Projectile))
		{
			if (FAgentRadiusFragment* RadiusFrag = EntityManager.GetFragmentDataPtr<FAgentRadiusFragment>(Entity))
			{
				RadiusFrag->Radius = VisualData->CollisionRadius;
			}
		}

		if (FBNB_ProjectileFragment* ProjFrag = EntityManager.GetFragmentDataPtr<FBNB_ProjectileFragment>(Entity))
		{
			ProjFrag->SkillID = SkillID;
			ProjFrag->SourceEntitySerial = SourceSerial;
			ProjFrag->Speed = Speed;
			ProjFrag->LifeSpan = LifeSpan;
			ProjFrag->bPierce = bPierce;
			ProjFrag->DamageScale = DamageScale;
		}

		if (FMassVelocityFragment* VelFrag = EntityManager.GetFragmentDataPtr<FMassVelocityFragment>(Entity))
		{
			VelFrag->Value = Direction * Speed;
		}

		EntityRegistry->RegisterEntityDirect(Entity, MetaType_Projectile);
	}

	return Entity;
}

// ═══════════════════════════════════════════════════════
// 难度曲线
// ═══════════════════════════════════════════════════════

void UBNB_SpawnerSubsystem::LoadDifficultyCurves()
{
	const UBNB_GameDataSettings* Settings = GetDefault<UBNB_GameDataSettings>();
	if (!Settings)
	{
		return;
	}

	auto LoadCurve = [](const FSoftObjectPath& Path) -> UCurveFloat*
	{
		if (Path.IsValid())
		{
			return Cast<UCurveFloat>(Path.TryLoad());
		}
		return nullptr;
	};

	EnemyCountCurve        = LoadCurve(Settings->EnemyCountCurve);
	EnemyHPModifierCurve   = LoadCurve(Settings->EnemyHPModifierCurve);
	EnemyAttackModifierCurve = LoadCurve(Settings->EnemyAttackModifierCurve);
	EnemySpeedModifierCurve  = LoadCurve(Settings->EnemySpeedModifierCurve);
	SpawnRateCurve         = LoadCurve(Settings->SpawnRateCurve);
	XPModifierCurve        = LoadCurve(Settings->XPModifierCurve);
	WaveIntervalCurve      = LoadCurve(Settings->WaveIntervalCurve);
}

float UBNB_SpawnerSubsystem::GetDifficultyValue(UCurveFloat* Curve, float FallbackValue, float Wave) const
{
	return Curve ? Curve->GetFloatValue(Wave) : FallbackValue;
}

float UBNB_SpawnerSubsystem::GetEnemyCountMultiplier() const
{
	// 无曲线时回退线性公式：(BaseEnemyCount + Wave * Increment) / BaseEnemyCount 作为乘数
	if (EnemyCountCurve)
	{
		return EnemyCountCurve->GetFloatValue(static_cast<float>(CurrentWave)) / static_cast<float>(BaseEnemyCount);
	}
	const float LinearCount = static_cast<float>(BaseEnemyCount + CurrentWave * EnemyCountIncrementPerWave);
	return LinearCount / static_cast<float>(BaseEnemyCount);
}

float UBNB_SpawnerSubsystem::GetEnemyHPModifier() const
{
	return GetDifficultyValue(EnemyHPModifierCurve, 1.0f, static_cast<float>(CurrentWave));
}

float UBNB_SpawnerSubsystem::GetEnemyAttackModifier() const
{
	return GetDifficultyValue(EnemyAttackModifierCurve, 1.0f, static_cast<float>(CurrentWave));
}

float UBNB_SpawnerSubsystem::GetEnemySpeedModifier() const
{
	return GetDifficultyValue(EnemySpeedModifierCurve, 1.0f, static_cast<float>(CurrentWave));
}

float UBNB_SpawnerSubsystem::GetSpawnRate() const
{
	return GetDifficultyValue(SpawnRateCurve, static_cast<float>(MaxSpawnsPerTick), static_cast<float>(CurrentWave));
}

float UBNB_SpawnerSubsystem::GetXPModifier() const
{
	return GetDifficultyValue(XPModifierCurve, 1.0f, static_cast<float>(CurrentWave));
}

int32 UBNB_SpawnerSubsystem::CountAllEnemies() const
{
	TArray<FMassEntityHandle> All;
	EntityRegistry->GetEntitiesByMetaTypeFamily(BNB_Mass_GameplayTags::MetaType_Enemy, OUT All);
	return All.Num();
}

void UBNB_SpawnerSubsystem::MarkPlayerDead()
{
	if (bPlayerDead)
	{
		return; // 防重入（如多个 Processor 同时检测到死亡）
	}
	bPlayerDead = true;

	UE_LOG(LogTemp, Warning, TEXT("[BNB_Spawner] MarkPlayerDead: Player death confirmed. Broadcasting OnPlayerDied..."));

	OnPlayerDied.Broadcast();
}

float UBNB_SpawnerSubsystem::GetWaveInterval() const
{
	return GetDifficultyValue(WaveIntervalCurve, WaveIntervalSeconds, static_cast<float>(CurrentWave));
}
