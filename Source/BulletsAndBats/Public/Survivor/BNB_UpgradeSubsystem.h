#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BNB_UpgradeSubsystem.generated.h"

class USkillDataAsset;
class USkillComponent;
class ASurvivorPlayerController;

/** 升级选项类型 */
UENUM(BlueprintType)
enum class EUpgradeType : uint8
{
	WeaponUpgrade,  // 已有武器升级
	NewWeapon,      // 获得新武器
	Passive,        // 获得/升级被动道具
	Heal            // 恢复 HP（MVP 前期只有这个）
};

/** 升级选项数据 */
USTRUCT(BlueprintType)
struct FUpgradeOption
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	EUpgradeType Type = EUpgradeType::Heal;

	/** 武器升级/新武器时才有 */
	UPROPERTY(BlueprintReadOnly)
	TSoftObjectPtr<USkillDataAsset> SkillAsset;

	/** HP 恢复比例 */
	UPROPERTY(BlueprintReadOnly)
	float HealPercent = 0.3f;

	/** UI 显示文字 */
	UPROPERTY(BlueprintReadOnly)
	FText Title;

	UPROPERTY(BlueprintReadOnly)
	FText Description;

	/** 当前等级（已有武器时） */
	UPROPERTY(BlueprintReadOnly)
	int32 CurrentLevel = 0;
};

/**
 * UBNB_UpgradeSubsystem
 *
 * 管理升级面板的暂停/恢复 + 选项生成 + 选项执行。
 *
 * 生命周期：WorldSubsystem，和 World 同生灭。
 * 不持有任何 Tick，只提供 API 给 PlayerLevelProcessor、W_LevelUpPanel 调用。
 */
UCLASS()
class BULLETSANDBATS_API UBNB_UpgradeSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// ── 暂停管理 ────────────────────────────────────
	/** 暂停游戏 + 弹出升级面板（由 PlayerLevelProcessor 调用） */
	void PauseAndShow();

	/** 恢复游戏 + 关闭升级面板（由 W_LevelUpPanel 选择选项后调用） */
	UFUNCTION(BlueprintCallable, Category = "Upgrade")
	void ResumeGame();

	/** 查询游戏是否暂停（供 SpawnerSubsystem / SkillComponent Tick 检查） */
	bool IsGamePaused() const;

	// ── 选项生成 ────────────────────────────────────
	/** 生成 3 个升级选项 */
	UFUNCTION(BlueprintCallable, Category = "Upgrade")
	TArray<FUpgradeOption> GenerateOptions() const;

	// ── 执行 ──────────────────────────────────────────
	/** 执行选中选项的效果 */
	UFUNCTION(BlueprintCallable, Category = "Upgrade")
	void ExecuteUpgrade(const FUpgradeOption& Option);

private:
	/** 获取未装备的可用武器列表（从 SkillComponent CDO 的 InitialSkills 读） */
	TArray<USkillDataAsset*> GetAllAvailableWeapons(class USkillComponent* SkillComp) const;
};
