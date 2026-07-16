// BNB Mass Entity — Skill Effect Subsystem
// 主线程初始化时从 UBNB_GameDataSettings 读取 DT_SkillEffects 路径并缓存为 TMap
// 所有消费者（Processor / Actor）通过 FindSkillEffect(SkillID) 做 O(1) 只读查表
// 线程安全：数据在 Initialize() 完成后终身只读

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BNB_Mass/Skill/BNB_SkillEffectRow.h"
#include "BNB_SkillEffectSubsystem.generated.h"

/**
 * UBNB_SkillEffectSubsystem
 *
 * 职责：
 *   - Initialize() 时从 Project Settings → BNB Game Data 读取 DataTable 路径（主线程）
 *   - 加载 DT_SkillEffects，将每一行缓存到 TMap<int32, FBNB_SkillEffectRow>
 *   - 提供线程安全的 O(1) 查表
 *
 * 不需要 Tick，纯缓存。
 */
UCLASS()
class BULLETSANDBATS_API UBNB_SkillEffectSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// ── USubsystem interface ──────────────────────────
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ── 单例 ───────────────────────────────────────────
	static UBNB_SkillEffectSubsystem* Get(TNotNull<const UWorld*> World);

	// ── 查询 API（线程安全：只读） ──────────────────────

	/**
	 * 按 SkillID 查询技能效果配置。
	 * @return 找到返回指针，未找到返回 nullptr
	 */
	const FBNB_SkillEffectRow* FindSkillEffect(int32 SkillID) const;

	/** 缓存的技能效果数量（调试用） */
	int32 GetNumCachedEffects() const { return SkillEffectMap.Num(); }

private:
	/** SkillID → 效果配置，Initialize() 后只读 */
	TMap<int32, FBNB_SkillEffectRow> SkillEffectMap;
};
