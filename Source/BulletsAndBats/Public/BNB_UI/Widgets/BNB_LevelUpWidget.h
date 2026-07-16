#pragma once

#include "CoreMinimal.h"
#include "BNB_UI/Foundation/BNB_ActivatableWidgetBase.h"
#include "Survivor/BNB_UpgradeSubsystem.h"
#include "BNB_UI/Widgets/BNB_LevelUpCardWidget.h"
#include "BNB_LevelUpWidget.generated.h"

/**
 * W_LevelUpPanel 的 C++ 基类。
 *
 * 蓝图 Designer 中需要放置三个卡片控件（BindWidgetOptional）：
 *   - Card_0 : UBNB_LevelUpCardWidget
 *   - Card_1 : UBNB_LevelUpCardWidget
 *   - Card_2 : UBNB_LevelUpCardWidget
 *
 * 所有数据填充、点击处理都在 C++ 完成，蓝图层无需写逻辑。
 *
 * 生命周期：
 *   Push（UpgradeSubsystem::PauseAndShow → PC::ShowLevelUpPanel）→ NativeOnActivated → 显示
 *   玩家点选 → SelectOption(Index) → UpgradeSubsystem::ExecuteUpgrade → PopWidgetFromStack
 */
UCLASS(Abstract, BlueprintType)
class BULLETSANDBATS_API UBNB_LevelUpWidget : public UBNB_ActivatableWidgetBase
{
	GENERATED_BODY()

public:
	/** 选择第 Index 个选项（由卡片 C++ 自动调用） */
	void SelectOption(int32 Index);

protected:
	virtual void NativeOnActivated() override;

	/** 获取第 Index 个选项数据（保留兼容，蓝图调用时需手动传 Index） */
	UFUNCTION(BlueprintPure, Category = "Level Up")
	FUpgradeOption GetOption(int32 Index) const;

private:
	UPROPERTY(Transient)
	TArray<FUpgradeOption> CachedOptions;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBNB_LevelUpCardWidget> Card_0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBNB_LevelUpCardWidget> Card_1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBNB_LevelUpCardWidget> Card_2;
};
