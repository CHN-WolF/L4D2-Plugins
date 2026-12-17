// ====================================================================================================
// Module 2: Physical Non-Telekinetic Auto-Close Doors (Ending Saferoom + Tactical Normal Doors)
//   - Bots MUST physically walk within arm's reach (<= 88~92u XY), have clear LOS, and face the door!
//   - ZERO telekinetic ("隔空关门") door closing; never slams a door on a teammate on the other side!
// ====================================================================================================

#define DOOR_STATE_CLOSED  0
#define DOOR_STATE_OPENING 1
#define DOOR_STATE_OPEN    2
#define DOOR_STATE_CLOSING 3

#define SF_DOOR_NO_USE     32768
#define DOOR_TRACK_MAX     32

ConVar g_hDoorEnable;
ConVar g_hDoorDelay;
ConVar g_hDoorRetry;
ConVar g_hDoorMaxDist;
ConVar g_hDoorIgnoreIncap;
ConVar g_hDoorAllBotOnly;
ConVar g_hDoorNormalEnable;
ConVar g_hDoorReachDist;

bool  g_bDoorEnable       = true;
float g_fDoorDelay        = 1.0;
float g_fDoorRetry        = 2.5;
float g_fDoorMaxDist      = 92.0;
bool  g_bDoorIgnoreIncap  = false;
bool  g_bDoorAllBotOnly   = false;
bool  g_bDoorNormalEnable = true;
float g_fDoorReachDist    = 88.0;

Handle g_hDoorTimer       = null;
float  g_fDoorMetSince    = 0.0;
float  g_fDoorLastTry     = 0.0;
bool   g_bDoorRoundActive = false;

// Per-bot physical door-closing state
int   g_iDoorTargetRef[MAXPLAYERS + 1];
bool  g_bDoorTargetIsSafe[MAXPLAYERS + 1];
float g_fDoorWalkGoal[MAXPLAYERS + 1][3];
float g_fDoorLookPos[MAXPLAYERS + 1][3];
float g_fDoorStartTime[MAXPLAYERS + 1];
float g_fDoorLastMoveCmd[MAXPLAYERS + 1];
float g_fDoorFaceStart[MAXPLAYERS + 1];

// Ring-buffer cooldown / recent human-open tracker for normal doors (zero 2048-sized static bloat)
int   g_iDoorHistRef[DOOR_TRACK_MAX];
float g_fDoorHistBotCD[DOOR_TRACK_MAX];
float g_fDoorHistHumanOpen[DOOR_TRACK_MAX];
int   g_iDoorHistNext = 0;

