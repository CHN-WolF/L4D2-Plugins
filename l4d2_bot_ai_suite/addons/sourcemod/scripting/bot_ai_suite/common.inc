// ====================================================================================================
// L4D2 Bot AI Suite - Shared Constants, Cross-Module State & Utility Helpers
// ====================================================================================================

#define SUITE_VERSION  "1.10.0"
#define SUITE_CFG_NAME "l4d2_bot_ai_suite"
#define SUITE_CFG_PATH "cfg/sourcemod/l4d2_bot_ai_suite.cfg"
#define SUITE_GAMEDATA "l4d2_bot_ai_suite"

// Optional natives exposed by server's l4d2_item_hint.smx (marked optional in AskPluginLoad2)
native bool L4D2_ItemHint_MarkInfected(int client, int infected, bool bIsWitch = false);
native bool L4D2_ItemHint_IsInfectedMarked(int infected);
native bool L4D2_ItemHint_MarkSpot(int client, const float pos[3]);

#define TEAM_SURVIVOR  2
#define TEAM_INFECTED  3

#define ZOMBIE_SMOKER  1
#define ZOMBIE_BOOMER  2
#define ZOMBIE_HUNTER  3
#define ZOMBIE_SPITTER 4
#define ZOMBIE_JOCKEY  5
#define ZOMBIE_CHARGER 6
#define ZOMBIE_TANK    8

#define TGT_NONE       0
#define TGT_PIN_SI     1
#define TGT_BOOMER_SHV 2
#define TGT_LEAP_SI    3
#define TGT_ROCK       4
#define TGT_CLOSE_CI   5
#define TGT_COVER_CI   6
#define TGT_SI         7
#define TGT_COMMON     8
#define TGT_TANK          9
#define TGT_WITCH         10
#define TGT_RIOT_FLANK    11
#define TGT_SMOKER_TONGUE 12
#define TGT_SHOVE_VICTIM  13

// Shared module IDs for mutually-safe BOT_CMD_MOVE ownership & arbitration
#define MOD_NONE        0
#define MOD_HAZARD      1
#define MOD_TRIGGER     2
#define MOD_SAFEROOM    3
#define MOD_WITCH       4
#define MOD_HORDE_THROW 5
#define MOD_TANK_KITE   6
#define MOD_DODGE       7
#define MOD_RESCUE      8
#define MOD_LADDER_CLR  9
#define MOD_ENDZONE     10
#define MOD_REVIVE      11
#define MOD_SCAVENGE    12
#define MOD_HORDE_HOLD  13
#define MOD_SQUAD       14
#define MOD_HEAL        15
#define MOD_JUMP        16

// Shared cross-module runtime states (zero native overhead!)
bool g_bHazardEscaping[MAXPLAYERS + 1];
bool g_bTriggerActive[MAXPLAYERS + 1];
bool g_bTriggerPressingUse[MAXPLAYERS + 1];
bool g_bScavengeActive[MAXPLAYERS + 1];
bool g_bFormationRescuing[MAXPLAYERS + 1];
int  g_iFormationLeader[MAXPLAYERS + 1];
int  g_iSpottedSIList[MAXPLAYERS + 1];
int  g_iSpottedSICount = 0;
int  g_iCombatTargetKind[MAXPLAYERS + 1];
bool g_bCombatFlankingRiot[MAXPLAYERS + 1];
bool g_bCombatKitingTank[MAXPLAYERS + 1];
bool g_bCombatChargingDodge[MAXPLAYERS + 1];
bool g_bCombatSteadyStance[MAXPLAYERS + 1];
bool g_bPlayerBiled[MAXPLAYERS + 1];
float g_fBotReloadClaimUntil[MAXPLAYERS + 1];
bool g_bHordeActive = false;
bool g_bHordeRearGuard = true;
bool g_bFinaleActive = false;
float g_fPostTriggerAlertUntil = 0.0;
bool g_bHordeThrowing[MAXPLAYERS + 1];
bool g_bHordeHoldBot[MAXPLAYERS + 1];
bool g_bAvoidFireline = true;
float g_fHumanLastFire[MAXPLAYERS + 1];
float g_fHumanLastSneak[MAXPLAYERS + 1];
bool g_bLadderWaiting[MAXPLAYERS + 1];
bool g_bLadderClearing[MAXPLAYERS + 1];
bool g_bElevClimbing[MAXPLAYERS + 1];
bool g_bEndZoneEntering[MAXPLAYERS + 1];
bool g_bReviveGoing[MAXPLAYERS + 1];
bool g_bWitchStealth[MAXPLAYERS + 1];
bool g_bWitchCrowning[MAXPLAYERS + 1];
bool g_bDoorClosingBot[MAXPLAYERS + 1];
bool g_bBotHealing[MAXPLAYERS + 1];
bool g_bBotHealChanneled[MAXPLAYERS + 1];
int  g_iBotHealWpnRef[MAXPLAYERS + 1];
bool g_bBotJumping[MAXPLAYERS + 1];
bool g_bBotCatchingUp[MAXPLAYERS + 1];
bool g_bBotDirectStrafe[MAXPLAYERS + 1];
float g_fFormLeaderSpeed[MAXPLAYERS + 1];
float g_fFormLeaderVel[MAXPLAYERS + 1][3];
bool g_bItemHintMarkInfectedOk = false;
bool g_bItemHintMarkSpotOk = false;
int  g_iRoundTankSpawnedCount = 0;
int  g_iRoundTankKilledCount  = 0;

// Short-TTL anti-ledge-fall guard cache per bot (zero cost on calm standing bots!)
float     g_fLedgeNextTrace[MAXPLAYERS + 1];
bool      g_bLedgeLastAction[MAXPLAYERS + 1];
float     g_fLedgeLastWorldVel[MAXPLAYERS + 1][2];
bool      g_bLedgeLastBrake[MAXPLAYERS + 1];
bool      g_bLedgeLastBlockJump[MAXPLAYERS + 1];
ArrayList g_hLedgeLadderTmp = null;

// Unified active fire (inferno) + acid (insect_swarm) spread-point cache (shared by hazard, safe_revive, combat, witch, horde_tactics)
#define BOTAI_MAX_HAZARD_PTS 96
int   g_iHazardCacheCount = 0;
float g_fHazardCachePos[BOTAI_MAX_HAZARD_PTS][3];
bool  g_bHazardCacheIsSpit[BOTAI_MAX_HAZARD_PTS];
float g_fHazardCacheNext = 0.0;

// Lightweight per-client hot-path caches (refreshed lazily every 0.10~0.15s to keep OnPlayerRunCmd fast)
float g_fBotNearestCommonDistSqr[MAXPLAYERS + 1];
float g_fBotNearestCommonTime[MAXPLAYERS + 1];
bool  g_bCachedEndSafe[MAXPLAYERS + 1];
float g_fCachedEndSafeTime[MAXPLAYERS + 1];
bool  g_bCachedHumanGun[MAXPLAYERS + 1];
float g_fCachedHumanGunTime[MAXPLAYERS + 1];

// Short-TTL fireline avoidance cache per bot to prevent per-tick raycast bursts at high tickrate
float g_fFireLineNextTrace[MAXPLAYERS + 1];
bool  g_bFireLineLastAction[MAXPLAYERS + 1];
float g_fFireLineLastWorldVel[MAXPLAYERS + 1][2];
bool  g_bFireLineLastDuck[MAXPLAYERS + 1];

stock void BotAI_ClearSharedClientState(int client)
{
	if (client <= 0 || client > MaxClients) return;
	g_bHazardEscaping[client]         = false;
	g_bTriggerActive[client]          = false;
	g_bTriggerPressingUse[client]     = false;
	g_bScavengeActive[client]         = false;
	g_bFormationRescuing[client]      = false;
	g_iFormationLeader[client]        = 0;
	g_iCombatTargetKind[client]       = TGT_NONE;
	g_bCombatFlankingRiot[client]     = false;
	g_bCombatKitingTank[client]       = false;
	g_bCombatChargingDodge[client]    = false;
	g_bCombatSteadyStance[client]     = false;
	g_bPlayerBiled[client]            = false;
	g_fBotReloadClaimUntil[client]    = 0.0;
	g_bHordeThrowing[client]          = false;
	g_bHordeHoldBot[client]           = false;
	g_fHumanLastFire[client]          = 0.0;
	g_fHumanLastSneak[client]         = 0.0;
	g_bLadderWaiting[client]          = false;
	g_bLadderClearing[client]         = false;
	g_bElevClimbing[client]           = false;
	g_bEndZoneEntering[client]        = false;
	g_bReviveGoing[client]            = false;
	g_bWitchStealth[client]           = false;
	g_bWitchCrowning[client]          = false;
	g_bDoorClosingBot[client]         = false;
	g_bBotHealing[client]             = false;
	g_bBotHealChanneled[client]       = false;
	g_iBotHealWpnRef[client]          = INVALID_ENT_REFERENCE;
	g_bBotJumping[client]             = false;
	g_bBotCatchingUp[client]          = false;
	g_bBotDirectStrafe[client]        = false;
	g_fFormLeaderSpeed[client]        = 0.0;
	g_fFormLeaderVel[client][0]       = 0.0;
	g_fFormLeaderVel[client][1]       = 0.0;
	g_fFormLeaderVel[client][2]       = 0.0;
	g_fBotNearestCommonDistSqr[client]= 99999999.0;
	g_fBotNearestCommonTime[client]   = 0.0;
	g_bCachedEndSafe[client]          = false;
	g_fCachedEndSafeTime[client]      = 0.0;
	g_bCachedHumanGun[client]         = false;
	g_fCachedHumanGunTime[client]     = 0.0;
	g_fFireLineNextTrace[client]      = 0.0;
	g_bFireLineLastAction[client]     = false;
	g_fFireLineLastWorldVel[client][0]= 0.0;
	g_fFireLineLastWorldVel[client][1]= 0.0;
	g_bFireLineLastDuck[client]       = false;
	g_fLedgeNextTrace[client]         = 0.0;
	g_bLedgeLastAction[client]        = false;
	g_fLedgeLastWorldVel[client][0]   = 0.0;
	g_fLedgeLastWorldVel[client][1]   = 0.0;
	g_bLedgeLastBrake[client]         = false;
	g_bLedgeLastBlockJump[client]     = false;
}

stock void BotAI_ResetHazardCache()
{
	g_iHazardCacheCount = 0;
	g_fHazardCacheNext  = 0.0;
}

stock void BotAI_InvalidateHazardCache()
{
	g_fHazardCacheNext = 0.0;
}

