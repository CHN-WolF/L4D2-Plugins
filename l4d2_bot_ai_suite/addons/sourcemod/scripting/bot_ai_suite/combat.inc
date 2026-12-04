// ====================================================================================================
// Module 8 & 9: Human-Like Smooth 360 Combat, Teammate Cover, Unlimited Reserve Ammo & Keep Primary
// ====================================================================================================

ConVar g_hCbtEnable;
ConVar g_hCbtTurnSpeed;
ConVar g_hCbtUrgentSpeed;
ConVar g_hCbtReactDelay;
ConVar g_hCbtCIRange;
ConVar g_hCbtSIRange;
ConVar g_hCbtCoverRange;
ConVar g_hCbtVipCoverRadius;
ConVar g_hCbtReloadCoverRadius;
ConVar g_hCbtStaggerReload;
ConVar g_hCbtRiotFlank;
ConVar g_hCbtHumanFov;
ConVar g_hCbtHearRange;
ConVar g_hCbtPinRange;
ConVar g_hCbtShoveDist;
ConVar g_hCbtBoomerSafe;
ConVar g_hCbtDeadstop;
ConVar g_hCbtAimSway;
ConVar g_hCbtUnlimitedAmmo;
ConVar g_hCbtKeepPrimary;
ConVar g_hCbtM60NoDrop;
ConVar g_hCbtTankKite;
ConVar g_hCbtTankSafeDist;

// Valve standard max reserve ammo ConVars (cached)
ConVar g_hAmmoRifle;
ConVar g_hAmmoSMG;
ConVar g_hAmmoShotgun;
ConVar g_hAmmoAutoShot;
ConVar g_hAmmoHunting;
ConVar g_hAmmoSniper;
ConVar g_hAmmoGL;

bool  g_bCbtEnable = true;
float g_fCbtTurnSpeed = 480.0;
float g_fCbtUrgentSpeed = 760.0;
float g_fCbtReactDelay = 0.13;
float g_fCbtCIRange = 650.0;
float g_fCbtSIRange = 1000.0;
float g_fCbtCoverRange = 650.0;
float g_fCbtVipCoverRadius = 360.0;
float g_fCbtReloadCoverRadius = 280.0;
bool  g_bCbtStaggerReload = true;
bool  g_bCbtRiotFlank = true;
float g_fCbtHumanFov = 95.0;
float g_fCbtHearRange = 230.0;
float g_fCbtPinRange = 1200.0;
float g_fCbtShoveDist = 88.0;
float g_fCbtBoomerSafe = 175.0;
int   g_iCbtDeadstop = 65;
float g_fCbtAimSway = 1.1;
bool  g_bCbtUnlimitedAmmo = true;
bool  g_bCbtKeepPrimary = true;
bool  g_bCbtM60NoDrop = true;
bool  g_bCbtExternalM60Patch = false;
bool  g_bCbtTankKite = true;
float g_fCbtTankSafeDist = 460.0;

int   g_iCbtTargetRef[MAXPLAYERS + 1];
float g_fCbtTargetAimPos[MAXPLAYERS + 1][3];
float g_fCbtAcquireTime[MAXPLAYERS + 1];
float g_fCbtNextLiveLos[MAXPLAYERS + 1];
bool  g_bCbtTargetUrgent[MAXPLAYERS + 1];
bool  g_bCbtLeapRollDone[MAXPLAYERS + 1];
bool  g_bCbtLeapWillDeadstop[MAXPLAYERS + 1];
int   g_iCbtHoldBoomerRef[MAXPLAYERS + 1];
float g_fCbtSmoothAng[MAXPLAYERS + 1][3];
bool  g_bCbtSmoothInit[MAXPLAYERS + 1];
float g_fCbtNextShove[MAXPLAYERS + 1];
float g_fCbtReleaseAtkUntil[MAXPLAYERS + 1];
float g_fCbtLastDmgTime[MAXPLAYERS + 1];
int   g_iCbtLastAtkRef[MAXPLAYERS + 1];
float g_fCbtRiotShovedUntil[MAXPLAYERS + 1];
int   g_iCbtRiotFlankSide[MAXPLAYERS + 1];
float g_fCbtNextRiotSideCheck[MAXPLAYERS + 1];
int   g_iCbtTankKiteSide[MAXPLAYERS + 1];
float g_fCbtTankKiteFlipAt[MAXPLAYERS + 1];
float g_fCbtNextKiteUpdate[MAXPLAYERS + 1];
float g_fCbtKiteMoveDir[MAXPLAYERS + 1][2];
bool  g_bCbtKiteActive[MAXPLAYERS + 1];
bool  g_bCbtM60LastShotPending[MAXPLAYERS + 1];
int   g_iCbtM60LastShotRef[MAXPLAYERS + 1];
float g_fCbtM60SwapCD[MAXPLAYERS + 1];

Handle g_hCbtScanTimer = null;

