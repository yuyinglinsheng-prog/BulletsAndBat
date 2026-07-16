// BNB Mass Entity — Combat Tracking Types
// EntityRegistrySubsystem 的附属追踪数据：受伤单位、击杀事件等

#pragma once

#include "CoreMinimal.h"
#include "MassEntityHandle.h"
#include "BNB_CombatTrackingTypes.generated.h"

/**
 * 单个受伤敌人追踪条目
 *
 * 由 SkillEffectProcessor（伤害）在 GameThread 写入。
 * 由 EntityRegistrySubsystem::PruneDamagedEnemies() 定期清理。
 * UI 侧通过 GetDamagedEnemies() 只读访问，做 WorldToScreen 投影显示血条。
 */
USTRUCT(BlueprintType)
struct BULLETSANDBATS_API FBNB_DamagedEnemyEntry
{
	GENERATED_BODY()

	/** 受伤的 Mass Entity Handle（C++ 侧使用，不作为 UPROPERTY 暴露给蓝图） */
	FMassEntityHandle Entity;

	/** 用于蓝图侧辨识 */
	UPROPERTY(BlueprintReadOnly)
	int32 EntityIndex = 0;

	/** 用于蓝图侧辨识 */
	UPROPERTY(BlueprintReadOnly)
	int32 EntitySerial = 0;

	/** 上次受伤时间戳（世界时间，秒），用于超时清理 */
	UPROPERTY(BlueprintReadOnly)
	float LastDamageTimestamp = 0.f;
};
