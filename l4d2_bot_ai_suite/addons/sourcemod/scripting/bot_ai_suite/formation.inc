// ====================================================================================================
// Module 7: Per-Human Fair Splitting, 3 Persistent Formations, SI Voice Callouts & Pin Rescue
// ====================================================================================================

#define FORM_REAR_360  0 // 身后360度侍卫菱形 (默认)
#define FORM_FRONT3_1  1 // 前排三人环形 + 后排一人断后
#define FORM_FRONT2_2  2 // 前排两人 + 后排两人

ConVar g_hFormEnable;
ConVar g_hFormMode;
ConVar g_hFormDist;
ConVar g_hFormFollowDist;
ConVar g_hFormStopDist;
ConVar g_hFormOverwatch;
ConVar g_hFormPinRescue;
ConVar g_hFormPinRange;
ConVar g_hFormSIVoice;
ConVar g_hFormSIVoiceRange;
ConVar g_hFormSIVoiceCD;
ConVar g_hFormCombatRange;
ConVar g_hFormTankRange;
ConVar g_hFormTeleportDist;
ConVar g_hFormAnnounce;
ConVar g_hFormSIAutoMark;
ConVar g_hFormLadderQueue;
ConVar g_hFormElevRegroup;
ConVar g_hFormSaveAdminOnly;

bool  g_bFormEnable = true;
int   g_iFormMode = FORM_REAR_360;
bool  g_bFormUserPinned = false;
int   g_iFormUserMode = FORM_REAR_360;
bool  g_bFormAwaitingCfg = false;
float g_fFormGlobalSwitchCD = 0.0;
float g_fFormDist = 120.0;
float g_fFormFollowDist = 195.0;
float g_fFormStopDist = 85.0;
bool  g_bFormOverwatch = true;
bool  g_bFormPinRescue = true;
float g_fFormPinRange = 1400.0;
int   g_iFormSIVoiceMode = 2;
float g_fFormSIVoiceRange = 1000.0;
float g_fFormSIVoiceGlobalCD = 3.5;
float g_fFormCombatSqr = 176400.0;
float g_fFormTankSqr   = 422500.0;
float g_fFormTeleportDist = 0.0;
bool  g_bFormAnnounce = true;
bool  g_bFormSIAutoMark = true;
bool  g_bFormLadderQueue = true;
bool  g_bFormElevRegroup = true;
bool  g_bFormSaveAdminOnly = false;

int   g_iFormSlotIdx[MAXPLAYERS + 1];
int   g_iFormSlotTotal[MAXPLAYERS + 1];
float g_fFormWatchYaw[MAXPLAYERS + 1];
bool  g_bFormCanOverwatch[MAXPLAYERS + 1];

bool  g_bFormStrafeSlot[MAXPLAYERS + 1];
float g_fFormStrafePos[MAXPLAYERS + 1][3];
float g_fFormBotStopDist[MAXPLAYERS + 1];
float g_fFormRecentCombat[MAXPLAYERS + 1];
float g_fFormRecentDamage[MAXPLAYERS + 1];

float g_fFormLeaderYaw[MAXPLAYERS + 1];
bool  g_bFormLeaderYawInit[MAXPLAYERS + 1];
float g_fFormAnchorPos[MAXPLAYERS + 1][3];
bool  g_bFormLeaderStationary[MAXPLAYERS + 1];

bool  g_bFormFollowing[MAXPLAYERS + 1];
float g_fFormPulseEnd[MAXPLAYERS + 1];
float g_fFormFarSince[MAXPLAYERS + 1];
float g_fFormCmdCD[MAXPLAYERS + 1];

int   g_iFormRescueVictim[MAXPLAYERS + 1];
int   g_iFormRescueAttacker[MAXPLAYERS + 1];
bool  g_bFormRescueMoving[MAXPLAYERS + 1];
float g_fFormRescueLastCmd[MAXPLAYERS + 1];

float g_fFormSIVoiceCDUntil[MAXPLAYERS + 1];
float g_fFormNextGlobalVoice = 0.0;

// Bot SI / Tank / Witch auto-mark cooldowns (via server's l4d2_item_hint.smx)
float g_fFormSIMarkCDUntil[MAXPLAYERS + 1];
int   g_iFormWitchMarkRef[16];
float g_fFormWitchMarkCD[16];
float g_fFormNextGlobalMark = 0.0;

// Map ladder cache + strict one-by-one ladder climbing turn & exit-clearance controller
#define MAX_CACHED_LADDERS 96
float g_fLadderCenter[MAX_CACHED_LADDERS][3]; // [0]=cx, [1]=cy, [2]=midZ
float g_fLadderMinZ[MAX_CACHED_LADDERS];
float g_fLadderMaxZ[MAX_CACHED_LADDERS];
float g_fLadderLastUsed[MAX_CACHED_LADDERS];
int   g_iLadderCount = 0;
int   g_iStaticLadderCount = 0;

int   g_iLadderTurnBot = 0;
float g_fLadderTurnPos[3];
float g_fLadderTurnUntil = 0.0;
float g_fLadderTurnOffTime = 0.0;
float g_fLadderTurnCooldown = 0.0;
float g_fLadderLastClimbZ = 0.0;
float g_fLadderStallStart = 0.0;
bool  g_bLadderTurnWasOn = false;
float g_fLadderWaitAvoid[MAXPLAYERS + 1][2];
float g_fHumanLastLadderPos[MAXPLAYERS + 1][3];
float g_fHumanLastLadderTime[MAXPLAYERS + 1];

// Per-bot ladder exit clearance & mid-ladder top-blocker guard
bool  g_bWasOnLadder[MAXPLAYERS + 1];
float g_fBotLastLadderPos[MAXPLAYERS + 1][3];
float g_fLadderClearUntil[MAXPLAYERS + 1];
float g_fLadderClearAnchor[MAXPLAYERS + 1][3];
float g_fLadderClearGoal[MAXPLAYERS + 1][3];
float g_fLadderPauseStart[MAXPLAYERS + 1];
bool  g_bLadderNeedClear[MAXPLAYERS + 1];
float g_fLadderNeedClearPos[MAXPLAYERS + 1][3];
float g_fLadderNextRecord[MAXPLAYERS + 1];

// Ending saferoom / single-door train entry & doorway-unblocking state
float g_fEndZoneLastPos[MAXPLAYERS + 1][3];
float g_fEndZoneProgressTime[MAXPLAYERS + 1];
float g_fEndZoneNativeUntil[MAXPLAYERS + 1];
bool  g_bEndDoorYielding[MAXPLAYERS + 1];
float g_fEndDoorYieldGoal[MAXPLAYERS + 1][3];

// Elevation / staircase climb progress & stall-recovery tracking (prevents mid-stairs oscillation & jam!)
float g_fElevLastPos[MAXPLAYERS + 1][3];
float g_fElevProgressTime[MAXPLAYERS + 1];
float g_fElevNativeUntil[MAXPLAYERS + 1];
float g_fElevGoalPos[MAXPLAYERS + 1][3];

// Ledge-hanging & incapacitated teammate rescue coordinator (prevents formation ping-pong!)
int   g_iReviveAssistTarget[MAXPLAYERS + 1];
float g_fReviveLastDist[MAXPLAYERS + 1];
float g_fReviveStallStart[MAXPLAYERS + 1];
float g_fReviveNudgeUntil[MAXPLAYERS + 1];

Handle g_hFormAssignTimer = null;
Handle g_hFormUpdateTimer = null;
Handle g_hFormRescueTimer = null;
Handle g_hFormSpotTimer   = null;

