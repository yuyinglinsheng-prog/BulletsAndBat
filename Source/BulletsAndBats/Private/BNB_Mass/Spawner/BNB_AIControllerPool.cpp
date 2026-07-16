// BNB Mass Entity — AI Controller 对象池实现（临时方案 A）

#include "BNB_Mass/Spawner/BNB_AIControllerPool.h"
#include "GameFramework/Character.h"
#include "AIController.h"
#include "Engine/World.h"

AAIController* UBNB_AIControllerPool::Acquire(UWorld* World, ACharacter* Character)
{
	check(World);
	check(Character);

	AAIController* Controller = nullptr;

	// 优先从池中取
	while (IdleControllers.Num() > 0)
	{
		Controller = IdleControllers.Pop();
		if (IsValid(Controller))
		{
			break;
		}
		Controller = nullptr;
	}

	// 池空则新建
	if (!Controller)
	{
		Controller = World->SpawnActor<AAIController>(AAIController::StaticClass());
	}

	if (Controller)
	{
		Controller->Possess(Character);
	}

	return Controller;
}

void UBNB_AIControllerPool::Release(AAIController* Controller)
{
	if (!IsValid(Controller))
	{
		return;
	}

	Controller->UnPossess();

	if (IdleControllers.Num() < MaxPoolSize)
	{
		IdleControllers.Add(Controller);
	}
	else
	{
		Controller->Destroy();
	}
}

void UBNB_AIControllerPool::Empty()
{
	for (AAIController* C : IdleControllers)
	{
		if (IsValid(C))
		{
			C->Destroy();
		}
	}
	IdleControllers.Empty();
}
