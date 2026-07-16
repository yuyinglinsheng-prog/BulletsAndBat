// BNB Mass Entity — Representation Subsystem Implementation


#include "BNB_Mass/Representation/BNB_RepresentationSubsystem.h"
#include "BNB_Mass/Representation/BNB_MassRepresentationActorManagement.h"
#include "BNB_Mass/GameData/BNB_GameDataSettings.h"
#include "MassRepresentationSubsystem.h"
#include "MassSimulationSubsystem.h"
#include "MassCommonFragments.h"
#include "MassEntityManager.h"
#include "Engine/World.h"
#include "Engine/DataTable.h"

void UBNB_RepresentationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	Collection.InitializeDependency<UMassSimulationSubsystem>();
	Collection.InitializeDependency<UMassRepresentationSubsystem>();

	const UBNB_GameDataSettings* Settings = GetDefault<UBNB_GameDataSettings>();
	if (!Settings || Settings->EntityVisualTable.IsNull())
	{
		UE_LOG(LogTemp, Error, TEXT("[BNB_RepSubsystem] No DT_EntityVisual path configured in Project Settings → Game → BNB Game Data"));
		return;
	}

	UDataTable* DT = Cast<UDataTable>(Settings->EntityVisualTable.TryLoad());
	if (!DT)
	{
		UE_LOG(LogTemp, Error, TEXT("[BNB_RepSubsystem] Failed to load DT_EntityVisual from %s"), *Settings->EntityVisualTable.ToString());
		return;
	}

	LoadVisualTable(DT);

	// 对缓存的每一行注册 ISM Mesh 和 Actor 模板
	for (auto& Pair : CachedVisualRows)
	{
		const FGameplayTag& MetaTypeTag = Pair.Key;
		const FBNB_EntityVisualRow& Desc = Pair.Value;

		UE_LOG(LogTemp, Log, TEXT("[BNB_RepSubsystem] Visual: Tag=[%s] MeshPath=[%s] MeshValid=%d CharPath=[%s] ActorPath=[%s] ColRadius=%.1f"),
			*MetaTypeTag.ToString(),
			*Desc.Mesh.ToSoftObjectPath().ToString(),
			Desc.Mesh.IsValid(),
			*Desc.CharacterTemplateClass.ToSoftObjectPath().ToString(),
			*Desc.ActorTemplateClass.ToSoftObjectPath().ToString(),
			Desc.CollisionRadius);

		if (Desc.Mesh.IsNull())
		{
			UE_LOG(LogTemp, Log, TEXT("[BNB_RepSubsystem] No Mesh for [%s] — skipping ISM registration"), *MetaTypeTag.ToString());
			MetaTypeToTemplateActorIndex.Add(MetaTypeTag, INDEX_NONE);
			continue;
		}

		// 注册 Mesh 到引擎 UMassRepresentationSubsystem
		UStaticMesh* Mesh = Desc.Mesh.LoadSynchronous();
		checkf(Mesh, TEXT("[BNB_RepSubsystem] Failed to load mesh for [%s]: %s"),
			*MetaTypeTag.ToString(), *Desc.Mesh.ToSoftObjectPath().ToString());

		FStaticMeshInstanceVisualizationDesc MeshDescBuilder;
		FMassStaticMeshInstanceVisualizationMeshDesc MeshDesc;
		MeshDesc.Mesh = Mesh;

		// 加载并设置材质覆写
		for (const auto& SoftMat : Desc.MaterialOverrides)
		{
			if (!SoftMat.IsNull())
			{
				if (UMaterialInterface* Mat = SoftMat.LoadSynchronous())
				{
					MeshDesc.MaterialOverrides.Add(Mat);
				}
			}
		}

		MeshDescBuilder.Meshes.Add(MeshDesc);
		FStaticMeshInstanceVisualizationDescHandle Handle = RegisterMesh(MeshDescBuilder);

		MetaTypeToHandle.Add(MetaTypeTag, Handle);
		RegisterActorTemplates(MetaTypeTag, Desc);
	}

	UE_LOG(LogTemp, Log, TEXT("[BNB_RepSubsystem] Loaded %d visual rows, registered %d ISM entries"),
		CachedVisualRows.Num(), MetaTypeToHandle.Num());
}

void UBNB_RepresentationSubsystem::Deinitialize()
{
	MetaTypeToHandle.Empty();
	CachedVisualRows.Empty();
	MetaTypeToTemplateActorIndex.Empty();
	Super::Deinitialize();
}

