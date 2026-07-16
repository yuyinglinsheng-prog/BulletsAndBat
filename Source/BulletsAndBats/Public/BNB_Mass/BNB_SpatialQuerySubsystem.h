// BNB Mass Entity — Spatial Query Subsystem
// 终身持有增量空间哈希网格（仿引擎 THierarchicalHashGrid2D 模式）

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HierarchicalHashGrid2D.h"
#include "MassEntityHandle.h"
#include "BNB_SpatialQuerySubsystem.generated.h"

/**
 * 空间哈希网格类型别名
 * NumLevels=1: 单层（entity 半径远小于 CellSize=160，无需多层）
 * LevelRatio=2: 单层下无实际影响
 * ItemIDType=FMassEntityHandle: 直接用 EntityHandle 做标识，无需额外映射
 */
using FBNB_HashGrid = THierarchicalHashGrid2D<1, 2, FMassEntityHandle>;

/**
 * UBNB_SpatialQuerySubsystem
 *
 * 终身持有增量空间哈希网格，不再每帧 Rebuild。
 * - Builder Processor 每帧做增量 Move
 * - entity 销毁时 Remove（由毁灭站点直接调用）
 * - 所有消费者通过 FMassEntityHandle 查询
 *
 * 与旧版的关键区别：
 *   - 网格永不销毁（无 MoveTemp → 无跨帧 Worker 悬空指针问题）
 *   - entity 以 FMassEntityHandle 标识（不需要 GridIndex 中间层）
 *   - 不存储 Positions/Radii（消费者直接从 EntityManager 读取）
 */
UCLASS()
class BULLETSANDBATS_API UBNB_SpatialQuerySubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// ── 生命周期 ───────────────────────────────────────
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// ── 单例 ───────────────────────────────────────────
	static UBNB_SpatialQuerySubsystem* Get(TNotNull<const UWorld*> World);
	static UBNB_SpatialQuerySubsystem& GetChecked(TNotNull<const UWorld*> World);

	// ── 生产者接口 ─────────────────────────────────────

	/** entity 首次注册到网格 */
	void AddToGrid(FMassEntityHandle Entity, const FBox& Bounds);

	/** entity 移出网格（销毁前调用） */
	void RemoveFromGrid(FMassEntityHandle Entity, const FBox& OldBounds);

	/** entity 位置发生变化 */
	void MoveInGrid(FMassEntityHandle Entity, const FBox& OldBounds, const FBox& NewBounds);

	// ── 消费者接口 ─────────────────────────────────────

	/** 获取只读网格引用（终身有效） */
	const FBNB_HashGrid& GetHashGrid() const { return HashGrid; }

	/** 获取 CellSize */
	float GetCellSize() const { return HashGrid.GetCellSize(0); }

	/** 网格是否已初始化 */
	bool IsValid() const { return bInitialized; }

	/**
	 * 圆形范围查询：返回 Center 半径 Radius 内的所有 FMassEntityHandle
	 * 注意：结果是 Cell 级别的（有少量假正面），调用方需自行做精确距离检查
	 */
	void QueryRadius(const FVector& Center, float Radius, TArray<FMassEntityHandle>& OutResults) const;

private:
	FBNB_HashGrid HashGrid;
	bool bInitialized = false;
};
