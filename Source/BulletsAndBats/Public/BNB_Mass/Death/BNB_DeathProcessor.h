// BNB Mass Entity — Death Processor
// Signal-driven：SkillEffectProcessor / BuffProcessor 检测到死亡后发 Death Signal → 本 Processor 处理
// 区分玩家与敌人：敌人销毁 Entity，玩家标记死亡 + 通知 Actor 层

#pragma once

#include "CoreMinimal.h"
#include "MassSignalProcessorBase.h"
#include "BNB_DeathProcessor.generated.h"

/**
 * UBNB_DeathProcessor
 *
 * 订阅 "BNB.Death" Signal。
 * 收到 Signal → 读 entity 的 MetaType → 分支处理：
 *
 *   Enemy (MetaType.Enemy)：
 *     1. 从空间哈希网格摘除
 *     2. DestroyEntity
 *
 *   Player (MetaType.Player)：
 *     1. 从空间哈希网格摘除（停止被敌人碰撞）
 *     2. 标记 SpawnerSubsystem::bPlayerDead = true
 *     3. HP 保留为 0（供 HUD 显示死亡状态）
 *     4. 不销毁 Entity（保留供 HUD 等读取）
 */
UCLASS()
class BULLETSANDBATS_API UBNB_DeathProcessor : public UMassSignalProcessorBase
{
	GENERATED_BODY()

public:
	UBNB_DeathProcessor();

protected:
	virtual void InitializeInternal(UObject& Owner, const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void SignalEntities(FMassEntityManager& EntityManager, FMassExecutionContext& Context, FMassSignalNameLookup& EntitySignals) override;

private:
	FMassEntityQuery EntityQuery;
};
