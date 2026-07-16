// BNB Mass Entity — Representation Subsystem

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "MassRepresentationTypes.h"
#include "MassEntityBuilder.h"
#include "MassCommonFragments.h"
#include "MassRepresentationFragments.h"
#include "MassLODLogic.h"
#include "MassLODFragments.h"
#include "MassRepresentationSubsystem.h"
#include "MassVisualizationLODProcessor.h"
#include "MassRepresentationProcessor.h"
#include "MassActorSubsystem.h"
#include "MassEntityManager.h"
#include "BNB_Mass/GameData/BNB_GameDataTypes.h"
#include "BNB_RepresentationSubsystem.generated.h"

/**
 * UBNB_RepresentationSubsystem
 *
 * 集中管理 Mass 实体可视化配置的 WorldSubsystem。
 * - 启动时从 UBNB_GameDataSettings 的 DT_EntityVisual 加载配置
 * - 做 Tag 继承摊平后注册 Mesh/Actor 模板
 * - 提供分层能力注入函数，不同 Entity 类型按需调用
 *
 * 不需要 Tick，纯配置 + 查表。
 */
UCLASS()
class BULLETSANDBATS_API UBNB_RepresentationSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// ── 生命周期 ───────────────────────────────────────
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ── 单例访问 ───────────────────────────────────────
	static UBNB_RepresentationSubsystem* Get(TNotNull<const UWorld*> World);
	static UBNB_RepresentationSubsystem& GetChecked(TNotNull<const UWorld*> World);

	// ── 分层能力注入 ───────────────────────────────────

	/**
	 * 为 Builder 注入渲染所需的所有 Fragment + Tag。
	 * 所有通过本系统部署的 Entity 都必须调用此函数。
	 */
	void InjectRenderingCapability(UE::Mass::FEntityBuilder& Builder, FGameplayTag MetaTypeTag) const;

	// ── 查询 API ───────────────────────────────────────

	/** 按 MetaTypeTag 查询可视化配置（Mesh / Actor模板 / 碰撞半径 / LOD） */
	const FBNB_EntityVisualRow* GetVisualRow(FGameplayTag MetaTypeTag) const;

	/** 按 MetaTypeTag 查询 High LOD Actor/Character 模板索引，INDEX_NONE 表示无模板 */
	int16 GetHighResTemplateActorIndex(FGameplayTag MetaTypeTag) const;

	/** 按 MetaTypeTag 查询已注册的 Mesh Handle */
	FStaticMeshInstanceVisualizationDescHandle GetMeshHandle(FGameplayTag MetaTypeTag) const;

	/** 按 MetaTypeTag 查询已注册的剔除距离 */
	float GetCullDistance(FGameplayTag MetaTypeTag) const;

private:
	/** 加载 DT_EntityVisual 并摊平 Tag 继承 */
	void LoadVisualTable(UDataTable* DT);

	FStaticMeshInstanceVisualizationDescHandle RegisterMesh(const FStaticMeshInstanceVisualizationDesc& Desc) const;

	/** 注册 Actor/Character 模板类到引擎 UMassRepresentationSubsystem */
	void RegisterActorTemplates(const FGameplayTag& MetaTypeTag, const FBNB_EntityVisualRow& Desc);

	// ── 成员 ───────────────────────────────────────────
	UPROPERTY(Transient)
	TMap<FGameplayTag, FStaticMeshInstanceVisualizationDescHandle> MetaTypeToHandle;

	/** 可视化配置缓存（已摊平） */
	TMap<FGameplayTag, FBNB_EntityVisualRow> CachedVisualRows;

	/** MetaTypeTag → High LOD Actor/Character 模板索引（INDEX_NONE = 纯 ISM） */
	TMap<FGameplayTag, int16> MetaTypeToTemplateActorIndex;
};
