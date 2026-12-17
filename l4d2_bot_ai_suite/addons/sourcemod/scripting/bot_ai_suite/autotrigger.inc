// ====================================================================================================
// Module 5: Generic Official & Custom Campaign Map Button / Finale Auto-Trigger
// ====================================================================================================

#define TRIG_KIND_NONE          0
#define TRIG_KIND_BUTTON        1
#define TRIG_KIND_TIMED         2
#define TRIG_KIND_FINALE        3
#define SF_BUTTON_USE_ACTIVATES 1024
#define SF_BUTTON_LOCKED        2048
#define TRIG_MAX_BL             8
#define TRIG_MAX_CD             64

ConVar g_hTrigEnable;
ConVar g_hTrigWithHumans;
ConVar g_hTrigFinaleHumans;
ConVar g_hTrigRange;
ConVar g_hTrigCooldown;
ConVar g_hTrigThreatRange;
ConVar g_hTrigAnnounce;
ConVar g_hTrigAutoMark;

bool  g_bTrigEnable = true;
bool  g_bTrigWithHumans = true;
bool  g_bTrigFinaleHumans = false;
float g_fTrigRange = 450.0;
float g_fTrigCooldown = 20.0;
float g_fTrigThreatSqr = 202500.0;
bool  g_bTrigAnnounce = true;
bool  g_bTrigAutoMark = true;

int   g_iTrigTargetRef[MAXPLAYERS + 1];
int   g_iTrigTargetKind[MAXPLAYERS + 1];
float g_fTrigTargetPos[MAXPLAYERS + 1][3];
float g_fTrigStart[MAXPLAYERS + 1];
float g_fTrigPressStart[MAXPLAYERS + 1];
float g_fTrigPressUntil[MAXPLAYERS + 1];
int   g_iTrigTimedSec[MAXPLAYERS + 1];
float g_fTrigLastMove[MAXPLAYERS + 1];
bool  g_bTrigTimedEngaged[MAXPLAYERS + 1];
float g_fTrigCmdCD[MAXPLAYERS + 1];

int   g_iTrigCDRef[TRIG_MAX_CD];
float g_fTrigCDUntil[TRIG_MAX_CD];
int   g_iTrigCDCursor = 0;
int   g_iTrigBLRef[MAXPLAYERS + 1][TRIG_MAX_BL];
float g_fTrigBLUntil[MAXPLAYERS + 1][TRIG_MAX_BL];
int   g_iTrigBLCursor[MAXPLAYERS + 1];

Handle g_hTrigScanTimer = null;
Handle g_hTrigMonTimer  = null;

