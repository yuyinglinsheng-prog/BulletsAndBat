// BNB Mass Entity — Entity MetaData ConstSharedFragment

#pragma once

#include "MassEntityElementTypes.h"
#include "GameplayTagContainer.h"
#include "BNB_EntityMetaData.generated.h"

/**
 * FBNB_CS_MetaData
 *
 * 不可修改的 Chunk 共享元数据，用于快速区分实体类型。
 * 因为是 ConstSharedFragment，同一 Chunk 内所有实体共享同一份数据（内存友好）。
 */
USTRUCT()
struct FBNB_CS_MetaData : public FMassConstSharedFragment
{
	GENERATED_BODY()

	/** 实体元类型标签 */
	UPROPERTY(EditAnywhere)
	FGameplayTag MetaTypeTag;

	inline bool IsValid() const;
};

inline bool FBNB_CS_MetaData::IsValid() const
{
	return MetaTypeTag.IsValid();
}
