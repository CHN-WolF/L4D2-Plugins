// ====================================================================================================
// Module 12: Smart Shortcut & Low-Obstacle Crouch-Jump Vaulting
//   - Records real human jump trajectories (takeoff -> verified safe landing over fences, crates, ledges,
//     or short rooftop gaps) so escort bots follow the human's exact jump instead of taking 800u NavMesh detours!
//   - Proactively crouch-jumps over jumpable low obstacles / curbs / railings (19..54u tall, open above,
//     solid hazard-free ground beyond) whenever stalled or facing a long NavMesh detour.
//   - Zero cliff suicide: strictly validates landing floor, ceiling clearance, hazards, and calm Witches,
//     with per-shortcut attempt limits & cooldowns so bots never jump-loop against a wall.
// ====================================================================================================

#define JUMP_MAX_SHORTCUTS 24
#define JUMP_MAX_BL        8

#define JUMP_MODE_NONE     0
#define JUMP_MODE_SHORTCUT 1
#define JUMP_MODE_VAULT    2

ConVar g_hJumpEnable;
bool   g_bJumpEnable = true;

// Human jump-tracking state (zero traces during normal running; validates ONLY on actual landing!)
bool  g_bHumJumpTrack[MAXPLAYERS + 1];
float g_fHumJumpStart[MAXPLAYERS + 1][3];
float g_fHumJumpTime[MAXPLAYERS + 1];

// Ring buffer of verified human jump shortcuts
bool  g_bJumpScValid[JUMP_MAX_SHORTCUTS];
int   g_iJumpScUid[JUMP_MAX_SHORTCUTS];
float g_fJumpScTakeoff[JUMP_MAX_SHORTCUTS][3];
float g_fJumpScLand[JUMP_MAX_SHORTCUTS][3];
float g_fJumpScExpire[JUMP_MAX_SHORTCUTS];
int   g_iJumpScNext = 0;
int   g_iJumpScSerial = 1;

// Per-bot active jump execution state
int   g_iJumpMode[MAXPLAYERS + 1];
int   g_iJumpScActiveUid[MAXPLAYERS + 1];
float g_fJumpTakeoffPos[MAXPLAYERS + 1][3];
float g_fJumpLandPos[MAXPLAYERS + 1][3];
float g_fJumpStartTime[MAXPLAYERS + 1];
float g_fJumpLaunchTime[MAXPLAYERS + 1];
bool  g_bJumpAirborne[MAXPLAYERS + 1];
bool  g_bJumpPressed[MAXPLAYERS + 1];
float g_fJumpBotCD[MAXPLAYERS + 1];

// Per-bot short blacklist for failed/completed shortcut UIDs
int   g_iJumpBLUid[MAXPLAYERS + 1][JUMP_MAX_BL];
float g_fJumpBLUntil[MAXPLAYERS + 1][JUMP_MAX_BL];
int   g_iJumpBLNext[MAXPLAYERS + 1];

Handle g_hJumpTimer = null;

