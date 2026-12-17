// ====================================================================================================
// Module 10: Tactical Horde Defense (Room/Wall-Corner Hold + Open-Ground Formation) & Predictive Grenades
// ====================================================================================================

#define GREN_NONE 0
#define GREN_MOLO 1
#define GREN_PIPE 2
#define GREN_BILE 3

#define HORDE_MAX_CI 112

ConVar g_hHordeDefEnable;
ConVar g_hHordeRearGuard;
ConVar g_hHordeSearchRange;
ConVar g_hHordeGrenadeEnable;
ConVar g_hHordeGrenadeCD;
ConVar g_hHordeGrenadeMinMob;
ConVar g_hHordeSaveMoloTank;

bool  g_bHordeDefEnable     = true;
float g_fHordeSearchRange   = 160.0;
bool  g_bHordeGrenadeEnable = true;
float g_fHordeGrenadeCD     = 15.0;
int   g_iHordeGrenadeMinMob = 8;
bool  g_bHordeSaveMoloTank  = true;

// Global Horde State
float g_fHordeStartTime       = 0.0;
float g_fHordeActiveUntil     = 0.0;
float g_fHordeNextGrenadeTime = 0.0;
float g_fHordeNextTankMoloTime= 0.0;

// Per-Leader Defensive Anchor State
bool  g_bHordeLeaderHasHold[MAXPLAYERS + 1];
bool  g_bHordeLeaderIsIndoor[MAXPLAYERS + 1];
float g_fHordeLeaderAnchor[MAXPLAYERS + 1][3];
float g_fHordeLeaderWatchYaw[MAXPLAYERS + 1];
float g_fHordeLeaderEvalPos[MAXPLAYERS + 1][3];
float g_fHordeLeaderNextEval[MAXPLAYERS + 1];

// Per-Bot Defense Slot & Grenade Throw State
float g_fHordeBotSlotPos[MAXPLAYERS + 1][3];
float g_fHordeBotWatchYaw[MAXPLAYERS + 1];
bool  g_bHordeBotStrafe[MAXPLAYERS + 1];
bool  g_bHordeBotMoving[MAXPLAYERS + 1];
float g_fHordeBotLastMove[MAXPLAYERS + 1];

float g_fHordeThrowStart[MAXPLAYERS + 1];
float g_fHordeThrowLastUse[MAXPLAYERS + 1];
float g_fHordeThrowLastTrack[MAXPLAYERS + 1];
float g_fHordeThrowAng[MAXPLAYERS + 1][3];
int   g_iHordeThrowType[MAXPLAYERS + 1];
int   g_iHordeThrowTargetRef[MAXPLAYERS + 1];
bool  g_bHordeThrowReleased[MAXPLAYERS + 1];

Handle    g_hHordeTimer = null;
ArrayList g_hHordeBfsAdj = null;

