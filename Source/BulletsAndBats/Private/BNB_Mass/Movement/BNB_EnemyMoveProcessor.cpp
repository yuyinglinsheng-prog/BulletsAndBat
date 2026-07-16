// BNB Mass Entity — Enemy Move Processor Implementation

#include "BNB_Mass/Movement/BNB_EnemyMoveProcessor.h"
#include "BNB_Mass/Movement/BNB_MovementFragments.h"
#include "BNB_Mass/EntityBuilders/BNB_CommonFragments.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "BNB_Mass/BNB_SpatialQuerySubsystem.h"
#include "MassMovementFragments.h"
#include "MassRepresentationFragments.h"
#include "MassLODFragments.h"
#include "MassEntityManager.h"
#include "MassEntityView.h"
#include "MassExecutionContext.h"
#include "Engine/World.h"

UBNB_EnemyMoveProcessor::UBNB_EnemyMoveProcessor()
	: EntityQuery(*this)
{
	ExecutionFlags = static_cast<int32>(EProcessorExecutionFlags::All);
	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Movement;
	ExecutionOrder.ExecuteAfter.Add(TEXT("UBNB_SpatialHashBuilderProcessor"));
	ExecutionOrder.ExecuteBefore.Add(TEXT("MassApplyMovementProcessor"));
}

void UBNB_EnemyMoveProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FMassDesiredMovementFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FBNB_MoveSpeedFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FBNB_SpeedModifierFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FAgentRadiusFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.RegisterWithProcessor(*this);
}