stock void BotAI_AppendHazardSpreadPoints(int ent, bool isSpit)
{
	if (ent <= MaxClients || !IsValidEntity(ent) || !HasEntProp(ent, Prop_Send, "m_vecOrigin")) return;
	if (g_iHazardCacheCount >= BOTAI_MAX_HAZARD_PTS) return;

	float orig[3];
	GetEntPropVector(ent, Prop_Send, "m_vecOrigin", orig);

	int firstIdx = g_iHazardCacheCount;
	g_fHazardCachePos[g_iHazardCacheCount]    = orig;
	g_bHazardCacheIsSpit[g_iHazardCacheCount] = isSpit;
	g_iHazardCacheCount++;

	if (!HasEntProp(ent, Prop_Send, "m_fireCount") || !HasEntProp(ent, Prop_Send, "m_fireXDelta"))
	{
		return;
	}

	int count = GetEntProp(ent, Prop_Send, "m_fireCount");
	if (count <= 0) return;
	if (count > 64) count = 64;

	bool hasY = HasEntProp(ent, Prop_Send, "m_fireYDelta");
	bool hasZ = HasEntProp(ent, Prop_Send, "m_fireZDelta");
	if (!hasY || !hasZ) return;

	float pt[3];
	for (int k = 0; k < count && g_iHazardCacheCount < BOTAI_MAX_HAZARD_PTS; k++)
	{
		pt[0] = orig[0] + float(GetEntProp(ent, Prop_Send, "m_fireXDelta", 4, k));
		pt[1] = orig[1] + float(GetEntProp(ent, Prop_Send, "m_fireYDelta", 4, k));
		pt[2] = orig[2] + float(GetEntProp(ent, Prop_Send, "m_fireZDelta", 4, k));

		// Spatially thin samples (>= 52u XY spacing) so a wide fire takes ~4-10 points while covering full spread
		bool dup = false;
		for (int p = firstIdx; p < g_iHazardCacheCount; p++)
		{
			float dx = pt[0] - g_fHazardCachePos[p][0];
			float dy = pt[1] - g_fHazardCachePos[p][1];
			if ((dx * dx + dy * dy) < 2704.0 && FloatAbs(pt[2] - g_fHazardCachePos[p][2]) <= 48.0)
			{
				dup = true;
				break;
			}
		}
		if (dup) continue;

		g_fHazardCachePos[g_iHazardCacheCount]    = pt;
		g_bHazardCacheIsSpit[g_iHazardCacheCount] = isSpit;
		g_iHazardCacheCount++;
	}
}

stock void BotAI_RefreshHazardCache(float now)
{
	if (now < g_fHazardCacheNext) return;
	g_fHazardCacheNext  = now + 0.15;
	g_iHazardCacheCount = 0;

	int ent = -1;
	while ((ent = FindEntityByClassname(ent, "insect_swarm")) != -1 && g_iHazardCacheCount < BOTAI_MAX_HAZARD_PTS)
	{
		BotAI_AppendHazardSpreadPoints(ent, true);
	}

	ent = -1;
	while ((ent = FindEntityByClassname(ent, "inferno")) != -1 && g_iHazardCacheCount < BOTAI_MAX_HAZARD_PTS)
	{
		BotAI_AppendHazardSpreadPoints(ent, false);
	}
}

stock bool BotAI_IsHazardNear(const float pos[3], float rangeSqr, bool checkSpit = true, bool checkFire = true)
{
	BotAI_RefreshHazardCache(GetGameTime());
	for (int k = 0; k < g_iHazardCacheCount; k++)
	{
		if (g_bHazardCacheIsSpit[k])
		{
			if (!checkSpit) continue;
		}
		else
		{
			if (!checkFire) continue;
		}

		if (FloatAbs(g_fHazardCachePos[k][2] - pos[2]) <= 96.0
			&& GetVectorDistance(pos, g_fHazardCachePos[k], true) <= rangeSqr)
		{
			return true;
		}
	}
	return false;
}

stock bool BotAI_AreEitherHazardNear(const float posA[3], bool hasB, const float posB[3], float rangeSqr, bool checkSpit = true, bool checkFire = true)
{
	BotAI_RefreshHazardCache(GetGameTime());
	for (int k = 0; k < g_iHazardCacheCount; k++)
	{
		if (g_bHazardCacheIsSpit[k])
		{
			if (!checkSpit) continue;
		}
		else
		{
			if (!checkFire) continue;
		}

		if (FloatAbs(g_fHazardCachePos[k][2] - posA[2]) <= 96.0
			&& GetVectorDistance(posA, g_fHazardCachePos[k], true) <= rangeSqr)
		{
			return true;
		}
		if (hasB && FloatAbs(g_fHazardCachePos[k][2] - posB[2]) <= 96.0
			&& GetVectorDistance(posB, g_fHazardCachePos[k], true) <= rangeSqr)
		{
			return true;
		}
	}
	return false;
}

stock float BotAI_ClampFloat(float val, float minVal, float maxVal)
{
	if (val < minVal) return minVal;
	if (val > maxVal) return maxVal;
	return val;
}

stock bool BotAI_IsAliveHuman(int client)
{
	return (client > 0 && client <= MaxClients
		&& IsClientInGame(client)
		&& !IsFakeClient(client)
		&& GetClientTeam(client) == TEAM_SURVIVOR
		&& IsPlayerAlive(client));
}

stock bool BotAI_IsAliveBot(int client)
{
	return (client > 0 && client <= MaxClients
		&& IsClientInGame(client)
		&& IsFakeClient(client)
		&& GetClientTeam(client) == TEAM_SURVIVOR
		&& IsPlayerAlive(client));
}

stock bool BotAI_HasAliveHuman()
{
	for (int i = 1; i <= MaxClients; i++)
	{
		if (BotAI_IsAliveHuman(i))
		{
			return true;
		}
	}
	return false;
}

stock float BotAI_NormalizeAngle(float ang)
{
	if (ang != ang || FloatAbs(ang) > 1000000.0) return 0.0;
	ang -= 360.0 * float(RoundToFloor((ang + 180.0) / 360.0));
	if (ang == -180.0) ang = 180.0;
	return ang;
}

// Projects desired world XY velocity onto local OnPlayerRunCmd vel[0] (fwd) / vel[1] (right)
stock void BotAI_SetWorldMoveVelocity(const float angles[3], float worldVx, float worldVy, float vel[3])
{
	float yawOnly[3], fwd[3], right[3];
	yawOnly[0] = 0.0;
	yawOnly[1] = angles[1];
	yawOnly[2] = 0.0;
	GetAngleVectors(yawOnly, fwd, right, NULL_VECTOR);
	vel[0] = worldVx * fwd[0]   + worldVy * fwd[1];
	vel[1] = worldVx * right[0] + worldVy * right[1];
}

stock void BotAI_SetWorldMoveDir(const float angles[3], float dirX, float dirY, float speed, float vel[3])
{
	BotAI_SetWorldMoveVelocity(angles, dirX * speed, dirY * speed, vel);
}

// Safe aim-angle computation: normalizes Source Engine's [0, 360) pitch BEFORE clamping to [-89, 89],
// preventing upward targets (e.g. pitch ~355 deg) from ever clamping to +89 deg straight into the ground!
stock void BotAI_GetAimAngles(const float fromPos[3], const float toPos[3], float outAng[3])
{
	float dir[3];
	MakeVectorFromPoints(fromPos, toPos, dir);
	GetVectorAngles(dir, outAng);
	outAng[0] = BotAI_ClampFloat(BotAI_NormalizeAngle(outAng[0]), -89.0, 89.0);
	outAng[1] = BotAI_NormalizeAngle(outAng[1]);
	outAng[2] = 0.0;
}

stock float BotAI_GetDistXY(const float a[3], const float b[3])
{
	float dx = a[0] - b[0];
	float dy = a[1] - b[1];
	return SquareRoot(dx * dx + dy * dy);
}

public bool BotAI_TraceFilter_WorldOnly(int entity, int contentsMask, any data)
{
	return (entity == 0);
}

// Solid LOS check blocking on world brushes, closed doors, vehicles, crates & props (Handle-free global trace)
stock bool BotAI_HasWorldLOS(int ignoreEnt, const float startPos[3], const float endPos[3])
{
	TR_TraceRayFilter(startPos, endPos, MASK_SHOT, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, ignoreEnt);
	return !TR_DidHit();
}

// Shared solid obstacle filter: world (0) is ALWAYS solid; ignores self, players, infected, witch, tank_rock & dropped weapons
public bool BotAI_TraceFilter_SightBlockers(int entity, int contentsMask, any data)
{
	if (entity == 0) return true;
	if (entity == data) return false;
	if (entity > 0 && entity <= MaxClients) return false;

	char cls[32];
	if (GetEntityClassname(entity, cls, sizeof(cls)))
	{
		if (strcmp(cls, "infected") == 0
			|| strcmp(cls, "witch") == 0
			|| strcmp(cls, "tank_rock") == 0
			|| strncmp(cls, "weapon_", 7) == 0)
		{
			return false;
		}
	}
	return true;
}

// Player-hull trace that catches ALL solid obstacles (world, train cars/prop_static, prop_dynamic, func_brush, doors, railings, playerclip)
stock bool BotAI_TraceWalkStep(int ignoreEnt, const float startPos[3], const float endPos[3], float &outFrac)
{
	static const float mins[3] = { -14.0, -14.0, 18.0 };
	static const float maxs[3] = {  14.0,  14.0, 64.0 };
	TR_TraceHullFilter(startPos, endPos, mins, maxs, MASK_PLAYERSOLID, BotAI_TraceFilter_SightBlockers, ignoreEnt);
	bool hit = TR_DidHit();
	outFrac = TR_GetFraction();
	return !hit;
}

// Checks whether a world point sits strictly INSIDE a valid, walkable survivor NavArea
// (rejects rooftop parapet tops, skinny guard rails, balcony rims, NAV_BASE_CLIFF, and empty air outside roofs!).
stock bool BotAI_IsPointOnWalkableNav(const float pos[3], float maxZDiff = 42.0, float padXY = 4.0, bool rejectCliff = true)
{
	float p[3];
	p = pos;

	Address area = L4D_GetNearestNavArea(p, 72.0, false, false, false, TEAM_SURVIVOR);
	if (area == Address_Null) return false;
	if (L4D_NavArea_IsBlocked(area, TEAM_SURVIVOR, false)) return false;

	int flags = L4D_GetNavArea_AttributeFlags(area);
	if ((flags & (NAV_BASE_OUTSIDE_WORLD | NAV_BASE_PLAYERCLIP | NAV_BASE_OBSTACLE_TOP)) != 0)
	{
		return false;
	}
	if (rejectCliff && (flags & NAV_BASE_CLIFF) != 0)
	{
		return false;
	}

	float nw[3], se[3];
	L4D_NavArea_GetCorner(area, NORTH_WEST, nw);
	L4D_NavArea_GetCorner(area, SOUTH_EAST, se);
	float minX = (nw[0] < se[0]) ? nw[0] : se[0];
	float maxX = (nw[0] > se[0]) ? nw[0] : se[0];
	float minY = (nw[1] < se[1]) ? nw[1] : se[1];
	float maxY = (nw[1] > se[1]) ? nw[1] : se[1];

	if (p[0] < (minX - padXY) || p[0] > (maxX + padXY) || p[1] < (minY - padXY) || p[1] > (maxY + padXY))
	{
		return false;
	}

	float navZ = L4D_NavArea_GetZ(area, p);
	return (FloatAbs(navZ - p[2]) <= maxZDiff);
}

// Probes downward at (origin + dir * probeDist) to detect sheer ledge/cliff drop-offs (or non-NavMesh parapet rims).
stock bool BotAI_HasLedgeDropAhead(int ignoreEnt, const float origin[3], float dirX, float dirY, float probeDist, float maxDrop = 60.0, bool requireNav = false)
{
	float flS[3], flE[3];
	flS[0] = origin[0] + dirX * probeDist;
	flS[1] = origin[1] + dirY * probeDist;
	flS[2] = origin[2] + 22.0;
	flE[0] = flS[0];
	flE[1] = flS[1];
	flE[2] = origin[2] - maxDrop;

	TR_TraceRayFilter(flS, flE, MASK_PLAYERSOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, ignoreEnt);
	if (!TR_DidHit()) return true;

	if (requireNav)
	{
		float hitPt[3];
		TR_GetEndPosition(hitPt);
		if (!BotAI_IsPointOnWalkableNav(hitPt, 40.0, 8.0, false))
		{
			return true;
		}
	}
	return false;
}