void Horde_Init()
{
	g_hHordeDefEnable     = CreateConVar("l4d2_bot_ai_horde_defense", "1", "[尸潮战术] 0=关闭, 1=刷尸潮时跟随人类玩家当前位置防守(人在房间/墙角/掩体旁则同贴该墙防守，在空旷处则按队形防守，不擅自离队找掩体)", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hHordeRearGuard     = CreateConVar("l4d2_bot_ai_horde_rear_guard", "1", "[尸潮战术] 0=保持原阵型, 1=刷尸潮时AI自动退守人类玩家后排掩护(严禁跑至人类枪口前方导致黑枪)", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hHordeSearchRange   = CreateConVar("l4d2_bot_ai_horde_search_range", "160.0", "[尸潮战术] 检测人类玩家身旁是否有墙面/房间/掩体的贴靠判定半径(仅围绕人类当前所在位置，不跑远找掩体)", FCVAR_NOTIFY, true, 90.0, true, 300.0);
	g_hHordeGrenadeEnable = CreateConVar("l4d2_bot_ai_horde_grenade", "1", "[尸潮投掷] 0=关闭, 1=仅在尸潮或队友被尸潮围困时预判丢向刷怪方向/尸潮聚集点(绝不乱丢)", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hHordeGrenadeCD     = CreateConVar("l4d2_bot_ai_horde_grenade_cd", "15.0", "[尸潮投掷] 全队两次AI投掷手雷的最短冷却间隔(秒)", FCVAR_NOTIFY, true, 5.0, true, 60.0);
	g_hHordeGrenadeMinMob = CreateConVar("l4d2_bot_ai_horde_grenade_min_mob", "8", "[尸潮投掷] 触发尸潮投掷所需的冲锋尸潮最少小怪数量", FCVAR_NOTIFY, true, 4.0, true, 30.0);
	g_hHordeSaveMoloTank  = CreateConVar("l4d2_bot_ai_horde_save_molo_tank", "1", "[尸潮投掷] 0=关闭, 1=本关Tank未出现或未死亡前(及终关)保留燃烧瓶专用于烧Tank，见到Tank主动丢火瓶", FCVAR_NOTIFY, true, 0.0, true, 1.0);

	g_hHordeDefEnable.AddChangeHook(Horde_OnCvarChanged);
	g_hHordeRearGuard.AddChangeHook(Horde_OnCvarChanged);
	g_hHordeSearchRange.AddChangeHook(Horde_OnCvarChanged);
	g_hHordeGrenadeEnable.AddChangeHook(Horde_OnCvarChanged);
	g_hHordeGrenadeCD.AddChangeHook(Horde_OnCvarChanged);
	g_hHordeGrenadeMinMob.AddChangeHook(Horde_OnCvarChanged);
	g_hHordeSaveMoloTank.AddChangeHook(Horde_OnCvarChanged);
}

void Horde_OnCvarChanged(ConVar convar, const char[] oldValue, const char[] newValue)
{
	Horde_RefreshCvars();
	if (!g_bHordeDefEnable && !g_bHordeGrenadeEnable)
	{
		Horde_ResetAll(true);
	}
	else if (!g_bHordeDefEnable)
	{
		Horde_ClearAllHolds(true);
	}
}

void Horde_RefreshCvars()
{
	g_bHordeDefEnable     = g_hHordeDefEnable.BoolValue;
	g_bHordeRearGuard     = g_hHordeRearGuard.BoolValue;
	g_fHordeSearchRange   = g_hHordeSearchRange.FloatValue;
	g_bHordeGrenadeEnable = g_hHordeGrenadeEnable.BoolValue;
	g_fHordeGrenadeCD     = g_hHordeGrenadeCD.FloatValue;
	g_iHordeGrenadeMinMob = g_hHordeGrenadeMinMob.IntValue;
	g_bHordeSaveMoloTank  = g_hHordeSaveMoloTank.BoolValue;
}

void Horde_StartTimer()
{
	delete g_hHordeTimer;
	g_hHordeTimer = CreateTimer(0.45, Horde_Timer_Tick, _, TIMER_REPEAT);
}

void Horde_StopTimer()
{
	delete g_hHordeTimer;
	delete g_hHordeBfsAdj;
}

void Horde_ClearBot(int client, bool issueReset)
{
	if (client <= 0 || client > MaxClients) return;

	bool wasMoving = g_bHordeBotMoving[client];
	g_bHordeHoldBot[client]        = false;
	g_bHordeBotStrafe[client]      = false;
	g_bHordeBotMoving[client]      = false;
	g_fHordeBotLastMove[client]    = 0.0;
	g_bHordeThrowing[client]       = false;
	g_fHordeThrowStart[client]     = 0.0;
	g_fHordeThrowLastUse[client]   = 0.0;
	g_fHordeThrowLastTrack[client] = 0.0;
	g_iHordeThrowType[client]      = GREN_NONE;
	g_iHordeThrowTargetRef[client] = INVALID_ENT_REFERENCE;
	g_bHordeThrowReleased[client]  = false;
	g_bHordeLeaderHasHold[client]  = false;
	g_bHordeLeaderIsIndoor[client] = false;
	g_fHordeLeaderNextEval[client] = 0.0;

	if (issueReset && wasMoving && BotAI_IsAliveBot(client))
	{
		BotAI_SafeResetBotMove(client, MOD_HORDE_HOLD);
	}
}

void Horde_ClearAllHolds(bool issueReset)
{
	for (int i = 1; i <= MaxClients; i++)
	{
		g_bHordeLeaderHasHold[i]  = false;
		g_bHordeLeaderIsIndoor[i] = false;
		g_fHordeLeaderNextEval[i] = 0.0;

		bool wasMoving = g_bHordeBotMoving[i];
		g_bHordeHoldBot[i]     = false;
		g_bHordeBotStrafe[i]   = false;
		g_bHordeBotMoving[i]   = false;
		g_fHordeBotLastMove[i] = 0.0;

		if (issueReset && wasMoving && BotAI_IsAliveBot(i))
		{
			BotAI_SafeResetBotMove(i, MOD_HORDE_HOLD);
		}
	}
}

void Horde_ResetAll(bool issueReset)
{
	g_bHordeActive           = false;
	g_fHordeStartTime        = 0.0;
	g_fHordeActiveUntil      = 0.0;
	g_fHordeNextGrenadeTime  = 0.0;
	g_fHordeNextTankMoloTime = 0.0;

	for (int i = 1; i <= MaxClients; i++)
	{
		Horde_ClearBot(i, issueReset);
	}
}

void Horde_NotifyHorde(float duration = 18.0)
{
	if (!L4D_HasAnySurvivorLeftSafeArea()) return;

	float now = GetGameTime();
	if (!g_bHordeActive)
	{
		g_bHordeActive    = true;
		g_fHordeStartTime = now;
		// Force immediate cover evaluation on next tick!
		for (int i = 1; i <= MaxClients; i++) g_fHordeLeaderNextEval[i] = 0.0;
	}
	if ((now + duration) > g_fHordeActiveUntil)
	{
		g_fHordeActiveUntil = now + duration;
	}
}

bool Horde_HasAnyAliveTank()
{
	for (int i = 1; i <= MaxClients; i++)
	{
		if (IsClientInGame(i) && GetClientTeam(i) == TEAM_INFECTED && IsPlayerAlive(i)
			&& GetEntProp(i, Prop_Send, "m_isGhost") == 0
			&& GetEntProp(i, Prop_Send, "m_zombieClass") == ZOMBIE_TANK)
		{
			return true;
		}
	}
	return false;
}

// Reserve Molotovs strictly for Tanks until this chapter's Tank has spawned AND died (and ALWAYS on Finales)!
bool Horde_ShouldReserveMolotovForTank()
{
	if (!g_bHordeSaveMoloTank) return false;
	if (L4D_IsMissionFinalMap()) return true;
	if (Horde_HasAnyAliveTank()) return true;
	if (g_iRoundTankSpawnedCount <= 0) return true;
	if (g_iRoundTankKilledCount < g_iRoundTankSpawnedCount) return true;
	return false;
}

bool Horde_HasTankNear(const float pos[3], float maxRange)
{
	float limSqr = maxRange * maxRange;
	float tPos[3];
	for (int i = 1; i <= MaxClients; i++)
	{
		if (IsClientInGame(i) && GetClientTeam(i) == TEAM_INFECTED && IsPlayerAlive(i)
			&& GetEntProp(i, Prop_Send, "m_isGhost") == 0
			&& GetEntProp(i, Prop_Send, "m_zombieClass") == ZOMBIE_TANK)
		{
			GetClientAbsOrigin(i, tPos);
			if (GetVectorDistance(pos, tPos, true) <= limSqr) return true;
		}
	}
	return false;
}

bool Horde_HasActiveDistractionGrenade()
{
	if (FindEntityByClassname(-1, "pipe_bomb_projectile") != -1) return true;
	if (FindEntityByClassname(-1, "vomitjar_projectile") != -1) return true;
	return false;
}

bool Horde_HasMolotovInFlight()
{
	return (FindEntityByClassname(-1, "molotov_projectile") != -1);
}

bool Horde_HasCollectedCommonWithin(const float pos[3], float rangeSqr, const float ciPos[HORDE_MAX_CI][3], int ciCount)
{
	for (int c = 0; c < ciCount; c++)
	{
		if (GetVectorDistance(pos, ciPos[c], true) <= rangeSqr) return true;
	}
	return false;
}

int Horde_GetBotGrenadeType(int bot)
{
	int slot2 = GetPlayerWeaponSlot(bot, 2);
	if (slot2 <= MaxClients || !IsValidEntity(slot2)) return GREN_NONE;

	char cls[40];
	GetEntityClassname(slot2, cls, sizeof(cls));
	if (strcmp(cls, "weapon_molotov") == 0)   return GREN_MOLO;
	if (strcmp(cls, "weapon_pipe_bomb") == 0) return GREN_PIPE;
	if (strcmp(cls, "weapon_vomitjar") == 0)  return GREN_BILE;
	return GREN_NONE;
}

bool Horde_IsBotFreeToThrow(int bot)
{
	if (!BotAI_IsAliveBot(bot)) return false;
	if (L4D_IsPlayerIncapacitated(bot) || L4D_IsPlayerHangingFromLedge(bot) || L4D_IsPlayerPinned(bot)) return false;
	if (BotAI_IsInEndSafeOrEscapeCached(bot, GetGameTime())) return false;
	if (GetEntityMoveType(bot) == MOVETYPE_LADDER) return false;
	if (GetEntPropEnt(bot, Prop_Send, "m_reviveTarget") > 0 || GetEntProp(bot, Prop_Send, "m_iCurrentUseAction") != 0) return false;
	if (g_bHazardEscaping[bot] || g_bFormationRescuing[bot] || g_bWitchCrowning[bot] || g_bReviveGoing[bot]
		|| g_bDoorClosingBot[bot] || g_bEndZoneEntering[bot] || g_bLadderWaiting[bot] || g_bLadderClearing[bot]
		|| g_bBotHealChanneled[bot] || g_bBotJumping[bot]
		|| g_bTriggerActive[bot] || g_bHordeThrowing[bot])
	{
		return false;
	}
	if (g_iCombatTargetKind[bot] == TGT_PIN_SI || g_iCombatTargetKind[bot] == TGT_BOOMER_SHV || g_iCombatTargetKind[bot] == TGT_LEAP_SI) return false;
	return true;
}

// Exact L4D2 ballistic pitch solver (v0 = 750 u/s, g = 800 u/s^2) that INVERTS the engine's built-in -10 deg upward grenade toss tilt!
// Solves for the fast low-arc trajectory directly onto the floor spot so Molotovs/grenades NEVER sail over & behind the target!
bool Horde_SolveBallisticThrowPitch(float dXY, float deltaZ, float &outEyePitch, float &outLaunchPitch, float &outFlightTime, float &outApexRise)
{
	if (dXY < 120.0 || dXY > 900.0) return false;

	const float v0 = 750.0;
	const float g  = 800.0;
	float K = (g * dXY * dXY) / (2.0 * v0 * v0);
	float disc = dXY * dXY - 4.0 * K * (deltaZ + K);
	if (disc < 0.0) return false;

	// Low-arc (shorter flight time, flattest & hardest for Tank to outrun!)
	float u = (dXY - SquareRoot(disc)) / (2.0 * K);
	float alphaRad = ArcTangent(u);
	float launchPitch = -RadToDeg(alphaRad); // Source Engine pitch: negative = UP, positive = DOWN
	if (launchPitch < -48.0 || launchPitch > 45.0) return false;

	// Invert L4D2 CBaseCSGrenade::ThrowGrenade built-in -10 deg upward pitch offset:
	//   launchPitch = -10 + eyePitch * (100/90) for eyePitch >= 0
	//   launchPitch = -10 + eyePitch * (80/90)  for eyePitch < 0
	float eyePitch = (launchPitch >= -10.0)
		? ((launchPitch + 10.0) * 0.90)
		: ((launchPitch + 10.0) * 1.125);
	if (eyePitch < -48.0 || eyePitch > 42.0) return false;

	float cosA = Cosine(alphaRad);
	float sinA = Sine(alphaRad);
	outFlightTime  = (cosA > 0.15) ? (dXY / (v0 * cosA)) : 0.85;
	float vz       = v0 * sinA;
	outApexRise    = (vz > 0.0) ? ((vz * vz) / (2.0 * g)) : 0.0;
	outEyePitch    = eyePitch;
	outLaunchPitch = launchPitch;
	return true;
}

// Computes exact ballistic throw angles (pitch/yaw ONLY, zero roll!) with true parabolic midpoint & 80u launch clearance checks!
bool Horde_ComputeSafeThrowAngles(int bot, const float botEye[3], const float targetPos[3], float outAng[3], float &outFlightTime = 0.0)
{
	float aimFloor[3];
	aimFloor[0] = targetPos[0];
	aimFloor[1] = targetPos[1];
	aimFloor[2] = targetPos[2] + 4.0;

	float dXY = BotAI_GetDistXY(botEye, aimFloor);
	if (dXY < 160.0 || dXY > 860.0) return false;

	float deltaZ = aimFloor[2] - botEye[2];
	float eyePitch, launchPitch, flightTime, apexRise;
	if (!Horde_SolveBallisticThrowPitch(dXY, deltaZ, eyePitch, launchPitch, flightTime, apexRise))
	{
		return false;
	}

	float yaw = RadToDeg(ArcTangent2(aimFloor[1] - botEye[1], aimFloor[0] - botEye[0]));
	yaw = BotAI_NormalizeAngle(yaw);

	// Verify exact parabolic midpoint (handles high-ground downward throws & solid props/vehicles/closed doors!)
	float mid[3];
	mid[0] = (botEye[0] + aimFloor[0]) * 0.5;
	mid[1] = (botEye[1] + aimFloor[1]) * 0.5;
	mid[2] = (botEye[2] + aimFloor[2]) * 0.5 + 0.125 * 800.0 * flightTime * flightTime;
	if (mid[2] < botEye[2] + 8.0) mid[2] = botEye[2] + 8.0;
	if (mid[2] < aimFloor[2] + 18.0) mid[2] = aimFloor[2] + 18.0;

	TR_TraceRayFilter(botEye, mid, MASK_SOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, bot);
	if (TR_DidHit()) return false;

	TR_TraceRayFilter(mid, aimFloor, MASK_SOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, bot);
	if (TR_DidHit()) return false;

	// Verify immediate 80u launch path along the ACTUAL launch vector (launchPitch, yaw) isn't blocked by a close prop/teammate!
	float launchAng[3], fwd[3], nearPt[3];
	launchAng[0] = launchPitch;
	launchAng[1] = yaw;
	launchAng[2] = 0.0;
	GetAngleVectors(launchAng, fwd, NULL_VECTOR, NULL_VECTOR);
	nearPt[0] = botEye[0] + fwd[0] * 80.0;
	nearPt[1] = botEye[1] + fwd[1] * 80.0;
	nearPt[2] = botEye[2] + fwd[2] * 80.0;

	TR_TraceRayFilter(botEye, nearPt, MASK_SHOT, RayType_EndPoint, BotAI_TraceFilter_NoSelf, bot);
	if (TR_DidHit()) return false;

	outAng[0]     = eyePitch;
	outAng[1]     = yaw;
	outAng[2]     = 0.0;
	outFlightTime = flightTime;
	return true;
}

// Live 2-iteration flight-time Tank Molotov predictor: recalculates EXACT floor impact point right in front of the moving Tank's feet!
bool Horde_ComputeLiveTankMolotov(int bot, int tank, float outThrowAng[3], float outPredPos[3])
{
	if (tank <= 0 || tank > MaxClients || !IsClientInGame(tank) || !IsPlayerAlive(tank)) return false;
	if (GetClientTeam(tank) != TEAM_INFECTED || GetEntProp(tank, Prop_Send, "m_zombieClass") != ZOMBIE_TANK) return false;
	if ((GetEntityFlags(tank) & FL_ONFIRE) != 0) return false;

	float botPos[3], botEye[3], tankPos[3], tankVel[3], tankChest[3];
	GetClientAbsOrigin(bot, botPos);
	GetClientEyePosition(bot, botEye);
	GetClientAbsOrigin(tank, tankPos);
	GetEntPropVector(tank, Prop_Data, "m_vecVelocity", tankVel);

	float rawDist = GetVectorDistance(botPos, tankPos);
	if (rawDist < 195.0 || rawDist > 760.0) return false;

	tankChest = tankPos;
	tankChest[2] += 48.0;
	if (!BotAI_HasSightLOS(bot, botEye, tankChest, tank)) return false;

	// 2-pass fixed-point prediction using the ACTUAL solved flight time (no stale 0.85s deploy error!)
	float estFlight = rawDist / 720.0;
	float aimPos[3], throwAng[3];

	for (int iter = 0; iter < 2; iter++)
	{
		float leadTime = estFlight * 0.85;
		float leadX = tankVel[0] * leadTime;
		float leadY = tankVel[1] * leadTime;
		float leadLen = SquareRoot(leadX * leadX + leadY * leadY);
		if (leadLen > 145.0)
		{
			leadX = (leadX / leadLen) * 145.0;
			leadY = (leadY / leadLen) * 145.0;
		}

		aimPos[0] = tankPos[0] + leadX;
		aimPos[1] = tankPos[1] + leadY;
		aimPos[2] = tankPos[2];

		// Snap predicted point to real floor under Tank's path (including solid bridges/props)
		float flStart[3], flEnd[3];
		flStart = aimPos; flStart[2] += 48.0;
		flEnd   = aimPos; flEnd[2]   -= 140.0;
		TR_TraceRayFilter(flStart, flEnd, MASK_SOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, tank);
		if (TR_DidHit()) TR_GetEndPosition(aimPos);

		float predDist = GetVectorDistance(botPos, aimPos);
		if (predDist < 195.0 || predDist > 740.0) return false;

		if (!Horde_ComputeSafeThrowAngles(bot, botEye, aimPos, throwAng, estFlight))
		{
			return false;
		}
	}

	// Never ignite a teammate or calm Witch!
	if (BotAI_IsAnySurvivorCloseTo(aimPos, 190.0)) return false;
	if (Witch_WouldBlastDisturbCalm(aimPos, 260.0)) return false;

	outThrowAng = throwAng;
	outPredPos  = aimPos;
	return true;
}

#define HORDE_MAX_CLUSTERS 4

// Pre-computes up to 4 distinct densest incoming horde clusters ONCE per tick (avoids repeating O(N^2) per bot!)
int Horde_BuildClusters(const float ciPos[HORDE_MAX_CI][3], const float ciVel[HORDE_MAX_CI][3], const bool ciRush[HORDE_MAX_CI], int ciCount,
	int trappedClient, int pendingMob,
	float outCenter[HORDE_MAX_CLUSTERS][3], float outVel[HORDE_MAX_CLUSTERS][3], int outSize[HORDE_MAX_CLUSTERS])
{
	int minCluster = (trappedClient > 0 || pendingMob >= 10) ? 3 : 4;
	int foundCount = 0;

	bool used[HORDE_MAX_CI];
	for (int i = 0; i < ciCount; i++) used[i] = false;

	for (int pass = 0; pass < HORDE_MAX_CLUSTERS; pass++)
	{
		int bestCnt = minCluster - 1;
		float bestCenter[3], bestVel[3];
		int bestSeed = -1;

		for (int i = 0; i < ciCount; i++)
		{
			if (used[i] || (!ciRush[i] && trappedClient <= 0)) continue;

			int clusterCnt = 0;
			float sumPos[3] = { 0.0, 0.0, 0.0 };
			float sumVel[3] = { 0.0, 0.0, 0.0 };

			for (int j = 0; j < ciCount; j++)
			{
				if (used[j] || (!ciRush[j] && trappedClient <= 0)) continue;
				if (GetVectorDistance(ciPos[i], ciPos[j], true) <= 48400.0) // 220^2
				{
					clusterCnt++;
					sumPos[0] += ciPos[j][0];
					sumPos[1] += ciPos[j][1];
					sumPos[2] += ciPos[j][2];
					sumVel[0] += ciVel[j][0];
					sumVel[1] += ciVel[j][1];
				}
			}

			if (clusterCnt > bestCnt)
			{
				bestCnt  = clusterCnt;
				bestSeed = i;
				float inv = 1.0 / float(clusterCnt);
				bestCenter[0] = sumPos[0] * inv;
				bestCenter[1] = sumPos[1] * inv;
				bestCenter[2] = sumPos[2] * inv;
				bestVel[0]    = sumVel[0] * inv;
				bestVel[1]    = sumVel[1] * inv;
				bestVel[2]    = 0.0;
			}
		}

		if (bestSeed == -1) break;

		outCenter[foundCount] = bestCenter;
		outVel[foundCount]    = bestVel;
		outSize[foundCount]   = bestCnt;
		foundCount++;

		// Mark commons belonging to this cluster so subsequent passes find distinct secondary clusters
		for (int j = 0; j < ciCount; j++)
		{
			if (!used[j] && GetVectorDistance(bestCenter, ciPos[j], true) <= 48400.0)
			{
				used[j] = true;
			}
		}
	}

	return foundCount;
}

// Predicts where the horde is spawning / pouring in from so grenades burn the choke or lure the entire stream!
bool Horde_PredictThrowTarget(int bot, const float botPos[3], const float botEye[3], int grenType,
	const float clCenter[HORDE_MAX_CLUSTERS][3], const float clVel[HORDE_MAX_CLUSTERS][3], const int clSize[HORDE_MAX_CLUSTERS], int clCount,
	int trappedClient, float outTargetPos[3], float outThrowAng[3])
{
	if (clCount <= 0) return false;
	if (grenType == GREN_MOLO && Horde_HasMolotovInFlight()) return false;

	float trappedPos[3];
	if (trappedClient > 0) GetClientAbsOrigin(trappedClient, trappedPos);

	// Sort clusters by priority score descending and try EVERY valid cluster in order!
	int order[HORDE_MAX_CLUSTERS];
	float scores[HORDE_MAX_CLUSTERS];
	int candCnt = 0;

	for (int k = 0; k < clCount; k++)
	{
		float dBot = GetVectorDistance(botPos, clCenter[k]);
		if (dBot < 160.0 || dBot > 980.0) continue;

		float score = float(clSize[k]) * 140.0;
		if (dBot >= 260.0 && dBot <= 720.0) score += 220.0;
		else score -= FloatAbs(dBot - 480.0) * 0.45;

		if (trappedClient > 0)
		{
			float dTrap = GetVectorDistance(clCenter[k], trappedPos);
			if (dTrap <= 360.0) score += (360.0 - dTrap) * 0.9;
		}

		order[candCnt]  = k;
		scores[candCnt] = score;
		candCnt++;
	}

	if (candCnt <= 0) return false;

	for (int i = 0; i < candCnt - 1; i++)
	{
		for (int j = i + 1; j < candCnt; j++)
		{
			if (scores[j] > scores[i])
			{
				float ts = scores[i]; scores[i] = scores[j]; scores[j] = ts;
				int ti   = order[i];  order[i]  = order[j];  order[j]  = ti;
			}
		}
	}

	float bestCenter[3], bestVel[3], aimPos[3], flStart[3], flEnd[3];
	for (int idx = 0; idx < candCnt; idx++)
	{
		int k = order[idx];
		bestCenter = clCenter[k];
		bestVel    = clVel[k];
		aimPos     = bestCenter;

		// Direction FROM bot TO horde cluster (points back toward where the horde is spawning from!)
		float awayX = bestCenter[0] - botPos[0];
		float awayY = bestCenter[1] - botPos[1];
		float awayLen = SquareRoot(awayX * awayX + awayY * awayY);
		if (awayLen > 1.0)
		{
			awayX /= awayLen;
			awayY /= awayLen;
		}

		if (grenType == GREN_MOLO)
		{
			float leadX = bestVel[0] * 0.45;
			float leadY = bestVel[1] * 0.45;
			float leadLen = SquareRoot(leadX * leadX + leadY * leadY);
			if (leadLen > 110.0)
			{
				leadX = (leadX / leadLen) * 110.0;
				leadY = (leadY / leadLen) * 110.0;
			}

			aimPos[0] = bestCenter[0] + leadX;
			aimPos[1] = bestCenter[1] + leadY;

			if (BotAI_IsAnySurvivorCloseTo(aimPos, 250.0))
			{
				aimPos[0] = bestCenter[0] + awayX * 130.0;
				aimPos[1] = bestCenter[1] + awayY * 130.0;
			}
		}
		else if (grenType == GREN_BILE)
		{
			aimPos[0] = bestCenter[0] + awayX * 150.0;
			aimPos[1] = bestCenter[1] + awayY * 150.0;

			if (BotAI_IsAnySurvivorCloseTo(aimPos, 230.0))
			{
				aimPos[0] = bestCenter[0] + awayX * 260.0;
				aimPos[1] = bestCenter[1] + awayY * 260.0;
			}
		}
		else if (grenType == GREN_PIPE)
		{
			if (BotAI_IsAnySurvivorCloseTo(aimPos, 175.0))
			{
				aimPos[0] = bestCenter[0] + awayX * 220.0;
				aimPos[1] = bestCenter[1] + awayY * 220.0;
			}
		}

		// Snap aimPos Z down onto solid floor FIRST, then run all post-snap survivor/fire/Witch/throw-arc checks!
		flStart = aimPos; flStart[2] += 48.0;
		flEnd   = aimPos; flEnd[2]   -= 140.0;
		TR_TraceRayFilter(flStart, flEnd, MASK_SOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, bot);
		if (TR_DidHit())
		{
			TR_GetEndPosition(aimPos);
		}

		if (grenType == GREN_MOLO)
		{
			if (BotAI_IsAnySurvivorCloseTo(aimPos, 250.0)) continue;
			if (BotAI_IsHazardNear(aimPos, 40000.0, false, true)) continue;
		}
		else if (grenType == GREN_BILE)
		{
			if (BotAI_IsAnySurvivorCloseTo(aimPos, 220.0)) continue;
		}
		else if (grenType == GREN_PIPE)
		{
			if (BotAI_IsAnySurvivorCloseTo(aimPos, 160.0)) continue;
		}

		if (Witch_WouldBlastDisturbCalm(aimPos, 260.0)) continue;

		float finalDist = GetVectorDistance(botPos, aimPos);
		if (finalDist < 190.0 || finalDist > 920.0) continue;

		if (Horde_ComputeSafeThrowAngles(bot, botEye, aimPos, outThrowAng))
		{
			outTargetPos = aimPos;
			return true;
		}
	}

	return false;
}

// Actively throws ONE live-tracked ballistic Molotov at a visible, un-ignited Tank (supports multi-Tank finales)!
void Horde_TryTankMolotov(float now, const float ciPos[HORDE_MAX_CI][3], int ciCount)
{
	if (!g_bHordeGrenadeEnable || now < g_fHordeNextTankMoloTime) return;
	if (Horde_HasMolotovInFlight()) return;

	float tankPos[3], botPos[3], throwAng[3], predPos[3];

	for (int i = 1; i <= MaxClients; i++)
	{
		if (!IsClientInGame(i) || GetClientTeam(i) != TEAM_INFECTED || !IsPlayerAlive(i)) continue;
		if (L4D_IsPlayerIncapacitated(i)) continue;
		if (GetEntProp(i, Prop_Send, "m_isGhost") != 0) continue;
		if (GetEntProp(i, Prop_Send, "m_zombieClass") != ZOMBIE_TANK) continue;
		if ((GetEntityFlags(i) & FL_ONFIRE) != 0) continue; // Already burning!

		GetClientAbsOrigin(i, tankPos);
		if (BotAI_IsHazardNear(tankPos, 40000.0, false, true)) continue; // Already fire near this Tank!

		int bestBot = 0;
		float bestScore = -999999.0;
		float bestThrowAng[3];

		for (int bot = 1; bot <= MaxClients; bot++)
		{
			if (!Horde_IsBotFreeToThrow(bot)) continue;
			if (Horde_GetBotGrenadeType(bot) != GREN_MOLO) continue;

			GetClientAbsOrigin(bot, botPos);
			if (Horde_HasCollectedCommonWithin(botPos, 7225.0, ciPos, ciCount)) continue; // 85u point-blank zombie
			if (!Horde_ComputeLiveTankMolotov(bot, i, throwAng, predPos)) continue;

			float dist = GetVectorDistance(botPos, predPos);
			float score = 500.0 - FloatAbs(dist - 400.0) * 0.45;
			if (score > bestScore)
			{
				bestScore    = score;
				bestBot      = bot;
				bestThrowAng = throwAng;
			}
		}

		if (bestBot > 0)
		{
			g_bHordeThrowing[bestBot]       = true;
			g_fHordeThrowStart[bestBot]     = now;
			g_fHordeThrowLastTrack[bestBot] = now + 0.07;
			g_iHordeThrowType[bestBot]      = GREN_MOLO;
			g_iHordeThrowTargetRef[bestBot] = EntIndexToEntRef(i); // Track Tank LIVE up to release frame!
			g_fHordeThrowAng[bestBot]       = bestThrowAng;
			g_bHordeThrowReleased[bestBot]  = false;
			g_fHordeNextTankMoloTime        = now + 6.5;
			if (g_fHordeNextGrenadeTime < now + 4.0) g_fHordeNextGrenadeTime = now + 4.0;

			g_bHordeBotStrafe[bestBot] = false;
			if (g_bHordeBotMoving[bestBot])
			{
				g_bHordeBotMoving[bestBot] = false;
				BotAI_SafeResetBotMove(bestBot, MOD_HORDE_HOLD);
			}
			FakeClientCommand(bestBot, "use weapon_molotov");
			return;
		}
	}
}

void Horde_TryPredictiveGrenade(float now, const float ciPos[HORDE_MAX_CI][3], const float ciVel[HORDE_MAX_CI][3],
	const bool ciRush[HORDE_MAX_CI], int ciCount, int rushCount, int pendingMob, bool anyBiled, int trappedClient)
{
	if (!g_bHordeGrenadeEnable || now < g_fHordeNextGrenadeTime) return;
	if (!g_bHordeActive && trappedClient <= 0) return;
	if (Horde_HasActiveDistractionGrenade()) return;

	bool reserveMolo = Horde_ShouldReserveMolotovForTank();

	// If no teammate is trapped, wait 1.4s after horde start so the horde spawn stream reveals its direction!
	if (trappedClient <= 0)
	{
		if ((now - g_fHordeStartTime) < 1.4) return;
		bool enoughMob = (rushCount >= g_iHordeGrenadeMinMob
			|| (pendingMob >= 10 && rushCount >= 4)
			|| (anyBiled && rushCount >= 5));
		if (!enoughMob) return;
	}

	// Pre-check whether any free bot even has an eligible grenade before running O(N^2) clustering!
	bool anyCandidateBot = false;
	for (int bot = 1; bot <= MaxClients; bot++)
	{
		if (!Horde_IsBotFreeToThrow(bot)) continue;
		int gType = Horde_GetBotGrenadeType(bot);
		if (gType == GREN_NONE || (gType == GREN_MOLO && reserveMolo)) continue;
		anyCandidateBot = true;
		break;
	}
	if (!anyCandidateBot) return;

	// Build top-K horde clusters ONCE for all candidate bots!
	float clCenter[HORDE_MAX_CLUSTERS][3], clVel[HORDE_MAX_CLUSTERS][3];
	int clSize[HORDE_MAX_CLUSTERS];
	int clCount = Horde_BuildClusters(ciPos, ciVel, ciRush, ciCount, trappedClient, pendingMob, clCenter, clVel, clSize);
	if (clCount <= 0) return;

	int bestBot = 0;
	int bestGrenType = GREN_NONE;
	float bestBotScore = -999999.0;
	float bestThrowAng[3];

	float botPos[3], botEye[3], targetPos[3], throwAng[3];

	for (int bot = 1; bot <= MaxClients; bot++)
	{
		if (!Horde_IsBotFreeToThrow(bot)) continue;

		int gType = Horde_GetBotGrenadeType(bot);
		if (gType == GREN_NONE) continue;
		if (gType == GREN_MOLO && reserveMolo) continue; // Save Molotov for Tank!

		GetClientAbsOrigin(bot, botPos);
		GetClientEyePosition(bot, botEye);

		// Don't switch to grenade if a zombie is literally slapping the bot's face right now
		if (Horde_HasCollectedCommonWithin(botPos, 8100.0, ciPos, ciCount)) continue; // 90^2

		if (!Horde_PredictThrowTarget(bot, botPos, botEye, gType, clCenter, clVel, clSize, clCount, trappedClient, targetPos, throwAng))
		{
			continue;
		}
		if (Witch_WouldBlastDisturbCalm(targetPos, 260.0)) continue; // Never startle a calm Witch with a grenade!

		float prioScore = 0.0;
		if (trappedClient > 0 || anyBiled)
		{
			// Rescuing trapped / biled teammate: Pipe Bomb > Bile Jar > safe-choke Molotov
			if (gType == GREN_PIPE)      prioScore = 300.0;
			else if (gType == GREN_BILE) prioScore = 220.0;
			else                         prioScore = 100.0;
		}
		else
		{
			// Incoming horde wave: Molotov (burn spawn choke!) > Pipe Bomb > Bile Jar
			if (gType == GREN_MOLO)      prioScore = 300.0;
			else if (gType == GREN_PIPE) prioScore = 220.0;
			else                         prioScore = 180.0;
		}

		float dist = GetVectorDistance(botPos, targetPos);
		prioScore -= FloatAbs(dist - 460.0) * 0.2;

		if (prioScore > bestBotScore)
		{
			bestBotScore = prioScore;
			bestBot      = bot;
			bestGrenType = gType;
			bestThrowAng = throwAng;
		}
	}

	if (bestBot > 0)
	{
		g_bHordeThrowing[bestBot]       = true;
		g_fHordeThrowStart[bestBot]     = now;
		g_iHordeThrowType[bestBot]      = bestGrenType;
		g_iHordeThrowTargetRef[bestBot] = INVALID_ENT_REFERENCE;
		g_fHordeThrowAng[bestBot]       = bestThrowAng;
		g_bHordeThrowReleased[bestBot]  = false;
		g_fHordeNextGrenadeTime        = now + g_fHordeGrenadeCD;

		// Release movement overrides while throwing
		g_bHordeBotStrafe[bestBot] = false;
		if (g_bHordeBotMoving[bestBot])
		{
			g_bHordeBotMoving[bestBot] = false;
			BotAI_SafeResetBotMove(bestBot, MOD_HORDE_HOLD);
		}

		if (bestGrenType == GREN_MOLO)      FakeClientCommand(bestBot, "use weapon_molotov");
		else if (bestGrenType == GREN_PIPE) FakeClientCommand(bestBot, "use weapon_pipe_bomb");
		else if (bestGrenType == GREN_BILE) FakeClientCommand(bestBot, "use weapon_vomitjar");
	}
}

// ====================================================================================================
// Smart Horde Defensive Positioning (Strictly Follows Human Player's Position!):
//   - Human in room / by wall / in corner / behind solid cover -> bots hug THAT SAME wall/corner right beside human!
//   - Human in open ground -> bots NEVER run off to hunt cover; they defend right around human in !formation!
//   - All-bot team (0 alive humans) -> bot leader picks a nearby room/wall corner within 280u.
// ====================================================================================================

bool Horde_IsPosUnderCeiling(int ignoreClient, const float pos[3])
{
	float s[3], e[3];
	s = pos; s[2] += 42.0;
	e = pos; e[2] += 225.0;

	TR_TraceRayFilter(s, e, MASK_SOLID_BRUSHONLY, RayType_EndPoint, BotAI_TraceFilter_WorldOnly, ignoreClient);
	return TR_DidHit();
}

// Evaluates ONLY the terrain immediately around candPos (i.e. right where the human player stands!)
bool Horde_EvaluateSpotGeometry(int leader, const float candPos[3], float wallCheckDist,
	float outHoldPos[3], float &outWatchYaw, float &outWallYaw, bool &outIsIndoor, float &outScore)
{
	outScore    = -999999.0;
	outIsIndoor = false;

	Address area = L4D_GetNearestNavArea(candPos, 120.0, true, false, false, TEAM_SURVIVOR);
	if (area != Address_Null && Hazard_IsNavAreaDamaging(area)) return false;

	float probe[3];
	probe[0] = candPos[0];
	probe[1] = candPos[1];
	probe[2] = candPos[2] + 42.0;

	float rayLen = wallCheckDist + 15.0;
	float closeLim = wallCheckDist * 0.80;

	// 8 radial rays (every 45 deg) checking walls, closed doors, trucks, containers & solid cover around human's spot
	float hitDist[8];
	bool blocked[8];
	float rayEnd[3];

	for (int d = 0; d < 8; d++)
	{
		float rad = DegToRad(float(d) * 45.0);
		rayEnd[0] = probe[0] + Cosine(rad) * rayLen;
		rayEnd[1] = probe[1] + Sine(rad) * rayLen;
		rayEnd[2] = probe[2];

		TR_TraceRayFilter(probe, rayEnd, MASK_SOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, leader);
		if (TR_DidHit())
		{
			hitDist[d] = TR_GetFraction() * rayLen;
			blocked[d] = (hitDist[d] <= wallCheckDist);
		}
		else
		{
			hitDist[d] = rayLen;
			blocked[d] = false;
		}
	}

	// Find longest contiguous arc of blocked wall directions (with circular wrap-around!)
	int maxWallArc = 0;
	int bestArcStart = 0;
	for (int start = 0; start < 8; start++)
	{
		if (!blocked[start]) continue;
		int prev = (start + 7) % 8;
		if (blocked[prev] && start != 0) continue;

		int len = 0;
		while (len < 8 && blocked[(start + len) % 8]) len++;
		if (len > maxWallArc)
		{
			maxWallArc = len;
			bestArcStart = start;
		}
	}

	// Need at least 3 contiguous blocked rays (~135 deg wall/corner backing) and 1~2 open firing directions!
	if (maxWallArc < 3 || maxWallArc >= 8) return false;

	int openGaps = 0;
	for (int d = 0; d < 8; d++)
	{
		if (!blocked[d] && blocked[(d + 7) % 8]) openGaps++;
	}
	if (openGaps < 1 || openGaps > 2) return false;

	int closeWallHits = 0;
	for (int k = 0; k < maxWallArc; k++)
	{
		if (hitDist[(bestArcStart + k) % 8] <= closeLim) closeWallHits++;
	}
	if (closeWallHits < 2) return false;

	bool hasCeiling = Horde_IsPosUnderCeiling(leader, candPos);

	float wallMidDeg = BotAI_NormalizeAngle((float(bestArcStart) + float(maxWallArc - 1) * 0.5) * 45.0);
	outWallYaw = wallMidDeg;

	// Average vector of all open directions so bots naturally face the 1~2 open entries/doorways!
	float openSumX = 0.0, openSumY = 0.0;
	for (int d = 0; d < 8; d++)
	{
		if (!blocked[d])
		{
			float rad = DegToRad(float(d) * 45.0);
			openSumX += Cosine(rad);
			openSumY += Sine(rad);
		}
	}

	if (SquareRoot(openSumX * openSumX + openSumY * openSumY) > 0.1)
	{
		float openDir[3], openAng[3];
		openDir[0] = openSumX;
		openDir[1] = openSumY;
		openDir[2] = 0.0;
		GetVectorAngles(openDir, openAng);
		outWatchYaw = openAng[1];
	}
	else
	{
		outWatchYaw = BotAI_NormalizeAngle(wallMidDeg + 180.0);
	}

	// Wall-hug snap right behind the human's spot (~32u off wall, capped <= 115u from human so bots NEVER stray far!)
	float holdPos[3];
	holdPos = candPos;

	float wallRad = DegToRad(wallMidDeg);
	float wallEnd[3];
	wallEnd[0] = probe[0] + Cosine(wallRad) * wallCheckDist;
	wallEnd[1] = probe[1] + Sine(wallRad) * wallCheckDist;
	wallEnd[2] = probe[2];

	TR_TraceRayFilter(probe, wallEnd, MASK_SOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, leader);
	if (TR_DidHit())
	{
		float wDist = TR_GetFraction() * wallCheckDist;
		if (wDist > 36.0)
		{
			float slide = wDist - 32.0;
			if (slide > 115.0) slide = 115.0;
			holdPos[0] = candPos[0] + Cosine(wallRad) * slide;
			holdPos[1] = candPos[1] + Sine(wallRad) * slide;
		}
	}

	// Verify solid walkable floor under snapped wall-hug position
	float fStart[3], fEnd[3];
	fStart = holdPos; fStart[2] += 36.0;
	fEnd   = holdPos; fEnd[2]   -= 64.0;
	TR_TraceRayFilter(fStart, fEnd, MASK_PLAYERSOLID_BRUSHONLY, RayType_EndPoint, BotAI_TraceFilter_WorldOnly, leader);
	bool hasFloor = TR_DidHit();
	if (hasFloor) TR_GetEndPosition(holdPos);
	if (!hasFloor || !BotAI_IsPointOnWalkableNav(holdPos, 44.0, 6.0, true)) holdPos = candPos;

	if (BotAI_IsHazardNear(holdPos, 22500.0)) return false;

	Address holdArea = L4D_GetNearestNavArea(holdPos, 80.0, true, false, false, TEAM_SURVIVOR);
	if (holdArea != Address_Null && Hazard_IsNavAreaDamaging(holdArea)) return false;

	outIsIndoor = (hasCeiling && maxWallArc >= 4);
	outHoldPos  = holdPos;
	outScore    = (outIsIndoor ? 1050.0 : 750.0) + float(maxWallArc) * 100.0 + ((openGaps == 1) ? 250.0 : 100.0);
	return true;
}

// Human-anchored evaluation: NEVER runs off to find another room! Defends RIGHT AT the human player's chosen spot!
bool Horde_EvaluateHumanHold(int human, float outAnchor[3], float &outWatchYaw, bool &outIsIndoor)
{
	float humanPos[3], humanEye[3], humanVel[3];
	GetClientAbsOrigin(human, humanPos);
	GetClientEyePosition(human, humanEye);
	GetEntPropVector(human, Prop_Data, "m_vecVelocity", humanVel);

	// If human is actively sprinting/relocating (>145 u/s), keep normal formation following until human settles!
	float speedXY = SquareRoot(humanVel[0] * humanVel[0] + humanVel[1] * humanVel[1]);
	if (speedXY > 145.0) return false;

	float holdPos[3], watchYaw, wallYaw, score;
	bool isIndoor;
	if (!Horde_EvaluateSpotGeometry(human, humanPos, g_fHordeSearchRange, holdPos, watchYaw, wallYaw, isIndoor, score))
	{
		return false; // Human is in open ground -> keep tactical !formation around human!
	}

	// Ensure wall anchor is on the SAME side of walls / inside the SAME room as the human!
	float holdEye[3];
	holdEye = holdPos; holdEye[2] += 42.0;
	if (!BotAI_HasSightLOS(human, humanEye, holdEye, -1))
	{
		holdPos = humanPos;
	}

	outAnchor   = holdPos;
	outWatchYaw = watchYaw;
	outIsIndoor = isIndoor;
	return true;
}

// All-bot team fallback ONLY (when zero alive human players exist): bot leader finds nearby room/wall within 280u
bool Horde_FindBestCoverForAllBotTeam(int botLeader, float outAnchor[3], float &outWatchYaw, bool &outIsIndoor)
{
	float leaderPos[3];
	GetClientAbsOrigin(botLeader, leaderPos);

	Address startArea = L4D_GetNearestNavArea(leaderPos, 200.0, true, false, false, TEAM_SURVIVOR);
	if (startArea == Address_Null) return false;

	if (g_hHordeBfsAdj == null) g_hHordeBfsAdj = new ArrayList();

	const int MAX_DEPTH   = 5;
	const int MAX_VISITED = 28;
	Address qArea[MAX_VISITED];
	int     qDepth[MAX_VISITED];
	Address visited[MAX_VISITED];

	qArea[0]   = startArea;
	qDepth[0]  = 0;
	visited[0] = startArea;
	int qTail  = 1;
	int vCount = 1;

	bool found = false;
	float bestScore = 720.0;
	float bestPos[3], bestYaw = 0.0;
	bool bestIndoor = false;
	int head = 0;

	while (head < qTail)
	{
		Address curArea = qArea[head];
		int depth       = qDepth[head];
		head++;

		if (!L4D_NavArea_IsBlocked(curArea, TEAM_SURVIVOR, false))
		{
			float areaPos[3];
			L4D_GetNavAreaCenter(curArea, areaPos);

			float distL = GetVectorDistance(leaderPos, areaPos);
			if (FloatAbs(areaPos[2] - leaderPos[2]) <= 96.0 && distL <= 280.0)
			{
				float holdPos[3], watchYaw, wallYaw, score;
				bool isIndoor;
				if (Horde_EvaluateSpotGeometry(botLeader, areaPos, 130.0, holdPos, watchYaw, wallYaw, isIndoor, score))
				{
					score -= distL * 1.1;
					if (score > bestScore)
					{
						bestScore  = score;
						bestPos    = holdPos;
						bestYaw    = watchYaw;
						bestIndoor = isIndoor;
						found      = true;
					}
				}
			}
		}

		if (depth >= MAX_DEPTH || vCount >= MAX_VISITED) continue;

		for (int dir = 0; dir < 4; dir++)
		{
			g_hHordeBfsAdj.Clear();
			L4D_NavArea_GetAdjacentAreas(curArea, dir, g_hHordeBfsAdj);

			int cnt = g_hHordeBfsAdj.Length;
			for (int k = 0; k < cnt; k++)
			{
				Address nextArea = g_hHordeBfsAdj.Get(k);
				if (nextArea == Address_Null) continue;

				bool dup = false;
				for (int v = 0; v < vCount; v++)
				{
					if (visited[v] == nextArea) { dup = true; break; }
				}
				if (dup || L4D_NavArea_IsBlocked(nextArea, TEAM_SURVIVOR, false)) continue;

				visited[vCount] = nextArea;
				vCount++;
				qArea[qTail]  = nextArea;
				qDepth[qTail] = depth + 1;
				qTail++;

				if (vCount >= MAX_VISITED) break;
			}
			if (vCount >= MAX_VISITED) break;
		}
	}

	if (found)
	{
		outAnchor   = bestPos;
		outWatchYaw = bestYaw;
		outIsIndoor = bestIndoor;
		return true;
	}
	return false;
}

// Places bots cleanly on the left/right flanks of the human along the SAME wall/corner (never crowding on top of human!)
void Horde_ComputeBotWallSlot(int leader, const float anchor[3], float watchYaw, int slotIdx, bool isHumanLeader, float outPos[3])
{
	float leaderPos[3], leaderEye[3];
	GetClientAbsOrigin(leader, leaderPos);
	GetClientEyePosition(leader, leaderEye);

	// Skip offset 0 when following a human so bots flank left/right along the wall instead of clipping into the player!
	static const float humanOffsets[6] = { 48.0, -48.0, 92.0, -92.0, 132.0, -132.0 };
	static const float botOffsets[7]   = { 0.0, 44.0, -44.0, 88.0, -88.0, 128.0, -128.0 };

	float off = isHumanLeader
		? ((slotIdx < 6) ? humanOffsets[slotIdx] : 48.0)
		: ((slotIdx < 7) ? botOffsets[slotIdx] : 0.0);

	outPos = anchor;
	if (FloatAbs(off) < 1.0) return;

	float tangRad = DegToRad(BotAI_NormalizeAngle(watchYaw + 90.0));
	float fwdRad  = DegToRad(watchYaw);
	float desired[3];
	desired[0] = anchor[0] + Cosine(tangRad) * off;
	desired[1] = anchor[1] + Sine(tangRad) * off;
	desired[2] = anchor[2];

	float s[3], e[3];
	s = anchor;  s[2] += 36.0;
	e = desired; e[2] += 36.0;

	TR_TraceRayFilter(s, e, MASK_SOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, leader);
	if (TR_DidHit())
	{
		float frac = TR_GetFraction();
		if (frac > 0.40)
		{
			float pull = frac * 0.72;
			desired[0] = anchor[0] + (desired[0] - anchor[0]) * pull;
			desired[1] = anchor[1] + (desired[1] - anchor[1]) * pull;
		}
		else
		{
			// Tight corner wall on this side: NEVER step forward into the human's firing arc!
			// When protecting a human, stay safely tucked near the back wall/rear flank; only step along side wall in all-bot mode.
			if (!isHumanLeader || !g_bHordeRearGuard)
			{
				float sideStep[3];
				sideStep[0] = anchor[0] + Cosine(fwdRad) * (FloatAbs(off) * 0.72);
				sideStep[1] = anchor[1] + Sine(fwdRad) * (FloatAbs(off) * 0.72);
				sideStep[2] = anchor[2];

				float se[3];
				se = sideStep; se[2] += 36.0;
				TR_TraceRayFilter(s, se, MASK_SOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, leader);
				if (!TR_DidHit()) desired = sideStep;
				else desired = anchor;
			}
			else
			{
				desired = anchor;
			}
		}
	}

	// Strict Horde Rear-Guard Check: NEVER place a wall-hold bot in front of the human's live aiming/firing cone!
	if (isHumanLeader)
	{
		if (g_bHordeRearGuard)
		{
			float hEye[3], hFwd[2], hRight[2], hSlope, along, lat;
			if (BotAI_GetHumanAimFrame(leader, hEye, hFwd, hRight, hSlope)
				&& BotAI_ProjectPointOnFrame(desired, hEye, hFwd, hRight, hSlope, along, lat)
				&& along > 14.0 && FloatAbs(lat) < 74.0)
			{
				// Relocate behind the human's aiming plane (rear-left / rear-right / direct rear)
				float sideSgn = (slotIdx % 2 == 0) ? 1.0 : -1.0;
				static const float rearBack[3] = { 76.0, 76.0, 96.0 };
				static const float rearLat[3]  = { 48.0, -48.0, 0.0 };
				bool placedRear = false;
				for (int attempt = 0; attempt < 3; attempt++)
				{
					float rCand[3];
					rCand[0] = leaderPos[0] - hFwd[0] * rearBack[attempt] + hRight[0] * (rearLat[attempt] * sideSgn);
					rCand[1] = leaderPos[1] - hFwd[1] * rearBack[attempt] + hRight[1] * (rearLat[attempt] * sideSgn);
					rCand[2] = leaderPos[2];
					if (BotAI_HasWalkableDirectPath(leader, leaderPos, rCand)
						&& !BotAI_IsHazardNear(rCand, 15625.0)
						&& !Witch_WouldBlastDisturbCalm(rCand, 220.0))
					{
						desired = rCand;
						placedRear = true;
						break;
					}
				}
				if (!placedRear)
				{
					desired = anchor;
				}
			}
		}
		BotAI_NudgeSlotOutOfHumanFireLine(leader, desired, 56.0, 300.0);
	}

	float fS[3], fE[3];
	fS = desired; fS[2] += 36.0;
	fE = desired; fE[2] -= 72.0;
	TR_TraceRayFilter(fS, fE, MASK_PLAYERSOLID_BRUSHONLY, RayType_EndPoint, BotAI_TraceFilter_WorldOnly, leader);
	bool sameFloor = false;
	if (TR_DidHit())
	{
		float flPt[3];
		TR_GetEndPosition(flPt);
		if (FloatAbs(flPt[2] - leaderPos[2]) <= 48.0)
		{
			desired[2] = flPt[2];
			sameFloor = true;
		}
	}

	float dEye[3];
	dEye = desired; dEye[2] += 36.0;
	if (!sameFloor || !BotAI_IsPointOnWalkableNav(desired, 44.0, 6.0, true) || !BotAI_HasSightLOS(leader, leaderEye, dEye, -1) || GetVectorDistance(leaderPos, desired) > 175.0
		|| BotAI_IsHazardNear(desired, 15625.0) || Witch_WouldBlastDisturbCalm(desired, 220.0))
	{
		desired = anchor;
	}

	outPos = desired;
}

void Horde_UpdateDefenseHolds(float now, const float ciPos[HORDE_MAX_CI][3], int ciCount)
{
	if (!g_bHordeDefEnable || !g_bHordeActive || !L4D_HasAnySurvivorLeftSafeArea())
	{
		Horde_ClearAllHolds(true);
		return;
	}

	// Step 1: Evaluate the exact spot where each alive human leader is standing (fast 0.55s tracking!)
	bool anyHuman = false;
	float leaderPos[3];

	for (int h = 1; h <= MaxClients; h++)
	{
		if (!BotAI_IsAliveHuman(h))
		{
			g_bHordeLeaderHasHold[h] = false;
			continue;
		}
		anyHuman = true;

		GetClientAbsOrigin(h, leaderPos);
		if (BotAI_IsInEndSafeOrEscape(h) || Horde_HasTankNear(leaderPos, 550.0))
		{
			g_bHordeLeaderHasHold[h] = false;
			continue;
		}

		bool needReeval = (now >= g_fHordeLeaderNextEval[h]
			|| GetVectorDistance(leaderPos, g_fHordeLeaderEvalPos[h]) > 45.0
			|| (g_bHordeLeaderHasHold[h] && BotAI_IsHazardNear(g_fHordeLeaderAnchor[h], 22500.0)));

		if (needReeval)
		{
			g_fHordeLeaderNextEval[h] = now + 0.55;
			g_fHordeLeaderEvalPos[h]  = leaderPos;

			float anchor[3], watchYaw;
			bool isIndoor;
			if (Horde_EvaluateHumanHold(h, anchor, watchYaw, isIndoor))
			{
				g_bHordeLeaderHasHold[h]  = true;
				g_bHordeLeaderIsIndoor[h] = isIndoor;
				g_fHordeLeaderAnchor[h]   = anchor;
				g_fHordeLeaderWatchYaw[h] = watchYaw;
			}
			else
			{
				// Human is in open ground or actively moving -> keep your tactical !formation around human!
				g_bHordeLeaderHasHold[h] = false;
			}
		}
	}

	// All-bot team fallback ONLY when zero alive human players exist
	int botLeader = 0;
	if (!anyHuman)
	{
		for (int b = 1; b <= MaxClients; b++)
		{
			if (BotAI_IsAliveBot(b) && !L4D_IsPlayerIncapacitated(b))
			{
				botLeader = b;
				break;
			}
		}
		if (botLeader > 0)
		{
			GetClientAbsOrigin(botLeader, leaderPos);
			if (!L4D_IsInLastCheckpoint(botLeader) && !Horde_HasTankNear(leaderPos, 550.0))
			{
				if (now >= g_fHordeLeaderNextEval[botLeader])
				{
					g_fHordeLeaderNextEval[botLeader] = now + 1.6;
					float anchor[3], watchYaw;
					bool isIndoor;
					if (Horde_FindBestCoverForAllBotTeam(botLeader, anchor, watchYaw, isIndoor))
					{
						g_bHordeLeaderHasHold[botLeader]  = true;
						g_bHordeLeaderIsIndoor[botLeader] = isIndoor;
						g_fHordeLeaderAnchor[botLeader]   = anchor;
						g_fHordeLeaderWatchYaw[botLeader] = watchYaw;
					}
					else g_bHordeLeaderHasHold[botLeader] = false;
				}
			}
			else g_bHordeLeaderHasHold[botLeader] = false;
		}
	}

	// Step 2: Assign wall-hugging defense slots right beside the human (or release cleanly to !formation!)
	int slotCounter[MAXPLAYERS + 1];
	float botPos[3];

	for (int bot = 1; bot <= MaxClients; bot++)
	{
		if (!BotAI_IsAliveBot(bot))
		{
			g_bHordeHoldBot[bot]   = false;
			g_bHordeBotStrafe[bot] = false;
			g_bHordeBotMoving[bot] = false;
			continue;
		}

		// Yield to higher-priority emergencies (hazard escape, pin rescue, revive, witch crown, button hold, grenade throw, door close, ladder queue/clear, end-zone entry, incap/pinned)
		if (L4D_IsPlayerIncapacitated(bot) || L4D_IsPlayerHangingFromLedge(bot) || L4D_IsPlayerPinned(bot)
			|| g_bHazardEscaping[bot] || g_bFormationRescuing[bot] || g_bTriggerActive[bot] || g_bHordeThrowing[bot]
			|| g_bDoorClosingBot[bot] || g_bLadderWaiting[bot] || g_bLadderClearing[bot] || g_bEndZoneEntering[bot]
			|| g_bReviveGoing[bot] || g_bWitchCrowning[bot] || g_bBotHealChanneled[bot] || g_bBotJumping[bot]
			|| GetEntPropEnt(bot, Prop_Send, "m_reviveTarget") > 0 || GetEntProp(bot, Prop_Send, "m_iCurrentUseAction") != 0)
		{
			if ((g_bLadderWaiting[bot] || g_bLadderClearing[bot] || g_bEndZoneEntering[bot] || g_bReviveGoing[bot] || g_bWitchCrowning[bot] || g_bBotHealChanneled[bot] || g_bBotJumping[bot]) && g_bHordeBotMoving[bot])
			{
				BotAI_SafeResetBotMove(bot, MOD_HORDE_HOLD);
			}
			g_bHordeHoldBot[bot]   = false;
			g_bHordeBotStrafe[bot] = false;
			g_bHordeBotMoving[bot] = false;
			continue;
		}

		int leader = anyHuman ? g_iFormationLeader[bot] : botLeader;
		if (leader <= 0 || !g_bHordeLeaderHasHold[leader])
		{
			// Open area or human moving -> cleanly release back to tactical !formation!
			if (g_bHordeBotMoving[bot])
			{
				g_bHordeBotMoving[bot] = false;
				BotAI_SafeResetBotMove(bot, MOD_HORDE_HOLD);
			}
			g_bHordeHoldBot[bot]   = false;
			g_bHordeBotStrafe[bot] = false;
			continue;
		}

		int sIdx = slotCounter[leader]++;
		float slotPos[3];
		Horde_ComputeBotWallSlot(leader, g_fHordeLeaderAnchor[leader], g_fHordeLeaderWatchYaw[leader], sIdx, anyHuman, slotPos);

		g_bHordeHoldBot[bot]     = true;
		g_fHordeBotSlotPos[bot]  = slotPos;
		g_fHordeBotWatchYaw[bot] = g_fHordeLeaderWatchYaw[leader];

		GetClientAbsOrigin(bot, botPos);
		float distXY = BotAI_GetDistXY(botPos, slotPos);
		float dz     = FloatAbs(slotPos[2] - botPos[2]);

		if (distXY <= 42.0 && dz <= 48.0)
		{
			// Already settled with back against wall/corner!
			g_bHordeBotStrafe[bot] = false;
			if (g_bHordeBotMoving[bot])
			{
				g_bHordeBotMoving[bot] = false;
				BotAI_SafeResetBotMove(bot, MOD_HORDE_HOLD);
			}
			continue;
		}

		bool directPath = (!g_bElevClimbing[bot] && distXY <= 260.0 && dz <= 22.0 && BotAI_HasWalkableDirectPath(bot, botPos, slotPos));

		if (directPath)
		{
			// Combat-safe smooth backpedal/strafe into the wall/corner (keeps shooting & shoving uninterrupted!)
			if (g_bHordeBotMoving[bot])
			{
				g_bHordeBotMoving[bot] = false;
				BotAI_SafeResetBotMove(bot, MOD_HORDE_HOLD);
			}
			g_bHordeBotStrafe[bot] = true;
		}
		else
		{
			// Around a doorway/corner or climbing stairs onto the human's platform:
			// When on a different floor (dz >= 64), push aggressively up the stairs while shooting unless zombie literally slapping face (<72u)!
			g_bHordeBotStrafe[bot] = false;
			float pbSqr = (dz >= 64.0) ? 5184.0 : 11025.0; // 72^2 on stairs vs 105^2 on same floor
			bool pointBlank = Horde_HasCollectedCommonWithin(botPos, pbSqr, ciPos, ciCount);
			if (pointBlank)
			{
				if (g_bHordeBotMoving[bot])
				{
					g_bHordeBotMoving[bot] = false;
					BotAI_SafeResetBotMove(bot, MOD_HORDE_HOLD);
				}
			}
			else if (!g_bHordeBotMoving[bot] || (now - g_fHordeBotLastMove[bot]) >= 0.95)
			{
				g_bHordeBotMoving[bot]   = true;
				g_fHordeBotLastMove[bot] = now;
				L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, slotPos);
			}
		}
	}
}

Action Horde_Timer_Tick(Handle timer)
{
	if (!g_bHordeDefEnable && !g_bHordeGrenadeEnable) return Plugin_Continue;
	if (!L4D_HasAnySurvivorLeftSafeArea())
	{
		if (g_bHordeActive) Horde_ResetAll(false);
		return Plugin_Continue;
	}

	float now = GetGameTime();

	// Collect living commons (pos, vel, mobRush flag) in a single fast pass
	float ciPos[HORDE_MAX_CI][3];
	float ciVel[HORDE_MAX_CI][3];
	bool  ciRush[HORDE_MAX_CI];
	int ciCount = 0;
	int rushCount = 0;

	int ci = -1;
	while ((ci = FindEntityByClassname(ci, "infected")) != -1 && ciCount < HORDE_MAX_CI)
	{
		if (!IsValidEntity(ci)) continue;
		if (GetEntProp(ci, Prop_Data, "m_lifeState") != 0 || GetEntProp(ci, Prop_Data, "m_iHealth") <= 0) continue;

		GetEntPropVector(ci, Prop_Send, "m_vecOrigin", ciPos[ciCount]);
		if (HasEntProp(ci, Prop_Data, "m_vecAbsVelocity"))
			GetEntPropVector(ci, Prop_Data, "m_vecAbsVelocity", ciVel[ciCount]);
		else
		{
			ciVel[ciCount][0] = 0.0;
			ciVel[ciCount][1] = 0.0;
			ciVel[ciCount][2] = 0.0;
		}

		bool isRush = false;
		if (HasEntProp(ci, Prop_Send, "m_mobRush"))
			isRush = (GetEntProp(ci, Prop_Send, "m_mobRush") != 0);
		else if (HasEntProp(ci, Prop_Data, "m_mobRush"))
			isRush = (GetEntProp(ci, Prop_Data, "m_mobRush") != 0);

		if (!isRush)
		{
			float spdXY = SquareRoot(ciVel[ciCount][0] * ciVel[ciCount][0] + ciVel[ciCount][1] * ciVel[ciCount][1]);
			if (spdXY >= 135.0) isRush = true;
		}

		ciRush[ciCount] = isRush;
		if (isRush) rushCount++;
		ciCount++;
	}

	int pendingMob = L4D2Direct_GetPendingMobCount();

	// Check if any survivor is Boomer-biled OR trapped/surrounded by a swarm of commons!
	bool anyBiled = false;
	int trappedClient = 0;
	int worstSwarm = 0;
	float sPos[3];

	for (int s = 1; s <= MaxClients; s++)
	{
		if (!IsClientInGame(s) || GetClientTeam(s) != TEAM_SURVIVOR || !IsPlayerAlive(s)) continue;
		if (g_bPlayerBiled[s]) anyBiled = true;

		GetClientAbsOrigin(s, sPos);
		bool vulnerable = (g_bPlayerBiled[s] || L4D_IsPlayerIncapacitated(s) || L4D_IsPlayerPinned(s)
			|| BotAI_IsTeammateChannelingVIP(s) || BotAI_IsTeammateReloading(s));

		int nearCnt = 0;
		float radSqr = vulnerable ? 32400.0 : 36100.0; // 180^2 or 190^2
		for (int c = 0; c < ciCount; c++)
		{
			if (GetVectorDistance(sPos, ciPos[c], true) <= radSqr) nearCnt++;
		}

		int thresh = vulnerable ? 5 : 7;
		if (nearCnt >= thresh && nearCnt > worstSwarm)
		{
			worstSwarm = nearCnt;
			trappedClient = s;
		}
	}

	// Update global horde active state
	if (pendingMob >= 6 || rushCount >= 8 || anyBiled)
	{
		if (!g_bHordeActive)
		{
			g_bHordeActive    = true;
			g_fHordeStartTime = now;
		}
		if ((now + 7.5) > g_fHordeActiveUntil) g_fHordeActiveUntil = now + 7.5;
	}
	else if (g_bHordeActive && now >= g_fHordeActiveUntil && pendingMob == 0 && rushCount < 5 && !anyBiled && trappedClient <= 0)
	{
		g_bHordeActive = false;
		Horde_ClearAllHolds(true);
	}

	// 0. Priority Anti-Tank Molotov (ignites visible un-burned Tank immediately, even outside a horde!)
	Horde_TryTankMolotov(now, ciPos, ciCount);

	// 1. Smart Predictive Grenade Throwing (ONLY during horde or when teammate is trapped; Molotovs reserved if Tank not yet dead!)
	Horde_TryPredictiveGrenade(now, ciPos, ciVel, ciRush, ciCount, rushCount, pendingMob, anyBiled, trappedClient);

	// 2. Smart Room / Wall-Corner Defense (or Open-Ground Formation fallback!)
	Horde_UpdateDefenseHolds(now, ciPos, ciCount);

	return Plugin_Continue;
}

// Helper: swap cleanly back to loaded primary gun (skips empty M60!) or slot1 secondary
void Horde_SwapBackToWeapon(int client)
{
	int wpn = GetPlayerWeaponSlot(client, 0);
	bool usePrim = false;
	if (wpn > MaxClients && IsValidEntity(wpn))
	{
		char pCls[40];
		GetEntityClassname(wpn, pCls, sizeof(pCls));
		if (strcmp(pCls, "weapon_rifle_m60") == 0)
		{
			int clip = HasEntProp(wpn, Prop_Send, "m_iClip1") ? GetEntProp(wpn, Prop_Send, "m_iClip1") : 0;
			usePrim = (clip > 0);
		}
		else
		{
			usePrim = true;
		}
	}
	if (!usePrim)
	{
		wpn = GetPlayerWeaponSlot(client, 1);
	}
	if (wpn > MaxClients && IsValidEntity(wpn))
	{
		char wCls[40];
		GetEntityClassname(wpn, wCls, sizeof(wCls));
		FakeClientCommand(client, "use %s", wCls);
	}
}

void Horde_AbortThrow(int client, bool isTankThrow, float now, bool refundCD)
{
	g_bHordeThrowing[client]       = false;
	g_bHordeThrowReleased[client]  = false;
	g_fHordeThrowLastTrack[client] = 0.0;
	g_iHordeThrowTargetRef[client] = INVALID_ENT_REFERENCE;
	if (refundCD)
	{
		if (isTankThrow)
		{
			g_fHordeNextTankMoloTime = now + 1.2;
		}
		else if (g_fHordeNextGrenadeTime > now + 1.5)
		{
			g_fHordeNextGrenadeTime = now + 1.5;
		}
	}
	Horde_SwapBackToWeapon(client);
}

// Priority 1.5 in OnPlayerRunCmd: Executes clean 2-stage live-tracked ballistic grenade throw (pin-pull -> steady release -> swap primary)
bool Horde_OnPlayerRunCmd_Throw(int client, int &buttons, float vel[3], float angles[3])
{
	if (!g_bHordeThrowing[client]) return false;

	bool isTankThrow = (g_iHordeThrowTargetRef[client] != INVALID_ENT_REFERENCE);
	float now = GetGameTime();

	if (!BotAI_IsAliveBot(client) || L4D_IsPlayerIncapacitated(client) || L4D_IsPlayerPinned(client) || L4D_IsPlayerHangingFromLedge(client)
		|| g_bHazardEscaping[client] || g_bFormationRescuing[client] || GetEntityMoveType(client) == MOVETYPE_LADDER)
	{
		Horde_AbortThrow(client, isTankThrow, now, !g_bHordeThrowReleased[client]);
		return false;
	}

	float elapsed = now - g_fHordeThrowStart[client];

	int slot2 = GetPlayerWeaponSlot(client, 2);
	bool redraw = (slot2 > MaxClients && IsValidEntity(slot2) && HasEntProp(slot2, Prop_Send, "m_bRedraw") && GetEntProp(slot2, Prop_Send, "m_bRedraw") != 0);
	if (slot2 <= MaxClients || !IsValidEntity(slot2) || redraw || elapsed >= 1.65)
	{
		// Grenade already thrown (or timed out) -> swap cleanly back to primary/secondary weapon!
		Horde_AbortThrow(client, isTankThrow, now, !g_bHordeThrowReleased[client] && slot2 > MaxClients && IsValidEntity(slot2) && !redraw);
		return false;
	}

	bool pinPulled = (HasEntProp(slot2, Prop_Send, "m_bPinPulled") && GetEntProp(slot2, Prop_Send, "m_bPinPulled") != 0);

	// Live Tank re-tracking (throttled to 0.07s during deploy, guaranteed fresh once pin is pulled right before release!)
	bool liveTankValid = true;
	if (isTankThrow && !g_bHordeThrowReleased[client])
	{
		int tankEnt = EntRefToEntIndex(g_iHordeThrowTargetRef[client]);
		if (tankEnt <= 0 || tankEnt > MaxClients || !IsClientInGame(tankEnt) || !IsPlayerAlive(tankEnt)
			|| (GetEntityFlags(tankEnt) & FL_ONFIRE) != 0)
		{
			// Tank already burning or dead -> abort cleanly without wasting the Molotov!
			Horde_AbortThrow(client, true, now, true);
			return false;
		}
		if (pinPulled || now >= g_fHordeThrowLastTrack[client])
		{
			g_fHordeThrowLastTrack[client] = now + 0.07;
			float liveAng[3], livePred[3];
			if (Horde_ComputeLiveTankMolotov(client, tankEnt, liveAng, livePred))
			{
				g_fHordeThrowAng[client] = liveAng;
			}
			else
			{
				liveTankValid = false;
				// If Tank rushed right into melee range (< 195u), abort immediately so bot kites & fights instead of self-igniting!
				float bPos[3], tPos[3];
				GetClientAbsOrigin(client, bPos);
				GetClientAbsOrigin(tankEnt, tPos);
				if (GetVectorDistance(bPos, tPos) < 195.0)
				{
					Horde_AbortThrow(client, true, now, true);
					return false;
				}
			}
		}
	}

	// Brake to standstill during throw so L4D2's +1.25 * playerVel momentum NEVER flings the Molotov sideways/behind target!
	vel[0] = 0.0;
	vel[1] = 0.0;

	// Keep aiming steadily along exact ballistic pitch/yaw (zero roll!)
	angles[0] = g_fHordeThrowAng[client][0];
	angles[1] = g_fHordeThrowAng[client][1];
	angles[2] = 0.0;
	TeleportEntity(client, NULL_VECTOR, g_fHordeThrowAng[client], NULL_VECTOR);

	int activeWpn = GetEntPropEnt(client, Prop_Send, "m_hActiveWeapon");
	if (activeWpn != slot2)
	{
		if (now >= g_fHordeThrowLastUse[client])
		{
			g_fHordeThrowLastUse[client] = now + 0.15;
			if (g_iHordeThrowType[client] == GREN_MOLO)      FakeClientCommand(client, "use weapon_molotov");
			else if (g_iHordeThrowType[client] == GREN_PIPE) FakeClientCommand(client, "use weapon_pipe_bomb");
			else if (g_iHordeThrowType[client] == GREN_BILE) FakeClientCommand(client, "use weapon_vomitjar");
		}
		buttons &= ~(IN_ATTACK | IN_ATTACK2);
		return true;
	}

	// Stage 1: Hold IN_ATTACK through deploy animation until pin is actually pulled (m_bPinPulled != 0)
	// Stage 2: Verify bot velocity settled & immediate launch path is clear (and Tank arc valid), then release IN_ATTACK!
	if (!g_bHordeThrowReleased[client])
	{
		if (pinPulled)
		{
			// Check actual physical launch ray (accounting for engine's -10 deg upward pitch offset!)
			float eyeP = g_fHordeThrowAng[client][0];
			float launchP = (eyeP >= 0.0) ? (-10.0 + eyeP * (100.0 / 90.0)) : (-10.0 + eyeP * (80.0 / 90.0));
			float launchAng[3], botEye[3], fwd[3], nearPt[3];
			launchAng[0] = launchP;
			launchAng[1] = g_fHordeThrowAng[client][1];
			launchAng[2] = 0.0;
			GetClientEyePosition(client, botEye);
			GetAngleVectors(launchAng, fwd, NULL_VECTOR, NULL_VECTOR);
			nearPt[0] = botEye[0] + fwd[0] * 80.0;
			nearPt[1] = botEye[1] + fwd[1] * 80.0;
			nearPt[2] = botEye[2] + fwd[2] * 80.0;

			TR_TraceRayFilter(botEye, nearPt, MASK_SHOT, RayType_EndPoint, BotAI_TraceFilter_NoSelf, client);
			bool pathBlocked = TR_DidHit();

			float curVel[3];
			GetEntPropVector(client, Prop_Data, "m_vecVelocity", curVel);
			bool stillSliding = ((curVel[0] * curVel[0] + curVel[1] * curVel[1]) > 3025.0 && elapsed < 1.35); // > 55 u/s

			if ((pathBlocked || !liveTankValid || stillSliding) && elapsed < 1.45)
			{
				// Hold pin briefly until movement settles & throw line/Tank solution is clear (aborts cleanly on timeout!)
				buttons |= IN_ATTACK;
				buttons &= ~IN_ATTACK2;
			}
			else if (pathBlocked || !liveTankValid)
			{
				// Still blocked or Tank angle unsafe right at timeout -> cancel throw cleanly without wasting grenade!
				Horde_AbortThrow(client, isTankThrow, now, true);
				return false;
			}
			else
			{
				g_bHordeThrowReleased[client] = true;
				buttons &= ~(IN_ATTACK | IN_ATTACK2);
			}
		}
		else if (elapsed >= 1.35)
		{
			// Never pulled pin before timeout (e.g., stagger interrupted deploy) -> abort & refund CD!
			Horde_AbortThrow(client, isTankThrow, now, true);
			return false;
		}
		else
		{
			buttons |= IN_ATTACK;
			buttons &= ~IN_ATTACK2;
		}
	}
	else
	{
		buttons &= ~(IN_ATTACK | IN_ATTACK2);
	}

	return true;
}

// Priority 2.5 in OnPlayerRunCmd: Smooth combat-safe strafe/backpedal into room/wall-corner + choke overwatch
bool Horde_OnPlayerRunCmd_Defense(int client, int &buttons, float vel[3], float angles[3])
{
	if (!g_bHordeDefEnable || !g_bHordeHoldBot[client]) return false;
	if (g_bCombatFlankingRiot[client] || g_bCombatKitingTank[client] || g_bCombatChargingDodge[client]
		|| g_bHazardEscaping[client] || g_bFormationRescuing[client] || g_bTriggerActive[client]
		|| g_bHordeThrowing[client] || g_bDoorClosingBot[client] || g_bLadderWaiting[client]
		|| g_bLadderClearing[client] || g_bEndZoneEntering[client] || g_bReviveGoing[client] || g_bWitchCrowning[client]
		|| g_bBotHealChanneled[client] || g_bBotJumping[client])
	{
		return false;
	}
	if (!BotAI_IsAliveBot(client) || GetEntityMoveType(client) == MOVETYPE_LADDER
		|| L4D_IsPlayerIncapacitated(client) || L4D_IsPlayerHangingFromLedge(client) || L4D_IsPlayerPinned(client))
	{
		return false;
	}

	bool changed = false;

	if (g_bHordeBotStrafe[client] && !g_bCombatSteadyStance[client] && (buttons & IN_ATTACK2) == 0)
	{
		if (BotAI_IsHazardNear(g_fHordeBotSlotPos[client], 15625.0))
		{
			g_bHordeBotStrafe[client] = false;
			return false;
		}

		float botPos[3];
		GetClientAbsOrigin(client, botPos);

		float dx = g_fHordeBotSlotPos[client][0] - botPos[0];
		float dy = g_fHordeBotSlotPos[client][1] - botPos[1];
		float distXY = SquareRoot(dx * dx + dy * dy);

		if (distXY > 36.0)
		{
			float speed = (distXY > 120.0) ? 245.0 : 185.0;
			BotAI_SetWorldMoveDir(angles, dx / distXY, dy / distXY, speed, vel);
			buttons &= ~IN_DUCK;
			g_bBotDirectStrafe[client] = true;
			changed = true;
		}
		else
		{
			g_bHordeBotStrafe[client] = false;
		}
	}

	// When settled at the wall/corner with no immediate combat target, smoothly watch the 1~2 open doorway/choke entries!
	if (!g_bHordeBotStrafe[client] && g_iCombatTargetKind[client] == TGT_NONE
		&& (buttons & (IN_ATTACK | IN_ATTACK2 | IN_USE | IN_RELOAD)) == 0)
	{
		float curAng[3];
		GetClientEyeAngles(client, curAng);

		float sweep = Sine(GetGameTime() * 1.1 + float(client) * 1.9) * 26.0;
		float targetYaw = BotAI_NormalizeAngle(g_fHordeBotWatchYaw[client] + sweep);
		float diffYaw = BotAI_NormalizeAngle(targetYaw - curAng[1]);

		float maxStep = 160.0 * GetTickInterval();
		if (maxStep < 1.0) maxStep = 1.0;
		if (maxStep > 5.0) maxStep = 5.0;
		if (diffYaw > maxStep) diffYaw = maxStep;
		else if (diffYaw < -maxStep) diffYaw = -maxStep;

		float newAng[3];
		newAng[0] = BotAI_ClampFloat(BotAI_NormalizeAngle(curAng[0]) * 0.85, -89.0, 89.0);
		newAng[1] = BotAI_NormalizeAngle(curAng[1] + diffYaw);
		newAng[2] = 0.0;

		angles[0] = newAng[0];
		angles[1] = newAng[1];
		angles[2] = 0.0;
		TeleportEntity(client, NULL_VECTOR, newAng, NULL_VECTOR);
		changed = true;
	}

	return changed;
}