void UBNB_EnemyMoveProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	UWorld* World = EntityManager.GetWorld();
	const UBNB_SpawnerSubsystem* SpawnerSubsystem = World ? World->GetSubsystem<UBNB_SpawnerSubsystem>() : nullptr;
	const UBNB_SpatialQuerySubsystem* SpatialQuery = World ? World->GetSubsystem<UBNB_SpatialQuerySubsystem>() : nullptr;
	if (!SpawnerSubsystem || !SpatialQuery || !SpatialQuery->IsValid())
	{
		return;
	}
	const FVector PlayerLocation = SpawnerSubsystem->GetPlayerLocation();
	const FBNB_HashGrid& HashGrid = SpatialQuery->GetHashGrid();

	constexpr float SeparationDistance = 60.f;
	constexpr float SteeringWeight = 3.f;
	constexpr float AlignmentWeight = 0.5f;
	constexpr float SearchRadius = 130.f; // ~MaxRadius(30) + MaxRadius(30) + Separation(60) + margin

	EntityQuery.ForEachEntityChunk(Context, [&](FMassExecutionContext& Ctx)
	{
			const float DeltaTime = Ctx.GetDeltaTimeSeconds();
			auto DesiredMovements = Ctx.GetMutableFragmentView<FMassDesiredMovementFragment>();
			const auto& MoveSpeeds = Ctx.GetFragmentView<FBNB_MoveSpeedFragment>();
			const auto& SpeedMods = Ctx.GetFragmentView<FBNB_SpeedModifierFragment>();
			auto Transforms = Ctx.GetMutableFragmentView<FTransformFragment>();
			auto Velocities = Ctx.GetMutableFragmentView<FMassVelocityFragment>();
			const auto& AgentRadiis = Ctx.GetFragmentView<FAgentRadiusFragment>();
			const int32 Count = Ctx.GetNumEntities();

			// 复用此数组避免每 entity 重新分配
			TArray<FMassEntityHandle> Neighbors;

			for (int32 i = 0; i < Count; ++i)
			{
				const FMassEntityHandle MyEntity = Ctx.GetEntity(i);
				const FVector Pos = Transforms[i].GetTransform().GetLocation();
				const float MyRadius = AgentRadiis[i].Radius;

				// 朝玩家的吸引方向（投影到 XY 平面）+ 到达行为
				FVector ToPlayer = PlayerLocation - Pos;
				ToPlayer.Z = 0.f;
				const float DistToPlayer = ToPlayer.Size();
				ToPlayer = ToPlayer / FMath::Max(DistToPlayer, 1.f);
				const float FullSpeed = MoveSpeeds[i].BaseSpeed * SpeedMods[i].Modifier;

				constexpr float StopRadius = 60.f;
				constexpr float SlowRadius = 200.f;
				float ArrivalSpeed;
				if (DistToPlayer < StopRadius)
				{
					ArrivalSpeed = 0.f;
				}
				else if (DistToPlayer < SlowRadius)
				{
					ArrivalSpeed = FullSpeed * (DistToPlayer - StopRadius) / (SlowRadius - StopRadius);
				}
				else
				{
					ArrivalSpeed = FullSpeed;
				}

				// ── 滞回停止：防止在 StopRadius 边界来回振荡 ──
			// 本帧 Velocity≈0 说明上帧已停 → 使用扩大的停止半径，"粘"住不动
				constexpr float HysteresisMargin = 30.f;
				const bool bWasStopped = Velocities[i].Value.IsNearlyZero(1.f);
				const float EffectiveStopDist = bWasStopped ? StopRadius + HysteresisMargin : StopRadius;

				if (DistToPlayer < EffectiveStopDist)
				{
					DesiredMovements[i].DesiredVelocity = FVector::ZeroVector;
					Velocities[i].Value = FVector::ZeroVector;
					continue;
				}

				// ── 移动中：邻居分离 + 对齐 ──
				FVector SteerDir = ToPlayer;
				int32 NeighborCount = 0;
				FVector AvgNeighborVel(0.f);

				const FBox QueryBox(
					Pos - FVector(SearchRadius, SearchRadius, 100.f),
					Pos + FVector(SearchRadius, SearchRadius, 100.f));
				Neighbors.Reset();
				HashGrid.QuerySmall(QueryBox, Neighbors);

				for (FMassEntityHandle OtherEntity : Neighbors)
				{
					if (OtherEntity == MyEntity)
					{
						continue;
					}

					// 空间哈希网格是增量维护的无类型容器，Entity 销毁→Remove 存在延迟，
					// 可能在 QuerySmall 返回的 Handle 对应 Entity 已被 Defer().DestroyEntity() 销毁。
					// IsEntityValid 过滤掉这些过时 Handle，避免访问已释放的 Fragment 内存。
					if (!EntityManager.IsEntityValid(OtherEntity))
					{
						continue;
					}

					// 白名单：只对标记了 FBNB_FlockingParticipantTag 的 Entity 计算分离/对齐
					// 投射物、PlayerProxyEntity、拾取物等无此 Tag 的 Entity 自动跳过
					if (!FMassEntityView(EntityManager, OtherEntity).HasTag<FBNB_FlockingParticipantTag>())
					{
						continue;
					}

				const FTransformFragment* OtherTransform = EntityManager.GetFragmentDataPtr<FTransformFragment>(OtherEntity);
					if (!OtherTransform)
					{
						continue;
					}

					// ── 对齐：累加所有邻居的速度方向 ──
					if (const FMassVelocityFragment* OtherVel = EntityManager.GetFragmentDataPtr<FMassVelocityFragment>(OtherEntity))
					{
						AvgNeighborVel += OtherVel->Value;
						++NeighborCount;
					}

					const FAgentRadiusFragment* OtherRadiusFrag = EntityManager.GetFragmentDataPtr<FAgentRadiusFragment>(OtherEntity);
					const float OtherRadius = OtherRadiusFrag ? OtherRadiusFrag->Radius : 30.f;

					// ── 分离 ──
					const FVector Delta = Pos - OtherTransform->GetTransform().GetLocation();
					const FVector Delta2D(Delta.X, Delta.Y, 0.f);
					const float Dist = Delta.Size();
					const float Dist2D = Delta2D.Size();
					const float MinDist = MyRadius + OtherRadius + SeparationDistance;
					if (Dist < MinDist && Dist2D > KINDA_SMALL_NUMBER)
					{
						const FVector AwayDir = Delta2D / Dist2D;
						const float Weight = 1.f - (Dist / MinDist);
						SteerDir += AwayDir * Weight * SteeringWeight;
					}
				}

				// ── 应用对齐转向力 ──
				if (NeighborCount > 0)
				{
					AvgNeighborVel /= static_cast<float>(NeighborCount);
					AvgNeighborVel.Z = 0.f;
					if (AvgNeighborVel.SizeSquared() > KINDA_SMALL_NUMBER)
					{
						SteerDir += AvgNeighborVel.GetSafeNormal() * AlignmentWeight;
					}
				}

				SteerDir.Z = 0.f;
				SteerDir.Normalize();
				DesiredMovements[i].DesiredVelocity = SteerDir * ArrivalSpeed;

				// 指数平滑朝向
				{
					constexpr float OrientationSmoothingTime = 0.3f;
					const FVector Vel2D(Velocities[i].Value.X, Velocities[i].Value.Y, 0.f);
					if (Vel2D.SizeSquared() > FMath::Square(10.f))
					{
						FTransform& Transform = Transforms[i].GetMutableTransform();
						const float CurrentYaw = Transform.GetRotation().Rotator().Yaw;
						const float DesiredYaw = FRotationMatrix::MakeFromX(Vel2D.GetSafeNormal()).Rotator().Yaw;
						const float Alpha = 1.0f - FMath::Exp(-DeltaTime / OrientationSmoothingTime);
						const float SmoothedYaw = CurrentYaw + FMath::FindDeltaAngleDegrees(CurrentYaw, DesiredYaw) * Alpha;
						Transform.SetRotation(FQuat(FVector::UpVector, FMath::DegreesToRadians(SmoothedYaw)));
					}
				}
			}
		});
}