void Saferoom_Init()
{
	g_hDoorEnable       = CreateConVar("l4d2_bot_ai_saferoom_enable", "1", "[安全室关门] 0=关闭, 1=开启电脑在终点安全室亲自走到门前关门", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hDoorDelay        = CreateConVar("l4d2_bot_ai_saferoom_delay", "1.0", "[安全室关门] 全员进入终点安全室后延迟去关门时间(秒)", FCVAR_NOTIFY, true, 0.0, true, 10.0);
	g_hDoorRetry        = CreateConVar("l4d2_bot_ai_saferoom_retry", "2.5", "[安全室关门] 关门失败或被重开后的重试冷却(秒)", FCVAR_NOTIFY, true, 0.5, true, 15.0);
	g_hDoorMaxDist      = CreateConVar("l4d2_bot_ai_saferoom_max_dist", "92.0", "[安全室关门] 电脑必须先亲自走到安全门旁此物理距离内才会关门(绝不隔空关门)", FCVAR_NOTIFY, true, 55.0, true, 120.0);
	g_hDoorIgnoreIncap  = CreateConVar("l4d2_bot_ai_saferoom_ignore_incap", "0", "[安全室关门] 0=门外有倒地队友不关门, 1=忽略门外倒地队友", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hDoorAllBotOnly   = CreateConVar("l4d2_bot_ai_saferoom_all_bot_only", "0", "[安全室关门] 0=真人电脑同在也自动关, 1=仅全电脑时关门", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hDoorNormalEnable = CreateConVar("l4d2_bot_ai_door_auto_close", "1", "[自动关门] 0=关闭, 1=AI过门后或尸潮守房时亲自走近关闭普通门(绝不隔空关门、不夹队友)", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hDoorReachDist    = CreateConVar("l4d2_bot_ai_door_reach_dist", "88.0", "[自动关门] AI伸手关闭普通门的最大物理距离(超过必须先走过去，绝不隔空关门)", FCVAR_NOTIFY, true, 55.0, true, 105.0);

	g_hDoorEnable.AddChangeHook(Saferoom_OnCvarChanged);
	g_hDoorDelay.AddChangeHook(Saferoom_OnCvarChanged);
	g_hDoorRetry.AddChangeHook(Saferoom_OnCvarChanged);
	g_hDoorMaxDist.AddChangeHook(Saferoom_OnCvarChanged);
	g_hDoorIgnoreIncap.AddChangeHook(Saferoom_OnCvarChanged);
	g_hDoorAllBotOnly.AddChangeHook(Saferoom_OnCvarChanged);
	g_hDoorNormalEnable.AddChangeHook(Saferoom_OnCvarChanged);
	g_hDoorReachDist.AddChangeHook(Saferoom_OnCvarChanged);

	g_bDoorRoundActive = true;
	Saferoom_ResetState(false);
}

void Saferoom_OnCvarChanged(ConVar convar, const char[] oldValue, const char[] newValue)
{
	Saferoom_RefreshCvars();
	for (int i = 1; i <= MaxClients; i++)
	{
		if (!g_bDoorClosingBot[i]) continue;
		if ((g_bDoorTargetIsSafe[i] && !g_bDoorEnable) || (!g_bDoorTargetIsSafe[i] && !g_bDoorNormalEnable))
		{
			Saferoom_ClearBot(i, true);
		}
	}
	if (!g_bDoorEnable && !g_bDoorNormalEnable)
	{
		Saferoom_ResetState(true);
	}
}

void Saferoom_OnTakeDamagePost(int victim, float damage)
{
	if (damage > 0.0 && victim > 0 && victim <= MaxClients && g_bDoorClosingBot[victim])
	{
		// Immediately abort door-closing when attacked so bot defends itself instead of staring at the door!
		Saferoom_ClearBot(victim, true);
	}
}

void Saferoom_RefreshCvars()
{
	g_bDoorEnable       = g_hDoorEnable.BoolValue;
	g_fDoorDelay        = g_hDoorDelay.FloatValue;
	g_fDoorRetry        = g_hDoorRetry.FloatValue;
	g_fDoorMaxDist      = g_hDoorMaxDist.FloatValue;
	g_bDoorIgnoreIncap  = g_hDoorIgnoreIncap.BoolValue;
	g_bDoorAllBotOnly   = g_hDoorAllBotOnly.BoolValue;
	g_bDoorNormalEnable = g_hDoorNormalEnable.BoolValue;
	g_fDoorReachDist    = g_hDoorReachDist.FloatValue;
}

void Saferoom_ClearBot(int bot, bool issueReset)
{
	if (bot <= 0 || bot > MaxClients) return;
	bool wasClosing = g_bDoorClosingBot[bot];
	g_bDoorClosingBot[bot]   = false;
	g_iDoorTargetRef[bot]    = INVALID_ENT_REFERENCE;
	g_bDoorTargetIsSafe[bot] = false;
	g_fDoorStartTime[bot]    = 0.0;
	g_fDoorLastMoveCmd[bot]  = 0.0;
	g_fDoorFaceStart[bot]    = 0.0;

	if (issueReset && wasClosing)
	{
		BotAI_SafeResetBotMove(bot, MOD_SAFEROOM);
	}
}

void Saferoom_ResetState(bool issueReset = false)
{
	g_fDoorMetSince = 0.0;
	g_fDoorLastTry  = 0.0;
	for (int i = 1; i <= MaxClients; i++)
	{
		Saferoom_ClearBot(i, issueReset);
	}
	for (int k = 0; k < DOOR_TRACK_MAX; k++)
	{
		g_iDoorHistRef[k]       = INVALID_ENT_REFERENCE;
		g_fDoorHistBotCD[k]     = 0.0;
		g_fDoorHistHumanOpen[k] = 0.0;
	}
	g_iDoorHistNext = 0;
}

void Saferoom_StartTimer()
{
	delete g_hDoorTimer;
	g_hDoorTimer = CreateTimer(0.35, Saferoom_Timer_CheckDoor, _, TIMER_REPEAT);
}

void Saferoom_StopTimer()
{
	g_bDoorRoundActive = false;
	Saferoom_ResetState(false);
	delete g_hDoorTimer;
}

void Saferoom_OnRoundStart()
{
	Saferoom_ResetState(false);
	g_bDoorRoundActive = true;
	if (g_hDoorTimer == null)
	{
		Saferoom_StartTimer();
	}
}

void Saferoom_OnRoundEnd()
{
	g_bDoorRoundActive = false;
	Saferoom_ResetState(false);
}

int Saferoom_FindOrAllocHistSlot(int doorEnt)
{
	int ref = EntIndexToEntRef(doorEnt);
	for (int k = 0; k < DOOR_TRACK_MAX; k++)
	{
		if (g_iDoorHistRef[k] == ref) return k;
	}

	float now = GetGameTime();
	int slot = -1;
	for (int k = 0; k < DOOR_TRACK_MAX; k++)
	{
		int e = EntRefToEntIndex(g_iDoorHistRef[k]);
		if (e == INVALID_ENT_REFERENCE || !IsValidEntity(e)
			|| (now >= g_fDoorHistBotCD[k] && (now - g_fDoorHistHumanOpen[k]) >= 8.0))
		{
			slot = k;
			break;
		}
	}
	if (slot == -1)
	{
		slot = g_iDoorHistNext;
		g_iDoorHistNext = (g_iDoorHistNext + 1) % DOOR_TRACK_MAX;
	}

	g_iDoorHistRef[slot]       = ref;
	g_fDoorHistBotCD[slot]     = 0.0;
	g_fDoorHistHumanOpen[slot] = 0.0;
	return slot;
}

float Saferoom_GetDoorBotCD(int doorEnt)
{
	int ref = EntIndexToEntRef(doorEnt);
	for (int k = 0; k < DOOR_TRACK_MAX; k++)
	{
		if (g_iDoorHistRef[k] == ref) return g_fDoorHistBotCD[k];
	}
	return 0.0;
}

float Saferoom_GetDoorHumanOpenTime(int doorEnt)
{
	int ref = EntIndexToEntRef(doorEnt);
	for (int k = 0; k < DOOR_TRACK_MAX; k++)
	{
		if (g_iDoorHistRef[k] == ref) return g_fDoorHistHumanOpen[k];
	}
	return 0.0;
}

void Saferoom_MarkDoorBotClosed(int doorEnt, float cdSec)
{
	int slot = Saferoom_FindOrAllocHistSlot(doorEnt);
	g_fDoorHistBotCD[slot] = GetGameTime() + cdSec;
}

// Track when a human player opens a door so bots don't immediately slam it back in their face!
void Saferoom_OnDoorOpen(int client)
{
	if (!BotAI_IsAliveHuman(client)) return;

	float hPos[3], dPos[3];
	GetClientAbsOrigin(client, hPos);

	int endDoor = L4D_GetCheckpointLast();
	if (Saferoom_IsValidCheckpointDoor(endDoor))
	{
		GetEntPropVector(endDoor, Prop_Send, "m_vecOrigin", dPos);
		if (GetVectorDistance(hPos, dPos) <= 150.0)
		{
			g_fDoorLastTry = GetGameTime();
			int eRef = EntIndexToEntRef(endDoor);
			for (int b = 1; b <= MaxClients; b++)
			{
				if (g_bDoorClosingBot[b] && g_iDoorTargetRef[b] == eRef) Saferoom_ClearBot(b, true);
			}
			return;
		}
	}

	int bestDoor = -1;
	float bestDist = 140.0;
	int ent = -1;
	while ((ent = FindEntityByClassname(ent, "prop_door_rotating")) != -1)
	{
		if (!IsValidEntity(ent)) continue;
		int st = HasEntProp(ent, Prop_Send, "m_eDoorState") ? GetEntProp(ent, Prop_Send, "m_eDoorState") : DOOR_STATE_CLOSED;
		if (st != DOOR_STATE_OPEN && st != DOOR_STATE_OPENING) continue;

		GetEntPropVector(ent, Prop_Send, "m_vecOrigin", dPos);
		float d = GetVectorDistance(hPos, dPos);
		if (d < bestDist)
		{
			bestDist = d;
			bestDoor = ent;
		}
	}

	if (bestDoor > MaxClients)
	{
		int slot = Saferoom_FindOrAllocHistSlot(bestDoor);
		g_fDoorHistHumanOpen[slot] = GetGameTime();

		int ref = EntIndexToEntRef(bestDoor);
		for (int b = 1; b <= MaxClients; b++)
		{
			if (g_bDoorClosingBot[b] && g_iDoorTargetRef[b] == ref)
			{
				Saferoom_ClearBot(b, true);
			}
		}
	}
}

bool Saferoom_IsValidCheckpointDoor(int ent)
{
	if (ent <= MaxClients || !IsValidEntity(ent)) return false;
	char cls[64];
	GetEntityClassname(ent, cls, sizeof(cls));
	return (strcmp(cls, "prop_door_rotating_checkpoint") == 0);
}

int Saferoom_FindEndDoor(int refBot)
{
	int door = L4D_GetCheckpointLast();
	if (Saferoom_IsValidCheckpointDoor(door)) return door;
	if (refBot <= 0 || refBot > MaxClients || !IsClientInGame(refBot)) return -1;

	int firstDoor = L4D_GetCheckpointFirst();
	float botPos[3], doorPos[3];
	GetClientAbsOrigin(refBot, botPos);

	int bestDoor = -1;
	float bestDist = 600.0;
	int ent = -1;

	while ((ent = FindEntityByClassname(ent, "prop_door_rotating_checkpoint")) != -1)
	{
		if (ent == firstDoor || !IsValidEntity(ent)) continue;
		GetEntPropVector(ent, Prop_Send, "m_vecOrigin", doorPos);
		float dist = GetVectorDistance(botPos, doorPos);
		if (dist < bestDist)
		{
			bestDist = dist;
			bestDoor = ent;
		}
	}
	return bestDoor;
}

// Computes open door leaf center, true closed doorway midpoint (halfway from hinge to latch), through-normal, and doorway half-width
void Saferoom_GetDoorGeometry(int door, float outOrig[3], float outCenter[3], float outDoorwayMid[3], float outNormalXY[2], float outLeafXY[2], float &outHalfWidth, bool &outHasNormal)
{
	float mins[3], maxs[3], curAng[3];
	GetEntPropVector(door, Prop_Send, "m_vecOrigin", outOrig);
	GetEntPropVector(door, Prop_Send, "m_vecMins", mins);
	GetEntPropVector(door, Prop_Send, "m_vecMaxs", maxs);
	GetEntPropVector(door, Prop_Send, "m_angRotation", curAng);

	float midL[3];
	midL[0] = (mins[0] + maxs[0]) * 0.5;
	midL[1] = (mins[1] + maxs[1]) * 0.5;
	midL[2] = (mins[2] + maxs[2]) * 0.5;

	float fwd[3], right[3], up[3];
	GetAngleVectors(curAng, fwd, right, up);
	// Source local Right is -Y in GetAngleVectors!
	outCenter[0] = outOrig[0] + fwd[0] * midL[0] - right[0] * midL[1] + up[0] * midL[2];
	outCenter[1] = outOrig[1] + fwd[1] * midL[0] - right[1] * midL[1] + up[1] * midL[2];
	outCenter[2] = outOrig[2] + fwd[2] * midL[0] - right[2] * midL[1] + up[2] * midL[2];

	outHasNormal  = false;
	outDoorwayMid = outCenter;
	outHalfWidth  = 28.0;

	float closedAng[3];
	if (HasEntProp(door, Prop_Data, "m_angRotationClosed"))
	{
		GetEntPropVector(door, Prop_Data, "m_angRotationClosed", closedAng);
		float cFwd[3], cRight[3];
		GetAngleVectors(closedAng, cFwd, cRight, NULL_VECTOR);

		float sizeX = FloatAbs(maxs[0] - mins[0]);
		float sizeY = FloatAbs(maxs[1] - mins[1]);
		if (sizeX < sizeY)
		{
			outNormalXY[0] = cFwd[0];
			outNormalXY[1] = cFwd[1];
			outLeafXY[0]   = -cRight[0]; // local +Y axis in world XY
			outLeafXY[1]   = -cRight[1];
			outHalfWidth   = sizeY * 0.5;
			outDoorwayMid[0] = outOrig[0] + cFwd[0] * midL[0] + outLeafXY[0] * midL[1];
			outDoorwayMid[1] = outOrig[1] + cFwd[1] * midL[0] + outLeafXY[1] * midL[1];
		}
		else
		{
			outNormalXY[0] = cRight[0];
			outNormalXY[1] = cRight[1];
			outLeafXY[0]   = cFwd[0];
			outLeafXY[1]   = cFwd[1];
			outHalfWidth   = sizeX * 0.5;
			outDoorwayMid[0] = outOrig[0] + cFwd[0] * midL[0] - cRight[0] * midL[1];
			outDoorwayMid[1] = outOrig[1] + cFwd[1] * midL[0] - cRight[1] * midL[1];
		}

		float nLen = SquareRoot(outNormalXY[0] * outNormalXY[0] + outNormalXY[1] * outNormalXY[1]);
		float lLen = SquareRoot(outLeafXY[0] * outLeafXY[0] + outLeafXY[1] * outLeafXY[1]);
		if (nLen > 0.1 && lLen > 0.1)
		{
			outNormalXY[0] /= nLen;
			outNormalXY[1] /= nLen;
			outLeafXY[0]   /= lLen;
			outLeafXY[1]   /= lLen;
			outHasNormal = true;
		}
	}
}

// Physical arm's-reach distance (minimum XY distance to hinge origin, open door leaf center, and closed doorway midpoint)
float Saferoom_GetPhysicalDoorDistXY(const float botPos[3], const float doorOrig[3], const float doorCenter[3], const float doorwayMid[3])
{
	float dHinge  = BotAI_GetDistXY(botPos, doorOrig);
	float dCenter = BotAI_GetDistXY(botPos, doorCenter);
	float dMid    = BotAI_GetDistXY(botPos, doorwayMid);
	float best    = (dCenter < dHinge) ? dCenter : dHinge;
	if (dMid < best) best = dMid;
	return best;
}

// Door-aware line-of-sight check: passes `door` as targetEnt to BotAI_HasSightLOS so hitting the door leaf itself
// counts as clear sight (unlike BotAI_HasWorldLOS which wrongly treated the door entity itself as a wall!).
// Also falls back to doorway midpoint & hinge for outward-opening saferoom doors folded behind the outer doorframe!
bool Saferoom_FindVisibleDoorPoint(int bot, const float botEye[3], int door, const float doorCenter[3], const float doorOrig[3], const float doorwayMid[3], float outLookPos[3])
{
	if (BotAI_HasSightLOS(bot, botEye, doorCenter, door))
	{
		outLookPos = doorCenter;
		return true;
	}

	float midChest[3];
	midChest[0] = doorwayMid[0];
	midChest[1] = doorwayMid[1];
	midChest[2] = doorCenter[2];
	if (BotAI_HasSightLOS(bot, botEye, midChest, door))
	{
		outLookPos = midChest;
		return true;
	}

	float hingeChest[3];
	hingeChest[0] = doorOrig[0];
	hingeChest[1] = doorOrig[1];
	hingeChest[2] = doorCenter[2];
	if (BotAI_HasSightLOS(bot, botEye, hingeChest, door))
	{
		outLookPos = hingeChest;
		return true;
	}

	return false;
}

// Ensures NO survivor is standing inside the doorway and ALL nearby teammates are on the SAME side of the door!
bool Saferoom_IsSafeToCloseNormalDoor(const float doorwayMid[3], const float doorCenter[3], const float normalXY[2], const float leafXY[2], float halfWidth, bool hasNormal, const float refPos[3], float checkRadius, int closingBot = 0)
{
	if (!hasNormal) return false;

	float rxRef = refPos[0] - doorwayMid[0];
	float ryRef = refPos[1] - doorwayMid[1];
	float refSide = rxRef * normalXY[0] + ryRef * normalXY[1];
	if (FloatAbs(refSide) < 12.0) return false;

	float swingLim = halfWidth + 16.0;
	if (swingLim < 42.0) swingLim = 42.0;

	float sPos[3];
	for (int i = 1; i <= MaxClients; i++)
	{
		if (!IsClientInGame(i) || GetClientTeam(i) != TEAM_SURVIVOR || !IsPlayerAlive(i)) continue;

		GetClientAbsOrigin(i, sPos);
		if (FloatAbs(sPos[2] - doorwayMid[2]) > 96.0) continue;

		float dMid  = BotAI_GetDistXY(sPos, doorwayMid);
		float dCent = BotAI_GetDistXY(sPos, doorCenter);
		float dMin  = (dCent < dMid) ? dCent : dMid;
		if (dMin > checkRadius) continue;

		float rx = sPos[0] - doorwayMid[0];
		float ry = sPos[1] - doorwayMid[1];
		float sideProj = rx * normalXY[0] + ry * normalXY[1];
		float leafProj = FloatAbs(rx * leafXY[0] + ry * leafXY[1]);

		// Allow closingBot itself to stand near the threshold at arm's reach, while keeping teammates strictly clear!
		float clearThresh = (i == closingBot) ? 18.0 : 46.0;
		if (FloatAbs(sideProj) < clearThresh && leafProj < swingLim) return false;

		if ((sideProj * refSide) < 0.0) return false;
	}

	return true;
}

void Saferoom_ComputeWalkGoalOnSide(const float botPos[3], const float doorwayMid[3], const float normXY[2], bool hasNorm, const float doorCenter[3], bool requireEndSafe, float outGoal[3])
{
	if (hasNorm)
	{
		float rx = botPos[0] - doorwayMid[0];
		float ry = botPos[1] - doorwayMid[1];
		float prefSgn = ((rx * normXY[0] + ry * normXY[1]) >= 0.0) ? 1.0 : -1.0;

		static const float dists[2] = { 54.0, 42.0 };
		int sideAttempts = requireEndSafe ? 2 : 1;
		for (int s = 0; s < sideAttempts; s++)
		{
			float sgn = (s == 0) ? prefSgn : -prefSgn;
			for (int d = 0; d < 2; d++)
			{
				outGoal[0] = doorwayMid[0] + normXY[0] * (sgn * dists[d]);
				outGoal[1] = doorwayMid[1] + normXY[1] * (sgn * dists[d]);
				outGoal[2] = botPos[2];
				if (!requireEndSafe || L4D_IsPositionInLastCheckpoint(outGoal))
				{
					return;
				}
			}
		}
	}

	float dx = botPos[0] - doorCenter[0];
	float dy = botPos[1] - doorCenter[1];
	float len = SquareRoot(dx * dx + dy * dy);
	if (len > 48.0)
	{
		outGoal[0] = doorCenter[0] + (dx / len) * 50.0;
		outGoal[1] = doorCenter[1] + (dy / len) * 50.0;
		outGoal[2] = botPos[2];
		if (!requireEndSafe || L4D_IsPositionInLastCheckpoint(outGoal))
		{
			return;
		}
	}
	outGoal = botPos;
}

void Saferoom_AssignDoorTask(int bot, int door, bool isSafe, const float walkGoal[3], const float lookPos[3], float now, bool alreadyInReach = false)
{
	g_bDoorClosingBot[bot]   = true;
	g_iDoorTargetRef[bot]    = EntIndexToEntRef(door);
	g_bDoorTargetIsSafe[bot] = isSafe;
	g_fDoorWalkGoal[bot]     = walkGoal;
	g_fDoorLookPos[bot]      = lookPos;
	g_fDoorStartTime[bot]    = now;
	if (alreadyInReach)
	{
		g_fDoorLastMoveCmd[bot] = now;
		g_fDoorFaceStart[bot]   = now;
		L4D2_CommandABot(bot, 0, BOT_CMD_RESET);
	}
	else
	{
		g_fDoorLastMoveCmd[bot] = now;
		g_fDoorFaceStart[bot]   = 0.0;
		L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, g_fDoorWalkGoal[bot]);
	}
}

bool Saferoom_IsBotAvailableForDoor(int bot, bool forEndSafe = false)
{
	if (!BotAI_IsAliveBot(bot)) return false;
	if (L4D_IsPlayerIncapacitated(bot) || L4D_IsPlayerHangingFromLedge(bot) || L4D_IsPlayerPinned(bot)) return false;
	if (GetEntityMoveType(bot) == MOVETYPE_LADDER) return false;
	if (GetEntPropEnt(bot, Prop_Send, "m_reviveTarget") > 0 || GetEntProp(bot, Prop_Send, "m_iCurrentUseAction") != 0) return false;
	if (g_bHazardEscaping[bot] || g_bFormationRescuing[bot] || g_bTriggerActive[bot] || g_bHordeThrowing[bot] || g_bBotHealChanneled[bot] || g_bBotJumping[bot] || g_bLadderWaiting[bot] || g_bLadderClearing[bot] || g_bEndZoneEntering[bot] || g_bReviveGoing[bot] || g_bWitchCrowning[bot]) return false;
	if (g_iCombatTargetKind[bot] == TGT_PIN_SI || g_iCombatTargetKind[bot] == TGT_BOOMER_SHV || g_iCombatTargetKind[bot] == TGT_LEAP_SI)
		return false;
	// For ending saferoom closure, closing the door wins the map & locks zombies outside — don't abort over a trailing common!
	if (!forEndSafe && (g_iCombatTargetKind[bot] == TGT_CLOSE_CI || g_iCombatTargetKind[bot] == TGT_RIOT_FLANK))
		return false;
	return true;
}

bool Saferoom_IsDoorAssignedToAnyBot(int doorEnt)
{
	int ref = EntIndexToEntRef(doorEnt);
	for (int i = 1; i <= MaxClients; i++)
	{
		if (g_bDoorClosingBot[i] && g_iDoorTargetRef[i] == ref) return true;
	}
	return false;
}

bool Saferoom_AreAllEligibleInEndSafe(int &outSampleBot, int &outAliveHumans)
{
	outSampleBot = -1;
	outAliveHumans = 0;
	int aliveBotsInSafe = 0;

	for (int i = 1; i <= MaxClients; i++)
	{
		if (!IsClientInGame(i) || GetClientTeam(i) != TEAM_SURVIVOR || !IsPlayerAlive(i)) continue;

		bool isBot = IsFakeClient(i);
		if (!isBot) outAliveHumans++;

		bool isInSafe = L4D_IsInLastCheckpoint(i);
		bool isIncap  = L4D_IsPlayerIncapacitated(i) || L4D_IsPlayerHangingFromLedge(i);
		bool isPinned = L4D_IsPlayerPinned(i);

		if (!isInSafe)
		{
			if (!g_bDoorIgnoreIncap || !isIncap)
			{
				return false;
			}
		}
		else if (isBot && !isIncap && !isPinned)
		{
			aliveBotsInSafe++;
			if (outSampleBot == -1) outSampleBot = i;
		}
	}

	if (aliveBotsInSafe == 0 || outSampleBot == -1) return false;
	if (g_bDoorAllBotOnly && outAliveHumans > 0) return false;
	return true;
}

// ---- Step 1: Ending Saferoom Physical Walk-to-Door & Close ----
void Saferoom_TickEndingDoor(float now)
{
	if (!g_bDoorEnable || L4D_IsMissionFinalMap())
	{
		g_fDoorMetSince = 0.0;
		return;
	}

	int sampleBotInSafe, aliveHumans;
	if (!Saferoom_AreAllEligibleInEndSafe(sampleBotInSafe, aliveHumans))
	{
		g_fDoorMetSince = 0.0;
		return;
	}

	int door = Saferoom_FindEndDoor(sampleBotInSafe);
	if (door == -1)
	{
		g_fDoorMetSince = 0.0;
		return;
	}

	if (HasEntProp(door, Prop_Send, "m_bLocked") && GetEntProp(door, Prop_Send, "m_bLocked") != 0)
	{
		g_fDoorMetSince = 0.0;
		return;
	}

	int doorState = HasEntProp(door, Prop_Send, "m_eDoorState") ? GetEntProp(door, Prop_Send, "m_eDoorState") : DOOR_STATE_CLOSED;
	if (doorState != DOOR_STATE_OPEN && doorState != DOOR_STATE_OPENING)
	{
		g_fDoorMetSince = 0.0;
		return;
	}

	if (g_fDoorMetSince == 0.0)
	{
		g_fDoorMetSince = now;
		return;
	}

	if ((now - g_fDoorMetSince) < g_fDoorDelay) return;
	if (g_fDoorLastTry > 0.0 && (now - g_fDoorLastTry) < g_fDoorRetry) return;
	if (Saferoom_IsDoorAssignedToAnyBot(door)) return;

	float doorOrig[3], doorCenter[3], doorwayMid[3], normXY[2], leafXY[2], halfW;
	bool hasNorm;
	Saferoom_GetDoorGeometry(door, doorOrig, doorCenter, doorwayMid, normXY, leafXY, halfW, hasNorm);

	int closestBot = -1;
	float closestDist = 999999.0;
	float botPos[3];

	for (int i = 1; i <= MaxClients; i++)
	{
		if (!Saferoom_IsBotAvailableForDoor(i, true) || g_bDoorClosingBot[i]) continue;
		if (!L4D_IsInLastCheckpoint(i)) continue;

		GetClientAbsOrigin(i, botPos);
		float dist = Saferoom_GetPhysicalDoorDistXY(botPos, doorOrig, doorCenter, doorwayMid);
		if (dist < closestDist)
		{
			closestDist = dist;
			closestBot = i;
		}
	}

	if (closestBot == -1 || closestDist > 600.0) return;

	GetClientAbsOrigin(closestBot, botPos);
	float walkGoal[3];
	Saferoom_ComputeWalkGoalOnSide(botPos, doorwayMid, normXY, hasNorm, doorCenter, true, walkGoal);
	Saferoom_AssignDoorTask(closestBot, door, true, walkGoal, doorCenter, now, (closestDist <= g_fDoorMaxDist));
}

// ---- Step 2: Normal Map Doors (Horde Room Defense + Behind-Squad Close, Strictly Physical!) ----
void Saferoom_TickNormalDoors(float now)
{
	if (!g_bDoorNormalEnable) return;

	int humList[MAXPLAYERS + 1], humCount = 0;
	float humPos[MAXPLAYERS + 1][3];
	int botList[MAXPLAYERS + 1], botCount = 0;
	float botListPos[MAXPLAYERS + 1][3];

	for (int i = 1; i <= MaxClients; i++)
	{
		if (BotAI_IsAliveHuman(i))
		{
			if (BotAI_IsInEndSafeOrEscape(i)) return;
			humList[humCount] = i;
			GetClientAbsOrigin(i, humPos[humCount]);
			humCount++;
		}
		else if (Saferoom_IsBotAvailableForDoor(i) && !g_bDoorClosingBot[i])
		{
			botList[botCount] = i;
			GetClientAbsOrigin(i, botListPos[botCount]);
			botCount++;
		}
	}

	if (botCount == 0) return;

	float botPos[3], botEye[3], doorOrig[3], doorCenter[3], doorwayMid[3], normXY[2], leafXY[2], halfW;
	bool hasNorm;

	int ent = -1;
	while ((ent = FindEntityByClassname(ent, "prop_door_rotating")) != -1)
	{
		if (!IsValidEntity(ent)) continue;
		if (HasEntProp(ent, Prop_Send, "m_bLocked") && GetEntProp(ent, Prop_Send, "m_bLocked") != 0) continue;
		if (HasEntProp(ent, Prop_Data, "m_spawnflags") && (GetEntProp(ent, Prop_Data, "m_spawnflags") & SF_DOOR_NO_USE) != 0) continue;
		if (HasEntProp(ent, Prop_Send, "m_eDoorState") && GetEntProp(ent, Prop_Send, "m_eDoorState") != DOOR_STATE_OPEN) continue;
		if (now < Saferoom_GetDoorBotCD(ent)) continue;
		if (Saferoom_IsDoorAssignedToAnyBot(ent)) continue;

		float lastHumOpen = Saferoom_GetDoorHumanOpenTime(ent);
		if (lastHumOpen > 0.0 && (now - lastHumOpen) < 5.0) continue;

		GetEntPropVector(ent, Prop_Send, "m_vecOrigin", doorOrig);
		bool nearAnyBot = false;
		float maxCheckDist = g_bHordeActive ? 320.0 : (g_fDoorReachDist + 64.0);
		for (int bi = 0; bi < botCount; bi++)
		{
			if (FloatAbs(botListPos[bi][2] - doorOrig[2]) <= 80.0 && BotAI_GetDistXY(botListPos[bi], doorOrig) <= maxCheckDist)
			{
				nearAnyBot = true;
				break;
			}
		}
		if (!nearAnyBot) continue;

		Saferoom_GetDoorGeometry(ent, doorOrig, doorCenter, doorwayMid, normXY, leafXY, halfW, hasNorm);
		if (!hasNorm) continue;

		// Case A: Horde defense — close an open room door near the defending human to block incoming zombies!
		if (g_bHordeActive)
		{
			int defHuman = 0;
			for (int hi = 0; hi < humCount; hi++)
			{
				if (FloatAbs(humPos[hi][2] - doorOrig[2]) <= 72.0 && BotAI_GetDistXY(humPos[hi], doorCenter) <= 230.0)
				{
					if (Saferoom_IsSafeToCloseNormalDoor(doorwayMid, doorCenter, normXY, leafXY, halfW, hasNorm, humPos[hi], 520.0, 0))
					{
						defHuman = humList[hi];
						break;
					}
				}
			}

			if (defHuman > 0)
			{
				int bestBot = -1;
				float bestDist = 260.0;
				for (int bi = 0; bi < botCount; bi++)
				{
					int b = botList[bi];
					if (g_bDoorClosingBot[b]) continue;
					if (FloatAbs(botListPos[bi][2] - doorOrig[2]) > 68.0) continue;

					bool pbCommon = ((now - g_fBotNearestCommonTime[b]) <= 0.35)
						? (g_fBotNearestCommonDistSqr[b] <= 11025.0)
						: BotAI_HasLivingCommonWithin(botListPos[bi], 11025.0);
					if (pbCommon) continue;

					float d = Saferoom_GetPhysicalDoorDistXY(botListPos[bi], doorOrig, doorCenter, doorwayMid);
					if (d >= bestDist) continue;

					// Verify bot isn't separated by a solid wall before assigning
					float navDist = L4D2_NavAreaTravelDistance(botListPos[bi], doorCenter, false);
					if (navDist < 0.0 || navDist > 340.0) continue;

					bestDist = d;
					bestBot = b;
				}

				if (bestBot > 0)
				{
					GetClientAbsOrigin(bestBot, botPos);
					float walkGoal[3];
					Saferoom_ComputeWalkGoalOnSide(botPos, doorwayMid, normXY, hasNorm, doorCenter, false, walkGoal);
					Saferoom_AssignDoorTask(bestBot, ent, false, walkGoal, doorCenter, now, (bestDist <= g_fDoorReachDist));
					continue;
				}
			}
		}

		// Case B: Normal passing through — bot is ALREADY within arm's reach of an open door & whole nearby squad is on same side!
		for (int bi = 0; bi < botCount; bi++)
		{
			int b = botList[bi];
			if (g_bDoorClosingBot[b] || g_bBotCatchingUp[b]) continue;
			if (g_iCombatTargetKind[b] != TGT_NONE) continue;
			int bLeader = g_iFormationLeader[b];
			if (BotAI_IsAliveHuman(bLeader) && g_fFormLeaderSpeed[bLeader] >= 135.0)
			{
				float lPos[3];
				GetClientAbsOrigin(bLeader, lPos);
				if (GetVectorDistance(botListPos[bi], lPos) > 250.0) continue;
			}

			if (FloatAbs(botListPos[bi][2] - doorOrig[2]) > 64.0) continue;

			float d = Saferoom_GetPhysicalDoorDistXY(botListPos[bi], doorOrig, doorCenter, doorwayMid);
			if (d > g_fDoorReachDist || d < 24.0) continue;

			GetClientEyePosition(b, botEye);
			float visLook[3];
			if (!Saferoom_FindVisibleDoorPoint(b, botEye, ent, doorCenter, doorOrig, doorwayMid, visLook)) continue;

			if (!Saferoom_IsSafeToCloseNormalDoor(doorwayMid, doorCenter, normXY, leafXY, halfW, hasNorm, botListPos[bi], 520.0, b))
				continue;

			Saferoom_AssignDoorTask(b, ent, false, botListPos[bi], visLook, now, true);
			break;
		}
	}
}

Action Saferoom_Timer_CheckDoor(Handle timer)
{
	if ((!g_bDoorEnable && !g_bDoorNormalEnable) || !g_bDoorRoundActive || !L4D_HasAnySurvivorLeftSafeArea())
	{
		g_fDoorMetSince = 0.0;
		return Plugin_Continue;
	}

	float now = GetGameTime();
	int dummySample, dummyHum;
	bool safeTeamReady = g_bDoorEnable && !L4D_IsMissionFinalMap() && Saferoom_AreAllEligibleInEndSafe(dummySample, dummyHum);

	// Drive active physical walk-to-door tasks
	float botPos[3], doorOrig[3], doorCenter[3], doorwayMid[3], normXY[2], leafXY[2], halfW;
	bool hasNorm;

	for (int bot = 1; bot <= MaxClients; bot++)
	{
		if (!g_bDoorClosingBot[bot]) continue;

		int door = EntRefToEntIndex(g_iDoorTargetRef[bot]);
		bool valid = (door > MaxClients && IsValidEntity(door) && Saferoom_IsBotAvailableForDoor(bot, g_bDoorTargetIsSafe[bot]));
		bool timedOut = false;
		if (valid)
		{
			if (g_bDoorTargetIsSafe[bot] && (!safeTeamReady || !L4D_IsInLastCheckpoint(bot))) valid = false;
			int st = HasEntProp(door, Prop_Send, "m_eDoorState") ? GetEntProp(door, Prop_Send, "m_eDoorState") : DOOR_STATE_CLOSED;
			if (st != DOOR_STATE_OPEN && st != DOOR_STATE_OPENING) valid = false;
			if (HasEntProp(door, Prop_Send, "m_bLocked") && GetEntProp(door, Prop_Send, "m_bLocked") != 0) valid = false;
			if ((now - g_fDoorStartTime[bot]) > 5.0) { valid = false; timedOut = true; }
		}

		if (!valid)
		{
			if (!g_bDoorTargetIsSafe[bot] && door > MaxClients && IsValidEntity(door) && timedOut)
			{
				Saferoom_MarkDoorBotClosed(door, 8.0);
			}
			Saferoom_ClearBot(bot, true);
			continue;
		}

		Saferoom_GetDoorGeometry(door, doorOrig, doorCenter, doorwayMid, normXY, leafXY, halfW, hasNorm);
		g_fDoorLookPos[bot] = doorCenter;

		GetClientAbsOrigin(bot, botPos);
		float reachLim = g_bDoorTargetIsSafe[bot] ? g_fDoorMaxDist : g_fDoorReachDist;
		float distXY   = Saferoom_GetPhysicalDoorDistXY(botPos, doorOrig, doorCenter, doorwayMid);

		if (distXY > reachLim)
		{
			if (now - g_fDoorLastMoveCmd[bot] >= 0.65)
			{
				g_fDoorLastMoveCmd[bot] = now;
				L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, g_fDoorWalkGoal[bot]);
			}
		}
		else if (g_fDoorFaceStart[bot] == 0.0)
		{
			L4D2_CommandABot(bot, 0, BOT_CMD_RESET);
			g_fDoorFaceStart[bot] = now;
		}
	}

	Saferoom_TickEndingDoor(now);
	Saferoom_TickNormalDoors(now);
	return Plugin_Continue;
}

// Priority 1.2 in OnPlayerRunCmd: Physically faces the door handle once within arm's reach, then closes it!
bool Saferoom_OnPlayerRunCmd(int client, int &buttons, float vel[3], float angles[3])
{
	if (!g_bDoorClosingBot[client] || g_fDoorFaceStart[client] <= 0.0) return false;
	if (!Saferoom_IsBotAvailableForDoor(client, g_bDoorTargetIsSafe[client]))
	{
		Saferoom_ClearBot(client, false);
		return false;
	}

	int door = EntRefToEntIndex(g_iDoorTargetRef[client]);
	if (door <= MaxClients || !IsValidEntity(door))
	{
		Saferoom_ClearBot(client, true);
		return false;
	}

	float botPos[3], botEye[3], doorOrig[3], doorCenter[3], doorwayMid[3], normXY[2], leafXY[2], halfW;
	bool hasNorm;
	GetClientAbsOrigin(client, botPos);
	GetClientEyePosition(client, botEye);
	Saferoom_GetDoorGeometry(door, doorOrig, doorCenter, doorwayMid, normXY, leafXY, halfW, hasNorm);

	// Hard anti-telekinesis physical guard right before closing!
	float reachLim = (g_bDoorTargetIsSafe[client] ? g_fDoorMaxDist : g_fDoorReachDist) + 8.0;
	float distXY   = Saferoom_GetPhysicalDoorDistXY(botPos, doorOrig, doorCenter, doorwayMid);
	if (distXY > reachLim || FloatAbs(doorCenter[2] - botPos[2]) > 85.0)
	{
		g_fDoorFaceStart[client] = 0.0;
		return false;
	}

	float visLookPos[3];
	if (!Saferoom_FindVisibleDoorPoint(client, botEye, door, doorCenter, doorOrig, doorwayMid, visLookPos))
	{
		// Avoid 0.35s BOT_CMD_RESET ping-pong when standing next to door with obstructed sightline
		if (!g_bDoorTargetIsSafe[client]) Saferoom_MarkDoorBotClosed(door, 6.0);
		Saferoom_ClearBot(client, true);
		return false;
	}
	g_fDoorLookPos[client] = visLookPos;

	// Smoothly look at the door before closing it
	float lookAng[3];
	BotAI_GetAimAngles(botEye, visLookPos, lookAng);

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
	buttons &= ~(IN_ATTACK | IN_ATTACK2 | IN_JUMP);

	float now = GetGameTime();
	if ((now - g_fDoorFaceStart[client]) >= 0.14)
	{
		int st = HasEntProp(door, Prop_Send, "m_eDoorState") ? GetEntProp(door, Prop_Send, "m_eDoorState") : DOOR_STATE_CLOSED;
		if (st == DOOR_STATE_OPEN || st == DOOR_STATE_OPENING)
		{
			if (g_bDoorTargetIsSafe[client])
			{
				int sBot, aHum;
				if (Saferoom_AreAllEligibleInEndSafe(sBot, aHum) && L4D_IsInLastCheckpoint(client))
				{
					g_fDoorLastTry = now;
					AcceptEntityInput(door, "Close", client, client);
				}
			}
			else
			{
				// Final safety check for normal doors right at close instant (never slam on a teammate!)
				if (Saferoom_IsSafeToCloseNormalDoor(doorwayMid, doorCenter, normXY, leafXY, halfW, hasNorm, botPos, 480.0, client))
				{
					AcceptEntityInput(door, "Close", client, client);
					Saferoom_MarkDoorBotClosed(door, 16.0);
				}
				else
				{
					Saferoom_MarkDoorBotClosed(door, 3.5);
				}
			}
		}
		Saferoom_ClearBot(client, true);
		return true;
	}

	return true;
}
