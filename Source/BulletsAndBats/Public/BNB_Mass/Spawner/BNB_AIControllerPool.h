// BNB Mass Entity — AI Controller 对象池（临时方案 A）

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "BNB_AIControllerPool.generated.h"

class AAIController;
class ACharacter;

/**
 * UBNB_AIControllerPool
 *
 * 轻量 AAIController 对象池，为 Mass spawn 的 Character 提供 Controller 复用。
 *
 * 使用方式：
 *   - Acquire(World, Character): 从池中取出（或新创建）一个 Controller 并 Possess
 *   - Release(Controller): 归还到池中（UnPossess 后）
 *
 * 池满时 Release 会直接 Destroy 多余的 Controller，防止无限增长。
 */
UCLASS()
class BULLETSANDBATS_API UBNB_AIControllerPool : public UObject
{
	GENERATED_BODY()

public:
	/** 最大池中缓存数量（超过此数直接 Destroy） */
	static constexpr int32 MaxPoolSize = 64;

	/**
	 * 获取一个已 Possess 当前 Character 的 AAIController。
	 * 优先从池中取空闲实例，池空时 SpawnActor 新实例。
	 */
	AAIController* Acquire(UWorld* World, ACharacter* Character);

	/**
	 * 归还 Controller 到池中（先 UnPossess）。
	 * 如果池已满则直接 Destroy。
	 */
	void Release(AAIController* Controller);

	/** 清空池（销毁所有缓存 Controller） */
	void Empty();

private:
	/** 空闲 Controller 池 */
	UPROPERTY()
	TArray<TObjectPtr<AAIController>> IdleControllers;
};