void Formation_Init()
{
	g_hFormEnable       = CreateConVar("l4d2_bot_ai_formation_enable", "1", "[护卫阵型] 0=关闭, 1=开启按人类均分护卫与战术阵型掩护", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hFormMode         = CreateConVar("l4d2_bot_ai_formation_mode", "0", "[护卫阵型] 阵型方案(支持 !formation 持久化保存): 0=身后360度菱形, 1=前排三人环形+后排一人, 2=前排两人+后排两人", FCVAR_NOTIFY, true, 0.0, true, 2.0);
	g_hFormDist         = CreateConVar("l4d2_bot_ai_formation_dist", "120.0", "[护卫阵型] 战术阵型基础站位半径", FCVAR_NOTIFY, true, 75.0, true, 260.0);
	g_hFormFollowDist   = CreateConVar("l4d2_bot_ai_formation_follow_dist", "195.0", "[护卫阵型] BOT偏离战术站位超过此距离时归位", FCVAR_NOTIFY, true, 100.0, true, 600.0);
	g_hFormStopDist     = CreateConVar("l4d2_bot_ai_formation_stop_dist", "85.0", "[护卫阵型] BOT回到阵位此半径内停止调整", FCVAR_NOTIFY, true, 45.0, true, 300.0);
	g_hFormOverwatch    = CreateConVar("l4d2_bot_ai_formation_overwatch", "1", "[护卫阵型] 0=关闭, 1=完全非交战时按防区平滑扫视警戒", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hFormPinRescue    = CreateConVar("l4d2_bot_ai_pin_rescue", "1", "[护卫阵型] 0=关闭, 1=队友被特感控制时主动绕墙拉枪线救援", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hFormPinRange     = CreateConVar("l4d2_bot_ai_pin_rescue_range", "1400.0", "[护卫阵型] 触发被控救援绕墙响应的最大距离", FCVAR_NOTIFY, true, 300.0, true, 3000.0);
	g_hFormSIVoice      = CreateConVar("l4d2_bot_ai_si_voice", "2", "[特感报点] 内置角色报点语音: 0=关闭, 1=仅电脑报点, 2=真人与电脑发现均发声", FCVAR_NOTIFY, true, 0.0, true, 2.0);
	g_hFormSIVoiceRange = CreateConVar("l4d2_bot_ai_si_spot_range", "1000.0", "[特感报点] 视野发现特感并共享给全队集火的最大距离", FCVAR_NOTIFY, true, 300.0, true, 2500.0);
	g_hFormSIVoiceCD    = CreateConVar("l4d2_bot_ai_si_voice_cooldown", "3.5", "[特感报点] 全队两次语音报点的最短间隔(秒)", FCVAR_NOTIFY, true, 0.5, true, 20.0);
	g_hFormCombatRange  = CreateConVar("l4d2_bot_ai_formation_combat_range", "420.0", "[护卫阵型] 此距离内有特感时暂停阵型走位全力战斗", FCVAR_NOTIFY, true, 0.0, true, 1500.0);
	g_hFormTankRange    = CreateConVar("l4d2_bot_ai_formation_tank_range", "650.0", "[护卫阵型] 此距离内有Tank时让BOT自由拉扯战斗", FCVAR_NOTIFY, true, 0.0, true, 2000.0);
	g_hFormTeleportDist = CreateConVar("l4d2_bot_ai_formation_teleport_dist", "0.0", "[护卫阵型] BOT卡图落后超此距离持续8秒自动传送跟队(0=关闭不传送)", FCVAR_NOTIFY, true, 0.0, true, 5000.0);
	g_hFormAnnounce     = CreateConVar("l4d2_bot_ai_formation_announce", "1", "[护卫阵型] 0=静默, 1=专属护卫分配变更时私信提示", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hFormSIAutoMark   = CreateConVar("l4d2_bot_ai_si_auto_mark", "1", "[特感报点] 0=关闭, 1=电脑真实视野发现特感/Tank/Witch时自动调用标记插件(l4d2_item_hint)标记，不透视不刷屏", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hFormLadderQueue   = CreateConVar("l4d2_bot_ai_ladder_queue", "1", "[护卫阵型] 0=关闭, 1=爬梯子时AI逐个依次攀爬，等待的AI原地掩护不拥堵梯口", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hFormElevRegroup   = CreateConVar("l4d2_bot_ai_elevation_regroup", "1", "[护卫阵型] 0=关闭, 1=人类在楼梯上方/高台等不同高度平台时，刷怪期间AI也优先跟上同一平台形成防线", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hFormSaveAdminOnly = CreateConVar("l4d2_bot_ai_formation_save_admin_only", "0", "[护卫阵型] 0=所有玩家!formation均可回写配置永久保存, 1=仅管理员可回写磁盘cfg(公服防滥用)", FCVAR_NOTIFY, true, 0.0, true, 1.0);

	g_hFormEnable.AddChangeHook(Formation_OnCvarChanged);
	g_hFormMode.AddChangeHook(Formation_OnCvarChanged);
	g_hFormDist.AddChangeHook(Formation_OnCvarChanged);
	g_hFormFollowDist.AddChangeHook(Formation_OnCvarChanged);
	g_hFormStopDist.AddChangeHook(Formation_OnCvarChanged);
	g_hFormOverwatch.AddChangeHook(Formation_OnCvarChanged);
	g_hFormPinRescue.AddChangeHook(Formation_OnCvarChanged);
	g_hFormPinRange.AddChangeHook(Formation_OnCvarChanged);
	g_hFormSIVoice.AddChangeHook(Formation_OnCvarChanged);
	g_hFormSIVoiceRange.AddChangeHook(Formation_OnCvarChanged);
	g_hFormSIVoiceCD.AddChangeHook(Formation_OnCvarChanged);
	g_hFormCombatRange.AddChangeHook(Formation_OnCvarChanged);
	g_hFormTankRange.AddChangeHook(Formation_OnCvarChanged);
	g_hFormTeleportDist.AddChangeHook(Formation_OnCvarChanged);
	g_hFormAnnounce.AddChangeHook(Formation_OnCvarChanged);
	g_hFormSIAutoMark.AddChangeHook(Formation_OnCvarChanged);
	g_hFormLadderQueue.AddChangeHook(Formation_OnCvarChanged);
	g_hFormElevRegroup.AddChangeHook(Formation_OnCvarChanged);
	g_hFormSaveAdminOnly.AddChangeHook(Formation_OnCvarChanged);

	RegConsoleCmd("sm_buddy", Formation_Cmd_Buddy, "查看当前专属护卫BOT分配与防区扇面");
	RegConsoleCmd("sm_follow", Formation_Cmd_Follow, "呼叫专属护卫BOT立刻回防阵位");
	RegConsoleCmd("sm_formation", Formation_Cmd_Switch, "查看或切换保护阵型(永久保存): !formation <0|1|2>");

	HookEvent("player_spawn", Formation_Event_Spawn, EventHookMode_Post);
	HookEvent("player_death", Formation_Event_Death, EventHookMode_Post);
	HookEvent("player_team", Formation_Event_Roster, EventHookMode_PostNoCopy);
	HookEvent("player_bot_replace", Formation_Event_Roster, EventHookMode_PostNoCopy);
	HookEvent("bot_player_replace", Formation_Event_Roster, EventHookMode_PostNoCopy);

	HookEvent("lunge_pounce", Formation_Event_Pinned, EventHookMode_Post);
	HookEvent("tongue_grab", Formation_Event_Pinned, EventHookMode_Post);
	HookEvent("choke_start", Formation_Event_Pinned, EventHookMode_Post);
	HookEvent("jockey_ride", Formation_Event_Pinned, EventHookMode_Post);
	HookEvent("charger_carry_start", Formation_Event_Pinned, EventHookMode_Post);
	HookEvent("charger_pummel_start", Formation_Event_Pinned, EventHookMode_Post);

	HookEvent("pounce_end", Formation_Event_Freed, EventHookMode_Post);
	HookEvent("tongue_release", Formation_Event_Freed, EventHookMode_Post);
	HookEvent("choke_end", Formation_Event_Freed, EventHookMode_Post);
	HookEvent("jockey_ride_end", Formation_Event_Freed, EventHookMode_Post);
	HookEvent("charger_carry_end", Formation_Event_Freed, EventHookMode_Post);
	HookEvent("charger_pummel_end", Formation_Event_Freed, EventHookMode_Post);
}

void Formation_OnMapStart()
{
	g_bFormAwaitingCfg = true;
}

void Formation_OnCvarChanged(ConVar convar, const char[] oldValue, const char[] newValue)
{
	Formation_RefreshCvars();
	// Sync pinned user mode when external plugins update l4d2_bot_ai_formation_mode DURING live play (never during map-config load!)
	if (convar == g_hFormMode && g_bFormUserPinned && !g_bFormAwaitingCfg)
	{
		g_iFormUserMode = g_iFormMode;
	}
	if (!g_bFormPinRescue)
	{
		for (int i = 1; i <= MaxClients; i++)
		{
			if (g_bFormationRescuing[i]) Formation_ClearRescue(i, true);
		}
	}
	if (!g_bFormEnable)
	{
		Formation_ResetAll(true);
	}
}

void Formation_OnConfigsExecuted()
{
	g_bFormAwaitingCfg = false;
	if (g_bFormUserPinned && g_hFormMode.IntValue != g_iFormUserMode)
	{
		g_hFormMode.IntValue = g_iFormUserMode;
	}
	Formation_RefreshCvars();
}

void Formation_RefreshCvars()
{
	g_bFormEnable     = g_hFormEnable.BoolValue;
	g_iFormMode       = g_hFormMode.IntValue;
	g_fFormDist       = g_hFormDist.FloatValue;
	g_fFormFollowDist = g_hFormFollowDist.FloatValue;
	g_fFormStopDist   = g_hFormStopDist.FloatValue;
	if (g_fFormStopDist >= g_fFormFollowDist) g_fFormStopDist = g_fFormFollowDist * 0.5;

	g_bFormOverwatch       = g_hFormOverwatch.BoolValue;
	g_bFormPinRescue       = g_hFormPinRescue.BoolValue;
	g_fFormPinRange        = g_hFormPinRange.FloatValue;
	g_iFormSIVoiceMode     = g_hFormSIVoice.IntValue;
	g_fFormSIVoiceRange    = g_hFormSIVoiceRange.FloatValue;
	g_fFormSIVoiceGlobalCD = g_hFormSIVoiceCD.FloatValue;

	float cr = g_hFormCombatRange.FloatValue;
	g_fFormCombatSqr = (cr > 0.0) ? (cr * cr) : 0.0;

	float tr = g_hFormTankRange.FloatValue;
	g_fFormTankSqr = (tr > 0.0) ? (tr * tr) : 0.0;

	g_fFormTeleportDist = g_hFormTeleportDist.FloatValue;
	g_bFormAnnounce     = g_hFormAnnounce.BoolValue;
	g_bFormSIAutoMark   = g_hFormSIAutoMark.BoolValue;
	g_bFormLadderQueue   = g_hFormLadderQueue.BoolValue;
	g_bFormElevRegroup   = g_hFormElevRegroup.BoolValue;
	g_bFormSaveAdminOnly = g_hFormSaveAdminOnly.BoolValue;
}

void Formation_StartTimers()
{
	delete g_hFormAssignTimer;
	delete g_hFormUpdateTimer;
	delete g_hFormRescueTimer;
	delete g_hFormSpotTimer;
	g_hFormAssignTimer = CreateTimer(1.0, Formation_Timer_Rebalance, _, TIMER_REPEAT);
	g_hFormUpdateTimer = CreateTimer(0.25, Formation_Timer_Update, _, TIMER_REPEAT);
	g_hFormRescueTimer = CreateTimer(0.15, Formation_Timer_MonitorRescue, _, TIMER_REPEAT);
	g_hFormSpotTimer   = CreateTimer(0.25, Formation_Timer_SpotSI, _, TIMER_REPEAT);
}

void Formation_StopTimers()
{
	delete g_hFormAssignTimer;
	delete g_hFormUpdateTimer;
	delete g_hFormRescueTimer;
	delete g_hFormSpotTimer;
}

void Formation_CacheLadders()
{
	g_iLadderCount = 0;
	int ent = -1;
	float orig[3], mins[3], maxs[3];
	while ((ent = FindEntityByClassname(ent, "func_simpleladder")) != -1 && g_iLadderCount < MAX_CACHED_LADDERS)
	{
		if (!IsValidEntity(ent)) continue;

		// Skip Infected-only Versus climb ladders (m_iTeamNum == 3 / TEAM_INFECTED)!
		// Survivors can only climb ladders with m_iTeamNum == 0 (all teams) or TEAM_SURVIVOR (2).
		if (HasEntProp(ent, Prop_Send, "m_iTeamNum"))
		{
			int lTeam = GetEntProp(ent, Prop_Send, "m_iTeamNum");
			if (lTeam != 0 && lTeam != TEAM_SURVIVOR) continue;
		}

		GetEntPropVector(ent, Prop_Send, "m_vecOrigin", orig);
		GetEntPropVector(ent, Prop_Send, "m_vecMins", mins);
		GetEntPropVector(ent, Prop_Send, "m_vecMaxs", maxs);

		float cx = orig[0] + (mins[0] + maxs[0]) * 0.5;
		float cy = orig[1] + (mins[1] + maxs[1]) * 0.5;
		float minZ = orig[2] + mins[2];
		float maxZ = orig[2] + maxs[2];
		if (maxZ - minZ < 48.0) continue; // Ignore tiny decorative rungs

		g_fLadderCenter[g_iLadderCount][0] = cx;
		g_fLadderCenter[g_iLadderCount][1] = cy;
		g_fLadderCenter[g_iLadderCount][2] = (minZ + maxZ) * 0.5;
		g_fLadderMinZ[g_iLadderCount]      = minZ;
		g_fLadderMaxZ[g_iLadderCount]      = maxZ;
		g_fLadderLastUsed[g_iLadderCount]  = 0.0;
		g_iLadderCount++;
	}
	g_iStaticLadderCount = g_iLadderCount;
}

// Dynamically records ANY ladder climbed by ANY survivor (with LRU eviction among observed entries if cache is full!)
void Formation_RecordObservedLadder(const float pos[3], float now)
{
	for (int k = 0; k < g_iLadderCount; k++)
	{
		if (BotAI_GetDistXY(pos, g_fLadderCenter[k]) <= 64.0
			&& pos[2] >= (g_fLadderMinZ[k] - 120.0)
			&& pos[2] <= (g_fLadderMaxZ[k] + 120.0))
		{
			if (pos[2] < g_fLadderMinZ[k]) g_fLadderMinZ[k] = pos[2];
			if (pos[2] > g_fLadderMaxZ[k]) g_fLadderMaxZ[k] = pos[2];
			g_fLadderCenter[k][2] = (g_fLadderMinZ[k] + g_fLadderMaxZ[k]) * 0.5;
			g_fLadderLastUsed[k]  = now;
			return;
		}
	}

	int slot = -1;
	if (g_iLadderCount < MAX_CACHED_LADDERS)
	{
		slot = g_iLadderCount++;
	}
	else if (g_iStaticLadderCount < MAX_CACHED_LADDERS)
	{
		float oldest = g_fLadderLastUsed[g_iStaticLadderCount];
		slot = g_iStaticLadderCount;
		for (int k = g_iStaticLadderCount + 1; k < MAX_CACHED_LADDERS; k++)
		{
			if (g_fLadderLastUsed[k] < oldest)
			{
				oldest = g_fLadderLastUsed[k];
				slot = k;
			}
		}
	}

	if (slot != -1)
	{
		g_fLadderCenter[slot][0] = pos[0];
		g_fLadderCenter[slot][1] = pos[1];
		g_fLadderCenter[slot][2] = pos[2];
		g_fLadderMinZ[slot]      = pos[2] - 24.0;
		g_fLadderMaxZ[slot]      = pos[2] + 24.0;
		g_fLadderLastUsed[slot]  = now;
	}
}

void Formation_ClearClient(int client)
{
	if (client <= 0 || client > MaxClients) return;
	Formation_ReleaseFollow(client, false);
	Formation_ClearRescue(client, false);
	g_iFormationLeader[client]      = 0;
	g_iFormSlotIdx[client]          = 0;
	g_iFormSlotTotal[client]        = 0;
	g_bFormCanOverwatch[client]     = false;
	g_bFormStrafeSlot[client]       = false;
	g_fFormRecentCombat[client]     = 0.0;
	g_fFormRecentDamage[client]     = 0.0;
	g_bFormLeaderYawInit[client]    = false;
	g_bFormLeaderStationary[client] = true;
	g_fFormPulseEnd[client]         = 0.0;
	g_fFormFarSince[client]         = 0.0;
	g_fFormCmdCD[client]            = 0.0;
	g_fFormSIVoiceCDUntil[client]   = 0.0;
	g_fFormSIMarkCDUntil[client]    = 0.0;
	g_bLadderWaiting[client]        = false;
	g_bLadderClearing[client]       = false;
	g_bLadderNeedClear[client]      = false;
	g_fLadderNextRecord[client]     = 0.0;
	g_bElevClimbing[client]         = false;
	g_fElevProgressTime[client]     = 0.0;
	g_fElevNativeUntil[client]      = 0.0;
	g_bEndZoneEntering[client]      = false;
	g_bWasOnLadder[client]          = false;
	g_fLadderClearUntil[client]     = 0.0;
	g_fLadderPauseStart[client]     = 0.0;
	g_fHumanLastLadderTime[client]  = 0.0;
	g_fEndZoneProgressTime[client]  = 0.0;
	g_fEndZoneNativeUntil[client]   = 0.0;
	g_bEndDoorYielding[client]      = false;
	g_bReviveGoing[client]          = false;
	g_iReviveAssistTarget[client]   = 0;
	g_fReviveLastDist[client]       = 0.0;
	g_fReviveStallStart[client]     = 0.0;
	g_fReviveNudgeUntil[client]     = 0.0;
}

void Formation_ResetAll(bool issueReset)
{
	g_fFormNextGlobalVoice = 0.0;
	g_fFormNextGlobalMark  = 0.0;
	g_iSpottedSICount      = 0;
	g_iLadderTurnBot       = 0;
	g_fLadderTurnUntil     = 0.0;
	g_fLadderTurnOffTime   = 0.0;
	g_fLadderTurnCooldown  = 0.0;
	g_fLadderLastClimbZ    = 0.0;
	g_fLadderStallStart    = 0.0;
	g_bLadderTurnWasOn     = false;

	for (int k = 0; k < 16; k++)
	{
		g_iFormWitchMarkRef[k] = INVALID_ENT_REFERENCE;
		g_fFormWitchMarkCD[k]  = 0.0;
	}

	for (int i = 1; i <= MaxClients; i++)
	{
		Formation_ReleaseFollow(i, issueReset);
		Formation_ClearRescue(i, issueReset);
		Formation_ClearClient(i);
	}
}

void Formation_OnClientDisconnect(int client)
{
	Formation_ClearClient(client);
	if (g_iLadderTurnBot == client)
	{
		g_iLadderTurnBot     = 0;
		g_bLadderTurnWasOn   = false;
		g_fLadderTurnOffTime = 0.0;
	}

	for (int i = 1; i <= MaxClients; i++)
	{
		if (g_iFormationLeader[i] == client)
		{
			g_iFormationLeader[i] = 0;
			Formation_ReleaseFollow(i, true);
		}
		if (g_iFormRescueVictim[i] == client || g_iFormRescueAttacker[i] == client)
		{
			Formation_ClearRescue(i, true);
		}
		if (g_iReviveAssistTarget[i] == client)
		{
			g_bReviveGoing[i]        = false;
			g_iReviveAssistTarget[i] = 0;
			g_fReviveLastDist[i]     = 0.0;
			g_fReviveStallStart[i]   = 0.0;
			g_fReviveNudgeUntil[i]   = 0.0;
		}
	}
}

void Formation_ReleaseFollow(int bot, bool issueReset)
{
	if (bot <= 0 || bot > MaxClients) return;

	bool wasFollowing = g_bFormFollowing[bot];
	g_bFormFollowing[bot] = false;
	g_fFormPulseEnd[bot]  = 0.0;

	if (issueReset && wasFollowing && BotAI_IsAliveBot(bot))
	{
		BotAI_SafeResetBotMove(bot, MOD_FORMATION);
	}
}

void Formation_ClearRescue(int bot, bool issueReset)
{
	if (bot <= 0 || bot > MaxClients) return;

	bool wasRescuing = g_bFormationRescuing[bot];
	g_bFormationRescuing[bot]  = false;
	g_iFormRescueVictim[bot]   = 0;
	g_iFormRescueAttacker[bot] = 0;
	g_bFormRescueMoving[bot]   = false;
	g_fFormRescueLastCmd[bot]  = 0.0;

	if (issueReset && wasRescuing && BotAI_IsAliveBot(bot))
	{
		BotAI_SafeResetBotMove(bot, MOD_RESCUE);
	}
}

void Formation_OnTakeDamagePost(int victim, float damage)
{
	if (damage <= 0.0 || !BotAI_IsAliveBot(victim)) return;

	float now = GetGameTime();
	g_fFormRecentCombat[victim] = now + 2.5;
	g_fFormRecentDamage[victim] = now + 1.8;
	g_bFormCanOverwatch[victim] = false;
	g_bFormStrafeSlot[victim]   = false;

	if (g_bFormFollowing[victim] && !g_bElevClimbing[victim] && !g_bEndZoneEntering[victim])
	{
		Formation_ReleaseFollow(victim, true);
	}
}

void Formation_Event_Roster(Event event, const char[] name, bool dontBroadcast)
{
	if (g_bFormEnable) Formation_Rebalance();
}

void Formation_Event_Spawn(Event event, const char[] name, bool dontBroadcast)
{
	if (!g_bFormEnable) return;
	int client = GetClientOfUserId(event.GetInt("userid"));
	if (client > 0 && client <= MaxClients && IsClientInGame(client) && GetClientTeam(client) == TEAM_SURVIVOR)
	{
		Formation_Rebalance();
	}
}

void Formation_Event_Death(Event event, const char[] name, bool dontBroadcast)
{
	int dead = GetClientOfUserId(event.GetInt("userid"));
	bool isSurvivorDeath = false;
	if (dead > 0 && dead <= MaxClients)
	{
		isSurvivorDeath = (IsClientInGame(dead) && GetClientTeam(dead) == TEAM_SURVIVOR);
		g_fFormSIVoiceCDUntil[dead] = 0.0;
		g_fFormSIMarkCDUntil[dead]  = 0.0;
		g_bLadderWaiting[dead]      = false;
		g_bLadderClearing[dead]     = false;
		g_bElevClimbing[dead]       = false;
		g_bEndZoneEntering[dead]    = false;
		g_bWasOnLadder[dead]        = false;
		g_bEndDoorYielding[dead]    = false;
		g_bReviveGoing[dead]        = false;
		g_iReviveAssistTarget[dead] = 0;
		if (g_iLadderTurnBot == dead)
		{
			g_iLadderTurnBot     = 0;
			g_bLadderTurnWasOn   = false;
			g_fLadderTurnOffTime = 0.0;
		}
		for (int i = 1; i <= MaxClients; i++)
		{
			if (g_bFormationRescuing[i] && (g_iFormRescueVictim[i] == dead || g_iFormRescueAttacker[i] == dead))
			{
				Formation_ClearRescue(i, true);
			}
			if (g_iReviveAssistTarget[i] == dead)
			{
				g_bReviveGoing[i]        = false;
				g_iReviveAssistTarget[i] = 0;
				g_fReviveLastDist[i]     = 0.0;
				g_fReviveStallStart[i]   = 0.0;
				g_fReviveNudgeUntil[i]   = 0.0;
			}
		}
	}
	if (g_bFormEnable && isSurvivorDeath) Formation_Rebalance();
}

// ---- Squad-Spotted SI Built-In Voice Callouts & Shared Target List ----
void Formation_GetSpecialTypeName(int zClass, char buffer[16])
{
	switch (zClass)
	{
		case ZOMBIE_SMOKER:  strcopy(buffer, sizeof(buffer), "Smoker");
		case ZOMBIE_BOOMER:  strcopy(buffer, sizeof(buffer), "Boomer");
		case ZOMBIE_HUNTER:  strcopy(buffer, sizeof(buffer), "Hunter");
		case ZOMBIE_SPITTER: strcopy(buffer, sizeof(buffer), "Spitter");
		case ZOMBIE_JOCKEY:  strcopy(buffer, sizeof(buffer), "Jockey");
		case ZOMBIE_CHARGER: strcopy(buffer, sizeof(buffer), "Charger");
		default:             buffer[0] = '\0';
	}
}

void Formation_TrySpeakWarnVoice(int spotter, int si, int zClass, float now)
{
	if (g_iFormSIVoiceMode <= 0 || now < g_fFormNextGlobalVoice || now < g_fFormSIVoiceCDUntil[si]) return;
	if (spotter <= 0 || spotter > MaxClients || !IsClientInGame(spotter) || !IsPlayerAlive(spotter) || GetClientTeam(spotter) != TEAM_SURVIVOR) return;
	if (g_iFormSIVoiceMode == 1 && !IsFakeClient(spotter)) return;
	if (L4D_IsPlayerIncapacitated(spotter) || L4D_IsPlayerPinned(spotter)) return;

	char specialType[16];
	Formation_GetSpecialTypeName(zClass, specialType);
	if (specialType[0] == '\0') return;

	char ctx[48];
	FormatEx(ctx, sizeof(ctx), "SpecialType:%s:2", specialType);
	SetVariantString(ctx);
	AcceptEntityInput(spotter, "AddContext");

	SetVariantString("PlayerWarnSpecial");
	AcceptEntityInput(spotter, "SpeakResponseConcept");

	SetVariantString("SpecialType");
	AcceptEntityInput(spotter, "RemoveContext");

	g_fFormSIVoiceCDUntil[si] = now + 15.0;
	g_fFormNextGlobalVoice    = now + g_fFormSIVoiceGlobalCD;
}

void Formation_TryAutoMarkInfected(int botSpotter, int target, bool isWitch, float now)
{
	if (!g_bFormSIAutoMark || !g_bItemHintMarkInfectedOk || !BotAI_IsAliveBot(botSpotter)) return;
	if (now < g_fFormNextGlobalMark) return;
	if (L4D_IsPlayerIncapacitated(botSpotter) || L4D_IsPlayerPinned(botSpotter) || L4D_IsPlayerHangingFromLedge(botSpotter)) return;

	if (!isWitch)
	{
		if (target <= 0 || target > MaxClients || now < g_fFormSIMarkCDUntil[target]) return;
	}
	else
	{
		int wRef = EntIndexToEntRef(target);
		for (int k = 0; k < 16; k++)
		{
			if (g_iFormWitchMarkRef[k] == wRef && now < g_fFormWitchMarkCD[k]) return;
		}
	}

	if (L4D2_ItemHint_IsInfectedMarked(target)) return;

	if (L4D2_ItemHint_MarkInfected(botSpotter, target, isWitch))
	{
		g_fFormNextGlobalMark = now + 1.2;
		if (!isWitch)
		{
			g_fFormSIMarkCDUntil[target] = now + 11.5;
		}
		else
		{
			int wRef = EntIndexToEntRef(target);
			int slot = 0;
			for (int k = 0; k < 16; k++)
			{
				if (g_iFormWitchMarkRef[k] == wRef || g_iFormWitchMarkRef[k] == INVALID_ENT_REFERENCE || now >= g_fFormWitchMarkCD[k])
				{
					slot = k;
					break;
				}
			}
			g_iFormWitchMarkRef[slot] = wRef;
			g_fFormWitchMarkCD[slot]  = now + 13.0;
		}
	}
}

Action Formation_Timer_SpotSI(Handle timer)
{
	if (!g_bFormEnable || !L4D_HasAnySurvivorLeftSafeArea())
	{
		g_iSpottedSICount = 0;
		return Plugin_Continue;
	}

	float now = GetGameTime();
	int count = 0;
	float siEye[3], survEye[3], survAng[3];

	for (int si = 1; si <= MaxClients; si++)
	{
		if (!IsClientInGame(si) || GetClientTeam(si) != TEAM_INFECTED || !IsPlayerAlive(si)) continue;
		if (GetEntProp(si, Prop_Send, "m_isGhost") != 0) continue;

		int zClass = GetEntProp(si, Prop_Send, "m_zombieClass");
		bool isTank = (zClass == ZOMBIE_TANK);
		if (!isTank && (zClass < ZOMBIE_SMOKER || zClass > ZOMBIE_CHARGER)) continue;

		GetClientEyePosition(si, siEye);

		int spotter = 0;
		int botSpotter = 0;
		for (int s = 1; s <= MaxClients; s++)
		{
			if (!IsClientInGame(s) || GetClientTeam(s) != TEAM_SURVIVOR || !IsPlayerAlive(s)) continue;
			if (L4D_IsPlayerIncapacitated(s) || L4D_IsPlayerPinned(s)) continue;
			GetClientEyePosition(s, survEye);
			if (GetVectorDistance(survEye, siEye) > g_fFormSIVoiceRange) continue;
			GetClientEyeAngles(s, survAng);
			if (!BotAI_IsInHumanFOV(survEye, survAng, siEye, 75.0)) continue;
			if (BotAI_HasSightLOS(s, survEye, siEye, si))
			{
				if (spotter == 0 || (g_iFormSIVoiceMode == 1 && IsFakeClient(s))) spotter = s;
				if (botSpotter == 0 && IsFakeClient(s)) botSpotter = s;
				if (spotter > 0 && botSpotter > 0) break;
			}
		}

		if (spotter > 0 && !isTank)
		{
			Formation_TrySpeakWarnVoice(spotter, si, zClass, now);
			if (count < 8) g_iSpottedSIList[count++] = si;
		}
		if (botSpotter > 0)
		{
			Formation_TryAutoMarkInfected(botSpotter, si, false, now);
		}
	}

	// Also allow bots to auto-mark a visible Witch (strict unobstructed eye-FOV sight, zero wallhack!)
	if (g_bFormSIAutoMark && g_bItemHintMarkInfectedOk && now >= g_fFormNextGlobalMark)
	{
		int witch = -1;
		float wPos[3];
		while ((witch = FindEntityByClassname(witch, "witch")) != -1)
		{
			if (now < g_fFormNextGlobalMark) break;
			if (!IsValidEntity(witch)) continue;
			if (HasEntProp(witch, Prop_Data, "m_iHealth") && GetEntProp(witch, Prop_Data, "m_iHealth") <= 0) continue;

			GetEntPropVector(witch, Prop_Send, "m_vecOrigin", wPos);
			wPos[2] += 42.0;

			for (int b = 1; b <= MaxClients; b++)
			{
				if (!BotAI_IsAliveBot(b) || L4D_IsPlayerIncapacitated(b) || L4D_IsPlayerPinned(b)) continue;
				GetClientEyePosition(b, survEye);
				if (GetVectorDistance(survEye, wPos) > g_fFormSIVoiceRange) continue;
				GetClientEyeAngles(b, survAng);
				if (!BotAI_IsInHumanFOV(survEye, survAng, wPos, 70.0)) continue;
				if (BotAI_HasSightLOS(b, survEye, wPos, witch))
				{
					Formation_TryAutoMarkInfected(b, witch, true, now);
					break;
				}
			}
		}
	}

	g_iSpottedSICount = count;
	return Plugin_Continue;
}

// ---- Pin Rescue (Gun-First + Smoker Tongue Cut; Only Chase If No Sight Line To Attacker Or Tongue!) ----
void Formation_Event_Pinned(Event event, const char[] name, bool dontBroadcast)
{
	if (!g_bFormPinRescue) return;

	DataPack dp = new DataPack();
	dp.WriteCell(event.GetInt("victim"));
	dp.WriteCell(event.GetInt("userid"));
	CreateTimer(0.05, Formation_Timer_StartPinRescue, dp, TIMER_FLAG_NO_MAPCHANGE | TIMER_DATA_HNDL_CLOSE);
}

bool Formation_BotHasGunForPinRescue(int bot, float &outEffRange)
{
	outEffRange = 0.0;
	int primary = GetPlayerWeaponSlot(bot, 0);
	if (primary > MaxClients && IsValidEntity(primary))
	{
		char pCls[40];
		GetEntityClassname(primary, pCls, sizeof(pCls));
		if (strcmp(pCls, "weapon_grenade_launcher") != 0)
		{
			int clip = HasEntProp(primary, Prop_Send, "m_iClip1") ? GetEntProp(primary, Prop_Send, "m_iClip1") : 0;
			bool usable = (strcmp(pCls, "weapon_rifle_m60") == 0) ? (clip > 0) : (clip > 0 || L4D_GetReserveAmmo(bot, primary) > 0);
			if (usable)
			{
				bool isShotgun = (StrContains(pCls, "shotgun", false) != -1);
				outEffRange = isShotgun ? 420.0 : Combat_GetPinRange();
				return true;
			}
		}
	}
	int sec = GetPlayerWeaponSlot(bot, 1);
	if (sec > MaxClients && IsValidEntity(sec))
	{
		char cls[40];
		GetEntityClassname(sec, cls, sizeof(cls));
		if (strcmp(cls, "weapon_pistol") == 0 || strcmp(cls, "weapon_pistol_magnum") == 0)
		{
			outEffRange = Combat_GetPinRange();
			return true;
		}
	}
	return false;
}

void Formation_ComputePinFlankGoal(int attacker, const float attackerPos[3], const float victimPos[3], float outGoal[3])
{
	int zClass = GetEntProp(attacker, Prop_Send, "m_zombieClass");
	if (zClass == ZOMBIE_SMOKER)
	{
		// For a Smoker hiding behind cover: flank toward the midpoint/Smoker side to open gunfire LOS quickly
		// instead of blindly chasing behind the dragged victim!
		float midPos[3];
		midPos[0] = victimPos[0] * 0.40 + attackerPos[0] * 0.60;
		midPos[1] = victimPos[1] * 0.40 + attackerPos[1] * 0.60;
		midPos[2] = victimPos[2] * 0.40 + attackerPos[2] * 0.60;

		Address midArea = L4D_GetNearestNavArea(midPos, 140.0, false, false, false, TEAM_SURVIVOR);
		if (midArea != Address_Null && !L4D_NavArea_IsBlocked(midArea, TEAM_SURVIVOR, false))
		{
			L4D_GetNavAreaCenter(midArea, outGoal);
			return;
		}
		Address atkArea = L4D_GetNearestNavArea(attackerPos, 120.0, false, false, false, TEAM_SURVIVOR);
		if (atkArea != Address_Null && !L4D_NavArea_IsBlocked(atkArea, TEAM_SURVIVOR, false))
		{
			L4D_GetNavAreaCenter(atkArea, outGoal);
			return;
		}
	}
	outGoal = victimPos;
}

Action Formation_Timer_StartPinRescue(Handle timer, DataPack dp)
{
	dp.Reset();
	int victim   = GetClientOfUserId(dp.ReadCell());
	int attacker = GetClientOfUserId(dp.ReadCell());

	if (victim <= 0 || victim > MaxClients || !IsClientInGame(victim) || GetClientTeam(victim) != TEAM_SURVIVOR || !IsPlayerAlive(victim) || !L4D_IsPlayerPinned(victim))
		return Plugin_Stop;
	if (attacker <= 0 || attacker > MaxClients || !IsClientInGame(attacker) || GetClientTeam(attacker) != TEAM_INFECTED || !IsPlayerAlive(attacker))
		return Plugin_Stop;

	int zClass = GetEntProp(attacker, Prop_Send, "m_zombieClass");
	float victimPos[3], attackerPos[3], botPos[3], botEye[3], dummyAim[3];
	GetClientAbsOrigin(victim, victimPos);
	GetClientAbsOrigin(attacker, attackerPos);
	float now = GetGameTime();

	for (int bot = 1; bot <= MaxClients; bot++)
	{
		if (bot == victim || !BotAI_IsAliveBot(bot)) continue;
		if (L4D_IsPlayerIncapacitated(bot) || L4D_IsPlayerHangingFromLedge(bot) || L4D_IsPlayerPinned(bot)) continue;
		if (g_bHazardEscaping[bot]) continue;

		GetClientAbsOrigin(bot, botPos);
		float newDist = GetVectorDistance(botPos, victimPos);
		float atkDist = GetVectorDistance(botPos, attackerPos);
		float minDist = (newDist < atkDist) ? newDist : atkDist;
		if (minDist > g_fFormPinRange) continue;

		// Multi-pin protection: if this bot is ALREADY rescuing another closer still-pinned teammate, don't yank it away!
		if (g_bFormationRescuing[bot] && g_iFormRescueVictim[bot] != victim)
		{
			int curVic = g_iFormRescueVictim[bot];
			if (curVic > 0 && curVic <= MaxClients && IsClientInGame(curVic) && IsPlayerAlive(curVic) && L4D_IsPlayerPinned(curVic))
			{
				float curVicPos[3];
				GetClientAbsOrigin(curVic, curVicPos);
				if (GetVectorDistance(botPos, curVicPos) <= (newDist + 160.0))
				{
					continue;
				}
			}
		}

		// Immediately abort lower-priority tasks so Priority 1~1.5 RunCmd overrides never delay rescue!
		if (g_bDoorClosingBot[bot]) Saferoom_ClearBot(bot, false);
		if (g_bTriggerActive[bot])  Trigger_ClearBot(bot, false);
		if (g_bScavengeActive[bot]) Scavenge_ClearBot(bot, false);
		if (g_bWitchCrowning[bot])  Witch_ClearCrown(false);

		g_bFormFollowing[bot]      = false;
		g_bFormStrafeSlot[bot]     = false;
		g_bFormCanOverwatch[bot]   = false;
		g_bFormationRescuing[bot]  = true;
		g_iFormRescueVictim[bot]   = victim;
		g_iFormRescueAttacker[bot] = attacker;
		g_fFormRescueLastCmd[bot]  = now;

		GetClientEyePosition(bot, botEye);
		float gunRange = 0.0;
		bool inShoveReach = (newDist <= 92.0 && (zClass == ZOMBIE_SMOKER || zClass == ZOMBIE_HUNTER || zClass == ZOMBIE_JOCKEY));
		bool hasGun       = Formation_BotHasGunForPinRescue(bot, gunRange);
		bool canShootAtk  = (hasGun && BotAI_GetVisibleAimPoint(bot, botEye, attacker, TGT_SI, dummyAim) && GetVectorDistance(botPos, dummyAim) <= gunRange);
		bool canCutTongue = (!canShootAtk && hasGun && zClass == ZOMBIE_SMOKER && Combat_GetVisibleSmokerTonguePoint(bot, botEye, attacker, victim, dummyAim) && GetVectorDistance(botPos, dummyAim) <= gunRange);

		if (inShoveReach || canShootAtk || canCutTongue)
		{
			// Already in shove reach OR has clean gunfire LOS to attacker/tongue -> DO NOT chase victim!
			g_bFormRescueMoving[bot] = false;
			BotAI_SafeResetBotMove(bot, MOD_RESCUE);
		}
		else
		{
			float moveGoal[3];
			Formation_ComputePinFlankGoal(attacker, attackerPos, victimPos, moveGoal);
			g_bFormRescueMoving[bot] = true;
			L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, moveGoal);
		}
	}

	return Plugin_Stop;
}

void Formation_Event_Freed(Event event, const char[] name, bool dontBroadcast)
{
	// Charger carry -> pummel transition fires charger_carry_end right before charger_pummel_start:
	// Let the 0.15s MonitorRescue timer verify !L4D_IsPlayerPinned instead of causing rescue jitter!
	if (strcmp(name, "charger_carry_end") == 0) return;

	int victim   = GetClientOfUserId(event.GetInt("victim"));
	int attacker = GetClientOfUserId(event.GetInt("userid"));

	for (int bot = 1; bot <= MaxClients; bot++)
	{
		if (!g_bFormationRescuing[bot]) continue;
		if ((victim > 0 && g_iFormRescueVictim[bot] == victim) || (attacker > 0 && g_iFormRescueAttacker[bot] == attacker))
		{
			Formation_ClearRescue(bot, true);
		}
	}
}

Action Formation_Timer_MonitorRescue(Handle timer)
{
	if (!g_bFormPinRescue) return Plugin_Continue;

	float now = GetGameTime();
	float botPos[3], botEye[3], attackerPos[3], victimPos[3], dummyAim[3];

	for (int bot = 1; bot <= MaxClients; bot++)
	{
		if (!g_bFormationRescuing[bot]) continue;

		if (!BotAI_IsAliveBot(bot) || L4D_IsPlayerIncapacitated(bot) || L4D_IsPlayerPinned(bot)
			|| L4D_IsPlayerHangingFromLedge(bot) || g_bHazardEscaping[bot] || GetEntityMoveType(bot) == MOVETYPE_LADDER)
		{
			Formation_ClearRescue(bot, false);
			continue;
		}

		int victim   = g_iFormRescueVictim[bot];
		int attacker = g_iFormRescueAttacker[bot];

		bool vOk = (victim > 0 && victim <= MaxClients && IsClientInGame(victim) && IsPlayerAlive(victim) && L4D_IsPlayerPinned(victim));
		bool aOk = (attacker > 0 && attacker <= MaxClients && IsClientInGame(attacker) && IsPlayerAlive(attacker)
			&& GetClientTeam(attacker) == TEAM_INFECTED && GetEntProp(attacker, Prop_Send, "m_isGhost") == 0);

		if (!vOk || !aOk)
		{
			Formation_ClearRescue(bot, true);
			continue;
		}

		GetClientAbsOrigin(bot, botPos);
		GetClientEyePosition(bot, botEye);
		GetClientAbsOrigin(attacker, attackerPos);
		GetClientAbsOrigin(victim, victimPos);

		int zClass = GetEntProp(attacker, Prop_Send, "m_zombieClass");
		float victimDist  = GetVectorDistance(botPos, victimPos);
		float gunRange = 0.0;
		bool inShoveReach = (victimDist <= 92.0 && (zClass == ZOMBIE_SMOKER || zClass == ZOMBIE_HUNTER || zClass == ZOMBIE_JOCKEY));
		bool hasGun       = Formation_BotHasGunForPinRescue(bot, gunRange);
		bool canShootAtk  = (hasGun && BotAI_GetVisibleAimPoint(bot, botEye, attacker, TGT_SI, dummyAim) && GetVectorDistance(botPos, dummyAim) <= gunRange);
		bool canCutTongue = (!canShootAtk && hasGun && zClass == ZOMBIE_SMOKER && Combat_GetVisibleSmokerTonguePoint(bot, botEye, attacker, victim, dummyAim) && GetVectorDistance(botPos, dummyAim) <= gunRange);

		if (inShoveReach || canShootAtk || canCutTongue)
		{
			if (g_bFormRescueMoving[bot])
			{
				g_bFormRescueMoving[bot]  = false;
				g_fFormRescueLastCmd[bot] = now;
				BotAI_SafeResetBotMove(bot, MOD_RESCUE);
			}
		}
		else if (!g_bFormRescueMoving[bot] || (now - g_fFormRescueLastCmd[bot]) >= 0.6)
		{
			float moveGoal[3];
			Formation_ComputePinFlankGoal(attacker, attackerPos, victimPos, moveGoal);
			g_bFormRescueMoving[bot]  = true;
			g_fFormRescueLastCmd[bot] = now;
			L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, moveGoal);
		}
	}

	return Plugin_Continue;
}

// ---- Fair Splitting & 3 Tactical Formations ----
Action Formation_Timer_Rebalance(Handle timer)
{
	if (g_bFormEnable) Formation_Rebalance();
	return Plugin_Continue;
}

void Formation_Rebalance()
{
	int humans[MAXPLAYERS + 1], humanCount = 0;
	int bots[MAXPLAYERS + 1], botCount = 0;

	for (int i = 1; i <= MaxClients; i++)
	{
		if (BotAI_IsAliveHuman(i)) humans[humanCount++] = i;
		else if (BotAI_IsAliveBot(i)) bots[botCount++] = i;
		else
		{
			g_iFormationLeader[i] = 0;
			g_iFormSlotIdx[i]     = 0;
			g_iFormSlotTotal[i]   = 0;
		}
	}

	if (humanCount == 0 || botCount == 0)
	{
		for (int i = 1; i <= MaxClients; i++)
		{
			if (g_iFormationLeader[i] != 0)
			{
				g_iFormationLeader[i] = 0;
				Formation_ReleaseFollow(i, true);
			}
			g_iFormSlotIdx[i]   = 0;
			g_iFormSlotTotal[i] = 0;
		}
		return;
	}

	int maxPerHuman = (botCount + humanCount - 1) / humanCount;
	int minPerHuman = botCount / humanCount;
	int extraSlots  = botCount % humanCount;
	int countForHuman[MAXPLAYERS + 1];

	for (int b = 0; b < botCount; b++)
	{
		int bot = bots[b];
		int cur = g_iFormationLeader[bot];
		if (!BotAI_IsAliveHuman(cur)) g_iFormationLeader[bot] = 0;
		else countForHuman[cur]++;
	}

	int humansAtMax = 0;
	for (int h = 0; h < humanCount; h++)
	{
		int hum = humans[h];
		int allowed = minPerHuman;
		if (extraSlots > 0 && countForHuman[hum] >= maxPerHuman && humansAtMax < extraSlots)
		{
			allowed = maxPerHuman;
			humansAtMax++;
		}

		while (countForHuman[hum] > allowed)
		{
			int farthestBot = -1;
			float farthestDist = -1.0, hPos[3], bPos[3];
			GetClientAbsOrigin(hum, hPos);

			for (int b = 0; b < botCount; b++)
			{
				int bot = bots[b];
				if (g_iFormationLeader[bot] == hum)
				{
					GetClientAbsOrigin(bot, bPos);
					float d = GetVectorDistance(hPos, bPos);
					if (d > farthestDist)
					{
						farthestDist = d;
						farthestBot = bot;
					}
				}
			}
			if (farthestBot == -1) break;
			g_iFormationLeader[farthestBot] = 0;
			g_fFormFarSince[farthestBot]    = 0.0;
			countForHuman[hum]--;
		}
	}

	for (int b = 0; b < botCount; b++)
	{
		int bot = bots[b];
		if (g_iFormationLeader[bot] != 0) continue;

		float bPos[3], hPos[3];
		GetClientAbsOrigin(bot, bPos);

		int bestHuman = 0, bestLoad = 999;
		float bestDist = 999999.0;

		for (int h = 0; h < humanCount; h++)
		{
			int hum = humans[h];
			int load = countForHuman[hum];
			GetClientAbsOrigin(hum, hPos);
			float d = GetVectorDistance(bPos, hPos);

			if (load < bestLoad || (load == bestLoad && d < bestDist))
			{
				bestLoad  = load;
				bestDist  = d;
				bestHuman = hum;
			}
		}

		if (bestHuman > 0)
		{
			g_iFormationLeader[bot] = bestHuman;
			countForHuman[bestHuman]++;

			if (g_bFormAnnounce && L4D_HasAnySurvivorLeftSafeArea())
			{
				PrintToChat(bestHuman, "\x04[护卫] \x03%N \x01已编入你的贴身掩护小队。", bot);
			}
		}
	}

	int slotCounter[MAXPLAYERS + 1];
	for (int b = 0; b < botCount; b++)
	{
		int bot = bots[b];
		int hum = g_iFormationLeader[bot];
		if (hum > 0)
		{
			g_iFormSlotIdx[bot]   = slotCounter[hum]++;
			g_iFormSlotTotal[bot] = countForHuman[hum];
		}
	}
}

void Formation_UpdateHeading(int leader, float now)
{
	#pragma unused now
	float leaderPos[3], eyeAng[3], vel[3];
	GetClientAbsOrigin(leader, leaderPos);
	GetClientEyeAngles(leader, eyeAng);
	GetEntPropVector(leader, Prop_Data, "m_vecVelocity", vel);

	float speedXY = SquareRoot(vel[0] * vel[0] + vel[1] * vel[1]);
	float desiredYaw = eyeAng[1];

	if (!g_bFormLeaderYawInit[leader])
	{
		g_fFormLeaderYaw[leader]        = desiredYaw;
		g_fFormAnchorPos[leader]        = leaderPos;
		g_bFormLeaderYawInit[leader]    = true;
		g_bFormLeaderStationary[leader] = true;
		return;
	}

	// Only rotate formation heading when the human is ACTUALLY walking/relocating (speed >= 70 & moved >= 55u from anchor).
	// Standing still and turning the mouse (even 180/360 deg) NEVER swings bots in circles around the human!
	float movedFromAnchor = BotAI_GetDistXY(leaderPos, g_fFormAnchorPos[leader]);
	if (speedXY >= 70.0 && movedFromAnchor >= 55.0)
	{
		g_bFormLeaderStationary[leader] = false;
		g_fFormAnchorPos[leader]        = leaderPos;

		float velYaw = RadToDeg(ArcTangent2(vel[1], vel[0]));
		float moveVsEye = FloatAbs(BotAI_NormalizeAngle(velYaw - desiredYaw));
		if (moveVsEye <= 75.0)
		{
			// Walking forward -> smoothly track travel/view direction
			float diff = BotAI_NormalizeAngle(desiredYaw - g_fFormLeaderYaw[leader]);
			g_fFormLeaderYaw[leader] = BotAI_NormalizeAngle(g_fFormLeaderYaw[leader] + diff * 0.45);
		}
		else
		{
			// Backpedaling / strafing while shooting -> track actual travel direction gently so bots don't orbit into muzzle
			float diff = BotAI_NormalizeAngle(velYaw - g_fFormLeaderYaw[leader]);
			g_fFormLeaderYaw[leader] = BotAI_NormalizeAngle(g_fFormLeaderYaw[leader] + diff * 0.25);
		}
		return;
	}

	// Stationary or tiny in-place micro-step: lock formation heading!
	g_bFormLeaderStationary[leader] = (speedXY < 45.0 || movedFromAnchor < 45.0);
}

void Formation_GetModeName(int mode, char buffer[48])
{
	switch (mode)
	{
		case FORM_FRONT3_1: strcopy(buffer, sizeof(buffer), "1: 前排三人环形 + 后排一人断后");
		case FORM_FRONT2_2: strcopy(buffer, sizeof(buffer), "2: 前排两人 + 后排两人");
		default:            strcopy(buffer, sizeof(buffer), "0: 身后360度侍卫菱形");
	}
}

void Formation_GetSector(int mode, int slotIdx, int slotTotal, float &posOff, float &watchOff, float &distScale, char name[28])
{
	distScale = 1.0;

	if (slotTotal <= 1)
	{
		if (mode == FORM_FRONT2_2) { posOff = -135.0; watchOff = 180.0; strcopy(name, sizeof(name), "右后护卫"); }
		else                       { posOff = 180.0;  watchOff = 180.0; strcopy(name, sizeof(name), "正后6点断后"); }
		return;
	}

	if (mode == FORM_FRONT3_1)
	{
		if (slotTotal == 2)
		{
			if (slotIdx == 0) { posOff = 58.0;  watchOff = 42.0;  strcopy(name, sizeof(name), "前环左翼"); }
			else              { posOff = 180.0; watchOff = 180.0; distScale = 0.78; strcopy(name, sizeof(name), "后排贴身断后"); }
			return;
		}
		if (slotTotal == 3)
		{
			if (slotIdx == 0)      { posOff = 58.0;  watchOff = 45.0;  strcopy(name, sizeof(name), "前环左翼"); }
			else if (slotIdx == 1) { posOff = -58.0; watchOff = -45.0; strcopy(name, sizeof(name), "前环右翼"); }
			else                   { posOff = 180.0; watchOff = 180.0; distScale = 0.78; strcopy(name, sizeof(name), "后排贴身6点"); }
			return;
		}
		if (slotIdx == 0)      { posOff = 55.0;  watchOff = 45.0;  strcopy(name, sizeof(name), "前环左翼"); }
		else if (slotIdx == 1) { posOff = -55.0; watchOff = -45.0; strcopy(name, sizeof(name), "前环右翼"); }
		else
		{
			float t = float(slotIdx - 2) / float(slotTotal - 3 > 0 ? slotTotal - 3 : 1);
			posOff = BotAI_NormalizeAngle(120.0 + t * 120.0);
			watchOff = posOff;
			distScale = 0.82;
			FormatEx(name, sizeof(name), "后环掩护#%d", slotIdx - 1);
		}
		return;
	}

	if (mode == FORM_FRONT2_2)
	{
		if (slotTotal == 2)
		{
			if (slotIdx == 0) { posOff = -75.0; watchOff = -25.0; distScale = 0.95; strcopy(name, sizeof(name), "前排右卫"); }
			else              { posOff = 160.0; watchOff = 180.0; distScale = 1.2;  strcopy(name, sizeof(name), "后排断后"); }
			return;
		}
		if (slotTotal == 3)
		{
			if (slotIdx == 0)      { posOff = -75.0;  watchOff = -25.0;  distScale = 0.95; strcopy(name, sizeof(name), "前排右卫"); }
			else if (slotIdx == 1) { posOff = 150.0;  watchOff = 140.0;  distScale = 1.2;  strcopy(name, sizeof(name), "后排左卫"); }
			else                   { posOff = -140.0; watchOff = -140.0; distScale = 1.2;  strcopy(name, sizeof(name), "后排右卫"); }
			return;
		}

		int frontCount = (slotTotal - 1) / 2;
		if (slotIdx < frontCount)
		{
			float side = (slotIdx % 2 == 0) ? -1.0 : 1.0;
			posOff   = side * (65.0 + float(slotIdx / 2) * 18.0);
			watchOff = side * 30.0;
			FormatEx(name, sizeof(name), "前排梯队#%d", slotIdx + 1);
		}
		else
		{
			int rIdx = slotIdx - frontCount;
			int rTotal = slotTotal - frontCount;
			float t = (rTotal > 1) ? (float(rIdx) / float(rTotal - 1)) : 0.5;
			posOff    = BotAI_NormalizeAngle(130.0 + t * 100.0);
			watchOff  = posOff;
			distScale = 1.2;
			FormatEx(name, sizeof(name), "后排梯队#%d", rIdx + 1);
		}
		return;
	}

	if (slotTotal == 2)
	{
		if (slotIdx == 0) { posOff = 135.0;  watchOff = 125.0;  strcopy(name, sizeof(name), "左后8点"); }
		else              { posOff = -135.0; watchOff = -125.0; strcopy(name, sizeof(name), "右后4点"); }
		return;
	}
	if (slotTotal == 3)
	{
		if (slotIdx == 0)      { posOff = 112.0;  watchOff = 90.0;  strcopy(name, sizeof(name), "左翼9点"); }
		else if (slotIdx == 1) { posOff = -112.0; watchOff = -90.0; strcopy(name, sizeof(name), "右翼3点"); }
		else                   { posOff = 180.0;  watchOff = 180.0; strcopy(name, sizeof(name), "正后6点"); }
		return;
	}

	float t = float(slotIdx) / float(slotTotal - 1);
	posOff   = BotAI_NormalizeAngle(100.0 + t * 160.0);
	watchOff = BotAI_NormalizeAngle(85.0 + t * 190.0);
	FormatEx(name, sizeof(name), "外圈防区#%d", slotIdx + 1);
}

// Returns true if this bot is assigned to cover the squad's rear (6 o'clock / back flank)
bool Formation_IsRearGuardBot(int bot)
{
	if (bot <= 0 || bot > MaxClients || g_iFormSlotTotal[bot] <= 0) return false;
	float posOff, watchOff, dScale;
	char dummy[28];
	Formation_GetSector(g_iFormMode, g_iFormSlotIdx[bot], g_iFormSlotTotal[bot], posOff, watchOff, dScale, dummy);
	return (FloatAbs(posOff) >= 120.0 || FloatAbs(watchOff) >= 120.0);
}

// Keeps formation slots at least 120u clear of any active / recently used ladder exit so teammates climbing up are never blocked!
void Formation_PushSlotAwayFromLadders(int leader, float slotPos[3], float now)
{
	if (!g_bFormLadderQueue || g_iLadderCount <= 0) return;

	for (int k = 0; k < g_iLadderCount; k++)
	{
		if (g_fLadderLastUsed[k] <= 0.0 || (now - g_fLadderLastUsed[k]) > 22.0) continue;
		if (slotPos[2] < (g_fLadderMaxZ[k] - 48.0) || slotPos[2] > (g_fLadderMaxZ[k] + 84.0)) continue;

		float dx = slotPos[0] - g_fLadderCenter[k][0];
		float dy = slotPos[1] - g_fLadderCenter[k][1];
		float dXY = SquareRoot(dx * dx + dy * dy);
		if (dXY >= 118.0) continue;

		float baseYaw;
		if (dXY > 4.0)
		{
			baseYaw = RadToDeg(ArcTangent2(dy, dx));
		}
		else
		{
			baseYaw = g_fFormLeaderYaw[leader];
		}

		static const float offsets[8] = { 0.0, 40.0, -40.0, 80.0, -80.0, 120.0, -120.0, 180.0 };
		for (int a = 0; a < 8; a++)
		{
			float rad = DegToRad(BotAI_NormalizeAngle(baseYaw + offsets[a]));
			float cand[3];
			cand[0] = g_fLadderCenter[k][0] + Cosine(rad) * 128.0;
			cand[1] = g_fLadderCenter[k][1] + Sine(rad) * 128.0;
			cand[2] = slotPos[2];

			if (BotAI_HasWalkableDirectPath(leader, slotPos, cand))
			{
				Address area = L4D_GetNearestNavArea(cand, 64.0, false, false, false, TEAM_SURVIVOR);
				if (area != Address_Null && !L4D_NavArea_IsBlocked(area, TEAM_SURVIVOR, false))
				{
					float nz = L4D_NavArea_GetZ(area, cand);
					if (FloatAbs(nz - slotPos[2]) <= 48.0)
					{
						slotPos[0] = cand[0];
						slotPos[1] = cand[1];
						slotPos[2] = nz;
						return;
					}
				}
			}
		}
	}
}

void Formation_ComputeSafePos(int leader, const float leaderPos[3], float headingYaw, float posOff, float dist, float outPos[3])
{
	float rad = DegToRad(BotAI_NormalizeAngle(headingYaw + posOff));
	float idealPos[3];
	idealPos[0] = leaderPos[0] + Cosine(rad) * dist;
	idealPos[1] = leaderPos[1] + Sine(rad) * dist;
	idealPos[2] = leaderPos[2];

	float frac;
	if (!BotAI_TraceWalkStep(leader, leaderPos, idealPos, frac))
	{
		if (frac > 0.32)
		{
			float pull = frac * 0.78;
			idealPos[0] = leaderPos[0] + (idealPos[0] - leaderPos[0]) * pull;
			idealPos[1] = leaderPos[1] + (idealPos[1] - leaderPos[1]) * pull;
		}
		else
		{
			float rearRad = DegToRad(BotAI_NormalizeAngle(headingYaw + 180.0));
			float rearPos[3];
			rearPos[0] = leaderPos[0] + Cosine(rearRad) * (dist * 0.72);
			rearPos[1] = leaderPos[1] + Sine(rearRad) * (dist * 0.72);
			rearPos[2] = leaderPos[2];

			float rearFrac;
			if (BotAI_TraceWalkStep(leader, leaderPos, rearPos, rearFrac))
			{
				idealPos = rearPos;
			}
			else if (rearFrac > 0.35)
			{
				float rPull = rearFrac * 0.78;
				idealPos[0] = leaderPos[0] + (rearPos[0] - leaderPos[0]) * rPull;
				idealPos[1] = leaderPos[1] + (rearPos[1] - leaderPos[1]) * rPull;
			}
			else
			{
				idealPos = leaderPos;
			}
		}
	}

	// Proactively nudge formation slot sideways out of the human leader's active gun line!
	BotAI_NudgeSlotOutOfHumanFireLine(leader, idealPos, 54.0, 320.0);

	// Keep formation slots clear of active ladder exits (prevents clustering around manhole rims!)
	Formation_PushSlotAwayFromLadders(leader, idealPos, GetGameTime());

	// Keep formation slots clear of calm Witches so bots never park inside a Witch's aggro radius!
	Witch_PushSlotAwayFromCalm(leader, idealPos);

	// Final solid-obstacle & continuous-ground verification so slotPos is NEVER placed outside a train car wall,
	// closed door, fence, or floating out over a bridge railing / open stairwell!
	float verifyFrac;
	if (!BotAI_TraceWalkStep(leader, leaderPos, idealPos, verifyFrac))
	{
		if (verifyFrac > 0.32)
		{
			float vPull = verifyFrac * 0.78;
			idealPos[0] = leaderPos[0] + (idealPos[0] - leaderPos[0]) * vPull;
			idealPos[1] = leaderPos[1] + (idealPos[1] - leaderPos[1]) * vPull;
		}
		else
		{
			idealPos = leaderPos;
		}
	}
	if (BotAI_GetDistXY(leaderPos, idealPos) > 12.0 && !BotAI_HasWalkableGroundAlong(leader, leaderPos, idealPos))
	{
		idealPos = leaderPos;
	}

	bool leaderInEnd = BotAI_IsInEndSafeOrEscapeCached(leader, GetGameTime());

	Address area = L4D_GetNearestNavArea(idealPos, 85.0, false, false, false, TEAM_SURVIVOR);
	if (area != Address_Null && !L4D_NavArea_IsBlocked(area, TEAM_SURVIVOR, false))
	{
		float navZ = L4D_NavArea_GetZ(area, idealPos);
		if (FloatAbs(navZ - leaderPos[2]) <= 30.0)
		{
			float candOut[3];
			candOut[0] = idealPos[0];
			candOut[1] = idealPos[1];
			candOut[2] = navZ;

			if (!BotAI_IsHazardNear(candOut, 10000.0) && (!leaderInEnd || BotAI_IsPosInEndSafeOrEscape(candOut)))
			{
				outPos = candOut;
				return;
			}
		}
	}

	outPos = leaderPos;
}

// Finds a clear landing spot ON THE LEADER'S PLATFORM (away from the staircase rim and not inside the human's hitbox!)
// so bots climbing narrow stairs step cleanly onto the upper deck and fan out instead of jamming at the top step!
void Formation_ComputeUpperPlatformGoal(int leader, const float leaderPos[3], const float botPos[3], float headingYaw, int slotIdx, const float baseSlotPos[3], float outGoal[3])
{
	if (FloatAbs(baseSlotPos[2] - leaderPos[2]) <= 24.0
		&& BotAI_GetDistXY(baseSlotPos, leaderPos) >= 40.0
		&& BotAI_HasWalkableDirectPath(leader, leaderPos, baseSlotPos))
	{
		outGoal = baseSlotPos;
		return;
	}

	// Prefer moving PAST the human deeper onto the upper deck (away from the lower stair approach)
	float awayX = leaderPos[0] - botPos[0];
	float awayY = leaderPos[1] - botPos[1];
	float prefYaw = ((awayX * awayX + awayY * awayY) > 16.0)
		? RadToDeg(ArcTangent2(awayY, awayX))
		: headingYaw;

	// Fan out different bots slightly left/right so 2~3 bots climbing the same stairs don't fight for one exact tile
	float slotSpread = (slotIdx == 0) ? 0.0 : ((slotIdx % 2 == 1) ? 35.0 : -35.0);
	static const float offsets[8] = { 0.0, 35.0, -35.0, 70.0, -70.0, 110.0, -110.0, 150.0 };
	static const float radii[2]   = { 95.0, 60.0 };

	for (int r = 0; r < 2; r++)
	{
		float radDist = radii[r];
		for (int a = 0; a < 8; a++)
		{
			float deg = BotAI_NormalizeAngle(prefYaw + slotSpread + offsets[a]);
			float rad = DegToRad(deg);
			float cand[3];
			cand[0] = leaderPos[0] + Cosine(rad) * radDist;
			cand[1] = leaderPos[1] + Sine(rad) * radDist;
			cand[2] = leaderPos[2];

			if (!BotAI_HasWalkableDirectPath(leader, leaderPos, cand)) continue;

			Address area = L4D_GetNearestNavArea(cand, 64.0, false, false, false, TEAM_SURVIVOR);
			if (area == Address_Null || L4D_NavArea_IsBlocked(area, TEAM_SURVIVOR, false)) continue;

			float nz = L4D_NavArea_GetZ(area, cand);
			if (FloatAbs(nz - leaderPos[2]) > 24.0) continue;

			cand[2] = nz;
			outGoal = cand;
			return;
		}
	}

	outGoal = leaderPos;
}

bool Formation_HasMajorThreat(const float botPos[3], const float enragedWitchPos[8][3], int enragedWitchCount)
{
	float sPos[3];
	for (int i = 1; i <= MaxClients; i++)
	{
		if (IsClientInGame(i) && GetClientTeam(i) == TEAM_SURVIVOR && IsPlayerAlive(i) && L4D_IsPlayerPinned(i))
		{
			GetClientAbsOrigin(i, sPos);
			if (GetVectorDistance(botPos, sPos, true) <= 1000000.0) return true;
		}
	}

	if (g_fFormCombatSqr > 0.0 || g_fFormTankSqr > 0.0)
	{
		float infPos[3];
		for (int i = 1; i <= MaxClients; i++)
		{
			if (!IsClientInGame(i) || GetClientTeam(i) != TEAM_INFECTED || !IsPlayerAlive(i)) continue;
			if (GetEntProp(i, Prop_Send, "m_isGhost") != 0) continue;

			int zClass = GetEntProp(i, Prop_Send, "m_zombieClass");
			float limSqr = (zClass == ZOMBIE_TANK) ? g_fFormTankSqr : g_fFormCombatSqr;
			if (limSqr <= 0.0) continue;

			GetClientAbsOrigin(i, infPos);
			if (GetVectorDistance(botPos, infPos, true) <= limSqr) return true;
		}
	}

	for (int w = 0; w < enragedWitchCount; w++)
	{
		if (GetVectorDistance(botPos, enragedWitchPos[w], true) <= 202500.0) return true;
	}

	return false;
}

// Finds nearest cached map ladder (or recent human ladder) whose horizontal column & vertical span matches pos
bool Formation_FindNearbyLadder(const float pos[3], float maxXY, float zPad, float outLadderPos[3])
{
	float bestD = maxXY;
	bool found = false;

	for (int k = 0; k < g_iLadderCount; k++)
	{
		if (pos[2] < (g_fLadderMinZ[k] - zPad) || pos[2] > (g_fLadderMaxZ[k] + zPad)) continue;
		float dx = pos[0] - g_fLadderCenter[k][0];
		float dy = pos[1] - g_fLadderCenter[k][1];
		float d = SquareRoot(dx * dx + dy * dy);
		if (d <= bestD)
		{
			bestD = d;
			outLadderPos[0] = g_fLadderCenter[k][0];
			outLadderPos[1] = g_fLadderCenter[k][1];
			outLadderPos[2] = g_fLadderCenter[k][2];
			found = true;
		}
	}

	float now = GetGameTime();
	for (int h = 1; h <= MaxClients; h++)
	{
		if (g_fHumanLastLadderTime[h] > 0.0 && (now - g_fHumanLastLadderTime[h]) <= 18.0)
		{
			if (FloatAbs(pos[2] - g_fHumanLastLadderPos[h][2]) <= 240.0)
			{
				float dx = pos[0] - g_fHumanLastLadderPos[h][0];
				float dy = pos[1] - g_fHumanLastLadderPos[h][1];
				float d = SquareRoot(dx * dx + dy * dy);
				if (d <= bestD)
				{
					bestD = d;
					outLadderPos = g_fHumanLastLadderPos[h];
					found = true;
				}
			}
		}
	}

	return found;
}

// Finds an unobstructed, ground-verified spot >= 115u away from a ladder exit so the climber never blocks the top rim!
bool Formation_ComputeLadderClearGoal(int bot, const float ladTopPos[3], float outGoal[3])
{
	float botPos[3];
	GetClientAbsOrigin(bot, botPos);

	float prefYaw = 0.0;
	bool hasLeaderPref = false;
	float leaderPos[3];
	int leader = g_iFormationLeader[bot];
	if (BotAI_IsAliveHuman(leader))
	{
		GetClientAbsOrigin(leader, leaderPos);
		if (FloatAbs(leaderPos[2] - botPos[2]) <= 64.0 && BotAI_GetDistXY(leaderPos, ladTopPos) >= 105.0)
		{
			prefYaw = RadToDeg(ArcTangent2(leaderPos[1] - ladTopPos[1], leaderPos[0] - ladTopPos[0]));
			hasLeaderPref = true;
		}
	}

	if (!hasLeaderPref)
	{
		float awayX = botPos[0] - ladTopPos[0];
		float awayY = botPos[1] - ladTopPos[1];
		if ((awayX * awayX + awayY * awayY) > 16.0)
		{
			prefYaw = RadToDeg(ArcTangent2(awayY, awayX));
		}
		else
		{
			float ang[3];
			GetClientEyeAngles(bot, ang);
			prefYaw = ang[1];
		}
	}

	static const float offsets[10] = { 0.0, 35.0, -35.0, 70.0, -70.0, 105.0, -105.0, 140.0, -140.0, 180.0 };
	static const float radii[2]    = { 132.0, 96.0 };

	bool found = false;
	float bestScore = -999999.0;
	float bestGoal[3];

	for (int r = 0; r < 2; r++)
	{
		float radius = radii[r];
		for (int a = 0; a < 10; a++)
		{
			float rad = DegToRad(BotAI_NormalizeAngle(prefYaw + offsets[a]));
			float cand[3];
			cand[0] = ladTopPos[0] + Cosine(rad) * radius;
			cand[1] = ladTopPos[1] + Sine(rad) * radius;
			cand[2] = botPos[2];

			if (!BotAI_HasWalkableDirectPath(bot, botPos, cand)) continue;

			Address area = L4D_GetNearestNavArea(cand, 64.0, false, false, false, TEAM_SURVIVOR);
			if (area == Address_Null || L4D_NavArea_IsBlocked(area, TEAM_SURVIVOR, false)) continue;

			float nz = L4D_NavArea_GetZ(area, cand);
			if (FloatAbs(nz - botPos[2]) > 44.0) continue;
			cand[2] = nz;

			float dLad = BotAI_GetDistXY(cand, ladTopPos);
			if (dLad < 88.0) continue;

			// Avoid landing right on top of another grounded survivor
			bool crowded = false;
			float minTeammate = 200.0;
			float oPos[3];
			for (int o = 1; o <= MaxClients; o++)
			{
				if (o == bot || !IsClientInGame(o) || GetClientTeam(o) != TEAM_SURVIVOR || !IsPlayerAlive(o)) continue;
				if (GetEntityMoveType(o) == MOVETYPE_LADDER) continue;
				GetClientAbsOrigin(o, oPos);
				if (FloatAbs(oPos[2] - cand[2]) > 64.0) continue;
				float dO = BotAI_GetDistXY(cand, oPos);
				if (dO < 36.0) { crowded = true; break; }
				if (dO < minTeammate) minTeammate = dO;
			}
			if (crowded) continue;

			float score = dLad * 1.4 + minTeammate * 0.5 - FloatAbs(offsets[a]) * 0.35;
			if (hasLeaderPref)
			{
				score -= BotAI_GetDistXY(cand, leaderPos) * 0.25;
			}
			if (score > bestScore)
			{
				bestScore = score;
				bestGoal  = cand;
				found     = true;
			}
		}
		if (found) break;
	}

	if (found)
	{
		outGoal = bestGoal;
		return true;
	}
	return false;
}

void Formation_TriggerLadderClear(int bot, const float ladTopPos[3], float now)
{
	if (!BotAI_IsAliveBot(bot) || g_bHazardEscaping[bot]) return;
	if (L4D_IsPlayerIncapacitated(bot) || L4D_IsPlayerPinned(bot) || L4D_IsPlayerHangingFromLedge(bot)) return;

	float goal[3];
	if (Formation_ComputeLadderClearGoal(bot, ladTopPos, goal))
	{
		g_bLadderClearing[bot]    = true;
		g_fLadderClearUntil[bot]  = now + 2.2;
		g_fLadderClearAnchor[bot] = ladTopPos;
		g_fLadderClearGoal[bot]   = goal;
		g_bLadderWaiting[bot]     = false;
		g_bFormStrafeSlot[bot]    = false;
		Formation_ReleaseFollow(bot, true);
	}
}

// Strict one-by-one ladder climbing controller + active top-exit clearance: prevents bots blocking ladder exits & falling!
void Formation_UpdateLadderQueue(float now)
{
	for (int i = 1; i <= MaxClients; i++)
	{
		g_bLadderWaiting[i] = false;
	}

	if (!g_bFormLadderQueue)
	{
		g_iLadderTurnBot     = 0;
		g_bLadderTurnWasOn   = false;
		g_fLadderTurnOffTime = 0.0;
		for (int i = 1; i <= MaxClients; i++) g_bLadderClearing[i] = false;
		return;
	}

	// Collect all active climbers (humans AND bots currently on MOVETYPE_LADDER) and dynamically cache every ladder!
	int climbers[MAXPLAYERS + 1];
	float climberPos[MAXPLAYERS + 1][3];
	int climbCount = 0;
	float curPos[3];

	for (int i = 1; i <= MaxClients; i++)
	{
		if (!IsClientInGame(i) || GetClientTeam(i) != TEAM_SURVIVOR || !IsPlayerAlive(i))
		{
			g_bWasOnLadder[i]    = false;
			g_bLadderClearing[i] = false;
			continue;
		}

		GetClientAbsOrigin(i, curPos);
		if (GetEntityMoveType(i) == MOVETYPE_LADDER)
		{
			climbers[climbCount] = i;
			climberPos[climbCount] = curPos;
			g_bWasOnLadder[i]      = true;
			g_fBotLastLadderPos[i] = curPos;
			g_bLadderClearing[i]   = false;
			Formation_RecordObservedLadder(curPos, now);
			if (!IsFakeClient(i))
			{
				g_fHumanLastLadderPos[i]  = curPos;
				g_fHumanLastLadderTime[i] = now;
			}
			climbCount++;
		}
		else
		{
			if (IsFakeClient(i) && g_bWasOnLadder[i])
			{
				g_bWasOnLadder[i] = false;
				// Just stepped off the ladder near the top rim -> sprint clear of the hole immediately!
				if (curPos[2] >= g_fBotLastLadderPos[i][2] - 28.0)
				{
					Formation_TriggerLadderClear(i, g_fBotLastLadderPos[i], now);
				}
			}

			// Consume deferred ladder-rim clear requests flagged from OnPlayerRunCmd (keeps RunCmd frame-time flat!)
			if (IsFakeClient(i) && g_bLadderNeedClear[i])
			{
				g_bLadderNeedClear[i] = false;
				if (!g_bLadderClearing[i])
				{
					Formation_TriggerLadderClear(i, g_fLadderNeedClearPos[i], now);
				}
			}

			if (g_bLadderClearing[i])
			{
				float dClear = BotAI_GetDistXY(curPos, g_fLadderClearAnchor[i]);
				if (dClear >= 108.0 || now >= g_fLadderClearUntil[i] || L4D_IsPlayerIncapacitated(i) || L4D_IsPlayerPinned(i))
				{
					g_bLadderClearing[i] = false;
				}
			}
		}
	}

	// Update / retire existing climbing turn holder — DO NOT hand off turn until climber has cleared top rim (or timed out)
	if (g_iLadderTurnBot > 0)
	{
		if (!BotAI_IsAliveBot(g_iLadderTurnBot) || L4D_IsPlayerIncapacitated(g_iLadderTurnBot) || L4D_IsPlayerPinned(g_iLadderTurnBot))
		{
			g_iLadderTurnBot     = 0;
			g_bLadderTurnWasOn   = false;
			g_fLadderTurnOffTime = 0.0;
			g_fLadderStallStart  = 0.0;
		}
		else if (GetEntityMoveType(g_iLadderTurnBot) == MOVETYPE_LADDER)
		{
			g_bLadderTurnWasOn   = true;
			g_fLadderTurnOffTime = 0.0;
			GetClientAbsOrigin(g_iLadderTurnBot, g_fLadderTurnPos);
			if (g_fLadderStallStart <= 0.0 || FloatAbs(g_fLadderTurnPos[2] - g_fLadderLastClimbZ) >= 12.0)
			{
				g_fLadderLastClimbZ = g_fLadderTurnPos[2];
				g_fLadderStallStart = now;
			}
			if ((now - g_fLadderStallStart) >= 5.0)
			{
				g_iLadderTurnBot      = 0;
				g_bLadderTurnWasOn    = false;
				g_fLadderTurnOffTime  = 0.0;
				g_fLadderStallStart   = 0.0;
				g_fLadderTurnCooldown = now + 1.5;
			}
			else if (now + 1.8 > g_fLadderTurnUntil)
			{
				g_fLadderTurnUntil = now + 1.8;
			}
		}
		else
		{
			float tPos[3];
			GetClientAbsOrigin(g_iLadderTurnBot, tPos);
			float dTurn = BotAI_GetDistXY(tPos, g_fLadderTurnPos);
			if (g_bLadderTurnWasOn)
			{
				if (g_fLadderTurnOffTime <= 0.0) g_fLadderTurnOffTime = now;
				// Wait until the bot who just climbed up has moved >= 95u off the manhole rim (or 1.8s timeout / fell down)
				if (dTurn >= 95.0 || (now - g_fLadderTurnOffTime) >= 1.8 || tPos[2] < (g_fLadderTurnPos[2] - 60.0))
				{
					g_iLadderTurnBot     = 0;
					g_bLadderTurnWasOn   = false;
					g_fLadderTurnOffTime = 0.0;
					g_fLadderStallStart  = 0.0;
				}
			}
			else if (now >= g_fLadderTurnUntil || dTurn > 105.0)
			{
				g_iLadderTurnBot      = 0;
				g_bLadderTurnWasOn    = false;
				g_fLadderTurnOffTime  = 0.0;
				g_fLadderStallStart   = 0.0;
				if (now >= g_fLadderTurnUntil) g_fLadderTurnCooldown = now + 1.5;
			}
		}
	}

	float botPos[3], leaderPos[3], ladPos[3];

	// Pass 1: Active climber protection — bots AT THE TOP clear away (>= 120u); bots AT THE BOTTOM wait cleanly back!
	for (int b = 1; b <= MaxClients; b++)
	{
		if (!BotAI_IsAliveBot(b) || GetEntityMoveType(b) == MOVETYPE_LADDER) continue;
		if (L4D_IsPlayerIncapacitated(b) || L4D_IsPlayerPinned(b) || L4D_IsPlayerHangingFromLedge(b)) continue;
		if (g_bHazardEscaping[b]) continue;

		GetClientAbsOrigin(b, botPos);
		for (int c = 0; c < climbCount; c++)
		{
			if (climbers[c] == b) continue;
			float dXY = BotAI_GetDistXY(botPos, climberPos[c]);
			float dz  = botPos[2] - climberPos[c][2];

			// Bot is standing near the UPPER exit of an actively climbed ladder -> actively move clear of the rim!
			if (dXY < 118.0 && dz >= -24.0 && dz <= 220.0)
			{
				if (!g_bLadderClearing[b])
				{
					Formation_TriggerLadderClear(b, climberPos[c], now);
				}
				break;
			}

			// Bot is at the LOWER approach of an actively climbed ladder -> wait cleanly back and cover!
			if (dXY <= 155.0 && dz < -24.0 && dz >= -280.0)
			{
				g_bLadderWaiting[b]      = true;
				g_fLadderWaitAvoid[b][0] = climberPos[c][0];
				g_fLadderWaitAvoid[b][1] = climberPos[c][1];
				break;
			}
		}
	}

	// Pass 2: Before grabbing an unoccupied survivor ladder, grant the turn permit to ONLY ONE bot right at the ladder mouth
	if (g_iLadderTurnBot == 0 && now >= g_fLadderTurnCooldown)
	{
		int bestBot = 0;
		float bestDist = 82.0;
		float bestLad[3];

		for (int b = 1; b <= MaxClients; b++)
		{
			if (!BotAI_IsAliveBot(b) || g_bLadderWaiting[b] || g_bLadderClearing[b] || GetEntityMoveType(b) == MOVETYPE_LADDER) continue;
			if (L4D_IsPlayerIncapacitated(b) || L4D_IsPlayerPinned(b) || L4D_IsPlayerHangingFromLedge(b)) continue;
			if (g_bHazardEscaping[b] || g_bFormationRescuing[b] || g_bReviveGoing[b] || g_bDoorClosingBot[b] || g_bTriggerActive[b]) continue;

			int leader = g_iFormationLeader[b];
			if (!BotAI_IsAliveHuman(leader)) continue;

			GetClientAbsOrigin(b, botPos);
			GetClientAbsOrigin(leader, leaderPos);
			if (FloatAbs(leaderPos[2] - botPos[2]) < 56.0) continue;

			if (Formation_FindNearbyLadder(botPos, 80.0, 48.0, ladPos))
			{
				float d = BotAI_GetDistXY(botPos, ladPos);
				if (d < bestDist)
				{
					bestDist = d;
					bestBot  = b;
					bestLad  = ladPos;
				}
			}
		}

		if (bestBot > 0)
		{
			g_iLadderTurnBot     = bestBot;
			g_fLadderTurnPos     = bestLad;
			g_fLadderTurnUntil   = now + 3.0;
			g_fLadderTurnOffTime = 0.0;
			g_bLadderTurnWasOn   = false;
		}
	}

	// Hold back every OTHER bot crowding the same ladder shaft, and proactively clear any bot standing at its top exit!
	if (g_iLadderTurnBot > 0)
	{
		float turnBotPos[3];
		GetClientAbsOrigin(g_iLadderTurnBot, turnBotPos);

		for (int b = 1; b <= MaxClients; b++)
		{
			if (b == g_iLadderTurnBot || !BotAI_IsAliveBot(b) || g_bLadderWaiting[b] || GetEntityMoveType(b) == MOVETYPE_LADDER) continue;
			if (L4D_IsPlayerIncapacitated(b) || L4D_IsPlayerPinned(b) || L4D_IsPlayerHangingFromLedge(b)) continue;
			if (g_bHazardEscaping[b]) continue;

			GetClientAbsOrigin(b, botPos);
			float dXY = BotAI_GetDistXY(botPos, g_fLadderTurnPos);
			float dZ  = FloatAbs(botPos[2] - g_fLadderTurnPos[2]);
			if (dXY > 96.0 || dZ > 180.0) continue;

			// If this bot is already UP TOP near the exit while g_iLadderTurnBot is climbing from below -> clear the rim!
			if (botPos[2] >= turnBotPos[2] + 48.0 && dXY < 115.0)
			{
				if (!g_bLadderClearing[b])
				{
					Formation_TriggerLadderClear(b, g_fLadderTurnPos, now);
				}
			}
			else if (!g_bLadderClearing[b])
			{
				g_bLadderWaiting[b]      = true;
				g_fLadderWaitAvoid[b][0] = g_fLadderTurnPos[0];
				g_fLadderWaitAvoid[b][1] = g_fLadderTurnPos[1];
			}
		}
	}
}

// Assigns standing bots to pull up ledge-hanging or revive incapacitated teammates WITHOUT formation dragging them back!
void Formation_UpdateReviveAssist(float now)
{
	bool prevGoing[MAXPLAYERS + 1];
	for (int i = 1; i <= MaxClients; i++)
	{
		prevGoing[i]      = g_bReviveGoing[i];
		g_bReviveGoing[i] = false;
	}

	// Collect teammates needing help: Pass 0 = hanging from ledge (urgent!), Pass 1 = incapacitated
	int victims[MAXPLAYERS + 1];
	int vCount = 0;

	for (int pass = 0; pass < 2; pass++)
	{
		for (int s = 1; s <= MaxClients; s++)
		{
			if (!IsClientInGame(s) || GetClientTeam(s) != TEAM_SURVIVOR || !IsPlayerAlive(s)) continue;
			if (L4D_IsPlayerPinned(s)) continue; // Handled by Pin Rescue first

			bool isLedge = L4D_IsPlayerHangingFromLedge(s);
			bool isIncap = L4D_IsPlayerIncapacitated(s);
			if (pass == 0 && !isLedge) continue;
			if (pass == 1 && (!isIncap || isLedge)) continue;

			// If a bot is ALREADY channeling revive on this victim, preserve its yield flag and skip assigning another bot
			int revOwner = GetEntPropEnt(s, Prop_Send, "m_reviveOwner");
			if (revOwner > 0 && revOwner <= MaxClients && IsClientInGame(revOwner) && IsPlayerAlive(revOwner))
			{
				if (IsFakeClient(revOwner))
				{
					g_bReviveGoing[revOwner]        = true;
					g_iReviveAssistTarget[revOwner] = s;
				}
				continue;
			}

			victims[vCount++] = s;
		}
	}

	float vPos[3], bPos[3];
	for (int idx = 0; idx < vCount; idx++)
	{
		int v = victims[idx];
		GetClientAbsOrigin(v, vPos);

		int bestBot = 0;
		float bestDist = 1150.0;

		for (int b = 1; b <= MaxClients; b++)
		{
			if (!BotAI_IsAliveBot(b) || g_bReviveGoing[b]) continue;
			if (L4D_IsPlayerIncapacitated(b) || L4D_IsPlayerHangingFromLedge(b) || L4D_IsPlayerPinned(b)) continue;
			if (g_bHazardEscaping[b] || g_bFormationRescuing[b] || g_bTriggerActive[b] || g_bWitchCrowning[b]
				|| g_bDoorClosingBot[b] || g_bLadderWaiting[b] || g_bLadderClearing[b] || g_bEndZoneEntering[b]
				|| GetEntityMoveType(b) == MOVETYPE_LADDER)
			{
				continue;
			}
			if (SafeRevive_ShouldBlock(b, v)) continue;

			GetClientAbsOrigin(b, bPos);
			float d = GetVectorDistance(bPos, vPos);
			// Small stickiness bonus so the same bot keeps finishing the rescue without oscillating
			float effD = (g_iReviveAssistTarget[b] == v && prevGoing[b]) ? (d - 120.0) : d;
			if (effD < bestDist)
			{
				bestDist = effD;
				bestBot  = b;
			}
		}

		if (bestBot > 0)
		{
			g_bReviveGoing[bestBot] = true;
			bool newlyAssigned = (g_iReviveAssistTarget[bestBot] != v || !prevGoing[bestBot]);
			g_iReviveAssistTarget[bestBot] = v;

			GetClientAbsOrigin(bestBot, bPos);
			float realDist = GetVectorDistance(bPos, vPos);

			// Immediately release any formation/strafe hold so native SurvivorReviveFriend walks straight to the victim!
			g_bFormStrafeSlot[bestBot]   = false;
			g_bFormCanOverwatch[bestBot] = false;

			if (newlyAssigned)
			{
				g_fReviveLastDist[bestBot]   = realDist;
				g_fReviveStallStart[bestBot] = now;
				g_fReviveNudgeUntil[bestBot] = 0.0;
				Formation_ReleaseFollow(bestBot, true);
			}
			else if (g_fReviveNudgeUntil[bestBot] > 0.0)
			{
				// Brief approach nudge active -> once close enough (<= 115u) or 1.1s elapsed, immediately hand back to native AI to hold +USE!
				if (realDist <= 115.0 || now >= g_fReviveNudgeUntil[bestBot])
				{
					g_fReviveNudgeUntil[bestBot] = 0.0;
					g_fReviveLastDist[bestBot]   = realDist;
					g_fReviveStallStart[bestBot] = now;
					BotAI_SafeResetBotMove(bestBot, MOD_REVIVE);
				}
			}
			else
			{
				// Release formation command if somehow still active
				if (g_bFormFollowing[bestBot]) Formation_ReleaseFollow(bestBot, true);

				// Anti-hesitation backup: if native AI hasn't moved closer for 3.0s while still > 135u away, nudge closer once!
				if (realDist <= 135.0 || (g_fReviveLastDist[bestBot] - realDist) >= 24.0)
				{
					g_fReviveLastDist[bestBot]   = realDist;
					g_fReviveStallStart[bestBot] = now;
				}
				else if ((now - g_fReviveStallStart[bestBot]) >= 3.0)
				{
					float nudgePos[3];
					nudgePos = vPos;
					if (L4D_IsPlayerHangingFromLedge(v))
					{
						Address ledgeArea = L4D_GetNearestNavArea(vPos, 160.0, true, false, false, TEAM_SURVIVOR);
						if (ledgeArea != Address_Null && !L4D_NavArea_IsBlocked(ledgeArea, TEAM_SURVIVOR, false))
						{
							L4D_GetNavAreaCenter(ledgeArea, nudgePos);
						}
					}
					g_fReviveNudgeUntil[bestBot] = now + 1.15;
					g_fReviveLastDist[bestBot]   = realDist;
					g_fReviveStallStart[bestBot] = now;
					L4D2_CommandABot(bestBot, 0, BOT_CMD_MOVE, nudgePos);
				}
			}
		}
	}

	// Clean up bots that finished reviving
	for (int b = 1; b <= MaxClients; b++)
	{
		if (!g_bReviveGoing[b])
		{
			if (g_fReviveNudgeUntil[b] > 0.0 && BotAI_IsAliveBot(b))
			{
				BotAI_SafeResetBotMove(b, MOD_REVIVE);
			}
			g_iReviveAssistTarget[b] = 0;
			g_fReviveLastDist[b]     = 0.0;
			g_fReviveStallStart[b]   = 0.0;
			g_fReviveNudgeUntil[b]   = 0.0;
		}
	}
}

Action Formation_Timer_Update(Handle timer)
{
	if (!g_bFormEnable)
	{
		return Plugin_Continue;
	}
	if (!L4D_HasAnySurvivorLeftSafeArea()) return Plugin_Continue;

	float now = GetGameTime();
	for (int h = 1; h <= MaxClients; h++)
	{
		if (BotAI_IsAliveHuman(h)) Formation_UpdateHeading(h, now);
	}

	// Update strict one-by-one ladder queue & ledge/incap revive yield BEFORE computing formation movement!
	Formation_UpdateLadderQueue(now);
	Formation_UpdateReviveAssist(now);

	// Single-pass collection of living commons & enraged Witches (eliminates 3x per-bot full-map entity scans!)
	float ciPos[128][3];
	int ciCount = 0;
	int ent = -1;
	while ((ent = FindEntityByClassname(ent, "infected")) != -1 && ciCount < 128)
	{
		if (!IsValidEntity(ent)) continue;
		if (GetEntProp(ent, Prop_Data, "m_lifeState") != 0 || GetEntProp(ent, Prop_Data, "m_iHealth") <= 0) continue;
		GetEntPropVector(ent, Prop_Send, "m_vecOrigin", ciPos[ciCount++]);
	}

	float enragedWitchPos[8][3];
	int enragedWitchCount = 0;
	ent = -1;
	while ((ent = FindEntityByClassname(ent, "witch")) != -1 && enragedWitchCount < 8)
	{
		if (!IsValidEntity(ent)) continue;
		if (GetEntPropFloat(ent, Prop_Send, "m_rage") < 0.99) continue;
		if (HasEntProp(ent, Prop_Data, "m_iHealth") && GetEntProp(ent, Prop_Data, "m_iHealth") <= 0) continue;
		GetEntPropVector(ent, Prop_Send, "m_vecOrigin", enragedWitchPos[enragedWitchCount++]);
	}

	float botPos[3], leaderPos[3], slotPos[3];
	char dummySector[28];

	for (int bot = 1; bot <= MaxClients; bot++)
	{
		g_bFormCanOverwatch[bot] = false;
		g_bFormStrafeSlot[bot]   = false;
		g_bEndZoneEntering[bot]  = false;
		g_bEndDoorYielding[bot]  = false;

		if (!BotAI_IsAliveBot(bot) || g_bFormationRescuing[bot] || g_bReviveGoing[bot] || g_bWitchCrowning[bot] || g_bCombatKitingTank[bot] || g_bCombatChargingDodge[bot])
		{
			g_bFormFollowing[bot] = false;
			g_bElevClimbing[bot]  = false;
			g_fFormFarSince[bot]  = 0.0;
			continue;
		}

		if (g_bLadderWaiting[bot] || g_bLadderClearing[bot])
		{
			// Yield ladder entry or actively clear the top exit rim before resuming formation!
			g_bElevClimbing[bot] = false;
			Formation_ReleaseFollow(bot, true);
			g_fFormFarSince[bot] = 0.0;
			continue;
		}

		int leader = g_iFormationLeader[bot];
		if (!BotAI_IsAliveHuman(leader))
		{
			g_bElevClimbing[bot] = false;
			Formation_ReleaseFollow(bot, true);
			g_fFormFarSince[bot] = 0.0;
			continue;
		}

		if (L4D_IsPlayerIncapacitated(bot) || L4D_IsPlayerHangingFromLedge(bot) || L4D_IsPlayerPinned(bot))
		{
			g_bFormFollowing[bot] = false;
			g_bElevClimbing[bot]  = false;
			g_fFormFarSince[bot]  = 0.0;
			continue;
		}

		if (GetEntPropEnt(bot, Prop_Send, "m_reviveTarget") > 0 || GetEntProp(bot, Prop_Send, "m_iCurrentUseAction") != 0)
		{
			g_bElevClimbing[bot] = false;
			Formation_ReleaseFollow(bot, true);
			g_fFormFarSince[bot] = 0.0;
			continue;
		}

		if (BotAI_IsHigherPriorityThanFormation(bot))
		{
			g_bFormFollowing[bot]    = false;
			g_bElevClimbing[bot]     = false;
			g_bFormStrafeSlot[bot]   = false;
			g_bFormCanOverwatch[bot] = false;
			g_fFormFarSince[bot]     = 0.0;
			continue;
		}

		GetClientAbsOrigin(bot, botPos);
		GetClientAbsOrigin(leader, leaderPos);

		// Compute nearest living common squared distance ONCE for this bot (reused for all range checks below!)
		float nearestCiSqr = 99999999.0;
		for (int c = 0; c < ciCount; c++)
		{
			float dSqr = GetVectorDistance(botPos, ciPos[c], true);
			if (dSqr < nearestCiSqr) nearestCiSqr = dSqr;
		}

		// Dedicated Ending Saferoom / Single-Door Train Car / Finale Rescue Vehicle Entry Logic!
		bool leaderInEnd = BotAI_IsInEndSafeOrEscapeCached(leader, now);
		bool botInEnd    = BotAI_IsInEndSafeOrEscapeCached(bot, now);
		float distToLeader = GetVectorDistance(botPos, leaderPos);

		if (g_fFormTeleportDist > 0.0 && distToLeader >= g_fFormTeleportDist
			&& !L4D_IsPlayerHangingFromLedge(leader)
			&& !L4D_IsInFirstCheckpoint(leader)
			&& (GetEntityFlags(leader) & (FL_ONGROUND | FL_DUCKING)) == FL_ONGROUND
			&& GetEntityMoveType(leader) != MOVETYPE_LADDER
			&& !BotAI_IsHazardNear(leaderPos, 10000.0))
		{
			if (g_fFormFarSince[bot] == 0.0) g_fFormFarSince[bot] = now;
			else if ((now - g_fFormFarSince[bot]) >= 8.0)
			{
				TeleportEntity(bot, leaderPos, NULL_VECTOR, view_as<float>({0.0, 0.0, 0.0}));
				g_fFormFarSince[bot] = 0.0;
				Formation_ReleaseFollow(bot, true);
				continue;
			}
		}
		else g_fFormFarSince[bot] = 0.0;

		if (leaderInEnd)
		{
			g_bElevClimbing[bot] = false;
			if (botInEnd)
			{
				// Both inside! If any alive teammate is STILL outside and we are clogging the single doorway, step deeper inside!
				bool anyOutside = false;
				for (int s = 1; s <= MaxClients; s++)
				{
					if (s != bot && IsClientInGame(s) && GetClientTeam(s) == TEAM_SURVIVOR && IsPlayerAlive(s)
						&& !L4D_IsPlayerIncapacitated(s) && !BotAI_IsInEndSafeOrEscapeCached(s, now))
					{
						anyOutside = true;
						break;
					}
				}

				if (anyOutside && L4D_IsInLastCheckpoint(bot))
				{
					int endDoor = Saferoom_FindEndDoor(bot);
					if (endDoor > MaxClients && IsValidEntity(endDoor))
					{
						float doorPos[3];
						GetEntPropVector(endDoor, Prop_Send, "m_vecOrigin", doorPos);
						if (BotAI_GetDistXY(botPos, doorPos) < 92.0)
						{
							// Step deeper inside the saferoom/train car away from the doorway!
							float baseYaw = RadToDeg(ArcTangent2(botPos[1] - doorPos[1], botPos[0] - doorPos[0]));
							if (BotAI_GetDistXY(leaderPos, doorPos) >= 95.0)
							{
								baseYaw = RadToDeg(ArcTangent2(leaderPos[1] - doorPos[1], leaderPos[0] - doorPos[0]));
							}
							static const float yOffs[5] = { 0.0, 30.0, -30.0, 60.0, -60.0 };
							for (int a = 0; a < 5; a++)
							{
								float rad = DegToRad(BotAI_NormalizeAngle(baseYaw + yOffs[a]));
								float yCand[3];
								yCand[0] = doorPos[0] + Cosine(rad) * 120.0;
								yCand[1] = doorPos[1] + Sine(rad) * 120.0;
								yCand[2] = botPos[2];
								if (L4D_IsPositionInLastCheckpoint(yCand) && BotAI_HasWalkableDirectPath(bot, botPos, yCand))
								{
									g_bEndDoorYielding[bot]  = true;
									g_fEndDoorYieldGoal[bot] = yCand;
									break;
								}
							}
						}
					}
				}

				Formation_ReleaseFollow(bot, true);
				g_fFormFarSince[bot] = 0.0;
				g_fEndZoneProgressTime[bot] = 0.0;
				g_fEndZoneNativeUntil[bot]  = 0.0;
				continue;
			}

			// Human is inside the ending saferoom/train, bot is STILL OUTSIDE -> strict NavMesh entry to interior!
			g_bEndZoneEntering[bot] = true;

			float enterPos[3];
			enterPos = leaderPos;
			if (L4D_IsInLastCheckpoint(leader))
			{
				int endDoor = Saferoom_FindEndDoor(leader);
				if (endDoor > MaxClients && IsValidEntity(endDoor))
				{
					float doorPos[3];
					GetEntPropVector(endDoor, Prop_Send, "m_vecOrigin", doorPos);
					float ldx = leaderPos[0] - doorPos[0];
					float ldy = leaderPos[1] - doorPos[1];
					float lLen = SquareRoot(ldx * ldx + ldy * ldy);
					if (lLen > 8.0 && lLen < 80.0)
					{
						// Push target deeper inside the train/saferoom so bots don't stop on the doorstep!
						float deepPos[3];
						deepPos[0] = doorPos[0] + (ldx / lLen) * 95.0;
						deepPos[1] = doorPos[1] + (ldy / lLen) * 95.0;
						deepPos[2] = leaderPos[2];
						if (L4D_IsPositionInLastCheckpoint(deepPos))
						{
							enterPos = deepPos;
						}
					}
				}
			}

			bool pointBlank = (nearestCiSqr <= 5184.0); // 72^2
			bool tankClose  = Horde_HasTankNear(botPos, 210.0);
			if (pointBlank || tankClose || g_bCombatFlankingRiot[bot] || g_bCombatKitingTank[bot])
			{
				Formation_ReleaseFollow(bot, true);
				continue;
			}

			// Track movement progress to recover automatically if stuck on a narrow single train doorway!
			if (g_fEndZoneProgressTime[bot] <= 0.0 || GetVectorDistance(botPos, g_fEndZoneLastPos[bot]) >= 22.0)
			{
				g_fEndZoneLastPos[bot]      = botPos;
				g_fEndZoneProgressTime[bot] = now;
			}

			if (now < g_fEndZoneNativeUntil[bot])
			{
				// Temporarily hand over to native L4D2 checkpoint-entry AI to clear tight doorframe geometry
				Formation_ReleaseFollow(bot, true);
			}
			else if ((now - g_fEndZoneProgressTime[bot]) >= 2.2)
			{
				// Stalled with BOT_CMD_MOVE -> alternate to native AI for 2.2s and reset timer cleanly after handover!
				g_fEndZoneNativeUntil[bot]  = now + 2.2;
				g_fEndZoneProgressTime[bot] = now + 2.2;
				Formation_ReleaseFollow(bot, true);
			}
			else if (!g_bFormFollowing[bot] || now >= g_fFormPulseEnd[bot])
			{
				g_bFormFollowing[bot] = true;
				g_fFormPulseEnd[bot]  = now + 0.90;
				L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, enterPos);
			}
			continue;
		}

		g_fEndZoneProgressTime[bot] = 0.0;
		g_fEndZoneNativeUntil[bot]  = 0.0;

		float heightDiff = FloatAbs(leaderPos[2] - botPos[2]);
		bool leaderGrounded = ((GetEntityFlags(leader) & FL_ONGROUND) != 0
			&& GetEntityMoveType(leader) != MOVETYPE_LADDER
			&& !L4D_IsPlayerHangingFromLedge(leader)
			&& !L4D_IsInFirstCheckpoint(leader));

		// Sticky hysteresis for platform/staircase regroup:
		// Enter at heightDiff >= 56u, and STAY committed until heightDiff <= 22u (reached the human's actual floor!)
		// Eliminates mid-staircase cancel/oscillation when combat or Spitter happens halfway up the stairs!
		if (g_bFormElevRegroup && leaderGrounded)
		{
			if (heightDiff >= 56.0)
			{
				g_bElevClimbing[bot] = true;
			}
			else if (heightDiff <= 22.0)
			{
				g_bElevClimbing[bot]        = false;
				g_fElevProgressTime[bot]    = 0.0;
				g_fElevNativeUntil[bot]     = 0.0;
			}
		}
		else
		{
			g_bElevClimbing[bot]     = false;
			g_fElevProgressTime[bot] = 0.0;
			g_fElevNativeUntil[bot]  = 0.0;
		}

		bool elevationSplit   = g_bElevClimbing[bot];
		bool hordeSpreadSplit = (g_bFormElevRegroup && g_bHordeActive && leaderGrounded && distToLeader >= 210.0);

		bool majorThreat = Formation_HasMajorThreat(botPos, enragedWitchPos, enragedWitchCount);
		bool closeCommon = (nearestCiSqr <= 67600.0); // 260^2
		bool recentDmg   = (now < g_fFormRecentDamage[bot]);

		if (!elevationSplit && !hordeSpreadSplit)
		{
			if (majorThreat || closeCommon || recentDmg || g_bCombatFlankingRiot[bot])
			{
				Formation_ReleaseFollow(bot, true);
			}
		}

		float posOff, watchOff, distScale;
		Formation_GetSector(g_iFormMode, g_iFormSlotIdx[bot], g_iFormSlotTotal[bot], posOff, watchOff, distScale, dummySector);

		// Tighter rear guard hug in 3-front + 1-rear formation so the rear bot stays close behind the squad!
		bool isTightRear = (g_iFormMode == FORM_FRONT3_1 && FloatAbs(posOff) >= 135.0);
		float effStopDist   = isTightRear ? ((g_fFormStopDist < 52.0) ? g_fFormStopDist : 52.0) : g_fFormStopDist;
		float effFollowDist = isTightRear ? ((g_fFormFollowDist < 140.0) ? g_fFormFollowDist : 140.0) : g_fFormFollowDist;
		g_fFormBotStopDist[bot] = effStopDist;

		// If a nearby teammate on the SAME platform is healing / deploying special ammo / reviving / biled, hold ground to provide fire cover!
		bool guardingVIP = false;
		float vipPos[3];
		for (int v = 1; v <= MaxClients; v++)
		{
			if (v != bot && IsClientInGame(v) && GetClientTeam(v) == TEAM_SURVIVOR && IsPlayerAlive(v)
				&& (BotAI_IsTeammateChannelingVIP(v) || g_bPlayerBiled[v]))
			{
				GetClientAbsOrigin(v, vipPos);
				if (GetVectorDistance(botPos, vipPos) <= 450.0 && FloatAbs(vipPos[2] - botPos[2]) <= 72.0)
				{
					guardingVIP = true;
					break;
				}
			}
		}

		float headingYaw = g_fFormLeaderYaw[leader];
		Formation_ComputeSafePos(leader, leaderPos, headingYaw, posOff, g_fFormDist * distScale, slotPos);
		if (elevationSplit)
		{
			// Pick a clean upper-deck landing goal past the stair opening (never mid-stairs or inside the human!)
			Formation_ComputeUpperPlatformGoal(leader, leaderPos, botPos, headingYaw, g_iFormSlotIdx[bot], slotPos, slotPos);
		}
		float distToSlot = GetVectorDistance(botPos, slotPos);

		float sweep = Sine(now * 0.85 + float(bot) * 1.7) * 20.0;
		bool postTrigAlert = (g_bHordeActive || now < g_fPostTriggerAlertUntil);
		if (postTrigAlert && (FloatAbs(posOff) >= 120.0 || FloatAbs(watchOff) >= 120.0))
		{
			// During post-trigger / horde escape, rear-guard bot watches 6 o'clock (behind squad's travel path!)
			g_fFormWatchYaw[bot] = BotAI_NormalizeAngle(headingYaw + 180.0 + sweep * 1.4);
		}
		else
		{
			g_fFormWatchYaw[bot] = BotAI_NormalizeAngle(headingYaw + watchOff + sweep);
		}

		if (guardingVIP && distToLeader <= 500.0 && !elevationSplit)
		{
			Formation_ReleaseFollow(bot, true);
			if (g_bFormOverwatch && !majorThreat && now >= g_fFormRecentCombat[bot] && nearestCiSqr > 360000.0)
			{
				g_bFormCanOverwatch[bot] = true;
			}
			continue;
		}

		float stopMargin = g_bFormLeaderStationary[leader] ? (effStopDist + 30.0) : effStopDist;
		if (!elevationSplit && distToSlot <= stopMargin && heightDiff <= 28.0)
		{
			Formation_ReleaseFollow(bot, true);
			if (g_bFormOverwatch && !majorThreat && now >= g_fFormRecentCombat[bot] && nearestCiSqr > 360000.0)
			{
				g_bFormCanOverwatch[bot] = true;
			}
			continue;
		}

		// During an open-ground horde, keep holding !formation tightly around human while shooting (only pause if zombie < 95u!)
		// NEVER use straight-line 2D strafing on stairs / height changes — always let NavMesh climb stairs cleanly!
		float strafeCommonSqr = g_bHordeActive ? 9025.0 : 32400.0;
		bool canDirectStrafe = (!elevationSplit && !recentDmg && !majorThreat && nearestCiSqr > strafeCommonSqr
			&& distToSlot <= 400.0
			&& heightDiff <= 26.0
			&& FloatAbs(slotPos[2] - botPos[2]) <= 22.0
			&& GetEntityMoveType(bot) != MOVETYPE_LADDER
			&& BotAI_HasWalkableDirectPath(bot, botPos, slotPos));

		if (canDirectStrafe)
		{
			float strafeGoal[3];
			strafeGoal = slotPos;

			// If the straight chord from bot -> slotPos cuts right across the human's front muzzle, wrap BEHIND the human's back instead!
			float midPt[3];
			midPt[0] = (botPos[0] + slotPos[0]) * 0.5;
			midPt[1] = (botPos[1] + slotPos[1]) * 0.5;
			midPt[2] = (botPos[2] + slotPos[2]) * 0.5;

			if (g_bAvoidFireline && (BotAI_IsPointInHumanFireLine(leader, midPt, 56.0, 280.0) || BotAI_IsPointInHumanFireLine(leader, slotPos, 52.0, 280.0)))
			{
				float hAng[3], hFwd[3];
				GetClientEyeAngles(leader, hAng);
				hAng[0] = 0.0; hAng[2] = 0.0;
				GetAngleVectors(hAng, hFwd, NULL_VECTOR, NULL_VECTOR);

				float backPt[3];
				backPt[0] = leaderPos[0] - hFwd[0] * 92.0;
				backPt[1] = leaderPos[1] - hFwd[1] * 92.0;
				backPt[2] = leaderPos[2];

				if (BotAI_GetDistXY(botPos, backPt) > 36.0 && BotAI_HasWalkableDirectPath(bot, botPos, backPt))
				{
					strafeGoal = backPt;
				}
				else
				{
					// Don't cut across the human's front muzzle if we can't cleanly wrap behind!
					canDirectStrafe = false;
				}
			}

			if (canDirectStrafe)
			{
				Formation_ReleaseFollow(bot, true);
				g_bFormStrafeSlot[bot] = true;
				g_fFormStrafePos[bot]  = strafeGoal;
				continue;
			}
		}

		// Fighting-retreat regroup onto human's upper platform / stairs or open-ground horde defense line!
		// Combat module keeps shooting & shoving smoothly while BOT_CMD_MOVE walks up the stairs!
		if (elevationSplit || hordeSpreadSplit)
		{
			bool tankNear = (g_fFormTankSqr > 0.0 && Horde_HasTankNear(botPos, SquareRoot(g_fFormTankSqr)));
			// During stair climb, Combat module shoves point-blank commons automatically — only abort climb for Tank/Riot!
			bool pointBlankAbort = (!elevationSplit && nearestCiSqr <= 6084.0);
			if (tankNear || pointBlankAbort || g_bCombatFlankingRiot[bot] || g_bCombatKitingTank[bot])
			{
				Formation_ReleaseFollow(bot, true);
				continue;
			}

			if (elevationSplit)
			{
				// Track stair-climbing progress: smooth 2.0s NavMesh cadence + automatic 2.2s native AI handover if jammed!
				if (g_fElevProgressTime[bot] <= 0.0 || GetVectorDistance(botPos, g_fElevLastPos[bot]) >= 22.0)
				{
					g_fElevLastPos[bot]      = botPos;
					g_fElevProgressTime[bot] = now;
				}

				if (now < g_fElevNativeUntil[bot])
				{
					Formation_ReleaseFollow(bot, true);
					continue;
				}
				if ((now - g_fElevProgressTime[bot]) >= 2.2)
				{
					g_fElevNativeUntil[bot]  = now + 2.2;
					g_fElevProgressTime[bot] = now + 2.2;
					Formation_ReleaseFollow(bot, true);
					continue;
				}

				bool goalShifted = (GetVectorDistance(slotPos, g_fElevGoalPos[bot]) > 96.0);
				if (!g_bFormFollowing[bot] || now >= g_fFormPulseEnd[bot] || goalShifted)
				{
					g_bFormFollowing[bot] = true;
					g_fFormPulseEnd[bot]  = now + 2.0;
					g_fElevGoalPos[bot]   = slotPos;
					L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, slotPos);
				}
				continue;
			}

			if (!g_bFormFollowing[bot] || now >= g_fFormPulseEnd[bot])
			{
				g_bFormFollowing[bot] = true;
				g_fFormPulseEnd[bot]  = now + 1.10;
				L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, slotPos);
			}
			continue;
		}

		if (majorThreat || closeCommon || recentDmg || now < g_fFormRecentCombat[bot])
		{
			Formation_ReleaseFollow(bot, true);
			continue;
		}

		if (g_bFormFollowing[bot])
		{
			if (now >= g_fFormPulseEnd[bot])
			{
				g_fFormPulseEnd[bot] = now + 1.2;
				L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, slotPos);
			}
		}
		else if (distToSlot >= effFollowDist || distToLeader >= (g_fFormDist * distScale + effFollowDist))
		{
			g_bFormFollowing[bot] = true;
			g_fFormPulseEnd[bot]  = now + 1.2;
			L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, slotPos);
		}
		else if (g_bFormOverwatch && now >= g_fFormRecentCombat[bot] && nearestCiSqr > 360000.0)
		{
			g_bFormCanOverwatch[bot] = true;
		}
	}

	return Plugin_Continue;
}

