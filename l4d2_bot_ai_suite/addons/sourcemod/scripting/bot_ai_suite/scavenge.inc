// ====================================================================================================
// Module 4: Walk-To-Pickup Visible Supplies, T3 Weapons (M60/GL/Chainsaw), Ammo Piles & Laser Sights
// ====================================================================================================

#define ITEM_KIND_NONE         0
#define ITEM_KIND_SLOT2        1
#define ITEM_KIND_SLOT3        2
#define ITEM_KIND_SLOT4        3
#define ITEM_KIND_LASER        4
#define ITEM_KIND_UPG_AMMO     5
#define ITEM_KIND_SLOT0        6
#define ITEM_KIND_T3_PRIMARY   7
#define ITEM_KIND_T3_SECONDARY 8
#define ITEM_KIND_AMMO_PILE    9
#define SCAV_MAX_BL            12
#define SCAV_MAX_CANDS         128
#define SCAV_MAX_T3_SEEN       32
#define SCAV_MAX_IGNORE        32

ConVar g_hScavEnable;
ConVar g_hScavRange;
ConVar g_hScavLeash;
ConVar g_hScavPickupDist;
ConVar g_hScavThrowables;
ConVar g_hScavMeds;
ConVar g_hScavPills;
ConVar g_hScavLaser;
ConVar g_hScavUpgAmmo;
ConVar g_hScavT3;
ConVar g_hScavT3YieldDist;
ConVar g_hScavT3YieldTime;
ConVar g_hScavAmmoPile;
ConVar g_hScavThreatRange;
ConVar g_hScavDropGrace;

bool  g_bScavEnable = true;
float g_fScavRange = 600.0;
float g_fScavLeash = 700.0;
float g_fScavPickupDist = 96.0;
bool  g_bScavThrowables = true;
bool  g_bScavMeds = true;
bool  g_bScavPills = true;
bool  g_bScavLaser = true;
bool  g_bScavUpgAmmo = true;
bool  g_bScavT3 = true;
float g_fScavT3YieldDist = 220.0;
float g_fScavT3YieldTime = 4.0;
bool  g_bScavAmmoPile = true;
float g_fScavThreatSqr = 250000.0;
float g_fScavDropGrace = 6.0;

int    g_iScavTargetRef[MAXPLAYERS + 1];
int    g_iScavTargetKind[MAXPLAYERS + 1];
float  g_fScavTargetPos[MAXPLAYERS + 1][3];
float  g_fScavMovePos[MAXPLAYERS + 1][3];
float  g_fScavStart[MAXPLAYERS + 1];
float  g_fScavLastMove[MAXPLAYERS + 1];
float  g_fScavNextScan[MAXPLAYERS + 1];

int    g_iScavBLRef[MAXPLAYERS + 1][SCAV_MAX_BL];
float  g_fScavBLUntil[MAXPLAYERS + 1][SCAV_MAX_BL];
int    g_iScavBLCursor[MAXPLAYERS + 1];

// Ring-buffer tracking first time each T3 weapon was spotted (ensures polite human-priority yield!)
int    g_iScavT3SeenRef[SCAV_MAX_T3_SEEN];
float  g_fScavT3SeenTime[SCAV_MAX_T3_SEEN];
int    g_iScavT3SeenCursor = 0;

int    g_iScavIgnRef[SCAV_MAX_IGNORE];
float  g_fScavIgnUntil[SCAV_MAX_IGNORE];
int    g_iScavIgnCursor = 0;

Handle g_hScavScanTimer = null;
Handle g_hScavMoveTimer = null;

