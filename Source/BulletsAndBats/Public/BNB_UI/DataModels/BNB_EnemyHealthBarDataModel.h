// BNB UI DataModel — Enemy Health Bar Projection
// 读 EntityRegistrySubsystem::GetDamagedEnemies() → WorldToScreen 投影 → 供蓝图 Canvas 消费

#pragma once

#include "CoreMinimal.h"
#include "BNB_EnemyHealthBarDataModel.generated.h"

/**
 * 单个受伤敌人的屏幕投影数据
 */
USTRUCT(BlueprintType)
struct BULLETSANDBATS_API FBNB_HealthBarScreenEntry
{
	GENERATED_BODY()

	/** Entity 索引（供蓝图侧辨识） */
	UPROPERTY(BlueprintReadOnly)
	int32 EntityIndex = 0;

	/** Entity SerialNumber（供蓝图侧辨识） */
	UPROPERTY(BlueprintReadOnly)
	int32 EntitySerial = 0;

	/** 屏幕位置（像素坐标，原点左上角） */
	UPROPERTY(BlueprintReadOnly)
	FVector2D ScreenPosition = FVector2D::ZeroVector;

	/** HP 百分比 [0, 1] */
	UPROPERTY(BlueprintReadOnly)
	float HPPercent = 1.f;

	/** 是否在屏幕内（超出视口则隐藏血条） */
	UPROPERTY(BlueprintReadOnly)
	bool bOnScreen = false;

	/** 与玩家的距离（可选，用于缩放血条大小） */
	UPROPERTY(BlueprintReadOnly)
	float DistanceToPlayer = 0.f;
};

/**
 * UBNB_EnemyHealthBarDataModel
 *
 * 每帧 TickUpdate() 中：
 *   1. 从 EntityRegistrySubsystem 读取 DamagedEnemies 数组
 *   2. 对每个有效 Entity 读取 FTransformFragment 拿到世界位置
 *   3. PlayerController::ProjectWorldLocationToScreen() 投影
 *   4. 读取 CombatStats 计算 HPPercent
 *   5. 写入 HealthBarEntries 数组
 *
 * 蓝图侧：
 *   绑定 TickUpdate → 读 HealthBarEntries → 循环更新 Canvas 中血条 Widget 的位置和填充
 */
UCLASS(BlueprintType)
class BULLETSANDBATS_API UBNB_EnemyHealthBarDataModel : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "BNB UI|Health Bar Data", meta = (WorldContext = "WorldContextObject"))
	void Initialize(UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "BNB UI|Health Bar Data")
	void TickUpdate();

	/** 最大输出的屏幕条目数（超出的按距离裁剪） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	int32 MaxScreenEntries = 40;

	/** 血条显示最大距离（超出此距离的 enemy 不显示血条） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	float MaxDisplayDistance = 3000.f;

	/**
	 * 血条屏幕空间 Y 偏移（像素）。
	 * 投影用 Entity 原始世界位置，投影后在屏幕坐标上向上偏移。
	 * 避免 WorldZOffset 在俯视角下因 Entity 自身 Z 高度导致严重投影偏差。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	float ScreenYOffset = -40.f;

	/** 本帧投影结果（蓝图只读） */
	UPROPERTY(BlueprintReadOnly, Category = "Data")
	TArray<FBNB_HealthBarScreenEntry> HealthBarEntries;

private:
	UPROPERTY(Transient)
	TObjectPtr<UWorld> CachedWorld;
};
