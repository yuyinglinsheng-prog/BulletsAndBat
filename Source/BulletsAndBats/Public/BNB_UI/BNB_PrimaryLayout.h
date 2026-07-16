#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "GameplayTagContainer.h"
#include "BNB_PrimaryLayout.generated.h"

class UCanvasPanel;
class UProgressBar;
class UBNB_EnemyHealthBarDataModel;
class UCommonActivatableWidgetContainerBase;

UCLASS(Abstract, BlueprintType)
class BULLETSANDBATS_API UBNB_PrimaryLayout : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure)
	UCommonActivatableWidgetContainerBase* FindWidgetStack(FGameplayTag StackTag) const;

	UFUNCTION(BlueprintPure, Category = "BNB UI|Primary Layout")
	UBNB_EnemyHealthBarDataModel* GetHealthBarDataModel() const { return HealthBarDataModel; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "BNB UI|Primary Layout")
	void RegisterWidgetStack(
		UPARAM(meta = (Categories = "UI.Stack"))
		FGameplayTag StackTag,
		UCommonActivatableWidgetContainerBase* StackWidget);

	/** 全屏 Canvas，血条 Widget 的父容器（在蓝图中命名为 HealthBarCanvas） */
	UPROPERTY(Transient, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> HealthBarCanvas;

	/** 单个血条 Widget 的类（蓝图中设为自己的 W_EnemyHealthBar） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health Bar")
	TSubclassOf<UUserWidget> HealthBarEntryClass;

	/** 池最大容量 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health Bar")
	int32 MaxHealthBarPoolSize = 50;

private:
	void UpdateHealthBars();
	UUserWidget* AcquireHealthBarEntry(int32 Index);
	UPROPERTY(Transient)
	TMap<FGameplayTag, TObjectPtr<UCommonActivatableWidgetContainerBase>> StackMap;

	UPROPERTY(Transient)
	TObjectPtr<UBNB_EnemyHealthBarDataModel> HealthBarDataModel;

	/** 血条 Widget 池（循环使用，不销毁） */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UUserWidget>> HealthBarPool;
};
