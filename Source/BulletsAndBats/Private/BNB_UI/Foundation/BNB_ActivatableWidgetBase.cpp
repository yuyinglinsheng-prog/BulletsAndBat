#include "BNB_UI/Foundation/BNB_ActivatableWidgetBase.h"
#include "Survivor/SurvivorPlayerController.h"
#include "BNB_UI/BNB_UIManagerSubsystem.h"

ASurvivorPlayerController* UBNB_ActivatableWidgetBase::GetSurvivorPlayerController() const
{
	if (CachedPC.IsValid())
	{
		return CachedPC.Get();
	}

	ASurvivorPlayerController* PC = GetOwningPlayer<ASurvivorPlayerController>();
	CachedPC = PC;
	return PC;
}

UBNB_UIManagerSubsystem* UBNB_ActivatableWidgetBase::GetUIManager() const
{
	if (CachedUIManager.IsValid())
	{
		return CachedUIManager.Get();
	}

	UBNB_UIManagerSubsystem* Mgr = UBNB_UIManagerSubsystem::Get(this);
	CachedUIManager = Mgr;
	return Mgr;
}