void UBNB_RepresentationSubsystem::LoadVisualTable(UDataTable* DT)
{
	static const FString ContextStr(TEXT("RepresentationSubsystem::LoadVisualTable"));

	// ── Step 1: 收集原始行 ─────────────────────────────
	TMap<FGameplayTag, FBNB_EntityVisualRow> RawRows;

	TArray<FName> RowNames = DT->GetRowNames();
	for (const FName& RowName : RowNames)
	{
		const FBNB_EntityVisualRow* Row = DT->FindRow<FBNB_EntityVisualRow>(RowName, ContextStr);
		if (!Row) continue;
		if (!Row->MetaTypeTag.IsValid()) continue;

		RawRows.Add(Row->MetaTypeTag, *Row);
	}

	// ── Step 2: 字段级继承摊平 ─────────────────────────
	FBNB_EntityVisualRow Defaults;

	for (auto& Pair : RawRows)
	{
		FGameplayTag Tag = Pair.Key;
		FBNB_EntityVisualRow& Row = Pair.Value;

		FGameplayTag Parent = Tag.RequestDirectParent();
		while (Parent.IsValid())
		{
			const FBNB_EntityVisualRow* ParentRow = RawRows.Find(Parent);
			if (ParentRow)
			{
				if (Row.Mesh.IsNull())
					Row.Mesh = ParentRow->Mesh;
				if (Row.ActorTemplateClass.IsNull())
					Row.ActorTemplateClass = ParentRow->ActorTemplateClass;
				if (Row.CharacterTemplateClass.IsNull())
					Row.CharacterTemplateClass = ParentRow->CharacterTemplateClass;
				if (Row.CollisionRadius == Defaults.CollisionRadius)
					Row.CollisionRadius = ParentRow->CollisionRadius;
				if (Row.LODHighDistance == Defaults.LODHighDistance)
					Row.LODHighDistance = ParentRow->LODHighDistance;
				if (Row.LODMediumDistance == Defaults.LODMediumDistance)
					Row.LODMediumDistance = ParentRow->LODMediumDistance;
				if (Row.CullDistance == Defaults.CullDistance)
					Row.CullDistance = ParentRow->CullDistance;
				if (Row.MaterialOverrides.IsEmpty() && !ParentRow->MaterialOverrides.IsEmpty())
					Row.MaterialOverrides = ParentRow->MaterialOverrides;
			}
			Parent = Parent.RequestDirectParent();
		}
	}

	// ── Step 3: 写入缓存 ───────────────────────────────
	for (auto& Pair : RawRows)
	{
		CachedVisualRows.Add(Pair.Key, MoveTemp(Pair.Value));
	}
}

// ═══════════════════════════════════════════════════════
// 单例
// ═══════════════════════════════════════════════════════

UBNB_RepresentationSubsystem* UBNB_RepresentationSubsystem::Get(TNotNull<const UWorld*> World)
{
	return World->GetSubsystem<UBNB_RepresentationSubsystem>();
}

UBNB_RepresentationSubsystem& UBNB_RepresentationSubsystem::GetChecked(TNotNull<const UWorld*> World)
{
	UBNB_RepresentationSubsystem* Result = Get(World);
	check(Result);
	return *Result;
}

// ═══════════════════════════════════════════════════════
// 查询 API
// ═══════════════════════════════════════════════════════

const FBNB_EntityVisualRow* UBNB_RepresentationSubsystem::GetVisualRow(FGameplayTag MetaTypeTag) const
{
	return CachedVisualRows.Find(MetaTypeTag);
}

int16 UBNB_RepresentationSubsystem::GetHighResTemplateActorIndex(FGameplayTag MetaTypeTag) const
{
	if (const int16* Found = MetaTypeToTemplateActorIndex.Find(MetaTypeTag))
	{
		return *Found;
	}
	return INDEX_NONE;
}

FStaticMeshInstanceVisualizationDescHandle UBNB_RepresentationSubsystem::GetMeshHandle(FGameplayTag MetaTypeTag) const
{
	if (const FStaticMeshInstanceVisualizationDescHandle* Found = MetaTypeToHandle.Find(MetaTypeTag))
	{
		return *Found;
	}
	UE_LOG(LogTemp, Warning, TEXT("[BNB_RepSubsystem] No mesh registered for MetaType [%s]"), *MetaTypeTag.ToString());
	return FStaticMeshInstanceVisualizationDescHandle();
}

