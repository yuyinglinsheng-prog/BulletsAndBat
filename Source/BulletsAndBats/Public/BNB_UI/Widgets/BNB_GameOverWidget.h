#pragma once

#include "CoreMinimal.h"
#include "BNB_UI/Foundation/BNB_ActivatableWidgetBase.h"
#include "CommonButtonBase.h"
#include "BNB_GameOverWidget.generated.h"

class UCommonTextBlock;

/**
 * W_GameOver 的 C++ 基类。
 *
 * 蓝图 Designer 中需要放置以下具名控件（BindWidgetOptional）：
 *   - Txt_FinalWave     : UCommonTextBlock（波次）
 *   - Txt_KillCount     : UCommonTextBlock（击杀数）
 *   - Txt_SurvivalTime  : UCommonTextBlock（生存时间）
 *   - Btn_Restart       : UCommonButtonBase（重新开始，可选）
 *
 * 所有数据填充和点击处理在 C++ 完成，蓝图层无需写逻辑。
 */
UCLASS(Abstract, BlueprintType)
class BULLETSANDBATS_API UBNB_GameOverWidget : public UBNB_ActivatableWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void NativeOnActivated() override;

private:
	/** 重新开始按钮点击 */
	UFUNCTION()
	void OnRestartClicked();

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> Txt_FinalWave;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> Txt_KillCount;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> Txt_SurvivalTime;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonButtonBase> Btn_Restart;
};
