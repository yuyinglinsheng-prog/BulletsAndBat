#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "GameplayTagContainer.h"
#include "BNB_AsyncAction_PushWidget.generated.h"

class UBNB_ActivatableWidgetBase;
class APlayerController;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnPushWidgetDelegate, UBNB_ActivatableWidgetBase*, PushedWidget);

UCLASS()
class BULLETSANDBATS_API UBNB_AsyncAction_PushWidget : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly,
		meta = (WorldContext = "WorldContextObject", HidePin = "WorldContextObject"))
	static UBNB_AsyncAction_PushWidget* PushWidgetToStack(
		UObject* WorldContextObject,
		APlayerController* OwningPC,
		UPARAM(meta = (Categories = "UI.Stack")) FGameplayTag StackTag,
		UPARAM(meta = (Categories = "UI.Widget")) FGameplayTag WidgetTag,
		bool bFocusWidget = true);

	virtual void Activate() override;

	UPROPERTY(BlueprintAssignable)
	FOnPushWidgetDelegate OnWidgetCreated;

	UPROPERTY(BlueprintAssignable)
	FOnPushWidgetDelegate OnWidgetPushed;

private:
	TWeakObjectPtr<UWorld> CachedWorld;
	FGameplayTag CachedStackTag;
	FGameplayTag CachedWidgetTag;
};
