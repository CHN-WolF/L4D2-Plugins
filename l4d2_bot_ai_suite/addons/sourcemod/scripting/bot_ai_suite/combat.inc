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
ConVar g_hCbtChargerDodge;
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
bool  g_bCbtChargerDodge = true;
bool  g_bCbtTankKite = true;
float g_fCbtTankSafeDist = 600.0;

// Weapon accuracy / recoil precision profiles (derived from L4D2 weapon scripts)
#define PREC_MELEE           0
#define PREC_SHOTGUN         1
#define PREC_PISTOL          2
#define PREC_SMG             3
#define PREC_PRECISION_RIFLE 4
#define PREC_HEAVY_AUTO      5
#define PREC_SNIPER          6
#define PREC_EXPLOSIVE       7

// Strictly ordered target-scoring tiers (eliminates lower-tier common cover outscoring Tanks/Witches/SI!)
#define SCORE_SHOVE_PIN      12000.0
#define SCORE_PIN_SI         11500.0
#define SCORE_SMOKER_TONGUE  11000.0
#define SCORE_LEAP_SI        10500.0
#define SCORE_BOOMER_SHOVE   10000.0
#define SCORE_TANK_ROCK       9200.0
#define SCORE_SELF_SHOVED_CI  8950.0
#define SCORE_SELF_CLOSE_CI   8800.0
#define SCORE_CHARGER_CHARGE  8600.0
#define SCORE_COVER_VIP       8550.0
#define SCORE_COVER_BILED     8350.0
#define SCORE_ENRAGED_WITCH   8200.0
#define SCORE_TANK_BASE       8100.0
#define SCORE_COVER_T5        7950.0
#define SCORE_SI_BASE         7800.0
#define SCORE_BOOMER_DIST     7400.0
#define SCORE_COVER_T4        7250.0
#define SCORE_COVER_T3        6850.0
#define SCORE_COVER_T2        5900.0
#define SCORE_COVER_T1        5500.0
#define SCORE_COMMON_BASE     3500.0

int   g_iCbtTargetRef[MAXPLAYERS + 1];
float g_fCbtTargetAimPos[MAXPLAYERS + 1][3];
float g_fCbtTargetAimOff[MAXPLAYERS + 1][3];
bool  g_bCbtHasAimOff[MAXPLAYERS + 1];
bool  g_bCbtAimHead[MAXPLAYERS + 1];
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
float g_fCbtBurstStart[MAXPLAYERS + 1];
float g_fCbtBurstPauseUntil[MAXPLAYERS + 1];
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
bool  g_bCbtTankSprint[MAXPLAYERS + 1];
float g_fCbtTankSprintUntil[MAXPLAYERS + 1];
float g_fCbtTankSprintCD[MAXPLAYERS + 1];
float g_fCbtTankNavUntil[MAXPLAYERS + 1];
float g_fCbtTankLastPos[MAXPLAYERS + 1][3];
float g_fCbtTankProgressTime[MAXPLAYERS + 1];
bool  g_bCbtHasNearTank[MAXPLAYERS + 1];
float g_fCbtNearTankPos[MAXPLAYERS + 1][3];
float g_fCbtDodgeUntil[MAXPLAYERS + 1];
float g_fCbtNextDodgeCheck[MAXPLAYERS + 1];
float g_fCbtDodgeDir[MAXPLAYERS + 1][2];
int   g_iCbtJustShovedRef[MAXPLAYERS + 1];
float g_fCbtJustShovedUntil[MAXPLAYERS + 1];
int   g_iCbtCloseCommonCount[MAXPLAYERS + 1];
float g_fCbtGunSwapCD[MAXPLAYERS + 1];
float g_fCbtMeleeHoldUntil[MAXPLAYERS + 1];
float g_fCbtAllowMeleeSwapUntil[MAXPLAYERS + 1];
bool  g_bCbtM60LastShotPending[MAXPLAYERS + 1];
int   g_iCbtM60LastShotRef[MAXPLAYERS + 1];
float g_fCbtM60LastShotExpire[MAXPLAYERS + 1];
float g_fCbtM60SwapCD[MAXPLAYERS + 1];
bool  g_bCbtWantMelee[MAXPLAYERS + 1];
float g_fCbtNextDuckChk[MAXPLAYERS + 1];
bool  g_bCbtCanDuck[MAXPLAYERS + 1];

// Per-bot weapon profile cache (invalidated when m_hActiveWeapon ref changes)
int   g_iCbtWpnCacheRef[MAXPLAYERS + 1];
bool  g_bCbtWpnCacheValid[MAXPLAYERS + 1];
bool  g_bCbtWpnIsMelee[MAXPLAYERS + 1];
bool  g_bCbtWpnIsShotgun[MAXPLAYERS + 1];
bool  g_bCbtWpnIsFullAuto[MAXPLAYERS + 1];
bool  g_bCbtWpnIsExplosive[MAXPLAYERS + 1];
int   g_iCbtWpnPrecTier[MAXPLAYERS + 1];

