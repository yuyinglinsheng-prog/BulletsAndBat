// BNB Mass Entity — Entity Registry Observer Processors

#pragma once

#include "CoreMinimal.h"
#include "MassObserverProcessor.h"
#include "BNB_EntityRegistryProcessor.generated.h"

class UBNB_EntityRegistrySubsystem;

/**
 * UBNB_EntityRegistryCreated
 *
 * 观察所有带 FBNB_RegistryTag 的实体创建事件。
 * 收集实体的上下文后转发给 UBNB_EntityRegistrySubsystem 进行注册。
 */
UCLASS()
class BULLETSANDBATS_API UBNB_EntityRegistryCreated : public UMassObserverProcessor
{
	GENERATED_BODY()

public:
	UBNB_EntityRegistryCreated();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery Query;
};

/**
 * UBNB_EntityRegistryDestroyed
 *
 * 观察所有带 FBNB_RegistryTag 的实体销毁事件。
 * 收集实体的上下文后转发给 UBNB_EntityRegistrySubsystem 进行注销。
 */
UCLASS()
class BULLETSANDBATS_API UBNB_EntityRegistryDestroyed : public UMassObserverProcessor
{
	GENERATED_BODY()

public:
	UBNB_EntityRegistryDestroyed();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery Query;
};