// Verifies continuous solid ground along path INCLUDING endpoint t = 1.0 (rejects manholes/balcony/roof drops & parapet rims!)
stock bool BotAI_HasWalkableGroundAlong(int ignoreEnt, const float startPos[3], const float endPos[3])
{
	float distXY = BotAI_GetDistXY(startPos, endPos);
	int samples = RoundToCeil(distXY / 40.0);
	if (samples < 1) samples = 1;
	else if (samples > 8) samples = 8;

	float probeStart[3], probeEnd[3], hitPt[3];
	for (int s = 1; s <= samples; s++)
	{
		float t = float(s) / float(samples); // Includes endpoint t = 1.0!
		probeStart[0] = startPos[0] + (endPos[0] - startPos[0]) * t;
		probeStart[1] = startPos[1] + (endPos[1] - startPos[1]) * t;
		probeStart[2] = startPos[2] + (endPos[2] - startPos[2]) * t + 24.0;
		probeEnd[0]   = probeStart[0];
		probeEnd[1]   = probeStart[1];
		probeEnd[2]   = probeStart[2] - 80.0; // 24u up - 80u = -56u max drop: allows stairs/curbs, rejects rooftop/balcony drops

		TR_TraceRayFilter(probeStart, probeEnd, MASK_PLAYERSOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, ignoreEnt);
		if (!TR_DidHit())
		{
			return false;
		}
		if (s == samples)
		{
			TR_GetEndPosition(hitPt);
			if (!BotAI_IsPointOnWalkableNav(hitPt, 44.0, 10.0, false))
			{
				return false;
			}
		}
	}
	return true;
}

// Verifies both horizontal player-hull clearance AND continuous solid ground (no train walls, fences, closed doors, or manhole/ledge dropoffs!)
stock bool BotAI_HasWalkableDirectPath(int ignoreEnt, const float startPos[3], const float endPos[3])
{
	float frac;
	if (!BotAI_TraceWalkStep(ignoreEnt, startPos, endPos, frac))
	{
		return false;
	}
	return BotAI_HasWalkableGroundAlong(ignoreEnt, startPos, endPos);
}

stock bool BotAI_IsPosInRescueVehicle(const float pos[3])
{
	if (!L4D_IsMissionFinalMap()) return false;
	float p[3];
	p = pos;
	Address area = L4D2Direct_GetTerrorNavArea(p);
	if (area == Address_Null)
	{
		area = L4D_GetNearestNavArea(pos, 26.0, false, false, true, TEAM_SURVIVOR);
	}
	if (area == Address_Null) return false;
	return ((L4D_GetNavArea_SpawnAttributes(area) & NAV_SPAWN_RESCUE_VEHICLE) != 0);
}

stock bool BotAI_IsInRescueVehicle(int client)
{
	if (client <= 0 || client > MaxClients || !IsClientInGame(client) || !IsPlayerAlive(client)) return false;
	float pos[3];
	GetClientAbsOrigin(client, pos);
	return BotAI_IsPosInRescueVehicle(pos);
}

stock bool BotAI_IsInEndSafeOrEscape(int client)
{
	if (client <= 0 || client > MaxClients || !IsClientInGame(client) || !IsPlayerAlive(client)) return false;
	if (L4D_IsInLastCheckpoint(client)) return true;
	return BotAI_IsInRescueVehicle(client);
}

stock bool BotAI_IsInEndSafeOrEscapeCached(int client, float now)
{
	if (client <= 0 || client > MaxClients || !IsClientInGame(client) || !IsPlayerAlive(client)) return false;
	if (now < g_fCachedEndSafeTime[client]) return g_bCachedEndSafe[client];
	g_fCachedEndSafeTime[client] = now + 0.15;
	g_bCachedEndSafe[client]     = BotAI_IsInEndSafeOrEscape(client);
	return g_bCachedEndSafe[client];
}

stock bool BotAI_IsPosInEndSafeOrEscape(const float pos[3])
{
	float p[3];
	p = pos;
	if (L4D_IsPositionInLastCheckpoint(p)) return true;
	return BotAI_IsPosInRescueVehicle(p);
}

// Temporary single-threaded trace context for BotAI_TraceFilter_HitTarget
int g_iBotAITraceIgnoreBot = 0;
int g_iBotAITraceTargetEnt = -1;

// Hitbox-inclusive trace filter: hits world, solid props/doors/vehicles, AND targetEnt's real animated studio hitboxes,
// while ignoring self, other players, other infected, witch, tank_rock & dropped weapons.
public bool BotAI_TraceFilter_HitTarget(int entity, int contentsMask, any data)
{
	if (entity == 0) return true;
	if (entity == g_iBotAITraceIgnoreBot) return false;
	if (entity == g_iBotAITraceTargetEnt) return true;
	if (entity > 0 && entity <= MaxClients) return false;

	char cls[32];
	if (GetEntityClassname(entity, cls, sizeof(cls)))
	{
		if (strcmp(cls, "infected") == 0
			|| strcmp(cls, "witch") == 0
			|| strcmp(cls, "tank_rock") == 0
			|| strncmp(cls, "weapon_", 7) == 0)
		{
			return false;
		}
	}
	return true;
}

stock bool BotAI_GetEntityOriginSafe(int ent, float outOrig[3])
{
	if (ent <= 0 || !IsValidEntity(ent)) return false;
	if (ent <= MaxClients)
	{
		if (!IsClientInGame(ent) || !IsPlayerAlive(ent)) return false;
		GetClientAbsOrigin(ent, outOrig);
		return true;
	}
	if (!HasEntProp(ent, Prop_Send, "m_vecOrigin")) return false;
	GetEntPropVector(ent, Prop_Send, "m_vecOrigin", outOrig);
	return true;
}

// Verifies that a bullet ray from botEye through candPos (+64u beyond) ACTUALLY collides with targetEnt's live animated
// studio hitbox (MASK_SHOT / CONTENTS_HITBOX) with zero opaque visual obstructions! Prevents shooting empty air above
// sitting, crouching, kneeling, lying, crawling, leaning, or stumbling infected.
stock bool BotAI_TraceHitboxAt(int bot, const float botEye[3], int targetEnt, const float candPos[3], float outHitPos[3])
{
	float dx = candPos[0] - botEye[0];
	float dy = candPos[1] - botEye[1];
	float dz = candPos[2] - botEye[2];
	float len = SquareRoot(dx * dx + dy * dy + dz * dz);
	if (len < 0.5)
	{
		outHitPos = candPos;
		return true;
	}

	float ext = len + 64.0;
	float rayEnd[3];
	rayEnd[0] = botEye[0] + (dx / len) * ext;
	rayEnd[1] = botEye[1] + (dy / len) * ext;
	rayEnd[2] = botEye[2] + (dz / len) * ext;

	g_iBotAITraceIgnoreBot = bot;
	g_iBotAITraceTargetEnt = targetEnt;
	TR_TraceRayFilter(botEye, rayEnd, MASK_SHOT, RayType_EndPoint, BotAI_TraceFilter_HitTarget, 0);
	if (!TR_DidHit() || TR_GetEntityIndex() != targetEnt)
	{
		return false;
	}

	float hitPt[3];
	if (TR_GetFraction() > 0.001)
	{
		TR_GetEndPosition(hitPt);
	}
	else
	{
		hitPt = candPos;
	}

	// Verify no opaque visual blocker (non-shot brush/wall/door) hides the hitbox entry point
	TR_TraceRayFilter(botEye, hitPt, MASK_VISIBLE, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, bot);
	if (TR_DidHit() && TR_GetEntityIndex() != targetEnt)
	{
		return false;
	}

	outHitPos = hitPt;
	return true;
}

// Strict human line-of-sight check: blocks on world brushes, closed doors, vehicles, solid props, crates & obstacles (NO wallhack/pre-lock!)
stock bool BotAI_HasSightLOS(int bot, const float startPos[3], const float endPos[3], int targetEnt)
{
	int safeTarget = (targetEnt == 0) ? -1 : targetEnt;

	// Pass 1: Opaque visual blockers (world walls, opaque doors, solid brush walls, hills)
	TR_TraceRayFilter(startPos, endPos, MASK_VISIBLE, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, bot);
	if (TR_DidHit() && TR_GetEntityIndex() != safeTarget)
	{
		return false;
	}

	// Pass 2: Solid props/vehicles/doors/barricades that block bullets & physical line of sight (grates pass through)
	TR_TraceRayFilter(startPos, endPos, MASK_SHOT, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, bot);
	if (TR_DidHit() && TR_GetEntityIndex() != safeTarget)
	{
		return false;
	}
	return true;
}