void Trigger_Init()
{
	g_hTrigEnable       = CreateConVar("l4d2_bot_ai_trigger_enable", "1", "[自动机关] 0=关闭, 1=开启电脑自动走去触发官图/三方图机关", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hTrigWithHumans   = CreateConVar("l4d2_bot_ai_trigger_with_humans", "1", "[自动机关] 0=仅全电脑时触发, 1=真人活着时路过普通机关也会触发", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hTrigFinaleHumans = CreateConVar("l4d2_bot_ai_trigger_finale_with_humans", "0", "[自动机关] 0=有真人时不擅自开救援电台, 1=有真人时也自动开救援", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hTrigRange        = CreateConVar("l4d2_bot_ai_trigger_range", "450.0", "[自动机关] 电脑发现并走去按机关的最大距离", FCVAR_NOTIFY, true, 120.0, true, 1200.0);
	g_hTrigCooldown     = CreateConVar("l4d2_bot_ai_trigger_cooldown", "20.0", "[自动机关] 同一机关触发后的冷却时间(秒)", FCVAR_NOTIFY, true, 3.0, true, 180.0);
	g_hTrigThreatRange  = CreateConVar("l4d2_bot_ai_trigger_threat_range", "450.0", "[自动机关] 此距离内有特感/Tank时暂不按机关优先战斗", FCVAR_NOTIFY, true, 0.0, true, 1500.0);
	g_hTrigAnnounce     = CreateConVar("l4d2_bot_ai_trigger_announce", "1", "[自动机关] 0=静默, 1=电脑触发机关时在聊天框提示", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hTrigAutoMark     = CreateConVar("l4d2_bot_ai_trigger_auto_mark", "1", "[自动机关] 0=关闭, 1=电脑触发机关时自动调用标记插件(l4d2_item_hint)标出机关位置", FCVAR_NOTIFY, true, 0.0, true, 1.0);

	g_hTrigEnable.AddChangeHook(Trigger_OnCvarChanged);
	g_hTrigWithHumans.AddChangeHook(Trigger_OnCvarChanged);
	g_hTrigFinaleHumans.AddChangeHook(Trigger_OnCvarChanged);
	g_hTrigRange.AddChangeHook(Trigger_OnCvarChanged);
	g_hTrigCooldown.AddChangeHook(Trigger_OnCvarChanged);
	g_hTrigThreatRange.AddChangeHook(Trigger_OnCvarChanged);
	g_hTrigAnnounce.AddChangeHook(Trigger_OnCvarChanged);
	g_hTrigAutoMark.AddChangeHook(Trigger_OnCvarChanged);

	RegConsoleCmd("sm_trigger", Trigger_Cmd_Order, "让最近的电脑走去触发你准星指向或附近的机关/电台");
}

void Trigger_OnCvarChanged(ConVar convar, const char[] oldValue, const char[] newValue)
{
	Trigger_RefreshCvars();
	if (!g_bTrigEnable)
	{
		Trigger_ResetAll(true);
	}
}

void Trigger_RefreshCvars()
{
	g_bTrigEnable       = g_hTrigEnable.BoolValue;
	g_bTrigWithHumans   = g_hTrigWithHumans.BoolValue;
	g_bTrigFinaleHumans = g_hTrigFinaleHumans.BoolValue;
	g_fTrigRange        = g_hTrigRange.FloatValue;
	g_fTrigCooldown     = g_hTrigCooldown.FloatValue;
	g_bTrigAnnounce     = g_hTrigAnnounce.BoolValue;
	g_bTrigAutoMark     = g_hTrigAutoMark.BoolValue;

	float tr = g_hTrigThreatRange.FloatValue;
	g_fTrigThreatSqr = (tr > 0.0) ? (tr * tr) : 0.0;
}

void Trigger_StartTimers()
{
	delete g_hTrigScanTimer;
	delete g_hTrigMonTimer;
	g_hTrigScanTimer = CreateTimer(1.0, Trigger_Timer_Scan, _, TIMER_REPEAT);
	g_hTrigMonTimer  = CreateTimer(0.2, Trigger_Timer_Monitor, _, TIMER_REPEAT);
}

void Trigger_StopTimers()
{
	delete g_hTrigScanTimer;
	delete g_hTrigMonTimer;
}

void Trigger_OnMapStart()
{
	Trigger_OnRoundStart();
	Trigger_StartTimers();
}

void Trigger_OnRoundStart()
{
	Trigger_ResetAll(false);
	for (int i = 0; i < TRIG_MAX_CD; i++)
	{
		g_iTrigCDRef[i]   = INVALID_ENT_REFERENCE;
		g_fTrigCDUntil[i] = 0.0;
	}
	g_iTrigCDCursor = 0;
}

void Trigger_SetEntCooldown(int ent, float cdSec)
{
	if (!IsValidEntity(ent)) return;
	int ref = EntIndexToEntRef(ent);
	float now = GetGameTime();
	float until = now + cdSec;

	int freeSlot = -1;
	for (int i = 0; i < TRIG_MAX_CD; i++)
	{
		if (g_iTrigCDRef[i] == ref)
		{
			g_fTrigCDUntil[i] = until;
			return;
		}
		if (freeSlot == -1 && (g_iTrigCDRef[i] == INVALID_ENT_REFERENCE || g_fTrigCDUntil[i] <= now || EntRefToEntIndex(g_iTrigCDRef[i]) == INVALID_ENT_REFERENCE))
		{
			freeSlot = i;
		}
	}
	if (freeSlot == -1)
	{
		freeSlot = g_iTrigCDCursor;
		g_iTrigCDCursor = (g_iTrigCDCursor + 1) % TRIG_MAX_CD;
	}
	g_iTrigCDRef[freeSlot]   = ref;
	g_fTrigCDUntil[freeSlot] = until;
}

bool Trigger_IsEntOnCooldown(int ent, float now)
{
	int ref = EntIndexToEntRef(ent);
	for (int i = 0; i < TRIG_MAX_CD; i++)
	{
		if (g_iTrigCDRef[i] == ref && g_fTrigCDUntil[i] > now) return true;
	}
	return false;
}

void Trigger_ResetAll(bool issueReset)
{
	for (int i = 1; i <= MaxClients; i++)
	{
		Trigger_ClearBot(i, issueReset);
		Trigger_ClearBL(i);
		g_fTrigCmdCD[i] = 0.0;
	}
}

void Trigger_ClearBot(int client, bool issueReset)
{
	if (client <= 0 || client > MaxClients) return;

	bool wasBusy = g_bTriggerActive[client];
	g_bTriggerActive[client]      = false;
	g_bTriggerPressingUse[client] = false;
	g_iTrigTargetRef[client]      = INVALID_ENT_REFERENCE;
	g_iTrigTargetKind[client]     = TRIG_KIND_NONE;
	g_fTrigStart[client]          = 0.0;
	g_fTrigPressStart[client]     = 0.0;
	g_fTrigPressUntil[client]     = 0.0;
	g_iTrigTimedSec[client]       = 0;
	g_fTrigLastMove[client]       = 0.0;
	g_bTrigTimedEngaged[client]   = false;

	if (issueReset && wasBusy)
	{
		BotAI_SafeResetBotMove(client, MOD_TRIGGER);
	}
}

void Trigger_ClearBL(int client)
{
	if (client <= 0 || client > MaxClients) return;
	g_iTrigBLCursor[client] = 0;
	for (int k = 0; k < TRIG_MAX_BL; k++)
	{
		g_iTrigBLRef[client][k]   = INVALID_ENT_REFERENCE;
		g_fTrigBLUntil[client][k] = 0.0;
	}
}

void Trigger_AddBL(int client, int entRef, float duration)
{
	int idx = g_iTrigBLCursor[client] % TRIG_MAX_BL;
	g_iTrigBLRef[client][idx]   = entRef;
	g_fTrigBLUntil[client][idx] = GetGameTime() + duration;
	g_iTrigBLCursor[client]     = (idx + 1) % TRIG_MAX_BL;
}

bool Trigger_IsBL(int client, int entRef)
{
	float now = GetGameTime();
	for (int k = 0; k < TRIG_MAX_BL; k++)
	{
		if (g_iTrigBLRef[client][k] == entRef && g_fTrigBLUntil[client][k] > now) return true;
	}
	return false;
}

bool Trigger_IsClaimed(int entRef)
{
	for (int i = 1; i <= MaxClients; i++)
	{
		if (g_bTriggerActive[i] && g_iTrigTargetRef[i] == entRef) return true;
	}
	return false;
}

void Trigger_OnTakeDamagePost(int victim, float damage)
{
	if (damage > 0.0 && victim > 0 && victim <= MaxClients && g_bTriggerActive[victim])
	{
		Trigger_ClearBot(victim, true);
	}
}

bool Trigger_IsEligibleBot(int client)
{
	if (!BotAI_IsAliveBot(client)) return false;
	if (L4D_IsPlayerIncapacitated(client) || L4D_IsPlayerHangingFromLedge(client) || L4D_IsPlayerPinned(client)) return false;
	if (GetEntityMoveType(client) == MOVETYPE_LADDER) return false;
	if (GetEntPropEnt(client, Prop_Send, "m_reviveTarget") > 0 || (!g_bTriggerPressingUse[client] && GetEntProp(client, Prop_Send, "m_iCurrentUseAction") != 0)) return false;
	if (g_bHazardEscaping[client] || g_bFormationRescuing[client] || g_bWitchCrowning[client] || g_bDoorClosingBot[client]
		|| g_bBotHealChanneled[client] || g_bBotJumping[client]
		|| g_bReviveGoing[client] || g_bEndZoneEntering[client] || g_bLadderWaiting[client] || g_bLadderClearing[client] || g_bHordeThrowing[client])
	{
		return false;
	}
	return true;
}

bool Trigger_IsAnySurvivorPinned()
{
	for (int i = 1; i <= MaxClients; i++)
	{
		if (IsClientInGame(i) && GetClientTeam(i) == TEAM_SURVIVOR && IsPlayerAlive(i) && L4D_IsPlayerPinned(i)) return true;
	}
	return false;
}

bool Trigger_IsCombatUnsafe(int bot, const float botPos[3], bool checkPinned = true)
{
	if (checkPinned && Trigger_IsAnySurvivorPinned()) return true;

	if (g_fTrigThreatSqr > 0.0)
	{
		float infPos[3];
		for (int i = 1; i <= MaxClients; i++)
		{
			if (!IsClientInGame(i) || GetClientTeam(i) != TEAM_INFECTED || !IsPlayerAlive(i)) continue;
			if (GetEntProp(i, Prop_Send, "m_isGhost") != 0 || L4D_IsPlayerIncapacitated(i)) continue;

			int zClass = GetEntProp(i, Prop_Send, "m_zombieClass");
			float limitSqr = (zClass == ZOMBIE_TANK) ? (g_fTrigThreatSqr * 2.25) : g_fTrigThreatSqr;
			GetClientAbsOrigin(i, infPos);
			if (GetVectorDistance(botPos, infPos, true) <= limitSqr) return true;
		}
	}

	if (bot > 0 && bot <= MaxClients && (GetGameTime() - g_fBotNearestCommonTime[bot]) <= 0.30)
	{
		return (g_fBotNearestCommonDistSqr[bot] <= 32400.0);
	}
	return BotAI_HasLivingCommonWithin(botPos, 32400.0); // 180^2
}

void Trigger_GetEntityCenter(int ent, float outPos[3])
{
	float origin[3] = { 0.0, 0.0, 0.0 };
	if (HasEntProp(ent, Prop_Send, "m_vecOrigin"))
	{
		GetEntPropVector(ent, Prop_Send, "m_vecOrigin", origin);
	}

	if (HasEntProp(ent, Prop_Send, "m_vecMins") && HasEntProp(ent, Prop_Send, "m_vecMaxs"))
	{
		float mins[3], maxs[3], midL[3];
		GetEntPropVector(ent, Prop_Send, "m_vecMins", mins);
		GetEntPropVector(ent, Prop_Send, "m_vecMaxs", maxs);
		midL[0] = (mins[0] + maxs[0]) * 0.5;
		midL[1] = (mins[1] + maxs[1]) * 0.5;
		midL[2] = (mins[2] + maxs[2]) * 0.5;

		if (HasEntProp(ent, Prop_Send, "m_angRotation"))
		{
			float ang[3], fwd[3], right[3], up[3];
			GetEntPropVector(ent, Prop_Send, "m_angRotation", ang);
			GetAngleVectors(ang, fwd, right, up);
			outPos[0] = origin[0] + fwd[0] * midL[0] - right[0] * midL[1] + up[0] * midL[2];
			outPos[1] = origin[1] + fwd[1] * midL[0] - right[1] * midL[1] + up[1] * midL[2];
			outPos[2] = origin[2] + fwd[2] * midL[0] - right[2] * midL[1] + up[2] * midL[2];
		}
		else
		{
			outPos[0] = origin[0] + midL[0];
			outPos[1] = origin[1] + midL[1];
			outPos[2] = origin[2] + midL[2];
		}
	}
	else outPos = origin;
}

bool Trigger_IsDecorative(int ent)
{
	if (!HasEntProp(ent, Prop_Data, "m_iName")) return false;
	char targetName[64];
	GetEntPropString(ent, Prop_Data, "m_iName", targetName, sizeof(targetName));
	if (targetName[0] == '\0') return false;

	return (StrContains(targetName, "jukebox", false) != -1
		|| StrContains(targetName, "toilet", false) != -1
		|| StrContains(targetName, "faucet", false) != -1
		|| StrContains(targetName, "sink", false) != -1
		|| StrContains(targetName, "light_switch", false) != -1
		|| StrContains(targetName, "lightswitch", false) != -1
		|| StrContains(targetName, "arcade", false) != -1
		|| StrContains(targetName, "slotmachine", false) != -1);
}

int Trigger_Classify(int ent, bool allowFinale, bool ignoreCooldown, float entPos[3])
{
	if (ent == INVALID_ENT_REFERENCE || (ent >= 0 && ent <= MaxClients) || !IsValidEntity(ent)) return TRIG_KIND_NONE;
	if (!ignoreCooldown && Trigger_IsEntOnCooldown(ent, GetGameTime())) return TRIG_KIND_NONE;

	char cls[64];
	GetEntityClassname(ent, cls, sizeof(cls));

	int kind = TRIG_KIND_NONE;
	if (strcmp(cls, "func_button") == 0)
	{
		if (HasEntProp(ent, Prop_Data, "m_bLocked") && GetEntProp(ent, Prop_Data, "m_bLocked") != 0) return TRIG_KIND_NONE;
		if (HasEntProp(ent, Prop_Data, "m_spawnflags"))
		{
			int sf = GetEntProp(ent, Prop_Data, "m_spawnflags");
			if ((sf & SF_BUTTON_LOCKED) != 0 || (sf & SF_BUTTON_USE_ACTIVATES) == 0) return TRIG_KIND_NONE;
		}
		if (HasEntProp(ent, Prop_Data, "m_toggle_state") && GetEntProp(ent, Prop_Data, "m_toggle_state") != 1) return TRIG_KIND_NONE;
		if (Trigger_IsDecorative(ent)) return TRIG_KIND_NONE;
		kind = TRIG_KIND_BUTTON;
	}
	else if (strcmp(cls, "func_button_timed") == 0)
	{
		if (HasEntProp(ent, Prop_Data, "m_bLocked") && GetEntProp(ent, Prop_Data, "m_bLocked") != 0) return TRIG_KIND_NONE;
		if (HasEntProp(ent, Prop_Data, "m_spawnflags") && (GetEntProp(ent, Prop_Data, "m_spawnflags") & SF_BUTTON_LOCKED) != 0) return TRIG_KIND_NONE;
		if (Trigger_IsDecorative(ent)) return TRIG_KIND_NONE;
		kind = TRIG_KIND_TIMED;
	}
	else if (strcmp(cls, "trigger_finale") == 0)
	{
		if (!allowFinale) return TRIG_KIND_NONE;
		if (HasEntProp(ent, Prop_Data, "m_bDisabled") && GetEntProp(ent, Prop_Data, "m_bDisabled") != 0) return TRIG_KIND_NONE;
		if (!ignoreCooldown && (g_bFinaleActive || L4D_IsFinaleEscapeInProgress() || view_as<int>(L4D2_GetCurrentFinaleStage()) != FINALE_NONE)) return TRIG_KIND_NONE;
		kind = TRIG_KIND_FINALE;
	}
	else return TRIG_KIND_NONE;

	Trigger_GetEntityCenter(ent, entPos);
	if (L4D_IsPositionInFirstCheckpoint(entPos) || L4D_IsPositionInLastCheckpoint(entPos)) return TRIG_KIND_NONE;

	return kind;
}

void Trigger_AssignBot(int bot, int ent, int kind, const float pos[3])
{
	float now = GetGameTime();
	g_bTriggerActive[bot]      = true;
	g_bTriggerPressingUse[bot] = false;
	g_iTrigTargetRef[bot]      = EntIndexToEntRef(ent);
	g_iTrigTargetKind[bot]     = kind;
	g_fTrigTargetPos[bot]      = pos;
	g_fTrigStart[bot]          = now;
	g_fTrigPressStart[bot]     = 0.0;
	g_fTrigPressUntil[bot]     = 0.0;
	g_iTrigTimedSec[bot]       = 0;
	g_fTrigLastMove[bot]       = now;
	g_bTrigTimedEngaged[bot]   = false;

	// If button center is embedded inside a wall/console, project nav goal onto closest valid walkable NavArea
	float navGoal[3];
	navGoal = pos;
	Address area = L4D_GetNearestNavArea(pos, 110.0, false, false, false, TEAM_SURVIVOR);
	if (area != Address_Null && !L4D_NavArea_IsBlocked(area, TEAM_SURVIVOR, false))
	{
		L4D_GetNavAreaCenter(area, navGoal);
	}
	L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, navGoal);
}

Action Trigger_Timer_Scan(Handle timer)
{
	if (!g_bTrigEnable || !L4D_HasAnySurvivorLeftSafeArea()) return Plugin_Continue;

	bool hasHumans = BotAI_HasAliveHuman();
	if (hasHumans && !g_bTrigWithHumans) return Plugin_Continue;
	if (Trigger_IsAnySurvivorPinned()) return Plugin_Continue;

	// Collect safe eligible bots ONCE before scanning entities & running Nav queries!
	int eligBots[MAXPLAYERS + 1], eligCount = 0;
	float eligPos[MAXPLAYERS + 1][3];
	for (int bot = 1; bot <= MaxClients; bot++)
	{
		if (g_bTriggerActive[bot] || !Trigger_IsEligibleBot(bot)) continue;
		GetClientAbsOrigin(bot, eligPos[eligCount]);
		if (Trigger_IsCombatUnsafe(bot, eligPos[eligCount], false)) continue;
		eligBots[eligCount++] = bot;
	}
	if (eligCount == 0) return Plugin_Continue;

	bool allowFinale = (!hasHumans || g_bTrigFinaleHumans);
	int candEnts[32], candKinds[32];
	float candPos[32][3];
	int candCount = 0;

	static const char sClasses[3][32] = { "func_button", "func_button_timed", "trigger_finale" };
	for (int k = 0; k < 3 && candCount < 32; k++)
	{
		int ent = -1;
		while ((ent = FindEntityByClassname(ent, sClasses[k])) != -1 && candCount < 32)
		{
			float pos[3];
			int kind = Trigger_Classify(ent, allowFinale, false, pos);
			if (kind == TRIG_KIND_NONE || Trigger_IsClaimed(EntIndexToEntRef(ent))) continue;

			candEnts[candCount]  = ent;
			candKinds[candCount] = kind;
			candPos[candCount]   = pos;
			candCount++;
		}
	}

	if (candCount == 0) return Plugin_Continue;

	float botEye[3];
	bool assigned[MAXPLAYERS + 1];
	for (int c = 0; c < candCount; c++)
	{
		int ent = candEnts[c];
		int entRef = EntIndexToEntRef(ent);

		int bestBot = -1;
		float bestDist = g_fTrigRange;

		for (int bi = 0; bi < eligCount; bi++)
		{
			int bot = eligBots[bi];
			if (assigned[bot] || Trigger_IsBL(bot, entRef)) continue;
			if (FloatAbs(candPos[c][2] - eligPos[bi][2]) > 120.0) continue;

			float d = GetVectorDistance(eligPos[bi], candPos[c]);
			if (d > bestDist) continue;

			GetClientEyePosition(bot, botEye);
			if (!BotAI_HasWorldLOS(bot, botEye, candPos[c])) continue;

			float travel = L4D2_NavAreaTravelDistance(eligPos[bi], candPos[c], false);
			if (travel < 0.0 || travel > (g_fTrigRange * 1.5)) continue;

			bestDist = d;
			bestBot = bot;
		}

		if (bestBot != -1)
		{
			assigned[bestBot] = true;
			Trigger_AssignBot(bestBot, ent, candKinds[c], candPos[c]);
		}
	}

	return Plugin_Continue;
}

Action Trigger_Timer_Monitor(Handle timer)
{
	if (!g_bTrigEnable)
	{
		return Plugin_Continue;
	}

	float now = GetGameTime();
	bool anyPinned = Trigger_IsAnySurvivorPinned();
	float botPos[3];

	for (int bot = 1; bot <= MaxClients; bot++)
	{
		if (!g_bTriggerActive[bot]) continue;

		if (anyPinned || !Trigger_IsEligibleBot(bot))
		{
			Trigger_ClearBot(bot, true);
			continue;
		}

		int ent = EntRefToEntIndex(g_iTrigTargetRef[bot]);
		if (ent == INVALID_ENT_REFERENCE || !IsValidEntity(ent))
		{
			Trigger_ClearBot(bot, true);
			continue;
		}

		GetClientAbsOrigin(bot, botPos);
		if (Trigger_IsCombatUnsafe(bot, botPos, false))
		{
			Trigger_ClearBot(bot, true);
			continue;
		}

		float distXY = BotAI_GetDistXY(botPos, g_fTrigTargetPos[bot]);
		float dz     = FloatAbs(g_fTrigTargetPos[bot][2] - botPos[2]);

		if (g_bTriggerPressingUse[bot])
		{
			// Never trigger from afar if bot was knocked/shoved away mid-press!
			if (distXY > 115.0 || dz > 110.0)
			{
				Trigger_ClearBot(bot, true);
				continue;
			}

			int kind = g_iTrigTargetKind[bot];
			if (kind == TRIG_KIND_TIMED)
			{
				int useAct = GetEntProp(bot, Prop_Send, "m_iCurrentUseAction");
				if (useAct != 0)
				{
					g_bTrigTimedEngaged[bot] = true;
				}
				else if (g_bTrigTimedEngaged[bot])
				{
					// Only count as completed if hold lasted near the button's full duration (prevents shove/bump false completion!)
					float minDone = float(g_iTrigTimedSec[bot]) * 0.72;
					if (minDone < 1.2) minDone = 1.2;
					if ((now - g_fTrigPressStart[bot]) >= minDone)
					{
						Trigger_Finish(bot, ent, kind, true);
					}
					else
					{
						Trigger_ClearBot(bot, true);
					}
					continue;
				}
				else if ((now - g_fTrigPressStart[bot]) >= 1.5)
				{
					Trigger_AddBL(bot, g_iTrigTargetRef[bot], 15.0);
					Trigger_ClearBot(bot, true);
					continue;
				}
			}
			else if (kind == TRIG_KIND_BUTTON)
			{
				bool alreadyTriggered = ((HasEntProp(ent, Prop_Data, "m_bLocked") && GetEntProp(ent, Prop_Data, "m_bLocked") != 0)
					|| (HasEntProp(ent, Prop_Data, "m_toggle_state") && GetEntProp(ent, Prop_Data, "m_toggle_state") != 1));
				if (alreadyTriggered)
				{
					Trigger_Finish(bot, ent, kind, true);
					continue;
				}
			}
			else if (kind == TRIG_KIND_FINALE)
			{
				bool alreadyTriggered = ((HasEntProp(ent, Prop_Data, "m_bDisabled") && GetEntProp(ent, Prop_Data, "m_bDisabled") != 0)
					|| g_bFinaleActive
					|| L4D_IsFinaleEscapeInProgress()
					|| view_as<int>(L4D2_GetCurrentFinaleStage()) != FINALE_NONE);
				if (alreadyTriggered)
				{
					Trigger_Finish(bot, ent, kind, true);
					continue;
				}
			}

			if (now >= g_fTrigPressUntil[bot])
			{
				if (kind == TRIG_KIND_TIMED)
				{
					// Timed button hit max wait without completing -> abort cleanly without false announce!
					Trigger_AddBL(bot, g_iTrigTargetRef[bot], 15.0);
					Trigger_ClearBot(bot, true);
				}
				else
				{
					Trigger_Finish(bot, ent, kind, false);
				}
			}
			continue;
		}

		if ((now - g_fTrigStart[bot]) >= 7.0)
		{
			Trigger_AddBL(bot, g_iTrigTargetRef[bot], 25.0);
			Trigger_ClearBot(bot, true);
			continue;
		}

		if (distXY <= 90.0 && dz <= 90.0)
		{
			Trigger_StartPress(bot, ent, g_iTrigTargetKind[bot]);
		}
		else if ((now - g_fTrigLastMove[bot]) >= 1.0)
		{
			g_fTrigLastMove[bot] = now;
			float navGoal[3];
			navGoal = g_fTrigTargetPos[bot];
			Address area = L4D_GetNearestNavArea(g_fTrigTargetPos[bot], 110.0, false, false, false, TEAM_SURVIVOR);
			if (area != Address_Null && !L4D_NavArea_IsBlocked(area, TEAM_SURVIVOR, false))
			{
				L4D_GetNavAreaCenter(area, navGoal);
			}
			L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, navGoal);
		}
	}

	return Plugin_Continue;
}

void Trigger_StartPress(int bot, int ent, int kind)
{
	float now = GetGameTime();
	g_bTriggerPressingUse[bot] = true;
	g_fTrigPressStart[bot]     = now;
	g_bTrigTimedEngaged[bot]   = false;
	g_iTrigTimedSec[bot]       = 0;

	if (kind == TRIG_KIND_TIMED)
	{
		int useTime = 3;
		if (HasEntProp(ent, Prop_Data, "m_nUseTime"))
		{
			int v = GetEntProp(ent, Prop_Data, "m_nUseTime");
			if (v > 0 && v <= 60) useTime = v;
		}
		g_iTrigTimedSec[bot]   = useTime;
		g_fTrigPressUntil[bot] = now + float(useTime) + 1.0;
	}
	else
	{
		g_fTrigPressUntil[bot] = now + 0.35;
	}
}

void Trigger_Finish(int bot, int ent, int kind, bool alreadyFiredByUse)
{
	bool firedOk = false;
	if (IsValidEntity(ent) && IsClientInGame(bot))
	{
		if (alreadyFiredByUse)
		{
			firedOk = true;
		}
		else
		{
			float botPos[3];
			GetClientAbsOrigin(bot, botPos);
			if (BotAI_GetDistXY(botPos, g_fTrigTargetPos[bot]) <= 115.0 && FloatAbs(botPos[2] - g_fTrigTargetPos[bot][2]) <= 110.0)
			{
				if (kind == TRIG_KIND_BUTTON)
				{
					if ((!HasEntProp(ent, Prop_Data, "m_bLocked") || GetEntProp(ent, Prop_Data, "m_bLocked") == 0)
						&& (!HasEntProp(ent, Prop_Data, "m_toggle_state") || GetEntProp(ent, Prop_Data, "m_toggle_state") == 1))
					{
						AcceptEntityInput(ent, "Press", bot, bot);
						firedOk = true;
					}
				}
				else if (kind == TRIG_KIND_FINALE)
				{
					if (!HasEntProp(ent, Prop_Data, "m_bDisabled") || GetEntProp(ent, Prop_Data, "m_bDisabled") == 0)
					{
						AcceptEntityInput(ent, "Use", bot, bot);
						firedOk = true;
					}
				}
			}
		}

		if (firedOk)
		{
			float cd = (kind == TRIG_KIND_FINALE) ? 45.0 : g_fTrigCooldown;
			Trigger_SetEntCooldown(ent, cd);
		}
	}

	if (firedOk)
	{
		if (g_bTrigAnnounce && IsClientInGame(bot))
		{
			PrintToChatAll("\x04[自动机关] \x03%N \x01已触发前方机关。", bot);
		}

		if (g_bTrigAutoMark && g_bItemHintMarkSpotOk && IsClientInGame(bot))
		{
			L4D2_ItemHint_MarkSpot(bot, g_fTrigTargetPos[bot]);
		}

		// Activate post-trigger rear-guard watch & horde awareness after genuine trigger!
		float now = GetGameTime();
		if (now + 35.0 > g_fPostTriggerAlertUntil) g_fPostTriggerAlertUntil = now + 35.0;
		Horde_NotifyHorde(20.0);
	}

	Trigger_ClearBot(bot, true);
}

bool Trigger_OnPlayerRunCmd(int client, int &buttons, float vel[3], float angles[3])
{
	if (!g_bTriggerPressingUse[client]) return false;

	if (!Trigger_IsEligibleBot(client))
	{
		Trigger_ClearBot(client, false);
		return false;
	}

	float eyePos[3], lookAng[3];
	GetClientEyePosition(client, eyePos);
	BotAI_GetAimAngles(eyePos, g_fTrigTargetPos[client], lookAng);

	float yawDiff   = FloatAbs(BotAI_NormalizeAngle(lookAng[1] - angles[1]));
	float pitchDiff = FloatAbs(BotAI_NormalizeAngle(lookAng[0] - angles[0]));
	angles[0] = lookAng[0];
	angles[1] = lookAng[1];
	angles[2] = 0.0;
	if (yawDiff > 1.5 || pitchDiff > 1.5)
	{
		TeleportEntity(client, NULL_VECTOR, lookAng, NULL_VECTOR);
	}
	vel[0] = 0.0;
	vel[1] = 0.0;
	buttons &= ~(IN_ATTACK | IN_ATTACK2 | IN_JUMP | IN_RELOAD | IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT);
	buttons |= IN_USE;
	return true;
}

Action Trigger_Cmd_Order(int client, int args)
{
	if (client <= 0 || !IsClientInGame(client) || GetClientTeam(client) != TEAM_SURVIVOR || !IsPlayerAlive(client)) return Plugin_Handled;

	if (!g_bTrigEnable)
	{
		PrintToChat(client, "\x04[自动机关] \x01当前已关闭自动机关功能 (l4d2_bot_ai_trigger_enable = 0)。");
		return Plugin_Handled;
	}
	if (!L4D_HasAnySurvivorLeftSafeArea())
	{
		PrintToChat(client, "\x04[自动机关] \x01请先离开起始安全室后再指派触发机关。");
		return Plugin_Handled;
	}

	float now = GetGameTime();
	if (now < g_fTrigCmdCD[client]) return Plugin_Handled;
	g_fTrigCmdCD[client] = now + 2.0;

	float eyePos[3], eyeAng[3], aimPos[3], playerPos[3];
	GetClientEyePosition(client, eyePos);
	GetClientEyeAngles(client, eyeAng);
	GetClientAbsOrigin(client, playerPos);

	TR_TraceRayFilter(eyePos, eyeAng, MASK_ALL, RayType_Infinite, BotAI_TraceFilter_NoSelf, client);
	bool hasAim = TR_DidHit();
	if (hasAim) TR_GetEndPosition(aimPos);

	int aimEnt = -1, aimKind = TRIG_KIND_NONE;
	float aimBestPos[3], aimBestDist = 350.0;

	int nearEnt = -1, nearKind = TRIG_KIND_NONE;
	float nearBestPos[3], nearBestDist = 450.0;

	static const char sClasses[3][32] = { "func_button", "func_button_timed", "trigger_finale" };
	for (int k = 0; k < 3; k++)
	{
		int ent = -1;
		while ((ent = FindEntityByClassname(ent, sClasses[k])) != -1)
		{
			float pos[3];
			int kind = Trigger_Classify(ent, true, true, pos);
			if (kind == TRIG_KIND_NONE || Trigger_IsClaimed(EntIndexToEntRef(ent))) continue;

			if (hasAim)
			{
				float dAim = GetVectorDistance(aimPos, pos);
				if (dAim < aimBestDist)
				{
					aimBestDist = dAim;
					aimEnt      = ent;
					aimKind     = kind;
					aimBestPos  = pos;
				}
			}

			float dPlayer = GetVectorDistance(playerPos, pos);
			if (dPlayer < nearBestDist)
			{
				nearBestDist = dPlayer;
				nearEnt      = ent;
				nearKind     = kind;
				nearBestPos  = pos;
			}
		}
	}

	int bestEnt  = (aimEnt != -1) ? aimEnt : nearEnt;
	int bestKind = (aimEnt != -1) ? aimKind : nearKind;
	float bestPos[3];
	if (aimEnt != -1) bestPos = aimBestPos;
	else bestPos = nearBestPos;

	if (bestEnt == -1)
	{
		PrintToChat(client, "\x04[自动机关] \x01准星及附近未找到可用的机关或电台。");
		return Plugin_Handled;
	}

	int bestBot = -1;
	float bestBotDist = 1500.0, bPos[3];
	for (int bot = 1; bot <= MaxClients; bot++)
	{
		if (g_bTriggerActive[bot] || !Trigger_IsEligibleBot(bot)) continue;
		GetClientAbsOrigin(bot, bPos);
		if (Trigger_IsCombatUnsafe(bot, bPos)) continue;
		float d = GetVectorDistance(bPos, bestPos);
		if (d < bestBotDist)
		{
			bestBotDist = d;
			bestBot = bot;
		}
	}

	if (bestBot == -1)
	{
		PrintToChat(client, "\x04[自动机关] \x01当前没有空闲且安全的电脑可以执行触发。");
		return Plugin_Handled;
	}

	Trigger_AssignBot(bestBot, bestEnt, bestKind, bestPos);
	PrintToChat(client, "\x04[自动机关] \x01已指派 \x03%N \x01走过去触发机关。", bestBot);
	return Plugin_Handled;
}
