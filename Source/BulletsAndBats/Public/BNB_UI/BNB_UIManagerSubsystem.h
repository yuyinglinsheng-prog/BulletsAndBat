#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameplayTagContainer.h"
#include "BNB_UIManagerSubsystem.generated.h"

class UBNB_PrimaryLayout;
class UBNB_ActivatableWidgetBase;

/**
 * Async push state: OnCreatedBeforePush = widget constructed but not yet on stack;
 * AfterPush = widget is on stack and can be manipulated.
 */
enum class EBNB_PushWidgetState : uint8
{
	OnCreatedBeforePush,
	AfterPush,
};

UCLASS()
class BULLETSANDBATS_API UBNB_UIManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UBNB_UIManagerSubsystem* Get(const UObject* WorldContextObject);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	// ── PrimaryLayout ─────────────────────────────────

	UFUNCTION(BlueprintCallable, Category = "BNB UI|Manager")
	void RegisterPrimaryLayout(UBNB_PrimaryLayout* Layout);

	UFUNCTION(BlueprintPure, Category = "BNB UI|Manager")
	UBNB_PrimaryLayout* GetPrimaryLayout() const { return PrimaryLayout.Get(); }

	// ── Widget Push / Pop ─────────────────────────────

	void PushWidgetAsync(
		const FGameplayTag& StackTag,
		const FGameplayTag& WidgetTag,
		TFunction<void(EBNB_PushWidgetState, UBNB_ActivatableWidgetBase*)> Callback);

	UFUNCTION(BlueprintCallable, Category = "BNB UI|Manager")
	void PopWidgetFromStack(const FGameplayTag& StackTag);

	UFUNCTION(BlueprintCallable, Category = "BNB UI|Manager")
	void PopAllFromStack(const FGameplayTag& StackTag);

private:
	void PushWidgetLoaded(
		const FGameplayTag& StackTag,
		TSubclassOf<UBNB_ActivatableWidgetBase> WidgetClass,
		TFunction<void(EBNB_PushWidgetState, UBNB_ActivatableWidgetBase*)> Callback);

	UPROPERTY(Transient)
	TObjectPtr<UBNB_PrimaryLayout> PrimaryLayout;
};
