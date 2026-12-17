// ====================================================================================================
// Module 8: Squad Coordination & Navigation Assist (No Geometric Formation!)
//   - Squad-Shared SI Vision, Built-in Role Voice Callouts & Auto-Mark (l4d2_item_hint)
//   - Gun-First Pin Rescue + Smoker Tongue Cut + Wall-Flank Approach
//   - Ledge-Hang / Incap Revive Assist & Anti-Stall Nudge
//   - Strict One-by-One Ladder Climbing Queue & Top-Exit Clearance
//   - Elevation / Staircase Regroup, Ending Saferoom Entry / Single-Door Yield & Fast Lag Catch-Up
//   - Bots move & follow naturally via native L4D2 AI with ZERO rigid geometric formation slots!
// ====================================================================================================

ConVar g_hSquadPinRescue;
ConVar g_hSquadPinRange;
ConVar g_hSquadSIVoice;
ConVar g_hSquadSIVoiceRange;
ConVar g_hSquadSIVoiceCD;
ConVar g_hSquadSIAutoMark;
ConVar g_hSquadLadderQueue;
ConVar g_hSquadElevRegroup;
ConVar g_hSquadCatchupDist;

bool  g_bSquadPinRescue      = true;
float g_fSquadPinRange       = 1400.0;
int   g_iSquadSIVoiceMode    = 2;
float g_fSquadSIVoiceRange   = 1000.0;
float g_fSquadSIVoiceGlobalCD = 3.5;
bool  g_bSquadSIAutoMark     = true;
bool  g_bSquadLadderQueue    = true;
bool  g_bSquadElevRegroup    = true;
float g_fSquadCatchupDist    = 280.0;

// Lightweight catch-up / elevation / saferoom-entry navigation state
bool  g_bSquadMoving[MAXPLAYERS + 1];
float g_fSquadPulseEnd[MAXPLAYERS + 1];
float g_fSquadLastGoalPos[MAXPLAYERS + 1][3];
float g_fSquadRecentDamage[MAXPLAYERS + 1];

// Pin rescue state
int   g_iSquadRescueVictim[MAXPLAYERS + 1];
int   g_iSquadRescueAttacker[MAXPLAYERS + 1];
bool  g_bSquadRescueMoving[MAXPLAYERS + 1];
float g_fSquadRescueLastCmd[MAXPLAYERS + 1];

// SI voice callout & auto-mark cooldowns
float g_fSquadSIVoiceCDUntil[MAXPLAYERS + 1];
float g_fSquadNextGlobalVoice = 0.0;
float g_fSquadSIMarkCDUntil[MAXPLAYERS + 1];
int   g_iSquadWitchMarkRef[16];
float g_fSquadWitchMarkCD[16];
float g_fSquadNextGlobalMark = 0.0;

// Cached map ladders + dynamically observed ladders (one-by-one climbing queue)
#define MAX_CACHED_LADDERS 96
float g_fLadderCenter[MAX_CACHED_LADDERS][3];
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
float g_fBotLastLadderPos[MAXPLAYERS + 1][3];
bool  g_bWasOnLadder[MAXPLAYERS + 1];
float g_fLadderClearGoal[MAXPLAYERS + 1][3];
float g_fLadderClearAnchor[MAXPLAYERS + 1][3];
float g_fLadderClearUntil[MAXPLAYERS + 1];
float g_fLadderPauseStart[MAXPLAYERS + 1];
bool  g_bLadderNeedClear[MAXPLAYERS + 1];
float g_fLadderNeedClearPos[MAXPLAYERS + 1][3];
float g_fLadderNextRecord[MAXPLAYERS + 1];

// Staircase / upper-platform climbing progress & anti-stall handover
float g_fElevLastPos[MAXPLAYERS + 1][3];
float g_fElevProgressTime[MAXPLAYERS + 1];
float g_fElevNativeUntil[MAXPLAYERS + 1];
float g_fElevGoalPos[MAXPLAYERS + 1][3];

// Ending saferoom / single-door train entry progress & anti-stall handover
float g_fEndZoneLastPos[MAXPLAYERS + 1][3];
float g_fEndZoneProgressTime[MAXPLAYERS + 1];
float g_fEndZoneNativeUntil[MAXPLAYERS + 1];
bool  g_bEndDoorYielding[MAXPLAYERS + 1];
float g_fEndDoorYieldGoal[MAXPLAYERS + 1][3];

// Ledge-hang / incap revive assist tracking
int   g_iReviveAssistTarget[MAXPLAYERS + 1];
float g_fReviveLastDist[MAXPLAYERS + 1];
float g_fReviveStallStart[MAXPLAYERS + 1];
float g_fReviveNudgeUntil[MAXPLAYERS + 1];

Handle g_hSquadUpdateTimer = null;
Handle g_hSquadRescueTimer = null;
Handle g_hSquadSpotTimer   = null;

