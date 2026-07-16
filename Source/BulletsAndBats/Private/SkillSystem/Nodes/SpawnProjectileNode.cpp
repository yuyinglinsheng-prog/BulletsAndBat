// BNB Skill System — Spawn Projectile Node Implementation

#include "SkillSystem/Nodes/SpawnProjectileNode.h"
#include "SkillSystem/SkillExecutionContext.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "BNB_Mass/BNB_SpatialQuerySubsystem.h"
#include "MassCommonFragments.h"
#include "MassEntityManager.h"
#include "MassEntityUtils.h"

void USpawnProjectileNode::Execute(FSkillExecutionContext& Context)
{
	if (!Context.SpawnerSubsystem || SkillID == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[SpawnProjectileNode] Execute skipped: Spawner=%s, SkillID=%d"),
			*GetNameSafe(Context.SpawnerSubsystem), SkillID);
		return;
	}

	// 辅助：通过 EntityHandle 获取世界坐标
	auto GetEntityLocation = [&](FMassEntityHandle Entity) -> FVector
	{
		if (!Entity.IsSet() || !Context.World)
		{
			return FVector::ZeroVector;
		}
		FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(*Context.World);
		const FTransformFragment* Frag = EntityManager.GetFragmentDataPtr<FTransformFragment>(Entity);
		return Frag ? Frag->GetTransform().GetLocation() : FVector::ZeroVector;
	};

	// 确定发射位置
	const FVector OwnerLocation = Context.SpawnerSubsystem->GetPlayerLocation();
	const FVector SpawnPos = OwnerLocation + SpawnOffset;

	// 对 Count 颗弹丸逐个确定方向
	auto GetDirectionFor = [&](int32 Index) -> FVector
	{
		switch (TargetMode)
		{
			case ETargetMode::ContextEntity:
			{
				if (Context.ResultEntity.IsSet())
				{
					const FVector TargetPos = GetEntityLocation(Context.ResultEntity);
					if (!TargetPos.IsNearlyZero())
					{
						FVector Dir = TargetPos - SpawnPos;
						Dir.Normalize();
						return Dir;
					}
				}
				return FVector::ForwardVector; // fallback
			}
			case ETargetMode::ContextEntities:
			{
				if (Index < Context.ResultEntities.Num())
				{
					const FVector TargetPos = GetEntityLocation(Context.ResultEntities[Index]);
					if (!TargetPos.IsNearlyZero())
					{
						FVector Dir = TargetPos - SpawnPos;
						Dir.Normalize();
						return Dir;
					}
				}
				return FVector::ForwardVector;
			}
			case ETargetMode::RandomDirection:
			{
				const float Angle = FMath::FRandRange(0.f, 2.f * UE_PI);
				return FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f);
			}
			case ETargetMode::ForwardDirection:
			default:
				return FVector::ForwardVector;
		}
	};

	const FVector BaseDirection = GetDirectionFor(0);
	const int64 SourceSerial = Context.SpawnerSubsystem->NextSourceSerial();
	const float EffectiveDamageScale = Context.CurrentDamageScale;
	const int32 EffectiveCount = Count + Context.CurrentExtraProjectiles;

	for (int32 i = 0; i < EffectiveCount; ++i)
	{
		FVector Dir = BaseDirection;

		// 散射
		if (Count > 1 && SpreadAngle > 0.f)
		{
			const float HalfSpread = SpreadAngle * 0.5f;
			const float OffsetAngle = FMath::Lerp(-HalfSpread, HalfSpread, (float)i / FMath::Max(Count - 1, 1));
			const FQuat Rot(FVector::UpVector, FMath::DegreesToRadians(OffsetAngle));
			Dir = Rot.RotateVector(Dir);
		}

		Context.SpawnerSubsystem->SpawnProjectile(
			SpawnPos, Dir, SkillID, SourceSerial,
			Speed, LifeSpan, bPierce, EffectiveDamageScale);
	}
}
