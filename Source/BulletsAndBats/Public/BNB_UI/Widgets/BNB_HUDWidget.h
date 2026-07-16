#pragma once

#include "CoreMinimal.h"
#include "BNB_UI/Foundation/BNB_ActivatableWidgetBase.h"
#include "BNB_HUDWidget.generated.h"

class UCommonTextBlock;
class UProgressBar;
class UBNB_HUDDataModel;

/**
 * WBP_HUD 的 C++ 基类。
 *
 * 蓝图 Designer 中需要放置以下具名控件（BindWidgetOptional）：
 *   - Bar_HP             : UProgressBar（血条）
 *   - Bar_XP             : UProgressBar（经验条）
 *   - Txt_HP             : UCommonTextBlock（HP 文字，如 "80/100"）
 *   - Txt_Level          : UCommonTextBlock（等级数字）
 *   - Txt_Kills          : UCommonTextBlock（击杀数）
 *   - Txt_SurvivalTime   : UCommonTextBlock（生存时间 MM:SS）
 *   - Txt_Wave           : UCommonTextBlock（当前波次）
 *
 * 所有数据从 UBNB_HUDDataModel 读取，NativeTick 每帧自动刷新。
 * 蓝图层无需写逻辑。
 */
UCLASS(Abstract, BlueprintType)
class BULLETSANDBATS_API UBNB_HUDWidget : public UBNB_ActivatableWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnActivated() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** HUD 数据模型（由蓝图指定或 C++ 自动创建） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD", meta = (AllowPrivateAccess))
	TObjectPtr<UBNB_HUDDataModel> DataModel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> Bar_HP;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> Bar_XP;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> Txt_HP;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> Txt_Level;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> Txt_Kills;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> Txt_SurvivalTime;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> Txt_Wave;
};
