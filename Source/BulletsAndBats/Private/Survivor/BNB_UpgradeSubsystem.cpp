#include "Survivor/BNB_UpgradeSubsystem.h"
#include "Survivor/SurvivorPlayerController.h"
#include "Survivor/SurvivorPawn.h"
#include "SkillSystem/SkillComponent.h"
#include "SkillSystem/SkillDataAsset.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "BNB_Mass/EntityBuilders/BNB_CommonFragments.h"
#include "MassSimulationSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "MassEntityUtils.h"
#include "MassEntityManager.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"

void UBNB_UpgradeSubsystem::PauseAndShow()
{
	UE_LOG(LogTemp, Warning, TEXT("[UpgradeSubsystem] Pausing simulation + pushing level-up panel..."));

	// ── 暂停所有 Mass Processor（Mass 原生 API） ──
	UWorld* World = GetWorld();
	if (World)
	{
		if (UMassSimulationSubsystem* SimSub = World->GetSubsystem<UMassSimulationSubsystem>())
		{
			SimSub->PauseSimulation();
		}
	}

	if (ASurvivorPlayerController* PC = Cast<ASurvivorPlayerController>(
		UGameplayStatics::GetPlayerController(this, 0)))
	{
		PC->SetInputMode(FInputModeUIOnly());
		PC->bShowMouseCursor = true;

		// 停止移动并禁用 Pawn 输入，防止面板期间角色响应移动键
		if (APawn* Pawn = PC->GetPawn())
		{
			Pawn->DisableInput(PC);
			if (UPawnMovementComponent* MoveComp = Pawn->GetMovementComponent())
			{
				MoveComp->StopMovementImmediately();
			}
		}

		PC->ShowLevelUpPanel();
	}
}

void UBNB_UpgradeSubsystem::ResumeGame()
{
	// ── 恢复所有 Mass Processor ──
	UWorld* World = GetWorld();
	if (World)
	{
		if (UMassSimulationSubsystem* SimSub = World->GetSubsystem<UMassSimulationSubsystem>())
		{
			SimSub->ResumeSimulation();
		}
	}

	if (ASurvivorPlayerController* PC = Cast<ASurvivorPlayerController>(
		UGameplayStatics::GetPlayerController(this, 0)))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;

		// 恢复 Pawn 输入
		if (APawn* Pawn = PC->GetPawn())
		{
			Pawn->EnableInput(PC);
		}
	}

	// 清空待升级计数（仅清一级；如果玩家升了多级，下次 Tick 再弹下一次）
	if (World)
	{
		if (UBNB_SpawnerSubsystem* Spawner = World->GetSubsystem<UBNB_SpawnerSubsystem>())
		{
			const FMassEntityHandle PlayerEnt = Spawner->GetPlayerEntity();
			FMassEntityManager& EM = UE::Mass::Utils::GetEntityManagerChecked(*World);
			if (FBNB_PlayerLevelFragment* PlayerLevel = EM.GetFragmentDataPtr<FBNB_PlayerLevelFragment>(PlayerEnt))
			{
				if (PlayerLevel->PendingUpgrades > 0)
				{
					PlayerLevel->PendingUpgrades--;
				}
			}
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("[UpgradeSubsystem] Game resumed"));
}

bool UBNB_UpgradeSubsystem::IsGamePaused() const
{
	// 委托给 Mass 原生暂停机制
	if (UWorld* World = GetWorld())
	{
		if (const UMassSimulationSubsystem* SimSub = World->GetSubsystem<UMassSimulationSubsystem>())
		{
			return SimSub->IsSimulationPaused();
		}
	}
	return false;
}

