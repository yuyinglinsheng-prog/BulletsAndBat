#include "BNB_UI/AsyncActions/BNB_AsyncAction_PushWidget.h"
#include "BNB_UI/BNB_UIManagerSubsystem.h"
#include "BNB_UI/Foundation/BNB_ActivatableWidgetBase.h"

UBNB_AsyncAction_PushWidget* UBNB_AsyncAction_PushWidget::PushWidgetToStack(
	UObject* WorldContextObject,
	APlayerController* OwningPC,
	FGameplayTag StackTag,
	FGameplayTag WidgetTag,
	bool bFocusWidget)
{
	UBNB_AsyncAction_PushWidget* Action = NewObject<UBNB_AsyncAction_PushWidget>();
	Action->CachedWorld = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	Action->CachedStackTag = StackTag;
	Action->CachedWidgetTag = WidgetTag;
	Action->RegisterWithGameInstance(WorldContextObject);
	return Action;
}

void UBNB_AsyncAction_PushWidget::Activate()
{
	UBNB_UIManagerSubsystem* UIMgr = UBNB_UIManagerSubsystem::Get(CachedWorld.Get());
	if (!UIMgr)
	{
		UE_LOG(LogTemp, Error, TEXT("[PushWidgetAsyncAction] Activate: UIManagerSubsystem not found! World=%s"), *GetNameSafe(CachedWorld.Get()));
		SetReadyToDestroy();
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[PushWidgetAsyncAction] Activate: Pushing Stack=[%s] Widget=[%s]"), *CachedStackTag.ToString(), *CachedWidgetTag.ToString());

	TWeakObjectPtr<UBNB_AsyncAction_PushWidget> WeakThis(this);

	UIMgr->PushWidgetAsync(
		CachedStackTag,
		CachedWidgetTag,
		[WeakThis](EBNB_PushWidgetState State, UBNB_ActivatableWidgetBase* Widget)
		{
			if (!Widget || !WeakThis.IsValid())
			{
				return;
			}

			if (State == EBNB_PushWidgetState::OnCreatedBeforePush)
			{
				WeakThis->OnWidgetCreated.Broadcast(Widget);
			}
			else if (State == EBNB_PushWidgetState::AfterPush)
			{
				WeakThis->OnWidgetPushed.Broadcast(Widget);
				WeakThis->SetReadyToDestroy();
			}
		}
	);
}
