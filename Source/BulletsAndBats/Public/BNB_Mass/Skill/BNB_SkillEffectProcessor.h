// BNB Mass Entity — Skill Effect Processor
// Signal-driven：ProjectileCollisionProcessor 命中后发 Signal → 本 Processor 解析效果
// 处理伤害/治疗/Buff/死亡，单 Processor 完成全链路

#pragma once

#include "CoreMinimal.h"
#include "MassSignalProcessorBase.h"
#include "MassEntityQuery.h"
#include "BNB_SkillEffectProcessor.generated.h"

/**
 * UBNB_SkillEffectProcessor
 *
 * 订阅 "BNB.SkillHitReceived" Signal。
 * 收到 Signal → 读 entity 的 FBNB_SkillEffectEventFragment → 查 SkillEffectSubsystem → 应用效果。
 *
 * 处理完毕后：
 *   - HP > 0  → 清除 EventFragment（本帧完成）
 *   - HP <= 0 → 发 Death Signal → UBNB_DeathProcessor 统一处理销毁 / 玩家死亡
 */
UCLASS()
class BULLETSANDBATS_API UBNB_SkillEffectProcessor : public UMassSignalProcessorBase
{
	GENERATED_BODY()

public:
	UBNB_SkillEffectProcessor();

protected:
	virtual void InitializeInternal(UObject& Owner, const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void SignalEntities(FMassEntityManager& EntityManager, FMassExecutionContext& Context, FMassSignalNameLookup& EntitySignals) override;

private:
	FMassEntityQuery EntityQuery;
};