TArray<FUpgradeOption> UBNB_UpgradeSubsystem::GenerateOptions() const
{
	TArray<FUpgradeOption> Options;

	APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	USkillComponent* SkillComp = Pawn ? Pawn->FindComponentByClass<USkillComponent>() : nullptr;

	// ── 构建加权选项池 ──
	struct FPoolEntry
	{
		FUpgradeOption Option;
		float Weight = 0.f;
	};
	TArray<FPoolEntry> Pool;

	// 1. 已有武器升级（未满级的技能）
	if (SkillComp)
	{
		for (const FSkillInstance& Inst : SkillComp->GetEquippedSkills())
		{
			USkillDataAsset* Skill = Inst.Asset.LoadSynchronous();
			if (!Skill || Skill->CurrentLevel >= Skill->MaxLevel) continue;

			FPoolEntry Entry;
			Entry.Weight = 35.f;
			Entry.Option.Type = EUpgradeType::WeaponUpgrade;
			Entry.Option.SkillAsset = Skill;
			Entry.Option.CurrentLevel = Skill->CurrentLevel;
			Entry.Option.Title = FText::Format(
				FText::FromString(TEXT("{0} Lv{1} → {2}")),
				Skill->DisplayName.IsEmpty() ? FText::FromString(Skill->GetName()) : Skill->DisplayName,
				Skill->CurrentLevel, Skill->CurrentLevel + 1);
			Entry.Option.Description = FText::FromString(TEXT("提升伤害并减少冷却时间"));
			Pool.Add(Entry);
		}
	}

	// 2. 获得新武器（未满技能槽时）
	const TArray<USkillDataAsset*> AvailableNewWeapons = SkillComp
		? GetAllAvailableWeapons(SkillComp)
		: TArray<USkillDataAsset*>();

	if (SkillComp && SkillComp->GetEquippedSkills().Num() < SkillComp->GetMaxSkillSlots())
	{
		for (USkillDataAsset* NewSkill : AvailableNewWeapons)
		{
			FPoolEntry Entry;
			Entry.Weight = 20.f;
			Entry.Option.Type = EUpgradeType::NewWeapon;
			Entry.Option.SkillAsset = NewSkill;
			Entry.Option.CurrentLevel = NewSkill->CurrentLevel;
			Entry.Option.Title = FText::Format(
				FText::FromString(TEXT("获得 {0}")),
				NewSkill->DisplayName.IsEmpty() ? FText::FromString(NewSkill->GetName()) : NewSkill->DisplayName);
			Entry.Option.Description = FText::FromString(TEXT("获得一件新武器"));
			Pool.Add(Entry);
		}
	}

	// 3. 回血（始终可用）
	{
		FPoolEntry Entry;
		Entry.Weight = 10.f;
		Entry.Option.Type = EUpgradeType::Heal;
		Entry.Option.HealPercent = 0.3f;
		Entry.Option.Title = FText::FromString(TEXT("恢复生命"));
		Entry.Option.Description = FText::FromString(TEXT("恢复 30% 最大生命值"));
		Pool.Add(Entry);
	}

	// ── 加权随机选取 3 个去重选项 ──
	TArray<const FPoolEntry*> SelectedEntries;
	TArray<const FPoolEntry*> AvailableEntries;
	for (const FPoolEntry& E : Pool) AvailableEntries.Add(&E);

	const int32 NumToSelect = FMath::Min(3, AvailableEntries.Num());
	for (int32 i = 0; i < NumToSelect && AvailableEntries.Num() > 0; ++i)
	{
		// 计算总权重
		float TotalWeight = 0.f;
		for (const FPoolEntry* E : AvailableEntries) TotalWeight += E->Weight;

		float Roll = FMath::FRand() * TotalWeight;
		float Accum = 0.f;
		int32 SelectedIdx = 0;
		for (int32 j = 0; j < AvailableEntries.Num(); ++j)
		{
			Accum += AvailableEntries[j]->Weight;
			if (Roll <= Accum)
			{
				SelectedIdx = j;
				break;
			}
		}

		SelectedEntries.Add(AvailableEntries[SelectedIdx]);

		// 去重：移除同类选项（同类型+同 SkillAsset）
		const FUpgradeOption& Selected = AvailableEntries[SelectedIdx]->Option;
		AvailableEntries.RemoveAll([&Selected](const FPoolEntry* E)
		{
			return E->Option.Type == Selected.Type &&
				E->Option.SkillAsset == Selected.SkillAsset;
		});
	}

	for (const FPoolEntry* E : SelectedEntries)
	{
		Options.Add(E->Option);
	}

	return Options;
}

