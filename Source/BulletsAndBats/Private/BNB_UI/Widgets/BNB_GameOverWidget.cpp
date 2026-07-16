#include "BNB_UI/Widgets/BNB_GameOverWidget.h"
#include "Survivor/SurvivorGameMode.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "BNB_Mass/EntityBuilders/BNB_CommonFragments.h"
#include "Kismet/GameplayStatics.h"
#include "CommonTextBlock.h"
#include "CommonButtonBase.h"
#include "MassEntityManager.h"
#include "MassEntityUtils.h"
#include "Engine/World.h"

void UBNB_GameOverWidget::NativeOnActivated()
{
	Super::NativeOnActivated();

	// ── 绑定重新开始按钮 ──
	if (Btn_Restart)
	{
		Btn_Restart->OnClicked().Clear();
		Btn_Restart->OnClicked().AddLambda([this]() { OnRestartClicked(); });
	}

	// ── 拉取结算数据 ──
	UWorld* World = GetWorld();
	if (!World) return;

	UBNB_SpawnerSubsystem* Spawner = World->GetSubsystem<UBNB_SpawnerSubsystem>();

	// 最终波次
	const int32 FinalWave = Spawner ? Spawner->CurrentWave : 0;

	// 击杀数（从 PlayerEntity 读取）
	int32 KillCount = 0;

	if (Spawner)
	{
		const FMassEntityHandle PlayerEnt = Spawner->GetPlayerEntity();
		if (PlayerEnt.IsSet())
		{
			FMassEntityManager& EM = UE::Mass::Utils::GetEntityManagerChecked(*World);
			if (EM.IsEntityValid(PlayerEnt))
			{
				if (const FBNB_PlayerLevelFragment* LvFrag = EM.GetFragmentDataPtr<FBNB_PlayerLevelFragment>(PlayerEnt))
				{
					KillCount = LvFrag->TotalKills;
				}
			}
		}
	}

	// ── 填充控件 ──
	if (Txt_FinalWave)
	{
		Txt_FinalWave->SetText(FText::AsNumber(FinalWave));
	}
	if (Txt_KillCount)
	{
		Txt_KillCount->SetText(FText::AsNumber(KillCount));
	}
	if (Txt_SurvivalTime)
	{
		Txt_SurvivalTime->SetText(FText::FromString(TEXT("—")));
	}

	UE_LOG(LogTemp, Log, TEXT("[GameOverWidget] Activated — Wave=%d, Kills=%d"),
		FinalWave, KillCount);
}

void UBNB_GameOverWidget::OnRestartClicked()
{
	UE_LOG(LogTemp, Log, TEXT("[GameOverWidget] Restart clicked"));

	if (ASurvivorGameMode* GM = Cast<ASurvivorGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->RestartGame();
	}
}
