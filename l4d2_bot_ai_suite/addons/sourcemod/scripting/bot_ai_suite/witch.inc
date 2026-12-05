// ====================================================================================================
// Module 6: Witch Stealth Bypass & Pro Shotgun Crowning (Cr0wn)
//   - Quietly turns off flashlight, holds walk/crouch, steers wide around calm Witches, and holds gunfire
//     whenever a bullet line or grenade blast would disturb an un-startled Witch.
//   - Smart shotgun crowning: when a bot carries a loaded shotgun and the human is NOT sneaking past
//     (or on manual !crown, or emergency intercept when Witch rage starts rising), ONE shotgun bot
//     approaches cleanly without shooting early, crouches at point-blank (<= 46u), locks dead-center
//     onto her sitting/standing torso, and crowns her cleanly!
// ====================================================================================================

#define WITCH_MAX_CALM 24

ConVar g_hWitchStealthEnable;
ConVar g_hWitchCrownMode;
ConVar g_hWitchCrownRange;

bool  g_bWitchStealthEnable = true;
int   g_iWitchCrownMode     = 1;
float g_fWitchCrownRange    = 420.0;

Handle g_hWitchTimer = null;

// Cached calm Witches (refreshed every 0.20s -> zero per-tick FindEntityByClassname in OnPlayerRunCmd!)
int   g_iCalmWitchCount = 0;
float g_fCalmWitchPos[WITCH_MAX_CALM][3];

// Per-bot stealth tracking
float g_fWitchStealthPos[MAXPLAYERS + 1][3];
float g_fWitchStealthDist[MAXPLAYERS + 1];

// Active single-bot crowning / sniper-kill state
int   g_iWitchCrownBot          = 0;
int   g_iWitchCrownRef          = INVALID_ENT_REFERENCE;
int   g_iWitchCrownWpnTier      = 0;
bool  g_bWitchCrownIsSniper     = false;
float g_fWitchCrownStart        = 0.0;
float g_fWitchCrownLastMove     = 0.0;
float g_fWitchCrownLastSwap     = 0.0;
float g_fWitchCrownFireStart    = 0.0;
float g_fWitchCrownNextRelease  = 0.0;
float g_fWitchSniperNextDuckChk = 0.0;
bool  g_bWitchSniperCanDuck     = false;
bool  g_bWitchCrownDirect       = false;
bool  g_bWitchCrownUsingMove    = false;

// Headshot probe cache for active sniper Witch-kill (cuts 15 rays/tick down to 1 ray/tick)
int   g_iWitchHeadCacheBot      = 0;
int   g_iWitchHeadCacheRef      = INVALID_ENT_REFERENCE;
float g_fWitchHeadCacheTime     = 0.0;
float g_fWitchHeadCacheOrigin[3];
float g_fWitchHeadCacheEye[3];
int   g_iWitchHeadCacheIz       = -1;
int   g_iWitchHeadCacheIfwd     = -1;
bool  g_bWitchHeadCacheSitting  = false;

// Manual !crown target, command cooldown & short unreachable-Witch blacklist
int   g_iWitchManualRef    = INVALID_ENT_REFERENCE;
float g_fWitchManualUntil  = 0.0;
float g_fWitchCmdCD[MAXPLAYERS + 1];
int   g_iWitchBLRef[8];
float g_fWitchBLUntil[8];
int   g_iWitchBLNext = 0;

