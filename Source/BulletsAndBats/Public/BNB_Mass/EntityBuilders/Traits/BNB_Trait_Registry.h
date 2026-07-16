// BNB Mass Entity — Registry Trait (for EntityConfig usage)

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTraitBase.h"
#include "MassEntityTemplateRegistry.h"
#include "BNB_Mass/EntityRegistry/BNB_EntityMetaData.h"
#include "BNB_Mass/EntityRegistry/BNB_EntityRegistry.h"
#include "BNB_Trait_Registry.generated.h"

/**
 * UBNB_Trait_Registry
 *
 * 为 EntityConfig 方案添加 Registry 追踪所需的 Tag 和 ConstSharedFragment。
 * 在 EntityConfig Asset 中配置 MetaTypeTag 即可。
 */
UCLASS()
class BULLETSANDBATS_API UBNB_Trait_Registry : public UMassEntityTraitBase
{
	GENERATED_BODY()

public:
	/** 这个实体的元类型标签 */
	UPROPERTY(EditAnywhere, Category = "Registry")
	FGameplayTag MetaTypeTag;

protected:
	virtual void BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const override;
};
