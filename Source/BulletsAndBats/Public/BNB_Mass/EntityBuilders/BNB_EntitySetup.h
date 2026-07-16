// BNB Mass Entity — 纯 C++ Entity Builder 工具函数
// 相当于 Trait 的 BuildTemplate，但入口是 FMassEntityBuilder
// 用于代码驱动的 entity 创建（非配置/蓝图驱动的 Spawner）

#pragma once

#include "CoreMinimal.h"
#include "MassEntityBuilder.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "BNB_Mass/Movement/BNB_MovementFragments.h"
#include "BNB_Mass/EntityRegistry/BNB_EntityMetaData.h"
#include "BNB_Mass/EntityRegistry/BNB_EntityRegistry.h"
#include "BNB_Mass/EntityBuilders/BNB_CommonFragments.h"
#include "BNB_Mass/Buff/BNB_BuffFragments.h"
#include "GameplayTagContainer.h"

namespace BNB::EntitySetup
{
	/**
	 * 添加移动系统所需的全部 Fragment + Tag：
	 *   - FBNB_FlockingParticipantTag  — 参与群体分离/对齐（白名单）
	 *   - 自定义速度 Fragment（MoveSpeed, SpeedModifier）
	 *   - 引擎期望速度 Fragment（DesiredMovement — EnemyMoveProcessor 写入）
	 *   - 引擎速度 Fragment（Velocity — ApplyMovement 使用）
	 *   - AgentRadiusFragment（分离力/避让使用的碰撞半径）
	 *   - CodeDrivenMovementTag（通知 ApplyMovement 本 entity 由代码驱动）
	 */
	inline void AddMovement(UE::Mass::FEntityBuilder& Builder)
	{
		Builder.Add<FBNB_FlockingParticipantTag>();
		Builder.Add<FBNB_MoveSpeedFragment>();
		Builder.Add<FBNB_SpeedModifierFragment>();
		Builder.Add<FMassVelocityFragment>();
		Builder.Add<FMassDesiredMovementFragment>();
		Builder.Add<FMassCodeDrivenMovementTag>();
		Builder.Add<FAgentRadiusFragment>();
	}

	/**
	 * 添加 Registry 追踪 Tag + 元数据 ConstShared Fragment。
	 * 用于按 MetaTypeTag 查询存活 entity、剔除等操作。
	 */
	inline void AddRegistry(UE::Mass::FEntityBuilder& Builder, FGameplayTag MetaTypeTag)
	{
		Builder.Add<FBNB_RegistryTag>();

		FBNB_CS_MetaData MetaData;
		MetaData.MetaTypeTag = MetaTypeTag;
		Builder.Add<FBNB_CS_MetaData>(MetaData);
	}

	/**
	 * 添加战斗系统所需的全部 Fragment：
	 *   - FBNB_CombatStatsFragment      — HP/攻击力/防御
	 *   - FBNB_SkillEffectEventFragment — 技能命中事件（零 archetype 迁移）
	 *   - FBNB_BuffContainerFragment    — Buff 槽（零 archetype 迁移）
	 *   - FBNB_XPFragment               — 经验值
	 */
	inline void AddCombat(UE::Mass::FEntityBuilder& Builder)
	{
		Builder.Add<FBNB_CombatStatsFragment>();
		Builder.Add<FBNB_SkillEffectEventFragment>();
		Builder.Add<FBNB_BuffContainerFragment>();
		Builder.Add<FBNB_XPFragment>();
	}

	/**
	 * 添加投射物所需的全部 Fragment：
	 *   - FBNB_ProjectileFragment   — SkillID / SourceSerial / Speed / LifeSpan / bPierce
	 *   - FMassVelocityFragment     — 飞行速度向量
	 *   - FAgentRadiusFragment      — 碰撞半径（用于空间哈希）
	 *
	 * 注：不添加 FMassCodeDrivenMovementTag。
	 * ProjectileMoveProcessor 直接写 FTransformFragment，不走 ApplyMovement。
	 */
	inline void AddProjectile(UE::Mass::FEntityBuilder& Builder)
	{
		Builder.Add<FBNB_ProjectileFragment>();
		Builder.Add<FMassVelocityFragment>();
		Builder.Add<FAgentRadiusFragment>();
	}
}
