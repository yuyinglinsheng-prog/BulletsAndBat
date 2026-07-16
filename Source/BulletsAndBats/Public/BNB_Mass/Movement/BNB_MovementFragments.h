// BNB Mass Entity — Movement Fragments & Signals

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTypes.h"
#include "BNB_MovementFragments.generated.h"

// ═══════════════════════════════════════════════════════
// 基础移动速度 Fragment
// ═══════════════════════════════════════════════════════

/**
 * 实体的基础移动速度（世界单位/秒）。
 * 由战斗系统在生成时写入，不同敌人类型可配置不同值。
 * 移动系统只读此值，不修改。
 */
USTRUCT()
struct FBNB_MoveSpeedFragment : public FMassFragment
{
	GENERATED_BODY()

	/** 基础速度，默认 300 单位/秒 */
	UPROPERTY(EditAnywhere)
	float BaseSpeed = 300.f;
};

// ═══════════════════════════════════════════════════════
// 速度修正因子 Fragment
// ═══════════════════════════════════════════════════════

/**
 * 速度修正因子（倍率），默认 1.0。
 * 由 Buff/技能系统写入（配合 Signal 通知移动系统）。
 * 移动系统的 Processor 读取此值：EffectiveSpeed = MoveSpeed × Modifier。
 */
USTRUCT()
struct FBNB_SpeedModifierFragment : public FMassFragment
{
	GENERATED_BODY()

	/** 倍率修正因子，1.0 = 正常速度 */
	UPROPERTY(EditAnywhere)
	float Modifier = 1.0f;
};

// ═══════════════════════════════════════════════════════
// Speed Modifier Signal
// ═══════════════════════════════════════════════════════

/**
 * 速度修改信号名称。
 *
 * 使用方式：
 *   UMassSignalSubsystem* SigSys = World->GetSubsystem<UMassSignalSubsystem>();
 *   SigSys->SignalEntity(BNB::Mass::Signals::SpeedModifierChanged, Entity);
 */
namespace BNB::Mass::Signals
{
	extern const FName SpeedModifierChanged;
}