bool Formation_OnPlayerRunCmd(int client, int &buttons, float vel[3], float angles[3])
{
	if (!g_bFormEnable) return false;

	bool changed = false;
	float now = GetGameTime();

	// Track humans climbing ladders in real time (throttled to 0.20s so we never scan 96 ladders every tick!)
	if (g_bFormLadderQueue && BotAI_IsAliveHuman(client) && GetEntityMoveType(client) == MOVETYPE_LADDER)
	{
		if (now >= g_fLadderNextRecord[client])
		{
			g_fLadderNextRecord[client] = now + 0.20;
			float hPos[3];
			GetClientAbsOrigin(client, hPos);
			g_fHumanLastLadderPos[client]  = hPos;
			g_fHumanLastLadderTime[client] = now;
			Formation_RecordObservedLadder(hPos, now);
		}
		return false;
	}

	// Non-bot survivors only need ladder observation above -> skip all bot overrides
	if (!BotAI_IsAliveBot(client)) return false;

	// Live one-by-one ladder queue, instant top-exit clearance & mid-ladder top-blocker guard
	// (Runs BEFORE IN_ATTACK check so bots smoothly run-and-gun clear of manhole rims instead of stopping on top!)
	if (g_bFormLadderQueue && !g_bHazardEscaping[client]
		&& !L4D_IsPlayerIncapacitated(client) && !L4D_IsPlayerPinned(client) && !L4D_IsPlayerHangingFromLedge(client))
	{
		MoveType mt = GetEntityMoveType(client);
		float bPos[3];
		GetClientAbsOrigin(client, bPos);

		if (mt == MOVETYPE_LADDER)
		{
			g_bWasOnLadder[client]      = true;
			g_fBotLastLadderPos[client] = bPos;
			g_bLadderClearing[client]   = false;
			if (now >= g_fLadderNextRecord[client])
			{
				g_fLadderNextRecord[client] = now + 0.20;
				Formation_RecordObservedLadder(bPos, now);
			}

			// Never allow accidental jump detach while on a ladder
			if ((buttons & IN_JUMP) != 0)
			{
				buttons &= ~IN_JUMP;
				changed = true;
			}

			// Mid-ladder & top-exit collision guard (checks true vertical m_vecVelocity[2] as well as keys!)
			bool blocked = false;
			bool blockedByHumanOnly = true;
			float oPos[3], cVel[3];
			GetEntPropVector(client, Prop_Data, "m_vecVelocity", cVel);
			bool climbingUp   = (cVel[2] > 10.0 || vel[0] > 10.0 || (buttons & IN_FORWARD) != 0);
			bool climbingDown = (cVel[2] < -10.0 || vel[0] < -10.0 || (buttons & IN_BACK) != 0);

			for (int other = 1; other <= MaxClients; other++)
			{
				if (other == client || !IsClientInGame(other) || GetClientTeam(other) != TEAM_SURVIVOR || !IsPlayerAlive(other)) continue;

				MoveType omt = GetEntityMoveType(other);
				GetClientAbsOrigin(other, oPos);
				float dXY = BotAI_GetDistXY(bPos, oPos);
				float dz  = oPos[2] - bPos[2];

				if (omt == MOVETYPE_LADDER && dXY <= 64.0)
				{
					if ((climbingUp && dz > 8.0 && dz < 130.0) || (climbingDown && dz < -8.0 && dz > -130.0))
					{
						blocked = true;
						if (IsFakeClient(other)) blockedByHumanOnly = false;
					}
				}
				else if (omt != MOVETYPE_LADDER && climbingUp && dXY <= 54.0 && dz > 8.0 && dz < 112.0)
				{
					// Someone is standing right on top of the manhole/ladder exit!
					// Defer expensive 20-ray NavArea goal calculation to the 0.25s timer (zero RunCmd frame spikes!)
					if (IsFakeClient(other))
					{
						blockedByHumanOnly = false;
						if (!g_bLadderClearing[other])
						{
							g_bLadderNeedClear[other]    = true;
							g_fLadderNeedClearPos[other] = bPos;
						}
					}
					blocked = true;
				}
			}

			if (blocked)
			{
				if (g_fLadderPauseStart[client] <= 0.0) g_fLadderPauseStart[client] = now;
				// Hold cleanly on the ladder rungs while the teammate above moves out of the way (2.5s cap if human refuses to budge)
				if (!blockedByHumanOnly || (now - g_fLadderPauseStart[client]) < 2.5)
				{
					vel[0] = 0.0;
					vel[1] = 0.0;
					buttons &= ~(IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT | IN_JUMP);
					changed = true;
				}
			}
			else
			{
				g_fLadderPauseStart[client] = 0.0;
			}
		}
		else
		{
			g_fLadderPauseStart[client] = 0.0;

			// Instant zero-latency detection of stepping off a ladder top (defer 20-ray path search to timer!)
			if (g_bWasOnLadder[client])
			{
				g_bWasOnLadder[client] = false;
				if (bPos[2] >= g_fBotLastLadderPos[client][2] - 28.0)
				{
					g_bLadderNeedClear[client]    = true;
					g_fLadderNeedClearPos[client] = g_fBotLastLadderPos[client];
				}
			}

			if (g_bLadderClearing[client] && (buttons & IN_ATTACK2) == 0)
			{
				float dFromHole = BotAI_GetDistXY(bPos, g_fLadderClearAnchor[client]);
				if (dFromHole >= 108.0 || now >= g_fLadderClearUntil[client])
				{
					g_bLadderClearing[client] = false;
				}
				else
				{
					float dx = g_fLadderClearGoal[client][0] - bPos[0];
					float dy = g_fLadderClearGoal[client][1] - bPos[1];
					float dGoal = SquareRoot(dx * dx + dy * dy);
					if (dGoal > 14.0)
					{
						BotAI_SetWorldMoveDir(angles, dx / dGoal, dy / dGoal, 245.0, vel);
						buttons &= ~IN_DUCK;
						changed = true;
					}
					else
					{
						g_bLadderClearing[client] = false;
					}
				}
			}
			else if (g_bLadderWaiting[client])
			{
				float awayX = bPos[0] - g_fLadderWaitAvoid[client][0];
				float awayY = bPos[1] - g_fLadderWaitAvoid[client][1];
				float dXY   = SquareRoot(awayX * awayX + awayY * awayY);

				if (dXY > 1.0)
				{
					awayX /= dXY;
					awayY /= dXY;

					float waitDir[2];
					waitDir[0] = awayX;
					waitDir[1] = awayY;
					if (dXY < 76.0 && BotAI_IsSafeLateralStep(client, bPos, waitDir, 44.0))
					{
						// Gently back away from ladder foot so climber isn't body-blocked!
						BotAI_SetWorldMoveDir(angles, awayX, awayY, 165.0, vel);
						changed = true;
					}
					else if (dXY < 76.0)
					{
						vel[0] = 0.0;
						vel[1] = 0.0;
						changed = true;
					}
					else
					{
						// Block only movement pushing INTO the occupied ladder column; allow sidestep/combat!
						float yawOnly[3], fwd[3], right[3];
						yawOnly[0] = 0.0; yawOnly[1] = angles[1]; yawOnly[2] = 0.0;
						GetAngleVectors(yawOnly, fwd, right, NULL_VECTOR);
						float wVx = fwd[0] * vel[0] + right[0] * vel[1];
						float wVy = fwd[1] * vel[0] + right[1] * vel[1];
						float towardDot = -(wVx * awayX + wVy * awayY);
						if (towardDot > 0.0)
						{
							wVx += awayX * towardDot;
							wVy += awayY * towardDot;
							BotAI_SetWorldMoveVelocity(angles, wVx, wVy, vel);
							changed = true;
						}
					}
				}
				else
				{
					vel[0] = 0.0;
					vel[1] = 0.0;
					changed = true;
				}
			}
		}
	}

	// Unblock single-door ending saferoom / train entrance when teammates are still outside!
	if (!g_bLadderClearing[client] && !g_bLadderWaiting[client] && g_bEndDoorYielding[client] && !g_bHazardEscaping[client] && (buttons & IN_ATTACK2) == 0)
	{
		float bPos[3];
		GetClientAbsOrigin(client, bPos);
		float dx = g_fEndDoorYieldGoal[client][0] - bPos[0];
		float dy = g_fEndDoorYieldGoal[client][1] - bPos[1];
		float dGoal = SquareRoot(dx * dx + dy * dy);
		if (dGoal > 18.0)
		{
			BotAI_SetWorldMoveDir(angles, dx / dGoal, dy / dGoal, 200.0, vel);
			buttons &= ~IN_DUCK;
			changed = true;
		}
		else
		{
			g_bEndDoorYielding[client] = false;
		}
	}

	if ((buttons & (IN_ATTACK | IN_ATTACK2 | IN_RELOAD)) != 0)
	{
		g_fFormRecentCombat[client] = now + 2.5;
		g_bFormCanOverwatch[client] = false;
		if (!g_bFormStrafeSlot[client] || (buttons & IN_ATTACK2) != 0) return changed;
	}

	if (!g_bLadderClearing[client] && !g_bLadderWaiting[client] && !g_bEndDoorYielding[client] && g_bFormStrafeSlot[client])
	{
		if (g_bCombatFlankingRiot[client] || g_bCombatKitingTank[client] || g_bCombatChargingDodge[client] || BotAI_IsHigherPriorityThanFormation(client))
		{
			g_bFormStrafeSlot[client] = false;
		}
		else if (!g_bCombatSteadyStance[client] && now >= g_fFormRecentDamage[client] && GetEntityMoveType(client) != MOVETYPE_LADDER)
		{
			float botPos[3];
			GetClientAbsOrigin(client, botPos);

			float dx = g_fFormStrafePos[client][0] - botPos[0];
			float dy = g_fFormStrafePos[client][1] - botPos[1];
			float distXY = SquareRoot(dx * dx + dy * dy);

			float stopLim = (g_fFormBotStopDist[client] > 0.0) ? g_fFormBotStopDist[client] : g_fFormStopDist;
			if (distXY > stopLim)
			{
				float speed = (distXY > 160.0) ? 250.0 : 185.0;
				BotAI_SetWorldMoveDir(angles, dx / distXY, dy / distXY, speed, vel);
				changed = true;
			}
			else g_bFormStrafeSlot[client] = false;
		}
	}

	if (g_bFormOverwatch && g_bFormCanOverwatch[client] && !g_bFormStrafeSlot[client]
		&& !g_bLadderClearing[client] && !g_bLadderWaiting[client] && !g_bEndDoorYielding[client]
		&& !BotAI_IsHigherPriorityThanFormation(client)
		&& g_iCombatTargetKind[client] == TGT_NONE
		&& (buttons & (IN_ATTACK | IN_ATTACK2 | IN_USE | IN_RELOAD)) == 0
		&& now >= g_fFormRecentCombat[client])
	{
		if (BotAI_IsAliveBot(client))
		{
			float curAng[3];
			GetClientEyeAngles(client, curAng);

			float diffYaw = BotAI_NormalizeAngle(g_fFormWatchYaw[client] - curAng[1]);
			if (FloatAbs(diffYaw) > 6.0)
			{
				float maxStep = 95.0 * GetTickInterval();
				if (maxStep < 0.5) maxStep = 0.5;
				if (maxStep > 2.5) maxStep = 2.5;
				if (diffYaw > maxStep) diffYaw = maxStep;
				else if (diffYaw < -maxStep) diffYaw = -maxStep;

				angles[0] = BotAI_ClampFloat(BotAI_NormalizeAngle(curAng[0]) * 0.90, -89.0, 89.0);
				angles[1] = BotAI_NormalizeAngle(curAng[1] + diffYaw);
				angles[2] = 0.0;
				changed = true;
			}
		}
		else g_bFormCanOverwatch[client] = false;
	}

	return changed;
}

