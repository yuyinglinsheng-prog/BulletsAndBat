#include "BNB_UI/BNB_UIManagerSubsystem.h"
#include "BNB_UI/BNB_PrimaryLayout.h"
#include "BNB_UI/Foundation/BNB_ActivatableWidgetBase.h"
#include "BNB_UI/BNB_UIDeveloperSettings.h"
#include "Engine/GameInstance.h"
#include "Engine/AssetManager.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

UBNB_UIManagerSubsystem* UBNB_UIManagerSubsystem::Get(const UObject* WorldContextObject)
{
	if (const UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
	{
		if (UGameInstance* GI = World->GetGameInstance())
		{
			return GI->GetSubsystem<UBNB_UIManagerSubsystem>();
		}
	}
	return nullptr;
}

bool UBNB_UIManagerSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	// Dedicated server doesn't need UI
	if (const UGameInstance* GI = Cast<UGameInstance>(Outer))
	{
		if (GI->IsDedicatedServerInstance())
		{
			return false;
		}
	}
	return true;
}

void UBNB_UIManagerSubsystem::RegisterPrimaryLayout(UBNB_PrimaryLayout* Layout)
{
	PrimaryLayout = Layout;
	UE_LOG(LogTemp, Log, TEXT("[UIManager] PrimaryLayout registered"));
}

void UBNB_UIManagerSubsystem::PushWidgetAsync(
	const FGameplayTag& StackTag,
	const FGameplayTag& WidgetTag,
	TFunction<void(EBNB_PushWidgetState, UBNB_ActivatableWidgetBase*)> Callback)
{
	if (!PrimaryLayout)
	{
		UE_LOG(LogTemp, Error, TEXT("[UIManager] PushWidgetAsync: No PrimaryLayout registered! Tag=%s"), *WidgetTag.ToString());
		return;
	}

	const UBNB_UIDeveloperSettings* Settings = GetDefault<UBNB_UIDeveloperSettings>();
	const TSoftClassPtr<UBNB_ActivatableWidgetBase>* Found = Settings->WidgetClassMap.Find(WidgetTag);
	if (!Found || Found->IsNull())
	{
		UE_LOG(LogTemp, Error, TEXT("[UIManager] PushWidgetAsync: WidgetTag [%s] not found in DeveloperSettings WidgetClassMap!"), *WidgetTag.ToString());
		return;
	}

	TSoftClassPtr<UBNB_ActivatableWidgetBase> SoftClass = *Found;

	// Class already loaded — push directly
	if (UClass* WidgetClass = SoftClass.Get())
	{
		UE_LOG(LogTemp, Log, TEXT("[UIManager] PushWidgetAsync: Class already loaded, pushing directly"));
		PushWidgetLoaded(StackTag, WidgetClass, Callback);
		return;
	}

	// Async load, then push
	UE_LOG(LogTemp, Log, TEXT("[UIManager] PushWidgetAsync: Starting async load for [%s]"), *SoftClass.ToSoftObjectPath().ToString());
	UAssetManager::Get().GetStreamableManager().RequestAsyncLoad(
		SoftClass.ToSoftObjectPath(),
		FStreamableDelegate::CreateWeakLambda(this,
			[this, StackTag, SoftClass, Callback]()
			{
				if (SoftClass.IsNull())
				{
					UE_LOG(LogTemp, Error, TEXT("[UIManager] PushWidgetAsync: Async load completed but SoftClass is null!"));
					return;
				}

				UClass* WidgetClass = SoftClass.Get();
				if (!WidgetClass)
				{
					UE_LOG(LogTemp, Error, TEXT("[UIManager] PushWidgetAsync: Async load completed but class is still null for [%s]"), *SoftClass.ToSoftObjectPath().ToString());
					return;
				}

				UE_LOG(LogTemp, Log, TEXT("[UIManager] PushWidgetAsync: Async load complete, pushing [%s]"), *GetNameSafe(WidgetClass));
				PushWidgetLoaded(StackTag, WidgetClass, Callback);
			})
	);
}

void UBNB_UIManagerSubsystem::PushWidgetLoaded(
	const FGameplayTag& StackTag,
	TSubclassOf<UBNB_ActivatableWidgetBase> WidgetClass,
	TFunction<void(EBNB_PushWidgetState, UBNB_ActivatableWidgetBase*)> Callback)
{
	if (!PrimaryLayout || !WidgetClass)
	{
		UE_LOG(LogTemp, Error, TEXT("[UIManager] PushWidgetLoaded: PrimaryLayout=%d WidgetClass=%d"), PrimaryLayout != nullptr, WidgetClass != nullptr);
		return;
	}

	UCommonActivatableWidgetContainerBase* Stack = PrimaryLayout->FindWidgetStack(StackTag);
	if (!Stack)
	{
		UE_LOG(LogTemp, Error, TEXT("[UIManager] PushWidgetLoaded: StackTag [%s] not found! Did BP_PrimaryLayout call RegisterWidgetStack for this tag?"), *StackTag.ToString());
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[UIManager] PushWidgetLoaded: Adding widget class [%s] to stack [%s]"), *GetNameSafe(WidgetClass), *StackTag.ToString());

	UBNB_ActivatableWidgetBase* Widget = Stack->AddWidget<UBNB_ActivatableWidgetBase>(
		WidgetClass,
		[&Callback](UBNB_ActivatableWidgetBase& InWidget)
		{
			if (Callback)
			{
				Callback(EBNB_PushWidgetState::OnCreatedBeforePush, &InWidget);
			}
		}
	);

	if (Callback && Widget)
	{
		Callback(EBNB_PushWidgetState::AfterPush, Widget);
	}
}

void UBNB_UIManagerSubsystem::PopWidgetFromStack(const FGameplayTag& StackTag)
{
	if (!PrimaryLayout)
	{
		return;
	}

	if (UCommonActivatableWidgetContainerBase* Stack = PrimaryLayout->FindWidgetStack(StackTag))
	{
		if (UCommonActivatableWidget* ActiveWidget = Stack->GetActiveWidget())
		{
			Stack->RemoveWidget(*ActiveWidget);
		}
	}
}

void UBNB_UIManagerSubsystem::PopAllFromStack(const FGameplayTag& StackTag)
{
	if (!PrimaryLayout)
	{
		return;
	}

	if (UCommonActivatableWidgetContainerBase* Stack = PrimaryLayout->FindWidgetStack(StackTag))
	{
		Stack->ClearWidgets();
	}
}
