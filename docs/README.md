**中文** | [English](README_EN.md)

# L4D2-Plugins

Left 4 Dead 2 SourceMod 服务器自研与深度改造插件合集，聚焦**拟人化生还者 Bot AI**、**联动标记**、**一站式投票/人数管理**与**自动换图**。每个插件均按 `addons/sourcemod/` 标准结构独立打包，附带编译产物、源码与配套服务器参数。

> 📖 **完整安装部署、前置依赖、全部命令与 ConVar 参数表请查阅：[详细使用说明](使用说明.md)**

---

## 插件与新增 / 改进功能

### 1. `l4d2_bot_ai_suite` — 生还者 Bot 拟人 AI 套件（自研，`v1.8.1`）

10 模块一体化的生还者 Bot 深度增强插件，消除原版 Bot 机械感、穿墙锁敌与“猪队友”行为：

- **拟人视觉与战斗**（`combat`）：前向 190° 真实人眼视野 + 230 单位身后听觉感知（严格射线遮挡校验，不透视不锁墙）；平滑拟人转枪、轻微准星晃动与紧急情况提速；7 级火力掩护（优先救被控、拦截 Tank 石头、VIP 动作提前掩护打包/拉人/电击器/放弹药/倒油桶）；轮流错峰换弹；近身 Boomer 只推不射爆（并拦截原生 AI 误爆）；单次掷骰的拟人空中推开飞扑 Hunter/Jockey；防暴兵推开绕背击杀；Tank 安全距离边打边退绕障避火避痰风筝；主武器无限备弹（跳过 M60）且有弹不乱切手枪（榴弹允许近身切副武器）。
- **护卫阵型、防撞枪线与团队协同**（`formation`）：按真人数量均分专属护卫 Bot，提供 3 套阵型方案（`!formation` 切换并自动回写配置永久保存，支持公服仅限管理员写盘，附 `!buddy` / `!follow`）；原地转身锁航向不绕圈，走位与站位全程避开人类枪线（不横穿枪口，窄道自动下蹲让枪线）；高低差同平台归队、单门终点安全室让门入内与梯子逐个排队/梯口自动让位；挂边/倒地拉人自动让权，队友被控时主动绕墙拉枪线救援；角色特感语音报点，并联动 `l4d2_item_hint` 在真实视野发现特感/Tank/Witch 时自动标记；内置修复安全室闲聊 Talk 锁导致 Z/X 无线电无法发出的问题。
- **女巫静步绕行与霰弹枪秒杀**（`witch`）：靠近未惊动女巫自动关手电、静步慢行并绕行避让，弹道与手雷落点均避开未惊动女巫；支持智能/积极贴脸霰弹枪秒杀（玩家潜行时不打扰，支持 `!crown` 手动指派）。
- **走路捡物资与自动触发机关**（`scavenge` / `autotrigger`）：真实步行到物资旁伸手拾取（无隔空吸物、终点安全室内绝不走出门捡物、尊重玩家丢弃保护期），支持医疗包/电击器/升级包、药/针、投掷物、主武器装激光与领取队友放下的特殊弹药；自动走去触发官图与三方图机关（默认有真人时不擅自开救援，支持 `!trigger` 手动指派、防双按与定时按钮读条校验）并联动 `l4d2_item_hint` 标出机关位置。
- **物理关门、避痰避火、安全拉人与尸潮战术**（`saferoom` / `hazard` / `safe_revive` / `horde_tactics`）：终点安全室全员进门及过普通门/守房时亲自走近关门（绝不隔空关门、不夹队友、受伤即停）；基于 DHooks 导航网格标阻绕开 Spitter 酸液与火焰，踩中掉血立即 BFS/射线快速撤离；基于 Actions 扩展在 Tank/狂暴 Witch/酸液/火焰/特感/密集尸潮下暂缓硬拉队友；尸潮期间贴随人类当前房间/墙角或队形防守不擅自离队，仅在尸潮或队友被围时预判丢雷（起手与脱手前双重防队友挡线），且在 Tank 出现前自动保留燃烧瓶专用于烧 Tank。