void Combat_Init()
{
	g_hCbtEnable        = CreateConVar("l4d2_bot_ai_combat_enable", "1", "[拟人战斗] 0=关闭, 1=开启拟人平滑瞄准、360度清怪与队友掩护", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hCbtTurnSpeed     = CreateConVar("l4d2_bot_ai_combat_turn_speed", "480.0", "[拟人战斗] 常规拟人转枪速度(度/秒，越小越慢越像真人，建议380~580)", FCVAR_NOTIFY, true, 180.0, true, 1200.0);
	g_hCbtUrgentSpeed   = CreateConVar("l4d2_bot_ai_combat_urgent_turn_speed", "760.0", "[拟人战斗] 救被控队友/贴脸紧急反击转枪速度(度/秒)", FCVAR_NOTIFY, true, 300.0, true, 1600.0);
	g_hCbtReactDelay    = CreateConVar("l4d2_bot_ai_combat_reaction_delay", "0.13", "[拟人战斗] 发现侧后方新目标时的拟人反应时间(秒)", FCVAR_NOTIFY, true, 0.0, true, 0.5);
	g_hCbtCIRange       = CreateConVar("l4d2_bot_ai_combat_ci_range", "650.0", "[拟人战斗] 真实视野内主动清普通僵尸距离", FCVAR_NOTIFY, true, 150.0, true, 1500.0);
	g_hCbtSIRange       = CreateConVar("l4d2_bot_ai_combat_si_range", "1000.0", "[拟人战斗] 真实视野内优先击杀特感的最大距离", FCVAR_NOTIFY, true, 250.0, true, 2200.0);
	g_hCbtCoverRange       = CreateConVar("l4d2_bot_ai_combat_cover_range", "650.0", "[拟人战斗] 帮队友清背后小怪/掩护打包放弹药换弹的最大射击距离", FCVAR_NOTIFY, true, 150.0, true, 1200.0);
	g_hCbtVipCoverRadius   = CreateConVar("l4d2_bot_ai_combat_vip_cover_radius", "360.0", "[拟人战斗] 队友打包/放特殊弹药/拉人/电击器/倒油桶时，周围此半径内有怪立刻提前火力拦截", FCVAR_NOTIFY, true, 150.0, true, 650.0);
	g_hCbtReloadCoverRadius= CreateConVar("l4d2_bot_ai_combat_reload_cover_radius", "280.0", "[拟人战斗] 队友换弹时，周围此半径内有怪优先提供火力掩护", FCVAR_NOTIFY, true, 120.0, true, 550.0);
	g_hCbtStaggerReload    = CreateConVar("l4d2_bot_ai_combat_stagger_reload", "1", "[拟人战斗] 0=关闭, 1=开启电脑轮流错峰换弹(已有队友换弹/打包时有余弹的电脑暂缓换弹继续火力掩护)", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hCbtRiotFlank        = CreateConVar("l4d2_bot_ai_combat_riot_flank", "1", "[拟人战斗] 0=关闭, 1=遇到正面防弹的防暴兵时先推开并绕到其背后击杀", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hCbtHumanFov         = CreateConVar("l4d2_bot_ai_combat_human_fov", "95.0", "[拟人视觉] 单侧视觉半角(度，95=前向190度真实人眼视野，不透视不背眼锁远怪)", FCVAR_NOTIFY, true, 55.0, true, 180.0);
	g_hCbtHearRange     = CreateConVar("l4d2_bot_ai_combat_hear_range", "230.0", "[拟人视觉] 身后盲区听到脚步声/近身威胁的感知半径(仍需无墙遮挡才打)", FCVAR_NOTIFY, true, 90.0, true, 500.0);
	g_hCbtPinRange      = CreateConVar("l4d2_bot_ai_combat_pin_range", "1200.0", "[拟人战斗] 解救被特感控制队友的最大距离", FCVAR_NOTIFY, true, 300.0, true, 2500.0);
	g_hCbtShoveDist     = CreateConVar("l4d2_bot_ai_combat_shove_dist", "88.0", "[拟人战斗] 小怪贴脸小于该距离时优先右键推开", FCVAR_NOTIFY, true, 50.0, true, 140.0);
	g_hCbtBoomerSafe    = CreateConVar("l4d2_bot_ai_combat_boomer_safe_dist", "175.0", "[拟人战斗] Boomer距生还者小于该值时只推不射爆", FCVAR_NOTIFY, true, 80.0, true, 350.0);
	g_hCbtDeadstop      = CreateConVar("l4d2_bot_ai_combat_deadstop_chance", "65", "[拟人战斗] 空中推开飞扑Hunter/Jockey的拟人成功率(0~100)", FCVAR_NOTIFY, true, 0.0, true, 100.0);
	g_hCbtAimSway       = CreateConVar("l4d2_bot_ai_combat_aim_sway", "1.1", "[拟人战斗] 拟人轻微手持准星晃动幅度(度，0=无晃动)", FCVAR_NOTIFY, true, 0.0, true, 4.0);
	g_hCbtUnlimitedAmmo = CreateConVar("l4d2_bot_ai_unlimited_ammo", "1", "[武器增强] 0=关闭, 1=电脑主武器无限备弹(替代l4d2_sb_fix)", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hCbtKeepPrimary   = CreateConVar("l4d2_bot_ai_keep_primary", "1", "[武器增强] 0=关闭, 1=电脑主武器有子弹时不乱切手枪(不限制近战与补给)", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hCbtM60NoDrop     = CreateConVar("l4d2_bot_ai_m60_no_drop", "1", "[武器增强] 0=关闭, 1=电脑持有M60打完150发不丢枪，空弹自动切副武器并在遇到子弹堆时补满150发", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hCbtTankKite      = CreateConVar("l4d2_bot_ai_combat_tank_kite", "1", "[Tank对抗] 0=关闭, 1=遇到Tank保持安全距离、边打边退并绕障迂回风筝", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hCbtTankSafeDist  = CreateConVar("l4d2_bot_ai_combat_tank_safe_dist", "460.0", "[Tank对抗] 与Tank保持的最小安全距离(低于此距离主动边打边退/迂回)", FCVAR_NOTIFY, true, 250.0, true, 800.0);

	g_hCbtEnable.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtTurnSpeed.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtUrgentSpeed.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtReactDelay.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtCIRange.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtSIRange.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtCoverRange.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtVipCoverRadius.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtReloadCoverRadius.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtStaggerReload.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtRiotFlank.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtHumanFov.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtHearRange.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtPinRange.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtShoveDist.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtBoomerSafe.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtDeadstop.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtAimSway.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtUnlimitedAmmo.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtKeepPrimary.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtM60NoDrop.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtTankKite.AddChangeHook(Combat_OnCvarChanged);
	g_hCbtTankSafeDist.AddChangeHook(Combat_OnCvarChanged);

	g_hAmmoRifle    = FindConVar("ammo_assaultrifle_max");
	g_hAmmoSMG      = FindConVar("ammo_smg_max");
	g_hAmmoShotgun  = FindConVar("ammo_shotgun_max");
	g_hAmmoAutoShot = FindConVar("ammo_autoshotgun_max");
	g_hAmmoHunting  = FindConVar("ammo_huntingrifle_max");
	g_hAmmoSniper   = FindConVar("ammo_sniperrifle_max");
	g_hAmmoGL       = FindConVar("ammo_grenadelauncher_max");

	Combat_RefreshExternalPatches();
	HookEvent("weapon_reload", Combat_Event_WeaponReload, EventHookMode_Post);
}

void Combat_RefreshExternalPatches()
{
	g_bCbtExternalM60Patch = (FindConVar("l4d2_M60_nodrop_ammopile_patch") != null);
}

bool Combat_IsUnlimitedAmmoEnabled()
{
	return g_bCbtUnlimitedAmmo;
}

void Combat_OnCvarChanged(ConVar convar, const char[] oldValue, const char[] newValue)
{
	Combat_RefreshCvars();
	if (!g_bCbtEnable)
	{
		Combat_ResetAll();
	}
}

void Combat_RefreshCvars()
{
	g_bCbtEnable        = g_hCbtEnable.BoolValue;
	g_fCbtTurnSpeed     = g_hCbtTurnSpeed.FloatValue;
	g_fCbtUrgentSpeed   = g_hCbtUrgentSpeed.FloatValue;
	g_fCbtReactDelay    = g_hCbtReactDelay.FloatValue;
	g_fCbtCIRange       = g_hCbtCIRange.FloatValue;
	g_fCbtSIRange       = g_hCbtSIRange.FloatValue;
	g_fCbtCoverRange       = g_hCbtCoverRange.FloatValue;
	g_fCbtVipCoverRadius   = g_hCbtVipCoverRadius.FloatValue;
	g_fCbtReloadCoverRadius= g_hCbtReloadCoverRadius.FloatValue;
	g_bCbtStaggerReload    = g_hCbtStaggerReload.BoolValue;
	g_bCbtRiotFlank        = g_hCbtRiotFlank.BoolValue;
	g_fCbtHumanFov         = g_hCbtHumanFov.FloatValue;
	g_fCbtHearRange     = g_hCbtHearRange.FloatValue;
	g_fCbtPinRange      = g_hCbtPinRange.FloatValue;
	g_fCbtShoveDist     = g_hCbtShoveDist.FloatValue;
	g_fCbtBoomerSafe    = g_hCbtBoomerSafe.FloatValue;
	g_iCbtDeadstop      = g_hCbtDeadstop.IntValue;
	g_fCbtAimSway       = g_hCbtAimSway.FloatValue;
	g_bCbtUnlimitedAmmo = g_hCbtUnlimitedAmmo.BoolValue;
	g_bCbtKeepPrimary   = g_hCbtKeepPrimary.BoolValue;
	g_bCbtM60NoDrop     = g_hCbtM60NoDrop.BoolValue;
	g_bCbtTankKite      = g_hCbtTankKite.BoolValue;
	g_fCbtTankSafeDist  = g_hCbtTankSafeDist.FloatValue;
	Combat_RefreshExternalPatches();
}

void Combat_StartTimer()
{
	delete g_hCbtScanTimer;
	g_hCbtScanTimer = CreateTimer(0.10, Combat_Timer_SelectTargets, _, TIMER_REPEAT | TIMER_FLAG_NO_MAPCHANGE);
}

void Combat_StopTimer()
{
	delete g_hCbtScanTimer;
}

void Combat_ResetAll()
{
	for (int i = 1; i <= MaxClients; i++)
	{
		Combat_ClearBot(i);
	}
}

void Combat_ClearBot(int bot)
{
	if (bot <= 0 || bot > MaxClients) return;
	g_iCbtTargetRef[bot]       = INVALID_ENT_REFERENCE;
	g_iCombatTargetKind[bot]   = TGT_NONE;
	g_fCbtAcquireTime[bot]     = 0.0;
	g_fCbtNextLiveLos[bot]     = 0.0;
	g_bCbtTargetUrgent[bot]    = false;
	g_bCbtLeapRollDone[bot]    = false;
	g_bCbtLeapWillDeadstop[bot]= false;
	g_iCbtHoldBoomerRef[bot]   = INVALID_ENT_REFERENCE;
	g_bCbtSmoothInit[bot]      = false;
	g_fCbtNextShove[bot]       = 0.0;
	g_fCbtReleaseAtkUntil[bot] = 0.0;
	g_fCbtLastDmgTime[bot]     = 0.0;
	g_iCbtLastAtkRef[bot]      = INVALID_ENT_REFERENCE;
	g_fBotReloadClaimUntil[bot]= 0.0;
	g_bCombatFlankingRiot[bot] = false;
	g_bCombatKitingTank[bot]   = false;
	g_fCbtRiotShovedUntil[bot] = 0.0;
	g_iCbtRiotFlankSide[bot]   = (bot % 2 == 0) ? 1 : -1;
	g_fCbtNextRiotSideCheck[bot]= 0.0;
	g_iCbtTankKiteSide[bot]    = (bot % 2 == 0) ? 1 : -1;
	g_fCbtTankKiteFlipAt[bot]  = 0.0;
	g_fCbtNextKiteUpdate[bot]  = 0.0;
	g_bCbtKiteActive[bot]        = false;
	g_fCbtKiteMoveDir[bot][0]    = 0.0;
	g_fCbtKiteMoveDir[bot][1]    = 0.0;
	g_bCbtM60LastShotPending[bot]= false;
	g_iCbtM60LastShotRef[bot]    = INVALID_ENT_REFERENCE;
	g_fCbtM60SwapCD[bot]         = 0.0;
}

void Combat_OnTakeDamagePost(int victim, int attacker, float damage)
{
	if (damage <= 0.0 || !BotAI_IsAliveBot(victim)) return;

	g_fCbtLastDmgTime[victim] = GetGameTime();
	if (attacker > 0 && IsValidEntity(attacker))
	{
		g_iCbtLastAtkRef[victim] = EntIndexToEntRef(attacker);
	}
}

// ---- Unlimited Reserve Ammo (Replaces sb_fix_bot_unlimited_ammo) ----
void Combat_Event_WeaponReload(Event event, const char[] name, bool dontBroadcast)
{
	if (!g_bCbtUnlimitedAmmo) return;

	int client = GetClientOfUserId(event.GetInt("userid"));
	if (!BotAI_IsAliveBot(client)) return;

	int primary = GetPlayerWeaponSlot(client, 0);
	if (primary <= MaxClients || !IsValidEntity(primary)) return;

	char cls[48];
	GetEntityClassname(primary, cls, sizeof(cls));
	if (strcmp(cls, "weapon_rifle_m60") == 0) return;

	int maxReserve = 0;
	if (strncmp(cls, "weapon_rifle", 12) == 0)
		maxReserve = (g_hAmmoRifle != null) ? g_hAmmoRifle.IntValue : 360;
	else if (strncmp(cls, "weapon_smg", 10) == 0)
		maxReserve = (g_hAmmoSMG != null) ? g_hAmmoSMG.IntValue : 650;
	else if (strcmp(cls, "weapon_pumpshotgun") == 0 || strcmp(cls, "weapon_shotgun_chrome") == 0)
		maxReserve = (g_hAmmoShotgun != null) ? g_hAmmoShotgun.IntValue : 72;
	else if (strcmp(cls, "weapon_autoshotgun") == 0 || strcmp(cls, "weapon_shotgun_spas") == 0)
		maxReserve = (g_hAmmoAutoShot != null) ? g_hAmmoAutoShot.IntValue : 90;
	else if (strcmp(cls, "weapon_hunting_rifle") == 0)
		maxReserve = (g_hAmmoHunting != null) ? g_hAmmoHunting.IntValue : 150;
	else if (strncmp(cls, "weapon_sniper", 13) == 0)
		maxReserve = (g_hAmmoSniper != null) ? g_hAmmoSniper.IntValue : 180;
	else if (strcmp(cls, "weapon_grenade_launcher") == 0)
		maxReserve = (g_hAmmoGL != null) ? g_hAmmoGL.IntValue : 30;

	if (maxReserve > 0 && L4D_GetReserveAmmo(client, primary) < maxReserve)
	{
		L4D_SetReserveAmmo(client, primary, maxReserve);
	}
}

// ---- M60 No-Drop (150-Round Vanilla Preserve + Empty Auto-Switch to Secondary) ----
void Combat_SwitchBotToSecondary(int client)
{
	if (!BotAI_IsAliveBot(client) || L4D_IsPlayerIncapacitated(client)) return;

	float now = GetGameTime();
	if (now < g_fCbtM60SwapCD[client]) return;

	int sec = GetPlayerWeaponSlot(client, 1);
	if (sec <= MaxClients || !IsValidEntity(sec)) return;
	if (GetEntPropEnt(client, Prop_Send, "m_hActiveWeapon") == sec) return;

	char secCls[48];
	if (GetEntityClassname(sec, secCls, sizeof(secCls)) && secCls[0] != '\0')
	{
		g_fCbtM60SwapCD[client] = now + 0.35;
		FakeClientCommand(client, "use %s", secCls);
	}
}

void Combat_FinalizeM60LastShot(int client, bool fromFireEvent)
{
	if (client <= 0 || client > MaxClients || !g_bCbtM60LastShotPending[client]) return;

	int wpn = EntRefToEntIndex(g_iCbtM60LastShotRef[client]);
	g_bCbtM60LastShotPending[client] = false;
	g_iCbtM60LastShotRef[client]     = INVALID_ENT_REFERENCE;

	if (wpn == INVALID_ENT_REFERENCE || !IsValidEntity(wpn) || !HasEntProp(wpn, Prop_Send, "m_iClip1"))
	{
		return;
	}

	int clip = GetEntProp(wpn, Prop_Send, "m_iClip1");
	if (clip == 1)
	{
		// Real 150th round just fired (2 -> 1 bypassed CRifle_M60::PrimaryAttack auto-drop & SUB_Remove):
		// finalize clip cleanly to 0, keep reserve 0, and switch bot to secondary until next ammo pile!
		SetEntProp(wpn, Prop_Send, "m_iClip1", 0);
		if (BotAI_IsAliveBot(client))
		{
			L4D_SetReserveAmmo(client, wpn, 0);
			Combat_SwitchBotToSecondary(client);
		}
	}
	else if (!fromFireEvent && clip == 2)
	{
		// Shot did not fire this tick (stumbled/interrupted) -> restore original 1 round without creating phantom ammo!
		SetEntProp(wpn, Prop_Send, "m_iClip1", 1);
	}
}

void Combat_Frame_FinalizeM60LastShot(int userid)
{
	int client = GetClientOfUserId(userid);
	if (client > 0)
	{
		Combat_FinalizeM60LastShot(client, false);
	}
}

void Combat_OnBotWeaponFire(int client)
{
	if (!g_bCbtM60NoDrop || !BotAI_IsAliveBot(client)) return;

	if (g_bCbtM60LastShotPending[client])
	{
		Combat_FinalizeM60LastShot(client, true);
		return;
	}

	// When an external M60 patch (e.g. l4d2_M60_nodrop_ammopile_patch) prevents dropping at 0,
	// immediately switch bot to secondary once the 150th round empties the clip.
	int primary = GetPlayerWeaponSlot(client, 0);
	if (primary > MaxClients && IsValidEntity(primary) && GetEntPropEnt(client, Prop_Send, "m_hActiveWeapon") == primary)
	{
		char cls[40];
		GetEntityClassname(primary, cls, sizeof(cls));
		if (strcmp(cls, "weapon_rifle_m60") == 0)
		{
			int clip = HasEntProp(primary, Prop_Send, "m_iClip1") ? GetEntProp(primary, Prop_Send, "m_iClip1") : 0;
			if (clip <= 0)
			{
				L4D_SetReserveAmmo(client, primary, 0);
				Combat_SwitchBotToSecondary(client);
			}
		}
	}
}

bool Combat_GuardBotM60(int client, int &buttons)
{
	if (!g_bCbtM60NoDrop || !BotAI_IsAliveBot(client) || L4D_IsPlayerIncapacitated(client))
		return false;

	int primary = GetPlayerWeaponSlot(client, 0);
	if (primary <= MaxClients || !IsValidEntity(primary)) return false;
	if (GetEntPropEnt(client, Prop_Send, "m_hActiveWeapon") != primary) return false;

	char cls[40];
	GetEntityClassname(primary, cls, sizeof(cls));
	if (strcmp(cls, "weapon_rifle_m60") != 0) return false;

	int clip = HasEntProp(primary, Prop_Send, "m_iClip1") ? GetEntProp(primary, Prop_Send, "m_iClip1") : 0;
	if (clip <= 0)
	{
		Combat_SwitchBotToSecondary(client);
		if ((buttons & (IN_ATTACK | IN_RELOAD)) != 0)
		{
			buttons &= ~(IN_ATTACK | IN_RELOAD);
			return true;
		}
		return false;
	}

	// Standalone zero-gamedata no-drop guard when no external M60 patch plugin is loaded:
	// Temporarily bump 1 -> 2 right before the 150th shot fires so CRifle_M60::PrimaryAttack decrements 2 -> 1 != 0
	// (bypassing Weapon_Drop + SUB_Remove), then Combat_OnBotWeaponFire/RequestFrame finalizes clip to 0!
	if (!g_bCbtExternalM60Patch && clip == 1 && (buttons & IN_ATTACK) != 0 && !g_bCbtM60LastShotPending[client])
	{
		float now = GetGameTime();
		float nextPrimary = HasEntProp(primary, Prop_Send, "m_flNextPrimaryAttack") ? GetEntPropFloat(primary, Prop_Send, "m_flNextPrimaryAttack") : 0.0;
		float nextAtk     = HasEntProp(client, Prop_Send, "m_flNextAttack") ? GetEntPropFloat(client, Prop_Send, "m_flNextAttack") : 0.0;
		if (now >= nextPrimary && now >= nextAtk)
		{
			SetEntProp(primary, Prop_Send, "m_iClip1", 2);
			g_bCbtM60LastShotPending[client] = true;
			g_iCbtM60LastShotRef[client]     = EntIndexToEntRef(primary);
			RequestFrame(Combat_Frame_FinalizeM60LastShot, GetClientUserId(client));
		}
	}

	return false;
}

// ---- Keep Primary Weapon (Replaces sb_fix_dont_switch_secondary) & Empty-M60 Guard ----
Action Combat_OnWeaponCanSwitchTo(int client, int weapon)
{
	if (!BotAI_IsAliveBot(client) || L4D_IsPlayerIncapacitated(client))
		return Plugin_Continue;

	if (weapon <= MaxClients || !IsValidEntity(weapon)) return Plugin_Continue;

	// Never let native AI pull out an empty (0-round) M60 while bot has a usable secondary weapon
	if (g_bCbtM60NoDrop && weapon == GetPlayerWeaponSlot(client, 0))
	{
		char pCls[48];
		GetEntityClassname(weapon, pCls, sizeof(pCls));
		if (strcmp(pCls, "weapon_rifle_m60") == 0)
		{
			int clip = HasEntProp(weapon, Prop_Send, "m_iClip1") ? GetEntProp(weapon, Prop_Send, "m_iClip1") : 0;
			int sec  = GetPlayerWeaponSlot(client, 1);
			if (clip <= 0 && sec > MaxClients && IsValidEntity(sec))
			{
				return Plugin_Handled;
			}
		}
		return Plugin_Continue;
	}

	if (!g_bCbtKeepPrimary) return Plugin_Continue;
	if (weapon != GetPlayerWeaponSlot(client, 1)) return Plugin_Continue;

	char cls[48];
	GetEntityClassname(weapon, cls, sizeof(cls));
	if (strcmp(cls, "weapon_pistol") != 0 && strcmp(cls, "weapon_pistol_magnum") != 0)
	{
		return Plugin_Continue; // Allow melee & chainsaw freely!
	}

	int primary = GetPlayerWeaponSlot(client, 0);
	if (primary <= MaxClients || !IsValidEntity(primary)) return Plugin_Continue;

	// Only block switching away from an already-held primary that still has ammo
	if (GetEntPropEnt(client, Prop_Send, "m_hActiveWeapon") != primary)
	{
		return Plugin_Continue;
	}

	// Allow grenade launcher bots to switch to pistol/magnum freely for close-quarters self-defense!
	char pCls[48];
	GetEntityClassname(primary, pCls, sizeof(pCls));
	if (strcmp(pCls, "weapon_grenade_launcher") == 0)
	{
		return Plugin_Continue;
	}

	int clip = HasEntProp(primary, Prop_Send, "m_iClip1") ? GetEntProp(primary, Prop_Send, "m_iClip1") : 0;
	if (strcmp(pCls, "weapon_rifle_m60") == 0)
	{
		return (clip > 0) ? Plugin_Handled : Plugin_Continue;
	}

	int reserve = L4D_GetReserveAmmo(client, primary);
	if (clip > 0 || reserve > 0)
	{
		return Plugin_Handled;
	}

	return Plugin_Continue;
}

// ---- Smooth Combat Helpers ----
bool Combat_IsCapableBot(int bot)
{
	if (!BotAI_IsAliveBot(bot)) return false;
	if (L4D_IsPlayerPinned(bot) || L4D_IsPlayerHangingFromLedge(bot)) return false;
	if (GetEntityMoveType(bot) == MOVETYPE_LADDER) return false;
	if (GetEntPropEnt(bot, Prop_Send, "m_reviveTarget") > 0 || GetEntProp(bot, Prop_Send, "m_iCurrentUseAction") != 0) return false;
	if (g_bTriggerActive[bot] || g_bHordeThrowing[bot]) return false;
	return true;
}

bool Combat_IsTeammateBlockingFireRay(int bot, const float eyePos[3], const float aimAngles[3], float dist, int targetEnt)
{
	float fwd[3], endPos[3];
	GetAngleVectors(aimAngles, fwd, NULL_VECTOR, NULL_VECTOR);
	endPos[0] = eyePos[0] + fwd[0] * dist;
	endPos[1] = eyePos[1] + fwd[1] * dist;
	endPos[2] = eyePos[2] + fwd[2] * dist;

	Handle tr = TR_TraceRayFilterEx(eyePos, endPos, MASK_SHOT, RayType_EndPoint, BotAI_TraceFilter_NoSelf, bot);
	bool blocked = false;
	if (TR_DidHit(tr))
	{
		int hit = TR_GetEntityIndex(tr);
		if (hit != targetEnt && hit > 0 && hit <= MaxClients && IsClientInGame(hit) && GetClientTeam(hit) == TEAM_SURVIVOR)
		{
			blocked = true;
		}
	}
	delete tr;
	return blocked;
}

// Pre-computed per-tick survivor cover cache (avoids repeating expensive weapon/action/HP lookups per zombie!)
int   g_iCbtCoverCount = 0;
int   g_iCbtCoverClients[MAXPLAYERS + 1];
int   g_iCbtCoverTier[MAXPLAYERS + 1];
float g_fCbtCoverRadSqr[MAXPLAYERS + 1];
float g_fCbtCoverPos[MAXPLAYERS + 1][3];

void Combat_BuildTeammateCoverCache()
{
	g_iCbtCoverCount = 0;
	for (int i = 1; i <= MaxClients; i++)
	{
		if (!IsClientInGame(i) || GetClientTeam(i) != TEAM_SURVIVOR || !IsPlayerAlive(i)) continue;

		int tier = 1;
		float rad = 185.0;

		if (BotAI_IsTeammateChannelingVIP(i))
		{
			tier = 7;
			rad  = g_fCbtVipCoverRadius;
		}
		else if (g_bPlayerBiled[i])
		{
			tier = 6;
			rad  = 340.0;
		}
		else if (GetEntityMoveType(i) == MOVETYPE_LADDER || L4D_IsPlayerHangingFromLedge(i) || L4D_IsPlayerIncapacitated(i))
		{
			tier = 5;
			rad  = 280.0;
		}
		else if (BotAI_IsTeammateReloading(i))
		{
			tier = 4;
			rad  = g_fCbtReloadCoverRadius;
		}
		else if (BotAI_IsTeammateUnarmedOrCarrying(i))
		{
			tier = 4;
			rad  = 300.0;
		}
		else if (BotAI_IsTeammateLowHPOrBW(i))
		{
			tier = 3;
			rad  = 260.0;
		}
		else if (!IsFakeClient(i))
		{
			tier = 2;
			rad  = 195.0;
		}

		int idx = g_iCbtCoverCount++;
		g_iCbtCoverClients[idx] = i;
		g_iCbtCoverTier[idx]    = tier;
		g_fCbtCoverRadSqr[idx]  = rad * rad;
		GetClientAbsOrigin(i, g_fCbtCoverPos[idx]);
	}
}

// Fast pure-math lookup against pre-computed 7-tier survivor cover table (zero EntProp calls!)
int Combat_GetTeammateCoverUrgency(int selfBot, const float pos[3], float &outClosestTeammateDist)
{
	int urgency = 0;
	float bestDistSqr = 999999999.0;

	for (int k = 0; k < g_iCbtCoverCount; k++)
	{
		if (g_iCbtCoverClients[k] == selfBot) continue;

		float dSqr = GetVectorDistance(pos, g_fCbtCoverPos[k], true);
		if (dSqr <= g_fCbtCoverRadSqr[k])
		{
			int tier = g_iCbtCoverTier[k];
			if (tier > urgency || (tier == urgency && dSqr < bestDistSqr))
			{
				urgency     = tier;
				bestDistSqr = dSqr;
			}
		}
	}

	outClosestTeammateDist = (urgency > 0) ? SquareRoot(bestDistSqr) : 999999.0;
	return urgency;
}

// Staggered / turn-based reloading: prevents multiple bots from going silent simultaneously!
// Empty clip (clip == 0) ALWAYS reloads immediately; partial-mag tactical reload waits if another nearby teammate is reloading/channeling/biled.
bool Combat_ApplyStaggeredReload(int client, int &buttons)
{
	if (!g_bCbtStaggerReload || (buttons & IN_RELOAD) == 0) return false;
	if (!BotAI_IsAliveBot(client) || L4D_IsPlayerIncapacitated(client) || L4D_IsPlayerPinned(client)) return false;

	int activeWpn;
	bool isMelee, isShotgun, isFullAuto, isExplosive;
	if (!Combat_GetWeaponInfo(client, activeWpn, isMelee, isShotgun, isFullAuto, isExplosive) || isMelee)
	{
		return false;
	}

	// Already reloading -> do not interfere
	if (HasEntProp(activeWpn, Prop_Send, "m_bInReload") && GetEntProp(activeWpn, Prop_Send, "m_bInReload") != 0)
	{
		return false;
	}

	// M60 cannot reload from reserve -> never claim a reload turn for M60
	char rCls[40];
	GetEntityClassname(activeWpn, rCls, sizeof(rCls));
	if (strcmp(rCls, "weapon_rifle_m60") == 0)
	{
		return false;
	}

	int clip = HasEntProp(activeWpn, Prop_Send, "m_iClip1") ? GetEntProp(activeWpn, Prop_Send, "m_iClip1") : 0;
	if (clip <= 0)
	{
		// Empty mag -> always allow reload and claim reload turn so other bots cover us!
		g_fBotReloadClaimUntil[client] = GetGameTime() + 0.45;
		return false;
	}

	float botPos[3], matePos[3];
	GetClientAbsOrigin(client, botPos);

	// Check if any nearby teammate (within 550u) is already reloading, channeling (heal/ammo/revive), or Boomer-biled
	bool someoneVulnerableOrReloading = false;
	for (int j = 1; j <= MaxClients; j++)
	{
		if (j == client || !IsClientInGame(j) || GetClientTeam(j) != TEAM_SURVIVOR || !IsPlayerAlive(j)) continue;
		GetClientAbsOrigin(j, matePos);
		if (GetVectorDistance(botPos, matePos) > 550.0) continue;

		if (BotAI_IsTeammateReloading(j) || BotAI_IsTeammateChannelingVIP(j) || g_bPlayerBiled[j])
		{
			someoneVulnerableOrReloading = true;
			break;
		}
	}

	if (someoneVulnerableOrReloading)
	{
		// Hold reload while we still have ammo in mag -> keep providing covering fire!
		buttons &= ~IN_RELOAD;
		return true;
	}

	// No teammate reloading right now -> claim this reload turn so other bots don't reload on the same tick!
	g_fBotReloadClaimUntil[client] = GetGameTime() + 0.45;
	return false;
}

bool Combat_IsLeapingSI(int si, int zClass)
{
	if (zClass == ZOMBIE_HUNTER)
	{
		if (HasEntProp(si, Prop_Send, "m_isAttemptingToPounce") && GetEntProp(si, Prop_Send, "m_isAttemptingToPounce") != 0) return true;
		if ((GetEntityFlags(si) & FL_ONGROUND) == 0) return true;
	}
	else if (zClass == ZOMBIE_JOCKEY)
	{
		if ((GetEntityFlags(si) & FL_ONGROUND) == 0) return true;
	}
	return false;
}

bool Combat_IsSpottedBySquad(int si)
{
	for (int i = 0; i < g_iSpottedSICount; i++)
	{
		if (g_iSpottedSIList[i] == si) return true;
	}
	return false;
}

bool Combat_GetWeaponInfo(int bot, int &activeWpn, bool &isMelee, bool &isShotgun, bool &isFullAuto, bool &isExplosive)
{
	activeWpn   = GetEntPropEnt(bot, Prop_Send, "m_hActiveWeapon");
	isMelee     = false;
	isShotgun   = false;
	isFullAuto  = false;
	isExplosive = false;

	if (activeWpn <= MaxClients || !IsValidEntity(activeWpn)) return false;

	int slot0 = GetPlayerWeaponSlot(bot, 0);
	int slot1 = GetPlayerWeaponSlot(bot, 1);
	if (activeWpn != slot0 && activeWpn != slot1) return false;

	char cls[48];
	GetEntityClassname(activeWpn, cls, sizeof(cls));

	if (strcmp(cls, "weapon_grenade_launcher") == 0)
	{
		isExplosive = true;
		return true;
	}
	if (strcmp(cls, "weapon_melee") == 0 || strcmp(cls, "weapon_chainsaw") == 0)
	{
		isMelee = true;
		isFullAuto = (strcmp(cls, "weapon_chainsaw") == 0);
		return true;
	}
	if (StrContains(cls, "shotgun", false) != -1)
	{
		isShotgun = true;
		return true;
	}
	if (strcmp(cls, "weapon_rifle") == 0
		|| strcmp(cls, "weapon_rifle_ak47") == 0
		|| strcmp(cls, "weapon_rifle_sg552") == 0
		|| strcmp(cls, "weapon_rifle_m60") == 0
		|| strcmp(cls, "weapon_smg") == 0
		|| strcmp(cls, "weapon_smg_silenced") == 0
		|| strcmp(cls, "weapon_smg_mp5") == 0)
	{
		isFullAuto = true;
	}
	return true;
}

Action Combat_Timer_SelectTargets(Handle timer)
{
	if (!g_bCbtEnable)
	{
		return Plugin_Continue;
	}

	float now = GetGameTime();
	Combat_BuildTeammateCoverCache();

	int ciEnts[128], ciCount = 0;
	bool ciIsRiot[128];
	float ciPos[128][3];
	int ent = -1;
	while ((ent = FindEntityByClassname(ent, "infected")) != -1 && ciCount < 128)
	{
		if (!IsValidEntity(ent)) continue;
		if (GetEntProp(ent, Prop_Data, "m_lifeState") != 0 || GetEntProp(ent, Prop_Data, "m_iHealth") <= 0) continue;
		GetEntPropVector(ent, Prop_Send, "m_vecOrigin", ciPos[ciCount]);
		ciIsRiot[ciCount] = BotAI_IsRiotInfected(ent);
		ciEnts[ciCount++] = ent;
	}

	int rockEnts[8], rockCount = 0;
	float rockPos[8][3];
	ent = -1;
	while ((ent = FindEntityByClassname(ent, "tank_rock")) != -1 && rockCount < 8)
	{
		if (!IsValidEntity(ent)) continue;
		GetEntPropVector(ent, Prop_Send, "m_vecOrigin", rockPos[rockCount]);
		rockEnts[rockCount++] = ent;
	}

	int witchEnts[8], witchCount = 0;
	float witchPos[8][3];
	ent = -1;
	while ((ent = FindEntityByClassname(ent, "witch")) != -1 && witchCount < 8)
	{
		if (!IsValidEntity(ent)) continue;
		if (GetEntPropFloat(ent, Prop_Send, "m_rage") < 0.99) continue;
		if (HasEntProp(ent, Prop_Data, "m_iHealth") && GetEntProp(ent, Prop_Data, "m_iHealth") <= 0) continue;
		GetEntPropVector(ent, Prop_Send, "m_vecOrigin", witchPos[witchCount]);
		witchEnts[witchCount++] = ent;
	}

	// Pre-collect living Special Infected & Tank once per 0.10s tick
	int siEnts[MAXPLAYERS + 1], siClass[MAXPLAYERS + 1], siCount = 0;
	bool siPinning[MAXPLAYERS + 1], siSpotted[MAXPLAYERS + 1], siBoomerNearSurv[MAXPLAYERS + 1];
	float siOrig[MAXPLAYERS + 1][3];
	for (int si = 1; si <= MaxClients; si++)
	{
		if (!IsClientInGame(si) || GetClientTeam(si) != TEAM_INFECTED || !IsPlayerAlive(si)) continue;
		if (GetEntProp(si, Prop_Send, "m_isGhost") != 0) continue;

		int zClass = GetEntProp(si, Prop_Send, "m_zombieClass");
		GetClientAbsOrigin(si, siOrig[siCount]);
		siEnts[siCount]           = si;
		siClass[siCount]          = zClass;
		siPinning[siCount]        = BotAI_IsPinnedAttacker(si);
		siSpotted[siCount]        = Combat_IsSpottedBySquad(si);
		siBoomerNearSurv[siCount] = (zClass == ZOMBIE_BOOMER && BotAI_IsAnySurvivorCloseTo(siOrig[siCount], g_fCbtBoomerSafe));
		siCount++;
	}

	float botPos[3], botEye[3], botAng[3], aimPos[3], approxAim[3];

	for (int bot = 1; bot <= MaxClients; bot++)
	{
		g_iCbtHoldBoomerRef[bot] = INVALID_ENT_REFERENCE;

		if (!Combat_IsCapableBot(bot) || g_bWitchCrowning[bot])
		{
			g_iCombatTargetKind[bot] = TGT_NONE;
			g_iCbtTargetRef[bot]     = INVALID_ENT_REFERENCE;
			g_bCbtSmoothInit[bot]    = false;
			continue;
		}

		GetClientAbsOrigin(bot, botPos);
		GetClientEyePosition(bot, botEye);
		GetClientEyeAngles(bot, botAng);

		// Refresh cached nearest-common distance for this bot (reused by OnPlayerRunCmd fireline & GL safety!)
		float nearestCiSqr = 99999999.0;
		for (int c = 0; c < ciCount; c++)
		{
			float dSqr = GetVectorDistance(botPos, ciPos[c], true);
			if (dSqr < nearestCiSqr) nearestCiSqr = dSqr;
		}
		g_fBotNearestCommonDistSqr[bot] = nearestCiSqr;
		g_fBotNearestCommonTime[bot]    = now;

		int activeWpn;
		bool isMelee, isShotgun, isFullAuto, isExplosive;
		if (!Combat_GetWeaponInfo(bot, activeWpn, isMelee, isShotgun, isFullAuto, isExplosive))
		{
			g_iCombatTargetKind[bot] = TGT_NONE;
			g_iCbtTargetRef[bot]     = INVALID_ENT_REFERENCE;
			continue;
		}

		int bestEnt = -1, bestKind = TGT_NONE;
		bool bestUrgent = false;
		float bestScore = -999999.0, bestAimPos[3];

		int holdBoomerEnt = -1;
		float holdBoomerDist = 999999.0;

		int prevEnt = EntRefToEntIndex(g_iCbtTargetRef[bot]);
		int lastAtkEnt = (now - g_fCbtLastDmgTime[bot] <= 1.5) ? EntRefToEntIndex(g_iCbtLastAtkRef[bot]) : INVALID_ENT_REFERENCE;

		// 1. Special Infected & Tank (STRICT real-vision + natural hearing/teammate callout — ZERO wallhack/ESP!)
		for (int idx = 0; idx < siCount; idx++)
		{
			int si     = siEnts[idx];
			int zClass = siClass[idx];
			float approxDist = GetVectorDistance(botPos, siOrig[idx]);
			if (isMelee && approxDist > 150.0) continue;

			bool isPinning = siPinning[idx];
			float maxDist = isPinning ? g_fCbtPinRange : ((zClass == ZOMBIE_TANK) ? 1100.0 : g_fCbtSIRange);
			if (approxDist > maxDist) continue;

			bool squadSpotted = siSpotted[idx];
			float vipDist = 999999.0;
			int coverUrg = Combat_GetTeammateCoverUrgency(bot, siOrig[idx], vipDist);

			// Early cheap human-perception gate BEFORE expensive 2~4x TraceRay!
			approxAim[0] = siOrig[idx][0];
			approxAim[1] = siOrig[idx][1];
			approxAim[2] = siOrig[idx][2] + 44.0;
			bool perceived = (si == prevEnt
				|| si == lastAtkEnt
				|| isPinning
				|| squadSpotted
				|| coverUrg >= 3
				|| zClass == ZOMBIE_TANK
				|| approxDist <= g_fCbtHearRange
				|| BotAI_IsInHumanFOV(botEye, botAng, approxAim, g_fCbtHumanFov + 8.0));
			if (!perceived) continue;

			// Track Boomer standing inside teammate splash radius so native AI won't pop it on teammates when TGT_NONE!
			if (zClass == ZOMBIE_BOOMER && approxDist > 135.0 && siBoomerNearSurv[idx])
			{
				if (approxDist < holdBoomerDist && BotAI_GetVisibleAimPoint(bot, botEye, si, TGT_SI, aimPos))
				{
					holdBoomerDist = approxDist;
					holdBoomerEnt  = si;
				}
				continue;
			}

			// Strict obstacle check (walls, closed doors, cars, crates, solid props block completely!)
			if (!BotAI_GetVisibleAimPoint(bot, botEye, si, TGT_SI, aimPos)) continue;
			float dist = GetVectorDistance(botPos, aimPos);

			// Final accurate FOV verification if it relied purely on FOV
			if (si != prevEnt && si != lastAtkEnt && !isPinning && !squadSpotted && coverUrg < 3
				&& zClass != ZOMBIE_TANK && dist > g_fCbtHearRange
				&& !BotAI_IsInHumanFOV(botEye, botAng, aimPos, g_fCbtHumanFov))
			{
				continue;
			}

			int kind = TGT_SI;
			bool isUrg = false;
			float score = 0.0;

			if (isPinning)
			{
				kind  = TGT_PIN_SI;
				isUrg = true;
				score = 10000.0 - dist;
			}
			else if ((zClass == ZOMBIE_HUNTER || zClass == ZOMBIE_JOCKEY) && dist <= 135.0 && Combat_IsLeapingSI(si, zClass))
			{
				kind  = TGT_LEAP_SI;
				isUrg = true;
				score = 9200.0 - dist;
			}
			else if (zClass == ZOMBIE_BOOMER)
			{
				if (dist <= 135.0)
				{
					kind  = TGT_BOOMER_SHV;
					isUrg = true;
					score = 8800.0 - dist;
				}
				else
				{
					kind  = TGT_SI;
					score = 4800.0 - dist;
				}
			}
			else if (zClass == ZOMBIE_TANK)
			{
				kind  = TGT_TANK;
				score = 4200.0 - dist;
			}
			else
			{
				kind  = TGT_SI;
				score = 5600.0 - dist;
				if (squadSpotted) score += 900.0;
				if (coverUrg >= 6)
				{
					score += 1800.0; // Protect teammate healing/deploying special ammo/biled from SI!
					isUrg = true;
				}
				else if (coverUrg >= 4)
				{
					score += 1100.0; // Protect reloading/carrying/ladder/downed teammate from SI!
					isUrg = true;
				}
			}

			if (isExplosive && kind != TGT_BOOMER_SHV && kind != TGT_LEAP_SI && (dist < 240.0 || BotAI_IsAnySurvivorCloseTo(aimPos, 220.0)))
				continue;

			if (si == prevEnt) score += 220.0;
			if (score > bestScore)
			{
				bestScore  = score;
				bestEnt    = si;
				bestKind   = kind;
				bestUrgent = isUrg;
				bestAimPos = aimPos;
			}
		}

		if (holdBoomerEnt > 0)
		{
			g_iCbtHoldBoomerRef[bot] = EntIndexToEntRef(holdBoomerEnt);
		}

		// 2. Tank Rocks (detect up to 1250u, react urgently & prioritize shooting incoming rocks!)
		if (!isMelee && !isExplosive && bestScore < 7600.0)
		{
			for (int r = 0; r < rockCount; r++)
			{
				float dist = GetVectorDistance(botPos, rockPos[r]);
				if (dist > 1250.0) continue;
				float score = 7600.0 - dist;
				if (score <= bestScore) continue;
				float rockFov = (dist <= 900.0) ? 130.0 : g_fCbtHumanFov;
				if (!BotAI_IsInHumanFOV(botEye, botAng, rockPos[r], rockFov)) continue;
				if (!BotAI_HasSightLOS(bot, botEye, rockPos[r], rockEnts[r])) continue;

				bestScore  = score;
				bestEnt    = rockEnts[r];
				bestKind   = TGT_ROCK;
				bestUrgent = true;
				bestAimPos = rockPos[r];
			}
		}

		// 3. Enraged Witches (screaming aloud -> audible, but still strictly requires unobstructed LOS!)
		if (bestScore < 5200.0)
		{
			for (int w = 0; w < witchCount; w++)
			{
				float dist = GetVectorDistance(botPos, witchPos[w]);
				if ((isMelee && dist > 140.0) || dist > 1000.0) continue;
				float score = 5200.0 - dist;
				if (score <= bestScore) continue;
				if (!BotAI_GetVisibleAimPoint(bot, botEye, witchEnts[w], TGT_WITCH, aimPos)) continue;
				if (isExplosive && (dist < 240.0 || BotAI_IsAnySurvivorCloseTo(aimPos, 220.0))) continue;

				bestScore  = score;
				bestEnt    = witchEnts[w];
				bestKind   = TGT_WITCH;
				bestUrgent = (dist <= 300.0);
				bestAimPos = aimPos;
			}
		}

		// 4. Common Infected (Human Real Vision + Close Hearing + Active VIP/Teammate Fire Cover + Riot Flank!)
		// Skip entire common scan if we already hold a top-tier Pin/Leap/Boomer-Shove target that no common can ever outscore!
		if (bestScore < 9150.0)
		{
			bool hasExplosiveAmmo = (HasEntProp(activeWpn, Prop_Send, "m_upgradeBitVec") && (GetEntProp(activeWpn, Prop_Send, "m_upgradeBitVec") & L4D2_WEPUPGFLAG_EXPLOSIVE) != 0);
			bool canDamageRiotFront = (isMelee || isExplosive || hasExplosiveAmmo);

			float maxCommonRange = (g_fCbtCoverRange > g_fCbtCIRange) ? g_fCbtCoverRange : g_fCbtCIRange;
			for (int c = 0; c < ciCount; c++)
			{
				int ci = ciEnts[c];
				float dist = GetVectorDistance(botPos, ciPos[c]);
				if ((isMelee && dist > 130.0) || dist > maxCommonRange) continue;

				float mateDist = 999999.0;
				int coverUrg = (dist <= g_fCbtCoverRange) ? Combat_GetTeammateCoverUrgency(bot, ciPos[c], mateDist) : 0;

				bool selfClose = (dist <= g_fCbtShoveDist + 25.0 || ci == lastAtkEnt);
				if (!selfClose && coverUrg == 0 && dist > g_fCbtCIRange) continue;

				// Riot Infected pre-classification (cheap vector math BEFORE expensive LOS trace!)
				bool riotFrontBlocked = false;
				bool riotBackExposed  = false;
				if (g_bCbtRiotFlank && ciIsRiot[c] && !canDamageRiotFront)
				{
					float rFwd[3], rRight[3];
					float frontDot = BotAI_GetRiotFrontDot(ci, botPos, rFwd, rRight);
					if (frontDot >= -0.25)
					{
						if (dist > 280.0 && coverUrg < 4) continue;
						riotFrontBlocked = true;
					}
					else
					{
						riotBackExposed = true;
					}
				}

				int kind = TGT_COMMON;
				bool isUrg = false;
				float score = 3000.0 - dist;

				if (riotFrontBlocked)
				{
					kind = TGT_RIOT_FLANK;
					if (selfClose)
					{
						isUrg = true;
						score = 8350.0 - dist;
					}
					else if (coverUrg >= 6)
					{
						isUrg = true;
						score = 8000.0 - mateDist * 1.4 - dist * 0.2;
					}
					else if (coverUrg >= 4)
					{
						isUrg = (mateDist <= 180.0);
						score = 7700.0 - mateDist * 1.2 - dist * 0.2;
					}
					else
					{
						isUrg = (dist <= 130.0);
						score = 3300.0 - dist;
					}
				}
				else if (selfClose)
				{
					kind  = TGT_CLOSE_CI;
					isUrg = true;
					score = 8400.0 - dist;
				}
				else if (coverUrg == 7)
				{
					kind  = TGT_COVER_CI;
					isUrg = (mateDist <= 220.0);
					score = 8150.0 - mateDist * 1.5 - dist * 0.2;
				}
				else if (coverUrg == 6)
				{
					kind  = TGT_COVER_CI;
					isUrg = (mateDist <= 220.0);
					score = 8050.0 - mateDist * 1.4 - dist * 0.2;
				}
				else if (coverUrg == 5)
				{
					kind  = TGT_COVER_CI;
					isUrg = (mateDist <= 180.0);
					score = 7850.0 - mateDist * 1.3 - dist * 0.2;
				}
				else if (coverUrg == 4)
				{
					kind  = TGT_COVER_CI;
					isUrg = (mateDist <= 180.0);
					score = 7800.0 - mateDist * 1.3 - dist * 0.2;
				}
				else if (coverUrg == 3)
				{
					kind  = TGT_COVER_CI;
					isUrg = (mateDist <= 150.0);
					score = 7500.0 - mateDist * 1.2 - dist * 0.2;
				}
				else if (coverUrg > 0)
				{
					kind  = TGT_COVER_CI;
					isUrg = (mateDist <= 120.0);
					score = (coverUrg == 2 ? 6600.0 : 6200.0) - mateDist - dist * 0.25;
				}

				if (riotBackExposed)
				{
					score += 550.0;
					isUrg = true;
				}
				if (ci == prevEnt) score += 200.0;

				// Score upper-bound pruning BEFORE any FOV or LOS trace!
				if (score <= bestScore) continue;

				// Human perception gate BEFORE expensive 2~4x LOS trace!
				approxAim[0] = ciPos[c][0];
				approxAim[1] = ciPos[c][1];
				approxAim[2] = ciPos[c][2] + 44.0;
				bool perceived = (ci == prevEnt
					|| selfClose
					|| coverUrg > 0
					|| dist <= g_fCbtHearRange
					|| BotAI_IsInHumanFOV(botEye, botAng, approxAim, g_fCbtHumanFov + 6.0));
				if (!perceived) continue;

				// Strict unobstructed visual LOS (never see/lock through walls, doors, trucks, or props!)
				if (!BotAI_GetVisibleAimPoint(bot, botEye, ci, TGT_COMMON, aimPos)) continue;

				if (ci != prevEnt && !selfClose && coverUrg == 0 && dist > g_fCbtHearRange
					&& !BotAI_IsInHumanFOV(botEye, botAng, aimPos, g_fCbtHumanFov))
				{
					continue;
				}

				if (isExplosive && kind != TGT_CLOSE_CI && (dist < 240.0 || BotAI_IsAnySurvivorCloseTo(aimPos, 220.0)))
					continue;

				bestScore  = score;
				bestEnt    = ci;
				bestKind   = kind;
				bestUrgent = isUrg;
				bestAimPos = aimPos;
			}
		}

		if (bestEnt != -1)
		{
			int newRef = EntIndexToEntRef(bestEnt);
			if (newRef != g_iCbtTargetRef[bot] || bestKind != g_iCombatTargetKind[bot])
			{
				if (newRef != g_iCbtTargetRef[bot])
				{
					float dir[3], toAng[3];
					MakeVectorFromPoints(botEye, bestAimPos, dir);
					GetVectorAngles(dir, toAng);
					float yawDiff = FloatAbs(BotAI_NormalizeAngle(toAng[1] - botAng[1]));

					float delay = 0.0;
					if (bestUrgent)
						delay = (yawDiff > 70.0) ? (g_fCbtReactDelay * 0.45) : 0.0;
					else if (yawDiff > 55.0)
						delay = g_fCbtReactDelay;

					if (g_iCombatTargetKind[bot] == TGT_NONE) g_bCbtSmoothInit[bot] = false;

					g_iCbtTargetRef[bot]          = newRef;
					g_fCbtAcquireTime[bot]        = now + delay;
					g_fCbtNextLiveLos[bot]        = 0.0; // Force immediate live LOS verification before first turn!
					g_iCbtRiotFlankSide[bot]      = 0;
					g_fCbtRiotShovedUntil[bot]    = 0.0;
					g_fCbtNextRiotSideCheck[bot]  = 0.0;
				}

				// Reset one-shot deadstop roll whenever entering a new leap encounter
				if (bestKind == TGT_LEAP_SI && (g_iCombatTargetKind[bot] != TGT_LEAP_SI || !g_bCbtLeapRollDone[bot]))
				{
					g_bCbtLeapRollDone[bot]     = true;
					g_bCbtLeapWillDeadstop[bot] = (GetRandomInt(1, 100) <= g_iCbtDeadstop);
				}
				else if (bestKind != TGT_LEAP_SI)
				{
					g_bCbtLeapRollDone[bot]     = false;
					g_bCbtLeapWillDeadstop[bot] = false;
				}
			}

			g_iCombatTargetKind[bot] = bestKind;
			g_bCbtTargetUrgent[bot]  = bestUrgent;
			g_fCbtTargetAimPos[bot]  = bestAimPos;
		}
		else
		{
			g_iCbtTargetRef[bot]        = INVALID_ENT_REFERENCE;
			g_iCombatTargetKind[bot]    = TGT_NONE;
			g_bCbtTargetUrgent[bot]     = false;
			g_bCbtLeapRollDone[bot]     = false;
			g_bCbtLeapWillDeadstop[bot] = false;
			g_bCbtSmoothInit[bot]       = false;
		}
	}

	return Plugin_Continue;
}

void Combat_UpdateTankKite(int client, float now, const float botPos[3], bool isMelee)
{
	if (!g_bCbtTankKite || isMelee || g_bHazardEscaping[client] || g_bLadderClearing[client] || L4D_IsPlayerIncapacitated(client)
		|| GetEntityMoveType(client) == MOVETYPE_LADDER || g_iCombatTargetKind[client] == TGT_PIN_SI)
	{
		g_bCbtKiteActive[client] = false;
		return;
	}

	if (now < g_fCbtNextKiteUpdate[client]) return;
	g_fCbtNextKiteUpdate[client] = now + 0.10;

	int nearTank = 0;
	float nearDist = 999999.0;
	float nearTankPos[3], nearTankVel[3];

	for (int i = 1; i <= MaxClients; i++)
	{
		if (!IsClientInGame(i) || GetClientTeam(i) != TEAM_INFECTED || !IsPlayerAlive(i)) continue;
		if (GetEntProp(i, Prop_Send, "m_zombieClass") != ZOMBIE_TANK) continue;

		float tPos[3];
		GetClientAbsOrigin(i, tPos);
		float d = GetVectorDistance(botPos, tPos);
		if (d < nearDist)
		{
			nearDist    = d;
			nearTank    = i;
			nearTankPos = tPos;
			GetEntPropVector(i, Prop_Data, "m_vecVelocity", nearTankVel);
		}
	}

	if (nearTank <= 0)
	{
		g_bCbtKiteActive[client] = false;
		return;
	}

	float awayX = botPos[0] - nearTankPos[0];
	float awayY = botPos[1] - nearTankPos[1];
	float awayLen = SquareRoot(awayX * awayX + awayY * awayY);
	if (awayLen < 1.0)
	{
		awayX = 1.0; awayY = 0.0; awayLen = 1.0;
	}
	awayX /= awayLen;
	awayY /= awayLen;

	float tankApproachSpeed = nearTankVel[0] * awayX + nearTankVel[1] * awayY;
	bool mustRetreat = (nearDist < g_fCbtTankSafeDist);
	bool preKite     = (nearDist < (g_fCbtTankSafeDist + 150.0) && tankApproachSpeed > 85.0);

	if (!mustRetreat && !preKite)
	{
		g_bCbtKiteActive[client] = false;
		return;
	}

	if (g_iCbtTankKiteSide[client] != 1 && g_iCbtTankKiteSide[client] != -1)
	{
		g_iCbtTankKiteSide[client] = (client % 2 == 0) ? 1 : -1;
	}
	float sideF = float(g_iCbtTankKiteSide[client]);

	static const float kOffsets[9] = { 0.0, 35.0, -35.0, 70.0, -70.0, 105.0, -105.0, 135.0, -135.0 };
	static const float kMins[3] = { -14.0, -14.0, 0.0 };
	static const float kMaxs[3] = {  14.0,  14.0, 48.0 };

	float baseRad = ArcTangent2(awayY, awayX);
	float startPos[3];
	startPos[0] = botPos[0];
	startPos[1] = botPos[1];
	startPos[2] = botPos[2] + 22.0;

	float bestScore = -999999.0;
	float bestDirX = awayX, bestDirY = awayY;
	float bestOffset = 0.0;

	for (int k = 0; k < 9; k++)
	{
		float offDeg = kOffsets[k] * sideF;
		float rad = baseRad + DegToRad(offDeg);
		float dirX = Cosine(rad);
		float dirY = Sine(rad);

		float endPos[3];
		endPos[0] = startPos[0] + dirX * 220.0;
		endPos[1] = startPos[1] + dirY * 220.0;
		endPos[2] = startPos[2];

		Handle tr = TR_TraceHullFilterEx(startPos, endPos, kMins, kMaxs, MASK_PLAYERSOLID, BotAI_TraceFilter_SightBlockers, client);
		float frac = TR_DidHit(tr) ? TR_GetFraction(tr) : 1.0;
		delete tr;

		float clearDist = frac * 220.0;
		if (clearDist < 68.0) continue;

		float awayDot = dirX * awayX + dirY * awayY;
		float score = clearDist * 2.5 + awayDot * 320.0;

		// Slight bias to keep circling consistently around pillars/corners on chosen side
		if (kOffsets[k] > 0.0) score += 75.0;

		float probePos[3];
		probePos[0] = botPos[0] + dirX * 110.0;
		probePos[1] = botPos[1] + dirY * 110.0;
		probePos[2] = botPos[2];

		if (SafeRevive_IsHazardNear(probePos, 15625.0)) // Avoid BOTH fire (inferno) AND Spitter acid (insect_swarm) within 125u!
		{
			score -= 800.0;
		}
		if (g_bAvoidFireline)
		{
			for (int h = 1; h <= MaxClients; h++)
			{
				if (BotAI_IsPointInHumanFireLine(h, probePos, 46.0, 320.0))
				{
					score -= 260.0;
					break;
				}
			}
		}

		if (score > bestScore)
		{
			bestScore  = score;
			bestDirX   = dirX;
			bestDirY   = dirY;
			bestOffset = kOffsets[k];
		}
	}

	if (bestScore <= -99999.0)
	{
		g_bCbtKiteActive[client] = false;
		return;
	}

	if (bestOffset < -20.0 && now >= g_fCbtTankKiteFlipAt[client])
	{
		g_iCbtTankKiteSide[client]   = -g_iCbtTankKiteSide[client];
		g_fCbtTankKiteFlipAt[client] = now + 1.4;
	}

	g_fCbtKiteMoveDir[client][0] = bestDirX;
	g_fCbtKiteMoveDir[client][1] = bestDirY;
	g_bCbtKiteActive[client]     = true;
}

bool Combat_ApplyTankKiteMove(int client, int &buttons, float vel[3], const float angles[3])
{
	if (!g_bCbtKiteActive[client] || g_bCombatFlankingRiot[client]) return false;

	float yawOnly[3], fwd[3], right[3];
	yawOnly[0] = 0.0;
	yawOnly[1] = angles[1];
	yawOnly[2] = 0.0;
	GetAngleVectors(yawOnly, fwd, right, NULL_VECTOR);

	float speed = 250.0;
	vel[0] = (g_fCbtKiteMoveDir[client][0] * fwd[0]   + g_fCbtKiteMoveDir[client][1] * fwd[1]) * speed;
	vel[1] = (g_fCbtKiteMoveDir[client][0] * right[0] + g_fCbtKiteMoveDir[client][1] * right[1]) * speed;
	buttons &= ~IN_DUCK;
	g_bCombatKitingTank[client] = true;
	return true;
}

bool Combat_OnPlayerRunCmd(int client, int &buttons, float vel[3], float angles[3])
{
	g_bCombatFlankingRiot[client] = false;
	g_bCombatKitingTank[client]   = false;
	if (!g_bCbtEnable) return false;

	// Staggered / turn-based reload runs even between targets so bots never reload simultaneously!
	bool reloadChanged = Combat_ApplyStaggeredReload(client, buttons);

	float now = GetGameTime();
	if (!Combat_IsCapableBot(client))
	{
		g_bCbtKiteActive[client]    = false;
		g_iCombatTargetKind[client] = TGT_NONE;
		g_bCbtSmoothInit[client]    = false;
		return reloadChanged;
	}

	int activeWpn;
	bool isMelee, isShotgun, isFullAuto, isExplosive;
	bool hasWpn = Combat_GetWeaponInfo(client, activeWpn, isMelee, isShotgun, isFullAuto, isExplosive);

	float botPos[3];
	GetClientAbsOrigin(client, botPos);
	Combat_UpdateTankKite(client, now, botPos, (hasWpn && isMelee));

	// Guard against native AI accidentally popping a teammate-hugging Boomer or blasting close-range GL when TGT_NONE!
	if (g_iCombatTargetKind[client] == TGT_NONE || !hasWpn)
	{
		bool guardChanged = false;
		if (hasWpn && !isMelee && (buttons & IN_ATTACK) != 0)
		{
			if (isExplosive && (now - g_fBotNearestCommonTime[client]) <= 0.25 && g_fBotNearestCommonDistSqr[client] <= 57600.0)
			{
				buttons &= ~IN_ATTACK;
				guardChanged = true;
			}
			else if (g_iCbtHoldBoomerRef[client] != INVALID_ENT_REFERENCE)
			{
				int bEnt = EntRefToEntIndex(g_iCbtHoldBoomerRef[client]);
				if (bEnt > 0 && bEnt <= MaxClients && IsClientInGame(bEnt) && IsPlayerAlive(bEnt))
				{
					float bEye[3], bPos[3];
					GetClientEyePosition(client, bEye);
					GetClientAbsOrigin(bEnt, bPos);
					bPos[2] += 40.0;
					if (BotAI_IsInHumanFOV(bEye, angles, bPos, 24.0, 28.0))
					{
						buttons &= ~IN_ATTACK;
						guardChanged = true;
					}
				}
			}
		}

		bool kiteMoved = Combat_ApplyTankKiteMove(client, buttons, vel, angles);
		return (reloadChanged || guardChanged || kiteMoved);
	}

	int targetEnt = EntRefToEntIndex(g_iCbtTargetRef[client]);
	if (targetEnt == INVALID_ENT_REFERENCE || !IsValidEntity(targetEnt)
		|| (targetEnt > MaxClients && HasEntProp(targetEnt, Prop_Data, "m_lifeState") && GetEntProp(targetEnt, Prop_Data, "m_lifeState") != 0))
	{
		g_iCombatTargetKind[client] = TGT_NONE;
		g_bCbtSmoothInit[client]    = false;
		bool kiteMoved = Combat_ApplyTankKiteMove(client, buttons, vel, angles);
		return (reloadChanged || kiteMoved);
	}

	float botEye[3];
	GetClientEyePosition(client, botEye);

	if (now < g_fCbtAcquireTime[client])
	{
		GetClientEyeAngles(client, g_fCbtSmoothAng[client]);
		g_bCbtSmoothInit[client] = true;
		bool kiteMoved = Combat_ApplyTankKiteMove(client, buttons, vel, angles);
		return (reloadChanged || kiteMoved);
	}

	float aimPos[3];
	// LIVE anti-wallhack / anti-prelock LOS guard: drop lock IMMEDIATELY if target goes behind any wall/car/door/obstacle!
	if (now >= g_fCbtNextLiveLos[client])
	{
		g_fCbtNextLiveLos[client] = now + 0.04;
		if (!BotAI_GetVisibleAimPoint(client, botEye, targetEnt, g_iCombatTargetKind[client], aimPos))
		{
			g_iCombatTargetKind[client] = TGT_NONE;
			g_iCbtTargetRef[client]     = INVALID_ENT_REFERENCE;
			g_bCbtSmoothInit[client]    = false;
			buttons &= ~IN_ATTACK;
			Combat_ApplyTankKiteMove(client, buttons, vel, angles);
			return true;
		}
		g_fCbtTargetAimPos[client] = aimPos;
	}
	else
	{
		if (!BotAI_GetEntityAimPoint(targetEnt, g_iCombatTargetKind[client], aimPos))
		{
			g_iCombatTargetKind[client] = TGT_NONE;
			bool kiteMoved = Combat_ApplyTankKiteMove(client, buttons, vel, angles);
			return (reloadChanged || kiteMoved);
		}
	}

	float dist = GetVectorDistance(botPos, aimPos);

	float dir[3], desiredAng[3];
	MakeVectorFromPoints(botEye, aimPos, dir);
	GetVectorAngles(dir, desiredAng);

	if (g_fCbtAimSway > 0.0 && g_iCombatTargetKind[client] != TGT_ROCK)
	{
		desiredAng[0] += Cosine(now * 2.9 + float(client) * 1.3) * (g_fCbtAimSway * 0.7);
		desiredAng[1]  = BotAI_NormalizeAngle(desiredAng[1] + Sine(now * 3.4 + float(client) * 1.9) * g_fCbtAimSway);
	}
	desiredAng[0] = BotAI_ClampFloat(desiredAng[0], -89.0, 89.0);

	if (!g_bCbtSmoothInit[client])
	{
		GetClientEyeAngles(client, g_fCbtSmoothAng[client]);
		g_bCbtSmoothInit[client] = true;
	}

	float dt = GetTickInterval();
	bool urgent = g_bCbtTargetUrgent[client];

	float maxStep   = (urgent ? g_fCbtUrgentSpeed : g_fCbtTurnSpeed) * dt;
	float diffPitch = BotAI_NormalizeAngle(desiredAng[0] - g_fCbtSmoothAng[client][0]);
	float diffYaw   = BotAI_NormalizeAngle(desiredAng[1] - g_fCbtSmoothAng[client][1]);
	float totalDiff = SquareRoot(diffPitch * diffPitch + diffYaw * diffYaw);

	if (totalDiff > 0.05)
	{
		float step = maxStep;
		if (totalDiff < 18.0)
		{
			float ease = maxStep * (0.35 + 0.65 * (totalDiff / 18.0));
			if (ease < step) step = ease;
		}
		if (step > totalDiff) step = totalDiff;

		float ratio = step / totalDiff;
		g_fCbtSmoothAng[client][0] = BotAI_ClampFloat(BotAI_NormalizeAngle(g_fCbtSmoothAng[client][0] + diffPitch * ratio), -89.0, 89.0);
		g_fCbtSmoothAng[client][1] = BotAI_NormalizeAngle(g_fCbtSmoothAng[client][1] + diffYaw * ratio);
		g_fCbtSmoothAng[client][2] = 0.0;
	}

	angles[0] = g_fCbtSmoothAng[client][0];
	angles[1] = g_fCbtSmoothAng[client][1];
	angles[2] = 0.0;
	TeleportEntity(client, NULL_VECTOR, g_fCbtSmoothAng[client], NULL_VECTOR);

	float remPitch = BotAI_NormalizeAngle(desiredAng[0] - g_fCbtSmoothAng[client][0]);
	float remYaw   = BotAI_NormalizeAngle(desiredAng[1] - g_fCbtSmoothAng[client][1]);
	float angError = SquareRoot(remPitch * remPitch + remYaw * remYaw);

	bool isReloading = (HasEntProp(activeWpn, Prop_Send, "m_bInReload") && GetEntProp(activeWpn, Prop_Send, "m_bInReload") != 0);
	int clip         = HasEntProp(activeWpn, Prop_Send, "m_iClip1") ? GetEntProp(activeWpn, Prop_Send, "m_iClip1") : -1;
	bool gunEmpty    = (!isMelee && clip == 0);

	// Point-blank Shove
	bool isIncap   = L4D_IsPlayerIncapacitated(client);
	bool wantShove = false;
	if (!isIncap && now >= g_fCbtNextShove[client] && angError <= 32.0)
	{
		if (g_iCombatTargetKind[client] == TGT_BOOMER_SHV && dist <= 130.0)
			wantShove = true;
		else if (g_iCombatTargetKind[client] == TGT_LEAP_SI && dist <= 135.0)
		{
			// Single per-leap probability roll (never re-rolled every tick!)
			if (!g_bCbtLeapRollDone[client])
			{
				g_bCbtLeapRollDone[client]     = true;
				g_bCbtLeapWillDeadstop[client] = (GetRandomInt(1, 100) <= g_iCbtDeadstop);
			}
			wantShove = g_bCbtLeapWillDeadstop[client];
		}
		else if (g_iCombatTargetKind[client] == TGT_PIN_SI && dist <= 105.0)
		{
			int zClass = (targetEnt <= MaxClients) ? GetEntProp(targetEnt, Prop_Send, "m_zombieClass") : 0;
			if (zClass == ZOMBIE_SMOKER || zClass == ZOMBIE_JOCKEY || zClass == ZOMBIE_HUNTER) wantShove = true;
		}
		else if (g_iCombatTargetKind[client] == TGT_CLOSE_CI && dist <= g_fCbtShoveDist)
		{
			if (isReloading || gunEmpty || !isMelee) wantShove = true;
		}
	}

	if (wantShove)
	{
		buttons &= ~IN_ATTACK;
		buttons |= IN_ATTACK2;
		g_fCbtNextShove[client] = now + 0.75;
		Combat_ApplyTankKiteMove(client, buttons, vel, angles);
		return true;
	}

	if (g_iCombatTargetKind[client] == TGT_BOOMER_SHV || (isExplosive && (dist < 240.0 || BotAI_IsAnySurvivorCloseTo(aimPos, 220.0))))
	{
		buttons &= ~IN_ATTACK;
		Combat_ApplyTankKiteMove(client, buttons, vel, angles);
		return true;
	}

	// Riot Infected Shove & Flank Behind Back:
	// Never waste regular bullets on bulletproof front armor — close in, shove (stagger/spin),
	// circle around shoulder to its unarmored 6 o'clock (with throttled wall/prop avoidance), then shoot its back to kill!
	if (g_bCbtRiotFlank && g_iCombatTargetKind[client] == TGT_RIOT_FLANK)
	{
		bool hasExplosiveAmmo = (HasEntProp(activeWpn, Prop_Send, "m_upgradeBitVec") && (GetEntProp(activeWpn, Prop_Send, "m_upgradeBitVec") & L4D2_WEPUPGFLAG_EXPLOSIVE) != 0);
		if (!isMelee && !isExplosive && !hasExplosiveAmmo)
		{
			float rFwd[3], rRight[3];
			float frontDot = BotAI_GetRiotFrontDot(targetEnt, botPos, rFwd, rRight);
			if (frontDot >= -0.25)
			{
				// Still facing Riot's bulletproof front/side armor: suppress gunfire!
				buttons &= ~IN_ATTACK;

				// Step 1: Shove when within reach to stagger/spin the Riot Infected!
				bool shovedThisTick = false;
				if (!isIncap && dist <= 96.0 && now >= g_fCbtNextShove[client] && angError <= 35.0)
				{
					buttons |= IN_ATTACK2;
					g_fCbtNextShove[client]       = now + 0.85;
					g_fCbtRiotShovedUntil[client] = now + 2.4;
					shovedThisTick = true;
				}

				// Step 2: Close in to shove, OR (after shoving / close) circle around shoulder to its unarmored back!
				if (!isIncap && !g_bHazardEscaping[client] && !g_bLadderClearing[client] && GetEntityMoveType(client) != MOVETYPE_LADDER && dist <= 300.0)
				{
					float riotPos[3];
					GetEntPropVector(targetEnt, Prop_Send, "m_vecOrigin", riotPos);

					int side = g_iCbtRiotFlankSide[client];
					if (side != 1 && side != -1)
					{
						float toBotX = botPos[0] - riotPos[0];
						float toBotY = botPos[1] - riotPos[1];
						side = ((toBotX * rRight[0] + toBotY * rRight[1]) >= 0.0) ? 1 : -1;
						g_iCbtRiotFlankSide[client] = side;
					}
					float fSide = float(side);

					float dest[3];
					bool justShoved = (shovedThisTick || now < g_fCbtRiotShovedUntil[client]);

					if (!justShoved && dist > 86.0)
					{
						dest[0] = riotPos[0] + rRight[0] * (fSide * 24.0);
						dest[1] = riotPos[1] + rRight[1] * (fSide * 24.0);
						dest[2] = riotPos[2];
					}
					else
					{
						float latDist  = (frontDot > 0.20) ? 80.0 : 26.0;
						float backDist = (frontDot > 0.20) ? 24.0 : 78.0;

						dest[0] = riotPos[0] + rRight[0] * (fSide * latDist) - rFwd[0] * backDist;
						dest[1] = riotPos[1] + rRight[1] * (fSide * latDist) - rFwd[1] * backDist;
						dest[2] = riotPos[2];

						// Throttled (0.10s) obstacle & human fireline check (avoids per-tick raycasts!)
						if (now >= g_fCbtNextRiotSideCheck[client])
						{
							g_fCbtNextRiotSideCheck[client] = now + 0.10;
							float sTr[3], eTr[3];
							sTr = botPos; sTr[2] += 36.0;
							eTr = dest;   eTr[2] += 36.0;
							Handle trSide = TR_TraceRayFilterEx(sTr, eTr, MASK_PLAYERSOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, client);
							bool blocked = (TR_DidHit(trSide) && TR_GetFraction(trSide) < 0.72);
							delete trSide;

							if (!blocked && g_bAvoidFireline)
							{
								for (int h = 1; h <= MaxClients; h++)
								{
									if (BotAI_IsPointInHumanFireLine(h, dest, 46.0, 320.0))
									{
										blocked = true;
										break;
									}
								}
							}

							if (blocked)
							{
								float altDest[3];
								altDest[0] = riotPos[0] - rRight[0] * (fSide * latDist) - rFwd[0] * backDist;
								altDest[1] = riotPos[1] - rRight[1] * (fSide * latDist) - rFwd[1] * backDist;
								altDest[2] = riotPos[2];

								float altEnd[3];
								altEnd = altDest; altEnd[2] += 36.0;
								Handle trAlt = TR_TraceRayFilterEx(sTr, altEnd, MASK_PLAYERSOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, client);
								bool altClear = (!TR_DidHit(trAlt) || TR_GetFraction(trAlt) >= 0.72);
								delete trAlt;

								if (altClear)
								{
									side = -side;
									g_iCbtRiotFlankSide[client] = side;
									dest = altDest;
								}
							}
						}
					}

					float mx = dest[0] - botPos[0];
					float my = dest[1] - botPos[1];
					float mLen = SquareRoot(mx * mx + my * my);
					if (mLen > 6.0)
					{
						mx /= mLen;
						my /= mLen;

						float yawOnly[3], fwd[3], right[3];
						yawOnly[0] = 0.0;
						yawOnly[1] = angles[1];
						yawOnly[2] = 0.0;
						GetAngleVectors(yawOnly, fwd, right, NULL_VECTOR);

						float speed = 250.0;
						vel[0] = (mx * fwd[0] + my * fwd[1]) * speed;
						vel[1] = (mx * right[0] + my * right[1]) * speed;
						buttons &= ~IN_DUCK;
						g_bCombatFlankingRiot[client] = true;
					}
				}
				return true;
			}
			// Else: frontDot < -0.25 => Riot's unarmored back is cleanly exposed; fall through to kill it!
		}
	}

	float fireCone = (isMelee || isShotgun) ? 18.0 : 10.5;
	if (g_iCombatTargetKind[client] == TGT_ROCK && fireCone < 14.0) fireCone = 14.0;
	if (dist < 140.0) fireCone += 6.0;

	bool canInterruptShotgun = (isShotgun && clip >= 1 && (g_iCombatTargetKind[client] == TGT_PIN_SI || g_iCombatTargetKind[client] == TGT_CLOSE_CI || g_iCombatTargetKind[client] == TGT_COVER_CI || g_iCombatTargetKind[client] == TGT_RIOT_FLANK || dist <= 280.0));
	bool weaponReady = (!gunEmpty && (!isReloading || canInterruptShotgun));

	if (weaponReady && angError <= fireCone)
	{
		bool calmWitchInLine = (!isMelee && g_iCombatTargetKind[client] != TGT_WITCH && g_iCombatTargetKind[client] != TGT_PIN_SI && Witch_WouldShotDisturbCalm(botEye, aimPos, 60.0));
		if (!calmWitchInLine && (isMelee || !Combat_IsTeammateBlockingFireRay(client, botEye, g_fCbtSmoothAng[client], dist, targetEnt)))
		{
			if (isFullAuto)
			{
				buttons |= IN_ATTACK;
			}
			else
			{
				float nextAtk = HasEntProp(activeWpn, Prop_Send, "m_flNextPrimaryAttack") ? GetEntPropFloat(activeWpn, Prop_Send, "m_flNextPrimaryAttack") : 0.0;
				if (now >= g_fCbtReleaseAtkUntil[client] && now >= nextAtk)
				{
					buttons |= IN_ATTACK;
					g_fCbtReleaseAtkUntil[client] = now + 0.03;
				}
				else buttons &= ~IN_ATTACK;
			}
		}
		else buttons &= ~IN_ATTACK;
	}
	else buttons &= ~IN_ATTACK;

	if (g_bCbtKiteActive[client] && !g_bCombatFlankingRiot[client])
	{
		Combat_ApplyTankKiteMove(client, buttons, vel, angles);
	}

	return true;
}