void Squad_Init()
{
	g_hSquadPinRescue    = CreateConVar("l4d2_bot_ai_pin_rescue", "1", "[团队协作] 0=关闭, 1=队友被特感控制时主动绕墙拉枪线救援", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hSquadPinRange     = CreateConVar("l4d2_bot_ai_pin_rescue_range", "1400.0", "[团队协作] 触发被控救援绕墙响应的最大距离", FCVAR_NOTIFY, true, 300.0, true, 3000.0);
	g_hSquadSIVoice      = CreateConVar("l4d2_bot_ai_si_voice", "2", "[特感报点] 内置角色报点语音: 0=关闭, 1=仅电脑报点, 2=真人与电脑发现均发声", FCVAR_NOTIFY, true, 0.0, true, 2.0);
	g_hSquadSIVoiceRange = CreateConVar("l4d2_bot_ai_si_spot_range", "1000.0", "[特感报点] 视野发现特感并共享给全队集火的最大距离", FCVAR_NOTIFY, true, 300.0, true, 2500.0);
	g_hSquadSIVoiceCD    = CreateConVar("l4d2_bot_ai_si_voice_cooldown", "3.5", "[特感报点] 全队两次语音报点的最短间隔(秒)", FCVAR_NOTIFY, true, 0.5, true, 20.0);
	g_hSquadSIAutoMark   = CreateConVar("l4d2_bot_ai_si_auto_mark", "1", "[特感报点] 0=关闭, 1=电脑真实视野发现特感/Tank/Witch时自动调用标记插件(l4d2_item_hint)标记，不透视不刷屏", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hSquadLadderQueue  = CreateConVar("l4d2_bot_ai_ladder_queue", "1", "[团队协作] 0=关闭, 1=爬梯子时AI逐个依次攀爬，等待的AI原地掩护不拥堵梯口", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hSquadElevRegroup  = CreateConVar("l4d2_bot_ai_elevation_regroup", "1", "[团队协作] 0=关闭, 1=人类在楼梯上方/高台等不同高度平台时，刷怪期间AI也优先跟上同一平台", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hSquadCatchupDist  = CreateConVar("l4d2_bot_ai_catchup_dist", "280.0", "[团队协作] BOT落后人类超过此距离时切入快速追队模式(边跑边打不停步，0=关闭)", FCVAR_NOTIFY, true, 0.0, true, 900.0);

	g_hSquadPinRescue.AddChangeHook(Squad_OnCvarChanged);
	g_hSquadPinRange.AddChangeHook(Squad_OnCvarChanged);
	g_hSquadSIVoice.AddChangeHook(Squad_OnCvarChanged);
	g_hSquadSIVoiceRange.AddChangeHook(Squad_OnCvarChanged);
	g_hSquadSIVoiceCD.AddChangeHook(Squad_OnCvarChanged);
	g_hSquadSIAutoMark.AddChangeHook(Squad_OnCvarChanged);
	g_hSquadLadderQueue.AddChangeHook(Squad_OnCvarChanged);
	g_hSquadElevRegroup.AddChangeHook(Squad_OnCvarChanged);
	g_hSquadCatchupDist.AddChangeHook(Squad_OnCvarChanged);

	HookEvent("player_death", Squad_Event_Death, EventHookMode_Post);

	HookEvent("lunge_pounce", Squad_Event_Pinned, EventHookMode_Post);
	HookEvent("tongue_grab", Squad_Event_Pinned, EventHookMode_Post);
	HookEvent("choke_start", Squad_Event_Pinned, EventHookMode_Post);
	HookEvent("jockey_ride", Squad_Event_Pinned, EventHookMode_Post);
	HookEvent("charger_carry_start", Squad_Event_Pinned, EventHookMode_Post);
	HookEvent("charger_pummel_start", Squad_Event_Pinned, EventHookMode_Post);

	HookEvent("pounce_end", Squad_Event_Freed, EventHookMode_Post);
	HookEvent("tongue_release", Squad_Event_Freed, EventHookMode_Post);
	HookEvent("choke_end", Squad_Event_Freed, EventHookMode_Post);
	HookEvent("jockey_ride_end", Squad_Event_Freed, EventHookMode_Post);
	HookEvent("charger_carry_end", Squad_Event_Freed, EventHookMode_Post);
	HookEvent("charger_pummel_end", Squad_Event_Freed, EventHookMode_Post);
}

void Squad_OnCvarChanged(ConVar convar, const char[] oldValue, const char[] newValue)
{
	Squad_RefreshCvars();
	if (!g_bSquadPinRescue)
	{
		for (int i = 1; i <= MaxClients; i++)
		{
			if (g_bFormationRescuing[i]) Squad_ClearRescue(i, true);
		}
	}
}

void Squad_RefreshCvars()
{
	g_bSquadPinRescue       = g_hSquadPinRescue.BoolValue;
	g_fSquadPinRange        = g_hSquadPinRange.FloatValue;
	g_iSquadSIVoiceMode     = g_hSquadSIVoice.IntValue;
	g_fSquadSIVoiceRange    = g_hSquadSIVoiceRange.FloatValue;
	g_fSquadSIVoiceGlobalCD = g_hSquadSIVoiceCD.FloatValue;
	g_bSquadSIAutoMark      = g_hSquadSIAutoMark.BoolValue;
	g_bSquadLadderQueue     = g_hSquadLadderQueue.BoolValue;
	g_bSquadElevRegroup     = g_hSquadElevRegroup.BoolValue;
	g_fSquadCatchupDist     = g_hSquadCatchupDist.FloatValue;
}

void Squad_StartTimers()
{
	delete g_hSquadUpdateTimer;
	delete g_hSquadRescueTimer;
	delete g_hSquadSpotTimer;
	g_hSquadUpdateTimer = CreateTimer(0.25, Squad_Timer_Update, _, TIMER_REPEAT);
	g_hSquadRescueTimer = CreateTimer(0.15, Squad_Timer_MonitorRescue, _, TIMER_REPEAT);
	g_hSquadSpotTimer   = CreateTimer(0.25, Squad_Timer_SpotSI, _, TIMER_REPEAT);
}

void Squad_StopTimers()
{
	delete g_hSquadUpdateTimer;
	delete g_hSquadRescueTimer;
	delete g_hSquadSpotTimer;
}

void Squad_CacheLadders()
{
	g_iLadderCount = 0;
	int ent = -1;
	float orig[3], mins[3], maxs[3];
	while ((ent = FindEntityByClassname(ent, "func_simpleladder")) != -1 && g_iLadderCount < MAX_CACHED_LADDERS)
	{
		if (!IsValidEntity(ent)) continue;

		// Skip Infected-only Versus climb ladders (m_iTeamNum == 3 / TEAM_INFECTED)!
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
		if (maxZ - minZ < 48.0) continue;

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
void Squad_RecordObservedLadder(const float pos[3], float now)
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

void Squad_ReleaseMove(int bot, bool issueReset)
{
	if (bot <= 0 || bot > MaxClients) return;

	bool wasMoving = g_bSquadMoving[bot];
	g_bSquadMoving[bot]   = false;
	g_fSquadPulseEnd[bot] = 0.0;

	if (issueReset && wasMoving && BotAI_IsAliveBot(bot))
	{
		BotAI_SafeResetBotMove(bot, MOD_SQUAD);
	}
}

void Squad_ClearRescue(int bot, bool issueReset)
{
	if (bot <= 0 || bot > MaxClients) return;

	bool wasRescuing = g_bFormationRescuing[bot];
	g_bFormationRescuing[bot]   = false;
	g_iSquadRescueVictim[bot]   = 0;
	g_iSquadRescueAttacker[bot] = 0;
	g_bSquadRescueMoving[bot]   = false;
	g_fSquadRescueLastCmd[bot]  = 0.0;

	if (issueReset && wasRescuing && BotAI_IsAliveBot(bot))
	{
		BotAI_SafeResetBotMove(bot, MOD_RESCUE);
	}
}

void Squad_ClearClient(int client)
{
	if (client <= 0 || client > MaxClients) return;
	Squad_ReleaseMove(client, false);
	Squad_ClearRescue(client, false);
	g_iFormationLeader[client]      = 0;
	g_bBotCatchingUp[client]        = false;
	g_fFormLeaderSpeed[client]      = 0.0;
	g_fFormLeaderVel[client][0]     = 0.0;
	g_fFormLeaderVel[client][1]     = 0.0;
	g_fFormLeaderVel[client][2]     = 0.0;
	g_fSquadRecentDamage[client]    = 0.0;
	g_fSquadSIVoiceCDUntil[client]  = 0.0;
	g_fSquadSIMarkCDUntil[client]   = 0.0;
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

void Squad_ResetAll(bool issueReset)
{
	g_fSquadNextGlobalVoice = 0.0;
	g_fSquadNextGlobalMark  = 0.0;
	g_iSpottedSICount       = 0;
	g_iLadderTurnBot        = 0;
	g_fLadderTurnUntil      = 0.0;
	g_fLadderTurnOffTime    = 0.0;
	g_fLadderTurnCooldown   = 0.0;
	g_fLadderLastClimbZ     = 0.0;
	g_fLadderStallStart     = 0.0;
	g_bLadderTurnWasOn      = false;

	for (int k = 0; k < 16; k++)
	{
		g_iSquadWitchMarkRef[k] = INVALID_ENT_REFERENCE;
		g_fSquadWitchMarkCD[k]  = 0.0;
	}

	for (int i = 1; i <= MaxClients; i++)
	{
		Squad_ReleaseMove(i, issueReset);
		Squad_ClearRescue(i, issueReset);
		Squad_ClearClient(i);
	}
}

void Squad_OnClientDisconnect(int client)
{
	Squad_ClearClient(client);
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
			Squad_ReleaseMove(i, true);
		}
		if (g_iSquadRescueVictim[i] == client || g_iSquadRescueAttacker[i] == client)
		{
			Squad_ClearRescue(i, true);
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

void Squad_OnTakeDamagePost(int victim, float damage)
{
	if (damage <= 0.0 || !BotAI_IsAliveBot(victim)) return;

	g_fSquadRecentDamage[victim] = GetGameTime() + 1.5;
	if (g_bSquadMoving[victim] && !g_bElevClimbing[victim] && !g_bEndZoneEntering[victim] && !g_bBotCatchingUp[victim])
	{
		Squad_ReleaseMove(victim, true);
	}
}

void Squad_Event_Death(Event event, const char[] name, bool dontBroadcast)
{
	int dead = GetClientOfUserId(event.GetInt("userid"));
	if (dead <= 0 || dead > MaxClients) return;

	g_fSquadSIVoiceCDUntil[dead] = 0.0;
	g_fSquadSIMarkCDUntil[dead]  = 0.0;
	g_bLadderWaiting[dead]       = false;
	g_bLadderClearing[dead]      = false;
	g_bElevClimbing[dead]        = false;
	g_bEndZoneEntering[dead]     = false;
	g_bWasOnLadder[dead]         = false;
	g_bEndDoorYielding[dead]     = false;
	g_bReviveGoing[dead]         = false;
	g_iReviveAssistTarget[dead]  = 0;

	if (g_iLadderTurnBot == dead)
	{
		g_iLadderTurnBot     = 0;
		g_bLadderTurnWasOn   = false;
		g_fLadderTurnOffTime = 0.0;
	}
	for (int i = 1; i <= MaxClients; i++)
	{
		if (g_iFormationLeader[i] == dead)
		{
			g_iFormationLeader[i] = 0;
		}
		if (g_bFormationRescuing[i] && (g_iSquadRescueVictim[i] == dead || g_iSquadRescueAttacker[i] == dead))
		{
			Squad_ClearRescue(i, true);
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

// ---- Squad-Spotted SI Built-In Voice Callouts & Shared Target List ----
void Squad_GetSpecialTypeName(int zClass, char buffer[16])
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

void Squad_TrySpeakWarnVoice(int spotter, int si, int zClass, float now)
{
	if (g_iSquadSIVoiceMode <= 0 || now < g_fSquadNextGlobalVoice || now < g_fSquadSIVoiceCDUntil[si]) return;
	if (spotter <= 0 || spotter > MaxClients || !IsClientInGame(spotter) || !IsPlayerAlive(spotter) || GetClientTeam(spotter) != TEAM_SURVIVOR) return;
	if (g_iSquadSIVoiceMode == 1 && !IsFakeClient(spotter)) return;
	if (L4D_IsPlayerIncapacitated(spotter) || L4D_IsPlayerPinned(spotter)) return;

	char specialType[16];
	Squad_GetSpecialTypeName(zClass, specialType);
	if (specialType[0] == '\0') return;

	char ctx[48];
	FormatEx(ctx, sizeof(ctx), "SpecialType:%s:2", specialType);
	SetVariantString(ctx);
	AcceptEntityInput(spotter, "AddContext");

	SetVariantString("PlayerWarnSpecial");
	AcceptEntityInput(spotter, "SpeakResponseConcept");

	SetVariantString("SpecialType");
	AcceptEntityInput(spotter, "RemoveContext");

	g_fSquadSIVoiceCDUntil[si] = now + 15.0;
	g_fSquadNextGlobalVoice    = now + g_fSquadSIVoiceGlobalCD;
}

void Squad_TryAutoMarkInfected(int botSpotter, int target, bool isWitch, float now)
{
	if (!g_bSquadSIAutoMark || !g_bItemHintMarkInfectedOk || !BotAI_IsAliveBot(botSpotter)) return;
	if (now < g_fSquadNextGlobalMark) return;
	if (L4D_IsPlayerIncapacitated(botSpotter) || L4D_IsPlayerPinned(botSpotter) || L4D_IsPlayerHangingFromLedge(botSpotter)) return;

	if (!isWitch)
	{
		if (target <= 0 || target > MaxClients || now < g_fSquadSIMarkCDUntil[target]) return;
	}
	else
	{
		int wRef = EntIndexToEntRef(target);
		for (int k = 0; k < 16; k++)
		{
			if (g_iSquadWitchMarkRef[k] == wRef && now < g_fSquadWitchMarkCD[k]) return;
		}
	}

	if (L4D2_ItemHint_IsInfectedMarked(target)) return;

	if (L4D2_ItemHint_MarkInfected(botSpotter, target, isWitch))
	{
		g_fSquadNextGlobalMark = now + 1.2;
		if (!isWitch)
		{
			g_fSquadSIMarkCDUntil[target] = now + 11.5;
		}
		else
		{
			int wRef = EntIndexToEntRef(target);
			int slot = 0;
			for (int k = 0; k < 16; k++)
			{
				if (g_iSquadWitchMarkRef[k] == wRef || g_iSquadWitchMarkRef[k] == INVALID_ENT_REFERENCE || now >= g_fSquadWitchMarkCD[k])
				{
					slot = k;
					break;
				}
			}
			g_iSquadWitchMarkRef[slot] = wRef;
			g_fSquadWitchMarkCD[slot]  = now + 13.0;
		}
	}
}

Action Squad_Timer_SpotSI(Handle timer)
{
	if (!L4D_HasAnySurvivorLeftSafeArea())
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
			if (GetVectorDistance(survEye, siEye) > g_fSquadSIVoiceRange) continue;
			GetClientEyeAngles(s, survAng);
			if (!BotAI_IsInHumanFOV(survEye, survAng, siEye, 75.0)) continue;
			if (BotAI_HasSightLOS(s, survEye, siEye, si))
			{
				if (spotter == 0 || (g_iSquadSIVoiceMode == 1 && IsFakeClient(s))) spotter = s;
				if (botSpotter == 0 && IsFakeClient(s)) botSpotter = s;
				if (spotter > 0 && botSpotter > 0) break;
			}
		}

		if (spotter > 0 && !isTank)
		{
			Squad_TrySpeakWarnVoice(spotter, si, zClass, now);
			if (count < 8) g_iSpottedSIList[count++] = si;
		}
		if (botSpotter > 0)
		{
			Squad_TryAutoMarkInfected(botSpotter, si, false, now);
		}
	}

	// Also allow bots to auto-mark a visible Witch (strict unobstructed eye-FOV sight, zero wallhack!)
	if (g_bSquadSIAutoMark && g_bItemHintMarkInfectedOk && now >= g_fSquadNextGlobalMark)
	{
		int witch = -1;
		float wPos[3];
		while ((witch = FindEntityByClassname(witch, "witch")) != -1)
		{
			if (now < g_fSquadNextGlobalMark) break;
			if (!IsValidEntity(witch)) continue;
			if (HasEntProp(witch, Prop_Data, "m_iHealth") && GetEntProp(witch, Prop_Data, "m_iHealth") <= 0) continue;

			GetEntPropVector(witch, Prop_Send, "m_vecOrigin", wPos);
			wPos[2] += 42.0;

			for (int b = 1; b <= MaxClients; b++)
			{
				if (!BotAI_IsAliveBot(b) || L4D_IsPlayerIncapacitated(b) || L4D_IsPlayerPinned(b)) continue;
				GetClientEyePosition(b, survEye);
				if (GetVectorDistance(survEye, wPos) > g_fSquadSIVoiceRange) continue;
				GetClientEyeAngles(b, survAng);
				if (!BotAI_IsInHumanFOV(survEye, survAng, wPos, 70.0)) continue;
				if (BotAI_HasSightLOS(b, survEye, wPos, witch))
				{
					Squad_TryAutoMarkInfected(b, witch, true, now);
					break;
				}
			}
		}
	}

	g_iSpottedSICount = count;
	return Plugin_Continue;
}

// ---- Pin Rescue (Gun-First + Smoker Tongue Cut; Only Chase If No Sight Line To Attacker Or Tongue!) ----
void Squad_Event_Pinned(Event event, const char[] name, bool dontBroadcast)
{
	if (!g_bSquadPinRescue) return;

	DataPack dp = new DataPack();
	dp.WriteCell(event.GetInt("victim"));
	dp.WriteCell(event.GetInt("userid"));
	CreateTimer(0.05, Squad_Timer_StartPinRescue, dp, TIMER_FLAG_NO_MAPCHANGE | TIMER_DATA_HNDL_CLOSE);
}

bool Squad_BotHasGunForPinRescue(int bot, float &outEffRange)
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

void Squad_ComputePinFlankGoal(int attacker, const float attackerPos[3], const float victimPos[3], float outGoal[3])
{
	int zClass = GetEntProp(attacker, Prop_Send, "m_zombieClass");
	if (zClass == ZOMBIE_SMOKER)
	{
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

Action Squad_Timer_StartPinRescue(Handle timer, DataPack dp)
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
		if (minDist > g_fSquadPinRange) continue;

		// Multi-pin protection: keep saving an already-closer still-pinned teammate
		if (g_bFormationRescuing[bot] && g_iSquadRescueVictim[bot] != victim)
		{
			int curVic = g_iSquadRescueVictim[bot];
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

		// Immediately abort lower-priority tasks so rescue starts without delay!
		if (g_bDoorClosingBot[bot])    Saferoom_ClearBot(bot, false);
		if (g_bTriggerActive[bot])     Trigger_ClearBot(bot, false);
		if (g_bScavengeActive[bot])    Scavenge_ClearBot(bot, false);
		if (g_bWitchCrowning[bot])     Witch_ClearCrown(false);
		if (g_bBotHealChanneled[bot])  Heal_ClearBot(bot, false);
		if (g_bBotJumping[bot])        Jump_ClearBot(bot, false);

		g_bSquadMoving[bot]         = false;
		g_bFormationRescuing[bot]   = true;
		g_iSquadRescueVictim[bot]   = victim;
		g_iSquadRescueAttacker[bot] = attacker;
		g_fSquadRescueLastCmd[bot]  = now;

		GetClientEyePosition(bot, botEye);
		float gunRange = 0.0;
		bool inShoveReach = (newDist <= 92.0 && (zClass == ZOMBIE_SMOKER || zClass == ZOMBIE_HUNTER || zClass == ZOMBIE_JOCKEY));
		bool hasGun       = Squad_BotHasGunForPinRescue(bot, gunRange);
		bool canShootAtk  = (hasGun && BotAI_GetVisibleAimPoint(bot, botEye, attacker, TGT_SI, dummyAim) && GetVectorDistance(botPos, dummyAim) <= gunRange);
		bool canCutTongue = (!canShootAtk && hasGun && zClass == ZOMBIE_SMOKER && Combat_GetVisibleSmokerTonguePoint(bot, botEye, attacker, victim, dummyAim) && GetVectorDistance(botPos, dummyAim) <= gunRange);

		if (inShoveReach || canShootAtk || canCutTongue)
		{
			g_bSquadRescueMoving[bot] = false;
			BotAI_SafeResetBotMove(bot, MOD_RESCUE);
		}
		else
		{
			float moveGoal[3];
			Squad_ComputePinFlankGoal(attacker, attackerPos, victimPos, moveGoal);
			g_bSquadRescueMoving[bot] = true;
			L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, moveGoal);
		}
	}

	return Plugin_Stop;
}

void Squad_Event_Freed(Event event, const char[] name, bool dontBroadcast)
{
	if (strcmp(name, "charger_carry_end") == 0) return;

	int victim   = GetClientOfUserId(event.GetInt("victim"));
	int attacker = GetClientOfUserId(event.GetInt("userid"));

	for (int bot = 1; bot <= MaxClients; bot++)
	{
		if (!g_bFormationRescuing[bot]) continue;
		if ((victim > 0 && g_iSquadRescueVictim[bot] == victim) || (attacker > 0 && g_iSquadRescueAttacker[bot] == attacker))
		{
			Squad_ClearRescue(bot, true);
		}
	}
}

Action Squad_Timer_MonitorRescue(Handle timer)
{
	if (!g_bSquadPinRescue) return Plugin_Continue;

	float now = GetGameTime();
	float botPos[3], botEye[3], attackerPos[3], victimPos[3], dummyAim[3];

	for (int bot = 1; bot <= MaxClients; bot++)
	{
		if (!g_bFormationRescuing[bot]) continue;

		if (!BotAI_IsAliveBot(bot) || L4D_IsPlayerIncapacitated(bot) || L4D_IsPlayerPinned(bot)
			|| L4D_IsPlayerHangingFromLedge(bot) || g_bHazardEscaping[bot] || GetEntityMoveType(bot) == MOVETYPE_LADDER)
		{
			Squad_ClearRescue(bot, false);
			continue;
		}

		int victim   = g_iSquadRescueVictim[bot];
		int attacker = g_iSquadRescueAttacker[bot];

		bool vOk = (victim > 0 && victim <= MaxClients && IsClientInGame(victim) && IsPlayerAlive(victim) && L4D_IsPlayerPinned(victim));
		bool aOk = (attacker > 0 && attacker <= MaxClients && IsClientInGame(attacker) && IsPlayerAlive(attacker)
			&& GetClientTeam(attacker) == TEAM_INFECTED && GetEntProp(attacker, Prop_Send, "m_isGhost") == 0);

		if (!vOk || !aOk)
		{
			Squad_ClearRescue(bot, true);
			continue;
		}

		GetClientAbsOrigin(bot, botPos);
		GetClientEyePosition(bot, botEye);
		GetClientAbsOrigin(attacker, attackerPos);
		GetClientAbsOrigin(victim, victimPos);

		int zClass = GetEntProp(attacker, Prop_Send, "m_zombieClass");
		float victimDist = GetVectorDistance(botPos, victimPos);
		float gunRange = 0.0;
		bool inShoveReach = (victimDist <= 92.0 && (zClass == ZOMBIE_SMOKER || zClass == ZOMBIE_HUNTER || zClass == ZOMBIE_JOCKEY));
		bool hasGun       = Squad_BotHasGunForPinRescue(bot, gunRange);
		bool canShootAtk  = (hasGun && BotAI_GetVisibleAimPoint(bot, botEye, attacker, TGT_SI, dummyAim) && GetVectorDistance(botPos, dummyAim) <= gunRange);
		bool canCutTongue = (!canShootAtk && hasGun && zClass == ZOMBIE_SMOKER && Combat_GetVisibleSmokerTonguePoint(bot, botEye, attacker, victim, dummyAim) && GetVectorDistance(botPos, dummyAim) <= gunRange);

		if (inShoveReach || canShootAtk || canCutTongue)
		{
			if (g_bSquadRescueMoving[bot])
			{
				g_bSquadRescueMoving[bot]  = false;
				g_fSquadRescueLastCmd[bot] = now;
				BotAI_SafeResetBotMove(bot, MOD_RESCUE);
			}
		}
		else if (!g_bSquadRescueMoving[bot] || (now - g_fSquadRescueLastCmd[bot]) >= 0.6)
		{
			float moveGoal[3];
			Squad_ComputePinFlankGoal(attacker, attackerPos, victimPos, moveGoal);
			g_bSquadRescueMoving[bot]  = true;
			g_fSquadRescueLastCmd[bot] = now;
			L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, moveGoal);
		}
	}

	return Plugin_Continue;
}

// ---- Upper-Deck Landing Spot (For Staircase / Elevation Regroup Only) ----
void Squad_ComputeUpperPlatformGoal(int leader, const float leaderPos[3], const float botPos[3], int bot, float outGoal[3])
{
	float awayX = leaderPos[0] - botPos[0];
	float awayY = leaderPos[1] - botPos[1];
	float prefYaw = 0.0;
	if ((awayX * awayX + awayY * awayY) > 16.0)
	{
		prefYaw = RadToDeg(ArcTangent2(awayY, awayX));
	}
	else
	{
		float lAng[3];
		GetClientEyeAngles(leader, lAng);
		prefYaw = lAng[1];
	}

	float spread = ((bot % 3) == 0) ? 0.0 : (((bot % 3) == 1) ? 35.0 : -35.0);
	static const float offsets[8] = { 0.0, 35.0, -35.0, 70.0, -70.0, 110.0, -110.0, 150.0 };
	static const float radii[2]   = { 90.0, 56.0 };

	for (int r = 0; r < 2; r++)
	{
		float radDist = radii[r];
		for (int a = 0; a < 8; a++)
		{
			float deg = BotAI_NormalizeAngle(prefYaw + spread + offsets[a]);
			float rad = DegToRad(deg);
			float cand[3];
			cand[0] = leaderPos[0] + Cosine(rad) * radDist;
			cand[1] = leaderPos[1] + Sine(rad) * radDist;
			cand[2] = leaderPos[2];

			if (!BotAI_HasWalkableDirectPath(leader, leaderPos, cand)) continue;
			if (!BotAI_IsPointOnWalkableNav(cand, 24.0, 2.0, true)) continue;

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

// ---- Strict One-by-One Ladder Climbing Queue & Top-Exit Clearance ----
bool Squad_FindNearbyLadder(const float pos[3], float maxXY, float zPad, float outLadderPos[3])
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

bool Squad_ComputeLadderClearGoal(int bot, const float ladTopPos[3], float outGoal[3])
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
			if (!BotAI_IsPointOnWalkableNav(cand, 44.0, 4.0, true)) continue;

			Address area = L4D_GetNearestNavArea(cand, 64.0, false, false, false, TEAM_SURVIVOR);
			if (area == Address_Null || L4D_NavArea_IsBlocked(area, TEAM_SURVIVOR, false)) continue;

			float nz = L4D_NavArea_GetZ(area, cand);
			if (FloatAbs(nz - botPos[2]) > 44.0) continue;
			cand[2] = nz;

			float dLad = BotAI_GetDistXY(cand, ladTopPos);
			if (dLad < 88.0) continue;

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

void Squad_TriggerLadderClear(int bot, const float ladTopPos[3], float now)
{
	if (!BotAI_IsAliveBot(bot) || g_bHazardEscaping[bot]) return;
	if (L4D_IsPlayerIncapacitated(bot) || L4D_IsPlayerPinned(bot) || L4D_IsPlayerHangingFromLedge(bot)) return;

	float goal[3];
	if (Squad_ComputeLadderClearGoal(bot, ladTopPos, goal))
	{
		g_bLadderClearing[bot]    = true;
		g_fLadderClearUntil[bot]  = now + 2.2;
		g_fLadderClearAnchor[bot] = ladTopPos;
		g_fLadderClearGoal[bot]   = goal;
		g_bLadderWaiting[bot]     = false;
		Squad_ReleaseMove(bot, true);
	}
}

void Squad_UpdateLadderQueue(float now)
{
	for (int i = 1; i <= MaxClients; i++)
	{
		g_bLadderWaiting[i] = false;
	}

	if (!g_bSquadLadderQueue)
	{
		g_iLadderTurnBot     = 0;
		g_bLadderTurnWasOn   = false;
		g_fLadderTurnOffTime = 0.0;
		for (int i = 1; i <= MaxClients; i++) g_bLadderClearing[i] = false;
		return;
	}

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
			climbers[climbCount]   = i;
			climberPos[climbCount] = curPos;
			g_bWasOnLadder[i]      = true;
			g_fBotLastLadderPos[i] = curPos;
			g_bLadderClearing[i]   = false;
			Squad_RecordObservedLadder(curPos, now);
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
				if (curPos[2] >= g_fBotLastLadderPos[i][2] - 28.0)
				{
					Squad_TriggerLadderClear(i, g_fBotLastLadderPos[i], now);
				}
			}

			if (IsFakeClient(i) && g_bLadderNeedClear[i])
			{
				g_bLadderNeedClear[i] = false;
				if (!g_bLadderClearing[i])
				{
					Squad_TriggerLadderClear(i, g_fLadderNeedClearPos[i], now);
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

			if (dXY < 118.0 && dz >= -24.0 && dz <= 220.0)
			{
				if (!g_bLadderClearing[b])
				{
					Squad_TriggerLadderClear(b, climberPos[c], now);
				}
				break;
			}

			if (dXY <= 155.0 && dz < -24.0 && dz >= -280.0)
			{
				g_bLadderWaiting[b]      = true;
				g_fLadderWaitAvoid[b][0] = climberPos[c][0];
				g_fLadderWaitAvoid[b][1] = climberPos[c][1];
				break;
			}
		}
	}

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

			if (Squad_FindNearbyLadder(botPos, 80.0, 48.0, ladPos))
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

			if (botPos[2] >= turnBotPos[2] + 48.0 && dXY < 115.0)
			{
				if (!g_bLadderClearing[b])
				{
					Squad_TriggerLadderClear(b, g_fLadderTurnPos, now);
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

// ---- Ledge-Hang / Incap Revive Assist & Anti-Stall Nudge ----
void Squad_UpdateReviveAssist(float now)
{
	bool prevGoing[MAXPLAYERS + 1];
	for (int i = 1; i <= MaxClients; i++)
	{
		prevGoing[i]      = g_bReviveGoing[i];
		g_bReviveGoing[i] = false;
	}

	int victims[MAXPLAYERS + 1];
	int vCount = 0;

	for (int pass = 0; pass < 2; pass++)
	{
		for (int s = 1; s <= MaxClients; s++)
		{
			if (!IsClientInGame(s) || GetClientTeam(s) != TEAM_SURVIVOR || !IsPlayerAlive(s)) continue;
			if (L4D_IsPlayerPinned(s)) continue;

			bool isLedge = L4D_IsPlayerHangingFromLedge(s);
			bool isIncap = L4D_IsPlayerIncapacitated(s);
			if (pass == 0 && !isLedge) continue;
			if (pass == 1 && (!isIncap || isLedge)) continue;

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
				|| g_bDoorClosingBot[b] || g_bBotHealChanneled[b] || g_bBotJumping[b]
				|| g_bLadderWaiting[b] || g_bLadderClearing[b] || g_bEndZoneEntering[b]
				|| GetEntityMoveType(b) == MOVETYPE_LADDER)
			{
				continue;
			}
			if (SafeRevive_ShouldBlock(b, v)) continue;

			GetClientAbsOrigin(b, bPos);
			float d = GetVectorDistance(bPos, vPos);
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

			if (newlyAssigned)
			{
				g_fReviveLastDist[bestBot]   = realDist;
				g_fReviveStallStart[bestBot] = now;
				g_fReviveNudgeUntil[bestBot] = 0.0;
				Squad_ReleaseMove(bestBot, true);
			}
			else if (g_fReviveNudgeUntil[bestBot] > 0.0)
			{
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
				if (g_bSquadMoving[bestBot]) Squad_ReleaseMove(bestBot, true);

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

// ---- Lightweight Nearest-Human Leader & Speed Tracking + Non-Formation Navigation Assists ----
void Squad_UpdateHumanLeaders()
{
	int humans[MAXPLAYERS + 1];
	float humPos[MAXPLAYERS + 1][3];
	int hCount = 0;

	for (int h = 1; h <= MaxClients; h++)
	{
		if (BotAI_IsAliveHuman(h))
		{
			humans[hCount] = h;
			GetClientAbsOrigin(h, humPos[hCount]);
			float vel[3];
			GetEntPropVector(h, Prop_Data, "m_vecVelocity", vel);
			g_fFormLeaderVel[h]   = vel;
			g_fFormLeaderSpeed[h] = SquareRoot(vel[0] * vel[0] + vel[1] * vel[1]);
			hCount++;
		}
		else
		{
			g_fFormLeaderSpeed[h]  = 0.0;
			g_fFormLeaderVel[h][0] = 0.0;
			g_fFormLeaderVel[h][1] = 0.0;
			g_fFormLeaderVel[h][2] = 0.0;
		}
	}

	float bPos[3];
	for (int bot = 1; bot <= MaxClients; bot++)
	{
		if (!BotAI_IsAliveBot(bot) || hCount == 0)
		{
			g_iFormationLeader[bot] = 0;
			continue;
		}
		if (hCount == 1)
		{
			g_iFormationLeader[bot] = humans[0];
			continue;
		}

		GetClientAbsOrigin(bot, bPos);
		int prevL = g_iFormationLeader[bot];
		int bestH = humans[0];
		float bestScore = 999999.0;
		for (int i = 0; i < hCount; i++)
		{
			float d = GetVectorDistance(bPos, humPos[i]);
			// Mild hysteresis so bot doesn't flip-flop between two humans standing side-by-side
			float score = (humans[i] == prevL) ? (d - 140.0) : d;
			if (score < bestScore)
			{
				bestScore = score;
				bestH     = humans[i];
			}
		}
		g_iFormationLeader[bot] = bestH;
	}
}

Action Squad_Timer_Update(Handle timer)
{
	if (!L4D_HasAnySurvivorLeftSafeArea()) return Plugin_Continue;

	float now = GetGameTime();
	Squad_UpdateHumanLeaders();
	Squad_UpdateLadderQueue(now);
	Squad_UpdateReviveAssist(now);

	float ciPos[128][3];
	int ciCount = 0;
	int ent = -1;
	while ((ent = FindEntityByClassname(ent, "infected")) != -1 && ciCount < 128)
	{
		if (!IsValidEntity(ent)) continue;
		if (GetEntProp(ent, Prop_Data, "m_lifeState") != 0 || GetEntProp(ent, Prop_Data, "m_iHealth") <= 0) continue;
		GetEntPropVector(ent, Prop_Send, "m_vecOrigin", ciPos[ciCount++]);
	}

	float botPos[3], leaderPos[3];

	for (int bot = 1; bot <= MaxClients; bot++)
	{
		g_bEndZoneEntering[bot] = false;
		g_bEndDoorYielding[bot] = false;
		g_bBotCatchingUp[bot]   = false;

		if (!BotAI_IsAliveBot(bot) || g_bFormationRescuing[bot] || g_bReviveGoing[bot] || g_bWitchCrowning[bot]
			|| g_bBotHealChanneled[bot] || g_bBotJumping[bot] || g_bCombatKitingTank[bot] || g_bCombatChargingDodge[bot])
		{
			g_bSquadMoving[bot]  = false;
			g_bElevClimbing[bot] = false;
			continue;
		}

		if (g_bLadderWaiting[bot] || g_bLadderClearing[bot])
		{
			g_bElevClimbing[bot] = false;
			Squad_ReleaseMove(bot, true);
			continue;
		}

		int leader = g_iFormationLeader[bot];
		if (!BotAI_IsAliveHuman(leader))
		{
			g_bElevClimbing[bot] = false;
			Squad_ReleaseMove(bot, true);
			continue;
		}

		if (L4D_IsPlayerIncapacitated(bot) || L4D_IsPlayerHangingFromLedge(bot) || L4D_IsPlayerPinned(bot))
		{
			g_bSquadMoving[bot]  = false;
			g_bElevClimbing[bot] = false;
			continue;
		}

		if (GetEntPropEnt(bot, Prop_Send, "m_reviveTarget") > 0 || GetEntProp(bot, Prop_Send, "m_iCurrentUseAction") != 0)
		{
			g_bElevClimbing[bot] = false;
			Squad_ReleaseMove(bot, true);
			continue;
		}

		if (BotAI_IsHigherPriorityThanSquad(bot))
		{
			g_bSquadMoving[bot]  = false;
			g_bElevClimbing[bot] = false;
			continue;
		}

		GetClientAbsOrigin(bot, botPos);
		GetClientAbsOrigin(leader, leaderPos);

		float nearestCiSqr = 99999999.0;
		for (int c = 0; c < ciCount; c++)
		{
			float dSqr = GetVectorDistance(botPos, ciPos[c], true);
			if (dSqr < nearestCiSqr) nearestCiSqr = dSqr;
		}

		bool leaderInEnd   = BotAI_IsInEndSafeOrEscapeCached(leader, now);
		bool botInEnd      = BotAI_IsInEndSafeOrEscapeCached(bot, now);
		float distToLeader = GetVectorDistance(botPos, leaderPos);

		// ---- 1. Ending Saferoom / Rescue Vehicle Entry & Single-Door Yield ----
		if (leaderInEnd)
		{
			g_bElevClimbing[bot] = false;
			if (botInEnd)
			{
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

				Squad_ReleaseMove(bot, true);
				g_fEndZoneProgressTime[bot] = 0.0;
				g_fEndZoneNativeUntil[bot]  = 0.0;
				continue;
			}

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

			bool pointBlank = (nearestCiSqr <= 5184.0);
			bool tankClose  = Horde_HasTankNear(botPos, 210.0);
			if (pointBlank || tankClose || g_bCombatFlankingRiot[bot] || g_bCombatKitingTank[bot])
			{
				Squad_ReleaseMove(bot, true);
				continue;
			}

			if (g_fEndZoneProgressTime[bot] <= 0.0 || GetVectorDistance(botPos, g_fEndZoneLastPos[bot]) >= 22.0)
			{
				g_fEndZoneLastPos[bot]      = botPos;
				g_fEndZoneProgressTime[bot] = now;
			}

			if (now < g_fEndZoneNativeUntil[bot])
			{
				Squad_ReleaseMove(bot, true);
			}
			else if ((now - g_fEndZoneProgressTime[bot]) >= 2.2)
			{
				g_fEndZoneNativeUntil[bot]  = now + 2.2;
				g_fEndZoneProgressTime[bot] = now + 2.2;
				Squad_ReleaseMove(bot, true);
			}
			else if (!g_bSquadMoving[bot] || now >= g_fSquadPulseEnd[bot])
			{
				g_bSquadMoving[bot]   = true;
				g_fSquadPulseEnd[bot] = now + 0.90;
				L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, enterPos);
			}
			continue;
		}

		g_fEndZoneProgressTime[bot] = 0.0;
		g_fEndZoneNativeUntil[bot]  = 0.0;

		// ---- 2. Elevation / Staircase Regroup (Climb Up Onto Human's Floor!) ----
		float heightDiff = FloatAbs(leaderPos[2] - botPos[2]);
		bool leaderGrounded = ((GetEntityFlags(leader) & FL_ONGROUND) != 0
			&& GetEntityMoveType(leader) != MOVETYPE_LADDER
			&& !L4D_IsPlayerHangingFromLedge(leader)
			&& !L4D_IsInFirstCheckpoint(leader));

		if (g_bSquadElevRegroup && leaderGrounded)
		{
			if (heightDiff >= 56.0)
			{
				g_bElevClimbing[bot] = true;
			}
			else if (heightDiff <= 22.0)
			{
				g_bElevClimbing[bot]     = false;
				g_fElevProgressTime[bot] = 0.0;
				g_fElevNativeUntil[bot]  = 0.0;
			}
		}
		else
		{
			g_bElevClimbing[bot]     = false;
			g_fElevProgressTime[bot] = 0.0;
			g_fElevNativeUntil[bot]  = 0.0;
		}

		if (g_bElevClimbing[bot])
		{
			if (Horde_HasTankNear(botPos, 450.0) || g_bCombatFlankingRiot[bot] || g_bCombatKitingTank[bot])
			{
				Squad_ReleaseMove(bot, true);
				continue;
			}

			if (g_fElevProgressTime[bot] <= 0.0 || GetVectorDistance(botPos, g_fElevLastPos[bot]) >= 22.0)
			{
				g_fElevLastPos[bot]      = botPos;
				g_fElevProgressTime[bot] = now;
			}

			if (now < g_fElevNativeUntil[bot])
			{
				Squad_ReleaseMove(bot, true);
				continue;
			}
			if ((now - g_fElevProgressTime[bot]) >= 2.2)
			{
				g_fElevNativeUntil[bot]  = now + 2.2;
				g_fElevProgressTime[bot] = now + 2.2;
				Squad_ReleaseMove(bot, true);
				continue;
			}

			float upperGoal[3];
			Squad_ComputeUpperPlatformGoal(leader, leaderPos, botPos, bot, upperGoal);
			bool goalShifted = (GetVectorDistance(upperGoal, g_fElevGoalPos[bot]) > 96.0);
			if (!g_bSquadMoving[bot] || now >= g_fSquadPulseEnd[bot] || goalShifted)
			{
				g_bSquadMoving[bot]      = true;
				g_fSquadPulseEnd[bot]    = now + 1.6;
				g_fElevGoalPos[bot]      = upperGoal;
				g_fSquadLastGoalPos[bot] = upperGoal;
				L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, upperGoal);
			}
			continue;
		}

		// ---- 3. Pure Lag Catch-Up Behind Advancing Human (Zero Geometric Formation!) ----
		float leaderSpeed   = g_fFormLeaderSpeed[leader];
		bool humanAdvancing = (leaderSpeed >= 130.0 && !L4D_IsInFirstCheckpoint(leader) && !g_bHordeActive);
		bool catchUpMode    = (g_fSquadCatchupDist > 0.0 && !L4D_IsInFirstCheckpoint(leader)
			&& (distToLeader >= g_fSquadCatchupDist || (humanAdvancing && distToLeader >= 210.0)));
		g_bBotCatchingUp[bot] = (g_fSquadCatchupDist > 0.0 && distToLeader >= g_fSquadCatchupDist && !L4D_IsInFirstCheckpoint(leader));

		if (!catchUpMode)
		{
			// Inside natural follow range -> release completely to native L4D2 SurvivorBot movement!
			Squad_ReleaseMove(bot, true);
			continue;
		}

		// Pause catch-up if fighting a nearby Tank, Riot, point-blank zombie (< 85u), or guarding a nearby channeling/biled teammate
		bool tankNear   = Horde_HasTankNear(botPos, 450.0);
		bool pointBlank = (nearestCiSqr <= 7225.0);
		if (tankNear || pointBlank || g_bCombatFlankingRiot[bot] || g_bCombatKitingTank[bot])
		{
			Squad_ReleaseMove(bot, true);
			continue;
		}

		bool guardingVIP = false;
		float vipPos[3];
		for (int v = 1; v <= MaxClients; v++)
		{
			if (v != bot && IsClientInGame(v) && GetClientTeam(v) == TEAM_SURVIVOR && IsPlayerAlive(v)
				&& (BotAI_IsTeammateChannelingVIP(v) || g_bPlayerBiled[v]))
			{
				GetClientAbsOrigin(v, vipPos);
				if (GetVectorDistance(botPos, vipPos) <= 380.0 && FloatAbs(vipPos[2] - botPos[2]) <= 72.0)
				{
					guardingVIP = true;
					break;
				}
			}
		}
		if (guardingVIP && distToLeader <= 520.0)
		{
			Squad_ReleaseMove(bot, true);
			continue;
		}

		float catchGoal[3];
		catchGoal = leaderPos;
		if (humanAdvancing && leaderSpeed >= 130.0)
		{
			float leadDist = leaderSpeed * 0.35;
			if (leadDist > 90.0) leadDist = 90.0;
			float leadCand[3];
			leadCand[0] = leaderPos[0] + (g_fFormLeaderVel[leader][0] / leaderSpeed) * leadDist;
			leadCand[1] = leaderPos[1] + (g_fFormLeaderVel[leader][1] / leaderSpeed) * leadDist;
			leadCand[2] = leaderPos[2];
			if (BotAI_HasWalkableDirectPath(leader, leaderPos, leadCand)
				&& BotAI_IsPointOnWalkableNav(leadCand, 32.0, 2.0, true)
				&& !BotAI_IsHazardNear(leadCand, 14400.0))
			{
				catchGoal = leadCand;
			}
		}

		bool goalMoved = (GetVectorDistance(catchGoal, g_fSquadLastGoalPos[bot]) > 105.0);
		if (!g_bSquadMoving[bot] || now >= g_fSquadPulseEnd[bot] || goalMoved)
		{
			g_bSquadMoving[bot]      = true;
			g_fSquadPulseEnd[bot]    = now + 0.45;
			g_fSquadLastGoalPos[bot] = catchGoal;
			L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, catchGoal);
		}
	}

	return Plugin_Continue;
}

// Priority 3 in OnPlayerRunCmd: Ladder climbing queue / rim exit clearance & ending-saferoom single-door yield ONLY!
bool Squad_OnPlayerRunCmd(int client, int &buttons, float vel[3], const float angles[3])
{
	float now = GetGameTime();
	bool changed = false;

	if (g_bSquadLadderQueue && !g_bHazardEscaping[client]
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
				Squad_RecordObservedLadder(bPos, now);
			}

			if ((buttons & IN_JUMP) != 0)
			{
				buttons &= ~IN_JUMP;
				changed = true;
			}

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
						g_bBotDirectStrafe[client] = true;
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
						BotAI_SetWorldMoveDir(angles, awayX, awayY, 165.0, vel);
						g_bBotDirectStrafe[client] = true;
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
			g_bBotDirectStrafe[client] = true;
			changed = true;
		}
		else
		{
			g_bEndDoorYielding[client] = false;
		}
	}

	return changed;
}