void Jump_Init()
{
	g_hJumpEnable = CreateConVar("l4d2_bot_ai_smart_jump", "1", "[智能跳跃] 0=关闭, 1=允许AI复用人类跳跃捷径并自动蹲跳翻越低矮障碍/台阶，避免强行绕远路", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hJumpEnable.AddChangeHook(Jump_OnCvarChanged);
}

void Jump_OnCvarChanged(ConVar convar, const char[] oldValue, const char[] newValue)
{
	Jump_RefreshCvars();
	if (!g_bJumpEnable)
	{
		Jump_ResetAll(true);
	}
}

void Jump_RefreshCvars()
{
	g_bJumpEnable = g_hJumpEnable.BoolValue;
}

void Jump_StartTimer()
{
	delete g_hJumpTimer;
	g_hJumpTimer = CreateTimer(0.20, Jump_Timer_Tick, _, TIMER_REPEAT);
}

void Jump_StopTimer()
{
	delete g_hJumpTimer;
}

void Jump_AddBL(int bot, int scUid, float duration)
{
	if (bot <= 0 || bot > MaxClients || scUid <= 0) return;
	int slot = g_iJumpBLNext[bot] % JUMP_MAX_BL;
	g_iJumpBLNext[bot]          = (slot + 1) % JUMP_MAX_BL;
	g_iJumpBLUid[bot][slot]     = scUid;
	g_fJumpBLUntil[bot][slot]   = GetGameTime() + duration;
}

bool Jump_IsBL(int bot, int scUid, float now)
{
	if (scUid <= 0) return false;
	for (int k = 0; k < JUMP_MAX_BL; k++)
	{
		if (g_iJumpBLUid[bot][k] == scUid && now < g_fJumpBLUntil[bot][k]) return true;
	}
	return false;
}

void Jump_ClearBot(int client, bool issueReset, float cd = 0.0)
{
	if (client <= 0 || client > MaxClients) return;

	bool wasJumping = g_bBotJumping[client];
	g_bBotJumping[client]      = false;
	g_iJumpMode[client]        = JUMP_MODE_NONE;
	g_iJumpScActiveUid[client] = 0;
	g_fJumpStartTime[client]   = 0.0;
	g_fJumpLaunchTime[client]  = 0.0;
	g_bJumpAirborne[client]    = false;
	g_bJumpPressed[client]     = false;
	g_bHumJumpTrack[client]    = false;
	g_fHumJumpTime[client]     = 0.0;

	if (cd > 0.0)
	{
		float until = GetGameTime() + cd;
		if (until > g_fJumpBotCD[client]) g_fJumpBotCD[client] = until;
	}

	if (issueReset && wasJumping && BotAI_IsAliveBot(client))
	{
		BotAI_SafeResetBotMove(client, MOD_JUMP);
	}
}

void Jump_ResetAll(bool issueReset)
{
	for (int k = 0; k < JUMP_MAX_SHORTCUTS; k++)
	{
		g_bJumpScValid[k]  = false;
		g_iJumpScUid[k]    = 0;
		g_fJumpScExpire[k] = 0.0;
	}
	g_iJumpScNext = 0;

	for (int i = 1; i <= MaxClients; i++)
	{
		Jump_ClearBot(i, issueReset);
		g_fJumpBotCD[i]  = 0.0;
		g_iJumpBLNext[i] = 0;
		for (int k = 0; k < JUMP_MAX_BL; k++)
		{
			g_iJumpBLUid[i][k]   = 0;
			g_fJumpBLUntil[i][k] = 0.0;
		}
	}
}

void Jump_RecordHumanShortcut(const float takeOff[3], const float land[3], float now)
{
	// Deduplicate near-identical shortcuts
	for (int k = 0; k < JUMP_MAX_SHORTCUTS; k++)
	{
		if (!g_bJumpScValid[k] || now >= g_fJumpScExpire[k]) continue;
		if (BotAI_GetDistXY(takeOff, g_fJumpScTakeoff[k]) <= 48.0
			&& FloatAbs(takeOff[2] - g_fJumpScTakeoff[k][2]) <= 32.0
			&& BotAI_GetDistXY(land, g_fJumpScLand[k]) <= 56.0)
		{
			g_fJumpScTakeoff[k] = takeOff;
			g_fJumpScLand[k]    = land;
			g_fJumpScExpire[k]  = now + 35.0;
			return;
		}
	}

	int slot = -1;
	for (int k = 0; k < JUMP_MAX_SHORTCUTS; k++)
	{
		if (!g_bJumpScValid[k] || now >= g_fJumpScExpire[k])
		{
			slot = k;
			break;
		}
	}
	if (slot == -1)
	{
		slot = g_iJumpScNext;
		g_iJumpScNext = (g_iJumpScNext + 1) % JUMP_MAX_SHORTCUTS;
	}

	g_bJumpScValid[slot]   = true;
	g_iJumpScUid[slot]     = g_iJumpScSerial++;
	g_fJumpScTakeoff[slot] = takeOff;
	g_fJumpScLand[slot]    = land;
	g_fJumpScExpire[slot]  = now + 35.0;
}

// Called from OnPlayerRunCmd for alive human survivors: records verified jumps over obstacles/ledges/gaps!
void Jump_OnHumanRunCmd(int human, int buttons, float now)
{
	if (!g_bJumpEnable) return;
	if (L4D_IsPlayerIncapacitated(human) || L4D_IsPlayerPinned(human) || L4D_IsPlayerHangingFromLedge(human)
		|| GetEntityMoveType(human) == MOVETYPE_LADDER)
	{
		g_bHumJumpTrack[human] = false;
		return;
	}

	bool onGround = ((GetEntityFlags(human) & FL_ONGROUND) != 0);

	if (!g_bHumJumpTrack[human])
	{
		if (onGround && (buttons & IN_JUMP) != 0)
		{
			GetClientAbsOrigin(human, g_fHumJumpStart[human]);
			g_fHumJumpTime[human]  = now;
			g_bHumJumpTrack[human] = true;
		}
		return;
	}

	float elapsed = now - g_fHumJumpTime[human];
	if (elapsed > 1.55)
	{
		g_bHumJumpTrack[human] = false;
		return;
	}

	if (onGround && elapsed >= 0.16)
	{
		g_bHumJumpTrack[human] = false;

		float landPos[3];
		GetClientAbsOrigin(human, landPos);
		float dXY = BotAI_GetDistXY(g_fHumJumpStart[human], landPos);
		float dZ  = landPos[2] - g_fHumJumpStart[human][2];

		if (dXY < 32.0 || dXY > 215.0 || dZ < -56.0 || dZ > 62.0) return;
		if (BotAI_IsHazardNear(landPos, 15625.0) || Witch_WouldBlastDisturbCalm(landPos, 210.0)) return;
		// Never record a human stunt landing on a parapet wall top, railing, or cliff edge!
		if (!BotAI_IsPointOnWalkableNav(landPos, 36.0, 6.0, true)) return;

		// Only record MEANINGFUL jumps (step-up > 18u, jumped over low obstacle/railing, or crossed a floor gap)
		bool meaningful = (dZ >= 19.0);
		if (!meaningful)
		{
			float frac;
			if (!BotAI_TraceWalkStep(human, g_fHumJumpStart[human], landPos, frac))
			{
				meaningful = true;
			}
			else if (!BotAI_HasWalkableGroundAlong(human, g_fHumJumpStart[human], landPos))
			{
				meaningful = true;
			}
		}

		if (meaningful)
		{
			Jump_RecordHumanShortcut(g_fHumJumpStart[human], landPos, now);
		}
	}
}

bool Jump_IsEligibleBot(int bot)
{
	if (!BotAI_IsAliveBot(bot)) return false;
	if (L4D_IsPlayerIncapacitated(bot) || L4D_IsPlayerPinned(bot) || L4D_IsPlayerHangingFromLedge(bot)) return false;
	if (GetEntityMoveType(bot) == MOVETYPE_LADDER) return false;
	if (GetEntPropEnt(bot, Prop_Send, "m_reviveTarget") > 0 || GetEntProp(bot, Prop_Send, "m_iCurrentUseAction") != 0) return false;
	if (g_bHazardEscaping[bot] || g_bTriggerActive[bot] || g_bDoorClosingBot[bot] || g_bWitchCrowning[bot]
		|| g_bHordeThrowing[bot] || g_bBotHealChanneled[bot] || g_bLadderWaiting[bot] || g_bLadderClearing[bot]
		|| g_bCombatKitingTank[bot] || g_bCombatChargingDodge[bot] || g_bCombatFlankingRiot[bot]
		|| g_bWitchStealth[bot])
	{
		return false;
	}
	return true;
}

// Checks whether a jumpable low obstacle / step (19..54u) blocks direction (dirX, dirY) with open clearance above
// AND verified walkable non-cliff NavMesh + solid momentum buffer beyond (NEVER vaults over rooftop parapet walls!).
bool Jump_DetectVaultableObstacle(int bot, const float botPos[3], const float leaderPos[3], float distToLeader, float dirX, float dirY, float outLand[3])
{
	static const float lowMins[3]  = { -12.0, -12.0, 18.0 };
	static const float lowMaxs[3]  = {  12.0,  12.0, 52.0 };
	static const float highMins[3] = { -12.0, -12.0, 58.0 };
	static const float highMaxs[3] = {  12.0,  12.0, 112.0 };

	float lowEnd[3];
	lowEnd[0] = botPos[0] + dirX * 56.0;
	lowEnd[1] = botPos[1] + dirY * 56.0;
	lowEnd[2] = botPos[2];

	TR_TraceHullFilter(botPos, lowEnd, lowMins, lowMaxs, MASK_PLAYERSOLID, BotAI_TraceFilter_SightBlockers, bot);
	if (!TR_DidHit()) return false;

	// Overhead headroom at takeoff so bot doesn't bonk head on low ceiling
	float ceilS[3], ceilE[3];
	ceilS = botPos; ceilS[2] += 58.0;
	ceilE = botPos; ceilE[2] += 116.0;
	TR_TraceRayFilter(ceilS, ceilE, MASK_PLAYERSOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, bot);
	if (TR_DidHit()) return false;

	// Upper band MUST be completely clear over the obstacle!
	float highEnd[3];
	highEnd[0] = botPos[0] + dirX * 84.0;
	highEnd[1] = botPos[1] + dirY * 84.0;
	highEnd[2] = botPos[2];

	TR_TraceHullFilter(botPos, highEnd, highMins, highMaxs, MASK_PLAYERSOLID, BotAI_TraceFilter_SightBlockers, bot);
	if (TR_DidHit()) return false;

	float perpX = -dirY;
	float perpY =  dirX;
	float dzToLeader = FloatAbs(leaderPos[2] - botPos[2]);

	// Probe solid landing floor beyond the obstacle (try 62u then 88u)
	static const float probeDists[2] = { 62.0, 88.0 };
	float flS[3], flE[3], landPt[3];
	for (int p = 0; p < 2; p++)
	{
		flS[0] = botPos[0] + dirX * probeDists[p];
		flS[1] = botPos[1] + dirY * probeDists[p];
		flS[2] = botPos[2] + 62.0;
		flE[0] = flS[0];
		flE[1] = flS[1];
		flE[2] = botPos[2] - 44.0;

		TR_TraceRayFilter(flS, flE, MASK_PLAYERSOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, bot);
		if (!TR_DidHit()) continue;
		TR_GetEndPosition(landPt);

		float dz = landPt[2] - botPos[2];
		if (dz < -40.0 || dz > 56.0) continue;

		// Landing MUST genuinely bring bot closer to leader (or climb closer to leader's height without moving away!)
		float landToLeader = GetVectorDistance(landPt, leaderPos);
		bool climbsToLeader = (FloatAbs(landPt[2] - leaderPos[2]) + 16.0 < dzToLeader && landToLeader <= distToLeader + 12.0);
		if (!climbsToLeader && landToLeader + 20.0 >= distToLeader) continue;

		// STRICT NavMesh validation: rejects rooftop parapet wall tops, narrow rails, window ledges & NAV_BASE_CLIFF!
		if (!BotAI_IsPointOnWalkableNav(landPt, 32.0, 2.0, true)) continue;
		Address landArea = L4D_GetNearestNavArea(landPt, 48.0, false, false, false, TEAM_SURVIVOR);
		if (landArea == Address_Null || (L4D_GetNavArea_AttributeFlags(landArea) & (NAV_BASE_CLIFF | NAV_BASE_NO_JUMP | NAV_BASE_OBSTACLE_TOP)) != 0)
		{
			continue;
		}

		// Momentum overshoot & width safety ring: verify solid floor 24u BEYOND landPt AND +/-16u sideways
		// so jumping over a rooftop parapet or onto a skinny rail can NEVER pass!
		if (BotAI_HasLedgeDropAhead(bot, landPt, dirX, dirY, 24.0, 52.0, true)) continue;
		if (BotAI_HasLedgeDropAhead(bot, landPt, perpX, perpY, 16.0, 52.0, false)) continue;
		if (BotAI_HasLedgeDropAhead(bot, landPt, -perpX, -perpY, 16.0, 52.0, false)) continue;

		if (BotAI_IsHazardNear(landPt, 14400.0) || Witch_WouldBlastDisturbCalm(landPt, 210.0)) continue;
		if (g_bAvoidFireline && BotAI_IsPointInHumanFireLine(0, landPt, 48.0, 320.0, true)) continue;

		// Ensure standing hull fits on landing spot
		float standTop[3];
		standTop = landPt; standTop[2] += 60.0;
		TR_TraceRayFilter(landPt, standTop, MASK_PLAYERSOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, bot);
		if (TR_DidHit()) continue;

		outLand = landPt;
		return true;
	}

	return false;
}

Action Jump_Timer_Tick(Handle timer)
{
	if (!g_bJumpEnable || !L4D_HasAnySurvivorLeftSafeArea()) return Plugin_Continue;

	float now = GetGameTime();
	float botPos[3], leaderPos[3], botVel[3];

	for (int bot = 1; bot <= MaxClients; bot++)
	{
		if (g_bBotJumping[bot]) continue;
		if (now < g_fJumpBotCD[bot] || !Jump_IsEligibleBot(bot)) continue;
		if ((GetEntityFlags(bot) & FL_ONGROUND) == 0) continue;

		int leader = g_iFormationLeader[bot];
		bool hasLeader = BotAI_IsAliveHuman(leader);
		if (!hasLeader) continue;

		GetClientAbsOrigin(bot, botPos);
		GetClientAbsOrigin(leader, leaderPos);
		float distToLeader = GetVectorDistance(botPos, leaderPos);
		float dzToLeader   = FloatAbs(leaderPos[2] - botPos[2]);
		if (distToLeader < 115.0 && dzToLeader < 32.0) continue;

		// Avoid jumping if a point-blank common is right on our face
		if ((now - g_fBotNearestCommonTime[bot]) <= 0.25 && g_fBotNearestCommonDistSqr[bot] <= 5625.0) continue;

		// ---- Strategy 1: Reuse a verified recent human jump shortcut! ----
		int bestSc = -1;
		float bestScScore = -999999.0;

		for (int k = 0; k < JUMP_MAX_SHORTCUTS; k++)
		{
			if (!g_bJumpScValid[k] || now >= g_fJumpScExpire[k]) continue;
			if (Jump_IsBL(bot, g_iJumpScUid[k], now)) continue;

			float dTakeoffXY = BotAI_GetDistXY(botPos, g_fJumpScTakeoff[k]);
			if (dTakeoffXY > 235.0 || FloatAbs(g_fJumpScTakeoff[k][2] - botPos[2]) > 44.0) continue;

			// Landing must genuinely bring bot closer to leader (or match leader's elevated platform height!)
			float landToLeader = GetVectorDistance(g_fJumpScLand[k], leaderPos);
			bool climbsToLeader = (FloatAbs(g_fJumpScLand[k][2] - leaderPos[2]) + 18.0 < dzToLeader && landToLeader <= distToLeader + 16.0);
			if (!climbsToLeader && landToLeader + 32.0 >= distToLeader) continue;

			if (BotAI_IsHazardNear(g_fJumpScLand[k], 15625.0) || Witch_WouldBlastDisturbCalm(g_fJumpScLand[k], 210.0)) continue;
			if (g_bAvoidFireline && BotAI_IsPointInHumanFireLine(0, g_fJumpScLand[k], 48.0, 320.0, true)) continue;

			if (dTakeoffXY > 46.0 && !BotAI_HasWalkableDirectPath(bot, botPos, g_fJumpScTakeoff[k])) continue;

			// Confirm shortcut actually bypasses a blocked line or saves a real NavMesh detour
			float directLand = GetVectorDistance(botPos, g_fJumpScLand[k]);
			float navLand    = L4D2_NavAreaTravelDistance(botPos, g_fJumpScLand[k], false);
			bool savesDetour = (navLand < 0.0 || navLand > (directLand + 135.0));
			if (!savesDetour && BotAI_HasWalkableDirectPath(bot, botPos, g_fJumpScLand[k])) continue;

			float score = (distToLeader - landToLeader) * 1.5 - dTakeoffXY;
			if (score > bestScScore)
			{
				bestScScore = score;
				bestSc      = k;
			}
		}

		if (bestSc != -1)
		{
			g_bBotJumping[bot]      = true;
			g_iJumpMode[bot]        = JUMP_MODE_SHORTCUT;
			g_iJumpScActiveUid[bot] = g_iJumpScUid[bestSc];
			g_fJumpTakeoffPos[bot]  = g_fJumpScTakeoff[bestSc];
			g_fJumpLandPos[bot]     = g_fJumpScLand[bestSc];
			g_fJumpStartTime[bot]   = now;
			g_fJumpLaunchTime[bot]  = 0.0;
			g_bJumpAirborne[bot]    = false;
			g_bJumpPressed[bot]     = false;
			BotAI_SafeResetBotMove(bot, MOD_JUMP);
			continue;
		}

		// ---- Strategy 2: Proactive low-obstacle / railing / step-up crouch-jump vault ----
		if (distToLeader < 150.0) continue;

		GetEntPropVector(bot, Prop_Data, "m_vecVelocity", botVel);
		float curSpdXY = SquareRoot(botVel[0] * botVel[0] + botVel[1] * botVel[1]);

		float toX = leaderPos[0] - botPos[0];
		float toY = leaderPos[1] - botPos[1];
		float toLen = SquareRoot(toX * toX + toY * toY);
		if (toLen < 1.0) continue;
		float dirX = toX / toLen;
		float dirY = toY / toLen;

		// Trigger check when bot is stalled while following OR when NavMesh wants a big detour around a jumpable low obstacle!
		bool wantMove = (g_bBotCatchingUp[bot] || g_bEndZoneEntering[bot] || distToLeader >= 210.0);
		if (!wantMove) continue;

		float navLeader = L4D2_NavAreaTravelDistance(botPos, leaderPos, false);
		bool bigDetour  = (navLeader < 0.0 || navLeader > (distToLeader + 185.0));
		bool stalled    = (curSpdXY < 85.0);

		Address curArea = L4D_GetLastKnownArea(bot);
		int curAreaFlags = (curArea != Address_Null) ? L4D_GetNavArea_AttributeFlags(curArea) : 0;
		// Never proactively vault from a cliff-edge or explicit NO_JUMP NavArea!
		if ((curAreaFlags & (NAV_BASE_CLIFF | NAV_BASE_NO_JUMP)) != 0) continue;

		bool navJumpFlag = ((curAreaFlags & NAV_BASE_JUMP) != 0);

		if (!bigDetour && !stalled && !navJumpFlag) continue;

		// Prefer checking along direct-to-leader direction; if stalled while moving obliquely, also test current movement heading
		float landPt[3];
		bool canVault = Jump_DetectVaultableObstacle(bot, botPos, leaderPos, distToLeader, dirX, dirY, landPt);
		if (!canVault && stalled && curSpdXY >= 15.0)
		{
			canVault = Jump_DetectVaultableObstacle(bot, botPos, leaderPos, distToLeader, botVel[0] / curSpdXY, botVel[1] / curSpdXY, landPt);
		}

		if (canVault)
		{
			g_bBotJumping[bot]      = true;
			g_iJumpMode[bot]        = JUMP_MODE_VAULT;
			g_iJumpScActiveUid[bot] = 0;
			g_fJumpTakeoffPos[bot]  = botPos;
			g_fJumpLandPos[bot]     = landPt;
			g_fJumpStartTime[bot]   = now;
			g_fJumpLaunchTime[bot]  = 0.0;
			g_bJumpAirborne[bot]    = false;
			g_bJumpPressed[bot]     = false;
			BotAI_SafeResetBotMove(bot, MOD_JUMP);
		}
	}

	return Plugin_Continue;
}

// Priority 2.2 in OnPlayerRunCmd: executes crouch-jump shortcut / vault smoothly while allowing combat aiming!
bool Jump_OnPlayerRunCmd(int client, int &buttons, float vel[3], const float angles[3])
{
	if (!g_bJumpEnable || !g_bBotJumping[client]) return false;

	if (!Jump_IsEligibleBot(client))
	{
		Jump_ClearBot(client, false, 1.0);
		return false;
	}

	float now = GetGameTime();
	float elapsed = now - g_fJumpStartTime[client];
	float maxDur = (g_iJumpMode[client] == JUMP_MODE_SHORTCUT) ? 2.2 : 1.05;

	if (elapsed >= maxDur)
	{
		if (g_iJumpScActiveUid[client] > 0)
		{
			Jump_AddBL(client, g_iJumpScActiveUid[client], 8.0);
		}
		Jump_ClearBot(client, true, 1.4);
		return false;
	}

	float botPos[3];
	GetClientAbsOrigin(client, botPos);
	bool onGround = ((GetEntityFlags(client) & FL_ONGROUND) != 0);

	float dLandXY = BotAI_GetDistXY(botPos, g_fJumpLandPos[client]);
	float dzLand  = FloatAbs(botPos[2] - g_fJumpLandPos[client][2]);

	if (!onGround && g_bJumpPressed[client])
	{
		g_bJumpAirborne[client] = true;
	}

	// Landed after jump OR reached landing zone cleanly -> brake cleanly for 1 tick so momentum never overshoots an edge!
	if ((g_bJumpAirborne[client] && onGround && (now - g_fJumpLaunchTime[client]) >= 0.14)
		|| (onGround && dLandXY <= 36.0 && dzLand <= 30.0))
	{
		if (g_iJumpScActiveUid[client] > 0)
		{
			Jump_AddBL(client, g_iJumpScActiveUid[client], 4.5);
		}
		vel[0] = 0.0;
		vel[1] = 0.0;
		buttons &= ~(IN_JUMP | IN_DUCK | IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT);
		Jump_ClearBot(client, true, 0.9);
		return true;
	}

	// While airborne: hold IN_DUCK (crouch-jump clearance!) and air-steer straight toward landing point
	if (g_bJumpAirborne[client] || !onGround)
	{
		float dx = g_fJumpLandPos[client][0] - botPos[0];
		float dy = g_fJumpLandPos[client][1] - botPos[1];
		float dLen = SquareRoot(dx * dx + dy * dy);
		if (dLen > 6.0)
		{
			BotAI_SetWorldMoveDir(angles, dx / dLen, dy / dLen, 250.0, vel);
		}
		buttons &= ~IN_JUMP;
		buttons |= IN_DUCK;
		return true;
	}

	// On ground: approach takeoff point first for recorded shortcuts, then run & crouch-jump toward landing!
	if (g_iJumpMode[client] == JUMP_MODE_SHORTCUT)
	{
		float dTakeXY = BotAI_GetDistXY(botPos, g_fJumpTakeoffPos[client]);
		if (dTakeXY > 38.0 && !g_bJumpPressed[client])
		{
			float dx = g_fJumpTakeoffPos[client][0] - botPos[0];
			float dy = g_fJumpTakeoffPos[client][1] - botPos[1];
			BotAI_SetWorldMoveDir(angles, dx / dTakeXY, dy / dTakeXY, 250.0, vel);
			buttons &= ~(IN_DUCK | IN_JUMP);
			return true;
		}
	}

	// Launch phase: sprint directly toward landing point & trigger IN_JUMP (+ IN_DUCK for maximum ledge clearance)
	float ldx = g_fJumpLandPos[client][0] - botPos[0];
	float ldy = g_fJumpLandPos[client][1] - botPos[1];
	float lLen = SquareRoot(ldx * ldx + ldy * ldy);
	if (lLen > 2.0)
	{
		BotAI_SetWorldMoveDir(angles, ldx / lLen, ldy / lLen, 250.0, vel);
	}

	// Give 1 tick of forward acceleration when starting from standstill before popping IN_JUMP
	float curVel[3];
	GetEntPropVector(client, Prop_Data, "m_vecVelocity", curVel);
	float spdSqr = curVel[0] * curVel[0] + curVel[1] * curVel[1];
	if (!g_bJumpPressed[client] && spdSqr < 4900.0 && elapsed < 0.14)
	{
		buttons &= ~(IN_DUCK | IN_JUMP);
		return true;
	}

	g_bJumpPressed[client]    = true;
	g_fJumpLaunchTime[client] = now;
	buttons &= ~IN_DUCK; // Full-speed standing launch on ground; IN_DUCK engages midair on next tick for max ledge clearance!
	buttons |= IN_JUMP;
	return true;
}
