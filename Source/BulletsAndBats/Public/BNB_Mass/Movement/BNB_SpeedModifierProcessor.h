// BNB Mass Entity — Speed Modifier Processor

#pragma once

#include "CoreMinimal.h"
#include "MassSignalProcessorBase.h"
#include "BNB_SpeedModifierProcessor.generated.h"

/**
 * UBNB_SpeedModifierProcessor
 *
 * 监听 Mass Signal "BNB.SpeedModifierChanged"。
 * 当 Buff/技能系统发出此信号时，重新读取 FBNB_SpeedModifierFragment
 * 并执行需要的后处理（如钳位到有效范围、应用衰减等）。
 *
 * 当前实现：仅做值钳位，确保 Modifier 在 [0.0, 10.0] 范围内。
 * 未来可扩展为处理多个 Buff 叠加、时间衰减等。
 */
UCLASS()
class BULLETSANDBATS_API UBNB_SpeedModifierProcessor : public UMassSignalProcessorBase
{
	GENERATED_BODY()

protected:
	virtual void InitializeInternal(UObject& Owner, const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void SignalEntities(FMassEntityManager& EntityManager, FMassExecutionContext& Context, FMassSignalNameLookup& EntitySignals) override;
};
