// BNB Mass Entity — Collision Processor Implementation

#include "BNB_Mass/Collision/BNB_CollisionProcessor.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "BNB_Mass/BNB_SpatialQuerySubsystem.h"
#include "BNB_Mass/EntityBuilders/BNB_CommonFragments.h"
#include "BNB_Mass/BNB_Mass_Signals.h"
#include "MassExecutionContext.h"
#include "MassSignalSubsystem.h"
#include "MassEntityManager.h"
#include "Engine/World.h"

UBNB_CollisionProcessor::UBNB_CollisionProcessor()
	: EntityQuery(*this)
{
	ExecutionFlags = static_cast<int32>(EProcessorExecutionFlags::All);
	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Movement;
	ExecutionOrder.ExecuteAfter.Add(TEXT("UBNB_SpatialHashBuilderProcessor"));
}

void UBNB_CollisionProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FAgentRadiusFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.RegisterWithProcessor(*this);
}

void UBNB_CollisionProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	UWorld* World = EntityManager.GetWorld();
	UBNB_SpawnerSubsystem* SpawnerSys = World ? World->GetSubsystem<UBNB_SpawnerSubsystem>() : nullptr;
	UBNB_SpatialQuerySubsystem* SpatialQuery = World ? World->GetSubsystem<UBNB_SpatialQuerySubsystem>() : nullptr;
	UMassSignalSubsystem* SignalSubsystem = World ? World->GetSubsystem<UMassSignalSubsystem>() : nullptr;
	if (!SpawnerSys || !SpatialQuery || !SpatialQuery->IsValid())
	{
		return;
	}

	// ═══════════════════════════════════════════════════════
	// Entity↔Entity 碰撞：Enemy → PlayerEntity
	// 所有 Enemy entity 通过空间哈希检测与 PlayerEntity 的重叠
	// 命中 → 写 SkillEffectEvent → Signal → SkillEffectProcessor 统一处理
	// ═══════════════════════════════════════════════════════

	const FMassEntityHandle PlayerEntity = SpawnerSys->GetPlayerEntity();
	if (PlayerEntity.IsSet() && EntityManager.IsEntityValid(PlayerEntity))
	{
		const FTransformFragment* PlayerTransform = EntityManager.GetFragmentDataPtr<FTransformFragment>(PlayerEntity);
		const FAgentRadiusFragment* PlayerRadius = EntityManager.GetFragmentDataPtr<FAgentRadiusFragment>(PlayerEntity);
		FBNB_SkillEffectEventFragment* PlayerEvents = EntityManager.GetFragmentDataPtr<FBNB_SkillEffectEventFragment>(PlayerEntity);

		if (PlayerTransform && PlayerRadius && PlayerEvents)
		{
			const FVector PlayerPos = PlayerTransform->GetTransform().GetLocation();

			TArray<FMassEntityHandle> Overlaps;
			SpatialQuery->QueryRadius(PlayerPos, PlayerRadius->Radius, Overlaps);

			constexpr int32 ContactDamageSkillID = 0; // 接触伤害 SkillID（使用与投射物相同的效果配置）

			for (FMassEntityHandle OtherEntity : Overlaps)
			{
				if (!OtherEntity.IsSet() || OtherEntity == PlayerEntity)
				{
					continue;
				}

				// 空间哈希网格是增量维护的无类型容器，Entity 销毁→Remove 存在延迟，
			// QuerySmall 可能返回已销毁 Entity 的过时 Handle，需用 IsEntityValid 过滤。
			if (!EntityManager.IsEntityValid(OtherEntity))
			{
				continue;
			}

			// Narrow Phase：精确距离检查。QueryRadius 返回的是相交 Cell 内所有实体，
			// 在 Cell 边缘的实体实际距离可能远超碰撞半径之和，必须用精确距离过滤。
			const FTransformFragment* OtherTransform = EntityManager.GetFragmentDataPtr<FTransformFragment>(OtherEntity);
			const FAgentRadiusFragment* OtherRadiusFrag = EntityManager.GetFragmentDataPtr<FAgentRadiusFragment>(OtherEntity);
			if (!OtherTransform || !OtherRadiusFrag)
			{
				continue;
			}

			const float CombinedRadius = PlayerRadius->Radius + OtherRadiusFrag->Radius;
			const float DistSq = FVector::DistSquared(PlayerPos, OtherTransform->GetTransform().GetLocation());
			if (DistSq > CombinedRadius * CombinedRadius)
			{
				continue;
			}

			// 只有带 CombatStats 的 entity 能造成伤害（过滤投射物等）
			const FBNB_CombatStatsFragment* OtherStats = EntityManager.GetFragmentDataPtr<FBNB_CombatStatsFragment>(OtherEntity);
				if (!OtherStats || OtherStats->CurrentHP <= 0.f)
				{
					continue;
				}

				// 写技能效果事件到 PlayerEntity
				if (PlayerEvents->TryAdd(ContactDamageSkillID, OtherEntity.SerialNumber))
				{
					UE_LOG(LogTemp, Log, TEXT("[Collision] Enemy[%d:%d] hit Player! SkillID=%d, PlayerPos=(%.0f,%.0f), EnemyPos=(%.0f,%.0f), Dist=%.0f, CombinedR=%.0f"),
						OtherEntity.Index, OtherEntity.SerialNumber, ContactDamageSkillID,
						PlayerPos.X, PlayerPos.Y, OtherTransform->GetTransform().GetLocation().X, OtherTransform->GetTransform().GetLocation().Y,
						FMath::Sqrt(DistSq), CombinedRadius);

					if (SignalSubsystem)
					{
						SignalSubsystem->SignalEntity(BNB::Mass::Signals::SkillHitReceived, PlayerEntity);
						UE_LOG(LogTemp, Log, TEXT("[Collision] Signal SkillHitReceived sent to PlayerEntity[%d:%d]"),
							PlayerEntity.Index, PlayerEntity.SerialNumber);
					}
					else
					{
						UE_LOG(LogTemp, Error, TEXT("[Collision] SignalSubsystem is null, cannot signal PlayerEntity!"));
					}
				}
			}
		}
	}

	// ═══════════════════════════════════════════════════════
	// [保留] Actor Interest 碰撞路径（当前停用）
	// 将来可能用于非战斗碰撞检测：拾取物、触发器、区域事件等
	// 恢复使用：去掉 #if 0，并在 Actor 侧重新注册 Interest
	// ═══════════════════════════════════════════════════════