bool Formation_SaveModeToCfg(int mode)
{
	File fIn = OpenFile(SUITE_CFG_PATH, "r");
	if (fIn == null) return false;

	ArrayList lines = new ArrayList(ByteCountToCells(1024));
	char line[1024];
	bool replaced = false;

	while (!fIn.EndOfFile() && fIn.ReadLine(line, sizeof(line)))
	{
		TrimString(line);
		// Exact token-boundary match so future same-prefix ConVars (e.g. l4d2_bot_ai_formation_mode_*) are never overwritten!
		if (strncmp(line, "l4d2_bot_ai_formation_mode", 26, false) == 0
			&& (line[26] == '\0' || line[26] == ' ' || line[26] == '\t'))
		{
			FormatEx(line, sizeof(line), "l4d2_bot_ai_formation_mode \"%d\"", mode);
			replaced = true;
		}
		lines.PushString(line);
	}
	delete fIn;

	if (!replaced)
	{
		FormatEx(line, sizeof(line), "l4d2_bot_ai_formation_mode \"%d\"", mode);
		lines.PushString(line);
	}

	char tmpPath[PLATFORM_MAX_PATH];
	FormatEx(tmpPath, sizeof(tmpPath), "%s.tmp", SUITE_CFG_PATH);

	File fOut = OpenFile(tmpPath, "w");
	if (fOut == null)
	{
		delete lines;
		return false;
	}

	int count = lines.Length;
	for (int i = 0; i < count; i++)
	{
		lines.GetString(i, line, sizeof(line));
		fOut.WriteLine("%s", line);
	}
	delete fOut;
	delete lines;

	if (FileExists(SUITE_CFG_PATH)) DeleteFile(SUITE_CFG_PATH);
	if (!RenameFile(SUITE_CFG_PATH, tmpPath))
	{
		if (FileExists(tmpPath)) DeleteFile(tmpPath);
		return false;
	}
	return true;
}

