// BNB Mass Entity — Registry Trait Implementation


#include "BNB_Mass/EntityBuilders/Traits/BNB_Trait_Registry.h"

void UBNB_Trait_Registry::BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const
{
	// ── 1. Registry 追踪 Tag ────────────────────────
	BuildContext.AddTag<FBNB_RegistryTag>();

	// ── 2. 元数据 ConstSharedFragment ───────────────
	FBNB_CS_MetaData MetaData;
	MetaData.MetaTypeTag = MetaTypeTag;
	FConstSharedStruct ConstSharedStruct = FConstSharedStruct::Make(MetaData);
	BuildContext.AddConstSharedFragment(ConstSharedStruct);
}