#if 0
	auto& Interests = SpawnerSys->GetCollisionInterests();
	if (Interests.Num() == 0)
	{
		return;
	}

	// 遍历所有碰撞兴趣点，检测重叠
	TArray<FMassEntityHandle> Overlaps;
	const float DeltaTime = Context.GetDeltaTimeSeconds();

	for (auto& Pair : Interests)
	{
		FBNB_CollisionInterest& Interest = Pair.Value;

		// 冷却时间
		if (Interest.CooldownSec > 0.f && Interest.CooldownRemaining > 0.f)
		{
			Interest.CooldownRemaining -= DeltaTime;
			continue;
		}

		const FVector InterestPos = Interest.GetWorldPosition();
		if (InterestPos.IsNearlyZero())
		{
			continue;
		}

		Overlaps.Reset();
		SpatialQuery->QueryRadius(InterestPos, Interest.Radius, Overlaps);

		if (Overlaps.Num() == 0)
		{
			continue;
		}

		// 重置冷却
		if (Interest.CooldownSec > 0.f)
		{
			Interest.CooldownRemaining = Interest.CooldownSec;
		}

		// 对每个重叠 entity 触发回调
		for (FMassEntityHandle Entity : Overlaps)
		{
			if (Entity.IsSet())
			{
				Interest.OnOverlap.Broadcast(Entity, InterestPos);
			}
		}
	}
#endif
}