TArray<USkillDataAsset*> UBNB_UpgradeSubsystem::GetAllAvailableWeapons(USkillComponent* SkillComp) const
{
	TArray<USkillDataAsset*> Result;
	if (!SkillComp) return Result;

	// 收集已装备技能的 ID（去重）
	TSet<int32> EquippedIDs;
	for (const FSkillInstance& Inst : SkillComp->GetEquippedSkills())
	{
		if (USkillDataAsset* Skill = Inst.Asset.LoadSynchronous())
		{
			EquippedIDs.Add(Skill->SkillID);
		}
	}

	// 从 SkillComponent 的初始技能列表找出未装备的
	// 简化方案：遍历 CDO 上的 GetInitialSkills()（作为全局武器池）
	USkillComponent* CDO = SkillComp->GetClass()->GetDefaultObject<USkillComponent>();
	if (CDO)
	{
		for (const TSoftObjectPtr<USkillDataAsset>& SoftAsset : CDO->GetInitialSkills())
		{
			USkillDataAsset* Skill = SoftAsset.LoadSynchronous();
			if (Skill && !EquippedIDs.Contains(Skill->SkillID))
			{
				Result.Add(Skill);
			}
		}
	}

	return Result;
}

void UBNB_UpgradeSubsystem::ExecuteUpgrade(const FUpgradeOption& Option)
{
	switch (Option.Type)
	{
	case EUpgradeType::Heal:
	{
		UWorld* World = GetWorld();
		if (!World) return;

		// 回血：写 PlayerEntity 的 CombatStatsFragment
		if (UBNB_SpawnerSubsystem* Spawner = World->GetSubsystem<UBNB_SpawnerSubsystem>())
		{
			const FMassEntityHandle PlayerEnt = Spawner->GetPlayerEntity();
			FMassEntityManager& EM = UE::Mass::Utils::GetEntityManagerChecked(*World);
			if (FBNB_CombatStatsFragment* Stats = EM.GetFragmentDataPtr<FBNB_CombatStatsFragment>(PlayerEnt))
			{
				const float HealAmount = Stats->MaxHP * Option.HealPercent;
				Stats->CurrentHP = FMath::Min(Stats->MaxHP, Stats->CurrentHP + HealAmount);
				UE_LOG(LogTemp, Log, TEXT("[UpgradeSubsystem] Heal: +%.0f HP (%.0f/%.0f)"),
					HealAmount, Stats->CurrentHP, Stats->MaxHP);
			}
		}
		break;
	}

	case EUpgradeType::WeaponUpgrade:
	{
		// 已有武器升级
		if (Option.SkillAsset.IsNull()) break;

		USkillDataAsset* Skill = Option.SkillAsset.LoadSynchronous();
		if (!Skill) break;

		APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
		if (Pawn)
		{
			if (USkillComponent* SkillComp = Pawn->FindComponentByClass<USkillComponent>())
			{
				SkillComp->UpgradeSkill(Skill);
			}
		}
		break;
	}

	case EUpgradeType::NewWeapon:
	{
		// 获得新武器
		if (Option.SkillAsset.IsNull()) break;

		USkillDataAsset* Skill = Option.SkillAsset.LoadSynchronous();
		if (!Skill) break;

		APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
		if (Pawn)
		{
			if (USkillComponent* SkillComp = Pawn->FindComponentByClass<USkillComponent>())
			{
				SkillComp->AddSkill(Skill);
			}
		}
		break;
	}

	case EUpgradeType::Passive:
		// Step 7 实现
		UE_LOG(LogTemp, Warning, TEXT("[UpgradeSubsystem] Passive not yet implemented"));
		break;
	}

	ResumeGame();
}