// Probes targetEnt's REAL live animated hitbox across standing, sitting/crouching, peeking-head, lying/crawling,
// and forward/backward-leaning poses so bullets NEVER sail over sitting/crawling zombies or hit cover!
stock bool BotAI_GetVisibleAimPointEx(int bot, const float botEye[3], int targetEnt, int kind, float outAimPos[3], bool &outUsedHead, bool hasHint = false, const float hintPos[3] = NULL_VECTOR)
{
	outUsedHead = false;
	float chestPos[3];
	if (!BotAI_GetEntityAimPoint(targetEnt, kind, chestPos))
	{
		return false;
	}

	// Fast-moving small Tank rock projectile: use standard LOS at predicted center
	if (kind == TGT_ROCK)
	{
		if (BotAI_HasSightLOS(bot, botEye, chestPos, targetEnt))
		{
			outAimPos = chestPos;
			return true;
		}
		return false;
	}

	// Probe 1: Standard standing/upright chest (hits ~90% of targets in 1 trace!)
	if (BotAI_TraceHitboxAt(bot, botEye, targetEnt, chestPos, outAimPos))
	{
		return true;
	}

	// Probe 1.5: Reuse previously verified live hitbox offset (keeps sitting/crawling/leaning targets at 2 traces!)
	if (hasHint && BotAI_TraceHitboxAt(bot, botEye, targetEnt, hintPos, outAimPos))
	{
		return true;
	}

	float orig[3];
	if (!BotAI_GetEntityOriginSafe(targetEnt, orig))
	{
		return false;
	}

	// Common Infected: cover sitting/kneeling/eating (+24u), peeking head (+57u), lying/crawling (+12u),
	// animation-shifted forward/backward leaning poses, and engine WorldSpaceCenter!
	if (kind == TGT_COMMON || kind == TGT_CLOSE_CI || kind == TGT_COVER_CI || kind == TGT_RIOT_FLANK)
	{
		float cand[3];

		// Probe 2: Sitting / crouching / hunched on floor (~18..30u high)
		cand[0] = orig[0]; cand[1] = orig[1]; cand[2] = orig[2] + 24.0;
		if (BotAI_TraceHitboxAt(bot, botEye, targetEnt, cand, outAimPos))
		{
			return true;
		}

		// Probe 3: Head peeking over low barricade / vehicle / railing
		float headPos[3];
		if (BotAI_GetEntityHeadPoint(targetEnt, kind, headPos) && BotAI_TraceHitboxAt(bot, botEye, targetEnt, headPos, outAimPos))
		{
			outUsedHead = true;
			return true;
		}

		// Probe 4: Lying / crawling / knocked-down torso near floor
		cand[0] = orig[0]; cand[1] = orig[1]; cand[2] = orig[2] + 12.0;
		if (BotAI_TraceHitboxAt(bot, botEye, targetEnt, cand, outAimPos))
		{
			return true;
		}

		// Probe 5~7: Ambient sitting/leaning/eating/lying animations often displace torso 14~18u along m_angRotation!
		if (HasEntProp(targetEnt, Prop_Send, "m_angRotation"))
		{
			float entAng[3], fwd[3];
			GetEntPropVector(targetEnt, Prop_Send, "m_angRotation", entAng);
			entAng[0] = 0.0; entAng[2] = 0.0;
			GetAngleVectors(entAng, fwd, NULL_VECTOR, NULL_VECTOR);

			cand[0] = orig[0] + fwd[0] * 16.0;
			cand[1] = orig[1] + fwd[1] * 16.0;
			cand[2] = orig[2] + 20.0;
			if (BotAI_TraceHitboxAt(bot, botEye, targetEnt, cand, outAimPos))
			{
				return true;
			}

			cand[0] = orig[0] + fwd[0] * 18.0;
			cand[1] = orig[1] + fwd[1] * 18.0;
			cand[2] = orig[2] + 10.0;
			if (BotAI_TraceHitboxAt(bot, botEye, targetEnt, cand, outAimPos))
			{
				return true;
			}

			cand[0] = orig[0] - fwd[0] * 14.0;
			cand[1] = orig[1] - fwd[1] * 14.0;
			cand[2] = orig[2] + 20.0;
			if (BotAI_TraceHitboxAt(bot, botEye, targetEnt, cand, outAimPos))
			{
				return true;
			}
		}

		// Probe 8: Engine's own computed WorldSpaceCenter (catches climbing / mantling / exotic poses)
		float wsc[3];
		L4D_GetEntityWorldSpaceCenter(targetEnt, wsc);
		if (BotAI_TraceHitboxAt(bot, botEye, targetEnt, wsc, outAimPos))
		{
			return true;
		}

		return false;
	}

	// Witch & Special Infected: verify head, crouched/sitting torso, WorldSpaceCenter & prone body
	float headPos[3];
	if (BotAI_GetEntityHeadPoint(targetEnt, kind, headPos) && BotAI_TraceHitboxAt(bot, botEye, targetEnt, headPos, outAimPos))
	{
		outUsedHead = true;
		return true;
	}

	float lowCand[3];
	lowCand[0] = orig[0]; lowCand[1] = orig[1]; lowCand[2] = orig[2] + ((kind == TGT_WITCH) ? 20.0 : 24.0);
	if (BotAI_TraceHitboxAt(bot, botEye, targetEnt, lowCand, outAimPos))
	{
		return true;
	}

	float wsc[3];
	L4D_GetEntityWorldSpaceCenter(targetEnt, wsc);
	if (BotAI_TraceHitboxAt(bot, botEye, targetEnt, wsc, outAimPos))
	{
		return true;
	}

	if (targetEnt >= 1 && targetEnt <= MaxClients)
	{
		lowCand[2] = orig[2] + 12.0;
		if (BotAI_TraceHitboxAt(bot, botEye, targetEnt, lowCand, outAimPos))
		{
			return true;
		}

		// Safe fallback for a riding Jockey on servers whose Jockey hitbox lags behind victim head
		if (GetClientTeam(targetEnt) == TEAM_INFECTED && GetEntProp(targetEnt, Prop_Send, "m_zombieClass") == ZOMBIE_JOCKEY
			&& GetEntPropEnt(targetEnt, Prop_Send, "m_jockeyVictim") > 0)
		{
			if (BotAI_HasSightLOS(bot, botEye, chestPos, targetEnt))
			{
				outAimPos = chestPos;
				return true;
			}
		}
	}

	return false;
}

stock bool BotAI_GetVisibleAimPoint(int bot, const float botEye[3], int targetEnt, int kind, float outAimPos[3])
{
	bool dummyHead = false;
	return BotAI_GetVisibleAimPointEx(bot, botEye, targetEnt, kind, outAimPos, dummyHead);
}

stock bool BotAI_IsTeammateChannelingVIP(int client)
{
	if (client <= 0 || client > MaxClients || !IsClientInGame(client) || GetClientTeam(client) != TEAM_SURVIVOR || !IsPlayerAlive(client))
	{
		return false;
	}

	int act = GetEntProp(client, Prop_Send, "m_iCurrentUseAction");
	if (act == view_as<int>(L4D2UseAction_Healing)
		|| act == view_as<int>(L4D2UseAction_AmmoPack)
		|| act == view_as<int>(L4D2UseAction_Defibing)
		|| act == view_as<int>(L4D2UseAction_DeployIncendiary)
		|| act == view_as<int>(L4D2UseAction_DeployExplosive)
		|| act == view_as<int>(L4D2UseAction_PouringGas)
		|| act == view_as<int>(L4D2UseAction_Cola)
		|| act == view_as<int>(L4D2UseAction_Button))
	{
		return true;
	}

	if (GetEntPropEnt(client, Prop_Send, "m_reviveTarget") > 0)
	{
		return true;
	}

	return false;
}

stock bool BotAI_IsTeammateReloading(int client)
{
	if (client <= 0 || client > MaxClients || !IsClientInGame(client) || GetClientTeam(client) != TEAM_SURVIVOR || !IsPlayerAlive(client))
	{
		return false;
	}

	if (GetGameTime() < g_fBotReloadClaimUntil[client])
	{
		return true;
	}

	int wpn = GetEntPropEnt(client, Prop_Send, "m_hActiveWeapon");
	if (wpn <= MaxClients || !IsValidEntity(wpn)) return false;

	int slot0 = GetPlayerWeaponSlot(client, 0);
	int slot1 = GetPlayerWeaponSlot(client, 1);
	if (wpn != slot0 && wpn != slot1) return false;

	char cls[40];
	GetEntityClassname(wpn, cls, sizeof(cls));
	if (strcmp(cls, "weapon_melee") == 0 || strcmp(cls, "weapon_chainsaw") == 0)
	{
		return false;
	}

	if (HasEntProp(wpn, Prop_Send, "m_bInReload") && GetEntProp(wpn, Prop_Send, "m_bInReload") != 0)
	{
		return true;
	}
	// Never treat an empty no-drop M60 (or an empty gun with 0 reserve ammo) as "actively reloading"
	if (strcmp(cls, "weapon_rifle_m60") == 0)
	{
		return false;
	}
	if (HasEntProp(wpn, Prop_Send, "m_iClip1") && GetEntProp(wpn, Prop_Send, "m_iClip1") == 0)
	{
		if (wpn == slot1 || L4D_GetReserveAmmo(client, wpn) > 0)
		{
			return true;
		}
	}
	return false;
}

// True when teammate is carrying an objective item (gascan/cola/gnome/propane/oxygen) or holding medkit/pills/throwable (unarmed!)
stock bool BotAI_IsTeammateUnarmedOrCarrying(int client)
{
	if (client <= 0 || client > MaxClients || !IsClientInGame(client) || GetClientTeam(client) != TEAM_SURVIVOR || !IsPlayerAlive(client))
	{
		return false;
	}
	if (L4D_IsPlayerIncapacitated(client) || L4D_IsPlayerHangingFromLedge(client) || L4D_IsPlayerPinned(client))
	{
		return false;
	}

	int wpn = GetEntPropEnt(client, Prop_Send, "m_hActiveWeapon");
	if (wpn <= MaxClients || !IsValidEntity(wpn)) return true;

	int slot0 = GetPlayerWeaponSlot(client, 0);
	int slot1 = GetPlayerWeaponSlot(client, 1);
	if (wpn != slot0 && wpn != slot1)
	{
		return true; // Holding throwable / medkit / defib / upgrade pack / pills / adrenaline / gascan / cola / gnome!
	}
	return false;
}

stock bool BotAI_IsTeammateLowHPOrBW(int client)
{
	if (client <= 0 || client > MaxClients || !IsClientInGame(client) || GetClientTeam(client) != TEAM_SURVIVOR || !IsPlayerAlive(client))
	{
		return false;
	}
	if (L4D_IsPlayerIncapacitated(client)) return false;
	if (L4D_IsPlayerOnThirdStrike(client)) return true;

	int effHp = GetClientHealth(client) + L4D_GetPlayerTempHealth(client);
	return (effHp <= 28);
}

stock bool BotAI_IsInHumanFOV(const float eyePos[3], const float eyeAng[3], const float targetPos[3], float halfYawDeg, float halfPitchDeg = 68.0)
{
	float dir[3], toAng[3];
	MakeVectorFromPoints(eyePos, targetPos, dir);
	GetVectorAngles(dir, toAng);

	float yawDiff   = FloatAbs(BotAI_NormalizeAngle(toAng[1] - eyeAng[1]));
	float pitchDiff = FloatAbs(BotAI_NormalizeAngle(toAng[0] - eyeAng[0]));
	return (yawDiff <= halfYawDeg && pitchDiff <= halfPitchDeg);
}

public bool BotAI_TraceFilter_NoSelf(int entity, int contentsMask, any data)
{
	return (entity != data);
}

stock bool BotAI_HasLivingCommonWithin(const float pos[3], float rangeSqr)
{
	int ci = -1;
	float ciPos[3];
	while ((ci = FindEntityByClassname(ci, "infected")) != -1)
	{
		if (!IsValidEntity(ci)) continue;
		if (GetEntProp(ci, Prop_Data, "m_lifeState") != 0 || GetEntProp(ci, Prop_Data, "m_iHealth") <= 0) continue;

		GetEntPropVector(ci, Prop_Send, "m_vecOrigin", ciPos);
		if (GetVectorDistance(pos, ciPos, true) <= rangeSqr)
		{
			return true;
		}
	}
	return false;
}

stock bool BotAI_IsAnySurvivorCloseTo(const float pos[3], float distLimit)
{
	float sPos[3];
	float limSqr = distLimit * distLimit;
	for (int i = 1; i <= MaxClients; i++)
	{
		if (IsClientInGame(i) && GetClientTeam(i) == TEAM_SURVIVOR && IsPlayerAlive(i))
		{
			GetClientAbsOrigin(i, sPos);
			if (GetVectorDistance(pos, sPos, true) <= limSqr)
			{
				return true;
			}
		}
	}
	return false;
}

stock int BotAI_GetPinnedVictim(int si)
{
	if (si <= 0 || si > MaxClients || !IsClientInGame(si) || !IsPlayerAlive(si)) return 0;

	int v = GetEntPropEnt(si, Prop_Send, "m_pounceVictim");
	if (v > 0 && v <= MaxClients && IsClientInGame(v) && IsPlayerAlive(v)) return v;

	v = GetEntPropEnt(si, Prop_Send, "m_tongueVictim");
	if (v > 0 && v <= MaxClients && IsClientInGame(v) && IsPlayerAlive(v)) return v;

	v = GetEntPropEnt(si, Prop_Send, "m_jockeyVictim");
	if (v > 0 && v <= MaxClients && IsClientInGame(v) && IsPlayerAlive(v)) return v;

	v = GetEntPropEnt(si, Prop_Send, "m_carryVictim");
	if (v > 0 && v <= MaxClients && IsClientInGame(v) && IsPlayerAlive(v)) return v;

	v = GetEntPropEnt(si, Prop_Send, "m_pummelVictim");
	if (v > 0 && v <= MaxClients && IsClientInGame(v) && IsPlayerAlive(v)) return v;

	return 0;
}

stock bool BotAI_IsPinnedAttacker(int si)
{
	return (BotAI_GetPinnedVictim(si) > 0);
}

