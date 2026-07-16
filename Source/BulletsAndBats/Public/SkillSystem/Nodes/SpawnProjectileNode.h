// BNB Skill System — Spawn Projectile Node
// 发射投射物：调 SpawnerSubsystem::SpawnProjectile()

#pragma once

#include "CoreMinimal.h"
#include "BaseSkillEffectNode.h"
#include "SpawnProjectileNode.generated.h"

/**
 * ETargetMode
 *
 * ContextEntity    — 朝 Context.ResultEntity 发射
 * ContextEntities  — 朝 Context.ResultEntities 每个各发一发
 * ForwardDirection — 朝 Instigator 前方方向发射
 * RandomDirection  — 随机方向
 */
UENUM()
enum class ETargetMode : uint8
{
	ContextEntity,
	ContextEntities,
	ForwardDirection,
	RandomDirection,
};

/**
 * USpawnProjectileNode
 *
 * 调 UBNB_SpawnerSubsystem::SpawnProjectile() 生成投射物 Mass Entity。
 *
 * 投射物只携带 SkillID（身份标识），命中后的效果由 DT_SkillEffects + SkillEffectProcessor 解析。
 */
UCLASS()
class BULLETSANDBATS_API USpawnProjectileNode : public UBaseSkillEffectNode
{
	GENERATED_BODY()

public:
	virtual void Execute(FSkillExecutionContext& Context) override;

	/** 技能 ID（对应 DT_SkillEffects 中的行名） */
	UPROPERTY(EditAnywhere, Category = "Projectile")
	int32 SkillID = 0;

	/** 发射方向模式 */
	UPROPERTY(EditAnywhere, Category = "Projectile")
	ETargetMode TargetMode = ETargetMode::ContextEntity;

	/** 飞行速度（世界单位/秒） */
	UPROPERTY(EditAnywhere, Category = "Projectile")
	float Speed = 1500.f;

	/** 存活时间（秒） */
	UPROPERTY(EditAnywhere, Category = "Projectile")
	float LifeSpan = 3.f;

	/** 是否穿透（命中后继续飞行） */
	UPROPERTY(EditAnywhere, Category = "Projectile")
	bool bPierce = false;

	/** 单次发射数量 */
	UPROPERTY(EditAnywhere, Category = "Projectile", meta = (ClampMin = "1"))
	int32 Count = 1;

	/** 散射角度（度）。Count > 1 时，弹丸间夹角 */
	UPROPERTY(EditAnywhere, Category = "Projectile")
	float SpreadAngle = 0.f;

	/** 发射偏移（相对于 Instigator 位置） */
	UPROPERTY(EditAnywhere, Category = "Projectile")
	FVector SpawnOffset = FVector(100.f, 0.f, 0.f);
};
