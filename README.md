# BulletsAndBats
——Source是全部代码，另外还有截图和视频录制的展示，Github上传不了整个项目

**基于 Unreal Engine 5.7 Mass Entity 框架的 Vampire Survivors 风格动作游戏**

> 独立完成全部 C++ 架构设计与实现 | 个人展示项目

---

## 项目简介

BulletsAndBats 是一款使用 Unreal Engine 5 **Mass Entity (ECS)** 框架开发的类 Vampire Survivors 动作游戏。玩家操控角色在开放场景中生存，武器自动攻击潮水般涌来的敌人，击杀获得经验，升级选择强化，直到战败结算。

核心亮点：**在 UE5 的 ECS 架构上从零搭建了完整的战斗游戏框架**，包括技能节点组合系统、数据驱动的战斗数值、空间哈希碰撞检测、CommonUI 多层 UI 框架等。

---

## 技术栈

| 技术 | 说明 |
|------|------|
| **Unreal Engine 5.7** | 游戏引擎 |
| **C++** | 全部逻辑使用 C++ 实现 |
| **Mass Entity** | UE5 ECS 框架，驱动数千敌人同屏运行 |
| **CommonUI** | Lyra 风格多层 UI 系统 |
| **StateTree** | 行为树替代方案（预留） |
| **Niagara** | 粒子特效系统 |

---

## 架构亮点

### 🧩 技能节点组合系统

采用**组合模式 (Composite Pattern)** 设计的技能编辑器：

- **QueryEnemyNode** — 空间哈希近邻查询，Nearest / Random / AllInRange
- **SpawnProjectileNode** — 散射/追踪/环绕多种发射模式
- **CastAreaEffectNode** — 区域持续伤害与 Buff
- **RepeatNode** — 多次执行子节点
- **ConditionNode** — 条件分支控制

```
SkillDataAsset → CompositeNode → [QueryEnemy → SpawnProjectile → Repeat → ...]
```

所有技能通过 `DataAsset` 配置，设计师可自由组合节点构建新武器，无需修改 C++ 代码。

### 🌐 空间哈希网格

自建空间查询系统，支持高效的近邻搜索：

- `SpatialHashBuilderProcessor` — 每帧增量更新 Entity 网格归属
- `SpatialQuerySubsystem` — O(1) 半径查询，碰撞检测和技能索敌的基础

### ⚡ Signal 驱动的战斗系统

基于 Mass Signal 机制的解耦战斗管线：

```
投射物碰撞 → Signal → 命中事件队列 → SkillEffectProcessor（查表计算伤害/Buff）
死亡事件 → Signal → DeathProcessor（销毁实体 + 掉落物 + 经验结算）
```

### 📊 数据驱动的战斗数值

通过 `DT_SkillEffects` DataTable 集中管理所有技能效果：

| SkillID | Damage | BuffType | BuffDuration | HealAmount | Knockback |
|---------|--------|----------|--------------|------------|-----------|
| 101 | 10 | None | 0 | 0 | 0 |

无需修改代码即可调整数值、添加新技能效果。

### 🔄 Buff 系统

固定槽数组 + Bitmask 实现，零 Archetype 迁移：

- 支持 Burning（燃烧 DoT）、Slowed（减速）、Poisoned（中毒）等多类型 Buff
- `BNB_BuffProcessor` 每 Tick 处理 Buff 倒计时和周期性效果

---

## 已实现系统

| 系统 | 状态 | 说明 |
|------|:----:|------|
| Mass Entity 核心框架 | ✅ | 实体管理、Fragment 系统、Processor 管线 |
| 空间哈希网格 | ✅ | 近邻查询、碰撞检测 |
| Entity → Actor 同步 | ✅ | Mass Entity 位置同步到 Level Actor |
| ISM 渲染 | ✅ | 按 MetaType 注册 LOD 渲染 |
| 敌人刷怪 | ✅ | 波次递增、屏幕边缘生成、数量上限、远离剔除 |
| 敌人移动 | ✅ | 朝玩家移动、速度受 Buff 影响 |
| 技能节点系统 | ✅ | 组合模式、6 种节点类型 |
| 投射物系统 | ✅ | 飞行、碰撞、伤害传递 |
| 技能效果处理 | ✅ | 伤害/治疗/Buff 统一管线 |
| Buff 系统 | ✅ | Burning / Slowed / Poisoned |
| 碰撞伤害 | ✅ | 敌人接触玩家造成伤害 |
| 经验与升级 | ✅ | 击杀获得 XP → 升级暂停 → 三选一面板 |
| 升级子系统 | ✅ | 选项池加权随机（武器升级/新武器/回血） |
| 死亡系统 | ✅ | 玩家死亡 → GameOver 结算界面 → 重新开始 |
| CommonUI 框架 | ✅ | 多层 Stack：GameHud / Menu / Modal / Notification |
| HUD 数据模型 | ✅ | 桥接 Mass Entity Fragment 到 UI |
| 掉落物系统 | ✅ | 经验宝石掉落与磁吸拾取 |

---

## 项目结构

```
Source/BulletsAndBats/
├── Public/
│   ├── BNB_Mass/           # Mass Entity 核心（Fragment、Processor、Subsystem）
│   │   ├── Death/          # 死亡处理
│   │   ├── Enemy/          # 敌人移动
│   │   ├── Projectile/     # 投射物移动与碰撞
│   │   ├── Spawner/        # 敌人/掉落物生成
│   │   ├── Spatial/        # 空间哈希查询
│   │   ├── Buff/           # Buff 系统
│   │   └── EntityBuilders/ # 实体构建器
│   ├── SkillSystem/        # 技能节点组合系统
│   │   ├── Nodes/          # 各类技能节点
│   │   └── ...             # SkillDataAsset、SkillComponent
│   ├── BNB_UI/             # CommonUI 框架
│   │   ├── Widgets/        # UI 控件
│   │   └── DataModels/     # UI 数据桥接
│   ├── Survivor/           # 游戏模式、升级子系统
│   └── Settings/           # 项目配置
├── Private/                # 对应的 .cpp 实现
└── Docs/                   # 设计文档与踩坑记录
```

---

## 构建与运行

### 环境要求

- Unreal Engine 5.7
- Visual Studio 2022
- Windows 10/11

### 构建步骤

1. 克隆仓库
```bash
git clone <repo-url>
```

2. 右键 `BulletsAndBats.uproject` → **Generate Visual Studio project files**

3. 打开 `BulletsAndBats.sln`，编译 Development Editor 配置

4. 双击 `BulletsAndBats.uproject` 启动编辑器

5. 在编辑器中打开主关卡，点击 PIE (Play In Editor) 运行

---

## 已知限制与后续计划

- [ ] 技能节点类型扩展（近战扇形、AOE 火环、环绕飞镖）
- [ ] 战斗 HUD 完善（经验条、武器图标栏、计时器）
- [ ] 视觉反馈系统（受击闪烁、死亡爆裂）
- [ ] 敌人行为多样性（Tank / Shooter / Healer）
- [ ] 角色模型与动画资源替换

详见 [第二阶段开发计划](Docs/第二阶段/01_第二阶段开发计划.md)

---

## 许可证

MIT License