stock bool BotAI_GetEntityAimPointEx(int ent, int kind, bool head, float outPos[3])
{
	if (ent <= 0 || !IsValidEntity(ent)) return false;

	if (ent >= 1 && ent <= MaxClients)
	{
		if (!IsClientInGame(ent) || !IsPlayerAlive(ent)) return false;
		int team = GetClientTeam(ent);
		if (team == TEAM_INFECTED && GetEntProp(ent, Prop_Send, "m_isGhost") != 0) return false;

		float orig[3], eye[3];
		GetClientAbsOrigin(ent, orig);
		GetClientEyePosition(ent, eye);

		if (team == TEAM_INFECTED)
		{
			int zClass = GetEntProp(ent, Prop_Send, "m_zombieClass");
			if (zClass == ZOMBIE_JOCKEY)
			{
				int jVic = GetEntPropEnt(ent, Prop_Send, "m_jockeyVictim");
				if (jVic > 0 && jVic <= MaxClients && IsClientInGame(jVic) && IsPlayerAlive(jVic))
				{
					// Riding Jockey is parented to survivor feet (AbsOrigin = victim feet, EyePos = victim groin);
					// its real hitbox sits directly atop the survivor's head (vEye.z + 8..16u)!
					float vEye[3];
					GetClientEyePosition(jVic, vEye);
					outPos[0] = vEye[0];
					outPos[1] = vEye[1];
					outPos[2] = vEye[2] + (head ? 15.0 : 8.0);
					return true;
				}
				// Free hunched Jockey on the ground
				outPos[0] = orig[0];
				outPos[1] = orig[1];
				outPos[2] = orig[2] + (head ? 36.0 : 26.0);
				return true;
			}
			else if (zClass == ZOMBIE_HUNTER)
			{
				int pVic = GetEntPropEnt(ent, Prop_Send, "m_pounceVictim");
				if (pVic > 0 && pVic <= MaxClients && IsClientInGame(pVic) && IsPlayerAlive(pVic))
				{
					// Pouncing Hunter crouches atop the lying survivor
					outPos[0] = orig[0];
					outPos[1] = orig[1];
					outPos[2] = orig[2] + (head ? 38.0 : 30.0);
					return true;
				}
			}
			else if (zClass == ZOMBIE_CHARGER)
			{
				int cVic = GetEntPropEnt(ent, Prop_Send, "m_carryVictim");
				if (cVic > 0 && cVic <= MaxClients && IsClientInGame(cVic) && IsPlayerAlive(cVic))
				{
					// Carrying Charger stands tall above the survivor held at waist height
					outPos[0] = orig[0];
					outPos[1] = orig[1];
					outPos[2] = orig[2] + (head ? 68.0 : 56.0);
					return true;
				}
				int pmVic = GetEntPropEnt(ent, Prop_Send, "m_pummelVictim");
				if (pmVic > 0 && pmVic <= MaxClients && IsClientInGame(pmVic) && IsPlayerAlive(pmVic))
				{
					outPos[0] = orig[0];
					outPos[1] = orig[1];
					outPos[2] = orig[2] + (head ? 60.0 : 46.0);
					return true;
				}
				outPos[0] = orig[0];
				outPos[1] = orig[1];
				outPos[2] = orig[2] + (head ? 64.0 : 48.0);
				return true;
			}
			else if (zClass == ZOMBIE_TANK)
			{
				outPos[0] = orig[0];
				outPos[1] = orig[1];
				outPos[2] = orig[2] + (head ? 72.0 : 56.0);
				return true;
			}
		}

		float eyeH = eye[2] - orig[2];
		if (head)
		{
			float hOff = eyeH - 3.0;
			if (hOff < 28.0) hOff = 28.0;
			outPos[0] = eye[0];
			outPos[1] = eye[1];
			outPos[2] = orig[2] + hOff;
		}
		else
		{
			float cOff = eyeH * 0.68;
			if (cOff < 24.0) cOff = 24.0;
			outPos[0] = (orig[0] + eye[0]) * 0.5;
			outPos[1] = (orig[1] + eye[1]) * 0.5;
			outPos[2] = orig[2] + cOff;
		}
		if (outPos[2] < orig[2] + 20.0) outPos[2] = orig[2] + 20.0;
		return true;
	}

	if (!HasEntProp(ent, Prop_Send, "m_vecOrigin")) return false;
	if (kind != TGT_ROCK)
	{
		if (HasEntProp(ent, Prop_Data, "m_lifeState") && GetEntProp(ent, Prop_Data, "m_lifeState") != 0) return false;
		if (HasEntProp(ent, Prop_Data, "m_iHealth") && GetEntProp(ent, Prop_Data, "m_iHealth") <= 0) return false;
	}

	GetEntPropVector(ent, Prop_Send, "m_vecOrigin", outPos);

	if (kind == TGT_COMMON || kind == TGT_CLOSE_CI || kind == TGT_COVER_CI || kind == TGT_RIOT_FLANK)
	{
		outPos[2] += head ? 57.0 : 44.0;
	}
	else if (kind == TGT_WITCH)
	{
		float wVel[3] = { 0.0, 0.0, 0.0 };
		if (HasEntProp(ent, Prop_Data, "m_vecAbsVelocity"))
		{
			GetEntPropVector(ent, Prop_Data, "m_vecAbsVelocity", wVel);
		}
		float wSpdXY = SquareRoot(wVel[0] * wVel[0] + wVel[1] * wVel[1]);
		float wRage  = HasEntProp(ent, Prop_Send, "m_rage") ? GetEntPropFloat(ent, Prop_Send, "m_rage") : 0.0;
		bool upright = (wSpdXY >= 12.0 || wRage >= 0.45);
		outPos[2] += upright ? (head ? 56.0 : 42.0) : (head ? 39.0 : 30.0);
	}
	else if (kind == TGT_ROCK && HasEntProp(ent, Prop_Data, "m_vecVelocity"))
	{
		float rockVel[3];
		GetEntPropVector(ent, Prop_Data, "m_vecVelocity", rockVel);
		outPos[0] += rockVel[0] * 0.045;
		outPos[1] += rockVel[1] * 0.045;
		outPos[2] += rockVel[2] * 0.045;
	}
	return true;
}

stock bool BotAI_GetEntityAimPoint(int ent, int kind, float outPos[3])
{
	return BotAI_GetEntityAimPointEx(ent, kind, false, outPos);
}

stock bool BotAI_GetEntityHeadPoint(int ent, int kind, float outPos[3])
{
	return BotAI_GetEntityAimPointEx(ent, kind, true, outPos);
}

stock bool BotAI_IsRiotInfected(int ent)
{
	if (ent <= MaxClients || !IsValidEntity(ent)) return false;
	static char model[96];
	GetEntPropString(ent, Prop_Data, "m_ModelName", model, sizeof(model));
	return (StrContains(model, "riot", false) != -1);
}

// Returns dot(riotForwardXY, dirFromRiotToBotXY):
//   < -0.25 => bot is cleanly behind Riot's UNARMORED back (shoot to kill!)
//   >= -0.25 => bot is facing Riot's BULLETPROOF front/side armor
stock float BotAI_GetRiotFrontDot(int riotEnt, const float botPos[3], float outRiotFwd[3], float outRiotRight[3])
{
	if (riotEnt <= MaxClients || !IsValidEntity(riotEnt))
	{
		outRiotFwd[0] = 1.0; outRiotFwd[1] = 0.0; outRiotFwd[2] = 0.0;
		outRiotRight[0] = 0.0; outRiotRight[1] = -1.0; outRiotRight[2] = 0.0;
		return 1.0;
	}
	float riotPos[3], riotAng[3];
	GetEntPropVector(riotEnt, Prop_Send, "m_vecOrigin", riotPos);
	GetEntPropVector(riotEnt, Prop_Send, "m_angRotation", riotAng);
	riotAng[0] = 0.0;
	riotAng[2] = 0.0;
	GetAngleVectors(riotAng, outRiotFwd, outRiotRight, NULL_VECTOR);

	float dx = botPos[0] - riotPos[0];
	float dy = botPos[1] - riotPos[1];
	float len = SquareRoot(dx * dx + dy * dy);
	if (len < 1.0) return 1.0;

	return (outRiotFwd[0] * (dx / len) + outRiotFwd[1] * (dy / len));
}

stock bool BotAI_HasOtherMoveOwner(int bot, int excludeMod = MOD_NONE)
{
	if (bot <= 0 || bot > MaxClients) return false;
	if (excludeMod != MOD_HAZARD      && g_bHazardEscaping[bot])      return true;
	if (excludeMod != MOD_TRIGGER     && g_bTriggerActive[bot])       return true;
	if (excludeMod != MOD_SAFEROOM    && g_bDoorClosingBot[bot])      return true;
	if (excludeMod != MOD_WITCH       && g_bWitchCrowning[bot])       return true;
	if (excludeMod != MOD_HORDE_THROW && g_bHordeThrowing[bot])       return true;
	if (excludeMod != MOD_TANK_KITE   && g_bCombatKitingTank[bot])    return true;
	if (excludeMod != MOD_DODGE       && g_bCombatChargingDodge[bot]) return true;
	if (excludeMod != MOD_RESCUE      && g_bFormationRescuing[bot])   return true;
	if (excludeMod != MOD_LADDER_CLR  && g_bLadderClearing[bot])      return true;
	if (excludeMod != MOD_ENDZONE     && g_bEndZoneEntering[bot])     return true;
	if (excludeMod != MOD_REVIVE      && g_bReviveGoing[bot])         return true;
	if (excludeMod != MOD_SCAVENGE    && g_bScavengeActive[bot])      return true;
	if (excludeMod != MOD_HORDE_HOLD  && g_bHordeHoldBot[bot])        return true;
	if (excludeMod != MOD_HEAL        && g_bBotHealChanneled[bot])    return true;
	if (excludeMod != MOD_JUMP        && g_bBotJumping[bot])          return true;
	return false;
}

// Safely cancels BOT_CMD_MOVE ONLY if no higher/other active module currently owns this bot's navigation!
stock void BotAI_SafeResetBotMove(int bot, int selfMod = MOD_NONE)
{
	if (bot <= 0 || bot > MaxClients || !BotAI_IsAliveBot(bot)) return;
	if (!BotAI_HasOtherMoveOwner(bot, selfMod) && !g_bElevClimbing[bot] && !g_bLadderWaiting[bot])
	{
		L4D2_CommandABot(bot, 0, BOT_CMD_RESET);
	}
}

stock bool BotAI_IsHigherPriorityThanScavenge(int bot)
{
	return (g_bHazardEscaping[bot] || g_bFormationRescuing[bot] || g_bTriggerActive[bot] || g_bHordeThrowing[bot] || g_bDoorClosingBot[bot] || g_bBotHealChanneled[bot] || g_bBotJumping[bot] || g_bLadderWaiting[bot] || g_bLadderClearing[bot] || g_bEndZoneEntering[bot] || g_bReviveGoing[bot] || g_bWitchCrowning[bot] || g_bCombatKitingTank[bot] || g_bCombatChargingDodge[bot]);
}

stock bool BotAI_IsHigherPriorityThanSquad(int bot)
{
	return (g_bHazardEscaping[bot] || g_bTriggerActive[bot] || g_bScavengeActive[bot] || g_bHordeHoldBot[bot] || g_bHordeThrowing[bot] || g_bDoorClosingBot[bot] || g_bBotHealChanneled[bot] || g_bBotJumping[bot] || g_bWitchCrowning[bot] || g_bReviveGoing[bot] || g_bLadderWaiting[bot] || g_bLadderClearing[bot] || g_bEndZoneEntering[bot] || g_bCombatKitingTank[bot] || g_bCombatChargingDodge[bot]);
}