Action Formation_Cmd_Buddy(int client, int args)
{
	if (client <= 0 || !IsClientInGame(client)) return Plugin_Handled;
	if (!g_bFormEnable)
	{
		PrintToChat(client, "\x04[护卫] \x01当前已关闭护卫阵型系统 (l4d2_bot_ai_formation_enable = 0)。");
		return Plugin_Handled;
	}

	float now = GetGameTime();
	if (now < g_fFormCmdCD[client]) return Plugin_Handled;
	g_fFormCmdCD[client] = now + 2.0;

	Formation_Rebalance();

	char modeName[48];
	Formation_GetModeName(g_iFormMode, modeName);
	PrintToChat(client, "\x04[护卫] \x01当前阵型：\x05%s \x01(可用 \x03!formation 0/1/2 \x01切换)", modeName);

	bool anyHuman = false;
	char sector[28];
	for (int h = 1; h <= MaxClients; h++)
	{
		if (!BotAI_IsAliveHuman(h)) continue;
		anyHuman = true;

		char list[256];
		list[0] = '\0';
		int cnt = 0;

		for (int b = 1; b <= MaxClients; b++)
		{
			if (BotAI_IsAliveBot(b) && g_iFormationLeader[b] == h)
			{
				if (cnt > 0) StrCat(list, sizeof(list), " | ");
				float pOff, wOff, dScale;
				Formation_GetSector(g_iFormMode, g_iFormSlotIdx[b], g_iFormSlotTotal[b], pOff, wOff, dScale, sector);
				char entry[80];
				FormatEx(entry, sizeof(entry), "%N(%s)", b, sector);
				StrCat(list, sizeof(list), entry);
				cnt++;
			}
		}

		if (cnt == 0) PrintToChat(client, "  \x03%N \x01→ 无分配 BOT", h);
		else PrintToChat(client, "  \x03%N \x01→ \x05%s", h, list);
	}

	if (!anyHuman) PrintToChat(client, "  当前没有存活的真人幸存者。");
	return Plugin_Handled;
}

