// BNB Mass Entity — Buff Processor
// 每帧 tick 所有 entity 的 Buff 容器：DoT 处理、时间衰减、过期清理
// 单 Processor 处理所有 Buff 类型

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "MassCommonTypes.h"
#include "BNB_Mass/Buff/BNB_BuffFragments.h"
#include "BNB_BuffProcessor.generated.h"

/**
 * UBNB_BuffProcessor
 *
 * 每帧遍历带 FBNB_BuffContainerFragment 的 entity。
 * HasAnyBuff() bitmask 跳过无 buff 的 entity —— 一次 uint8 比较。
 *
 * 对每个 Buff Slot：
 *   - DoT Type → TickAccum += DT → 达到 TickInterval → 触发效果
 *   - RemainingTime -= DT → 过期 → 清理 Slot + 反向应用（Slow 等）
 *
 * 当前支持的 Buff 效果：
 *   - Burning / Poisoned → 通过 Mass Signal 发 Damage（等 Phase 7 实现）
 *   - Slowed → 修改 FBNB_SpeedModifierFragment + 发 SpeedModifierChanged Signal
 *
 * 扩展新 Buff 类型只需在 ProcessBuffTick() 的 switch 中加 case。
 */
UCLASS()
class BULLETSANDBATS_API UBNB_BuffProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UBNB_BuffProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery EntityQuery;

	void ProcessBuffTick(FMassEntityManager& EntityManager, const FMassEntityHandle& Entity,
		const FBNB_BuffSlot& Slot, FMassExecutionContext& Context);

	void OnBuffExpired(FMassEntityManager& EntityManager, const FMassEntityHandle& Entity,
		FBNB_BuffSlot& Slot);
};
