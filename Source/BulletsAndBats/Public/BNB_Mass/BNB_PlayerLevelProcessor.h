#pragma once

#include "CoreMinimal.h"
#include "MassSignalProcessorBase.h"
#include "BNB_PlayerLevelProcessor.generated.h"

/**
 * UBNB_PlayerLevelProcessor
 *
 * 订阅 "BNB.PlayerLevelUp" Signal。
 * 检测 PlayerEntity 的 PendingUpgrades > 0 → 调 UpgradeSubsystem::PauseAndShow()。
 *
 * 注意：此 Processor 只负责"检测到升级→暂停"，不处理经验计算。
 * 经验写入和升级检测在 DeathProcessor 中完成。
 */
UCLASS()
class BULLETSANDBATS_API UBNB_PlayerLevelProcessor : public UMassSignalProcessorBase
{
	GENERATED_BODY()

public:
	UBNB_PlayerLevelProcessor();

protected:
	virtual void InitializeInternal(UObject& Owner, const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void SignalEntities(FMassEntityManager& EntityManager, FMassExecutionContext& Context, FMassSignalNameLookup& EntitySignals) override;

private:
	FMassEntityQuery EntityQuery;
};