// ====================================================================================================
// Human Line-of-Fire Avoidance Helpers (Never Step Into or Cross a Human Player's Muzzle!)
// ====================================================================================================

stock bool BotAI_IsHumanHoldingGun(int human)
{
	if (!BotAI_IsAliveHuman(human)) return false;
	if (L4D_IsPlayerPinned(human) || L4D_IsPlayerHangingFromLedge(human)) return false;

	int wpn = GetEntPropEnt(human, Prop_Send, "m_hActiveWeapon");
	if (wpn <= MaxClients || !IsValidEntity(wpn)) return false;

	if (wpn == GetPlayerWeaponSlot(human, 0)) return true;

	if (wpn == GetPlayerWeaponSlot(human, 1))
	{
		char cls[32];
		GetEntityClassname(wpn, cls, sizeof(cls));
		return (strcmp(cls, "weapon_pistol") == 0 || strcmp(cls, "weapon_pistol_magnum") == 0);
	}
	return false;
}

stock bool BotAI_IsHumanHoldingGunCached(int human, float now)
{
	if (!BotAI_IsAliveHuman(human)) return false;
	if (now < g_fCachedHumanGunTime[human]) return g_bCachedHumanGun[human];
	g_fCachedHumanGunTime[human] = now + 0.10;
	g_bCachedHumanGun[human]     = BotAI_IsHumanHoldingGun(human);
	return g_bCachedHumanGun[human];
}

// Computes horizontal forward/right vectors + pitch slope once per human per check
stock bool BotAI_GetHumanAimFrame(int human, float outEye[3], float outFwdXY[2], float outRightXY[2], float &outSlopeZ)
{
	float hAng[3], fwd3[3];
	GetClientEyePosition(human, outEye);
	GetClientEyeAngles(human, hAng);
	GetAngleVectors(hAng, fwd3, NULL_VECTOR, NULL_VECTOR);

	float lenXY = SquareRoot(fwd3[0] * fwd3[0] + fwd3[1] * fwd3[1]);
	if (lenXY < 0.15) return false;

	outFwdXY[0]   = fwd3[0] / lenXY;
	outFwdXY[1]   = fwd3[1] / lenXY;
	outRightXY[0] = outFwdXY[1];
	outRightXY[1] = -outFwdXY[0];
	outSlopeZ     = fwd3[2] / lenXY;
	return true;
}

stock bool BotAI_ProjectPointOnFrame(const float pt[3], const float hEye[3], const float fwdXY[2], const float rightXY[2], float slopeZ, float &outAlong, float &outLat)
{
	float rx = pt[0] - hEye[0];
	float ry = pt[1] - hEye[1];

	outAlong = rx * fwdXY[0] + ry * fwdXY[1];
	outLat   = rx * rightXY[0] + ry * rightXY[1];
	if (outAlong < 16.0) return false;

	float rayZ = hEye[2] + slopeZ * outAlong;
	return (FloatAbs((pt[2] + 36.0) - rayZ) <= 64.0);
}

// Projects a world point onto a human player's horizontal aim corridor (returns true if in front & within height band)
stock bool BotAI_ProjectOntoHumanAim(int human, const float pt[3], float &outAlong, float &outLat, float outFwdXY[2], float outRightXY[2])
{
	float hEye[3], slopeZ;
	if (!BotAI_GetHumanAimFrame(human, hEye, outFwdXY, outRightXY, slopeZ)) return false;
	return BotAI_ProjectPointOnFrame(pt, hEye, outFwdXY, outRightXY, slopeZ, outAlong, outLat);
}

// Checks whether a target point lands inside a specific human's (or ANY alive human's if human == 0) current firing corridor
stock bool BotAI_IsPointInHumanFireLine(int human, const float pt[3], float halfWidth = 48.0, float maxDist = 300.0, bool useCache = false)
{
	if (!g_bAvoidFireline) return false;

	if (human == 0)
	{
		for (int h = 1; h <= MaxClients; h++)
		{
			if (BotAI_IsPointInHumanFireLine(h, pt, halfWidth, maxDist, useCache))
			{
				return true;
			}
		}
		return false;
	}

	if (useCache)
	{
		if (!BotAI_IsHumanHoldingGunCached(human, GetGameTime())) return false;
	}
	else if (!BotAI_IsHumanHoldingGun(human))
	{
		return false;
	}

	float hEye[3], fXY[2], rXY[2], slopeZ, along, lat;
	if (!BotAI_GetHumanAimFrame(human, hEye, fXY, rXY, slopeZ)) return false;
	if (!BotAI_ProjectPointOnFrame(pt, hEye, fXY, rXY, slopeZ, along, lat)) return false;
	if (along > maxDist || FloatAbs(lat) >= halfWidth) return false;

	float ptChest[3];
	ptChest = pt; ptChest[2] += 36.0;
	return BotAI_HasWorldLOS(human, hEye, ptChest);
}

// Nudges a planned bot slot (formation / horde wall) sideways (or behind human!) out of the human's active aiming corridor!
// When calm (non-horde) and human is stationary & NOT firing, keep planned slots steady so mouse panning never makes bots fidget.
// During an active horde, ALWAYS keep planned slots clear of the human's gun line!
stock void BotAI_NudgeSlotOutOfHumanFireLine(int human, float slotPos[3], float halfWidth = 54.0, float maxDist = 320.0)
{
	if (!g_bAvoidFireline || !BotAI_IsHumanHoldingGun(human)) return;

	bool firingNow = ((GetGameTime() - g_fHumanLastFire[human]) <= 1.50);
	if (!firingNow && !g_bHordeActive)
	{
		float hVel[3];
		GetEntPropVector(human, Prop_Data, "m_vecVelocity", hVel);
		if ((hVel[0] * hVel[0] + hVel[1] * hVel[1]) < 4900.0) // < 70 u/s stationary calm camera look
		{
			return;
		}
	}

	float hEye[3], fXY[2], rXY[2], slopeZ, along, lat;
	if (!BotAI_GetHumanAimFrame(human, hEye, fXY, rXY, slopeZ)) return;
	if (!BotAI_ProjectPointOnFrame(slotPos, hEye, fXY, rXY, slopeZ, along, lat)) return;
	if (along > maxDist || FloatAbs(lat) >= halfWidth) return;

	float ptChest[3];
	ptChest = slotPos; ptChest[2] += 36.0;
	if (!BotAI_HasWorldLOS(human, hEye, ptChest)) return;

	// During a horde with rear-guard enabled, prefer pulling slots cleanly BEHIND the human's aiming plane first!
	if (g_bHordeActive && g_bHordeRearGuard && along <= 170.0)
	{
		float hPos[3];
		GetClientAbsOrigin(human, hPos);
		float sideSignB = (lat >= 0.0) ? 1.0 : -1.0;
		float backCand[3];
		backCand[0] = hPos[0] - fXY[0] * 78.0 + rXY[0] * (sideSignB * 48.0);
		backCand[1] = hPos[1] - fXY[1] * 78.0 + rXY[1] * (sideSignB * 48.0);
		backCand[2] = hPos[2];
		if (BotAI_HasWalkableDirectPath(human, hPos, backCand) && !BotAI_IsHazardNear(backCand, 15625.0))
		{
			slotPos[0] = backCand[0];
			slotPos[1] = backCand[1];
			return;
		}
	}

	float sideSign = (lat >= 0.0) ? 1.0 : -1.0;
	float push = (halfWidth + 16.0) - FloatAbs(lat);
	if (push < 28.0) push = 28.0;

	// Try pushing to the nearer open side first (verifying player hull + solid ground underneath!)
	for (int attempt = 0; attempt < 2; attempt++)
	{
		float sgn = (attempt == 0) ? sideSign : -sideSign;
		float stepDir[2];
		stepDir[0] = rXY[0] * sgn;
		stepDir[1] = rXY[1] * sgn;
		if (BotAI_IsSafeLateralStep(human, slotPos, stepDir, push))
		{
			slotPos[0] += stepDir[0] * push;
			slotPos[1] += stepDir[1] * push;
			return;
		}
	}
}

// Verifies a short horizontal evasive sidestep has BOTH player-hull clearance (catches low railings/curbs/props),
// continuous solid ground underneath (midpoint + endpoint + open overshoot margin), AND valid NavMesh at destination
// (never shoves a bot sideways off stairs, bridges, catwalks, or rooftop edges!).
stock bool BotAI_IsSafeLateralStep(int bot, const float botPos[3], const float dirXY[2], float stepDist)
{
	float dest[3];
	dest[0] = botPos[0] + dirXY[0] * stepDist;
	dest[1] = botPos[1] + dirXY[1] * stepDist;
	dest[2] = botPos[2];

	float frac;
	if (!BotAI_TraceWalkStep(bot, botPos, dest, frac))
	{
		return false;
	}

	// Check midpoint AND destination solid floor
	float flStart[3], flEnd[3], hitPt[3];
	if (stepDist >= 32.0)
	{
		flStart[0] = botPos[0] + dirXY[0] * (stepDist * 0.5);
		flStart[1] = botPos[1] + dirXY[1] * (stepDist * 0.5);
		flStart[2] = botPos[2] + 22.0;
		flEnd[0]   = flStart[0];
		flEnd[1]   = flStart[1];
		flEnd[2]   = botPos[2] - 46.0;
		TR_TraceRayFilter(flStart, flEnd, MASK_PLAYERSOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, bot);
		if (!TR_DidHit()) return false;
	}

	flStart[0] = dest[0];
	flStart[1] = dest[1];
	flStart[2] = botPos[2] + 22.0;
	flEnd[0]   = dest[0];
	flEnd[1]   = dest[1];
	flEnd[2]   = botPos[2] - 46.0;
	TR_TraceRayFilter(flStart, flEnd, MASK_PLAYERSOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, bot);
	if (!TR_DidHit()) return false;

	TR_GetEndPosition(hitPt);
	if (!BotAI_IsPointOnWalkableNav(hitPt, 40.0, 6.0, false))
	{
		return false;
	}

	// Overshoot margin: if 20u beyond dest is NOT stopped by a wall, verify there is no sheer cliff right past dest!
	float overPos[3];
	overPos[0] = dest[0] + dirXY[0] * 20.0;
	overPos[1] = dest[1] + dirXY[1] * 20.0;
	overPos[2] = hitPt[2];
	float overFrac;
	if (BotAI_TraceWalkStep(bot, hitPt, overPos, overFrac))
	{
		flStart[0] = overPos[0];
		flStart[1] = overPos[1];
		flStart[2] = hitPt[2] + 22.0;
		flEnd[0]   = overPos[0];
		flEnd[1]   = overPos[1];
		flEnd[2]   = hitPt[2] - 58.0;
		TR_TraceRayFilter(flStart, flEnd, MASK_PLAYERSOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, bot);
		if (!TR_DidHit()) return false;
	}

	return true;
}

