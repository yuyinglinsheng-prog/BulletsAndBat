#pragma once

#include "CoreMinimal.h"
#include "CommonButtonBase.h"
#include "BNB_LevelUpCardWidget.generated.h"

class UCommonTextBlock;
class UImage;
struct FUpgradeOption;

/**
 * 单张升级卡片。
 *
 * 蓝图 Designer 中需要放置以下具名控件（BindWidgetOptional）：
 *   - Img_WeaponIcon : UImage（武器图标，可选）
 *   - Txt_Title      : UCommonTextBlock（标题）
 *   - Txt_Description : UCommonTextBlock（描述）
 *   - Txt_Level       : UCommonTextBlock（等级，可选）
 *
 * 卡片本身是 CommonButtonBase，点击由 HandleButtonClicked 处理，
 * 蓝图层无需额外绑定点击事件。
 */
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class BULLETSANDBATS_API UBNB_LevelUpCardWidget : public UCommonButtonBase
{
	GENERATED_BODY()

public:
	/** 填入卡片数据（由升级面板调用） */
	void SetCardData(const FUpgradeOption& Option, int32 InCardIndex, class UBNB_LevelUpWidget* InOwner);

protected:
	virtual void HandleButtonClicked() override;

private:
	/** 所属升级面板 */
	TWeakObjectPtr<class UBNB_LevelUpWidget> OwnerPanel;
	int32 CardIndex = -1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_WeaponIcon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> Txt_Title;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> Txt_Description;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> Txt_Level;
};