void Witch_Init()
{
	g_hWitchStealthEnable = CreateConVar("l4d2_bot_ai_witch_stealth", "1", "[女巫静步] 0=关闭, 1=靠近未惊动女巫时自动关手电、静步慢行并绕行避让，且不开枪/不扔雷惊动女巫", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hWitchCrownMode     = CreateConVar("l4d2_bot_ai_witch_crown", "1", "[秒杀女巫] 0=关闭, 1=智能秒杀(玩家蹲下/静步时不打扰；玩家未静步或女巫即将惊动时由霰弹枪贴脸秒杀或狙击枪远距爆头连射秒杀，支持 !crown), 2=积极秒杀(靠近/看到未惊动女巫即主动秒杀)", FCVAR_NOTIFY, true, 0.0, true, 2.0);
	g_hWitchCrownRange    = CreateConVar("l4d2_bot_ai_witch_crown_range", "420.0", "[秒杀女巫] 霰弹枪AI主动上前贴脸秒杀未惊动女巫的最大距离(狙击枪远距秒杀自动扩展至850)", FCVAR_NOTIFY, true, 180.0, true, 900.0);

	g_hWitchStealthEnable.AddChangeHook(Witch_OnCvarChanged);
	g_hWitchCrownMode.AddChangeHook(Witch_OnCvarChanged);
	g_hWitchCrownRange.AddChangeHook(Witch_OnCvarChanged);

	RegConsoleCmd("sm_crown", Witch_Cmd_Crown, "命令持有霰弹枪或狙击枪的AI立刻秒杀附近未惊动的女巫");
}

void Witch_OnCvarChanged(ConVar convar, const char[] oldValue, const char[] newValue)
{
	Witch_RefreshCvars();
	if (!g_bWitchStealthEnable && g_iWitchCrownMode <= 0)
	{
		Witch_ResetAll(true);
	}
	else if (g_iWitchCrownMode <= 0)
	{
		Witch_ClearCrown(true);
	}
}

void Witch_RefreshCvars()
{
	g_bWitchStealthEnable = g_hWitchStealthEnable.BoolValue;
	g_iWitchCrownMode     = g_hWitchCrownMode.IntValue;
	g_fWitchCrownRange    = g_hWitchCrownRange.FloatValue;
}

void Witch_StartTimer()
{
	delete g_hWitchTimer;
	g_hWitchTimer = CreateTimer(0.20, Witch_Timer_Tick, _, TIMER_REPEAT);
}

void Witch_StopTimer()
{
	delete g_hWitchTimer;
}

void Witch_ClearCrown(bool issueReset)
{
	int bot = g_iWitchCrownBot;
	bool wasMoving = g_bWitchCrownUsingMove;

	g_iWitchCrownBot          = 0;
	g_iWitchCrownRef          = INVALID_ENT_REFERENCE;
	g_iWitchCrownWpnTier      = 0;
	g_bWitchCrownIsSniper     = false;
	g_fWitchCrownStart        = 0.0;
	g_fWitchCrownLastMove     = 0.0;
	g_fWitchCrownLastSwap     = 0.0;
	g_fWitchCrownFireStart    = 0.0;
	g_fWitchCrownNextRelease  = 0.0;
	g_fWitchSniperNextDuckChk = 0.0;
	g_bWitchSniperCanDuck     = false;
	g_bWitchCrownDirect       = false;
	g_bWitchCrownUsingMove    = false;
	g_iWitchHeadCacheBot      = 0;
	g_iWitchHeadCacheRef      = INVALID_ENT_REFERENCE;
	g_fWitchHeadCacheTime     = 0.0;
	g_iWitchHeadCacheIz       = -1;
	g_iWitchHeadCacheIfwd     = -1;

	if (bot > 0 && bot <= MaxClients)
	{
		g_bWitchCrowning[bot] = false;
		if (issueReset && wasMoving && BotAI_IsAliveBot(bot))
		{
			BotAI_SafeResetBotMove(bot, MOD_WITCH);
		}
	}
}

void Witch_ResetAll(bool issueReset)
{
	Witch_ClearCrown(issueReset);
	g_iCalmWitchCount   = 0;
	g_iWitchManualRef   = INVALID_ENT_REFERENCE;
	g_fWitchManualUntil = 0.0;
	for (int i = 1; i <= MaxClients; i++)
	{
		g_bWitchStealth[i]    = false;
		g_bWitchCrowning[i]   = false;
		g_fWitchStealthDist[i]= 99999.0;
		g_fWitchCmdCD[i]      = 0.0;
	}
	for (int k = 0; k < 8; k++)
	{
		g_iWitchBLRef[k]   = INVALID_ENT_REFERENCE;
		g_fWitchBLUntil[k] = 0.0;
	}
	g_iWitchBLNext = 0;
}

void Witch_ClearClient(int client)
{
	if (client <= 0 || client > MaxClients) return;
	g_bWitchStealth[client]     = false;
	g_bWitchCrowning[client]    = false;
	g_fWitchStealthDist[client] = 99999.0;
	g_fWitchCmdCD[client]       = 0.0;
	if (g_iWitchCrownBot == client)
	{
		Witch_ClearCrown(false);
	}
}

void Witch_OnTakeDamagePost(int victim, float damage)
{
	if (damage > 0.0 && victim > 0 && victim == g_iWitchCrownBot && !g_bWitchCrownIsSniper && g_fWitchCrownFireStart <= 0.0)
	{
		int wEnt = EntRefToEntIndex(g_iWitchCrownRef);
		if (wEnt > MaxClients) Witch_Blacklist(wEnt, 8.0);
		Witch_ClearCrown(true);
	}
}

bool Witch_IsAliveCalm(int ent)
{
	if (ent <= MaxClients || !IsValidEntity(ent)) return false;
	if (HasEntProp(ent, Prop_Data, "m_lifeState") && GetEntProp(ent, Prop_Data, "m_lifeState") != 0) return false;
	if (HasEntProp(ent, Prop_Data, "m_iHealth") && GetEntProp(ent, Prop_Data, "m_iHealth") <= 0) return false;
	if (HasEntProp(ent, Prop_Send, "m_rage") && GetEntPropFloat(ent, Prop_Send, "m_rage") >= 0.99) return false;
	return true;
}

bool Witch_IsBlacklisted(int witch, float now)
{
	int ref = EntIndexToEntRef(witch);
	for (int k = 0; k < 8; k++)
	{
		if (g_iWitchBLRef[k] == ref && now < g_fWitchBLUntil[k]) return true;
	}
	return false;
}

void Witch_Blacklist(int witch, float duration)
{
	int ref = EntIndexToEntRef(witch);
	int slot = g_iWitchBLNext;
	g_iWitchBLNext = (g_iWitchBLNext + 1) % 8;
	g_iWitchBLRef[slot]   = ref;
	g_fWitchBLUntil[slot] = GetGameTime() + duration;
}

// Returns 2 for T2 auto shotguns (autoshotgun / spas), 1 for T1 pump/chrome, 0 if not a shotgun
int Witch_GetShotgunTier(int bot, int &outWpn, int &outClip, char outCls[32])
{
	outWpn = -1;
	outClip = 0;
	outCls[0] = '\0';

	int wpn = GetPlayerWeaponSlot(bot, 0);
	if (wpn <= MaxClients || !IsValidEntity(wpn)) return 0;

	GetEntityClassname(wpn, outCls, sizeof(outCls));
	int tier = 0;
	if (strcmp(outCls, "weapon_autoshotgun") == 0 || strcmp(outCls, "weapon_shotgun_spas") == 0)
		tier = 2;
	else if (strcmp(outCls, "weapon_shotgun_chrome") == 0 || strcmp(outCls, "weapon_pumpshotgun") == 0)
		tier = 1;
	else
		return 0;

	outWpn = wpn;
	if (HasEntProp(wpn, Prop_Send, "m_iClip1"))
	{
		outClip = GetEntProp(wpn, Prop_Send, "m_iClip1");
	}
	return tier;
}

// Returns 4=military sniper, 3=hunting rifle (fast 0.25s semi-auto 4-headshot solo kill!), 2=awp, 1=scout, 0=none
int Witch_GetSniperTier(int bot, int &outWpn, int &outClip, char outCls[32])
{
	outWpn = -1;
	outClip = 0;
	outCls[0] = '\0';

	int wpn = GetPlayerWeaponSlot(bot, 0);
	if (wpn <= MaxClients || !IsValidEntity(wpn)) return 0;

	GetEntityClassname(wpn, outCls, sizeof(outCls));
	int tier = 0;
	if (strcmp(outCls, "weapon_sniper_military") == 0)
		tier = 4;
	else if (strcmp(outCls, "weapon_hunting_rifle") == 0)
		tier = 3;
	else if (strcmp(outCls, "weapon_sniper_awp") == 0)
		tier = 2;
	else if (strcmp(outCls, "weapon_sniper_scout") == 0)
		tier = 1;
	else
		return 0;

	outWpn = wpn;
	if (HasEntProp(wpn, Prop_Send, "m_iClip1"))
	{
		outClip = GetEntProp(wpn, Prop_Send, "m_iClip1");
	}
	return tier;
}

// Probes the Witch's REAL studio HITGROUP_HEAD hitbox (hitgroup == 1) via Handle-free MASK_SHOT raycast!
// When useCache=true (per-tick sniper lock), re-verifies the last winning (iz, ifwd) in 1 ray before falling back to full scan.
bool Witch_ProbeSingleHeadOffset(int bot, const float botEye[3], int witch, const float wOrig[3], const float wFwd[3],
	float fOff, float zOff, float outPos[3], bool allowChest, float chestPos[3], bool &foundChest)
{
	float cand[3], dir[3], endPos[3], hitPos[3];
	cand[0] = wOrig[0] + wFwd[0] * fOff;
	cand[1] = wOrig[1] + wFwd[1] * fOff;
	cand[2] = wOrig[2] + zOff;

	MakeVectorFromPoints(botEye, cand, dir);
	float len = GetVectorLength(dir);
	if (len < 1.0) return false;
	dir[0] /= len; dir[1] /= len; dir[2] /= len;

	// Extend 28u past candidate so ray cleanly penetrates the studio head hitbox!
	endPos[0] = cand[0] + dir[0] * 28.0;
	endPos[1] = cand[1] + dir[1] * 28.0;
	endPos[2] = cand[2] + dir[2] * 28.0;

	TR_TraceRayFilter(botEye, endPos, MASK_SHOT, RayType_EndPoint, BotAI_TraceFilter_NoSelf, bot);
	if (TR_DidHit() && TR_GetEntityIndex() == witch)
	{
		int hitGrp = TR_GetHitGroup();
		TR_GetEndPosition(hitPos);
		if (hitGrp == 1) // HITGROUP_HEAD!
		{
			outPos[0] = hitPos[0] + dir[0] * 1.5;
			outPos[1] = hitPos[1] + dir[1] * 1.5;
			outPos[2] = hitPos[2] + dir[2] * 1.5;
			return true;
		}
		if (allowChest && !foundChest && (hitGrp == 2 || hitGrp == 3))
		{
			chestPos   = hitPos;
			foundChest = true;
		}
	}
	return false;
}

bool Witch_FindHeadshotPoint(int bot, const float botEye[3], int witch, float outHeadPos[3], bool allowChestFallback, bool useCache = false)
{
	float wOrig[3], wAng[3], wFwd[3], wRight[3];
	GetEntPropVector(witch, Prop_Send, "m_vecOrigin", wOrig);
	GetEntPropVector(witch, Prop_Send, "m_angRotation", wAng);
	wAng[0] = 0.0; wAng[2] = 0.0;
	GetAngleVectors(wAng, wFwd, wRight, NULL_VECTOR);

	float wVel[3] = { 0.0, 0.0, 0.0 };
	if (HasEntProp(witch, Prop_Data, "m_vecAbsVelocity"))
	{
		GetEntPropVector(witch, Prop_Data, "m_vecAbsVelocity", wVel);
	}
	float spdXY = SquareRoot(wVel[0] * wVel[0] + wVel[1] * wVel[1]);
	float rage  = HasEntProp(witch, Prop_Send, "m_rage") ? GetEntPropFloat(witch, Prop_Send, "m_rage") : 0.0;
	bool sitting = (spdXY < 12.0 && rage < 0.45);

	// Candidate (fwdOffset, zOffset) pairs tuned for sitting hunched Witch vs upright/wandering/staggering Witch
	static const float sitZ[7]  = { 39.0, 36.0, 42.0, 33.0, 46.0, 52.0, 56.0 };
	static const float sitF[3]  = { 10.0, 4.0, 15.0 };
	static const float stdZ[7]  = { 56.0, 53.0, 59.0, 49.0, 62.0, 44.0, 39.0 };
	static const float stdF[3]  = { 3.0, 9.0, -4.0 };

	bool foundChest = false;
	float chestHit[3];
	int wRef = EntIndexToEntRef(witch);
	float now = GetGameTime();

	if (useCache && g_iWitchHeadCacheBot == bot && g_iWitchHeadCacheRef == wRef
		&& g_bWitchHeadCacheSitting == sitting
		&& (now - g_fWitchHeadCacheTime) <= 0.07
		&& g_iWitchHeadCacheIz >= 0 && g_iWitchHeadCacheIz < 7
		&& g_iWitchHeadCacheIfwd >= 0 && g_iWitchHeadCacheIfwd < 3
		&& GetVectorDistance(wOrig, g_fWitchHeadCacheOrigin, true) <= 64.0
		&& GetVectorDistance(botEye, g_fWitchHeadCacheEye, true) <= 256.0)
	{
		float zOff = sitting ? sitZ[g_iWitchHeadCacheIz] : stdZ[g_iWitchHeadCacheIz];
		float fOff = sitting ? sitF[g_iWitchHeadCacheIfwd] : stdF[g_iWitchHeadCacheIfwd];
		if (Witch_ProbeSingleHeadOffset(bot, botEye, witch, wOrig, wFwd, fOff, zOff, outHeadPos, allowChestFallback, chestHit, foundChest))
		{
			return true;
		}
	}

	for (int iz = 0; iz < 7; iz++)
	{
		float zOff = sitting ? sitZ[iz] : stdZ[iz];
		int fMax = (iz < 4) ? 3 : 1;
		for (int ifwd = 0; ifwd < fMax; ifwd++)
		{
			float fOff = sitting ? sitF[ifwd] : stdF[ifwd];
			if (Witch_ProbeSingleHeadOffset(bot, botEye, witch, wOrig, wFwd, fOff, zOff, outHeadPos, allowChestFallback, chestHit, foundChest))
			{
				if (useCache)
				{
					g_iWitchHeadCacheBot     = bot;
					g_iWitchHeadCacheRef     = wRef;
					g_fWitchHeadCacheTime    = now;
					g_fWitchHeadCacheOrigin  = wOrig;
					g_fWitchHeadCacheEye     = botEye;
					g_iWitchHeadCacheIz      = iz;
					g_iWitchHeadCacheIfwd    = ifwd;
					g_bWitchHeadCacheSitting = sitting;
				}
				return true;
			}
		}
	}

	if (allowChestFallback && foundChest)
	{
		outHeadPos = chestHit;
		return true;
	}
	return false;
}

// Computes dead-center torso/head aim point for point-blank crowning (lower for sitting Witch, higher for standing/wandering Witch!)
void Witch_GetCrownAimPoint(int witch, float outPos[3])
{
	GetEntPropVector(witch, Prop_Send, "m_vecOrigin", outPos);

	float vel[3];
	if (HasEntProp(witch, Prop_Data, "m_vecAbsVelocity"))
		GetEntPropVector(witch, Prop_Data, "m_vecAbsVelocity", vel);
	else
	{
		vel[0] = 0.0; vel[1] = 0.0; vel[2] = 0.0;
	}

	float spdXY = SquareRoot(vel[0] * vel[0] + vel[1] * vel[1]);
	float rage  = HasEntProp(witch, Prop_Send, "m_rage") ? GetEntPropFloat(witch, Prop_Send, "m_rage") : 0.0;

	// Sitting calm Witch torso/neck sits around +30u; walking/rising Witch chest sits around +40u!
	if (spdXY >= 12.0 || rage >= 0.45)
		outPos[2] += 40.0;
	else
		outPos[2] += 30.0;
}

// Turns off bot flashlight cleanly (EF_DIMLIGHT = 4) so bots never shine light into a calm Witch!
void Witch_TurnOffFlashlight(int bot)
{
	if (!HasEntProp(bot, Prop_Send, "m_fEffects")) return;
	int eff = GetEntProp(bot, Prop_Send, "m_fEffects");
	if ((eff & 4) != 0)
	{
		SetEntProp(bot, Prop_Send, "m_fEffects", eff & ~4);
	}
}

// Used by combat.inc: prevents stray bullets aimed at zombies from passing within `clearance` of a calm Witch!
// Uses cached calm Witch list -> O(1) zero-cost fast-path whenever no calm Witches exist!
bool Witch_WouldShotDisturbCalm(const float startPos[3], const float endPos[3], float clearance = 64.0)
{
	if (!g_bWitchStealthEnable || g_iCalmWitchCount <= 0) return false;

	float sx = endPos[0] - startPos[0];
	float sy = endPos[1] - startPos[1];
	float sz = endPos[2] - startPos[2];
	float segLenSqr = sx * sx + sy * sy + sz * sz;
	if (segLenSqr < 1.0) return false;

	float clrSqr = clearance * clearance;
	float wPos[3];
	for (int w = 0; w < g_iCalmWitchCount; w++)
	{
		wPos[0] = g_fCalmWitchPos[w][0];
		wPos[1] = g_fCalmWitchPos[w][1];
		wPos[2] = g_fCalmWitchPos[w][2] + 34.0;

		// Quick bounding distance skip (> 1000u from shooter)
		if (GetVectorDistance(startPos, wPos, true) > 1000000.0) continue;

		float wx = wPos[0] - startPos[0];
		float wy = wPos[1] - startPos[1];
		float wz = wPos[2] - startPos[2];

		// Project onto bullet ray; allow slight overshoot (+120u) behind the zombie in case bullets penetrate or miss!
		float t = (wx * sx + wy * sy + wz * sz) / segLenSqr;
		if (t < 0.0) t = 0.0;
		else if (t > 1.25) t = 1.25;

		float cx = startPos[0] + sx * t;
		float cy = startPos[1] + sy * t;
		float cz = startPos[2] + sz * t;

		float dx = wPos[0] - cx;
		float dy = wPos[1] - cy;
		float dz = wPos[2] - cz;
		if ((dx * dx + dy * dy + dz * dz) <= clrSqr)
		{
			return true;
		}
	}
	return false;
}

// Used by horde_tactics.inc: prevents throwing Molotov / Pipebomb / Bile near an un-startled Witch!
bool Witch_WouldBlastDisturbCalm(const float centerPos[3], float radius = 260.0)
{
	if (!g_bWitchStealthEnable || g_iCalmWitchCount <= 0) return false;

	float radSqr = radius * radius;
	for (int w = 0; w < g_iCalmWitchCount; w++)
	{
		if (FloatAbs(g_fCalmWitchPos[w][2] - centerPos[2]) <= 120.0
			&& GetVectorDistance(centerPos, g_fCalmWitchPos[w], true) <= radSqr)
		{
			return true;
		}
	}
	return false;
}

// Used by formation.inc: never place a bot's formation slot within 230u of an un-startled Witch!
void Witch_PushSlotAwayFromCalm(int leader, float slotPos[3])
{
	if (!g_bWitchStealthEnable || g_iCalmWitchCount <= 0) return;

	for (int w = 0; w < g_iCalmWitchCount; w++)
	{
		if (FloatAbs(slotPos[2] - g_fCalmWitchPos[w][2]) > 96.0) continue;

		float dx = slotPos[0] - g_fCalmWitchPos[w][0];
		float dy = slotPos[1] - g_fCalmWitchPos[w][1];
		float dXY = SquareRoot(dx * dx + dy * dy);
		if (dXY >= 230.0) continue;

		float baseYaw = (dXY > 4.0) ? RadToDeg(ArcTangent2(dy, dx)) : 0.0;
		static const float offsets[7] = { 0.0, 35.0, -35.0, 70.0, -70.0, 110.0, -110.0 };
		for (int a = 0; a < 7; a++)
		{
			float rad = DegToRad(BotAI_NormalizeAngle(baseYaw + offsets[a]));
			float cand[3];
			cand[0] = g_fCalmWitchPos[w][0] + Cosine(rad) * 245.0;
			cand[1] = g_fCalmWitchPos[w][1] + Sine(rad) * 245.0;
			cand[2] = slotPos[2];
			if (BotAI_HasWalkableDirectPath(leader, slotPos, cand))
			{
				slotPos[0] = cand[0];
				slotPos[1] = cand[1];
				return;
			}
		}
	}
}

bool Witch_HasAnyTankOrPinNear(const float pos[3], float tankRange)
{
	float tPos[3];
	float tankSqr = tankRange * tankRange;
	for (int i = 1; i <= MaxClients; i++)
	{
		if (!IsClientInGame(i) || !IsPlayerAlive(i)) continue;
		int team = GetClientTeam(i);
		if (team == TEAM_INFECTED && GetEntProp(i, Prop_Send, "m_isGhost") == 0 && GetEntProp(i, Prop_Send, "m_zombieClass") == ZOMBIE_TANK)
		{
			GetClientAbsOrigin(i, tPos);
			if (GetVectorDistance(pos, tPos, true) <= tankSqr) return true;
		}
		else if (team == TEAM_SURVIVOR && L4D_IsPlayerPinned(i))
		{
			GetClientAbsOrigin(i, tPos);
			if (GetVectorDistance(pos, tPos, true) <= 810000.0) return true; // 900^2
		}
	}
	return false;
}

bool Witch_IsHumanSneakingNear(const float wPos[3], float now)
{
	float hPos[3];
	for (int h = 1; h <= MaxClients; h++)
	{
		if (!BotAI_IsAliveHuman(h)) continue;
		if ((now - g_fHumanLastSneak[h]) > 2.5) continue;
		GetClientAbsOrigin(h, hPos);
		if (FloatAbs(hPos[2] - wPos[2]) <= 140.0 && GetVectorDistance(hPos, wPos) <= 520.0)
		{
			return true;
		}
	}
	return false;
}

bool Witch_IsHumanNearWitch(const float wPos[3], float maxDist)
{
	bool anyHuman = false;
	float hPos[3];
	for (int h = 1; h <= MaxClients; h++)
	{
		if (!BotAI_IsAliveHuman(h)) continue;
		anyHuman = true;
		GetClientAbsOrigin(h, hPos);
		if (FloatAbs(hPos[2] - wPos[2]) <= 120.0 && GetVectorDistance(hPos, wPos) <= maxDist)
		{
			return true;
		}
	}
	return !anyHuman;
}

Action Witch_Timer_Tick(Handle timer)
{
	if (!g_bWitchStealthEnable && g_iWitchCrownMode <= 0)
	{
		return Plugin_Continue;
	}
	if (!L4D_HasAnySurvivorLeftSafeArea())
	{
		if (g_iCalmWitchCount > 0 || g_iWitchCrownBot > 0)
		{
			Witch_ResetAll(false);
		}
		return Plugin_Continue;
	}

	float now = GetGameTime();
	if (g_iWitchManualRef != INVALID_ENT_REFERENCE && now >= g_fWitchManualUntil)
	{
		g_iWitchManualRef = INVALID_ENT_REFERENCE;
	}

	// Collect all alive calm Witches in one fast pass & refresh module cache for OnPlayerRunCmd
	int calmWitches[WITCH_MAX_CALM];
	float calmPos[WITCH_MAX_CALM][3];
	float calmRage[WITCH_MAX_CALM];
	int calmCount = 0;

	int ent = -1;
	while ((ent = FindEntityByClassname(ent, "witch")) != -1 && calmCount < WITCH_MAX_CALM)
	{
		if (!Witch_IsAliveCalm(ent)) continue;
		calmWitches[calmCount] = ent;
		GetEntPropVector(ent, Prop_Send, "m_vecOrigin", calmPos[calmCount]);
		g_fCalmWitchPos[calmCount] = calmPos[calmCount];
		calmRage[calmCount] = HasEntProp(ent, Prop_Send, "m_rage") ? GetEntPropFloat(ent, Prop_Send, "m_rage") : 0.0;
		calmCount++;
	}
	g_iCalmWitchCount = calmCount;

	// Step 1: Validate / Drive Active Shotgun Crowner OR Sniper Headshot-Kill Bot
	if (g_iWitchCrownBot > 0)
	{
		int bot = g_iWitchCrownBot;
		int wEnt = EntRefToEntIndex(g_iWitchCrownRef);

		bool valid = (BotAI_IsAliveBot(bot)
			&& wEnt > MaxClients && IsValidEntity(wEnt)
			&& (!HasEntProp(wEnt, Prop_Data, "m_iHealth") || GetEntProp(wEnt, Prop_Data, "m_iHealth") > 0)
			&& !L4D_IsPlayerIncapacitated(bot) && !L4D_IsPlayerPinned(bot) && !L4D_IsPlayerHangingFromLedge(bot)
			&& !g_bHazardEscaping[bot] && !g_bFormationRescuing[bot] && !g_bReviveGoing[bot]);

		int wpn = -1, clip = 0;
		char wpnCls[32];
		int tier = 0;
		if (valid)
		{
			tier = g_bWitchCrownIsSniper
				? Witch_GetSniperTier(bot, wpn, clip, wpnCls)
				: Witch_GetShotgunTier(bot, wpn, clip, wpnCls);
			if (tier == 0 || clip <= 0) valid = false;
		}

		if (valid)
		{
			float wPos[3], botPos[3];
			GetEntPropVector(wEnt, Prop_Send, "m_vecOrigin", wPos);
			GetClientAbsOrigin(bot, botPos);
			float dist = GetVectorDistance(botPos, wPos);
			float rage = HasEntProp(wEnt, Prop_Send, "m_rage") ? GetEntPropFloat(wEnt, Prop_Send, "m_rage") : 0.0;

			if (g_bWitchCrownIsSniper)
			{
				// Sniper Witch-Kill: stay at safe ranged firing stance (never rush up to Witch!)
				// Hand over to full-squad combat if Witch rushes < 210u while raging or survives > 2.6s after shot #1!
				if (Witch_HasAnyTankOrPinNear(botPos, 450.0))
					valid = false;
				else if (dist > 1050.0 || (rage >= 0.99 && dist < 210.0))
					valid = false;
				else if (g_fWitchCrownFireStart > 0.0 && (now - g_fWitchCrownFireStart) > 2.6)
					valid = false;
				else if (g_fWitchCrownFireStart <= 0.0 && (now - g_fWitchCrownStart) > 3.5)
				{
					Witch_Blacklist(wEnt, 10.0);
					valid = false;
				}
				else
				{
					Witch_TurnOffFlashlight(bot);
					if (GetEntPropEnt(bot, Prop_Send, "m_hActiveWeapon") != wpn && wpnCls[0] != '\0')
					{
						FakeClientCommand(bot, "use %s", wpnCls);
					}
					g_bWitchCrowning[bot] = true;
					if (g_bWitchCrownUsingMove)
					{
						g_bWitchCrownUsingMove = false;
						BotAI_SafeResetBotMove(bot, MOD_WITCH);
					}
				}
			}
			else
			{
				// Shotgun Point-Blank Crown:
				// If Witch already went full rage for >0.85s without dying, yield to full-squad combat focus fire!
				if (rage >= 0.99 && (g_fWitchCrownFireStart > 0.0 && (now - g_fWitchCrownFireStart) > 0.85))
				{
					valid = false;
				}
				else if (rage >= 0.99 && dist > 110.0)
				{
					valid = false;
				}
				else if (Witch_HasAnyTankOrPinNear(botPos, 450.0))
				{
					valid = false;
				}
				else if ((g_fWitchCrownFireStart <= 0.0 && (now - g_fWitchCrownStart) > 7.5)
					|| (g_fWitchCrownFireStart > 0.0 && (now - g_fWitchCrownFireStart) > 2.0))
				{
					Witch_Blacklist(wEnt, 15.0);
					valid = false;
				}
				else
				{
					Witch_TurnOffFlashlight(bot);

					// Ensure bot is holding its primary shotgun!
					if (GetEntPropEnt(bot, Prop_Send, "m_hActiveWeapon") != wpn && wpnCls[0] != '\0')
					{
						FakeClientCommand(bot, "use %s", wpnCls);
					}

					g_bWitchCrowning[bot] = true;

					bool direct = (dist <= 260.0 && FloatAbs(wPos[2] - botPos[2]) <= 48.0
						&& GetEntityMoveType(bot) != MOVETYPE_LADDER
						&& BotAI_HasWalkableDirectPath(bot, botPos, wPos));
					g_bWitchCrownDirect = direct;

					if (direct || dist <= 56.0)
					{
						if (g_bWitchCrownUsingMove)
						{
							g_bWitchCrownUsingMove = false;
							BotAI_SafeResetBotMove(bot, MOD_WITCH);
						}
					}
					else if (!g_bWitchCrownUsingMove || (now - g_fWitchCrownLastMove) >= 0.60)
					{
						g_bWitchCrownUsingMove = true;
						g_fWitchCrownLastMove  = now;
						L4D2_CommandABot(bot, 0, BOT_CMD_MOVE, wPos);
					}
				}
			}
		}

		if (!valid)
		{
			Witch_ClearCrown(true);
		}
	}

	// Step 2: Assign a Shotgun Bot (point-blank crown) OR Sniper Bot (ranged headshot-stagger kill!)
	if (g_iWitchCrownBot == 0 && g_iWitchCrownMode > 0 && calmCount > 0)
	{
		int bestBot = 0;
		int bestWitch = -1;
		int bestTier = 0;
		bool bestIsSniper = false;
		float bestScore = -999999.0;

		float botPos[3], botEye[3], wEye[3], headProbe[3];

		for (int w = 0; w < calmCount; w++)
		{
			int wEnt = calmWitches[w];
			if (Witch_IsBlacklisted(wEnt, now)) continue;
			if (Witch_HasAnyTankOrPinNear(calmPos[w], 480.0)) continue;

			bool isManual    = (g_iWitchManualRef == EntIndexToEntRef(wEnt) && now < g_fWitchManualUntil);
			bool isEmergency = (calmRage[w] >= 0.30);
			bool humanSneak  = Witch_IsHumanSneakingNear(calmPos[w], now);

			// In Smart Mode (1): if the human player is crouching/sneaking past this Witch, RESPECT their stealth (unless emergency)!
			if (g_iWitchCrownMode == 1 && humanSneak && !isManual && !isEmergency) continue;

			float shotgunRange = isManual ? 900.0 : (isEmergency ? 320.0 : g_fWitchCrownRange);
			float sniperMaxRng = (g_fWitchCrownRange > 850.0) ? g_fWitchCrownRange : 850.0;
			if (isManual && sniperMaxRng < 950.0) sniperMaxRng = 950.0;

			bool humanNearForShotgun = (isManual || isEmergency || Witch_IsHumanNearWitch(calmPos[w], shotgunRange + 80.0));
			bool humanNearForSniper  = (isManual || isEmergency || Witch_IsHumanNearWitch(calmPos[w], sniperMaxRng + 120.0));

			bool witchNavSafe = !BotAI_IsHazardNear(calmPos[w], 25600.0);
			if (witchNavSafe)
			{
				Address wArea = L4D_GetNearestNavArea(calmPos[w], 64.0, false, false, false, TEAM_SURVIVOR);
				if (wArea == Address_Null || L4D_NavArea_IsBlocked(wArea, TEAM_SURVIVOR, false)) witchNavSafe = false;
			}

			wEye = calmPos[w];
			wEye[2] += 36.0;

			for (int b = 1; b <= MaxClients; b++)
			{
				if (!BotAI_IsAliveBot(b)) continue;
				if (L4D_IsPlayerIncapacitated(b) || L4D_IsPlayerPinned(b) || L4D_IsPlayerHangingFromLedge(b)) continue;
				if (GetEntityMoveType(b) == MOVETYPE_LADDER) continue;
				if (GetEntPropEnt(b, Prop_Send, "m_reviveTarget") > 0 || GetEntProp(b, Prop_Send, "m_iCurrentUseAction") != 0) continue;
				if (g_bHazardEscaping[b] || g_bFormationRescuing[b] || g_bTriggerActive[b] || g_bHordeThrowing[b] || g_bReviveGoing[b] || g_bLadderWaiting[b] || g_bLadderClearing[b] || g_bDoorClosingBot[b] || g_bEndZoneEntering[b]) continue;

				GetClientAbsOrigin(b, botPos);
				if (BotAI_HasLivingCommonWithin(botPos, 11025.0)) continue; // Clear point-blank zombies first

				float d = GetVectorDistance(botPos, calmPos[w]);

				// Option A: Shotgun Point-Blank Crown
				int wpn = -1, clip = 0;
				char wpnCls[32];
				int sTier = Witch_GetShotgunTier(b, wpn, clip, wpnCls);
				if (sTier > 0 && witchNavSafe && humanNearForShotgun
					&& ((sTier == 2 && clip >= 2) || (sTier == 1 && clip >= 1))
					&& FloatAbs(botPos[2] - calmPos[w][2]) <= 96.0 && d <= shotgunRange)
				{
					bool losOk = isManual;
					if (!losOk)
					{
						GetClientEyePosition(b, botEye);
						losOk = BotAI_HasSightLOS(b, botEye, wEye, wEnt);
					}
					if (losOk)
					{
						float score = float(sTier) * 200.0 - d + (isEmergency ? 300.0 : 0.0) + (isManual ? 400.0 : 0.0);
						if (score > bestScore)
						{
							bestScore    = score;
							bestBot      = b;
							bestWitch    = wEnt;
							bestTier     = sTier;
							bestIsSniper = false;
						}
					}
				}

				// Option B: Sniper Rifle Ranged Headshot-Stagger Kill (no need to walk near Witch!)
				int snTier = Witch_GetSniperTier(b, wpn, clip, wpnCls);
				if (snTier > 0 && humanNearForSniper && d <= sniperMaxRng && FloatAbs(botPos[2] - calmPos[w][2]) <= 260.0)
				{
					bool fastSemi = (snTier >= 3); // Military Sniper / Hunting Rifle (0.25s rapid 4-headshot solo kill)
					int minClip   = fastSemi ? 5 : ((snTier == 2) ? 3 : 4);
					float minDist = fastSemi ? (isManual ? 180.0 : 250.0) : (isManual ? 240.0 : 380.0);
					if (clip >= minClip && d >= minDist)
					{
						GetClientEyePosition(b, botEye);
						// Require CONFIRMED live HITGROUP_HEAD hitbox lock before ever taking the shot!
						if (Witch_FindHeadshotPoint(b, botEye, wEnt, headProbe, false))
						{
							// Fast semi-auto snipers with clean headshot LOS from safe distance score high (zero approach risk!)
							float baseBonus = fastSemi ? (480.0 + float(snTier) * 40.0) : (180.0 + float(snTier) * 30.0);
							float score = baseBonus - d * 0.35 + (isEmergency ? 260.0 : 0.0) + (isManual ? 400.0 : 0.0);
							if (score > bestScore)
							{
								bestScore    = score;
								bestBot      = b;
								bestWitch    = wEnt;
								bestTier     = snTier;
								bestIsSniper = true;
							}
						}
					}
				}
			}
		}

		if (bestBot > 0 && bestWitch > MaxClients)
		{
			g_iWitchCrownBot          = bestBot;
			g_iWitchCrownRef          = EntIndexToEntRef(bestWitch);
			g_iWitchCrownWpnTier      = bestTier;
			g_bWitchCrownIsSniper     = bestIsSniper;
			g_fWitchCrownStart        = now;
			g_fWitchCrownLastMove     = 0.0;
			g_fWitchCrownFireStart    = 0.0;
			g_fWitchCrownNextRelease  = 0.0;
			g_fWitchSniperNextDuckChk = 0.0;
			g_bWitchSniperCanDuck     = false;
			g_bWitchCrownDirect       = false;
			g_bWitchCrownUsingMove    = false;
			g_bWitchCrowning[bestBot] = true;
			Witch_TurnOffFlashlight(bestBot);

			if (g_iWitchManualRef == g_iWitchCrownRef)
			{
				g_iWitchManualRef = INVALID_ENT_REFERENCE;
			}
		}
	}

	// Step 3: Stealth Bypass State for all non-crowning bots near any calm Witch!
	float bPos[3], bEye[3], wChest[3];
	for (int b = 1; b <= MaxClients; b++)
	{
		g_bWitchStealth[b]     = false;
		g_fWitchStealthDist[b] = 99999.0;

		if (!g_bWitchStealthEnable || calmCount == 0 || !BotAI_IsAliveBot(b) || g_bWitchCrowning[b]) continue;
		if (L4D_IsPlayerIncapacitated(b) || L4D_IsPlayerPinned(b) || L4D_IsPlayerHangingFromLedge(b)) continue;

		GetClientAbsOrigin(b, bPos);
		GetClientEyePosition(b, bEye);
		float bestD = 360.0;
		int nearIdx = -1;
		for (int w = 0; w < calmCount; w++)
		{
			if (FloatAbs(bPos[2] - calmPos[w][2]) > 128.0) continue;
			float d = BotAI_GetDistXY(bPos, calmPos[w]);
			if (d < bestD)
			{
				// Skip bots separated from Witch by solid apartment/saferoom walls (no LOS AND far nav walk around)
				wChest[0] = calmPos[w][0];
				wChest[1] = calmPos[w][1];
				wChest[2] = calmPos[w][2] + 34.0;
				if (!BotAI_HasSightLOS(b, bEye, wChest, calmWitches[w]))
				{
					float navD = L4D2_NavAreaTravelDistance(bPos, calmPos[w], false);
					if (navD < 0.0 || navD > 340.0) continue;
				}
				bestD = d;
				nearIdx = w;
			}
		}

		if (nearIdx != -1)
		{
			// Always kill flashlight within 360u of a calm Witch!
			Witch_TurnOffFlashlight(b);
			if (bestD <= 290.0)
			{
				g_bWitchStealth[b]     = true;
				g_fWitchStealthPos[b]  = calmPos[nearIdx];
				g_fWitchStealthDist[b] = bestD;
			}
		}
	}

	return Plugin_Continue;
}

// Priority 1.3 in OnPlayerRunCmd: Active Shotgun Crowning (hold fire during approach, crouch & unload point-blank <= 46u!)
bool Witch_OnPlayerRunCmd_Crown(int client, int &buttons, float vel[3], float angles[3])
{
	if (g_iWitchCrownBot != client || !g_bWitchCrowning[client]) return false;
	if (!BotAI_IsAliveBot(client))
	{
		Witch_ClearCrown(false);
		return false;
	}

	int wEnt = EntRefToEntIndex(g_iWitchCrownRef);
	if (wEnt <= MaxClients || !IsValidEntity(wEnt)
		|| (HasEntProp(wEnt, Prop_Data, "m_iHealth") && GetEntProp(wEnt, Prop_Data, "m_iHealth") <= 0))
	{
		Witch_ClearCrown(true);
		return false;
	}

	float botPos[3], botEye[3], wPos[3], wAim[3];
	GetClientAbsOrigin(client, botPos);
	GetClientEyePosition(client, botEye);
	GetEntPropVector(wEnt, Prop_Send, "m_vecOrigin", wPos);
	Witch_GetCrownAimPoint(wEnt, wAim);

	float distXY = BotAI_GetDistXY(botPos, wPos);
	float dist3D = GetVectorDistance(botPos, wPos);
	float rage   = HasEntProp(wEnt, Prop_Send, "m_rage") ? GetEntPropFloat(wEnt, Prop_Send, "m_rage") : 0.0;
	float now    = GetGameTime();

	// ---- SNIPER RIFLE RANGED HEADSHOT-STAGGER KILL MODE ----
	if (g_bWitchCrownIsSniper)
	{
		if (rage >= 0.99 && distXY < 210.0)
		{
			Witch_ClearCrown(true);
			return false;
		}

		int snWpn = -1, snClip = 0;
		char snCls[32];
		int snTier = Witch_GetSniperTier(client, snWpn, snClip, snCls);
		if (snTier == 0 || snClip <= 0)
		{
			Witch_ClearCrown(true);
			return false;
		}

		Witch_TurnOffFlashlight(client);

		bool holdingSniper = (GetEntPropEnt(client, Prop_Send, "m_hActiveWeapon") == snWpn);
		if (!holdingSniper && snCls[0] != '\0' && now >= g_fWitchCrownLastSwap)
		{
			g_fWitchCrownLastSwap = now + 0.15;
			FakeClientCommand(client, "use %s", snCls);
		}

		// Full dead-stop for zero movement spread; crouch ONLY if crouched eye height keeps clean HITGROUP_HEAD LOS!
		vel[0] = 0.0;
		vel[1] = 0.0;
		buttons &= ~(IN_JUMP | IN_ATTACK2 | IN_RELOAD);

		if (now >= g_fWitchSniperNextDuckChk)
		{
			g_fWitchSniperNextDuckChk = now + 0.12;
			float duckEye[3], tmpHead[3];
			duckEye[0] = botPos[0];
			duckEye[1] = botPos[1];
			duckEye[2] = botPos[2] + 44.0;
			g_bWitchSniperCanDuck = Witch_FindHeadshotPoint(client, duckEye, wEnt, tmpHead, false);
		}
		if (g_bWitchSniperCanDuck)
		{
			buttons |= IN_DUCK;
		}
		else
		{
			buttons &= ~IN_DUCK;
		}

		bool alreadyFired = (g_fWitchCrownFireStart > 0.0);
		float headTarget[3];
		bool locked = Witch_FindHeadshotPoint(client, botEye, wEnt, headTarget, alreadyFired, true);
		if (!locked)
		{
			buttons &= ~IN_ATTACK;
			if (!alreadyFired && (now - g_fWitchCrownStart) > 1.2)
			{
				Witch_ClearCrown(true);
				return false;
			}
			return true;
		}

		// Lock dead-center onto HITGROUP_HEAD with full m_vecPunchAngle recoil cancellation!
		float desiredAng[3];
		BotAI_GetAimAngles(botEye, headTarget, desiredAng);
		if (HasEntProp(client, Prop_Send, "m_vecPunchAngle"))
		{
			float punch[3];
			GetEntPropVector(client, Prop_Send, "m_vecPunchAngle", punch);
			desiredAng[0] = BotAI_ClampFloat(desiredAng[0] - punch[0], -89.0, 89.0);
			desiredAng[1] = BotAI_NormalizeAngle(desiredAng[1] - punch[1]);
		}

		angles[0] = desiredAng[0];
		angles[1] = desiredAng[1];
		angles[2] = 0.0;
		TeleportEntity(client, NULL_VECTOR, desiredAng, NULL_VECTOR);

		if (!holdingSniper)
		{
			buttons &= ~IN_ATTACK;
			return true;
		}

		// Before shot #1, wait until horizontal speed is dead-still (< 15 u/s) so shot #1 is a 100% pinpoint headshot stagger!
		float curVel[3];
		GetEntPropVector(client, Prop_Data, "m_vecVelocity", curVel);
		float spdSqr = curVel[0] * curVel[0] + curVel[1] * curVel[1];
		if (!alreadyFired && (spdSqr > 225.0 || (now - g_fWitchCrownStart) < 0.08))
		{
			buttons &= ~IN_ATTACK;
			return true;
		}

		bool inReload = (HasEntProp(snWpn, Prop_Send, "m_bInReload") && GetEntProp(snWpn, Prop_Send, "m_bInReload") != 0);
		float nextAtk = HasEntProp(snWpn, Prop_Send, "m_flNextPrimaryAttack") ? GetEntPropFloat(snWpn, Prop_Send, "m_flNextPrimaryAttack") : 0.0;
		if (!inReload && now >= g_fWitchCrownNextRelease && now >= nextAtk)
		{
			if (!alreadyFired) g_fWitchCrownFireStart = now;
			buttons |= IN_ATTACK;
			g_fWitchCrownNextRelease = now + 0.04;
		}
		else
		{
			buttons &= ~IN_ATTACK;
		}
		return true;
	}

	// ---- SHOTGUN POINT-BLANK CROWN MODE ----
	// If Witch went full rage while we are still far away (> 115u), hand over immediately to full-squad combat!
	if (rage >= 0.99 && distXY > 115.0)
	{
		Witch_ClearCrown(true);
		return false;
	}

	// Verify bot actually has its loaded shotgun equipped before ever firing!
	int shotWpn = -1, shotClip = 0;
	char shotCls[32];
	int shotTier = Witch_GetShotgunTier(client, shotWpn, shotClip, shotCls);
	if (shotTier == 0 || shotClip <= 0)
	{
		Witch_ClearCrown(true);
		return false;
	}

	bool holdingShotgun = (GetEntPropEnt(client, Prop_Send, "m_hActiveWeapon") == shotWpn);
	if (!holdingShotgun && shotCls[0] != '\0' && now >= g_fWitchCrownLastSwap)
	{
		g_fWitchCrownLastSwap = now + 0.15;
		FakeClientCommand(client, "use %s", shotCls);
	}

	// Always keep flashlight off during approach!
	Witch_TurnOffFlashlight(client);

	float pointBlankDist = (g_iWitchCrownWpnTier == 2) ? 48.0 : 42.0;
	bool emergencyBlast  = (rage >= 0.99 && distXY <= 115.0);

	// Fast, locked tracking onto Witch only when at close range or walking directly (never snap-turn mid NavMesh cornering)
	if (g_bWitchCrownDirect || distXY <= 115.0)
	{
		float desiredAng[3];
		BotAI_GetAimAngles(botEye, wAim, desiredAng);
		angles[0] = desiredAng[0];
		angles[1] = desiredAng[1];
		angles[2] = 0.0;
		TeleportEntity(client, NULL_VECTOR, desiredAng, NULL_VECTOR);
	}

	if ((distXY <= pointBlankDist || emergencyBlast) && FloatAbs(wPos[2] - botPos[2]) <= 56.0)
	{
		// POINT-BLANK CROWN SHOT! Crouch to tighten spread & align height, freeze movement, and blast center-mass!
		vel[0] = 0.0;
		vel[1] = 0.0;
		buttons |= IN_DUCK;
		buttons &= ~(IN_JUMP | IN_ATTACK2 | IN_RELOAD);

		if (!holdingShotgun)
		{
			buttons &= ~IN_ATTACK;
			return true;
		}

		// Friendly-fire guard before blasting calm Witch (skip guard if Witch is already raging at point-blank!)
		bool teammateInFront = false;
		if (!emergencyBlast)
		{
			TR_TraceRayFilter(botEye, wAim, MASK_SHOT, RayType_EndPoint, BotAI_TraceFilter_NoSelf, client);
			if (TR_DidHit())
			{
				int hit = TR_GetEntityIndex();
				if (hit > 0 && hit <= MaxClients && IsClientInGame(hit) && GetClientTeam(hit) == TEAM_SURVIVOR)
				{
					teammateInFront = true;
				}
			}
		}

		if (teammateInFront)
		{
			buttons &= ~IN_ATTACK;
			return true;
		}

		bool inReload = (HasEntProp(shotWpn, Prop_Send, "m_bInReload") && GetEntProp(shotWpn, Prop_Send, "m_bInReload") != 0);
		float nextAtk = HasEntProp(shotWpn, Prop_Send, "m_flNextPrimaryAttack") ? GetEntPropFloat(shotWpn, Prop_Send, "m_flNextPrimaryAttack") : 0.0;
		if (inReload && !emergencyBlast)
		{
			buttons &= ~IN_ATTACK;
			return true;
		}
		if (g_fWitchCrownFireStart <= 0.0 && (emergencyBlast || now >= nextAtk))
		{
			g_fWitchCrownFireStart = now;
		}

		// Wait 1 tick (~0.04s) for crouch + aim to settle before pulling the trigger (instant if already raging!)
		if (emergencyBlast || (g_fWitchCrownFireStart > 0.0 && (now - g_fWitchCrownFireStart) >= 0.04 && now >= nextAtk))
		{
			buttons |= IN_ATTACK;
		}
		else
		{
			buttons &= ~IN_ATTACK;
		}
		return true;
	}

	// APPROACH PHASE: STRICTLY HOLD FIRE until point-blank!
	buttons &= ~(IN_ATTACK | IN_RELOAD);

	if (g_bWitchCrownDirect && dist3D > pointBlankDist)
	{
		float dx = wPos[0] - botPos[0];
		float dy = wPos[1] - botPos[1];
		float len = SquareRoot(dx * dx + dy * dy);
		if (len > 1.0)
		{
			// Move swiftly once close (< 190u) so we reach point-blank before rage hits 1.0!
			float spd = (len < 190.0) ? 245.0 : 210.0;
			BotAI_SetWorldMoveDir(angles, dx / len, dy / len, spd, vel);
			buttons &= ~(IN_DUCK | IN_SPEED);
		}
	}
	return true;
}

// Priority 3.5 in OnPlayerRunCmd: Stealth Walk & Tangential Avoidance around Calm Witches!
bool Witch_OnPlayerRunCmd_Stealth(int client, int &buttons, float vel[3], const float angles[3])
{
	if (!g_bWitchStealthEnable || !g_bWitchStealth[client] || g_bWitchCrowning[client]) return false;
	if (!BotAI_IsAliveBot(client) || g_bHazardEscaping[client] || g_bFormationRescuing[client]) return false;
	if (g_bCombatKitingTank[client] || g_bCombatFlankingRiot[client] || g_bLadderClearing[client] || g_bEndZoneEntering[client]) return false;
	if (GetEntityMoveType(client) == MOVETYPE_LADDER) return false;
	if (L4D_IsPlayerIncapacitated(client) || L4D_IsPlayerPinned(client) || L4D_IsPlayerHangingFromLedge(client)) return false;

	float bPos[3];
	GetClientAbsOrigin(client, bPos);
	float awayX = bPos[0] - g_fWitchStealthPos[client][0];
	float awayY = bPos[1] - g_fWitchStealthPos[client][1];
	float dXY   = SquareRoot(awayX * awayX + awayY * awayY);
	if (dXY > 295.0)
	{
		g_bWitchStealth[client] = false;
		return false;
	}

	bool changed = false;

	// Quiet walk (+SPEED) within 285u; crouch (+DUCK) within 195u so Witch rage stays calm!
	if ((buttons & IN_SPEED) == 0)
	{
		buttons |= IN_SPEED;
		changed = true;
	}
	if (dXY <= 195.0 && !g_bReviveGoing[client] && (buttons & IN_DUCK) == 0)
	{
		buttons |= IN_DUCK;
		changed = true;
	}

	// Don't deflect path if bot is actively rescuing a ledge/incap teammate, just keep quiet walk!
	if (g_bReviveGoing[client]) return changed;

	float yawOnly[3], fwd[3], right[3];
	yawOnly[0] = 0.0; yawOnly[1] = angles[1]; yawOnly[2] = 0.0;
	GetAngleVectors(yawOnly, fwd, right, NULL_VECTOR);

	float wVx = fwd[0] * vel[0] + right[0] * vel[1];
	float wVy = fwd[1] * vel[0] + right[1] * vel[1];
	float spd = SquareRoot(wVx * wVx + wVy * wVy);

	if (dXY > 1.0)
	{
		awayX /= dXY;
		awayY /= dXY;

		if (dXY < 145.0)
		{
			// Too close to a calm Witch -> verify walkable ledge/hazard-free backout (or tangential step) before moving!
			float stepDir[2];
			stepDir[0] = awayX; stepDir[1] = awayY;
			if (BotAI_IsSafeLateralStep(client, bPos, stepDir, 44.0))
			{
				BotAI_SetWorldMoveDir(angles, awayX, awayY, 95.0, vel);
				return true;
			}
			stepDir[0] = -awayY; stepDir[1] = awayX;
			if (BotAI_IsSafeLateralStep(client, bPos, stepDir, 44.0))
			{
				BotAI_SetWorldMoveDir(angles, -awayY, awayX, 95.0, vel);
				return true;
			}
			stepDir[0] = awayY; stepDir[1] = -awayX;
			if (BotAI_IsSafeLateralStep(client, bPos, stepDir, 44.0))
			{
				BotAI_SetWorldMoveDir(angles, awayY, -awayX, 95.0, vel);
				return true;
			}
			vel[0] = 0.0;
			vel[1] = 0.0;
			return true;
		}

		if (dXY < 215.0 && spd > 10.0)
		{
			// Cancel any velocity component pushing CLOSER into the Witch's aggro circle -> smooth tangential bypass!
			float towardDot = -(wVx * awayX + wVy * awayY);
			if (towardDot > 0.0)
			{
				wVx += awayX * (towardDot * 1.15);
				wVy += awayY * (towardDot * 1.15);
				spd = SquareRoot(wVx * wVx + wVy * wVy);
				float maxSpd = (dXY <= 195.0) ? 95.0 : 125.0;
				if (spd > maxSpd && spd > 1.0)
				{
					wVx = (wVx / spd) * maxSpd;
					wVy = (wVy / spd) * maxSpd;
				}
				BotAI_SetWorldMoveVelocity(angles, wVx, wVy, vel);
				return true;
			}
		}
	}

	// Clamp walk speed when quietly passing by a calm Witch
	float cap = (dXY <= 195.0) ? 95.0 : 130.0;
	if (spd > cap && spd > 1.0)
	{
		wVx = (wVx / spd) * cap;
		wVy = (wVy / spd) * cap;
		BotAI_SetWorldMoveVelocity(angles, wVx, wVy, vel);
		changed = true;
	}

	return changed;
}

Action Witch_Cmd_Crown(int client, int args)
{
	if (!BotAI_IsAliveHuman(client)) return Plugin_Handled;

	float now = GetGameTime();
	if (now < g_fWitchCmdCD[client]) return Plugin_Handled;
	g_fWitchCmdCD[client] = now + 2.0;

	if (g_iWitchCrownMode <= 0)
	{
		PrintToChat(client, "\x04[女巫] \x01当前已关闭秒杀女巫功能 (l4d2_bot_ai_witch_crown = 0)。");
		return Plugin_Handled;
	}
	if (!L4D_HasAnySurvivorLeftSafeArea())
	{
		PrintToChat(client, "\x04[女巫] \x01请先离开初始安全屋后再使用 !crown。");
		return Plugin_Handled;
	}

	float hPos[3], wPos[3];
	GetClientAbsOrigin(client, hPos);

	int bestWitch = -1;
	float bestDist = 900.0;
	int ent = -1;
	while ((ent = FindEntityByClassname(ent, "witch")) != -1)
	{
		if (!Witch_IsAliveCalm(ent)) continue;
		GetEntPropVector(ent, Prop_Send, "m_vecOrigin", wPos);
		float d = GetVectorDistance(hPos, wPos);
		if (d < bestDist)
		{
			bestDist = d;
			bestWitch = ent;
		}
	}

	if (bestWitch <= MaxClients)
	{
		PrintToChat(client, "\x04[女巫] \x01附近 900 距离内没有未惊动的女巫。");
		return Plugin_Handled;
	}

	GetEntPropVector(bestWitch, Prop_Send, "m_vecOrigin", wPos);
	if (Witch_HasAnyTankOrPinNear(wPos, 480.0))
	{
		PrintToChat(client, "\x04[女巫] \x01附近有 Tank 或队友被控，暂不执行 !crown。");
		return Plugin_Handled;
	}

	bool witchNavSafe = !BotAI_IsHazardNear(wPos, 25600.0);
	if (witchNavSafe)
	{
		Address wArea = L4D_GetNearestNavArea(wPos, 64.0, false, false, false, TEAM_SURVIVOR);
		if (wArea == Address_Null || L4D_NavArea_IsBlocked(wArea, TEAM_SURVIVOR, false)) witchNavSafe = false;
	}

	bool hasShotgunBot = false;
	bool hasSniperBot  = false;
	float bPos[3], bEye[3], headProbe[3];
	for (int b = 1; b <= MaxClients; b++)
	{
		if (!BotAI_IsAliveBot(b) || L4D_IsPlayerIncapacitated(b) || L4D_IsPlayerPinned(b) || L4D_IsPlayerHangingFromLedge(b)) continue;
		if (GetEntityMoveType(b) == MOVETYPE_LADDER || g_bHazardEscaping[b] || g_bFormationRescuing[b]
			|| g_bTriggerActive[b] || g_bReviveGoing[b] || g_bLadderWaiting[b] || g_bLadderClearing[b] || g_bDoorClosingBot[b] || g_bEndZoneEntering[b])
			continue;

		int wpn, clip;
		char cls[32];

		GetClientAbsOrigin(b, bPos);
		float dist = GetVectorDistance(bPos, wPos);
		if (dist > 950.0) continue;

		int sTier = Witch_GetShotgunTier(b, wpn, clip, cls);
		if (witchNavSafe && sTier > 0 && ((sTier == 2 && clip >= 2) || (sTier == 1 && clip >= 1)) && FloatAbs(bPos[2] - wPos[2]) <= 96.0 && dist <= 900.0)
		{
			hasShotgunBot = true;
		}

		int snTier = Witch_GetSniperTier(b, wpn, clip, cls);
		int minSnClip = (snTier >= 3) ? 5 : ((snTier == 2) ? 3 : 4);
		float minSnDist = (snTier >= 3) ? 180.0 : 240.0;
		if (snTier > 0 && clip >= minSnClip && dist >= minSnDist && FloatAbs(bPos[2] - wPos[2]) <= 260.0)
		{
			GetClientEyePosition(b, bEye);
			if (Witch_FindHeadshotPoint(b, bEye, bestWitch, headProbe, false))
			{
				hasSniperBot = true;
			}
		}
	}

	if (!hasShotgunBot && !hasSniperBot)
	{
		PrintToChat(client, "\x04[女巫] \x01附近 900 距离内没有可用的霰弹枪或有爆头视线的狙击枪 AI。");
		return Plugin_Handled;
	}

	// Clear blacklist for manually commanded Witch so !crown always retries immediately
	int wRef = EntIndexToEntRef(bestWitch);
	for (int k = 0; k < 8; k++)
	{
		if (g_iWitchBLRef[k] == wRef)
		{
			g_iWitchBLRef[k]   = INVALID_ENT_REFERENCE;
			g_fWitchBLUntil[k] = 0.0;
		}
	}

	g_iWitchManualRef   = wRef;
	g_fWitchManualUntil = now + 10.0;
	if (hasSniperBot && !hasShotgunBot)
		PrintToChat(client, "\x04[女巫] \x01已指派狙击枪 AI 远距爆头秒杀女巫！");
	else
		PrintToChat(client, "\x04[女巫] \x01已指派 AI 秒杀附近未惊动的女巫！");
	return Plugin_Handled;
}