// Live OnPlayerRunCmd guard: prevents ANY bot movement (formation, horde hold, scavenge, or native AI)
// from stepping into / crossing a human player's gun line, and smoothly sidesteps (or crouches in 1-lane hallways)!
stock bool BotAI_ApplyHumanFireLineAvoidance(int bot, int &buttons, float vel[3], const float angles[3])
{
	if (!g_bAvoidFireline || !BotAI_IsAliveBot(bot)) return false;
	if (g_bHazardEscaping[bot] || g_bTriggerPressingUse[bot] || g_bHordeThrowing[bot] || g_bDoorClosingBot[bot] || g_bBotHealChanneled[bot] || g_bBotJumping[bot]) return false;
	if (g_bLadderClearing[bot] || g_bEndZoneEntering[bot] || g_bWitchCrowning[bot] || g_bCombatKitingTank[bot] || g_bCombatChargingDodge[bot] || g_bFormationRescuing[bot]) return false;

	float now = GetGameTime();
	if (BotAI_IsInEndSafeOrEscapeCached(bot, now)) return false;
	if (L4D_IsPlayerIncapacitated(bot) || L4D_IsPlayerPinned(bot) || L4D_IsPlayerHangingFromLedge(bot)) return false;
	if (GetEntityMoveType(bot) == MOVETYPE_LADDER) return false;
	if (GetEntPropEnt(bot, Prop_Send, "m_reviveTarget") > 0 || GetEntProp(bot, Prop_Send, "m_iCurrentUseAction") != 0) return false;

	// Short 0.06s trace throttle per bot: smoothly reuses previous evasive decision across back-to-back ticks
	if (now < g_fFireLineNextTrace[bot])
	{
		if (g_bFireLineLastAction[bot])
		{
			BotAI_SetWorldMoveVelocity(angles, g_fFireLineLastWorldVel[bot][0], g_fFireLineLastWorldVel[bot][1], vel);
			if (g_bFireLineLastDuck[bot]) buttons |= IN_DUCK;
			else buttons &= ~IN_DUCK;
			if ((g_fFireLineLastWorldVel[bot][0] * g_fFireLineLastWorldVel[bot][0] + g_fFireLineLastWorldVel[bot][1] * g_fFireLineLastWorldVel[bot][1]) > 100.0)
			{
				g_bBotDirectStrafe[bot] = true;
			}
			return true;
		}
		return false;
	}
	g_fFireLineNextTrace[bot]  = now + 0.06;
	g_bFireLineLastAction[bot] = false;

	bool inStartSafe = !L4D_HasAnySurvivorLeftSafeArea();

	float botPos[3], botChest[3];
	GetClientAbsOrigin(bot, botPos);
	botChest = botPos; botChest[2] += 36.0;

	// Compute bot's current world horizontal movement direction from local vel[0]/vel[1]
	float yawOnly[3], bFwd[3], bRight[3];
	yawOnly[0] = 0.0;
	yawOnly[1] = angles[1];
	yawOnly[2] = 0.0;
	GetAngleVectors(yawOnly, bFwd, bRight, NULL_VECTOR);

	float wVx = bFwd[0] * vel[0] + bRight[0] * vel[1];
	float wVy = bFwd[1] * vel[0] + bRight[1] * vel[1];
	float moveSpd = SquareRoot(wVx * wVx + wVy * wVy);

	// Predicted position 0.25s ahead along current movement vector (at least 48u probe when moving)
	float predPos[3], predChest[3];
	predPos = botPos;
	if (moveSpd > 25.0)
	{
		float stepDist = moveSpd * 0.26;
		if (stepDist < 48.0) stepDist = 48.0;
		if (stepDist > 90.0) stepDist = 90.0;
		predPos[0] += (wVx / moveSpd) * stepDist;
		predPos[1] += (wVy / moveSpd) * stepDist;
	}
	predChest = predPos; predChest[2] += 36.0;

	float hPos[3], hEye[3], fXY[2], rXY[2], slopeZ;
	for (int h = 1; h <= MaxClients; h++)
	{
		if (!BotAI_IsHumanHoldingGunCached(h, now)) continue;

		bool firingNow  = ((now - g_fHumanLastFire[h]) <= 1.65);
		bool activeFire = (firingNow || g_bHordeActive);
		if ((inStartSafe || BotAI_IsInEndSafeOrEscapeCached(h, now) || g_bReviveGoing[bot] || g_bWitchStealth[bot]) && !firingNow) continue;

		GetClientAbsOrigin(h, hPos);
		float dzHuman = FloatAbs(hPos[2] - botPos[2]);
		bool onStairOrDiffFloor = (g_bElevClimbing[bot] || dzHuman >= 40.0);

		// Never block, crouch-freeze, or shove bots off stairs when human is merely looking down the stairs without actively firing!
		if (onStairOrDiffFloor && (now - g_fHumanLastFire[h]) > 0.55) continue;

		if (!BotAI_GetHumanAimFrame(h, hEye, fXY, rXY, slopeZ)) continue;

		float maxDist = activeFire ? 420.0 : 260.0;
		float corrW   = activeFire ? 54.0  : 38.0;

		float along, lat;
		bool curInFront = BotAI_ProjectPointOnFrame(botPos, hEye, fXY, rXY, slopeZ, along, lat);

		// CASE 1: Bot is ALREADY inside the human's firing corridor!
		if (curInFront && along <= maxDist && FloatAbs(lat) < corrW)
		{
			if (!activeFire && moveSpd <= 30.0) continue;
			if (!BotAI_HasWorldLOS(h, hEye, botChest)) continue;

			if (!onStairOrDiffFloor)
			{
				float exitSign = (lat >= 0.0) ? 1.0 : -1.0;
				if (FloatAbs(lat) < 4.0) exitSign = ((bot % 2) == 0) ? 1.0 : -1.0;

				for (int attempt = 0; attempt < 2; attempt++)
				{
					float sgn = (attempt == 0) ? exitSign : -exitSign;
					float stepDir[2];
					stepDir[0] = rXY[0] * sgn;
					stepDir[1] = rXY[1] * sgn;
					if (!BotAI_IsSafeLateralStep(bot, botPos, stepDir, 48.0)) continue;

					// Avoid sidestepping straight into another human's active firing corridor
					float candPos[3];
					candPos[0] = botPos[0] + stepDir[0] * 48.0;
					candPos[1] = botPos[1] + stepDir[1] * 48.0;
					candPos[2] = botPos[2];
					bool hitsOtherHuman = false;
					for (int h2 = 1; h2 <= MaxClients; h2++)
					{
						if (h2 != h && BotAI_IsPointInHumanFireLine(h2, candPos, 42.0, 320.0, true))
						{
							hitsOtherHuman = true;
							break;
						}
					}
					if (hitsOtherHuman) continue;

					// During horde rear-guard, blend a gentle backward pull when close in front of human so bot exits behind!
					float evVx = stepDir[0] * 225.0;
					float evVy = stepDir[1] * 225.0;
					if (g_bHordeActive && g_bHordeRearGuard && along < 180.0)
					{
						float backDir[2];
						backDir[0] = -fXY[0];
						backDir[1] = -fXY[1];
						if (BotAI_IsSafeLateralStep(bot, candPos, backDir, 36.0))
						{
							evVx = (stepDir[0] * 0.78 - fXY[0] * 0.62) * 235.0;
							evVy = (stepDir[1] * 0.78 - fXY[1] * 0.62) * 235.0;
						}
					}
					vel[0] = evVx * bFwd[0]   + evVy * bFwd[1];
					vel[1] = evVx * bRight[0] + evVy * bRight[1];
					buttons &= ~IN_DUCK;
					g_bFireLineLastAction[bot]      = true;
					g_fFireLineLastWorldVel[bot][0] = evVx;
					g_fFireLineLastWorldVel[bot][1] = evVy;
					g_bFireLineLastDuck[bot]        = false;
					g_bBotDirectStrafe[bot]         = true;
					return true;
				}
			}

			// Narrow 1-person doorway/stairway/hallway: crouch to let human shoot overhead while firing or holding a horde choke!
			bool commonTooClose = ((now - g_fBotNearestCommonTime[bot]) <= 0.25)
				? (g_fBotNearestCommonDistSqr[bot] <= 6400.0)
				: false;
			if (activeFire && along >= 32.0 && along <= 260.0 && !commonTooClose)
			{
				vel[0] = 0.0;
				vel[1] = 0.0;
				buttons |= IN_DUCK;
				g_bFireLineLastAction[bot]      = true;
				g_fFireLineLastWorldVel[bot][0] = 0.0;
				g_fFireLineLastWorldVel[bot][1] = 0.0;
				g_bFireLineLastDuck[bot]        = true;
				return true;
			}
			continue;
		}

		// CASE 2: Bot is outside the firing corridor, check if its current movement is ABOUT TO STEP INTO / CROSS it!
		if (moveSpd <= 25.0) continue;

		float pAlong, pLat;
		if (!BotAI_ProjectPointOnFrame(predPos, hEye, fXY, rXY, slopeZ, pAlong, pLat)) continue;
		if (pAlong > maxDist) continue;

		bool entering = (FloatAbs(pLat) < (corrW + 6.0));
		bool crossing = (curInFront && (lat * pLat < 0.0));
		if (!entering && !crossing) continue;

		// Check LOS to the predicted corner entry point (or current chest) so corner ambushes into muzzle are caught!
		if (!BotAI_HasWorldLOS(h, hEye, predChest) && !BotAI_HasWorldLOS(h, hEye, botChest)) continue;

		float vAlong = wVx * fXY[0] + wVy * fXY[1];
		float vLat   = wVx * rXY[0] + wVy * rXY[1];

		if (curInFront)
		{
			if (lat >= 0.0 && vLat < 0.0) vLat = 0.0;
			else if (lat < 0.0 && vLat > 0.0) vLat = 0.0;
		}
		else
		{
			// Approaching from beside/behind human into the firing cone -> block forward push into the muzzle cone!
			if (vAlong > 0.0) vAlong = 0.0;
		}

		if (!onStairOrDiffFloor && curInFront && along < 240.0 && FloatAbs(vAlong) < 110.0)
		{
			float backDir[2];
			backDir[0] = -fXY[0];
			backDir[1] = -fXY[1];
			if (BotAI_IsSafeLateralStep(bot, botPos, backDir, 44.0))
			{
				vAlong = -195.0; // Step behind the human's back to cross safely!
			}
		}

		float safeVx = fXY[0] * vAlong + rXY[0] * vLat;
		float safeVy = fXY[1] * vAlong + rXY[1] * vLat;
		float safeSpdSqr = safeVx * safeVx + safeVy * safeVy;

		if (!activeFire && safeSpdSqr < 1600.0) continue;

		// Never push bot sideways/backward off a cliff/rooftop edge while deflecting around fireline!
		if (safeSpdSqr >= 400.0)
		{
			float sSpd = SquareRoot(safeSpdSqr);
			float sDir[2];
			sDir[0] = safeVx / sSpd;
			sDir[1] = safeVy / sSpd;
			if (BotAI_HasLedgeDropAhead(bot, botPos, sDir[0], sDir[1], 36.0, 54.0, true))
			{
				safeVx = 0.0;
				safeVy = 0.0;
				safeSpdSqr = 0.0;
			}
		}

		vel[0] = safeVx * bFwd[0]   + safeVy * bFwd[1];
		vel[1] = safeVx * bRight[0] + safeVy * bRight[1];
		g_bFireLineLastAction[bot]      = true;
		g_fFireLineLastWorldVel[bot][0] = safeVx;
		g_fFireLineLastWorldVel[bot][1] = safeVy;
		g_bFireLineLastDuck[bot]        = ((buttons & IN_DUCK) != 0);
		if (safeSpdSqr >= 400.0) g_bBotDirectStrafe[bot] = true;
		return true;
	}

	return false;
}