Action Formation_Cmd_Switch(int client, int args)
{
	if (client <= 0 || !IsClientInGame(client)) return Plugin_Handled;

	if (args < 1)
	{
		char curName[48];
		Formation_GetModeName(g_iFormMode, curName);
		PrintToChat(client, "\x04[阵型] \x01当前：\x05%s", curName);
		PrintToChat(client, "  \x03!formation 0 \x01= 身后360度侍卫菱形 (你打头阵，BOT守左/右/6点)");
		PrintToChat(client, "  \x03!formation 1 \x01= 前排三人环形 + 后排一人断后");
		PrintToChat(client, "  \x03!formation 2 \x01= 前排两人 + 后排两人");
		return Plugin_Handled;
	}

	float now = GetGameTime();
	if (now < g_fFormCmdCD[client] || now < g_fFormGlobalSwitchCD) return Plugin_Handled;

	if (GetClientTeam(client) != TEAM_SURVIVOR && !CheckCommandAccess(client, "sm_cvar", ADMFLAG_CONVARS, true))
	{
		PrintToChat(client, "\x04[阵型] \x01仅存活或幸存者阵营玩家可切换护卫阵型。");
		return Plugin_Handled;
	}

	g_fFormCmdCD[client] = now + 2.5;
	g_fFormGlobalSwitchCD = now + 2.0;

	char arg[16];
	GetCmdArg(1, arg, sizeof(arg));
	TrimString(arg);

	int newMode = -1;
	if (strcmp(arg, "0") == 0)      newMode = 0;
	else if (strcmp(arg, "1") == 0) newMode = 1;
	else if (strcmp(arg, "2") == 0) newMode = 2;

	if (newMode < 0)
	{
		PrintToChat(client, "\x04[阵型] \x01请输入 0、1 或 2。");
		return Plugin_Handled;
	}

	g_bFormUserPinned = true;
	g_iFormUserMode   = newMode;
	g_hFormMode.IntValue = newMode;

	bool canSaveCfg = (!g_bFormSaveAdminOnly || CheckCommandAccess(client, "sm_cvar", ADMFLAG_CONVARS, true));
	bool saved = canSaveCfg ? Formation_SaveModeToCfg(newMode) : false;

	char newName[48];
	Formation_GetModeName(newMode, newName);
	if (saved)
		PrintToChatAll("\x04[阵型] \x03%N \x01已将护卫阵型切换为：\x05%s \x01（已自动保存，换图/重启不重置）", client, newName);
	else
		PrintToChatAll("\x04[阵型] \x03%N \x01已将护卫阵型切换为：\x05%s \x01（换图自动保持）", client, newName);
	return Plugin_Handled;
}

