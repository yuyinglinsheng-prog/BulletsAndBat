// BNB Skill System — Skill Component Implementation

#include "SkillSystem/SkillComponent.h"
#include "SkillSystem/SkillDataAsset.h"
#include "SkillSystem/Nodes/BaseSkillEffectNode.h"
#include "BNB_Mass/Spawner/BNB_SpawnerSubsystem.h"
#include "BNB_Mass/BNB_SpatialQuerySubsystem.h"
#include "BNB_Mass/EntityRegistry/BNB_EntityRegistry.h"
#include "Survivor/BNB_UpgradeSubsystem.h"
#include "MassSignalSubsystem.h"
#include "Engine/World.h"

USkillComponent::USkillComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f; // 10 Hz 轮询技能冷却
}

void USkillComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerActor = GetOwner();
	InitExecutionContext();

	UE_LOG(LogTemp, Log, TEXT("[SkillComponent] BeginPlay: InitialSkills.Num=%d, Owner=%s"),
		InitialSkills.Num(), *GetNameSafe(OwnerActor));

	for (const TSoftObjectPtr<USkillDataAsset>& SoftAsset : InitialSkills)
	{
		if (USkillDataAsset* Skill = SoftAsset.LoadSynchronous())
		{
			AddSkill(Skill);
			UE_LOG(LogTemp, Log, TEXT("[SkillComponent] Loaded skill: %s, SkillID=%d, bAutoCast=%d"),
				*Skill->GetName(), Skill->SkillID, Skill->bAutoCast);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[SkillComponent] Total AutoSkills loaded: %d"), AutoSkills.Num());
}

void USkillComponent::InitExecutionContext()
{
	if (!OwnerActor)
	{
		return;
	}

	UWorld* World = OwnerActor->GetWorld();
	SkillContext.World = World;

	if (World)
	{
		SkillContext.SpawnerSubsystem = World->GetSubsystem<UBNB_SpawnerSubsystem>();
		SkillContext.SpatialQuery     = World->GetSubsystem<UBNB_SpatialQuerySubsystem>();
		SkillContext.SignalSubsystem  = World->GetSubsystem<UMassSignalSubsystem>();
		SkillContext.EntityRegistry   = World->GetSubsystem<UBNB_EntityRegistrySubsystem>();
	}
}

void USkillComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!OwnerActor || AutoSkills.Num() == 0)
	{
		return;
	}

	// 升级面板打开时不自动施放技能
	if (UWorld* World = GetWorld())
	{
		if (UBNB_UpgradeSubsystem* UpgradeSub = World->GetSubsystem<UBNB_UpgradeSubsystem>())
		{
			if (UpgradeSub->IsGamePaused())
			{
				return;
			}
		}
	}

	TickAutoSkills(DeltaTime);
}

void USkillComponent::TickAutoSkills(float DeltaTime)
{
	for (FSkillInstance& Inst : AutoSkills)
	{
		if (Inst.CooldownRemaining > 0.f)
		{
			Inst.CooldownRemaining -= DeltaTime;
			continue;
		}

		USkillDataAsset* Skill = Inst.Asset.LoadSynchronous();
		if (Skill && Skill->bAutoCast)
		{
			ExecuteSkill(Skill);

			Inst.CooldownRemaining = Skill->CooldownTime;
		}
	}
}

void USkillComponent::ExecuteSkill(USkillDataAsset* Skill)
{
	if (!Skill)
	{
		UE_LOG(LogTemp, Warning, TEXT("[SkillComponent] ExecuteSkill: Skill is null"));
		return;
	}
	if (!Skill->EffectRoot)
	{
		UE_LOG(LogTemp, Warning, TEXT("[SkillComponent] ExecuteSkill: Skill [%s] has no EffectRoot"), *Skill->GetName());
		return;
	}

	// ── 填入等级信息供节点使用 ──
	SkillContext.CurrentSkillLevel = Skill->CurrentLevel;
	if (Skill->LevelData.IsValidIndex(Skill->CurrentLevel - 1))
	{
		const FSkillLevelData& LvData = Skill->LevelData[Skill->CurrentLevel - 1];
		SkillContext.CurrentDamageScale = LvData.DamageScale;
		SkillContext.CurrentExtraProjectiles = LvData.ExtraProjectiles;
	}
	else
	{
		SkillContext.CurrentDamageScale = 1.f;
		SkillContext.CurrentExtraProjectiles = 0;
	}

	SkillContext.ResetResults();
	Skill->EffectRoot->Execute(SkillContext);
}

void USkillComponent::AddSkill(USkillDataAsset* InSkillAsset)
{
	if (!InSkillAsset)
	{
		return;
	}

	// 避免重复
	for (const FSkillInstance& Inst : AutoSkills)
	{
		if (Inst.Asset == InSkillAsset)
		{
			return;
		}
	}

	FSkillInstance NewInst;
	NewInst.Asset = InSkillAsset;
	NewInst.CooldownRemaining = 0.f;
	AutoSkills.Add(NewInst);
}

void USkillComponent::RemoveSkill(int32 InSkillID)
{
	AutoSkills.RemoveAll([InSkillID](const FSkillInstance& Inst)
	{
		USkillDataAsset* Skill = Inst.Asset.LoadSynchronous();
		return Skill && Skill->SkillID == InSkillID;
	});
}

void USkillComponent::UpgradeSkill(USkillDataAsset* InSkillAsset)
{
	if (!InSkillAsset) return;

	const int32 PrevLevel = InSkillAsset->CurrentLevel;
	if (PrevLevel >= InSkillAsset->MaxLevel)
	{
		UE_LOG(LogTemp, Warning, TEXT("[SkillComponent] UpgradeSkill: Skill [%s] already at max level %d"),
			*InSkillAsset->GetName(), InSkillAsset->MaxLevel);
		return;
	}

	InSkillAsset->CurrentLevel = PrevLevel + 1;

	// 应用 CD 缩放
	if (InSkillAsset->LevelData.IsValidIndex(InSkillAsset->CurrentLevel - 1))
	{
		const FSkillLevelData& LvData = InSkillAsset->LevelData[InSkillAsset->CurrentLevel - 1];

	// 应用 CD 缩放：用当前 CooldownTime * 新等级的 CooldownScale
	// （策划配置时 LevelData[Lv-1].CooldownScale 应为 1.0 → 0.85 → 0.72... 逐级递减）
	InSkillAsset->CooldownTime = InSkillAsset->CooldownTime * LvData.CooldownScale;
	}

	UE_LOG(LogTemp, Log, TEXT("[SkillComponent] UpgradeSkill: [%s] Lv%d → Lv%d, CD=%.2f"),
		*InSkillAsset->GetName(), PrevLevel, InSkillAsset->CurrentLevel, InSkillAsset->CooldownTime);
}