float UBNB_RepresentationSubsystem::GetCullDistance(FGameplayTag MetaTypeTag) const
{
	if (const FBNB_EntityVisualRow* Found = CachedVisualRows.Find(MetaTypeTag))
	{
		return Found->CullDistance;
	}
	return 0.f;
}

FStaticMeshInstanceVisualizationDescHandle UBNB_RepresentationSubsystem::RegisterMesh(const FStaticMeshInstanceVisualizationDesc& Desc) const
{
	UMassRepresentationSubsystem* RepSys = GetWorld()->GetSubsystem<UMassRepresentationSubsystem>();
	check(RepSys);
	return RepSys->FindOrAddStaticMeshDesc(Desc);
}

// ═══════════════════════════════════════════════════════
// 分层能力注入
// ═══════════════════════════════════════════════════════

void UBNB_RepresentationSubsystem::InjectRenderingCapability(
	UE::Mass::FEntityBuilder& Builder,
	FGameplayTag MetaTypeTag) const
{
	const FBNB_EntityVisualRow* Desc = GetVisualRow(MetaTypeTag);
	if (!Desc)
	{
		UE_LOG(LogTemp, Error, TEXT("[BNB_RepSubsystem] InjectRendering: No config for MetaType [%s]"), *MetaTypeTag.ToString());
		return;
	}

	// 无 Mesh 且无 Actor/Character 模板的 Entity 不需要渲染注入
	if (Desc->Mesh.IsNull() && Desc->CharacterTemplateClass.IsNull() && Desc->ActorTemplateClass.IsNull())
	{
		return;
	}

	// ── 1. Representation 核心 Fragment ─────────────────
	const int16 TemplateActorIndex = GetHighResTemplateActorIndex(MetaTypeTag);
	FMassRepresentationFragment RepFragment;
	RepFragment.StaticMeshDescHandle = GetMeshHandle(MetaTypeTag);
	RepFragment.HighResTemplateActorIndex = TemplateActorIndex;
	RepFragment.LowResTemplateActorIndex = INDEX_NONE;
	RepFragment.CurrentRepresentation = (TemplateActorIndex != INDEX_NONE)
		? EMassRepresentationType::HighResSpawnedActor
		: EMassRepresentationType::StaticMeshInstance;

	Builder.Add<FMassRepresentationFragment>(RepFragment);

	// ── 2. LOD Fragment ─────────────────────────────────
	FMassRepresentationLODFragment LODFragment;
	LODFragment.LOD = EMassLOD::High;
	LODFragment.LODSignificance = 1.0f;
	Builder.Add<FMassRepresentationLODFragment>(LODFragment);

	// ── 3. ViewerInfo Fragment + LOD Collector Tag ──────
	FMassViewerInfoFragment ViewerInfoFragment;
	Builder.Add<FMassViewerInfoFragment>(ViewerInfoFragment);
	Builder.Add<FMassCollectLODViewerInfoTag>();

	// ── 4. UMassUpdateISMProcessor 必需 ─────────────────
	FMassVisualizationChunkFragment VisChunkFragment;
	Builder.Add<FMassVisualizationChunkFragment>();

	UMassRepresentationSubsystem* EngineRepSys = GetWorld()->GetSubsystem<UMassRepresentationSubsystem>();
	FMassRepresentationSubsystemSharedFragment RepSharedFragment;
	RepSharedFragment.RepresentationSubsystem = EngineRepSys;
	Builder.Add<FMassRepresentationSubsystemSharedFragment>(RepSharedFragment);

	Builder.Add<FMassVisualizationProcessorTag>();

	FMassActorFragment ActorFragment;
	Builder.Add<FMassActorFragment>(ActorFragment);

	// ── 5. RepresentationParameters ──
	FMassEntityManager& EntityManager = Builder.GetEntityManager().Get();

	FMassRepresentationParameters RepParams;
	RepParams.RepresentationActorManagementClass = UBNB_MassRepresentationActorManagement::StaticClass();
	const bool bHasActorTemplate = TemplateActorIndex != INDEX_NONE && Desc->LODHighDistance > 0.f;
	if (bHasActorTemplate)
	{
		RepParams.LODRepresentation[EMassLOD::High]   = EMassRepresentationType::HighResSpawnedActor;
		RepParams.LODRepresentation[EMassLOD::Medium] = EMassRepresentationType::StaticMeshInstance;
		RepParams.LODRepresentation[EMassLOD::Low]    = EMassRepresentationType::None;
	}
	else
	{
		RepParams.LODRepresentation[EMassLOD::High]   = EMassRepresentationType::StaticMeshInstance;
		RepParams.LODRepresentation[EMassLOD::Medium] = EMassRepresentationType::StaticMeshInstance;
		RepParams.LODRepresentation[EMassLOD::Low]    = EMassRepresentationType::StaticMeshInstance;
	}
	RepParams.LODRepresentation[EMassLOD::Off] = EMassRepresentationType::None;

	{
		FConstSharedStruct ParamsFragment = EntityManager.GetOrCreateConstSharedFragment(RepParams);
		ParamsFragment.Get<const FMassRepresentationParameters>().ComputeCachedValues();
	}
	Builder.Add<FMassRepresentationParameters>(RepParams);

	// ── 6. UMassVisualizationLODProcessor 必需 ──────────
	Builder.Add<FMassVisualizationLODProcessorTag>();

	FMassVisualizationLODParameters LODParams;
	LODParams.DistanceToFrustum = Desc->CullDistance;
	LODParams.DistanceToFrustumHysteresis = 1000.f;
	LODParams.BaseLODDistance[EMassLOD::High]   = 0.f;
	LODParams.BaseLODDistance[EMassLOD::Medium] = Desc->LODHighDistance;
	LODParams.BaseLODDistance[EMassLOD::Low]    = Desc->LODMediumDistance;
	LODParams.BaseLODDistance[EMassLOD::Off]    = Desc->CullDistance;
	Builder.Add<FMassVisualizationLODParameters>(LODParams);

	{
		FMassVisualizationLODSharedFragment VisLODShared;
		VisLODShared.LODCalculator.Initialize(
			LODParams.BaseLODDistance,
			LODParams.BufferHysteresisOnDistancePercentage / 100.f,
			LODParams.LODMaxCount,
			nullptr,
			LODParams.DistanceToFrustum,
			LODParams.DistanceToFrustumHysteresis,
			LODParams.VisibleLODDistance);

		const UScriptStruct* ScriptStruct = FMassVisualizationLODSharedFragment::StaticStruct();
		FSharedStruct LODSharedFragment = EntityManager.GetOrCreateSharedFragment(
			*ScriptStruct,
			reinterpret_cast<const uint8*>(&VisLODShared));

		Builder.Add<FMassVisualizationLODSharedFragment>(
			*reinterpret_cast<const FMassVisualizationLODSharedFragment*>(LODSharedFragment.GetMemory()));
	}
}