Action Formation_Cmd_Follow(int client, int args)
{
	if (!BotAI_IsAliveHuman(client)) return Plugin_Handled;
	if (!g_bFormEnable)
	{
		PrintToChat(client, "\x04[护卫] \x01当前已关闭护卫阵型系统 (l4d2_bot_ai_formation_enable = 0)。");
		return Plugin_Handled;
	}

	float now = GetGameTime();
	if (now < g_fFormCmdCD[client]) return Plugin_Handled;
	g_fFormCmdCD[client] = now + 2.0;

	Formation_Rebalance();

	float leaderPos[3], eyeAng[3], slotPos[3];
	GetClientAbsOrigin(client, leaderPos);
	GetClientEyeAngles(client, eyeAng);
	g_fFormLeaderYaw[client]        = eyeAng[1];
	g_fFormAnchorPos[client]        = leaderPos;
	g_bFormLeaderYawInit[client]    = true;
	g_bFormLeaderStationary[client] = true;

	int called = 0;
	char dummy[28];
	for (int b = 1; b <= MaxClients; b++)
	{
		if (BotAI_IsAliveBot(b) && g_iFormationLeader[b] == client
			&& !L4D_IsPlayerIncapacitated(b) && !L4D_IsPlayerPinned(b) && !L4D_IsPlayerHangingFromLedge(b)
			&& GetEntityMoveType(b) != MOVETYPE_LADDER && !g_bLadderWaiting[b] && !g_bLadderClearing[b]
			&& !g_bFormationRescuing[b] && !BotAI_IsHigherPriorityThanFormation(b))
		{
			float pOff, wOff, dScale;
			Formation_GetSector(g_iFormMode, g_iFormSlotIdx[b], g_iFormSlotTotal[b], pOff, wOff, dScale, dummy);
			Formation_ComputeSafePos(client, leaderPos, g_fFormLeaderYaw[client], pOff, g_fFormDist * dScale, slotPos);

			g_bFormFollowing[b] = true;
			g_fFormPulseEnd[b]  = GetGameTime() + 1.5;
			L4D2_CommandABot(b, 0, BOT_CMD_MOVE, slotPos);
			called++;
		}
	}

	if (called > 0) PrintToChat(client, "\x04[护卫] \x01已呼叫 \x05%d \x01名专属贴身侍卫立即回归阵位。", called);
	else PrintToChat(client, "\x04[护卫] \x01当前没有可呼叫的专属 BOT。");
	return Plugin_Handled;
}