Handle    g_hCbtScanTimer = null;
ArrayList g_hCbtTankAdj   = null;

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
	g_hCbtKeepPrimary   = CreateConVar("l4d2_bot_ai_keep_primary", "1", "[武器增强] 0=关闭, 1=仅近身(<=125u，无Boomer/Tank/女巫)切近战/电锯清怪，其他情况始终保持主武器(不乱切手枪/空挥近战)", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hCbtM60NoDrop     = CreateConVar("l4d2_bot_ai_m60_no_drop", "1", "[武器增强] 0=关闭, 1=电脑持有M60打完150发不丢枪，空弹自动切副武器并在遇到子弹堆时补满150发", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hCbtChargerDodge  = CreateConVar("l4d2_bot_ai_combat_charger_dodge", "1", "[拟人战斗] 0=关闭, 1=检测到Charger发起冲撞时主动向安全侧方闪避，避免被撞飞/抓走", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hCbtTankKite      = CreateConVar("l4d2_bot_ai_combat_tank_kite", "1", "[Tank对抗] 0=关闭, 1=遇到Tank保持安全距离、边打边退/危急转身全速拉扯并绕障迂回风筝", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hCbtTankSafeDist  = CreateConVar("l4d2_bot_ai_combat_tank_safe_dist", "600.0", "[Tank对抗] 与Tank保持的最小安全距离(低于此距离主动拉扯/迂回，近身自动转身全速冲刺防击飞)", FCVAR_NOTIFY, true, 250.0, true, 1000.0);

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
	g_hCbtChargerDodge.AddChangeHook(Combat_OnCvarChanged);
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

float Combat_GetPinRange()
{
	return g_fCbtPinRange;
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
	g_bCbtChargerDodge  = g_hCbtChargerDodge.BoolValue;
	g_bCbtTankKite      = g_hCbtTankKite.BoolValue;
	g_fCbtTankSafeDist  = g_hCbtTankSafeDist.FloatValue;
	Combat_RefreshExternalPatches();
}

void Combat_StartTimer()
{
	delete g_hCbtScanTimer;
	g_hCbtScanTimer = CreateTimer(0.10, Combat_Timer_SelectTargets, _, TIMER_REPEAT);
}

void Combat_StopTimer()
{
	delete g_hCbtScanTimer;
	delete g_hCbtTankAdj;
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
	if (g_bCbtM60LastShotPending[bot])
	{
		Combat_FinalizeM60LastShot(bot, false);
	}
	g_iCbtTargetRef[bot]       = INVALID_ENT_REFERENCE;
	g_iCombatTargetKind[bot]   = TGT_NONE;
	g_bCbtHasAimOff[bot]       = false;
	g_bCbtAimHead[bot]         = false;
	g_fCbtAcquireTime[bot]     = 0.0;
	g_fCbtNextLiveLos[bot]     = 0.0;
	g_bCbtTargetUrgent[bot]    = false;
	g_bCbtLeapRollDone[bot]    = false;
	g_bCbtLeapWillDeadstop[bot]= false;
	g_iCbtHoldBoomerRef[bot]   = INVALID_ENT_REFERENCE;
	g_bCbtSmoothInit[bot]      = false;
	g_fCbtNextShove[bot]       = 0.0;
	g_fCbtReleaseAtkUntil[bot] = 0.0;
	g_fCbtBurstStart[bot]      = 0.0;
	g_fCbtBurstPauseUntil[bot] = 0.0;
	g_fCbtLastDmgTime[bot]     = 0.0;
	g_iCbtLastAtkRef[bot]      = INVALID_ENT_REFERENCE;
	g_fBotReloadClaimUntil[bot]= 0.0;
	g_bCombatFlankingRiot[bot]  = false;
	g_bCombatKitingTank[bot]    = false;
	g_bCombatChargingDodge[bot] = false;
	g_bCombatSteadyStance[bot]  = false;
	g_fCbtRiotShovedUntil[bot]  = 0.0;
	g_iCbtRiotFlankSide[bot]    = (bot % 2 == 0) ? 1 : -1;
	g_fCbtNextRiotSideCheck[bot]= 0.0;
	g_iCbtTankKiteSide[bot]     = (bot % 2 == 0) ? 1 : -1;
	g_fCbtTankKiteFlipAt[bot]   = 0.0;
	g_fCbtNextKiteUpdate[bot]   = 0.0;
	g_bCbtKiteActive[bot]       = false;
	g_fCbtKiteMoveDir[bot][0]   = 0.0;
	g_fCbtKiteMoveDir[bot][1]   = 0.0;
	g_bCbtTankSprint[bot]       = false;
	g_fCbtTankSprintUntil[bot]  = 0.0;
	g_fCbtTankSprintCD[bot]     = 0.0;
	g_fCbtTankNavUntil[bot]     = 0.0;
	g_fCbtTankProgressTime[bot] = 0.0;
	g_bCbtHasNearTank[bot]      = false;
	g_fCbtDodgeUntil[bot]       = 0.0;
	g_fCbtNextDodgeCheck[bot]   = 0.0;
	g_fCbtDodgeDir[bot][0]      = 0.0;
	g_fCbtDodgeDir[bot][1]      = 0.0;
	g_iCbtJustShovedRef[bot]    = INVALID_ENT_REFERENCE;
	g_fCbtJustShovedUntil[bot]  = 0.0;
	g_iCbtCloseCommonCount[bot] = 0;
	g_fCbtGunSwapCD[bot]        = 0.0;
	g_fCbtMeleeHoldUntil[bot]      = 0.0;
	g_fCbtAllowMeleeSwapUntil[bot] = 0.0;
	g_bCbtM60LastShotPending[bot]= false;
	g_iCbtM60LastShotRef[bot]    = INVALID_ENT_REFERENCE;
	g_fCbtM60LastShotExpire[bot] = 0.0;
	g_fCbtM60SwapCD[bot]         = 0.0;
	g_bCbtWantMelee[bot]         = false;
	g_fCbtNextDuckChk[bot]       = 0.0;
	g_bCbtCanDuck[bot]           = false;
	g_iCbtWpnCacheRef[bot]       = INVALID_ENT_REFERENCE;
	g_bCbtWpnCacheValid[bot]     = false;
}

void Combat_OnTakeDamagePost(int victim, int attacker, float damage)
{
	if (damage <= 0.0 || victim <= 0 || victim > MaxClients || !IsClientInGame(victim) || GetClientTeam(victim) != TEAM_SURVIVOR || !IsPlayerAlive(victim)) return;

	// Track damage time for ALL survivors (humans & bots) so teammates immediately provide Tier-5 urgent cover!
	g_fCbtLastDmgTime[victim] = GetGameTime();
	if (IsFakeClient(victim) && attacker > 0 && IsValidEntity(attacker))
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
	g_fCbtM60LastShotExpire[client]  = 0.0;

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
		// Shot did not fire within grace window (stumbled/interrupted) -> restore original 1 round without phantom ammo!
		SetEntProp(wpn, Prop_Send, "m_iClip1", 1);
	}
}

void Combat_OnBotWeaponFire(int client)
{
	if (!g_bCbtM60NoDrop || !BotAI_IsAliveBot(client)) return;

	int activeWpn = GetEntPropEnt(client, Prop_Send, "m_hActiveWeapon");
	if (g_bCbtM60LastShotPending[client])
	{
		int pendingWpn = EntRefToEntIndex(g_iCbtM60LastShotRef[client]);
		if (pendingWpn > MaxClients && activeWpn == pendingWpn)
		{
			Combat_FinalizeM60LastShot(client, true);
		}
		return;
	}

	// When an external M60 patch prevents dropping at 0, immediately switch bot to secondary once the 150th round empties the clip.
	int primary = GetPlayerWeaponSlot(client, 0);
	if (primary > MaxClients && IsValidEntity(primary) && activeWpn == primary)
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

	float now = GetGameTime();
	if (g_bCbtM60LastShotPending[client] && now >= g_fCbtM60LastShotExpire[client])
	{
		Combat_FinalizeM60LastShot(client, false);
	}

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
	// Temporarily bump 1 -> 2 right before the 150th shot fires, finalized either on Fire event or expire deadline.
	if (!g_bCbtExternalM60Patch && clip == 1 && (buttons & IN_ATTACK) != 0 && !g_bCbtM60LastShotPending[client])
	{
		float nextPrimary = HasEntProp(primary, Prop_Send, "m_flNextPrimaryAttack") ? GetEntPropFloat(primary, Prop_Send, "m_flNextPrimaryAttack") : 0.0;
		float nextAtk     = HasEntProp(client, Prop_Send, "m_flNextAttack") ? GetEntPropFloat(client, Prop_Send, "m_flNextAttack") : 0.0;
		if (now >= nextPrimary && now >= nextAtk)
		{
			float dt = GetTickInterval();
			float grace = (dt * 2.5 > 0.05) ? (dt * 2.5) : 0.05;
			SetEntProp(primary, Prop_Send, "m_iClip1", 2);
			g_bCbtM60LastShotPending[client] = true;
			g_iCbtM60LastShotRef[client]     = EntIndexToEntRef(primary);
			g_fCbtM60LastShotExpire[client]  = now + grace;
		}
	}

	return false;
}

// ---- Keep Primary Weapon & Empty-M60 Guard ----
Action Combat_OnWeaponCanSwitchTo(int client, int weapon)
{
	if (!BotAI_IsAliveBot(client) || L4D_IsPlayerIncapacitated(client))
		return Plugin_Continue;

	if (weapon <= MaxClients || !IsValidEntity(weapon)) return Plugin_Continue;

	// Lock active Medkit / Pills / Adrenaline while Tactical Heal is using it (even if Combat module is disabled)
	// so native AI never cancels the weapon switch or interrupts channeling!
	if (g_bBotHealing[client])
	{
		int healWpn = EntRefToEntIndex(g_iBotHealWpnRef[client]);
		if (healWpn > MaxClients && IsValidEntity(healWpn))
		{
			return (weapon == healWpn) ? Plugin_Continue : Plugin_Handled;
		}
	}

	if (!g_bCbtEnable)
		return Plugin_Continue;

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
	bool isChainsaw  = (strcmp(cls, "weapon_chainsaw") == 0);
	bool isMeleeSec  = (strcmp(cls, "weapon_melee") == 0 || isChainsaw);
	bool isPistolSec = (strcmp(cls, "weapon_pistol") == 0 || strcmp(cls, "weapon_pistol_magnum") == 0);
	if (!isMeleeSec && !isPistolSec)
	{
		return Plugin_Continue;
	}

	int primary = GetPlayerWeaponSlot(client, 0);
	if (primary <= MaxClients || !IsValidEntity(primary)) return Plugin_Continue;

	// Only block switching away from an already-held primary that still has ammo
	if (GetEntPropEnt(client, Prop_Send, "m_hActiveWeapon") != primary)
	{
		return Plugin_Continue;
	}

	// Allow grenade launcher bots to switch to pistol/melee freely for close-quarters self-defense!
	char pCls[48];
	GetEntityClassname(primary, pCls, sizeof(pCls));
	if (strcmp(pCls, "weapon_grenade_launcher") == 0)
	{
		return Plugin_Continue;
	}

	// Primary empty -> allow switching to secondary freely
	int clip = HasEntProp(primary, Prop_Send, "m_iClip1") ? GetEntProp(primary, Prop_Send, "m_iClip1") : 0;
	bool primaryHasAmmo = (strcmp(pCls, "weapon_rifle_m60") == 0)
		? (clip > 0)
		: (clip > 0 || L4D_GetReserveAmmo(client, primary) > 0);
	if (!primaryHasAmmo)
	{
		return Plugin_Continue;
	}

	// Melee/chainsaw switch allowed ONLY when unified Combat_ManagePrimaryVsMelee authorizes it (or immediate common threat)
	if (isMeleeSec)
	{
		if (isChainsaw && HasEntProp(weapon, Prop_Send, "m_iClip1") && GetEntProp(weapon, Prop_Send, "m_iClip1") <= 0)
		{
			return Plugin_Handled;
		}
		float now = GetGameTime();
		if (g_bCbtWantMelee[client] || now < g_fCbtAllowMeleeSwapUntil[client])
		{
			return Plugin_Continue;
		}
		if (!g_bCbtKiteActive[client] && !g_bCombatKitingTank[client]
			&& (now - g_fBotNearestCommonTime[client]) <= 0.30
			&& g_fBotNearestCommonDistSqr[client] <= 15625.0) // <= 125u unified close threat threshold
		{
			return Plugin_Continue;
		}
		return Plugin_Handled;
	}

	return Plugin_Handled;
}

// ---- Smooth Combat Helpers ----
bool Combat_IsCapableBot(int bot)
{
	if (!BotAI_IsAliveBot(bot)) return false;
	if (L4D_IsPlayerPinned(bot) || L4D_IsPlayerHangingFromLedge(bot)) return false;
	if (GetEntityMoveType(bot) == MOVETYPE_LADDER) return false;
	if (GetEntPropEnt(bot, Prop_Send, "m_reviveTarget") > 0 || GetEntProp(bot, Prop_Send, "m_iCurrentUseAction") != 0) return false;
	if (g_bTriggerActive[bot] || g_bHordeThrowing[bot] || g_bBotHealChanneled[bot]) return false;
	return true;
}

bool Combat_IsTeammateBlockingFireRay(int bot, const float eyePos[3], const float aimAngles[3], float dist, int targetEnt, int ignoreSurvivor = 0)
{
	float fwd[3], endPos[3];
	GetAngleVectors(aimAngles, fwd, NULL_VECTOR, NULL_VECTOR);
	endPos[0] = eyePos[0] + fwd[0] * dist;
	endPos[1] = eyePos[1] + fwd[1] * dist;
	endPos[2] = eyePos[2] + fwd[2] * dist;

	TR_TraceRayFilter(eyePos, endPos, MASK_SHOT, RayType_EndPoint, BotAI_TraceFilter_NoSelf, bot);
	if (TR_DidHit())
	{
		int hit = TR_GetEntityIndex();
		if (hit != targetEnt && (ignoreSurvivor <= 0 || hit != ignoreSurvivor)
			&& hit > 0 && hit <= MaxClients && IsClientInGame(hit) && GetClientTeam(hit) == TEAM_SURVIVOR)
		{
			return true;
		}
	}
	return false;
}

// Helper: switch a melee/chainsaw (or explosive GL during pin rescue) bot to a safe loaded firearm
void Combat_SwitchBotToGun(int client, bool avoidExplosive = false)
{
	if (!BotAI_IsAliveBot(client) || L4D_IsPlayerIncapacitated(client)) return;
	float now = GetGameTime();
	if (now < g_fCbtGunSwapCD[client]) return;

	int primary = GetPlayerWeaponSlot(client, 0);
	if (primary > MaxClients && IsValidEntity(primary))
	{
		char pCls[40];
		GetEntityClassname(primary, pCls, sizeof(pCls));
		if (!avoidExplosive || strcmp(pCls, "weapon_grenade_launcher") != 0)
		{
			int clip = HasEntProp(primary, Prop_Send, "m_iClip1") ? GetEntProp(primary, Prop_Send, "m_iClip1") : 0;
			bool usable = (strcmp(pCls, "weapon_rifle_m60") == 0) ? (clip > 0) : (clip > 0 || L4D_GetReserveAmmo(client, primary) > 0);
			if (usable)
			{
				g_fCbtGunSwapCD[client] = now + 0.40;
				FakeClientCommand(client, "use %s", pCls);
				return;
			}
		}
	}

	int sec = GetPlayerWeaponSlot(client, 1);
	if (sec > MaxClients && IsValidEntity(sec))
	{
		char sCls[40];
		GetEntityClassname(sec, sCls, sizeof(sCls));
		if (strcmp(sCls, "weapon_pistol") == 0 || strcmp(sCls, "weapon_pistol_magnum") == 0)
		{
			g_fCbtGunSwapCD[client] = now + 0.40;
			FakeClientCommand(client, "use %s", sCls);
		}
	}
}

bool Combat_IsChargerCharging(int si)
{
	if (si <= 0 || si > MaxClients || !IsClientInGame(si) || !IsPlayerAlive(si)) return false;
	if (GetEntProp(si, Prop_Send, "m_zombieClass") != ZOMBIE_CHARGER) return false;
	int ability = GetEntPropEnt(si, Prop_Send, "m_customAbility");
	if (ability <= MaxClients || !IsValidEntity(ability)) return false;
	return (HasEntProp(ability, Prop_Send, "m_isCharging") && GetEntProp(ability, Prop_Send, "m_isCharging") != 0);
}

// Finds a clean, unobstructed point along the Smoker's tongue beam (leaving the victim toward the bend point / Smoker)
// so bots can immediately shoot & cut the tongue even when the Smoker itself is hiding behind a wall or roof edge!
bool Combat_GetVisibleSmokerTonguePoint(int bot, const float botEye[3], int smoker, int victim, float outPos[3])
{
	if (smoker <= 0 || smoker > MaxClients || victim <= 0 || victim > MaxClients) return false;
	if (!IsClientInGame(smoker) || !IsPlayerAlive(smoker) || !IsClientInGame(victim) || !IsPlayerAlive(victim)) return false;

	float vPos[3], tipPos[3], anchorPos[3];
	GetClientAbsOrigin(victim, vPos);
	tipPos[0] = vPos[0];
	tipPos[1] = vPos[1];
	tipPos[2] = vPos[2] + 38.0;

	GetClientEyePosition(smoker, anchorPos);
	anchorPos[2] -= 6.0;

	int ability = GetEntPropEnt(smoker, Prop_Send, "m_customAbility");
	if (ability > MaxClients && IsValidEntity(ability))
	{
		if (HasEntProp(ability, Prop_Send, "m_tipPosition"))
		{
			float rawTip[3];
			GetEntPropVector(ability, Prop_Send, "m_tipPosition", rawTip);
			if (GetVectorDistance(rawTip, tipPos) <= 90.0)
			{
				tipPos = rawTip;
			}
		}

		// If the tongue is bent around a corner/railing, trace the actual visible segment from victim to nearest valid bend point!
		if (HasEntProp(ability, Prop_Send, "m_bendPointCount") && HasEntProp(ability, Prop_Send, "m_bendPositions"))
		{
			int bendCnt = GetEntProp(ability, Prop_Send, "m_bendPointCount");
			if (bendCnt > 0)
			{
				if (bendCnt > 4) bendCnt = 4;
				float maxBendD = GetVectorDistance(tipPos, anchorPos) + 120.0;
				float bestBend[3], bestD = 999999.0;
				bool foundBend = false;
				for (int b = 0; b < bendCnt; b++)
				{
					float bp[3];
					GetEntPropVector(ability, Prop_Send, "m_bendPositions", bp, b);
					if (bp[0] == 0.0 && bp[1] == 0.0 && bp[2] == 0.0) continue;
					float d = GetVectorDistance(tipPos, bp);
					if (d >= 26.0 && d <= maxBendD && d < bestD)
					{
						bestD     = d;
						bestBend  = bp;
						foundBend = true;
					}
				}
				if (foundBend) anchorPos = bestBend;
			}
		}
	}

	float dx = anchorPos[0] - tipPos[0];
	float dy = anchorPos[1] - tipPos[1];
	float dz = anchorPos[2] - tipPos[2];
	float segLen = SquareRoot(dx * dx + dy * dy + dz * dz);
	if (segLen < 28.0) return false;

	dx /= segLen;
	dy /= segLen;
	dz /= segLen;

	float offsets[4];
	offsets[0] = 34.0;
	offsets[1] = 54.0;
	offsets[2] = 78.0;
	offsets[3] = segLen * 0.45;

	for (int k = 0; k < 4; k++)
	{
		float off = offsets[k];
		if (off < 28.0 || off > (segLen - 6.0)) continue;

		float cand[3];
		cand[0] = tipPos[0] + dx * off;
		cand[1] = tipPos[1] + dy * off;
		cand[2] = tipPos[2] + dz * off;
		if (cand[2] < vPos[2] + 18.0) continue;

		if (!BotAI_HasSightLOS(bot, botEye, cand, victim)) continue;

		// Ensure the bullet line (including +96u overshoot behind the thin tongue) does NOT hit any survivor!
		float dirX = cand[0] - botEye[0];
		float dirY = cand[1] - botEye[1];
		float dirZ = cand[2] - botEye[2];
		float rayLen = SquareRoot(dirX * dirX + dirY * dirY + dirZ * dirZ);
		float ffEnd[3];
		if (rayLen > 1.0)
		{
			ffEnd[0] = cand[0] + (dirX / rayLen) * 96.0;
			ffEnd[1] = cand[1] + (dirY / rayLen) * 96.0;
			ffEnd[2] = cand[2] + (dirZ / rayLen) * 96.0;
		}
		else ffEnd = cand;

		TR_TraceRayFilter(botEye, ffEnd, MASK_SHOT, RayType_EndPoint, BotAI_TraceFilter_NoSelf, bot);
		if (TR_DidHit())
		{
			int hit = TR_GetEntityIndex();
			if (hit > 0 && hit <= MaxClients && IsClientInGame(hit) && GetClientTeam(hit) == TEAM_SURVIVOR)
			{
				continue;
			}
		}

		outPos = cand;
		return true;
	}

	return false;
}

// Pre-computed per-tick survivor cover cache (avoids repeating expensive weapon/action/HP lookups per zombie!)
int   g_iCbtCoverCount = 0;
int   g_iCbtCoverClients[MAXPLAYERS + 1];
int   g_iCbtCoverTier[MAXPLAYERS + 1];
float g_fCbtCoverRadSqr[MAXPLAYERS + 1];
float g_fCbtCoverPos[MAXPLAYERS + 1][3];

void Combat_BuildTeammateCoverCache()
{
	float now = GetGameTime();
	bool rearGuardActive = (g_bHordeActive || now < g_fPostTriggerAlertUntil);
	g_iCbtCoverCount = 0;

	for (int i = 1; i <= MaxClients; i++)
	{
		if (!IsClientInGame(i) || GetClientTeam(i) != TEAM_SURVIVOR || !IsPlayerAlive(i)) continue;

		int tier = 1;
		float rad = rearGuardActive ? 270.0 : 195.0;

		bool swarmedOrHurt = ((now - g_fCbtLastDmgTime[i]) <= 2.0
			|| now < g_fCbtJustShovedUntil[i]
			|| ((now - g_fBotNearestCommonTime[i]) <= 0.35 && g_fBotNearestCommonDistSqr[i] <= 12100.0)); // <= 110u close mob!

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
		else if (swarmedOrHurt)
		{
			// Teammate (bot or human) is being slapped/swarmed at close range or just shoved a zombie -> immediate covering fire!
			tier = 5;
			rad  = 240.0;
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
			rad  = rearGuardActive ? 285.0 : 210.0;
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

	float botPos[3];
	GetClientAbsOrigin(client, botPos);

	// Reuse pre-computed teammate cover cache (built every 0.10s) to check if nearby mate is reloading/VIP/biled!
	bool someoneVulnerableOrReloading = false;
	for (int k = 0; k < g_iCbtCoverCount; k++)
	{
		if (g_iCbtCoverClients[k] == client) continue;
		if (g_iCbtCoverTier[k] >= 4 && GetVectorDistance(botPos, g_fCbtCoverPos[k], true) <= 302500.0) // <= 550u, Tiers 4..7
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

bool Combat_GetWeaponInfo(int bot, int &activeWpn, bool &isMelee, bool &isShotgun, bool &isFullAuto, bool &isExplosive, int &precTier = PREC_PISTOL)
{
	activeWpn   = GetEntPropEnt(bot, Prop_Send, "m_hActiveWeapon");
	isMelee     = false;
	isShotgun   = false;
	isFullAuto  = false;
	isExplosive = false;
	precTier    = PREC_PISTOL;

	if (activeWpn <= MaxClients || !IsValidEntity(activeWpn)) return false;

	int wpnRef = EntIndexToEntRef(activeWpn);
	if (wpnRef != INVALID_ENT_REFERENCE && g_iCbtWpnCacheRef[bot] == wpnRef)
	{
		if (!g_bCbtWpnCacheValid[bot]) return false;
		isMelee     = g_bCbtWpnIsMelee[bot];
		isShotgun   = g_bCbtWpnIsShotgun[bot];
		isFullAuto  = g_bCbtWpnIsFullAuto[bot];
		isExplosive = g_bCbtWpnIsExplosive[bot];
		precTier    = g_iCbtWpnPrecTier[bot];
		return true;
	}

	g_iCbtWpnCacheRef[bot] = wpnRef;
	int slot0 = GetPlayerWeaponSlot(bot, 0);
	int slot1 = GetPlayerWeaponSlot(bot, 1);
	if (activeWpn != slot0 && activeWpn != slot1)
	{
		g_bCbtWpnCacheValid[bot] = false;
		return false;
	}

	char cls[48];
	GetEntityClassname(activeWpn, cls, sizeof(cls));

	if (strcmp(cls, "weapon_grenade_launcher") == 0)
	{
		isExplosive = true;
		precTier    = PREC_EXPLOSIVE;
	}
	else if (strcmp(cls, "weapon_melee") == 0 || strcmp(cls, "weapon_chainsaw") == 0)
	{
		isMelee    = true;
		isFullAuto = (strcmp(cls, "weapon_chainsaw") == 0);
		precTier   = PREC_MELEE;
	}
	else if (StrContains(cls, "shotgun", false) != -1)
	{
		isShotgun = true;
		precTier  = PREC_SHOTGUN;
	}
	else if (strcmp(cls, "weapon_hunting_rifle") == 0
		|| strcmp(cls, "weapon_sniper_military") == 0
		|| strcmp(cls, "weapon_sniper_scout") == 0
		|| strcmp(cls, "weapon_sniper_awp") == 0)
	{
		precTier = PREC_SNIPER;
	}
	else if (strcmp(cls, "weapon_rifle_ak47") == 0 || strcmp(cls, "weapon_rifle_m60") == 0)
	{
		isFullAuto = true;
		precTier   = PREC_HEAVY_AUTO;
	}
	else if (strcmp(cls, "weapon_rifle") == 0 || strcmp(cls, "weapon_rifle_sg552") == 0)
	{
		isFullAuto = true;
		precTier   = PREC_PRECISION_RIFLE;
	}
	else if (strcmp(cls, "weapon_rifle_desert") == 0 || strcmp(cls, "weapon_pistol_magnum") == 0)
	{
		precTier = PREC_PRECISION_RIFLE;
	}
	else if (strcmp(cls, "weapon_smg") == 0
		|| strcmp(cls, "weapon_smg_silenced") == 0
		|| strcmp(cls, "weapon_smg_mp5") == 0)
	{
		isFullAuto = true;
		precTier   = PREC_SMG;
	}

	g_bCbtWpnCacheValid[bot]  = true;
	g_bCbtWpnIsMelee[bot]     = isMelee;
	g_bCbtWpnIsShotgun[bot]   = isShotgun;
	g_bCbtWpnIsFullAuto[bot]  = isFullAuto;
	g_bCbtWpnIsExplosive[bot] = isExplosive;
	g_iCbtWpnPrecTier[bot]    = precTier;
	return true;
}

// Smart Primary vs Close-Range Melee Manager:
//   - Draws melee/chainsaw ONLY when real non-Boomer/non-Tank threats are in close melee reach (<= 125u, exit hysteresis 165u).
//   - In ALL other situations (normal travel, mid/long combat, Tank, Boomer, distant pin rescue, post-clear), switches cleanly to primary weapon!
void Combat_ManagePrimaryVsMelee(int bot, float now, float nearestCiDist, float nearNonBoomerSiDist, bool boomerNear, bool tankNear, bool calmWitchNear, bool pinDistant)
{
	if (!g_bCbtKeepPrimary || L4D_IsPlayerIncapacitated(bot))
	{
		g_bCbtWantMelee[bot] = false;
		return;
	}
	if (now < g_fCbtGunSwapCD[bot]) return;

	int activeWpn = GetEntPropEnt(bot, Prop_Send, "m_hActiveWeapon");
	int primary   = GetPlayerWeaponSlot(bot, 0);
	int secondary = GetPlayerWeaponSlot(bot, 1);
	if (activeWpn != primary && activeWpn != secondary) return; // Don't interrupt healing/grenade/item actions

	bool hasUsablePrimary = false;
	bool primaryIsGL = false;
	char pCls[40];
	pCls[0] = '\0';
	if (primary > MaxClients && IsValidEntity(primary))
	{
		GetEntityClassname(primary, pCls, sizeof(pCls));
		primaryIsGL = (strcmp(pCls, "weapon_grenade_launcher") == 0);
		int pClip = HasEntProp(primary, Prop_Send, "m_iClip1") ? GetEntProp(primary, Prop_Send, "m_iClip1") : 0;
		hasUsablePrimary = (strcmp(pCls, "weapon_rifle_m60") == 0)
			? (pClip > 0)
			: (pClip > 0 || L4D_GetReserveAmmo(bot, primary) > 0);
	}
	if (!hasUsablePrimary) return;

	bool hasMeleeSec = false;
	char sCls[40];
	sCls[0] = '\0';
	if (secondary > MaxClients && IsValidEntity(secondary))
	{
		GetEntityClassname(secondary, sCls, sizeof(sCls));
		if (strcmp(sCls, "weapon_melee") == 0)
		{
			hasMeleeSec = true;
		}
		else if (strcmp(sCls, "weapon_chainsaw") == 0)
		{
			int cClip = HasEntProp(secondary, Prop_Send, "m_iClip1") ? GetEntProp(secondary, Prop_Send, "m_iClip1") : 0;
			hasMeleeSec = (cClip > 0);
		}
	}

	bool holdingPrimary = (activeWpn == primary);
	bool holdingMelee   = (activeWpn == secondary && hasMeleeSec);

	float closeThreat = (nearestCiDist < nearNonBoomerSiDist) ? nearestCiDist : nearNonBoomerSiDist;
	bool emergencyGun = (boomerNear || tankNear || pinDistant || g_bCbtKiteActive[bot] || g_bCombatKitingTank[bot] || g_bCombatChargingDodge[bot]);

	// Grenade Launcher close-quarters self-defense: allow secondary (melee or pistol) when enemy is inside safe blast range (< 235u)!
	if (primaryIsGL)
	{
		if (closeThreat <= 235.0 || pinDistant)
		{
			if (holdingPrimary && secondary > MaxClients && IsValidEntity(secondary) && sCls[0] != '\0')
			{
				g_fCbtAllowMeleeSwapUntil[bot] = now + 0.40;
				g_fCbtGunSwapCD[bot]           = now + 0.45;
				FakeClientCommand(bot, "use %s", sCls);
			}
		}
		else if (!holdingPrimary && closeThreat > 290.0 && now >= g_fCbtMeleeHoldUntil[bot])
		{
			g_fCbtGunSwapCD[bot] = now + 0.45;
			FakeClientCommand(bot, "use %s", pCls);
		}
		return;
	}

	bool wantMelee = false;
	if (hasMeleeSec && !emergencyGun && !calmWitchNear)
	{
		float thresh = holdingMelee ? 165.0 : 125.0;
		if (closeThreat <= thresh || (holdingMelee && now < g_fCbtMeleeHoldUntil[bot]))
		{
			wantMelee = true;
		}
	}
	g_bCbtWantMelee[bot] = wantMelee;

	if (wantMelee)
	{
		g_fCbtAllowMeleeSwapUntil[bot] = now + 0.45;
		if (!holdingMelee)
		{
			g_fCbtMeleeHoldUntil[bot] = now + 0.90;
			g_fCbtGunSwapCD[bot]      = now + 0.45;
			FakeClientCommand(bot, "use %s", sCls);
		}
		else if (closeThreat <= 135.0)
		{
			g_fCbtMeleeHoldUntil[bot] = now + 0.65;
		}
	}
	else if (!holdingPrimary)
	{
		// Not in close melee combat -> always keep primary weapon equipped!
		g_fCbtMeleeHoldUntil[bot] = 0.0;
		g_fCbtGunSwapCD[bot]      = now + 0.45;
		FakeClientCommand(bot, "use %s", pCls);
	}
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
	bool ciIsRiot[128], ciIsRush[128];
	float ciPos[128][3], ciVelTmp[3];
	int ent = -1;
	while ((ent = FindEntityByClassname(ent, "infected")) != -1 && ciCount < 128)
	{
		if (!IsValidEntity(ent)) continue;
		if (GetEntProp(ent, Prop_Data, "m_lifeState") != 0 || GetEntProp(ent, Prop_Data, "m_iHealth") <= 0) continue;
		GetEntPropVector(ent, Prop_Send, "m_vecOrigin", ciPos[ciCount]);
		ciIsRiot[ciCount] = BotAI_IsRiotInfected(ent);

		bool isRush = false;
		if (HasEntProp(ent, Prop_Send, "m_mobRush") && GetEntProp(ent, Prop_Send, "m_mobRush") != 0) isRush = true;
		else if (HasEntProp(ent, Prop_Data, "m_vecAbsVelocity"))
		{
			GetEntPropVector(ent, Prop_Data, "m_vecAbsVelocity", ciVelTmp);
			if ((ciVelTmp[0] * ciVelTmp[0] + ciVelTmp[1] * ciVelTmp[1]) >= 14400.0) isRush = true; // >= 120 u/s
		}
		ciIsRush[ciCount] = isRush;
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
	int siEnts[MAXPLAYERS + 1], siClass[MAXPLAYERS + 1], siVictim[MAXPLAYERS + 1], siCount = 0;
	bool siPinning[MAXPLAYERS + 1], siSpotted[MAXPLAYERS + 1], siBoomerNearSurv[MAXPLAYERS + 1], siCharging[MAXPLAYERS + 1];
	float siOrig[MAXPLAYERS + 1][3];
	for (int si = 1; si <= MaxClients; si++)
	{
		if (!IsClientInGame(si) || GetClientTeam(si) != TEAM_INFECTED || !IsPlayerAlive(si)) continue;
		if (GetEntProp(si, Prop_Send, "m_isGhost") != 0) continue;

		int zClass = GetEntProp(si, Prop_Send, "m_zombieClass");
		int vic    = BotAI_GetPinnedVictim(si);
		GetClientAbsOrigin(si, siOrig[siCount]);
		siEnts[siCount]           = si;
		siClass[siCount]          = zClass;
		siVictim[siCount]         = vic;
		siPinning[siCount]        = (vic > 0);
		siSpotted[siCount]        = Combat_IsSpottedBySquad(si);
		siBoomerNearSurv[siCount] = (zClass == ZOMBIE_BOOMER && BotAI_IsAnySurvivorCloseTo(siOrig[siCount], g_fCbtBoomerSafe));
		siCharging[siCount]       = (zClass == ZOMBIE_CHARGER && Combat_IsChargerCharging(si));
		siCount++;
	}

	bool rearGuardActive = (g_bHordeActive || now < g_fPostTriggerAlertUntil);
	float botPos[3], botEye[3], botAng[3], aimPos[3], approxAim[3], victimPos[3];

	for (int bot = 1; bot <= MaxClients; bot++)
	{
		g_iCbtHoldBoomerRef[bot] = INVALID_ENT_REFERENCE;

		if (!Combat_IsCapableBot(bot) || g_bWitchCrowning[bot])
		{
			g_iCombatTargetKind[bot]    = TGT_NONE;
			g_iCbtTargetRef[bot]        = INVALID_ENT_REFERENCE;
			g_bCbtSmoothInit[bot]       = false;
			g_iCbtCloseCommonCount[bot] = 0;
			continue;
		}

		GetClientAbsOrigin(bot, botPos);
		GetClientEyePosition(bot, botEye);
		GetClientEyeAngles(bot, botAng);

		// Refresh cached nearest-common distance & close-swarm count for this bot!
		float nearestCiSqr = 99999999.0;
		int closeCiCnt = 0;
		for (int c = 0; c < ciCount; c++)
		{
			float dSqr = GetVectorDistance(botPos, ciPos[c], true);
			if (dSqr < nearestCiSqr) nearestCiSqr = dSqr;
			if (dSqr <= 9025.0) closeCiCnt++; // <= 95u
		}
		g_fBotNearestCommonDistSqr[bot] = nearestCiSqr;
		g_fBotNearestCommonTime[bot]    = now;
		g_iCbtCloseCommonCount[bot]     = closeCiCnt;

		// Pre-scan nearby SI/Boomer/Tank/pin context for smart close-range melee vs primary weapon selection
		bool isIncap = L4D_IsPlayerIncapacitated(bot);
		float nearNonBoomerSiDist = 999999.0;
		bool boomerNear = false;
		bool tankNear   = false;
		bool pinDistant = false;
		for (int idx = 0; idx < siCount; idx++)
		{
			float dSi = GetVectorDistance(botPos, siOrig[idx]);
			int zc = siClass[idx];
			if (zc == ZOMBIE_TANK && dSi <= 520.0) tankNear = true;
			else if (zc == ZOMBIE_BOOMER && dSi <= 190.0) boomerNear = true;
			else if (zc != ZOMBIE_TANK && zc != ZOMBIE_BOOMER && dSi < nearNonBoomerSiDist) nearNonBoomerSiDist = dSi;
			if (siPinning[idx] && siVictim[idx] > 0 && siVictim[idx] != bot && dSi <= g_fCbtPinRange)
			{
				GetClientAbsOrigin(siVictim[idx], victimPos);
				if (GetVectorDistance(botPos, victimPos) > 92.0) pinDistant = true;
			}
		}
		float nearestCiDist = (nearestCiSqr < 99999990.0) ? SquareRoot(nearestCiSqr) : 999999.0;
		bool calmWitchNear = (g_bWitchStealth[bot] || Witch_WouldBlastDisturbCalm(botPos, 240.0));
		Combat_ManagePrimaryVsMelee(bot, now, nearestCiDist, nearNonBoomerSiDist, boomerNear, tankNear, calmWitchNear, pinDistant);

		float effSIHear = rearGuardActive ? 620.0 : g_fCbtHearRange;
		float effCIHear = rearGuardActive ? 420.0 : g_fCbtHearRange;
		if (effSIHear < g_fCbtHearRange) effSIHear = g_fCbtHearRange;
		if (effCIHear < g_fCbtHearRange) effCIHear = g_fCbtHearRange;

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
			int vic    = siVictim[idx];
			bool isPinning = siPinning[idx];
			float approxDist = GetVectorDistance(botPos, siOrig[idx]);

			// Gun-first pinned teammate rescue + immediate close-range shove + Smoker tongue cutting!
			if (isPinning && vic > 0 && vic != bot)
			{
				GetClientAbsOrigin(vic, victimPos);
				float victimDist = GetVectorDistance(botPos, victimPos);

				// Case 1A: Teammate is right next to us within immediate shove reach (<= 92u, standing bots only!)
				if (!isIncap && victimDist <= 92.0 && (zClass == ZOMBIE_SMOKER || zClass == ZOMBIE_HUNTER || zClass == ZOMBIE_JOCKEY))
				{
					float vAim[3];
					vAim = victimPos;
					vAim[2] += 40.0;
					if (BotAI_HasSightLOS(bot, botEye, vAim, vic))
					{
						float sScore = SCORE_SHOVE_PIN - victimDist;
						if (sScore > bestScore)
						{
							bestScore  = sScore;
							bestEnt    = vic;
							bestKind   = TGT_SHOVE_VICTIM;
							bestUrgent = true;
							bestAimPos = vAim;
						}
						continue;
					}
				}

				// Case 1B: Outside shove reach (> 92u or Charger) -> switch from melee/GL to a safe firearm immediately and shoot attacker or Smoker tongue!
				if (!isIncap && (isMelee || isExplosive) && victimDist > 92.0)
				{
					Combat_SwitchBotToGun(bot, isExplosive);
				}

				if (approxDist <= g_fCbtPinRange && (!isMelee || approxDist <= 150.0)
					&& BotAI_GetVisibleAimPoint(bot, botEye, si, TGT_SI, aimPos))
				{
					float dist = GetVectorDistance(botPos, aimPos);
					if (!(isExplosive && (dist < 240.0 || BotAI_IsAnySurvivorCloseTo(aimPos, 220.0))))
					{
						float pScore = SCORE_PIN_SI - dist;
						if (si == prevEnt) pScore += 180.0;
						if (pScore > bestScore)
						{
							bestScore  = pScore;
							bestEnt    = si;
							bestKind   = TGT_PIN_SI;
							bestUrgent = true;
							bestAimPos = aimPos;
						}
					}
					continue;
				}

				// Case 1C: Smoker itself is behind cover, but its tongue strand is visible -> cut the tongue with bullets immediately!
				if (zClass == ZOMBIE_SMOKER && !isMelee && !isExplosive && victimDist <= g_fCbtPinRange)
				{
					float tonguePt[3];
					if (Combat_GetVisibleSmokerTonguePoint(bot, botEye, si, vic, tonguePt))
					{
						float tDist = GetVectorDistance(botPos, tonguePt);
						float tScore = SCORE_SMOKER_TONGUE - tDist;
						if (si == prevEnt) tScore += 180.0;
						if (tScore > bestScore)
						{
							bestScore  = tScore;
							bestEnt    = si;
							bestKind   = TGT_SMOKER_TONGUE;
							bestUrgent = true;
							bestAimPos = tonguePt;
						}
					}
				}
				continue;
			}

			if (isMelee && approxDist > 150.0) continue;

			float maxDist = (zClass == ZOMBIE_TANK) ? 1200.0 : g_fCbtSIRange;
			if (approxDist > maxDist) continue;

			bool squadSpotted = siSpotted[idx];
			bool isCharging   = siCharging[idx];
			float vipDist = 999999.0;
			int coverUrg = Combat_GetTeammateCoverUrgency(bot, siOrig[idx], vipDist);

			// Early cheap human-perception gate BEFORE expensive 2~4x TraceRay!
			approxAim[0] = siOrig[idx][0];
			approxAim[1] = siOrig[idx][1];
			approxAim[2] = siOrig[idx][2] + 44.0;
			bool perceived = (si == prevEnt
				|| si == lastAtkEnt
				|| squadSpotted
				|| (isCharging && approxDist <= 780.0)
				|| coverUrg >= 3
				|| zClass == ZOMBIE_TANK
				|| approxDist <= effSIHear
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
			if (si != prevEnt && si != lastAtkEnt && !squadSpotted && !(isCharging && dist <= 780.0) && coverUrg < 3
				&& zClass != ZOMBIE_TANK && dist > effSIHear
				&& !BotAI_IsInHumanFOV(botEye, botAng, aimPos, g_fCbtHumanFov))
			{
				continue;
			}

			int kind = TGT_SI;
			bool isUrg = false;
			float score = 0.0;

			if ((zClass == ZOMBIE_HUNTER || zClass == ZOMBIE_JOCKEY) && dist <= 135.0 && Combat_IsLeapingSI(si, zClass))
			{
				kind  = TGT_LEAP_SI;
				isUrg = true;
				score = SCORE_LEAP_SI - dist;
			}
			else if (zClass == ZOMBIE_BOOMER)
			{
				if (dist <= 135.0)
				{
					kind  = TGT_BOOMER_SHV;
					isUrg = true;
					score = SCORE_BOOMER_SHOVE - dist;
				}
				else
				{
					kind  = TGT_SI;
					score = SCORE_BOOMER_DIST - dist;
				}
			}
			else if (zClass == ZOMBIE_TANK)
			{
				kind  = TGT_TANK;
				score = SCORE_TANK_BASE - dist;
				if (dist <= 650.0) score += 400.0;
				if (dist <= 400.0) score += 400.0;
				isUrg = (dist <= 450.0);
			}
			else
			{
				kind  = TGT_SI;
				score = isCharging ? (SCORE_CHARGER_CHARGE - dist) : (SCORE_SI_BASE - dist);
				if (squadSpotted) score += 600.0;
				if (isCharging) isUrg = true;
				if (coverUrg >= 6)
				{
					score += 800.0;
					isUrg = true;
				}
				else if (coverUrg >= 4)
				{
					score += 450.0;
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
		if (!isMelee && !isExplosive && bestScore < SCORE_TANK_ROCK)
		{
			for (int r = 0; r < rockCount; r++)
			{
				float dist = GetVectorDistance(botPos, rockPos[r]);
				if (dist > 1250.0) continue;
				float score = SCORE_TANK_ROCK - dist;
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
		if (bestScore < SCORE_ENRAGED_WITCH)
		{
			for (int w = 0; w < witchCount; w++)
			{
				float dist = GetVectorDistance(botPos, witchPos[w]);
				if ((isMelee && dist > 140.0) || dist > 1000.0) continue;
				float score = SCORE_ENRAGED_WITCH - dist;
				if (score <= bestScore) continue;
				if (!BotAI_GetVisibleAimPoint(bot, botEye, witchEnts[w], TGT_WITCH, aimPos)) continue;
				if (isExplosive && (dist < 240.0 || BotAI_IsAnySurvivorCloseTo(aimPos, 220.0))) continue;

				bestScore  = score;
				bestEnt    = witchEnts[w];
				bestKind   = TGT_WITCH;
				bestUrgent = (dist <= 350.0);
				bestAimPos = aimPos;
			}
		}

		// 4. Common Infected (Human Real Vision + Close Hearing + Active VIP/Teammate Fire Cover + Riot Flank!)
		// Skip entire common scan if we already hold a top-tier Pin/Leap/Boomer-Shove/Rock target!
		if (bestScore < SCORE_TANK_ROCK)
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

				bool isJustShoved = (g_iCbtJustShovedRef[bot] != INVALID_ENT_REFERENCE
					&& now < g_fCbtJustShovedUntil[bot]
					&& EntIndexToEntRef(ci) == g_iCbtJustShovedRef[bot]
					&& dist <= 210.0);
				bool selfClose = (isJustShoved || dist <= g_fCbtShoveDist + 25.0 || ci == lastAtkEnt);
				if (!selfClose && coverUrg == 0 && dist > g_fCbtCIRange) continue;
				// While actively catching up to a fast-moving human, skip non-urgent distant commons so bot doesn't spin 180 deg and backpedal at 135 u/s!
				if (g_bBotCatchingUp[bot] && !selfClose && coverUrg < 5 && dist > 260.0) continue;

				// Riot Infected pre-classification (cheap vector math BEFORE expensive LOS trace!)
				bool riotFrontBlocked = false;
				bool riotBackExposed  = false;
				if (g_bCbtRiotFlank && ciIsRiot[c] && !canDamageRiotFront)
				{
					float rFwd[3], rRight[3];
					float frontDot = BotAI_GetRiotFrontDot(ci, botPos, rFwd, rRight);
					if (frontDot >= -0.25)
					{
						if (isIncap || (dist > 280.0 && coverUrg < 4)) continue;
						riotFrontBlocked = true;
					}
					else
					{
						riotBackExposed = true;
					}
				}

				int kind = TGT_COMMON;
				bool isUrg = false;
				float score = SCORE_COMMON_BASE - dist;

				if (riotFrontBlocked)
				{
					kind = TGT_RIOT_FLANK;
					if (selfClose)
					{
						isUrg = true;
						score = (SCORE_SELF_CLOSE_CI - 80.0) - dist;
					}
					else if (coverUrg >= 6)
					{
						isUrg = true;
						score = ((coverUrg >= 7) ? (SCORE_COVER_VIP - 80.0) : (SCORE_COVER_BILED - 80.0)) - mateDist * 1.4 - dist * 0.2;
					}
					else if (coverUrg >= 4)
					{
						isUrg = (mateDist <= 180.0);
						score = ((coverUrg >= 5) ? (SCORE_COVER_T5 - 80.0) : (SCORE_COVER_T4 - 80.0)) - mateDist * 1.2 - dist * 0.2;
					}
					else
					{
						isUrg = (dist <= 130.0);
						score = (SCORE_COMMON_BASE - 100.0) - dist;
					}
				}
				else if (isJustShoved)
				{
					// Sticky follow-up kill lock: finish off the zombie we just shoved!
					kind  = TGT_CLOSE_CI;
					isUrg = true;
					score = SCORE_SELF_SHOVED_CI - dist;
				}
				else if (selfClose)
				{
					kind  = TGT_CLOSE_CI;
					isUrg = true;
					score = SCORE_SELF_CLOSE_CI - dist;
				}
				else if (coverUrg == 7)
				{
					kind  = TGT_COVER_CI;
					isUrg = (mateDist <= 220.0);
					score = SCORE_COVER_VIP - mateDist * 1.5 - dist * 0.2;
				}
				else if (coverUrg == 6)
				{
					kind  = TGT_COVER_CI;
					isUrg = true;
					score = SCORE_COVER_BILED - mateDist * 1.4 - dist * 0.2;
				}
				else if (coverUrg == 5)
				{
					kind  = TGT_COVER_CI;
					isUrg = true;
					score = SCORE_COVER_T5 - mateDist * 1.4 - dist * 0.2;
				}
				else if (coverUrg == 4)
				{
					kind  = TGT_COVER_CI;
					isUrg = (mateDist <= 180.0);
					score = SCORE_COVER_T4 - mateDist * 1.3 - dist * 0.2;
				}
				else if (coverUrg == 3)
				{
					kind  = TGT_COVER_CI;
					isUrg = (mateDist <= 150.0);
					score = SCORE_COVER_T3 - mateDist * 1.2 - dist * 0.2;
				}
				else if (coverUrg > 0)
				{
					kind  = TGT_COVER_CI;
					isUrg = (mateDist <= 135.0);
					score = ((coverUrg == 2) ? SCORE_COVER_T2 : SCORE_COVER_T1) - mateDist - dist * 0.25;
				}

				// Post-trigger / horde escape alert bonus: clear rushing zombies chasing the squad!
				bool rearRushAlert = (rearGuardActive && dist <= effCIHear && ciIsRush[c]);
				if (rearRushAlert && kind == TGT_COMMON)
				{
					score += 420.0;
					if (dist <= 280.0) isUrg = true;
				}

				if (riotBackExposed)
				{
					score += 450.0;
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
					|| rearRushAlert
					|| dist <= g_fCbtHearRange
					|| BotAI_IsInHumanFOV(botEye, botAng, approxAim, g_fCbtHumanFov + 6.0));
				if (!perceived) continue;

				// Strict unobstructed visual LOS (never see/lock through walls, doors, trucks, or props!)
				if (!BotAI_GetVisibleAimPoint(bot, botEye, ci, TGT_COMMON, aimPos)) continue;

				if (ci != prevEnt && !selfClose && coverUrg == 0 && !rearRushAlert && dist > g_fCbtHearRange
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
					if (bestKind == TGT_PIN_SI || bestKind == TGT_SMOKER_TONGUE || bestKind == TGT_SHOVE_VICTIM)
						delay = 0.0; // Zero latency on pinned teammate rescue!
					else if (bestUrgent)
						delay = (yawDiff > 70.0) ? (g_fCbtReactDelay * 0.45) : 0.0;
					else if (yawDiff > 55.0)
						delay = g_fCbtReactDelay;

					if (g_iCombatTargetKind[bot] == TGT_NONE) g_bCbtSmoothInit[bot] = false;

					g_iCbtTargetRef[bot]          = newRef;
					g_bCbtHasAimOff[bot]          = false;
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
			if (bestKind != TGT_ROCK && bestKind != TGT_SMOKER_TONGUE && bestKind != TGT_SHOVE_VICTIM)
			{
				float bOrig[3];
				if (BotAI_GetEntityOriginSafe(bestEnt, bOrig))
				{
					g_fCbtTargetAimOff[bot][0] = bestAimPos[0] - bOrig[0];
					g_fCbtTargetAimOff[bot][1] = bestAimPos[1] - bOrig[1];
					g_fCbtTargetAimOff[bot][2] = bestAimPos[2] - bOrig[2];
					g_bCbtHasAimOff[bot]       = true;
				}
			}
		}
		else
		{
			g_iCbtTargetRef[bot]        = INVALID_ENT_REFERENCE;
			g_iCombatTargetKind[bot]    = TGT_NONE;
			g_bCbtHasAimOff[bot]        = false;
			g_bCbtTargetUrgent[bot]     = false;
			g_bCbtLeapRollDone[bot]     = false;
			g_bCbtLeapWillDeadstop[bot] = false;
			g_bCbtSmoothInit[bot]       = false;
		}
	}

	return Plugin_Continue;
}

// ---- Active Charger Charge Sidestep Dodge (Top Movement Priority!) ----
void Combat_UpdateChargerDodge(int client, float now, const float botPos[3])
{
	if (!g_bCbtChargerDodge || g_bHazardEscaping[client] || L4D_IsPlayerIncapacitated(client)
		|| L4D_IsPlayerPinned(client) || L4D_IsPlayerHangingFromLedge(client) || GetEntityMoveType(client) == MOVETYPE_LADDER)
	{
		g_fCbtDodgeUntil[client] = 0.0;
		return;
	}

	if (now < g_fCbtNextDodgeCheck[client]) return;
	g_fCbtNextDodgeCheck[client] = now + 0.05;

	float cPos[3], cVel[3], cAng[3], cChest[3], botChest[3];
	botChest = botPos; botChest[2] += 36.0;

	int threatCharger = 0;
	float bestAlong = 999999.0;
	float bestLat = 0.0;
	float bestCRight[2];

	for (int i = 1; i <= MaxClients; i++)
	{
		if (!Combat_IsChargerCharging(i)) continue;

		GetClientAbsOrigin(i, cPos);
		if (FloatAbs(botPos[2] - cPos[2]) > 96.0) continue;

		GetEntPropVector(i, Prop_Data, "m_vecVelocity", cVel);
		float spdXY = SquareRoot(cVel[0] * cVel[0] + cVel[1] * cVel[1]);

		float fx, fy;
		if (spdXY >= 160.0)
		{
			fx = cVel[0] / spdXY;
			fy = cVel[1] / spdXY;
		}
		else
		{
			GetClientEyeAngles(i, cAng);
			cAng[0] = 0.0; cAng[2] = 0.0;
			float tmpFwd[3];
			GetAngleVectors(cAng, tmpFwd, NULL_VECTOR, NULL_VECTOR);
			fx = tmpFwd[0];
			fy = tmpFwd[1];
		}

		float rx = fy;
		float ry = -fx;

		float dx = botPos[0] - cPos[0];
		float dy = botPos[1] - cPos[1];
		float along = dx * fx + dy * fy;
		float lat   = dx * rx + dy * ry;

		if (along < -20.0 || along > 780.0 || FloatAbs(lat) > 120.0) continue;

		cChest = cPos; cChest[2] += 36.0;
		if (!BotAI_HasWorldLOS(i, cChest, botChest)) continue;

		if (along < bestAlong)
		{
			bestAlong     = along;
			bestLat       = lat;
			bestCRight[0] = rx;
			bestCRight[1] = ry;
			threatCharger = i;
		}
	}

	if (threatCharger <= 0)
	{
		return;
	}

	float prefSign = (bestLat >= 0.0) ? 1.0 : -1.0;
	if (FloatAbs(bestLat) < 8.0) prefSign = ((client % 2) == 0) ? 1.0 : -1.0;

	float baseSideRad = ArcTangent2(bestCRight[1] * prefSign, bestCRight[0] * prefSign);
	static const float dOffs[6] = { 0.0, 22.0, -22.0, 180.0, 158.0, -158.0 };

	float bestScore = -999999.0;
	float bestDir[2];
	bool found = false;

	for (int k = 0; k < 6; k++)
	{
		float rad = baseSideRad + DegToRad(dOffs[k]);
		float dir[2];
		dir[0] = Cosine(rad);
		dir[1] = Sine(rad);

		// Verify hull clearance AND solid floor so bots NEVER dodge off bridges/cliffs into a death-charge drop!
		if (!BotAI_IsSafeLateralStep(client, botPos, dir, 64.0)) continue;

		float clearDist = 64.0;
		if (BotAI_IsSafeLateralStep(client, botPos, dir, 120.0)) clearDist = 120.0;

		float probe[3];
		probe[0] = botPos[0] + dir[0] * 80.0;
		probe[1] = botPos[1] + dir[1] * 80.0;
		probe[2] = botPos[2];

		float score = clearDist * 2.5;
		if (k < 3) score += 160.0; // Prefer moving further away from the Charger's centerline
		if (k == 0 || k == 3) score += 45.0; // Pure perpendicular is fastest exit from charge corridor
		if (BotAI_IsHazardNear(probe, 10000.0)) score -= 500.0;

		if (score > bestScore)
		{
			bestScore  = score;
			bestDir[0] = dir[0];
			bestDir[1] = dir[1];
			found      = true;
		}
	}

	if (found)
	{
		bool wasDodging = (now < g_fCbtDodgeUntil[client]);
		g_fCbtDodgeDir[client][0] = bestDir[0];
		g_fCbtDodgeDir[client][1] = bestDir[1];
		g_fCbtDodgeUntil[client]  = now + 0.35;
		if (!wasDodging)
		{
			// Cancel any active BOT_CMD_MOVE so it never fights the sidestep dodge!
			BotAI_SafeResetBotMove(client, MOD_DODGE);
		}
	}
}

bool Combat_ApplyChargerDodge(int client, float now, int &buttons, float vel[3], const float angles[3])
{
	if (now >= g_fCbtDodgeUntil[client]) return false;

	BotAI_SetWorldMoveDir(angles, g_fCbtDodgeDir[client][0], g_fCbtDodgeDir[client][1], 250.0, vel);
	buttons &= ~IN_DUCK;
	g_bCombatChargingDodge[client] = true;
	g_bBotDirectStrafe[client]     = true;
	return true;
}

// Bounded NavMesh BFS escape when direct Tank-kiting rays hit walls/corners: smoothly navigates doorways, stairs & loops!
bool Combat_FindTankNavRetreatGoal(const float botPos[3], const float tankPos[3], float outGoal[3])
{
	Address startArea = L4D_GetNearestNavArea(botPos, 180.0, false, false, false, TEAM_SURVIVOR);
	if (startArea == Address_Null) return false;

	if (g_hCbtTankAdj == null) g_hCbtTankAdj = new ArrayList();

	float curTankDist = GetVectorDistance(botPos, tankPos);

	const int MAX_DEPTH   = 6;
	const int MAX_VISITED = 36;
	Address qArea[MAX_VISITED];
	int     qDepth[MAX_VISITED];
	Address visited[MAX_VISITED];

	qArea[0]   = startArea;
	qDepth[0]  = 0;
	visited[0] = startArea;
	int qTail  = 1;
	int vCount = 1;
	int head   = 0;

	bool found = false;
	float bestScore = -999999.0;
	float bestPos[3];

	while (head < qTail)
	{
		Address cur = qArea[head];
		int depth   = qDepth[head];
		head++;

		if (depth >= MAX_DEPTH || vCount >= MAX_VISITED)
		{
			// Terminal evaluation only when depth >= 2
			if (depth >= 2 && !L4D_NavArea_IsBlocked(cur, TEAM_SURVIVOR, false) && !Hazard_IsNavAreaDamaging(cur))
			{
				float aPos[3];
				L4D_GetNavAreaCenter(cur, aPos);
				float dTank = GetVectorDistance(aPos, tankPos);
				float dBot  = GetVectorDistance(aPos, botPos);
				if (dBot >= 120.0 && dTank > (curTankDist + 40.0))
				{
					float score = dTank * 2.2 - dBot * 0.25;
					if (BotAI_IsHazardNear(aPos, 15625.0)) score -= 900.0;
					if (score > bestScore)
					{
						bestScore = score;
						bestPos   = aPos;
						found     = true;
					}
				}
			}
			continue;
		}

		// Expand all 4 directions ONCE, counting open exits & pushing new neighbors in the same pass!
		int exits = 0;
		for (int dir = 0; dir < 4; dir++)
		{
			g_hCbtTankAdj.Clear();
			L4D_NavArea_GetAdjacentAreas(cur, dir, g_hCbtTankAdj);
			int cnt = g_hCbtTankAdj.Length;
			if (cnt > 0) exits++;

			for (int k = 0; k < cnt; k++)
			{
				if (vCount >= MAX_VISITED) break;
				Address nxt = g_hCbtTankAdj.Get(k);
				if (nxt == Address_Null) continue;

				bool dup = false;
				for (int v = 0; v < vCount; v++)
				{
					if (visited[v] == nxt) { dup = true; break; }
				}
				if (dup || L4D_NavArea_IsBlocked(nxt, TEAM_SURVIVOR, false)) continue;
				if ((L4D_GetNavArea_AttributeFlags(nxt) & (NAV_BASE_CLIFF | NAV_BASE_OUTSIDE_WORLD | NAV_BASE_OBSTACLE_TOP)) != 0) continue;

				float nPos[3];
				L4D_GetNavAreaCenter(nxt, nPos);
				if (GetVectorDistance(nPos, tankPos) < 175.0 && curTankDist >= 190.0) continue;

				visited[vCount] = nxt;
				vCount++;
				qArea[qTail]  = nxt;
				qDepth[qTail] = depth + 1;
				qTail++;
			}
		}

		if (depth >= 2 && !L4D_NavArea_IsBlocked(cur, TEAM_SURVIVOR, false) && !Hazard_IsNavAreaDamaging(cur))
		{
			float aPos[3];
			L4D_GetNavAreaCenter(cur, aPos);
			float dTank = GetVectorDistance(aPos, tankPos);
			float dBot  = GetVectorDistance(aPos, botPos);

			if (dBot >= 120.0 && dTank > (curTankDist + 40.0))
			{
				float score = dTank * 2.2 + float(exits) * 65.0 - dBot * 0.25;
				bool hazNear = BotAI_IsHazardNear(aPos, 15625.0);
				if (hazNear) score -= 900.0;
				if (score > bestScore)
				{
					bestScore = score;
					bestPos   = aPos;
					found     = true;
				}
				// Early return if we already have a spacious safe exit far ahead of Tank
				if (depth >= 3 && !hazNear && exits >= 2 && dTank >= (curTankDist + 180.0) && dTank >= 450.0)
				{
					outGoal = bestPos;
					return true;
				}
			}
		}
	}

	if (found)
	{
		outGoal = bestPos;
		return true;
	}
	return false;
}

void Combat_UpdateTankKite(int client, float now, const float botPos[3], bool isMelee)
{
	if (!g_bCbtTankKite || g_bHazardEscaping[client] || g_bLadderClearing[client] || L4D_IsPlayerIncapacitated(client)
		|| GetEntityMoveType(client) == MOVETYPE_LADDER
		|| g_iCombatTargetKind[client] == TGT_PIN_SI || g_iCombatTargetKind[client] == TGT_SMOKER_TONGUE || g_iCombatTargetKind[client] == TGT_SHOVE_VICTIM)
	{
		g_bCbtKiteActive[client] = false;
		g_bCbtTankSprint[client] = false;
		return;
	}

	if (now < g_fCbtNextKiteUpdate[client]) return;
	g_fCbtNextKiteUpdate[client] = now + 0.08;

	int nearTank = 0;
	float nearDist = 999999.0;
	float nearTankPos[3], nearTankVel[3];

	for (int i = 1; i <= MaxClients; i++)
	{
		if (!IsClientInGame(i) || GetClientTeam(i) != TEAM_INFECTED || !IsPlayerAlive(i)) continue;
		if (GetEntProp(i, Prop_Send, "m_isGhost") != 0 || L4D_IsPlayerIncapacitated(i)) continue;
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
		g_bCbtKiteActive[client]       = false;
		g_bCbtTankSprint[client]       = false;
		g_bCbtHasNearTank[client]      = false;
		g_fCbtTankProgressTime[client] = 0.0;
		return;
	}
	g_bCbtHasNearTank[client] = true;
	g_fCbtNearTankPos[client] = nearTankPos;

	int effHp = GetClientHealth(client) + L4D_GetPlayerTempHealth(client);
	float effSafeDist = g_fCbtTankSafeDist + ((effHp < 40) ? 140.0 : 0.0);

	// Never stand in front of a Tank holding a melee/chainsaw — auto-swap back to firearm immediately!
	if (isMelee && nearDist < (effSafeDist + 160.0))
	{
		Combat_SwitchBotToGun(client);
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
	bool mustRetreat = (nearDist < effSafeDist);
	bool preKite     = (nearDist < (effSafeDist + 160.0) && tankApproachSpeed > 65.0);

	if (!mustRetreat && !preKite)
	{
		g_bCbtKiteActive[client] = false;
		g_bCbtTankSprint[client] = false;
		g_fCbtTankProgressTime[client] = 0.0;
		return;
	}

	// True Shoot-While-Kiting + Micro Punch-Avoidance Burst:
	// From 195u..effSafeDist, bots ALWAYS keep aiming & firing at the Tank while back-strafing / diagonal-kiting away!
	// Only when the Tank enters imminent punch reach (< 195u, or < 235u charging fast) do we trigger a brief
	// <= 0.95s forward sprint burst (followed by a 0.75s shoot-back window unless Tank is literally < 130u mid-punch)!
	if (g_bCbtTankSprint[client])
	{
		bool burstExpired = (now >= g_fCbtTankSprintUntil[client] && nearDist >= 130.0);
		if (burstExpired || nearDist >= 255.0 || (tankApproachSpeed < 30.0 && nearDist >= 195.0))
		{
			g_bCbtTankSprint[client]   = false;
			g_fCbtTankSprintCD[client] = now + 0.75;
		}
	}
	else if (nearDist < 130.0 || (now >= g_fCbtTankSprintCD[client] && (nearDist < 195.0 || (nearDist < 235.0 && tankApproachSpeed > 130.0))))
	{
		g_bCbtTankSprint[client]      = true;
		g_fCbtTankSprintUntil[client] = now + 0.95;
	}

	// Track whether our local vector steering is making real distance (detect corner traps quickly!)
	if (g_fCbtTankProgressTime[client] <= 0.0 || GetVectorDistance(botPos, g_fCbtTankLastPos[client]) >= 24.0)
	{
		g_fCbtTankLastPos[client]      = botPos;
		g_fCbtTankProgressTime[client] = now;
	}

	if (g_iCbtTankKiteSide[client] != 1 && g_iCbtTankKiteSide[client] != -1)
	{
		g_iCbtTankKiteSide[client] = (client % 2 == 0) ? 1 : -1;
	}
	float sideF = float(g_iCbtTankKiteSide[client]);

	static const float kOffsets[13] = { 0.0, 25.0, -25.0, 50.0, -50.0, 75.0, -75.0, 100.0, -100.0, 125.0, -125.0, 150.0, -150.0 };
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
	float bestClearDist = 0.0;

	for (int k = 0; k < 13; k++)
	{
		float offDeg = kOffsets[k] * sideF;
		float rad = baseRad + DegToRad(offDeg);
		float dirX = Cosine(rad);
		float dirY = Sine(rad);

		float endPos[3];
		endPos[0] = startPos[0] + dirX * 280.0;
		endPos[1] = startPos[1] + dirY * 280.0;
		endPos[2] = startPos[2];

		TR_TraceHullFilter(startPos, endPos, kMins, kMaxs, MASK_PLAYERSOLID, BotAI_TraceFilter_SightBlockers, client);
		float frac = TR_DidHit() ? TR_GetFraction() : 1.0;

		float clearDist = frac * 280.0;
		if (clearDist < 68.0) continue;

		// Verify continuous solid floor + walkable NavMesh along retreat step (36u, 72u & far step)
		// so bots NEVER back off rooftops, balconies, or parapet edges while kiting a Tank!
		float flDist = (clearDist < 108.0) ? (clearDist * 0.80) : 108.0;
		if (BotAI_HasLedgeDropAhead(client, botPos, dirX, dirY, 36.0, 52.0, true)) continue;
		if (flDist >= 64.0 && BotAI_HasLedgeDropAhead(client, botPos, dirX, dirY, flDist * 0.65, 54.0, true)) continue;
		if (BotAI_HasLedgeDropAhead(client, botPos, dirX, dirY, flDist, 54.0, true)) continue;

		float awayDot = dirX * awayX + dirY * awayY;
		float score = clearDist * 2.6 + awayDot * 380.0;

		// Slight bias to keep circling consistently around pillars/cars on chosen side
		if (kOffsets[k] > 0.0) score += 65.0;

		// While shooting-and-retreating (195~520u), prefer open diagonal strafe angles (+/-25..55 deg)
		// to keep higher lateral speed with less backpedal slowdown while pouring continuous fire into the Tank!
		if (!g_bCbtTankSprint[client] && nearDist >= 195.0 && nearDist <= 520.0 && FloatAbs(kOffsets[k]) >= 22.0 && FloatAbs(kOffsets[k]) <= 55.0)
		{
			score += 85.0;
		}

		// When Tank is lunging right in our face (< 195u), bias slightly lateral (+/-50 deg) to juke the punch hitbox!
		if (nearDist < 195.0 && FloatAbs(kOffsets[k]) >= 40.0 && FloatAbs(kOffsets[k]) <= 80.0)
		{
			score += 130.0;
		}

		float probePos[3];
		probePos[0] = botPos[0] + dirX * 115.0;
		probePos[1] = botPos[1] + dirY * 115.0;
		probePos[2] = botPos[2];

		if (BotAI_IsHazardNear(probePos, 15625.0)) // Avoid BOTH fire (inferno) AND Spitter acid (insect_swarm) within 125u!
		{
			score -= 850.0;
		}
		if (g_bAvoidFireline && nearDist > 260.0 && BotAI_IsPointInHumanFireLine(0, probePos, 46.0, 320.0, true))
		{
			score -= 220.0;
		}

		if (score > bestScore)
		{
			bestScore     = score;
			bestDirX      = dirX;
			bestDirY      = dirY;
			bestOffset    = kOffsets[k];
			bestClearDist = clearDist;
		}
	}

	// If backed into a dead-end wall/corner (poor clearDist OR stalled for 0.70s), switch to multi-hop NavMesh BFS escape!
	bool stalledInCorner = ((now - g_fCbtTankProgressTime[client]) >= 0.70);
	if ((bestScore <= -99999.0 || bestClearDist < 105.0 || stalledInCorner) && now >= g_fCbtTankNavUntil[client])
	{
		float navGoal[3];
		if (Combat_FindTankNavRetreatGoal(botPos, nearTankPos, navGoal))
		{
			g_fCbtTankNavUntil[client]     = now + 1.15;
			g_fCbtTankProgressTime[client] = now;
			g_bCbtKiteActive[client]       = true;
			L4D2_CommandABot(client, 0, BOT_CMD_MOVE, navGoal);
			return;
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

	bool wasActive = g_bCbtKiteActive[client];
	g_fCbtKiteMoveDir[client][0] = bestDirX;
	g_fCbtKiteMoveDir[client][1] = bestDirY;
	g_bCbtKiteActive[client]     = true;
	if (!wasActive && now >= g_fCbtTankNavUntil[client])
	{
		BotAI_SafeResetBotMove(client, MOD_TANK_KITE);
	}
}

bool Combat_ApplyTankKiteMove(int client, float now, int &buttons, float vel[3], float angles[3])
{
	if (!g_bCbtKiteActive[client] || g_bCombatFlankingRiot[client] || g_bCombatChargingDodge[client]) return false;

	g_bCombatKitingTank[client] = true;
	buttons &= ~IN_DUCK;

	// If NavMesh BFS escape is currently steering the bot through a doorway/around a corner, let BOT_CMD_MOVE navigate cleanly!
	if (now < g_fCbtTankNavUntil[client])
	{
		return true;
	}

	// Emergency Forward-Sprint Tier: turn & run FORWARD at full 220 u/s (strictly outruns 210 u/s Tank with zero backpedal penalty!)
	if (g_bCbtTankSprint[client])
	{
		float runYaw = RadToDeg(ArcTangent2(g_fCbtKiteMoveDir[client][1], g_fCbtKiteMoveDir[client][0]));
		angles[0] = 0.0;
		angles[1] = runYaw;
		angles[2] = 0.0;
		TeleportEntity(client, NULL_VECTOR, angles, NULL_VECTOR);
		g_bCbtSmoothInit[client] = false;

		vel[0] = 250.0;
		vel[1] = 0.0;
		buttons &= ~(IN_ATTACK | IN_JUMP);
		g_bBotDirectStrafe[client] = true;

		// Shove away any point-blank common blocking our Tank escape sprint!
		if ((now - g_fBotNearestCommonTime[client]) <= 0.25 && g_fBotNearestCommonDistSqr[client] <= 4900.0 && now >= g_fCbtNextShove[client])
		{
			buttons |= IN_ATTACK2;
			g_fCbtNextShove[client] = now + 0.85;
		}

		// If blocked against a rooftop parapet / railing / wall while sprinting away from Tank, NEVER blindly jump
		// (blindly hopping a parapet causes instant ledge hangs!). Immediately pivot to NavMesh BFS escape!
		float curVel[3];
		GetEntPropVector(client, Prop_Data, "m_vecVelocity", curVel);
		if ((curVel[0] * curVel[0] + curVel[1] * curVel[1]) < 4225.0 && (GetEntityFlags(client) & FL_ONGROUND) != 0 && now >= g_fCbtTankNavUntil[client] && g_bCbtHasNearTank[client])
		{
			float botPos[3], navGoal[3];
			GetClientAbsOrigin(client, botPos);
			if (Combat_FindTankNavRetreatGoal(botPos, g_fCbtNearTankPos[client], navGoal))
			{
				g_fCbtTankNavUntil[client]     = now + 1.15;
				g_fCbtTankProgressTime[client] = now;
				g_bCbtTankSprint[client]       = false;
				L4D2_CommandABot(client, 0, BOT_CMD_MOVE, navGoal);
			}
		}
		return true;
	}

	BotAI_SetWorldMoveDir(angles, g_fCbtKiteMoveDir[client][0], g_fCbtKiteMoveDir[client][1], 250.0, vel);
	buttons &= ~IN_JUMP;
	g_bBotDirectStrafe[client] = true;
	return true;
}

bool Combat_ApplyCombatMobility(int client, float now, int &buttons, float vel[3], float angles[3])
{
	if (Combat_ApplyChargerDodge(client, now, buttons, vel, angles)) return true;
	return Combat_ApplyTankKiteMove(client, now, buttons, vel, angles);
}

void Combat_DropTarget(int client, int &buttons)
{
	g_iCombatTargetKind[client] = TGT_NONE;
	g_iCbtTargetRef[client]     = INVALID_ENT_REFERENCE;
	g_bCbtHasAimOff[client]     = false;
	g_bCbtAimHead[client]       = false;
	g_bCbtSmoothInit[client]    = false;
	buttons &= ~IN_ATTACK;
}

bool Combat_OnPlayerRunCmd(int client, int &buttons, float vel[3], float angles[3])
{
	g_bCombatFlankingRiot[client]  = false;
	g_bCombatKitingTank[client]    = false;
	g_bCombatChargingDodge[client] = false;
	g_bCombatSteadyStance[client]  = false;
	if (!g_bCbtEnable) return false;

	// Staggered / turn-based reload runs even between targets so bots never reload simultaneously!
	bool reloadChanged = Combat_ApplyStaggeredReload(client, buttons);

	float now = GetGameTime();
	if (!Combat_IsCapableBot(client))
	{
		g_bCbtKiteActive[client]    = false;
		g_bCbtTankSprint[client]    = false;
		g_fCbtDodgeUntil[client]    = 0.0;
		g_iCombatTargetKind[client] = TGT_NONE;
		g_bCbtSmoothInit[client]    = false;
		return reloadChanged;
	}

	int activeWpn, precTier;
	bool isMelee, isShotgun, isFullAuto, isExplosive;
	bool hasWpn = Combat_GetWeaponInfo(client, activeWpn, isMelee, isShotgun, isFullAuto, isExplosive, precTier);

	float botPos[3];
	GetClientAbsOrigin(client, botPos);
	Combat_UpdateChargerDodge(client, now, botPos);
	Combat_UpdateTankKite(client, now, botPos, (hasWpn && isMelee));

	// Emergency forward sprint away from an imminent Tank punch takes priority over aiming backwards!
	if (g_bCbtKiteActive[client] && g_bCbtTankSprint[client] && now >= g_fCbtTankNavUntil[client] && now >= g_fCbtDodgeUntil[client])
	{
		Combat_ApplyTankKiteMove(client, now, buttons, vel, angles);
		return true;
	}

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

		bool moved = Combat_ApplyCombatMobility(client, now, buttons, vel, angles);
		return (reloadChanged || guardChanged || moved);
	}

	int targetEnt = EntRefToEntIndex(g_iCbtTargetRef[client]);
	bool targetDead = (targetEnt == INVALID_ENT_REFERENCE || !IsValidEntity(targetEnt));
	if (!targetDead)
	{
		if (targetEnt <= MaxClients)
		{
			if (!IsClientInGame(targetEnt) || !IsPlayerAlive(targetEnt)
				|| (GetClientTeam(targetEnt) == TEAM_INFECTED && GetEntProp(targetEnt, Prop_Send, "m_isGhost") != 0))
			{
				targetDead = true;
			}
		}
		else if (g_iCombatTargetKind[client] != TGT_ROCK)
		{
			if ((HasEntProp(targetEnt, Prop_Data, "m_lifeState") && GetEntProp(targetEnt, Prop_Data, "m_lifeState") != 0)
				|| (HasEntProp(targetEnt, Prop_Data, "m_iHealth") && GetEntProp(targetEnt, Prop_Data, "m_iHealth") <= 0))
			{
				targetDead = true;
			}
		}
	}
	if (targetDead)
	{
		bool hadAtk = ((buttons & IN_ATTACK) != 0);
		Combat_DropTarget(client, buttons);
		bool moved = Combat_ApplyCombatMobility(client, now, buttons, vel, angles);
		return (reloadChanged || moved || hadAtk);
	}

	float botEye[3];
	GetClientEyePosition(client, botEye);

	if (now < g_fCbtAcquireTime[client])
	{
		GetClientEyeAngles(client, g_fCbtSmoothAng[client]);
		g_fCbtSmoothAng[client][0] = BotAI_ClampFloat(BotAI_NormalizeAngle(g_fCbtSmoothAng[client][0]), -89.0, 89.0);
		g_fCbtSmoothAng[client][1] = BotAI_NormalizeAngle(g_fCbtSmoothAng[client][1]);
		g_fCbtSmoothAng[client][2] = 0.0;
		g_bCbtSmoothInit[client] = true;
		bool moved = Combat_ApplyCombatMobility(client, now, buttons, vel, angles);
		return (reloadChanged || moved);
	}

	int tgtKind = g_iCombatTargetKind[client];
	float aimPos[3];

	// LIVE anti-wallhack / anti-prelock LOS guard (with live Smoker tongue-point & shove-victim tracking!)
	if (tgtKind == TGT_SMOKER_TONGUE)
	{
		int vic = BotAI_GetPinnedVictim(targetEnt);
		if (vic <= 0)
		{
			bool hadAtk = ((buttons & IN_ATTACK) != 0);
			Combat_DropTarget(client, buttons);
			bool moved = Combat_ApplyCombatMobility(client, now, buttons, vel, angles);
			return (reloadChanged || moved || hadAtk);
		}
		if (now >= g_fCbtNextLiveLos[client])
		{
			g_fCbtNextLiveLos[client] = now + 0.04;
			if (!Combat_GetVisibleSmokerTonguePoint(client, botEye, targetEnt, vic, aimPos))
			{
				bool hadAtk = ((buttons & IN_ATTACK) != 0);
				Combat_DropTarget(client, buttons);
				bool moved = Combat_ApplyCombatMobility(client, now, buttons, vel, angles);
				return (reloadChanged || moved || hadAtk);
			}
			g_fCbtTargetAimPos[client] = aimPos;
		}
		else aimPos = g_fCbtTargetAimPos[client];
	}
	else if (tgtKind == TGT_SHOVE_VICTIM)
	{
		if (targetEnt <= 0 || targetEnt > MaxClients || !IsClientInGame(targetEnt) || !IsPlayerAlive(targetEnt) || !L4D_IsPlayerPinned(targetEnt))
		{
			bool hadAtk = ((buttons & IN_ATTACK) != 0);
			Combat_DropTarget(client, buttons);
			bool moved = Combat_ApplyCombatMobility(client, now, buttons, vel, angles);
			return (reloadChanged || moved || hadAtk);
		}
		GetClientAbsOrigin(targetEnt, aimPos);
		aimPos[2] += 40.0;
		g_fCbtTargetAimPos[client] = aimPos;
	}
	else if (now >= g_fCbtNextLiveLos[client])
	{
		g_fCbtNextLiveLos[client] = now + 0.04;
		float hintPos[3], tOrig[3];
		bool useHint = (g_bCbtHasAimOff[client] && tgtKind != TGT_ROCK && BotAI_GetEntityOriginSafe(targetEnt, tOrig));
		if (useHint)
		{
			hintPos[0] = tOrig[0] + g_fCbtTargetAimOff[client][0];
			hintPos[1] = tOrig[1] + g_fCbtTargetAimOff[client][1];
			hintPos[2] = tOrig[2] + g_fCbtTargetAimOff[client][2];
		}

		if (!BotAI_GetVisibleAimPointEx(client, botEye, targetEnt, tgtKind, aimPos, g_bCbtAimHead[client], useHint, hintPos))
		{
			bool hadAtk = ((buttons & IN_ATTACK) != 0);
			Combat_DropTarget(client, buttons);
			bool moved = Combat_ApplyCombatMobility(client, now, buttons, vel, angles);
			return (reloadChanged || moved || hadAtk);
		}
		g_fCbtTargetAimPos[client] = aimPos;
		if (tgtKind != TGT_ROCK && BotAI_GetEntityOriginSafe(targetEnt, tOrig))
		{
			g_fCbtTargetAimOff[client][0] = aimPos[0] - tOrig[0];
			g_fCbtTargetAimOff[client][1] = aimPos[1] - tOrig[1];
			g_fCbtTargetAimOff[client][2] = aimPos[2] - tOrig[2];
			g_bCbtHasAimOff[client]       = true;
		}
	}
	else
	{
		float tOrig[3];
		if (g_bCbtHasAimOff[client] && tgtKind != TGT_ROCK && BotAI_GetEntityOriginSafe(targetEnt, tOrig))
		{
			// Keep exact verified live hitbox offset (sitting/crawling/leaning/peeking) across all intermediate ticks!
			aimPos[0] = tOrig[0] + g_fCbtTargetAimOff[client][0];
			aimPos[1] = tOrig[1] + g_fCbtTargetAimOff[client][1];
			aimPos[2] = tOrig[2] + g_fCbtTargetAimOff[client][2];
		}
		else
		{
			bool okAim = g_bCbtAimHead[client]
				? BotAI_GetEntityHeadPoint(targetEnt, tgtKind, aimPos)
				: BotAI_GetEntityAimPoint(targetEnt, tgtKind, aimPos);
			if (!okAim)
			{
				bool hadAtk = ((buttons & IN_ATTACK) != 0);
				Combat_DropTarget(client, buttons);
				bool moved = Combat_ApplyCombatMobility(client, now, buttons, vel, angles);
				return (reloadChanged || moved || hadAtk);
			}
		}
	}

	float dist = GetVectorDistance(botPos, aimPos);

	float desiredAng[3];
	BotAI_GetAimAngles(botEye, aimPos, desiredAng);

	// Active Recoil Compensation ("压枪"): pull smoothly against Source Engine m_vecPunchAngle
	// so AK-47, M60, Snipers, Magnum & Rifles keep follow-up rounds laser-tight instead of climbing overhead!
	float punch[3] = { 0.0, 0.0, 0.0 };
	if (!isMelee && !isExplosive && tgtKind != TGT_SHOVE_VICTIM && HasEntProp(client, Prop_Send, "m_vecPunchAngle"))
	{
		GetEntPropVector(client, Prop_Send, "m_vecPunchAngle", punch);
		float recPitchScale = (precTier == PREC_SNIPER) ? 0.96 : 0.90;
		float recYawScale   = (precTier == PREC_SNIPER) ? 0.90 : 0.85;
		desiredAng[0] = BotAI_ClampFloat(desiredAng[0] - punch[0] * recPitchScale, -89.0, 89.0);
		desiredAng[1] = BotAI_NormalizeAngle(desiredAng[1] - punch[1] * recYawScale);
	}

	if (g_fCbtAimSway > 0.0 && precTier != PREC_SNIPER
		&& tgtKind != TGT_ROCK && tgtKind != TGT_PIN_SI && tgtKind != TGT_SMOKER_TONGUE && tgtKind != TGT_SHOVE_VICTIM)
	{
		float swayScale = ((GetEntityFlags(client) & FL_DUCKING) != 0) ? 0.45 : 1.0;
		// Scale angular sway down at mid/long range so lateral drift stays inside the target hitbox (~3-4u)
		// instead of orbiting outside a distant/sitting zombie's silhouette!
		float distSway = (dist <= 220.0) ? 1.0 : BotAI_ClampFloat(220.0 / dist, 0.22, 1.0);
		float effSway  = g_fCbtAimSway * swayScale * distSway;
		desiredAng[0] = BotAI_ClampFloat(desiredAng[0] + Cosine(now * 2.9 + float(client) * 1.3) * (effSway * 0.65), -89.0, 89.0);
		desiredAng[1] = BotAI_NormalizeAngle(desiredAng[1] + Sine(now * 3.4 + float(client) * 1.9) * effSway);
	}

	if (!g_bCbtSmoothInit[client])
	{
		GetClientEyeAngles(client, g_fCbtSmoothAng[client]);
		g_fCbtSmoothAng[client][0] = BotAI_ClampFloat(BotAI_NormalizeAngle(g_fCbtSmoothAng[client][0]), -89.0, 89.0);
		g_fCbtSmoothAng[client][1] = BotAI_NormalizeAngle(g_fCbtSmoothAng[client][1]);
		g_fCbtSmoothAng[client][2] = 0.0;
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

	// Preserve engine BOT_CMD_MOVE world travel direction when rotating yaw to shoot sideways/backwards
	// (enables true shoot-while-retreating during Tank NavMesh escape, post-trigger rear-guard & shotgun pin advance!)
	float origYaw = angles[1];
	float newYaw  = g_fCbtSmoothAng[client][1];
	if ((vel[0] * vel[0] + vel[1] * vel[1]) > 1.0 && FloatAbs(BotAI_NormalizeAngle(newYaw - origYaw)) > 2.0)
	{
		float oAng[3], nAng[3], oFwd[3], oRight[3], nFwd[3], nRight[3];
		oAng[0] = 0.0; oAng[1] = origYaw; oAng[2] = 0.0;
		nAng[0] = 0.0; nAng[1] = newYaw;  nAng[2] = 0.0;
		GetAngleVectors(oAng, oFwd, oRight, NULL_VECTOR);
		GetAngleVectors(nAng, nFwd, nRight, NULL_VECTOR);

		float wX = oFwd[0] * vel[0] + oRight[0] * vel[1];
		float wY = oFwd[1] * vel[0] + oRight[1] * vel[1];
		vel[0] = wX * nFwd[0]   + wY * nFwd[1];
		vel[1] = wX * nRight[0] + wY * nRight[1];
	}

	angles[0] = g_fCbtSmoothAng[client][0];
	angles[1] = newYaw;
	angles[2] = 0.0;
	TeleportEntity(client, NULL_VECTOR, g_fCbtSmoothAng[client], NULL_VECTOR);

	float remPitch = BotAI_NormalizeAngle(desiredAng[0] - g_fCbtSmoothAng[client][0]);
	float remYaw   = BotAI_NormalizeAngle(desiredAng[1] - g_fCbtSmoothAng[client][1]);
	float angError = SquareRoot(remPitch * remPitch + remYaw * remYaw);

	bool isReloading = (HasEntProp(activeWpn, Prop_Send, "m_bInReload") && GetEntProp(activeWpn, Prop_Send, "m_bInReload") != 0);
	int clip         = HasEntProp(activeWpn, Prop_Send, "m_iClip1") ? GetEntProp(activeWpn, Prop_Send, "m_iClip1") : -1;
	bool gunEmpty    = (!isMelee && clip == 0);

	// Close-range shove on pinned teammate (NEVER shoot teammate!)
	bool isIncap = L4D_IsPlayerIncapacitated(client);
	if (tgtKind == TGT_SHOVE_VICTIM)
	{
		buttons &= ~IN_ATTACK;
		if (!isIncap && now >= g_fCbtNextShove[client] && angError <= 35.0 && dist <= 98.0)
		{
			buttons |= IN_ATTACK2;
			g_fCbtNextShove[client] = now + 0.75;
		}
		Combat_ApplyCombatMobility(client, now, buttons, vel, angles);
		return true;
	}

	// Point-blank Shove
	bool wantShove = false;
	bool shoveCloseCommon = false;
	if (!isIncap && now >= g_fCbtNextShove[client] && angError <= 32.0)
	{
		if (tgtKind == TGT_BOOMER_SHV && dist <= 102.0)
			wantShove = true;
		else if (tgtKind == TGT_LEAP_SI && dist <= 135.0)
		{
			// Single per-leap probability roll (never re-rolled every tick!)
			if (!g_bCbtLeapRollDone[client])
			{
				g_bCbtLeapRollDone[client]     = true;
				g_bCbtLeapWillDeadstop[client] = (GetRandomInt(1, 100) <= g_iCbtDeadstop);
			}
			wantShove = g_bCbtLeapWillDeadstop[client];
		}
		else if (tgtKind == TGT_PIN_SI && dist <= 92.0)
		{
			int zClass = (targetEnt <= MaxClients) ? GetEntProp(targetEnt, Prop_Send, "m_zombieClass") : 0;
			if (zClass == ZOMBIE_SMOKER || zClass == ZOMBIE_JOCKEY || zClass == ZOMBIE_HUNTER) wantShove = true;
		}
		else if (tgtKind == TGT_CLOSE_CI && dist <= g_fCbtShoveDist)
		{
			bool justShovedThis = (g_iCbtJustShovedRef[client] == g_iCbtTargetRef[client] && now < g_fCbtJustShovedUntil[client]);
			if (isReloading || gunEmpty)
			{
				wantShove = true;
				shoveCloseCommon = true;
			}
			else if (!isMelee && !justShovedThis)
			{
				// Single common already in our sights at 67~88u -> shoot it dead immediately instead of wasting 0.65s shoving!
				// Shove when truly point-blank (<= 66u), swarmed by >= 2 commons, or turning from side/rear!
				if (dist <= 66.0 || g_iCbtCloseCommonCount[client] >= 2 || angError > 22.0)
				{
					wantShove = true;
					shoveCloseCommon = true;
				}
			}
		}
	}

	if (wantShove)
	{
		buttons &= ~IN_ATTACK;
		buttons |= IN_ATTACK2;
		g_fCbtNextShove[client] = now + (shoveCloseCommon ? 0.85 : 0.75);
		if (shoveCloseCommon)
		{
			g_iCbtJustShovedRef[client]   = g_iCbtTargetRef[client];
			g_fCbtJustShovedUntil[client] = now + 1.80;
		}
		Combat_ApplyCombatMobility(client, now, buttons, vel, angles);
		return true;
	}

	if (tgtKind == TGT_BOOMER_SHV || (isExplosive && (dist < 240.0 || BotAI_IsAnySurvivorCloseTo(aimPos, 220.0))))
	{
		buttons &= ~IN_ATTACK;
		Combat_ApplyCombatMobility(client, now, buttons, vel, angles);
		return true;
	}

	// Riot Infected Shove & Flank Behind Back:
	// Never waste regular bullets on bulletproof front armor — close in, shove (stagger/spin),
	// circle around shoulder to its unarmored 6 o'clock (with throttled wall/prop avoidance), then shoot its back to kill!
	if (g_bCbtRiotFlank && tgtKind == TGT_RIOT_FLANK)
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

				// Step 2: Close in to shove, OR circle around shoulder to its unarmored back (yield immediately to Charger Dodge & Tank Kite!)
				if (!Combat_ApplyChargerDodge(client, now, buttons, vel, angles)
					&& !Combat_ApplyTankKiteMove(client, now, buttons, vel, angles)
					&& !isIncap && !g_bHazardEscaping[client] && !g_bLadderClearing[client] && GetEntityMoveType(client) != MOVETYPE_LADDER && dist <= 300.0)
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

						// Throttled (0.10s) obstacle, ledge-floor, hazard & human fireline check!
						if (now >= g_fCbtNextRiotSideCheck[client])
						{
							g_fCbtNextRiotSideCheck[client] = now + 0.10;
							float sTr[3], eTr[3];
							sTr = botPos; sTr[2] += 36.0;
							eTr = dest;   eTr[2] += 36.0;
							TR_TraceRayFilter(sTr, eTr, MASK_PLAYERSOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, client);
							bool blocked = (TR_DidHit() && TR_GetFraction() < 0.72);

							if (!blocked)
							{
								float sDx = dest[0] - botPos[0], sDy = dest[1] - botPos[1];
								float sLen = SquareRoot(sDx * sDx + sDy * sDy);
								if (sLen > 12.0)
								{
									float sDir[2];
									sDir[0] = sDx / sLen;
									sDir[1] = sDy / sLen;
									if (!BotAI_IsSafeLateralStep(client, botPos, sDir, (sLen < 72.0 ? sLen : 72.0)) || BotAI_IsHazardNear(dest, 15625.0))
									{
										blocked = true;
									}
								}
							}

							if (!blocked && g_bAvoidFireline && BotAI_IsPointInHumanFireLine(0, dest, 46.0, 320.0, true))
							{
								blocked = true;
							}

							if (blocked)
							{
								float altDest[3];
								altDest[0] = riotPos[0] - rRight[0] * (fSide * latDist) - rFwd[0] * backDist;
								altDest[1] = riotPos[1] - rRight[1] * (fSide * latDist) - rFwd[1] * backDist;
								altDest[2] = riotPos[2];

								float altEnd[3];
								altEnd = altDest; altEnd[2] += 36.0;
								TR_TraceRayFilter(sTr, altEnd, MASK_PLAYERSOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, client);
								bool altClear = (!TR_DidHit() || TR_GetFraction() >= 0.72);
								if (altClear)
								{
									float aDx = altDest[0] - botPos[0], aDy = altDest[1] - botPos[1];
									float aLen = SquareRoot(aDx * aDx + aDy * aDy);
									if (aLen > 12.0)
									{
										float aDir[2];
										aDir[0] = aDx / aLen;
										aDir[1] = aDy / aLen;
										if (!BotAI_IsSafeLateralStep(client, botPos, aDir, (aLen < 72.0 ? aLen : 72.0)) || BotAI_IsHazardNear(altDest, 15625.0))
										{
											altClear = false;
										}
									}
								}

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
					if (mLen > 6.0 && !BotAI_IsHazardNear(dest, 15625.0))
					{
						BotAI_SetWorldMoveDir(angles, mx / mLen, my / mLen, 250.0, vel);
						buttons &= ~IN_DUCK;
						g_bCombatFlankingRiot[client] = true;
					}
				}
				return true;
			}
			// Else: frontDot < -0.25 => Riot's unarmored back is cleanly exposed; fall through to kill it!
		}
	}

	float fireCone = 9.0;
	if (isMelee)                              fireCone = 18.0;
	else if (isShotgun)                       fireCone = 15.5;
	else if (precTier == PREC_SNIPER)         fireCone = 5.5;
	else if (precTier == PREC_HEAVY_AUTO)     fireCone = 7.5;
	else if (precTier == PREC_PRECISION_RIFLE) fireCone = 8.0;

	if (tgtKind == TGT_ROCK && fireCone < 12.0) fireCone = 12.0;
	if (tgtKind == TGT_SMOKER_TONGUE) fireCone = (precTier == PREC_SNIPER) ? 5.0 : 8.0;
	if (dist < 140.0 && tgtKind != TGT_SMOKER_TONGUE) fireCone += 5.5;

	bool canInterruptShotgun = (isShotgun && clip >= 1 && (tgtKind == TGT_PIN_SI || tgtKind == TGT_SMOKER_TONGUE || tgtKind == TGT_CLOSE_CI || tgtKind == TGT_COVER_CI || tgtKind == TGT_RIOT_FLANK || dist <= 280.0));
	bool weaponReady = (!gunEmpty && (!isReloading || canInterruptShotgun));

	// Apply high-priority combat mobility first (Charger Dodge / Tank Kite) so we know whether we are free to take a steady accuracy stance!
	bool mobilityActive = Combat_ApplyCombatMobility(client, now, buttons, vel, angles);

	// Stationary / Crouch Precision Stance for high-movement-spread weapons (Snipers, AK-47, M60, SCAR, M16, Magnum, long-range SMG):
	// In L4D2, running adds 3.0~6.0 deg of random spread on Snipers/AK/M16; stopping & crouching cuts spread by 10x~100x!
	bool steadyStance = false;
	if (!mobilityActive && !isMelee && !isShotgun && !isExplosive && weaponReady && !isIncap
		&& !g_bHazardEscaping[client] && !g_bLadderClearing[client] && !g_bEndZoneEntering[client]
		&& !g_bBotJumping[client] && !g_bBotCatchingUp[client]
		&& GetEntityMoveType(client) != MOVETYPE_LADDER && angError <= 24.0)
	{
		bool pinSteady = ((tgtKind == TGT_PIN_SI || tgtKind == TGT_SMOKER_TONGUE) && !(isShotgun && dist > 420.0));
		if (pinSteady)
		{
			int vic = BotAI_GetPinnedVictim(targetEnt);
			if (vic > 0)
			{
				float vicPos[3];
				GetClientAbsOrigin(vic, vicPos);
				if (GetVectorDistance(botPos, vicPos) > 92.0)
				{
					vel[0] = 0.0;
					vel[1] = 0.0;
					steadyStance = true;
				}
			}
		}

		// Don't stop & lag behind an advancing human leader (run-and-gun whenever human is moving forward or far ahead!)
		bool okToPause = true;
		if (!steadyStance && tgtKind != TGT_PIN_SI && tgtKind != TGT_SMOKER_TONGUE)
		{
			int leader = g_iFormationLeader[client];
			if (BotAI_IsAliveHuman(leader))
			{
				float lPos[3];
				GetClientAbsOrigin(leader, lPos);
				float dLeader = GetVectorDistance(botPos, lPos);
				if (dLeader > 320.0 || (g_fFormLeaderSpeed[leader] >= 120.0 && dLeader >= 160.0))
				{
					okToPause = false;
				}
			}
		}

		if (!steadyStance && okToPause && g_iCbtCloseCommonCount[client] == 0 && dist >= 160.0)
		{
			if ((precTier == PREC_SNIPER && dist >= 160.0)
				|| (precTier == PREC_HEAVY_AUTO && dist >= 190.0)
				|| (precTier == PREC_PRECISION_RIFLE && dist >= 280.0)
				|| (precTier == PREC_SMG && dist >= 420.0))
			{
				vel[0] = 0.0;
				vel[1] = 0.0;
				steadyStance = true;
			}
		}

		// Crouch while stationary to achieve minimum spread ONLY when crouched eye height keeps clean sight LOS!
		if (steadyStance && !g_bCbtAimHead[client] && dist >= 175.0 && (aimPos[2] - botPos[2]) >= -12.0
			&& g_iCbtCloseCommonCount[client] == 0)
		{
			if (now >= g_fCbtNextDuckChk[client])
			{
				g_fCbtNextDuckChk[client] = now + 0.15;
				float duckEye[3];
				duckEye[0] = botPos[0];
				duckEye[1] = botPos[1];
				duckEye[2] = botPos[2] + 44.0;
				g_bCbtCanDuck[client] = BotAI_HasSightLOS(client, duckEye, aimPos, targetEnt);
			}
			if (g_bCbtCanDuck[client])
			{
				buttons |= IN_DUCK;
			}
		}
		g_bCombatSteadyStance[client] = steadyStance;
	}
	else if (!mobilityActive && isShotgun && weaponReady && (tgtKind == TGT_PIN_SI || tgtKind == TGT_SMOKER_TONGUE)
		&& !g_bHazardEscaping[client] && angError <= 28.0 && dist <= 420.0)
	{
		int vic = BotAI_GetPinnedVictim(targetEnt);
		if (vic > 0)
		{
			float vicPos[3];
			GetClientAbsOrigin(vic, vicPos);
			if (GetVectorDistance(botPos, vicPos) > 92.0)
			{
				vel[0] = 0.0;
				vel[1] = 0.0;
				g_bCombatSteadyStance[client] = true;
			}
		}
	}

	if (weaponReady && angError <= fireCone)
	{
		// Wait 1~2 ticks for running momentum to settle before firing high-movement-spread Sniper Rifles at range!
		bool waitForSniperSettle = false;
		if (precTier == PREC_SNIPER && steadyStance && dist >= 210.0 && !urgent)
		{
			float bVel[3];
			GetEntPropVector(client, Prop_Data, "m_vecVelocity", bVel);
			if ((bVel[0] * bVel[0] + bVel[1] * bVel[1]) > 7225.0) // > 85 u/s still sliding
			{
				waitForSniperSettle = true;
			}
		}

		bool calmWitchInLine = (!isMelee && tgtKind != TGT_WITCH && tgtKind != TGT_PIN_SI && tgtKind != TGT_SMOKER_TONGUE && Witch_WouldShotDisturbCalm(botEye, aimPos, 60.0));
		int rayTarget = (tgtKind == TGT_SMOKER_TONGUE) ? 0 : targetEnt;
		int ignoreSurv = 0;
		if (tgtKind == TGT_PIN_SI)
		{
			int pinVic = BotAI_GetPinnedVictim(targetEnt);
			if (pinVic > 0)
			{
				float siO[3], vicO[3];
				GetClientAbsOrigin(targetEnt, siO);
				GetClientAbsOrigin(pinVic, vicO);
				// Riding Jockey / pouncing Hunter / carrying-pummeling Charger / point-blank choking Smoker physically overlap victim's bbox:
				// don't let victim's overlapping bounding box silence rescue gunfire while aiming at the SI hitbox above!
				if (GetVectorDistance(siO, vicO) <= 72.0)
				{
					ignoreSurv = pinVic;
				}
			}
		}

		// Trace friendly-fire along the ACTUAL bullet direction (viewAngles + m_vecPunchAngle)!
		float actualFireAng[3];
		actualFireAng[0] = BotAI_ClampFloat(g_fCbtSmoothAng[client][0] + punch[0], -89.0, 89.0);
		actualFireAng[1] = BotAI_NormalizeAngle(g_fCbtSmoothAng[client][1] + punch[1]);
		actualFireAng[2] = 0.0;

		if (!waitForSniperSettle && !calmWitchInLine && (isMelee || !Combat_IsTeammateBlockingFireRay(client, botEye, actualFireAng, dist, rayTarget, ignoreSurv)))
		{
			if (isFullAuto)
			{
				// Controlled burst fire at mid/long range so AK-47 / M60 / Rifles never bloom to max spread!
				bool useBurst = (tgtKind != TGT_TANK || dist >= 560.0)
					&& ((precTier == PREC_HEAVY_AUTO && dist >= 360.0)
						|| ((precTier == PREC_PRECISION_RIFLE || precTier == PREC_SMG) && dist >= 500.0));
				if (useBurst)
				{
					float burstDur = (precTier == PREC_HEAVY_AUTO) ? 0.36 : 0.45;
					float pauseDur = (precTier == PREC_HEAVY_AUTO) ? 0.15 : 0.12;
					if (now < g_fCbtBurstPauseUntil[client])
					{
						buttons &= ~IN_ATTACK;
					}
					else
					{
						if (g_fCbtBurstStart[client] <= 0.0 || (now - g_fCbtBurstStart[client]) > (burstDur + 0.50))
						{
							g_fCbtBurstStart[client] = now;
						}
						if ((now - g_fCbtBurstStart[client]) >= burstDur)
						{
							g_fCbtBurstPauseUntil[client] = now + pauseDur;
							g_fCbtBurstStart[client]      = 0.0;
							buttons &= ~IN_ATTACK;
						}
						else
						{
							buttons |= IN_ATTACK;
						}
					}
				}
				else
				{
					g_fCbtBurstStart[client] = 0.0;
					buttons |= IN_ATTACK;
				}
			}
			else
			{
				float wpnNextAtk = HasEntProp(activeWpn, Prop_Send, "m_flNextPrimaryAttack") ? GetEntPropFloat(activeWpn, Prop_Send, "m_flNextPrimaryAttack") : 0.0;
				float cliNextAtk = HasEntProp(client, Prop_Send, "m_flNextAttack") ? GetEntPropFloat(client, Prop_Send, "m_flNextAttack") : 0.0;
				float nextAtk = (wpnNextAtk > cliNextAtk) ? wpnNextAtk : cliNextAtk;
				float minPace = (dt * 1.5 > 0.05) ? (dt * 1.5) : 0.05;
				float paceCD  = (precTier == PREC_SNIPER && dist >= 520.0 && !urgent) ? 0.30 : minPace;
				if (now >= g_fCbtReleaseAtkUntil[client] && now >= nextAtk)
				{
					buttons |= IN_ATTACK;
					g_fCbtReleaseAtkUntil[client] = now + paceCD;
				}
				else buttons &= ~IN_ATTACK;
			}
		}
		else buttons &= ~IN_ATTACK;
	}
	else buttons &= ~IN_ATTACK;

	return true;
}