// ═══════════════════════════════════════════════════════
// Actor 模板注册
// ═══════════════════════════════════════════════════════

void UBNB_RepresentationSubsystem::RegisterActorTemplates(const FGameplayTag& MetaTypeTag, const FBNB_EntityVisualRow& Desc)
{
	UMassRepresentationSubsystem* EngineRepSys = GetWorld()->GetSubsystem<UMassRepresentationSubsystem>();
	check(EngineRepSys);

	TSubclassOf<AActor> ActorClass = nullptr;

	// Character 优先
	if (!Desc.CharacterTemplateClass.IsNull())
	{
		ActorClass = Desc.CharacterTemplateClass.LoadSynchronous();
		if (ActorClass)
		{
			const int16 Index = EngineRepSys->FindOrAddTemplateActor(ActorClass);
			MetaTypeToTemplateActorIndex.Add(MetaTypeTag, Index);
			UE_LOG(LogTemp, Log, TEXT("[BNB_RepSubsystem] Registered Character template for [%s]: class=[%s] idx=%d"),
				*MetaTypeTag.ToString(), *ActorClass->GetName(), Index);
			return;
		}
	}

	if (!Desc.ActorTemplateClass.IsNull())
	{
		ActorClass = Desc.ActorTemplateClass.LoadSynchronous();
		if (ActorClass)
		{
			const int16 Index = EngineRepSys->FindOrAddTemplateActor(ActorClass);
			MetaTypeToTemplateActorIndex.Add(MetaTypeTag, Index);
			UE_LOG(LogTemp, Log, TEXT("[BNB_RepSubsystem] Registered Actor template for [%s]: class=[%s] idx=%d"),
				*MetaTypeTag.ToString(), *ActorClass->GetName(), Index);
			return;
		}
	}

	MetaTypeToTemplateActorIndex.Add(MetaTypeTag, INDEX_NONE);
	UE_LOG(LogTemp, Log, TEXT("[BNB_RepSubsystem] No Actor/Character template for [%s], ISM only"), *MetaTypeTag.ToString());
}