void Scavenge_Init()
{
	g_hScavEnable      = CreateConVar("l4d2_bot_ai_scavenge_enable", "1", "[走路捡物资] 0=关闭, 1=开启电脑主动走到可见物资旁伸手拾取", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hScavRange       = CreateConVar("l4d2_bot_ai_scavenge_range", "600.0", "[走路捡物资] 发现可见物资的最大距离", FCVAR_NOTIFY, true, 150.0, true, 1200.0);
	g_hScavLeash       = CreateConVar("l4d2_bot_ai_scavenge_leash", "700.0", "[走路捡物资] 走去捡物资时允许偏离人类的最大距离", FCVAR_NOTIFY, true, 250.0, true, 1500.0);
	g_hScavPickupDist  = CreateConVar("l4d2_bot_ai_scavenge_pickup_dist", "96.0", "[走路捡物资] 走到物品水平距离多少以内才拾取(96=接近真人按键距离，适配桌台/挂墙包，无隔空吸物)", FCVAR_NOTIFY, true, 40.0, true, 130.0);
	g_hScavThrowables  = CreateConVar("l4d2_bot_ai_scavenge_throwables", "1", "[走路捡物资] 0=不捡, 1=主动走去捡投掷物(火瓶/土雷/胆汁)", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hScavMeds        = CreateConVar("l4d2_bot_ai_scavenge_meds", "1", "[走路捡物资] 0=不捡, 1=主动走去捡医疗包/电击器/升级包", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hScavPills       = CreateConVar("l4d2_bot_ai_scavenge_pills", "1", "[走路捡物资] 0=不捡, 1=主动走去捡止痛药/肾上腺素", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hScavLaser       = CreateConVar("l4d2_bot_ai_scavenge_laser", "1", "[走路捡物资] 0=不装, 1=主武器无激光时主动走去装激光", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hScavUpgAmmo     = CreateConVar("l4d2_bot_ai_scavenge_upg_ammo", "1", "[走路捡物资] 0=不拿, 1=队友放下燃烧/高爆弹药包后主动走去领取特殊弹药", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hScavT3          = CreateConVar("l4d2_bot_ai_scavenge_t3", "1", "[走路捡物资] 0=不捡, 1=真人不要或离开后，AI主动走去拾取T3稀有武器(M60/榴弹发射器/电锯)", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hScavT3YieldDist = CreateConVar("l4d2_bot_ai_scavenge_t3_yield_dist", "220.0", "[走路捡物资] 礼让真人半径: 有无同类T3的真人在武器此距离内时AI绝不抢捡", FCVAR_NOTIFY, true, 0.0, true, 600.0);
	g_hScavT3YieldTime = CreateConVar("l4d2_bot_ai_scavenge_t3_yield_time", "4.0", "[走路捡物资] 礼让真人等待秒数: 有真人在附近480u内时AI发现T3后等待确认真人不拿再去捡", FCVAR_NOTIFY, true, 0.0, true, 20.0);
	g_hScavAmmoPile    = CreateConVar("l4d2_bot_ai_scavenge_ammo_pile", "1", "[走路捡物资] 0=关闭, 1=AI持有M60低弹/空弹(或关闭无限备弹时的主武器)路过子弹堆时主动走去补充弹药", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hScavThreatRange = CreateConVar("l4d2_bot_ai_scavenge_threat_range", "500.0", "[走路捡物资] 此距离内有可见特感/Tank/狂暴Witch时暂停捡物", FCVAR_NOTIFY, true, 0.0, true, 1500.0);
	g_hScavDropGrace   = CreateConVar("l4d2_bot_ai_scavenge_drop_grace", "6.0", "[走路捡物资] 玩家丢弃物品后多少秒内电脑不抢捡", FCVAR_NOTIFY, true, 1.0, true, 30.0);

	g_hScavEnable.AddChangeHook(Scavenge_OnCvarChanged);
	g_hScavRange.AddChangeHook(Scavenge_OnCvarChanged);
	g_hScavLeash.AddChangeHook(Scavenge_OnCvarChanged);
	g_hScavPickupDist.AddChangeHook(Scavenge_OnCvarChanged);
	g_hScavThrowables.AddChangeHook(Scavenge_OnCvarChanged);
	g_hScavMeds.AddChangeHook(Scavenge_OnCvarChanged);
	g_hScavPills.AddChangeHook(Scavenge_OnCvarChanged);
	g_hScavLaser.AddChangeHook(Scavenge_OnCvarChanged);
	g_hScavUpgAmmo.AddChangeHook(Scavenge_OnCvarChanged);
	g_hScavT3.AddChangeHook(Scavenge_OnCvarChanged);
	g_hScavT3YieldDist.AddChangeHook(Scavenge_OnCvarChanged);
	g_hScavT3YieldTime.AddChangeHook(Scavenge_OnCvarChanged);
	g_hScavAmmoPile.AddChangeHook(Scavenge_OnCvarChanged);
	g_hScavThreatRange.AddChangeHook(Scavenge_OnCvarChanged);
	g_hScavDropGrace.AddChangeHook(Scavenge_OnCvarChanged);
}

void Scavenge_OnCvarChanged(ConVar convar, const char[] oldValue, const char[] newValue)
{
	Scavenge_RefreshCvars();
	if (!g_bScavEnable)
	{
		Scavenge_ResetAll(true);
	}
}

void Scavenge_RefreshCvars()
{
	g_bScavEnable      = g_hScavEnable.BoolValue;
	g_fScavRange       = g_hScavRange.FloatValue;
	g_fScavLeash       = g_hScavLeash.FloatValue;
	g_fScavPickupDist  = g_hScavPickupDist.FloatValue;
	g_bScavThrowables  = g_hScavThrowables.BoolValue;
	g_bScavMeds        = g_hScavMeds.BoolValue;
	g_bScavPills       = g_hScavPills.BoolValue;
	g_bScavLaser       = g_hScavLaser.BoolValue;
	g_bScavUpgAmmo     = g_hScavUpgAmmo.BoolValue;
	g_bScavT3          = g_hScavT3.BoolValue;
	g_fScavT3YieldDist = g_hScavT3YieldDist.FloatValue;
	g_fScavT3YieldTime = g_hScavT3YieldTime.FloatValue;
	g_bScavAmmoPile    = g_hScavAmmoPile.BoolValue;
	g_fScavDropGrace   = g_hScavDropGrace.FloatValue;

	float tr = g_hScavThreatRange.FloatValue;
	g_fScavThreatSqr = (tr > 0.0) ? (tr * tr) : 0.0;
}

void Scavenge_StartTimers()
{
	delete g_hScavScanTimer;
	delete g_hScavMoveTimer;
	g_hScavScanTimer = CreateTimer(0.55, Scavenge_Timer_Scan, _, TIMER_REPEAT);
	g_hScavMoveTimer = CreateTimer(0.20, Scavenge_Timer_Monitor, _, TIMER_REPEAT);
}

void Scavenge_StopTimers()
{
	delete g_hScavScanTimer;
	delete g_hScavMoveTimer;
}

void Scavenge_OnMapStart()
{
	Scavenge_ResetAll(false);
	Scavenge_StartTimers();
}

void Scavenge_ResetAll(bool issueReset)
{
	for (int i = 1; i <= MaxClients; i++)
	{
		Scavenge_ClearBot(i, issueReset);
		Scavenge_ClearBL(i);
		g_fScavNextScan[i] = 0.0;
	}
	for (int k = 0; k < SCAV_MAX_T3_SEEN; k++)
	{
		g_iScavT3SeenRef[k]  = INVALID_ENT_REFERENCE;
		g_fScavT3SeenTime[k] = 0.0;
	}
	g_iScavT3SeenCursor = 0;
	for (int e = 0; e < SCAV_MAX_IGNORE; e++)
	{
		g_iScavIgnRef[e]   = INVALID_ENT_REFERENCE;
		g_fScavIgnUntil[e] = 0.0;
	}
	g_iScavIgnCursor = 0;
}

void Scavenge_ClearBot(int client, bool issueReset)
{
	if (client <= 0 || client > MaxClients) return;

	bool wasBusy = g_bScavengeActive[client];
	g_bScavengeActive[client] = false;
	g_iScavTargetRef[client]  = INVALID_ENT_REFERENCE;
	g_iScavTargetKind[client] = ITEM_KIND_NONE;
	g_fScavStart[client]      = 0.0;
	g_fScavLastMove[client]   = 0.0;

	if (issueReset && wasBusy && BotAI_IsAliveBot(client))
	{
		BotAI_SafeResetBotMove(client, MOD_SCAVENGE);
	}
}

void Scavenge_ClearBL(int client)
{
	if (client <= 0 || client > MaxClients) return;
	g_iScavBLCursor[client] = 0;
	for (int k = 0; k < SCAV_MAX_BL; k++)
	{
		g_iScavBLRef[client][k]   = INVALID_ENT_REFERENCE;
		g_fScavBLUntil[client][k] = 0.0;
	}
}

void Scavenge_AddBL(int client, int entRef, float duration)
{
	int idx = g_iScavBLCursor[client] % SCAV_MAX_BL;
	g_iScavBLRef[client][idx]   = entRef;
	g_fScavBLUntil[client][idx] = GetGameTime() + duration;
	g_iScavBLCursor[client]     = (idx + 1) % SCAV_MAX_BL;
}

bool Scavenge_IsBL(int client, int entRef)
{
	float now = GetGameTime();
	for (int k = 0; k < SCAV_MAX_BL; k++)
	{
		if (g_iScavBLRef[client][k] == entRef && g_fScavBLUntil[client][k] > now) return true;
	}
	return false;
}

int Scavenge_CountClaimedByOthers(int selfBot, int entRef)
{
	int count = 0;
	for (int i = 1; i <= MaxClients; i++)
	{
		if (i != selfBot && g_bScavengeActive[i] && g_iScavTargetRef[i] == entRef) count++;
	}
	return count;
}

bool Scavenge_IsEntIgnored(int entRef, float now)
{
	if (entRef == INVALID_ENT_REFERENCE) return false;
	for (int e = 0; e < SCAV_MAX_IGNORE; e++)
	{
		if (g_iScavIgnRef[e] == entRef && g_fScavIgnUntil[e] > now) return true;
	}
	return false;
}

void Scavenge_OnWeaponDropPost(int weapon)
{
	if (weapon > MaxClients && IsValidEntity(weapon))
	{
		int entRef = EntIndexToEntRef(weapon);
		if (entRef == INVALID_ENT_REFERENCE) return;
		float until = GetGameTime() + g_fScavDropGrace;
		for (int e = 0; e < SCAV_MAX_IGNORE; e++)
		{
			if (g_iScavIgnRef[e] == entRef)
			{
				g_fScavIgnUntil[e] = until;
				return;
			}
		}
		int slot = g_iScavIgnCursor % SCAV_MAX_IGNORE;
		g_iScavIgnCursor      = (slot + 1) % SCAV_MAX_IGNORE;
		g_iScavIgnRef[slot]   = entRef;
		g_fScavIgnUntil[slot] = until;
	}
}

void Scavenge_OnTakeDamagePost(int victim, float damage)
{
	if (damage > 0.0 && victim > 0 && victim <= MaxClients && g_bScavengeActive[victim])
	{
		g_fScavNextScan[victim] = GetGameTime() + 2.5;
		Scavenge_ClearBot(victim, true);
	}
}

int Scavenge_GetRefHuman(int bot, const float botPos[3])
{
	int leader = g_iFormationLeader[bot];
	if (BotAI_IsAliveHuman(leader)) return leader;

	int closest = 0;
	float bestDist = 999999.0;
	float hPos[3];
	for (int i = 1; i <= MaxClients; i++)
	{
		if (BotAI_IsAliveHuman(i))
		{
			GetClientAbsOrigin(i, hPos);
			float d = GetVectorDistance(botPos, hPos);
			if (d < bestDist)
			{
				bestDist = d;
				closest = i;
			}
		}
	}
	return closest;
}

bool Scavenge_IsEligibleBot(int client)
{
	if (!BotAI_IsAliveBot(client)) return false;
	if (L4D_IsPlayerIncapacitated(client) || L4D_IsPlayerHangingFromLedge(client) || L4D_IsPlayerPinned(client)) return false;
	if (GetEntPropEnt(client, Prop_Send, "m_reviveTarget") > 0 || GetEntProp(client, Prop_Send, "m_iCurrentUseAction") != 0) return false;
	if (BotAI_IsHigherPriorityThanScavenge(client)) return false;
	return true;
}

// Wall-aware combat safety using optional pre-collected snapshots to avoid per-bot entity loops
bool Scavenge_IsCombatUnsafeEx(int bot, const float botPos[3], const float botEye[3],
	bool anyPinnedKnown, bool anyPinnedVal,
	bool witchesKnown, const int witchEnts[8], const float witchPos[8][3], int witchCount,
	bool commonsKnown, const int ciEnts[64], const float ciPos[64][3], int ciCount)
{
	if (anyPinnedKnown)
	{
		if (anyPinnedVal) return true;
	}
	else
	{
		for (int i = 1; i <= MaxClients; i++)
		{
			if (IsClientInGame(i) && GetClientTeam(i) == TEAM_SURVIVOR && IsPlayerAlive(i) && L4D_IsPlayerPinned(i)) return true;
		}
	}

	bool inSafe = (L4D_IsInFirstCheckpoint(bot) || L4D_IsInLastCheckpoint(bot));

	if (g_fScavThreatSqr > 0.0)
	{
		float infPos[3], infChest[3];
		for (int i = 1; i <= MaxClients; i++)
		{
			if (!IsClientInGame(i) || GetClientTeam(i) != TEAM_INFECTED || !IsPlayerAlive(i)) continue;
			if (GetEntProp(i, Prop_Send, "m_isGhost") != 0) continue;

			int zClass = GetEntProp(i, Prop_Send, "m_zombieClass");
			float limitSqr = (zClass == ZOMBIE_TANK) ? (g_fScavThreatSqr * 2.25) : g_fScavThreatSqr;
			GetClientAbsOrigin(i, infPos);
			float distSqr = GetVectorDistance(botPos, infPos, true);
			if (distSqr <= limitSqr)
			{
				infChest = infPos;
				infChest[2] += 44.0;
				if (BotAI_HasSightLOS(bot, botEye, infChest, i)) return true;
				if (!inSafe && distSqr <= 48400.0) return true; // <= 220u right around corner outside saferoom
			}
		}

		if (witchesKnown)
		{
			float wChest[3];
			for (int w = 0; w < witchCount; w++)
			{
				float distSqr = GetVectorDistance(botPos, witchPos[w], true);
				if (distSqr <= g_fScavThreatSqr)
				{
					wChest[0] = witchPos[w][0];
					wChest[1] = witchPos[w][1];
					wChest[2] = witchPos[w][2] + 42.0;
					if (BotAI_HasSightLOS(bot, botEye, wChest, witchEnts[w])) return true;
					if (!inSafe && distSqr <= 62500.0) return true;
				}
			}
		}
		else
		{
			int witch = -1;
			float wPos[3], wChest[3];
			while ((witch = FindEntityByClassname(witch, "witch")) != -1)
			{
				if (IsValidEntity(witch) && GetEntProp(witch, Prop_Data, "m_iHealth") > 0 && GetEntPropFloat(witch, Prop_Send, "m_rage") >= 0.99)
				{
					GetEntPropVector(witch, Prop_Send, "m_vecOrigin", wPos);
					float distSqr = GetVectorDistance(botPos, wPos, true);
					if (distSqr <= g_fScavThreatSqr)
					{
						wChest = wPos;
						wChest[2] += 42.0;
						if (BotAI_HasSightLOS(bot, botEye, wChest, witch)) return true;
						if (!inSafe && distSqr <= 62500.0) return true;
					}
				}
			}
		}
	}

	// Fast-path skip: if Combat_Timer_SelectTargets cached nearest common > 200u within last 0.25s, skip common scan!
	float now = GetGameTime();
	if ((now - g_fBotNearestCommonTime[bot]) <= 0.25 && g_fBotNearestCommonDistSqr[bot] > 40000.0)
	{
		return false;
	}

	if (commonsKnown)
	{
		float ciChest[3];
		for (int c = 0; c < ciCount; c++)
		{
			if (GetVectorDistance(botPos, ciPos[c], true) <= 40000.0)
			{
				ciChest[0] = ciPos[c][0];
				ciChest[1] = ciPos[c][1];
				ciChest[2] = ciPos[c][2] + 44.0;
				if (BotAI_HasSightLOS(bot, botEye, ciChest, ciEnts[c])) return true;
			}
		}
		return false;
	}

	// Only count living common infected that actually have unobstructed LOS (not banging outside closed saferoom doors!)
	int ci = -1;
	float ciP[3], ciC[3];
	while ((ci = FindEntityByClassname(ci, "infected")) != -1)
	{
		if (!IsValidEntity(ci)) continue;
		if (GetEntProp(ci, Prop_Data, "m_lifeState") != 0 || GetEntProp(ci, Prop_Data, "m_iHealth") <= 0) continue;

		GetEntPropVector(ci, Prop_Send, "m_vecOrigin", ciP);
		if (GetVectorDistance(botPos, ciP, true) <= 40000.0) // 200^2
		{
			ciC = ciP;
			ciC[2] += 44.0;
			if (BotAI_HasSightLOS(bot, botEye, ciC, ci)) return true;
		}
	}

	return false;
}

bool Scavenge_IsCombatUnsafe(int bot, const float botPos[3], const float botEye[3])
{
	int dW[8], dCi[64];
	float dWP[8][3], dCiP[64][3];
	return Scavenge_IsCombatUnsafeEx(bot, botPos, botEye, false, false, false, dW, dWP, 0, false, dCi, dCiP, 0);
}

// Multi-height sight check with slight pull-back toward bot: blocks on closed saferoom doors & solid walls,
// clears table edges, shelves, and wall-mounted medkit cabinets without false wall-clip!
bool Scavenge_CanSeeItem(int bot, const float botEye[3], int ent, const float itemPos[3])
{
	float pullX = 0.0, pullY = 0.0;
	float dx = botEye[0] - itemPos[0];
	float dy = botEye[1] - itemPos[1];
	float dXY = SquareRoot(dx * dx + dy * dy);
	if (dXY > 16.0)
	{
		pullX = (dx / dXY) * 10.0;
		pullY = (dy / dXY) * 10.0;
	}

	static const float zOffs[3] = { 6.0, 20.0, 36.0 };
	float probe[3];
	for (int i = 0; i < 3; i++)
	{
		probe[0] = itemPos[0] + pullX;
		probe[1] = itemPos[1] + pullY;
		probe[2] = itemPos[2] + zOffs[i];
		if (BotAI_HasSightLOS(bot, botEye, probe, ent))
		{
			return true;
		}
	}
	return false;
}

// Records first discovery time of a T3 weapon entity and returns how long it has been observed
float Scavenge_GetT3SeenAge(int entRef, float now)
{
	for (int k = 0; k < SCAV_MAX_T3_SEEN; k++)
	{
		if (g_iScavT3SeenRef[k] == entRef)
		{
			return (now - g_fScavT3SeenTime[k]);
		}
	}
	int slot = g_iScavT3SeenCursor % SCAV_MAX_T3_SEEN;
	g_iScavT3SeenCursor = (slot + 1) % SCAV_MAX_T3_SEEN;
	g_iScavT3SeenRef[slot]  = entRef;
	g_fScavT3SeenTime[slot] = now;
	return 0.0;
}

bool Scavenge_ClientHasLoadedT3InSlot(int client, int kind)
{
	if (kind == ITEM_KIND_T3_PRIMARY)
	{
		int primary = GetPlayerWeaponSlot(client, 0);
		if (primary <= MaxClients || !IsValidEntity(primary)) return false;
		char cls[40];
		GetEntityClassname(primary, cls, sizeof(cls));
		if (strcmp(cls, "weapon_rifle_m60") == 0)
		{
			int clip = HasEntProp(primary, Prop_Send, "m_iClip1") ? GetEntProp(primary, Prop_Send, "m_iClip1") : 0;
			return (clip > 0);
		}
		if (strcmp(cls, "weapon_grenade_launcher") == 0)
		{
			int clip = HasEntProp(primary, Prop_Send, "m_iClip1") ? GetEntProp(primary, Prop_Send, "m_iClip1") : 0;
			int reserve = L4D_GetReserveAmmo(client, primary);
			return (clip > 0 || reserve > 0);
		}
		return false;
	}
	if (kind == ITEM_KIND_T3_SECONDARY)
	{
		int sec = GetPlayerWeaponSlot(client, 1);
		if (sec <= MaxClients || !IsValidEntity(sec)) return false;
		char cls[40];
		GetEntityClassname(sec, cls, sizeof(cls));
		if (strcmp(cls, "weapon_chainsaw") == 0)
		{
			int clip = HasEntProp(sec, Prop_Send, "m_iClip1") ? GetEntProp(sec, Prop_Send, "m_iClip1") : 0;
			return (clip > 0);
		}
	}
	return false;
}

// Polite human-priority T3 yield: never snatch M60 / Grenade Launcher / Chainsaw from under a human player's nose!
// Yields if a human without that T3 slot is within yieldDist, walking toward it (<= 480u), or within 480u before yieldTime elapses.
bool Scavenge_IsT3YieldingToHuman(int ent, int kind, const float itemPos[3], float now)
{
	if (kind != ITEM_KIND_T3_PRIMARY && kind != ITEM_KIND_T3_SECONDARY) return false;

	int entRef = EntIndexToEntRef(ent);
	float hPos[3], hVel[3];
	bool anyHumanNearby = false;

	for (int h = 1; h <= MaxClients; h++)
	{
		if (!BotAI_IsAliveHuman(h)) continue;
		if (Scavenge_ClientHasLoadedT3InSlot(h, kind)) continue; // Human already holds a loaded T3 in this slot!

		GetClientAbsOrigin(h, hPos);
		if (FloatAbs(hPos[2] - itemPos[2]) > 140.0) continue;

		float dist = GetVectorDistance(hPos, itemPos);
		if (g_fScavT3YieldDist > 0.0 && dist <= g_fScavT3YieldDist)
		{
			return true; // Human is standing right next to this T3 weapon -> always let human pick first!
		}

		if (dist <= 480.0)
		{
			anyHumanNearby = true;

			// If human is actively walking toward this T3 weapon, always yield!
			GetEntPropVector(h, Prop_Data, "m_vecVelocity", hVel);
			float spdXY = SquareRoot(hVel[0] * hVel[0] + hVel[1] * hVel[1]);
			if (spdXY >= 45.0)
			{
				float toX = itemPos[0] - hPos[0];
				float toY = itemPos[1] - hPos[1];
				float toLen = SquareRoot(toX * toX + toY * toY);
				if (toLen > 1.0)
				{
					float dot = (hVel[0] / spdXY) * (toX / toLen) + (hVel[1] / spdXY) * (toY / toLen);
					if (dot > 0.35) return true;
				}
			}
		}
	}

	if (anyHumanNearby && g_fScavT3YieldTime > 0.0)
	{
		float seenAge = Scavenge_GetT3SeenAge(entRef, now);
		if (seenAge < g_fScavT3YieldTime) return true;
	}

	return false;
}

bool Scavenge_IsEntityGrenadeLauncher(int ent)
{
	if (ent <= MaxClients || !IsValidEntity(ent)) return false;
	char cls[48];
	GetEntityClassname(ent, cls, sizeof(cls));
	if (strcmp(cls, "weapon_grenade_launcher_spawn") == 0 || strcmp(cls, "weapon_grenade_launcher") == 0) return true;
	if (strcmp(cls, "weapon_spawn") == 0 && HasEntProp(ent, Prop_Send, "m_weaponID"))
	{
		return (view_as<L4D2WeaponId>(GetEntProp(ent, Prop_Send, "m_weaponID")) == L4D2WeaponId_GrenadeLauncher);
	}
	return false;
}

// Limits squad bots to at most 1 Grenade Launcher so bots keep balanced hitscan/close-quarters firepower
bool Scavenge_SquadAlreadyHasBotGL(int selfBot)
{
	char cls[40];
	for (int b = 1; b <= MaxClients; b++)
	{
		if (b == selfBot || !BotAI_IsAliveBot(b)) continue;
		int primary = GetPlayerWeaponSlot(b, 0);
		if (primary > MaxClients && IsValidEntity(primary))
		{
			GetEntityClassname(primary, cls, sizeof(cls));
			if (strcmp(cls, "weapon_grenade_launcher") == 0) return true;
		}
		if (g_bScavengeActive[b] && g_iScavTargetKind[b] == ITEM_KIND_T3_PRIMARY)
		{
			int tEnt = EntRefToEntIndex(g_iScavTargetRef[b]);
			if (tEnt > MaxClients && Scavenge_IsEntityGrenadeLauncher(tEnt)) return true;
		}
	}
	return false;
}

bool Scavenge_BotNeedsAmmoPile(int bot, int &outBonusPrio)
{
	outBonusPrio = 0;
	if (!g_bScavAmmoPile) return false;

	int primary = GetPlayerWeaponSlot(bot, 0);
	if (primary <= MaxClients || !IsValidEntity(primary)) return false;

	char pCls[40];
	GetEntityClassname(primary, pCls, sizeof(pCls));

	if (strcmp(pCls, "weapon_rifle_m60") == 0)
	{
		int clip = HasEntProp(primary, Prop_Send, "m_iClip1") ? GetEntProp(primary, Prop_Send, "m_iClip1") : 0;
		if (clip <= 0)
		{
			outBonusPrio = 22; // Empty M60 -> high priority refill back to 150!
			return true;
		}
		bool inSafe = ((!L4D_HasAnySurvivorLeftSafeArea() && L4D_IsInFirstCheckpoint(bot)) || L4D_IsInLastCheckpoint(bot));
		if (clip <= 95 || (inSafe && clip < 140))
		{
			outBonusPrio = (clip <= 45) ? 10 : 0;
			return true;
		}
		return false;
	}

	// Non-M60 primaries only need ammo piles when unlimited bot ammo is disabled (vanilla ammo piles cannot refill Grenade Launchers)
	if (strcmp(pCls, "weapon_grenade_launcher") == 0) return false;
	if (Combat_IsUnlimitedAmmoEnabled()) return false;

	int reserve = L4D_GetReserveAmmo(bot, primary);
	int lowThresh = 60;
	if (StrContains(pCls, "shotgun", false) != -1) lowThresh = 32;
	else if (strcmp(pCls, "weapon_hunting_rifle") == 0 || strncmp(pCls, "weapon_sniper", 13) == 0) lowThresh = 60;
	else if (strncmp(pCls, "weapon_smg", 10) == 0) lowThresh = 220;
	else if (strncmp(pCls, "weapon_rifle", 12) == 0) lowThresh = 140;

	if (reserve <= lowThresh)
	{
		outBonusPrio = (reserve <= 0) ? 18 : 0;
		return true;
	}
	return false;
}

bool Scavenge_BotNeedsKind(int bot, int kind, int ent = -1)
{
	switch (kind)
	{
		case ITEM_KIND_SLOT2: return g_bScavThrowables && (GetPlayerWeaponSlot(bot, 2) == -1);
		case ITEM_KIND_SLOT3: return g_bScavMeds && (GetPlayerWeaponSlot(bot, 3) == -1);
		case ITEM_KIND_SLOT4: return g_bScavPills && (GetPlayerWeaponSlot(bot, 4) == -1);
		case ITEM_KIND_SLOT0: return (GetPlayerWeaponSlot(bot, 0) == -1);
		case ITEM_KIND_T3_PRIMARY:
		{
			if (!g_bScavT3) return false;
			if (Scavenge_ClientHasLoadedT3InSlot(bot, ITEM_KIND_T3_PRIMARY)) return false;
			if (ent > MaxClients && Scavenge_IsEntityGrenadeLauncher(ent) && Scavenge_SquadAlreadyHasBotGL(bot)) return false;
			return true;
		}
		case ITEM_KIND_T3_SECONDARY:
		{
			if (!g_bScavT3) return false;
			return !Scavenge_ClientHasLoadedT3InSlot(bot, ITEM_KIND_T3_SECONDARY);
		}
		case ITEM_KIND_AMMO_PILE:
		{
			int dummyBonus = 0;
			return Scavenge_BotNeedsAmmoPile(bot, dummyBonus);
		}
		case ITEM_KIND_LASER:
		{
			if (!g_bScavLaser) return false;
			int primary = GetPlayerWeaponSlot(bot, 0);
			if (primary == -1 || !IsValidEntity(primary)) return false;
			return ((GetEntProp(primary, Prop_Send, "m_upgradeBitVec") & L4D2_WEPUPGFLAG_LASER) == 0);
		}
		case ITEM_KIND_UPG_AMMO:
		{
			if (!g_bScavUpgAmmo) return false;
			int primary = GetPlayerWeaponSlot(bot, 0);
			if (primary == -1 || !IsValidEntity(primary)) return false;

			char pCls[40];
			GetEntityClassname(primary, pCls, sizeof(pCls));
			if (strcmp(pCls, "weapon_rifle_m60") == 0 || strcmp(pCls, "weapon_grenade_launcher") == 0) return false;

			int flags = GetEntProp(primary, Prop_Send, "m_upgradeBitVec");
			if ((flags & (L4D2_WEPUPGFLAG_INCENDIARY | L4D2_WEPUPGFLAG_EXPLOSIVE)) != 0) return false;

			if (bot <= 32 && ent > MaxClients && IsValidEntity(ent) && HasEntProp(ent, Prop_Send, "m_iUsedBySurvivorsMask"))
			{
				int mask = GetEntProp(ent, Prop_Send, "m_iUsedBySurvivorsMask");
				if ((mask & (1 << (bot - 1))) != 0) return false;
			}
			return true;
		}
	}
	return false;
}

int Scavenge_ClassifyWeaponID(int wpnId, int &priority, char weaponGive[48])
{
	switch (view_as<L4D2WeaponId>(wpnId))
	{
		case L4D2WeaponId_FirstAidKit:     { strcopy(weaponGive, sizeof(weaponGive), "weapon_first_aid_kit");          priority = 40; return ITEM_KIND_SLOT3; }
		case L4D2WeaponId_Defibrillator:   { strcopy(weaponGive, sizeof(weaponGive), "weapon_defibrillator");          priority = 36; return ITEM_KIND_SLOT3; }
		case L4D2WeaponId_RifleM60:        { strcopy(weaponGive, sizeof(weaponGive), "weapon_rifle_m60");              priority = 34; return ITEM_KIND_T3_PRIMARY; }
		case L4D2WeaponId_PainPills:       { strcopy(weaponGive, sizeof(weaponGive), "weapon_pain_pills");             priority = 32; return ITEM_KIND_SLOT4; }
		case L4D2WeaponId_Adrenaline:      { strcopy(weaponGive, sizeof(weaponGive), "weapon_adrenaline");             priority = 30; return ITEM_KIND_SLOT4; }
		case L4D2WeaponId_Molotov:         { strcopy(weaponGive, sizeof(weaponGive), "weapon_molotov");                priority = 28; return ITEM_KIND_SLOT2; }
		case L4D2WeaponId_PipeBomb:        { strcopy(weaponGive, sizeof(weaponGive), "weapon_pipe_bomb");              priority = 27; return ITEM_KIND_SLOT2; }
		case L4D2WeaponId_Vomitjar:        { strcopy(weaponGive, sizeof(weaponGive), "weapon_vomitjar");               priority = 26; return ITEM_KIND_SLOT2; }
		case L4D2WeaponId_GrenadeLauncher: { strcopy(weaponGive, sizeof(weaponGive), "weapon_grenade_launcher");       priority = 25; return ITEM_KIND_T3_PRIMARY; }
		case L4D2WeaponId_IncendiaryAmmo:  { strcopy(weaponGive, sizeof(weaponGive), "weapon_upgradepack_incendiary"); priority = 24; return ITEM_KIND_SLOT3; }
		case L4D2WeaponId_Chainsaw:        { strcopy(weaponGive, sizeof(weaponGive), "weapon_chainsaw");               priority = 24; return ITEM_KIND_T3_SECONDARY; }
		case L4D2WeaponId_FragAmmo:        { strcopy(weaponGive, sizeof(weaponGive), "weapon_upgradepack_explosive");  priority = 22; return ITEM_KIND_SLOT3; }
		// Fallback primary guns ONLY when bot has NO primary at all (slot0 == -1)
		case L4D2WeaponId_RifleAK47:       { strcopy(weaponGive, sizeof(weaponGive), "weapon_rifle_ak47");             priority = 12; return ITEM_KIND_SLOT0; }
		case L4D2WeaponId_Rifle:           { strcopy(weaponGive, sizeof(weaponGive), "weapon_rifle");                  priority = 12; return ITEM_KIND_SLOT0; }
		case L4D2WeaponId_RifleDesert:     { strcopy(weaponGive, sizeof(weaponGive), "weapon_rifle_desert");           priority = 12; return ITEM_KIND_SLOT0; }
		case L4D2WeaponId_RifleSG552:      { strcopy(weaponGive, sizeof(weaponGive), "weapon_rifle_sg552");            priority = 12; return ITEM_KIND_SLOT0; }
		case L4D2WeaponId_Autoshotgun:     { strcopy(weaponGive, sizeof(weaponGive), "weapon_autoshotgun");            priority = 12; return ITEM_KIND_SLOT0; }
		case L4D2WeaponId_ShotgunSpas:     { strcopy(weaponGive, sizeof(weaponGive), "weapon_shotgun_spas");           priority = 12; return ITEM_KIND_SLOT0; }
		case L4D2WeaponId_SniperMilitary:  { strcopy(weaponGive, sizeof(weaponGive), "weapon_sniper_military");        priority = 12; return ITEM_KIND_SLOT0; }
		case L4D2WeaponId_HuntingRifle:    { strcopy(weaponGive, sizeof(weaponGive), "weapon_hunting_rifle");          priority = 11; return ITEM_KIND_SLOT0; }
		case L4D2WeaponId_SmgSilenced:     { strcopy(weaponGive, sizeof(weaponGive), "weapon_smg_silenced");           priority = 10; return ITEM_KIND_SLOT0; }
		case L4D2WeaponId_Smg:             { strcopy(weaponGive, sizeof(weaponGive), "weapon_smg");                    priority = 10; return ITEM_KIND_SLOT0; }
		case L4D2WeaponId_SmgMP5:          { strcopy(weaponGive, sizeof(weaponGive), "weapon_smg_mp5");                priority = 10; return ITEM_KIND_SLOT0; }
		case L4D2WeaponId_ShotgunChrome:   { strcopy(weaponGive, sizeof(weaponGive), "weapon_shotgun_chrome");         priority = 10; return ITEM_KIND_SLOT0; }
		case L4D2WeaponId_Pumpshotgun:     { strcopy(weaponGive, sizeof(weaponGive), "weapon_pumpshotgun");            priority = 10; return ITEM_KIND_SLOT0; }
		case L4D2WeaponId_SniperScout:     { strcopy(weaponGive, sizeof(weaponGive), "weapon_sniper_scout");           priority = 10; return ITEM_KIND_SLOT0; }
		case L4D2WeaponId_SniperAWP:       { strcopy(weaponGive, sizeof(weaponGive), "weapon_sniper_awp");             priority = 10; return ITEM_KIND_SLOT0; }
	}
	return ITEM_KIND_NONE;
}

int Scavenge_ClassifyEntity(int ent, const char[] cls, int &priority, char weaponGive[48], int &itemCount)
{
	weaponGive[0] = '\0';
	priority = 0;
	itemCount = 1;

	if (strcmp(cls, "weapon_ammo_spawn") == 0)
	{
		priority = 22;
		itemCount = 99;
		return ITEM_KIND_AMMO_PILE;
	}
	if (strcmp(cls, "upgrade_laser_sight") == 0)
	{
		priority = 15;
		itemCount = 99;
		return ITEM_KIND_LASER;
	}
	if (strcmp(cls, "upgrade_ammo_incendiary") == 0 || strcmp(cls, "upgrade_ammo_explosive") == 0)
	{
		priority = 20;
		itemCount = 99;
		return ITEM_KIND_UPG_AMMO;
	}

	if (strncmp(cls, "weapon_", 7) != 0) return ITEM_KIND_NONE;

	bool isGenericSpawn = (strcmp(cls, "weapon_spawn") == 0);
	bool isSpawn        = (isGenericSpawn || StrContains(cls, "_spawn", false) != -1);

	if (isSpawn)
	{
		bool isInfinite = (HasEntProp(ent, Prop_Data, "m_spawnflags") && (GetEntProp(ent, Prop_Data, "m_spawnflags") & 8) != 0);
		if (isInfinite)
		{
			itemCount = 99;
		}
		else if (HasEntProp(ent, Prop_Data, "m_itemCount"))
		{
			itemCount = GetEntProp(ent, Prop_Data, "m_itemCount");
			if (itemCount <= 0) return ITEM_KIND_NONE;
		}
	}
	else
	{
		if (HasEntProp(ent, Prop_Send, "m_hOwnerEntity") && GetEntPropEnt(ent, Prop_Send, "m_hOwnerEntity") != -1) return ITEM_KIND_NONE;
	}

	if (isGenericSpawn)
	{
		if (!HasEntProp(ent, Prop_Send, "m_weaponID")) return ITEM_KIND_NONE;
		return Scavenge_ClassifyWeaponID(GetEntProp(ent, Prop_Send, "m_weaponID"), priority, weaponGive);
	}

	// T3 Rare Weapons: M60, Grenade Launcher & Chainsaw (for dropped non-spawn entities, ignore empty/depleted guns!)
	if (strcmp(cls, "weapon_rifle_m60_spawn") == 0 || strcmp(cls, "weapon_rifle_m60") == 0)
	{
		if (!isSpawn && HasEntProp(ent, Prop_Send, "m_iClip1") && GetEntProp(ent, Prop_Send, "m_iClip1") <= 1) return ITEM_KIND_NONE;
		strcopy(weaponGive, sizeof(weaponGive), "weapon_rifle_m60");
		priority = 34;
		return ITEM_KIND_T3_PRIMARY;
	}
	if (strcmp(cls, "weapon_grenade_launcher_spawn") == 0 || strcmp(cls, "weapon_grenade_launcher") == 0)
	{
		strcopy(weaponGive, sizeof(weaponGive), "weapon_grenade_launcher");
		priority = 25;
		return ITEM_KIND_T3_PRIMARY;
	}
	if (strcmp(cls, "weapon_chainsaw_spawn") == 0 || strcmp(cls, "weapon_chainsaw") == 0)
	{
		if (!isSpawn && HasEntProp(ent, Prop_Send, "m_iClip1") && GetEntProp(ent, Prop_Send, "m_iClip1") <= 0) return ITEM_KIND_NONE;
		strcopy(weaponGive, sizeof(weaponGive), "weapon_chainsaw");
		priority = 24;
		return ITEM_KIND_T3_SECONDARY;
	}

	// Slot 3: Medkits / Defibs / Upgrade Packs
	if (strcmp(cls, "weapon_first_aid_kit_spawn") == 0 || strcmp(cls, "weapon_first_aid_kit") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_first_aid_kit"); priority = 40; return ITEM_KIND_SLOT3; }
	if (strcmp(cls, "weapon_defibrillator_spawn") == 0 || strcmp(cls, "weapon_defibrillator") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_defibrillator"); priority = 36; return ITEM_KIND_SLOT3; }
	if (strcmp(cls, "weapon_upgradepack_incendiary_spawn") == 0 || strcmp(cls, "weapon_upgradepack_incendiary") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_upgradepack_incendiary"); priority = 24; return ITEM_KIND_SLOT3; }
	if (strcmp(cls, "weapon_upgradepack_explosive_spawn") == 0 || strcmp(cls, "weapon_upgradepack_explosive") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_upgradepack_explosive"); priority = 22; return ITEM_KIND_SLOT3; }

	// Slot 4: Pills / Adrenaline
	if (strcmp(cls, "weapon_pain_pills_spawn") == 0 || strcmp(cls, "weapon_pain_pills") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_pain_pills"); priority = 32; return ITEM_KIND_SLOT4; }
	if (strcmp(cls, "weapon_adrenaline_spawn") == 0 || strcmp(cls, "weapon_adrenaline") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_adrenaline"); priority = 30; return ITEM_KIND_SLOT4; }

	// Slot 2: Throwables
	if (strcmp(cls, "weapon_molotov_spawn") == 0 || strcmp(cls, "weapon_molotov") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_molotov"); priority = 28; return ITEM_KIND_SLOT2; }
	if (strcmp(cls, "weapon_pipe_bomb_spawn") == 0 || strcmp(cls, "weapon_pipe_bomb") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_pipe_bomb"); priority = 27; return ITEM_KIND_SLOT2; }
	if (strcmp(cls, "weapon_vomitjar_spawn") == 0 || strcmp(cls, "weapon_vomitjar") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_vomitjar"); priority = 26; return ITEM_KIND_SLOT2; }

	// Slot 0: Primary guns (ONLY grabbed if bot currently has NO primary weapon at all!)
	if (strcmp(cls, "weapon_rifle_ak47_spawn") == 0 || strcmp(cls, "weapon_rifle_ak47") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_rifle_ak47"); priority = 12; return ITEM_KIND_SLOT0; }
	if (strcmp(cls, "weapon_rifle_spawn") == 0 || strcmp(cls, "weapon_rifle") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_rifle"); priority = 12; return ITEM_KIND_SLOT0; }
	if (strcmp(cls, "weapon_rifle_desert_spawn") == 0 || strcmp(cls, "weapon_rifle_desert") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_rifle_desert"); priority = 12; return ITEM_KIND_SLOT0; }
	if (strcmp(cls, "weapon_rifle_sg552_spawn") == 0 || strcmp(cls, "weapon_rifle_sg552") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_rifle_sg552"); priority = 12; return ITEM_KIND_SLOT0; }
	if (strcmp(cls, "weapon_autoshotgun_spawn") == 0 || strcmp(cls, "weapon_autoshotgun") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_autoshotgun"); priority = 12; return ITEM_KIND_SLOT0; }
	if (strcmp(cls, "weapon_shotgun_spas_spawn") == 0 || strcmp(cls, "weapon_shotgun_spas") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_shotgun_spas"); priority = 12; return ITEM_KIND_SLOT0; }
	if (strcmp(cls, "weapon_sniper_military_spawn") == 0 || strcmp(cls, "weapon_sniper_military") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_sniper_military"); priority = 12; return ITEM_KIND_SLOT0; }
	if (strcmp(cls, "weapon_hunting_rifle_spawn") == 0 || strcmp(cls, "weapon_hunting_rifle") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_hunting_rifle"); priority = 11; return ITEM_KIND_SLOT0; }
	if (strcmp(cls, "weapon_smg_silenced_spawn") == 0 || strcmp(cls, "weapon_smg_silenced") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_smg_silenced"); priority = 10; return ITEM_KIND_SLOT0; }
	if (strcmp(cls, "weapon_smg_spawn") == 0 || strcmp(cls, "weapon_smg") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_smg"); priority = 10; return ITEM_KIND_SLOT0; }
	if (strcmp(cls, "weapon_smg_mp5_spawn") == 0 || strcmp(cls, "weapon_smg_mp5") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_smg_mp5"); priority = 10; return ITEM_KIND_SLOT0; }
	if (strcmp(cls, "weapon_shotgun_chrome_spawn") == 0 || strcmp(cls, "weapon_shotgun_chrome") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_shotgun_chrome"); priority = 10; return ITEM_KIND_SLOT0; }
	if (strcmp(cls, "weapon_pumpshotgun_spawn") == 0 || strcmp(cls, "weapon_pumpshotgun") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_pumpshotgun"); priority = 10; return ITEM_KIND_SLOT0; }
	if (strcmp(cls, "weapon_sniper_scout_spawn") == 0 || strcmp(cls, "weapon_sniper_scout") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_sniper_scout"); priority = 10; return ITEM_KIND_SLOT0; }
	if (strcmp(cls, "weapon_sniper_awp_spawn") == 0 || strcmp(cls, "weapon_sniper_awp") == 0) { strcopy(weaponGive, sizeof(weaponGive), "weapon_sniper_awp"); priority = 10; return ITEM_KIND_SLOT0; }

	return ITEM_KIND_NONE;
}

// Collects candidate supply entities using wildcard FindEntityByClassname (at most 2 passes instead of 59!)
void Scavenge_CollectByClass(const char[] clsPattern, const bool neededKinds[10], float now, float nearRangeSqr,
	const float eligPos[MAXPLAYERS + 1][3], int eligCount,
	int candEnts[SCAV_MAX_CANDS], int candKinds[SCAV_MAX_CANDS], int candPrio[SCAV_MAX_CANDS],
	int candMaxClaims[SCAV_MAX_CANDS], float candPos[SCAV_MAX_CANDS][3], int &candCount)
{
	if (candCount >= SCAV_MAX_CANDS) return;

	char realCls[64], dummyGive[48];
	float entPos[3];
	int ent = -1;
	while ((ent = FindEntityByClassname(ent, clsPattern)) != -1 && candCount < SCAV_MAX_CANDS)
	{
		if (!IsValidEntity(ent)) continue;
		if (Scavenge_IsEntIgnored(EntIndexToEntRef(ent), now)) continue;

		GetEntityClassname(ent, realCls, sizeof(realCls));
		int prio = 0, itemCnt = 1;
		int kind = Scavenge_ClassifyEntity(ent, realCls, prio, dummyGive, itemCnt);
		if (kind == ITEM_KIND_NONE || kind >= 10 || !neededKinds[kind] || !HasEntProp(ent, Prop_Send, "m_vecOrigin")) continue;

		GetEntPropVector(ent, Prop_Send, "m_vecOrigin", entPos);

		bool nearAnyBot = false;
		for (int b = 0; b < eligCount; b++)
		{
			if (FloatAbs(entPos[2] - eligPos[b][2]) <= 130.0 && GetVectorDistance(entPos, eligPos[b], true) <= nearRangeSqr)
			{
				nearAnyBot = true;
				break;
			}
		}
		if (!nearAnyBot) continue;

		candPos[candCount]       = entPos;
		candEnts[candCount]      = ent;
		candKinds[candCount]     = kind;
		candPrio[candCount]      = prio;
		candMaxClaims[candCount] = itemCnt;
		candCount++;
	}
}

Action Scavenge_Timer_Scan(Handle timer)
{
	if (!g_bScavEnable) return Plugin_Continue;

	float now = GetGameTime();

	// 0. Hoist shared threat snapshots ONCE per scan tick instead of repeating per eligible bot!
	bool anyPinned = false;
	for (int i = 1; i <= MaxClients; i++)
	{
		if (IsClientInGame(i) && GetClientTeam(i) == TEAM_SURVIVOR && IsPlayerAlive(i) && L4D_IsPlayerPinned(i))
		{
			anyPinned = true;
			break;
		}
	}
	if (anyPinned) return Plugin_Continue;

	int witchEnts[8];
	float witchPos[8][3];
	int witchCount = 0;
	int ciEnts[64];
	float ciPos[64][3];
	int ciCount = 0;

	if (g_fScavThreatSqr > 0.0)
	{
		int w = -1;
		while ((w = FindEntityByClassname(w, "witch")) != -1 && witchCount < sizeof(witchEnts))
		{
			if (IsValidEntity(w) && GetEntProp(w, Prop_Data, "m_iHealth") > 0 && GetEntPropFloat(w, Prop_Send, "m_rage") >= 0.99)
			{
				witchEnts[witchCount] = w;
				GetEntPropVector(w, Prop_Send, "m_vecOrigin", witchPos[witchCount]);
				witchCount++;
			}
		}
	}

	// 1. Gather all eligible bots needing at least one item FIRST (so we only scan needed item classes near them!)
	int eligBots[MAXPLAYERS + 1];
	float eligPos[MAXPLAYERS + 1][3];
	float eligEye[MAXPLAYERS + 1][3];
	bool eligInEndSafe[MAXPLAYERS + 1];
	int eligCount = 0;

	bool neededKinds[10];
	for (int k = 0; k < 10; k++) neededKinds[k] = false;
	bool commonsCollected = false;

	for (int bot = 1; bot <= MaxClients; bot++)
	{
		if (g_bScavengeActive[bot] || now < g_fScavNextScan[bot] || !Scavenge_IsEligibleBot(bot)) continue;

		bool n2   = Scavenge_BotNeedsKind(bot, ITEM_KIND_SLOT2);
		bool n3   = Scavenge_BotNeedsKind(bot, ITEM_KIND_SLOT3);
		bool n4   = Scavenge_BotNeedsKind(bot, ITEM_KIND_SLOT4);
		bool nL   = Scavenge_BotNeedsKind(bot, ITEM_KIND_LASER);
		bool nA   = Scavenge_BotNeedsKind(bot, ITEM_KIND_UPG_AMMO);
		bool n0   = Scavenge_BotNeedsKind(bot, ITEM_KIND_SLOT0);
		bool nT3P = Scavenge_BotNeedsKind(bot, ITEM_KIND_T3_PRIMARY);
		bool nT3S = Scavenge_BotNeedsKind(bot, ITEM_KIND_T3_SECONDARY);
		bool nAmp = Scavenge_BotNeedsKind(bot, ITEM_KIND_AMMO_PILE);
		if (!n2 && !n3 && !n4 && !nL && !nA && !n0 && !nT3P && !nT3S && !nAmp) continue;

		GetClientAbsOrigin(bot, eligPos[eligCount]);
		GetClientEyePosition(bot, eligEye[eligCount]);
		if (!commonsCollected && !((now - g_fBotNearestCommonTime[bot]) <= 0.25 && g_fBotNearestCommonDistSqr[bot] > 40000.0))
		{
			commonsCollected = true;
			int ci = -1;
			while ((ci = FindEntityByClassname(ci, "infected")) != -1 && ciCount < sizeof(ciEnts))
			{
				if (IsValidEntity(ci) && GetEntProp(ci, Prop_Data, "m_lifeState") == 0 && GetEntProp(ci, Prop_Data, "m_iHealth") > 0)
				{
					ciEnts[ciCount] = ci;
					GetEntPropVector(ci, Prop_Send, "m_vecOrigin", ciPos[ciCount]);
					ciCount++;
				}
			}
		}
		if (Scavenge_IsCombatUnsafeEx(bot, eligPos[eligCount], eligEye[eligCount], true, false,
			true, witchEnts, witchPos, witchCount, commonsCollected, ciEnts, ciPos, ciCount))
		{
			continue;
		}

		if (n2)   neededKinds[ITEM_KIND_SLOT2]        = true;
		if (n3)   neededKinds[ITEM_KIND_SLOT3]        = true;
		if (n4)   neededKinds[ITEM_KIND_SLOT4]        = true;
		if (nL)   neededKinds[ITEM_KIND_LASER]        = true;
		if (nA)   neededKinds[ITEM_KIND_UPG_AMMO]     = true;
		if (n0)   neededKinds[ITEM_KIND_SLOT0]        = true;
		if (nT3P) neededKinds[ITEM_KIND_T3_PRIMARY]   = true;
		if (nT3S) neededKinds[ITEM_KIND_T3_SECONDARY] = true;
		if (nAmp) neededKinds[ITEM_KIND_AMMO_PILE]    = true;

		eligBots[eligCount]      = bot;
		eligInEndSafe[eligCount] = L4D_IsInLastCheckpoint(bot);
		eligCount++;
	}

	if (eligCount == 0) return Plugin_Continue;

	// 2. Wildcard classname scan (at most 2 scans instead of 59!) filtered immediately by neededKinds[]
	int candEnts[SCAV_MAX_CANDS], candKinds[SCAV_MAX_CANDS], candPrio[SCAV_MAX_CANDS], candMaxClaims[SCAV_MAX_CANDS];
	float candPos[SCAV_MAX_CANDS][3];
	int candCount = 0;
	float nearRangeSqr = (g_fScavRange + 100.0) * (g_fScavRange + 100.0);

	if (neededKinds[ITEM_KIND_LASER] || neededKinds[ITEM_KIND_UPG_AMMO])
	{
		Scavenge_CollectByClass("upgrade_*", neededKinds, now, nearRangeSqr, eligPos, eligCount, candEnts, candKinds, candPrio, candMaxClaims, candPos, candCount);
	}
	if (neededKinds[ITEM_KIND_AMMO_PILE] || neededKinds[ITEM_KIND_SLOT2] || neededKinds[ITEM_KIND_SLOT3]
		|| neededKinds[ITEM_KIND_SLOT4] || neededKinds[ITEM_KIND_SLOT0]
		|| neededKinds[ITEM_KIND_T3_PRIMARY] || neededKinds[ITEM_KIND_T3_SECONDARY])
	{
		Scavenge_CollectByClass("weapon_*", neededKinds, now, nearRangeSqr, eligPos, eligCount, candEnts, candKinds, candPrio, candMaxClaims, candPos, candCount);
	}

	if (candCount == 0) return Plugin_Continue;

	// 3. Assign best reachable visible item to each eligible bot
	float leaderPos[3], navCenter[3], movePos[3];
	for (int b = 0; b < eligCount; b++)
	{
		int bot = eligBots[b];
		bool inEndSafe   = eligInEndSafe[b];
		bool inStartSafe = (!L4D_HasAnySurvivorLeftSafeArea() && L4D_IsInFirstCheckpoint(bot));

		int leader = Scavenge_GetRefHuman(bot, eligPos[b]);
		bool hasLeader = (leader > 0);
		float botToLeader = 0.0;
		bool leaderSprinting = false;
		if (hasLeader)
		{
			GetClientAbsOrigin(leader, leaderPos);
			botToLeader = GetVectorDistance(eligPos[b], leaderPos);
			leaderSprinting = (!inStartSafe && !inEndSafe && g_fFormLeaderSpeed[leader] >= 145.0);
			if (!inStartSafe && !inEndSafe && botToLeader > g_fScavLeash) continue;
			// Don't peel off scavenging when already lagging behind a sprinting human!
			if (leaderSprinting && botToLeader >= 340.0) continue;
		}

		// End saferoom: allow grabbing supplies strictly INSIDE the saferoom (<= 280u), NEVER walk back outside!
		// When human is sprinting ahead, only grab supplies right along our path (<= 180u).
		float effRange = inEndSafe ? ((g_fScavRange < 280.0) ? g_fScavRange : 280.0) : g_fScavRange;
		if (leaderSprinting && botToLeader >= 210.0 && effRange > 180.0) effRange = 180.0;

		int bestIdx = -1;
		float bestScore  = -999999.0;
		float bestDistXY = 999999.0;
		float bestDz     = 999999.0;
		float bestMovePos[3];

		for (int c = 0; c < candCount; c++)
		{
			int ent = candEnts[c];
			if (ent <= MaxClients || !IsValidEntity(ent) || candMaxClaims[c] <= 0) continue;
			if (!Scavenge_BotNeedsKind(bot, candKinds[c], ent)) continue;

			int entRef = EntIndexToEntRef(ent);
			if (Scavenge_IsBL(bot, entRef)) continue;
			if (Scavenge_CountClaimedByOthers(bot, entRef) >= candMaxClaims[c]) continue;

			float dz = FloatAbs(candPos[c][2] - eligPos[b][2]);
			if (dz > 120.0) continue;

			float dist3D = GetVectorDistance(eligPos[b], candPos[c]);
			if (dist3D > effRange) continue;
			if (inEndSafe && !L4D_IsPositionInLastCheckpoint(candPos[c])) continue;
			if (inStartSafe && !L4D_IsPositionInFirstCheckpoint(candPos[c])) continue;
			if (hasLeader && !inStartSafe && !inEndSafe && GetVectorDistance(leaderPos, candPos[c]) > g_fScavLeash) continue;

			// Multi-height LOS: blocks on closed saferoom doors & solid walls, passes over table edges/shelves!
			if (!Scavenge_CanSeeItem(bot, eligEye[b], ent, candPos[c])) continue;

			// Polite human-priority yield for T3 rare weapons (M60 / Grenade Launcher / Chainsaw): let humans take first!
			if (Scavenge_IsT3YieldingToHuman(ent, candKinds[c], candPos[c], now)) continue;

			float distXY = BotAI_GetDistXY(eligPos[b], candPos[c]);
			float travelDist = dist3D;

			if (distXY <= g_fScavPickupDist && dz <= 90.0)
			{
				// Already within direct pickup reach
				movePos = candPos[c];
				travelDist = distXY;
			}
			else
			{
				// Snap to floor nav area underneath table/shelf/wall (anyZ = true!)
				Address navArea = L4D_GetNearestNavArea(candPos[c], 160.0, true, false, false, TEAM_SURVIVOR);
				if (navArea == Address_Null || L4D_NavArea_IsBlocked(navArea, TEAM_SURVIVOR, false)) continue;

				L4D_GetNavAreaCenter(navArea, navCenter);
				travelDist = L4D2_NavAreaTravelDistance(eligPos[b], navCenter, false);
				if (travelDist < 0.0 || travelDist > (effRange * 1.5)) continue;

				// Walk toward exact item XY on floor Z so bot reaches right up to the table/wall edge!
				movePos[0] = candPos[c][0];
				movePos[1] = candPos[c][1];
				movePos[2] = navCenter[2];
			}

			int effPrio = candPrio[c];
			if (candKinds[c] == ITEM_KIND_AMMO_PILE)
			{
				int ammoBonus = 0;
				Scavenge_BotNeedsAmmoPile(bot, ammoBonus);
				effPrio += ammoBonus;
			}
			float score = float(effPrio) * 14.0 - travelDist;
			if (distXY <= g_fScavPickupDist && dz <= 90.0) score += 220.0; // Bonus for items right at arm's reach!

			if (score > bestScore)
			{
				bestScore   = score;
				bestIdx     = c;
				bestDistXY  = distXY;
				bestDz      = dz;
				bestMovePos = movePos;
			}
		}

		if (bestIdx != -1)
		{
			int pickEnt = candEnts[bestIdx];
			if (bestDistXY <= g_fScavPickupDist && bestDz <= 90.0)
			{
				// Bot is ALREADY standing right next to the item: pick up immediately without pointless walking!
				char pickCls[64], pickGive[48];
				int dPrio = 0, dCnt = 1;
				GetEntityClassname(pickEnt, pickCls, sizeof(pickCls));
				int pickKind = Scavenge_ClassifyEntity(pickEnt, pickCls, dPrio, pickGive, dCnt);
				if (pickKind == candKinds[bestIdx])
				{
					Scavenge_DoPickup(bot, pickEnt, pickCls, pickKind, pickGive);
					g_fScavNextScan[bot] = now + 0.65;
					// Prevent stale consumed/owned entity from being picked by subsequent bots in this same scan tick
					if (!IsValidEntity(pickEnt))
					{
						candEnts[bestIdx] = -1;
						candMaxClaims[bestIdx] = 0;
					}
					else
					{
						GetEntityClassname(pickEnt, pickCls, sizeof(pickCls));
						int postCnt = 1;
						if (Scavenge_ClassifyEntity(pickEnt, pickCls, dPrio, pickGive, postCnt) != candKinds[bestIdx])
						{
							candEnts[bestIdx] = -1;
							candMaxClaims[bestIdx] = 0;
						}
						else
						{
							candMaxClaims[bestIdx] = postCnt;
						}
					}
				}
			}
			else
			{
				g_bScavengeActive[bot] = true;
				g_iScavTargetRef[bot]  = EntIndexToEntRef(pickEnt);
				g_iScavTargetKind[bot] = candKinds[bestIdx];
				g_fScavTargetPos[bot]  = candPos[bestIdx];
				g_fScavMovePos[bot]    = bestMovePos;
				g_fScavStart[bot]      = now;
				g_fScavLastMove[bot]   = now;

				L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, g_fScavMovePos[bot]);
			}
		}
	}

	return Plugin_Continue;
}

Action Scavenge_Timer_Monitor(Handle timer)
{
	if (!g_bScavEnable)
	{
		return Plugin_Continue;
	}

	float now = GetGameTime();
	float botPos[3], botEye[3], leaderPos[3], itemPos[3];

	for (int bot = 1; bot <= MaxClients; bot++)
	{
		if (!g_bScavengeActive[bot]) continue;

		if (!Scavenge_IsEligibleBot(bot))
		{
			Scavenge_ClearBot(bot, true);
			continue;
		}

		int ent = EntRefToEntIndex(g_iScavTargetRef[bot]);
		if (ent == INVALID_ENT_REFERENCE || !IsValidEntity(ent))
		{
			g_fScavNextScan[bot] = now + 0.5;
			Scavenge_ClearBot(bot, true);
			continue;
		}

		if (!Scavenge_BotNeedsKind(bot, g_iScavTargetKind[bot], ent))
		{
			g_fScavNextScan[bot] = now + 0.65;
			Scavenge_ClearBot(bot, true);
			continue;
		}

		char cls[64], weaponGive[48];
		int prio = 0, itemCnt = 1;
		GetEntityClassname(ent, cls, sizeof(cls));
		int kind = Scavenge_ClassifyEntity(ent, cls, prio, weaponGive, itemCnt);
		if (kind != g_iScavTargetKind[bot])
		{
			g_fScavNextScan[bot] = now + 0.5;
			Scavenge_ClearBot(bot, true);
			continue;
		}

		GetClientAbsOrigin(bot, botPos);
		GetClientEyePosition(bot, botEye);
		if (Scavenge_IsCombatUnsafe(bot, botPos, botEye))
		{
			g_fScavNextScan[bot] = now + 1.2;
			Scavenge_ClearBot(bot, true);
			continue;
		}

		bool inSafe = ((!L4D_HasAnySurvivorLeftSafeArea() && L4D_IsInFirstCheckpoint(bot)) || L4D_IsInLastCheckpoint(bot));
		if (!inSafe)
		{
			int leader = Scavenge_GetRefHuman(bot, botPos);
			if (leader > 0)
			{
				GetClientAbsOrigin(leader, leaderPos);
				float dLeader = GetVectorDistance(botPos, leaderPos);
				if (dLeader > (g_fScavLeash + 200.0) || (g_fFormLeaderSpeed[leader] >= 150.0 && dLeader > 420.0))
				{
					g_fScavNextScan[bot] = now + 1.5;
					Scavenge_ClearBot(bot, true);
					continue;
				}
			}
		}

		if ((now - g_fScavStart[bot]) >= 5.5)
		{
			Scavenge_AddBL(bot, g_iScavTargetRef[bot], 18.0);
			g_fScavNextScan[bot] = now + 0.8;
			Scavenge_ClearBot(bot, true);
			continue;
		}

		if (HasEntProp(ent, Prop_Send, "m_vecOrigin"))
		{
			GetEntPropVector(ent, Prop_Send, "m_vecOrigin", itemPos);
			if (GetVectorDistance(itemPos, g_fScavTargetPos[bot], true) > 2304.0) // > 48u moved (physics kick/drop)
			{
				Address navArea = L4D_GetNearestNavArea(itemPos, 160.0, true, false, false, TEAM_SURVIVOR);
				if (navArea != Address_Null && !L4D_NavArea_IsBlocked(navArea, TEAM_SURVIVOR, false))
				{
					float navCenter[3];
					L4D_GetNavAreaCenter(navArea, navCenter);
					g_fScavMovePos[bot][0] = itemPos[0];
					g_fScavMovePos[bot][1] = itemPos[1];
					g_fScavMovePos[bot][2] = navCenter[2];
					L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, g_fScavMovePos[bot]);
					g_fScavLastMove[bot] = now;
				}
			}
			g_fScavTargetPos[bot] = itemPos;
		}
		else itemPos = g_fScavTargetPos[bot];

		// If a human approaches this T3 weapon while bot is en route, politely yield immediately!
		if (Scavenge_IsT3YieldingToHuman(ent, kind, itemPos, now))
		{
			g_fScavNextScan[bot] = now + 1.0;
			Scavenge_ClearBot(bot, true);
			continue;
		}

		float distXY = BotAI_GetDistXY(botPos, itemPos);
		float dz     = FloatAbs(itemPos[2] - botPos[2]);

		if (distXY <= g_fScavPickupDist && dz <= 90.0 && Scavenge_CanSeeItem(bot, botEye, ent, itemPos))
		{
			Scavenge_DoPickup(bot, ent, cls, kind, weaponGive);
			g_fScavNextScan[bot] = now + 0.65;
			Scavenge_ClearBot(bot, true);
		}
		else if ((now - g_fScavLastMove[bot]) >= 0.85)
		{
			g_fScavLastMove[bot] = now;
			L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, g_fScavMovePos[bot]);
		}
	}

	return Plugin_Continue;
}

void Scavenge_DoPickup(int bot, int ent, const char[] cls, int kind, const char[] weaponGive)
{
	if (!Scavenge_BotNeedsKind(bot, kind, ent)) return;

	if (kind == ITEM_KIND_AMMO_PILE)
	{
		int entRef = EntIndexToEntRef(ent);
		AcceptEntityInput(ent, "Use", bot, bot);

		int primary = GetPlayerWeaponSlot(bot, 0);
		if (primary > MaxClients && IsValidEntity(primary))
		{
			char pCls[40];
			GetEntityClassname(primary, pCls, sizeof(pCls));
			if (strcmp(pCls, "weapon_rifle_m60") == 0)
			{
				// Refill M60 back to vanilla 150-round clip (keep reserve 0 so it preserves vanilla 150-round behavior!)
				if (HasEntProp(primary, Prop_Send, "m_iClip1") && GetEntProp(primary, Prop_Send, "m_iClip1") < 150)
				{
					SetEntProp(primary, Prop_Send, "m_iClip1", 150);
					EmitGameSoundToAll("Player.PickupWeapon", bot);
				}
				L4D_SetReserveAmmo(bot, primary, 0);

				// If bot had switched to secondary while M60 was empty, switch cleanly back to the refilled M60!
				if (GetEntPropEnt(bot, Prop_Send, "m_hActiveWeapon") != primary)
				{
					FakeClientCommand(bot, "use weapon_rifle_m60");
				}
			}
		}

		Scavenge_AddBL(bot, entRef, 10.0);
		return;
	}

	if (kind == ITEM_KIND_LASER)
	{
		AcceptEntityInput(ent, "Use", bot, bot);
		int primary = GetPlayerWeaponSlot(bot, 0);
		if (primary != -1 && IsValidEntity(primary))
		{
			int flags = GetEntProp(primary, Prop_Send, "m_upgradeBitVec");
			if ((flags & L4D2_WEPUPGFLAG_LASER) == 0)
			{
				SetEntProp(primary, Prop_Send, "m_upgradeBitVec", flags | L4D2_WEPUPGFLAG_LASER);
			}
		}
		return;
	}

	if (kind == ITEM_KIND_UPG_AMMO)
	{
		int entRef = EntIndexToEntRef(ent);
		AcceptEntityInput(ent, "Use", bot, bot);

		// Verify bot actually received incendiary/explosive ammo before blacklisting for 120s (short 6s retry if obstructed!)
		int primary = GetPlayerWeaponSlot(bot, 0);
		bool gotAmmo = (primary != -1 && IsValidEntity(primary)
			&& (GetEntProp(primary, Prop_Send, "m_upgradeBitVec") & (L4D2_WEPUPGFLAG_INCENDIARY | L4D2_WEPUPGFLAG_EXPLOSIVE)) != 0);
		Scavenge_AddBL(bot, entRef, gotAmmo ? 120.0 : 6.0);
		return;
	}

	int prevWeapon = GetEntPropEnt(bot, Prop_Send, "m_hActiveWeapon");
	bool isGenericSpawn = (strcmp(cls, "weapon_spawn") == 0);
	bool isSpawn        = (isGenericSpawn || StrContains(cls, "_spawn", false) != -1);

	// Step 1: Try native engine Use first (updates spawner counts, fires spawner_give_item, swaps old weapon cleanly!)
	AcceptEntityInput(ent, "Use", bot, bot);

	// Step 2: Fallback if native Use did not fill/replace the slot
	if (IsValidEntity(ent) && Scavenge_BotNeedsKind(bot, kind, ent))
	{
		bool isInfinite = false;
		int count = 0;
		bool canFallback = false;

		if (!isSpawn)
		{
			canFallback = (!HasEntProp(ent, Prop_Send, "m_hOwnerEntity") || GetEntPropEnt(ent, Prop_Send, "m_hOwnerEntity") == -1);
		}
		else if (weaponGive[0] != '\0')
		{
			isInfinite = (HasEntProp(ent, Prop_Data, "m_spawnflags") && (GetEntProp(ent, Prop_Data, "m_spawnflags") & 8) != 0);
			count = HasEntProp(ent, Prop_Data, "m_itemCount") ? GetEntProp(ent, Prop_Data, "m_itemCount") : 1;
			canFallback = (isInfinite || count > 0);
		}

		if (canFallback)
		{
			// Drop existing weapon in target slot ONLY after confirming fallback item is viable!
			if (kind == ITEM_KIND_T3_PRIMARY)
			{
				int oldPrim = GetPlayerWeaponSlot(bot, 0);
				if (oldPrim > MaxClients && IsValidEntity(oldPrim))
				{
					char oldCls[40];
					GetEntityClassname(oldPrim, oldCls, sizeof(oldCls));
					if (strcmp(oldCls, "weapon_rifle_m60") == 0 && HasEntProp(oldPrim, Prop_Send, "m_iClip1") && GetEntProp(oldPrim, Prop_Send, "m_iClip1") <= 0)
					{
						RemovePlayerItem(bot, oldPrim);
						RemoveEntity(oldPrim);
					}
					else
					{
						SDKHooks_DropWeapon(bot, oldPrim);
					}
				}
			}
			else if (kind == ITEM_KIND_T3_SECONDARY)
			{
				int oldSec = GetPlayerWeaponSlot(bot, 1);
				if (oldSec > MaxClients && IsValidEntity(oldSec))
				{
					SDKHooks_DropWeapon(bot, oldSec);
				}
			}

			if (!isSpawn)
			{
				EquipPlayerWeapon(bot, ent);
			}
			else
			{
				int given = GivePlayerItem(bot, weaponGive);
				if (given != -1 && !isInfinite)
				{
					count--;
					if (count <= 0) RemoveEntity(ent);
					else if (HasEntProp(ent, Prop_Data, "m_itemCount")) SetEntProp(ent, Prop_Data, "m_itemCount", count);
				}
			}
		}

		// If pickup still failed after Step 2, blacklist for 8s so bot doesn't spin in place
		if (IsValidEntity(ent) && Scavenge_BotNeedsKind(bot, kind, ent))
		{
			Scavenge_AddBL(bot, EntIndexToEntRef(ent), 8.0);
		}
	}

	// Ensure newly picked-up M60 preserves vanilla 150-round behavior (0 reserve) and equip new T3 primary cleanly
	if (kind == ITEM_KIND_T3_PRIMARY)
	{
		int newPrim = GetPlayerWeaponSlot(bot, 0);
		if (newPrim > MaxClients && IsValidEntity(newPrim))
		{
			char newCls[40];
			GetEntityClassname(newPrim, newCls, sizeof(newCls));
			if (strcmp(newCls, "weapon_rifle_m60") == 0)
			{
				if (isSpawn && HasEntProp(newPrim, Prop_Send, "m_iClip1") && GetEntProp(newPrim, Prop_Send, "m_iClip1") <= 0)
				{
					SetEntProp(newPrim, Prop_Send, "m_iClip1", 150);
				}
				L4D_SetReserveAmmo(bot, newPrim, 0);
			}
			FakeClientCommand(bot, "use %s", newCls);
		}
		return;
	}

	// Keep holding previous weapon cleanly via `use`; if old secondary was replaced by chainsaw, keep slot 0 primary active
	if (kind == ITEM_KIND_T3_SECONDARY)
	{
		int sec = GetPlayerWeaponSlot(bot, 1);
		if (GetEntPropEnt(bot, Prop_Send, "m_hActiveWeapon") == sec)
		{
			int prim = GetPlayerWeaponSlot(bot, 0);
			if (prim > MaxClients && IsValidEntity(prim))
			{
				char primCls[48];
				if (GetEntityClassname(prim, primCls, sizeof(primCls)) && primCls[0] != '\0')
				{
					FakeClientCommand(bot, "use %s", primCls);
				}
			}
		}
		return;
	}

	if (kind != ITEM_KIND_SLOT0 && prevWeapon > MaxClients && IsValidEntity(prevWeapon)
		&& GetEntPropEnt(prevWeapon, Prop_Send, "m_hOwnerEntity") == bot
		&& GetEntPropEnt(bot, Prop_Send, "m_hActiveWeapon") != prevWeapon)
	{
		char prevCls[48];
		if (GetEntityClassname(prevWeapon, prevCls, sizeof(prevCls)) && prevCls[0] != '\0')
		{
			FakeClientCommand(bot, "use %s", prevCls);
		}
	}
}