// Priority 4.5 (Final Anti-Ledge-Fall Safety Guard):
//   - Prevents BOTH plugin horizontal steering (Tank kite, Charger dodge, Formation/Horde strafe, Fireline dodge)
//     AND native bot AI from accidentally walking or blindly jumping over rooftop parapets / cliff edges into ledge-hang!
//   - Allows normal stairs, ramps, curbs, ladder-top mounts, verified human jump shortcuts, and legitimate drop-downs
//     when following a human leader who has already dropped below onto walkable lower NavMesh.
stock bool BotAI_ApplyLedgeFallGuard(int bot, int &buttons, float vel[3], const float angles[3])
{
	if (!BotAI_IsAliveBot(bot)) return false;
	if (g_bBotJumping[bot] || g_bBotHealChanneled[bot] || g_bTriggerPressingUse[bot]) return false;
	if (L4D_IsPlayerIncapacitated(bot) || L4D_IsPlayerPinned(bot) || L4D_IsPlayerHangingFromLedge(bot)) return false;
	if (GetEntityMoveType(bot) == MOVETYPE_LADDER) return false;
	if ((GetEntityFlags(bot) & FL_ONGROUND) == 0) return false;

	bool wantsJump = ((buttons & IN_JUMP) != 0);

	float yawOnly[3], bFwd[3], bRight[3];
	yawOnly[0] = 0.0;
	yawOnly[1] = angles[1];
	yawOnly[2] = 0.0;
	GetAngleVectors(yawOnly, bFwd, bRight, NULL_VECTOR);

	float inFwd   = vel[0];
	float inRight = vel[1];
	if (FloatAbs(inFwd) < 10.0 && FloatAbs(inRight) < 10.0)
	{
		if ((buttons & IN_FORWARD) != 0)   inFwd   += 220.0;
		if ((buttons & IN_BACK) != 0)      inFwd   -= 220.0;
		if ((buttons & IN_MOVERIGHT) != 0) inRight += 220.0;
		if ((buttons & IN_MOVELEFT) != 0)  inRight -= 220.0;
	}

	float wVx = bFwd[0] * inFwd + bRight[0] * inRight;
	float wVy = bFwd[1] * inFwd + bRight[1] * inRight;
	float moveSpd = SquareRoot(wVx * wVx + wVy * wVy);

	if (moveSpd < 20.0 && !wantsJump)
	{
		g_bLedgeLastAction[bot] = false;
		return false;
	}

	float now = GetGameTime();
	if (!wantsJump && now < g_fLedgeNextTrace[bot])
	{
		if (g_bLedgeLastAction[bot])
		{
			if (g_bLedgeLastBlockJump[bot]) buttons &= ~IN_JUMP;
			if (g_bLedgeLastBrake[bot])
			{
				vel[0] = 0.0;
				vel[1] = 0.0;
				buttons &= ~(IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT | IN_JUMP);
			}
			else
			{
				BotAI_SetWorldMoveVelocity(angles, g_fLedgeLastWorldVel[bot][0], g_fLedgeLastWorldVel[bot][1], vel);
				buttons &= ~(IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT | IN_JUMP);
			}
			return true;
		}
		return false;
	}

	g_fLedgeNextTrace[bot]     = now + 0.04;
	g_bLedgeLastAction[bot]    = false;
	g_bLedgeLastBrake[bot]     = false;
	g_bLedgeLastBlockJump[bot] = false;

	float botPos[3];
	GetClientAbsOrigin(bot, botPos);

	float dirX, dirY;
	if (moveSpd >= 20.0)
	{
		dirX = wVx / moveSpd;
		dirY = wVy / moveSpd;
	}
	else
	{
		float physVel[3];
		GetEntPropVector(bot, Prop_Data, "m_vecVelocity", physVel);
		float pSpd = SquareRoot(physVel[0] * physVel[0] + physVel[1] * physVel[1]);
		if (pSpd >= 25.0)
		{
			dirX = physVel[0] / pSpd;
			dirY = physVel[1] / pSpd;
		}
		else
		{
			dirX = bFwd[0];
			dirY = bFwd[1];
		}
	}

	// Check whether any alive human leader is genuinely below the bot (legitimate map drop-down progression)
	bool humanBelow = false;
	float hPos[3];
	for (int h = 1; h <= MaxClients; h++)
	{
		if (!BotAI_IsAliveHuman(h)) continue;
		GetClientAbsOrigin(h, hPos);
		if (hPos[2] < (botPos[2] - 54.0) && BotAI_GetDistXY(botPos, hPos) <= 680.0)
		{
			humanBelow = true;
			break;
		}
	}

	bool pluginMove = g_bBotDirectStrafe[bot] || g_bCombatKitingTank[bot] || g_bCombatChargingDodge[bot];
	bool changed = false;

	// ---- Guard A: Block blind IN_JUMP over rooftop parapets / railings into sheer drops! ----
	if (wantsJump)
	{
		float jumpMaxDrop = humanBelow ? 220.0 : 88.0;
		bool jumpDangerous = false;

		static const float jProbes[2] = { 54.0, 82.0 };
		float jfS[3], jfE[3], jHit[3];
		for (int p = 0; p < 2; p++)
		{
			jfS[0] = botPos[0] + dirX * jProbes[p];
			jfS[1] = botPos[1] + dirY * jProbes[p];
			jfS[2] = botPos[2] + 62.0;
			jfE[0] = jfS[0];
			jfE[1] = jfS[1];
			jfE[2] = botPos[2] - jumpMaxDrop;

			TR_TraceRayFilter(jfS, jfE, MASK_PLAYERSOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, bot);
			if (!TR_DidHit())
			{
				jumpDangerous = true;
				break;
			}
			TR_GetEndPosition(jHit);
			if (!humanBelow && !BotAI_IsPointOnWalkableNav(jHit, 46.0, 12.0, false))
			{
				jumpDangerous = true;
				break;
			}
		}

		if (jumpDangerous)
		{
			buttons &= ~IN_JUMP;
			g_bLedgeLastBlockJump[bot] = true;
			changed = true;
		}
	}

	// ---- Guard B: Prevent walking/strafing off open rooftop edges, balconies, bridges & lethal cliffs! ----
	if (moveSpd < 20.0) return changed;

	float walkMaxDrop = pluginMove ? 58.0 : (humanBelow ? 220.0 : 90.0);
	bool walkDangerous = false;

	static const float wProbes[2] = { 26.0, 46.0 };
	static const float waistMins[3] = { -10.0, -10.0, 20.0 };
	static const float waistMaxs[3] = {  10.0,  10.0, 54.0 };

	for (int p = 0; p < 2; p++)
	{
		float probePt[3];
		probePt[0] = botPos[0] + dirX * wProbes[p];
		probePt[1] = botPos[1] + dirY * wProbes[p];
		probePt[2] = botPos[2];

		// If a solid wall / parapet physically stops walking at waist height, bot cannot walk through it on foot!
		TR_TraceHullFilter(botPos, probePt, waistMins, waistMaxs, MASK_PLAYERSOLID, BotAI_TraceFilter_SightBlockers, bot);
		if (TR_DidHit())
		{
			break;
		}

		float wfS[3], wfE[3], wHit[3];
		wfS[0] = probePt[0];
		wfS[1] = probePt[1];
		wfS[2] = botPos[2] + 22.0;
		wfE[0] = probePt[0];
		wfE[1] = probePt[1];
		wfE[2] = botPos[2] - walkMaxDrop;

		TR_TraceRayFilter(wfS, wfE, MASK_PLAYERSOLID, RayType_EndPoint, BotAI_TraceFilter_SightBlockers, bot);
		if (!TR_DidHit())
		{
			walkDangerous = true;
			break;
		}

		TR_GetEndPosition(wHit);
		if (pluginMove && !BotAI_IsPointOnWalkableNav(wHit, 42.0, 8.0, false))
		{
			walkDangerous = true;
			break;
		}
		if (!pluginMove && !humanBelow && (botPos[2] - wHit[2]) > 64.0 && !BotAI_IsPointOnWalkableNav(wHit, 46.0, 12.0, true))
		{
			walkDangerous = true;
			break;
		}
	}

	if (!walkDangerous) return changed;

	// Never stop native AI from intentionally mounting a downward ladder top (when NOT being pushed by plugin strafe!)
	if (!pluginMove)
	{
		Address curArea = L4D_GetLastKnownArea(bot);
		if (curArea != Address_Null)
		{
			if (g_hLedgeLadderTmp == null) g_hLedgeLadderTmp = new ArrayList();
			g_hLedgeLadderTmp.Clear();
			if (L4D_NavArea_GetLadder(curArea, g_hLedgeLadderTmp) > 0)
			{
				return changed;
			}
		}
	}

	// Smooth edge-slide: redirect velocity along a verified safe rooftop tangent (+75/-75/+105/-105 deg)
	// so the bot glides cleanly along the ledge instead of freezing or slipping over the brink!
	float baseRad = ArcTangent2(dirY, dirX);
	static const float slideDegs[4] = { 75.0, -75.0, 105.0, -105.0 };
	float slideSpeed = (moveSpd > 210.0) ? 210.0 : moveSpd;
	if (slideSpeed < 150.0) slideSpeed = 150.0;

	for (int s = 0; s < 4; s++)
	{
		float sRad = baseRad + DegToRad(slideDegs[s]);
		float sDir[2];
		sDir[0] = Cosine(sRad);
		sDir[1] = Sine(sRad);
		if (BotAI_IsSafeLateralStep(bot, botPos, sDir, 42.0))
		{
			float svX = sDir[0] * slideSpeed;
			float svY = sDir[1] * slideSpeed;
			BotAI_SetWorldMoveVelocity(angles, svX, svY, vel);
			buttons &= ~(IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT | IN_JUMP);
			g_bLedgeLastAction[bot]       = true;
			g_bLedgeLastBrake[bot]        = false;
			g_bLedgeLastBlockJump[bot]    = true;
			g_fLedgeLastWorldVel[bot][0]  = svX;
			g_fLedgeLastWorldVel[bot][1]  = svY;
			return true;
		}
	}

	// Corner / narrow ledge with no safe tangent: counter-brake physical momentum if sliding toward cliff, else hard stop!
	float physVel[3];
	GetEntPropVector(bot, Prop_Data, "m_vecVelocity", physVel);
	float physToward = physVel[0] * dirX + physVel[1] * dirY;
	if (physToward > 35.0)
	{
		float backDir[2];
		backDir[0] = -dirX;
		backDir[1] = -dirY;
		if (BotAI_IsSafeLateralStep(bot, botPos, backDir, 36.0))
		{
			float bvX = backDir[0] * 175.0;
			float bvY = backDir[1] * 175.0;
			BotAI_SetWorldMoveVelocity(angles, bvX, bvY, vel);
			buttons &= ~(IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT | IN_JUMP);
			g_bLedgeLastAction[bot]       = true;
			g_bLedgeLastBrake[bot]        = false;
			g_bLedgeLastBlockJump[bot]    = true;
			g_fLedgeLastWorldVel[bot][0]  = bvX;
			g_fLedgeLastWorldVel[bot][1]  = bvY;
			return true;
		}
	}

	vel[0] = 0.0;
	vel[1] = 0.0;
	buttons &= ~(IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT | IN_JUMP);
	g_bLedgeLastAction[bot]    = true;
	g_bLedgeLastBrake[bot]     = true;
	g_bLedgeLastBlockJump[bot] = true;
	return true;
}