→ [查看前置依赖、命令与全部 93 项 ConVar](使用说明.md#1-生还者-bot-ai-套件l4d2_bot_ai_suite)

### 2. `l4d2_item_hint` — 物品 / 特感 / 位置标记（基于 HarryPotter `5.8` 改造）

在保留原版 `!mark` / `!ping`、`Look` 语音与按键组合（默认 `Shift + Use`）标记物品、位置、生还者、特感与 Witch 的基础上，新增对 Bot 生态的完整支持：

- **放开生还者 Bot 标记权限**：允许存活的 Survivor Bot 触发 `smartlook` 标记（原版仅真人可用）。
- **Bot 提示语言自适应**：Bot 触发标记时自动选用同队真人玩家的语言渲染提示文本，避免回退乱码或默认英文。
- **开放外部原生接口（Native API）**：注册 `l4d2_item_hint` 插件库，新增导出 `L4D2_ItemHint_MarkInfected`（自动校验状态与去重防刷屏）、`L4D2_ItemHint_IsInfectedMarked`、`L4D2_ItemHint_MarkSpot`（支持世界坐标直接落点标记），供 `l4d2_bot_ai_suite` 实现真实视野自动标特感/Tank/Witch 与标出已触发机关。

→ [查看安装依赖、触发方式与新增接口详情](使用说明.md#2-物品与特感标记l4d2_item_hint)

### 3. `l4d2_vote_change` — 综合投票与人数管理（基于 HarryPotter `1.9h` 改造）

- **合并 `l4d_slot_vote` 人数与旁观管理**：内置 `!slots` / `!maxslots`、`!nospec` / `!kickspec` 及主菜单「踢掉所有旁观者」，支持人数上下限配置、修改后锁定 `sv_maxplayers` 防重置、管理员免投票直改人数/直踢旁观，以及可选屏蔽普通玩家发起人数/踢旁观投票。
- **精简命令与大幅扩充投票菜单**：主指令统一为 `!vote` / `!votes`；主菜单新增**选择本战役其他小关**、**重新开始本战役（第 1 关）**、**暂停 / 恢复游戏**（优先联动 `pause.smx`，无插件时自动回退原生 `sv_pausable`）、**允许 / 禁止旁观者参与投票**；顶级菜单新增**游戏模式切换**（战役/写实/生存/对抗/清道夫）、**13 种突变模式**（钢铁侠、最后一人、爆头、绝境求生等）与 **AI 阵型切换**（直连 `l4d2_bot_ai_suite`）。
- **可选联动按需三方图库**：自动检测 [`l4d2_ondemand_maps`](https://github.com/CHN-WolF/l4d2_ondemand_maps)，三方图列表与 `!newmapvote` 模糊搜索支持展示未挂载战役，投票通过后动态挂载并切图。

→ [查看全部命令与 ConVar 参数](使用说明.md#3-投票与人数管理l4d2_vote_change)

### 4. `sm_l4d_mapchanger` — 终局投票与自动换图（基于 HarryPotter `2.2h` 改造）

- **可选联动按需三方图库**：自动接入 [`l4d2_ondemand_maps`](https://github.com/CHN-WolF/l4d2_ondemand_maps)，`!mapvote` 模糊搜索与终局自动投票菜单均列出未挂载三方图，切图时调用 `OnDemand_ChangeLevel` 瞬时挂载并切图。
- **空服回官图自动卸载**：三方图空服自动切回首张可用官图时同步触发冷图卸载，释放服务端资源。
- **内置完整多语言短语**：随包提供必需的 `translations/**/basevotes.phrases.txt`（含简/繁中），移除 `basevotes.smx` 后换图提示依然正常显示。

→ [查看全部命令与 ConVar 参数](使用说明.md#4-自动换图与终局投票sm_l4d_mapchanger)

### 5. `cfg/l4d2_custom_cvars.cfg` — 配套原生服务器参数

收录 18 项常用原生 `sm_cvar` 调优（喷漆冷却、对抗不限换队、每图 100% 刷 CS 武器、Hunter 飞扑打断修复，以及与 `l4d2_bot_ai_suite` 匹配的 Bot 近战/升级包/防传送/同平台防守/平滑转向参数）。→ [查看参数明细](使用说明.md#5-配套原生服务器参数)

---

## 目录结构

```text
L4D2-Plugins/
├── l4d2_bot_ai_suite/addons/sourcemod/   # 自研 10 合 1 生还者 Bot 拟人 AI 套件
├── l4d2_item_hint/addons/sourcemod/      # 改造版物品/特感/位置标记（支持 Bot 与 Native API）
├── l4d2_vote_change/addons/sourcemod/    # 改造版综合投票、模式/阵型切换与人数/旁观管理
├── sm_l4d_mapchanger/addons/sourcemod/   # 改造版终局投票与自动换图
├── cfg/l4d2_custom_cvars.cfg             # 配套原生服务器 CVar 调优配置
└── docs/                                 # 中英文文档（README / 使用说明）
```

> 详细的前置扩展清单、安装部署步骤、全部局内/控制台命令及完整 ConVar 参数说明，请直接跳转阅读 **[docs/使用说明.md](使用说明.md)**（English: **[docs/USER_GUIDE.md](USER_GUIDE.md)**）。
