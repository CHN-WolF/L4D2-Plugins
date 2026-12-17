// ====================================================================================================
// Module 11: Tactical Proactive Self-Heal (Temp-HP Medkit Packing + Mobile Anti-Limp Pills/Adrenaline)
//   - Detects triggered Finales, living Tanks, AND upcoming scheduled Tanks (within 20% map flow ahead!)
//     so yellow/red or temp-HP bots proactively pack medkits BEFORE the Tank spawns instead of limping.
//   - Uses Pain Pills / Adrenaline ON THE MOVE (zero stop!) before dropping into <40 HP limp speed
//     during Tank chases, hordes, catch-up sprints, or finale escapes.
//   - Channels First Aid Kits via native weapon-select + post-deploy IN_ATTACK (with automatic edge
//     re-press), floor/LOS-aware safety checks (ignores downstairs/walled-off zombies on rooftops!),
//     Tier-7 VIP teammate cover, and instant abort on incoming damage or closing threats.
// ====================================================================================================

ConVar g_hHealEnable;
ConVar g_hHealTempPermHP;
ConVar g_hHealSafePermHP;
ConVar g_hHealPillsHP;
ConVar g_hHealTankDist;
ConVar g_hHealBossBuffer;

bool  g_bHealEnable     = true;
int   g_iHealTempPermHP = 45;
int   g_iHealSafePermHP = 40;
int   g_iHealPillsHP    = 48;
float g_fHealTankDist   = 520.0;

float g_fHealStartTime[MAXPLAYERS + 1];
float g_fHealLastUseCmd[MAXPLAYERS + 1];
float g_fHealNextTry[MAXPLAYERS + 1];
float g_fHealNextRepress[MAXPLAYERS + 1];
bool  g_bHealSawAction[MAXPLAYERS + 1];
bool  g_bHealIsAdren[MAXPLAYERS + 1];

Handle g_hHealTimer = null;

void Heal_Init()
{
	g_hHealEnable     = CreateConVar("l4d2_bot_ai_heal_enable", "1", "[战术回血] 0=关闭, 1=救援关/Tank战及前方即将刷Tank时虚血/残血自动安全打包，并在即将掉速瘸腿前边跑边吃药/打肾上腺素", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hHealTempPermHP = CreateConVar("l4d2_bot_ai_heal_temp_perm_hp", "45", "[战术回血] 救援关、Tank存活或前方20%路程内将刷Tank时，实血(不含虚血)低于等于此值且总血<=82时安全打包防虚血衰减瘸腿", FCVAR_NOTIFY, true, 1.0, true, 80.0);
	g_hHealSafePermHP = CreateConVar("l4d2_bot_ai_heal_safe_perm_hp", "40", "[战术回血] 平时完全安全时，实血低于等于此值且总血<=68(虚血或残血<=40)时提前打包(0=仅救援/Tank触发)", FCVAR_NOTIFY, true, 0.0, true, 70.0);
	g_hHealPillsHP    = CreateConVar("l4d2_bot_ai_heal_pills_hp", "48", "[战术回血] Tank/尸潮/救援/追队时总血(含虚血)低于等于此值立刻边跑边吃止痛药或打肾上腺素(防<40瘸腿)", FCVAR_NOTIFY, true, 0.0, true, 80.0);
	g_hHealTankDist   = CreateConVar("l4d2_bot_ai_heal_tank_dist", "520.0", "[战术回血] 允许原地打包的Tank最小安全距离(更近时改吃药/针风筝不硬站打包)", FCVAR_NOTIFY, true, 200.0, true, 1200.0);

	g_hHealBossBuffer = FindConVar("versus_boss_buffer");

	g_hHealEnable.AddChangeHook(Heal_OnCvarChanged);
	g_hHealTempPermHP.AddChangeHook(Heal_OnCvarChanged);
	g_hHealSafePermHP.AddChangeHook(Heal_OnCvarChanged);
	g_hHealPillsHP.AddChangeHook(Heal_OnCvarChanged);
	g_hHealTankDist.AddChangeHook(Heal_OnCvarChanged);
}

void Heal_OnCvarChanged(ConVar convar, const char[] oldValue, const char[] newValue)
{
	Heal_RefreshCvars();
	if (!g_bHealEnable)
	{
		Heal_ResetAll(true);
	}
}

void Heal_RefreshCvars()
{
	g_bHealEnable     = g_hHealEnable.BoolValue;
	g_iHealTempPermHP = g_hHealTempPermHP.IntValue;
	g_iHealSafePermHP = g_hHealSafePermHP.IntValue;
	g_iHealPillsHP    = g_hHealPillsHP.IntValue;
	g_fHealTankDist   = g_hHealTankDist.FloatValue;
}

void Heal_StartTimer()
{
	delete g_hHealTimer;
	g_hHealTimer = CreateTimer(0.30, Heal_Timer_Tick, _, TIMER_REPEAT);
}

void Heal_StopTimer()
{
	delete g_hHealTimer;
}

void Heal_SwapBackToGun(int client)
{
	if (!BotAI_IsAliveBot(client) || L4D_IsPlayerIncapacitated(client)) return;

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
		if (GetEntityClassname(wpn, wCls, sizeof(wCls)) && wCls[0] != '\0')
		{
			FakeClientCommand(client, "use %s", wCls);
		}
	}
}

void Heal_ClearBot(int client, bool swapBack, float cooldown = 0.0)
{
	if (client <= 0 || client > MaxClients) return;

	bool wasChanneled = g_bBotHealChanneled[client];
	bool wasHealing   = g_bBotHealing[client];

	g_bBotHealing[client]       = false;
	g_bBotHealChanneled[client] = false;
	g_iBotHealWpnRef[client]    = INVALID_ENT_REFERENCE;
	g_fHealStartTime[client]    = 0.0;
	g_fHealLastUseCmd[client]   = 0.0;
	g_fHealNextRepress[client]  = 0.0;
	g_bHealSawAction[client]    = false;
	g_bHealIsAdren[client]      = false;

	if (cooldown > 0.0)
	{
		float until = GetGameTime() + cooldown;
		if (until > g_fHealNextTry[client]) g_fHealNextTry[client] = until;
	}

	if (wasChanneled && BotAI_IsAliveBot(client))
	{
		BotAI_SafeResetBotMove(client, MOD_HEAL);
	}
	if (swapBack && wasHealing && BotAI_IsAliveBot(client))
	{
		Heal_SwapBackToGun(client);
	}
}

void Heal_ResetAll(bool swapBack)
{
	for (int i = 1; i <= MaxClients; i++)
	{
		g_fHealNextTry[i] = 0.0;
		Heal_ClearBot(i, swapBack);
	}
}

void Heal_OnTakeDamagePost(int victim, float damage)
{
	if (damage <= 0.0 || victim <= 0 || victim > MaxClients) return;
	// Taking damage while channeling a stationary Medkit -> abort immediately to defend self!
	// (Mobile Pills/Adrenaline takes <0.8s and keeps moving, so let it finish unless incapped/pinned.)
	if (g_bBotHealChanneled[victim])
	{
		Heal_ClearBot(victim, true, 3.0);
	}
}

bool Heal_IsFinaleOngoing()
{
	if (g_bFinaleActive || L4D_IsFinaleEscapeInProgress()) return true;
	if (L4D_IsMissionFinalMap())
	{
		int stage = view_as<int>(L4D2_GetCurrentFinaleStage());
		if (stage != FINALE_NONE) return true;
	}
	return false;
}

// Detects when the Director has scheduled a Tank right ahead of the survivors (within 20% map flow, e.g. 47% -> 56%)!
bool Heal_IsTankUpcomingSoon()
{
	if (L4D_IsMissionFinalMap()) return false;
	if (g_iRoundTankSpawnedCount > 0) return false;
	if (L4D2_GetScriptValueInt("cm_ProhibitBosses", -1) > 0) return false;
	if (L4D2_GetScriptValueInt("DisallowThreatType", 9) == 8) return false;

	int roundNum = GameRules_GetProp("m_bInSecondHalfOfRound");
	if (!L4D2Direct_GetVSTankToSpawnThisRound(roundNum)) return false;

	float maxFlow = L4D2Direct_GetMapMaxFlowDistance();
	if (maxFlow <= 1.0) return false;

	float rawTankFlow = L4D2Direct_GetVSTankFlowPercent(roundNum);
	if (rawTankFlow <= 0.0) return false;

	float buf = (g_hHealBossBuffer != null) ? g_hHealBossBuffer.FloatValue : 2200.0;
	float triggerPct = rawTankFlow - (buf / maxFlow);
	if (triggerPct < 0.0) triggerPct = 0.0;

	float curFlow = L4D2_GetFurthestSurvivorFlow();
	if (curFlow < 0.0) return false;
	float curPct = curFlow / maxFlow;

	float gap = triggerPct - curPct;
	return (gap <= 0.20 && gap >= -0.08);
}

// Floor-aware & LOS-aware safety check so zombies trapped downstairs or behind rooftop walls never block healing!
bool Heal_IsSafeForMedkit(int bot, const float botPos[3], const float botEye[3], bool alreadyChanneling,
	const int tankEnts[8], const float tankPos[8][3], int tankCount,
	const int witchEnts[8], const float witchPos[8][3], int witchCount)
{
	float tankLimit  = alreadyChanneling ? 340.0 : g_fHealTankDist;
	float witchLimit = alreadyChanneling ? 320.0 : 450.0;
	float siVisLim   = alreadyChanneling ? 220.0 : 340.0;
	float siBlindLim = alreadyChanneling ? 120.0 : 180.0;
	float ciLimSqr   = alreadyChanneling ? 7744.0 : 22500.0; // 88^2 while channeling vs 150^2 to start
	float hazLimSqr  = alreadyChanneling ? 19600.0 : 25600.0; // 140^2 vs 160^2

	if (BotAI_IsHazardNear(botPos, hazLimSqr)) return false;

	float tEye[3];
	for (int t = 0; t < tankCount; t++)
	{
		float d = GetVectorDistance(botPos, tankPos[t]);
		if (d <= tankLimit)
		{
			if (FloatAbs(tankPos[t][2] - botPos[2]) <= 160.0) return false;
			tEye = tankPos[t]; tEye[2] += 56.0;
			if (BotAI_HasSightLOS(bot, botEye, tEye, tankEnts[t])) return false;
		}
	}

	float wEye[3];
	for (int w = 0; w < witchCount; w++)
	{
		if (GetVectorDistance(botPos, witchPos[w]) <= witchLimit)
		{
			if (FloatAbs(witchPos[w][2] - botPos[2]) <= 140.0) return false;
			wEye = witchPos[w]; wEye[2] += 40.0;
			if (BotAI_HasSightLOS(bot, botEye, wEye, witchEnts[w])) return false;
		}
	}

	float infPos[3], infEye[3];
	for (int i = 1; i <= MaxClients; i++)
	{
		if (!IsClientInGame(i) || GetClientTeam(i) != TEAM_INFECTED || !IsPlayerAlive(i)) continue;
		if (GetEntProp(i, Prop_Send, "m_isGhost") != 0 || L4D_IsPlayerIncapacitated(i)) continue;
		if (GetEntProp(i, Prop_Send, "m_zombieClass") == ZOMBIE_TANK) continue;

		GetClientAbsOrigin(i, infPos);
		float d = GetVectorDistance(botPos, infPos);
		if (d > siVisLim) continue;

		bool sameFloor = (FloatAbs(infPos[2] - botPos[2]) <= 110.0);
		if (sameFloor && d <= siBlindLim) return false;

		GetClientEyePosition(i, infEye);
		if (BotAI_HasSightLOS(bot, botEye, infEye, i)) return false;
	}

	// Fast-path skip when combat's cached nearest common is already far away
	float now = GetGameTime();
	if ((now - g_fBotNearestCommonTime[bot]) <= 0.25 && g_fBotNearestCommonDistSqr[bot] > ciLimSqr)
	{
		return true;
	}

	// Only count living commons on the same floor with LOS (never let downstairs/walled zombies block rooftop healing!)
	int ci = -1;
	float ciPos[3], ciChest[3];
	while ((ci = FindEntityByClassname(ci, "infected")) != -1)
	{
		if (!IsValidEntity(ci)) continue;
		if (GetEntProp(ci, Prop_Data, "m_lifeState") != 0 || GetEntProp(ci, Prop_Data, "m_iHealth") <= 0) continue;

		GetEntPropVector(ci, Prop_Send, "m_vecOrigin", ciPos);
		if (FloatAbs(ciPos[2] - botPos[2]) > 96.0) continue;
		if (GetVectorDistance(botPos, ciPos, true) > ciLimSqr) continue;

		ciChest = ciPos; ciChest[2] += 44.0;
		if (BotAI_HasSightLOS(bot, botEye, ciChest, ci)) return false;
	}

	return true;
}

bool Heal_IsBotEligibleBase(int bot)
{
	if (!BotAI_IsAliveBot(bot)) return false;
	if (L4D_IsPlayerIncapacitated(bot) || L4D_IsPlayerPinned(bot) || L4D_IsPlayerHangingFromLedge(bot)) return false;
	if (GetEntityMoveType(bot) == MOVETYPE_LADDER) return false;
	if (g_bHazardEscaping[bot] || g_bFormationRescuing[bot] || g_bTriggerActive[bot]
		|| g_bDoorClosingBot[bot] || g_bWitchCrowning[bot] || g_bHordeThrowing[bot]
		|| g_bReviveGoing[bot] || g_bLadderClearing[bot] || g_bBotJumping[bot])
	{
		return false;
	}
	if (GetEntPropEnt(bot, Prop_Send, "m_reviveTarget") > 0) return false;
	return true;
}

Action Heal_Timer_Tick(Handle timer)
{
	if (!g_bHealEnable) return Plugin_Continue;
	if (!L4D_HasAnySurvivorLeftSafeArea()) return Plugin_Continue;

	float now = GetGameTime();
	bool finaleOngoing    = Heal_IsFinaleOngoing();
	bool escapeActive     = L4D_IsFinaleEscapeInProgress();
	bool tankUpcomingSoon = Heal_IsTankUpcomingSoon();

	// Single-pass collection of Tanks, enraged Witches, pinned teammates & bot counts
	int tankEnts[8];
	float tankPos[8][3];
	int tankCount = 0;
	for (int i = 1; i <= MaxClients; i++)
	{
		if (IsClientInGame(i) && GetClientTeam(i) == TEAM_INFECTED && IsPlayerAlive(i)
			&& GetEntProp(i, Prop_Send, "m_isGhost") == 0
			&& !L4D_IsPlayerIncapacitated(i)
			&& GetEntProp(i, Prop_Send, "m_zombieClass") == ZOMBIE_TANK
			&& tankCount < 8)
		{
			tankEnts[tankCount] = i;
			GetClientAbsOrigin(i, tankPos[tankCount]);
			tankCount++;
		}
	}
	bool hasAliveTank = (tankCount > 0);
	bool prepForBoss  = (finaleOngoing || hasAliveTank || tankUpcomingSoon);

	int witchEnts[8];
	float witchPos[8][3];
	int witchCount = 0;
	int ent = -1;
	while ((ent = FindEntityByClassname(ent, "witch")) != -1 && witchCount < 8)
	{
		if (!IsValidEntity(ent)) continue;
		if (HasEntProp(ent, Prop_Data, "m_iHealth") && GetEntProp(ent, Prop_Data, "m_iHealth") <= 0) continue;
		if (GetEntPropFloat(ent, Prop_Send, "m_rage") < 0.99) continue;
		witchEnts[witchCount] = ent;
		GetEntPropVector(ent, Prop_Send, "m_vecOrigin", witchPos[witchCount]);
		witchCount++;
	}

	bool anyPinned = false;
	int standingBots = 0;
	int activeMedkitBots = 0;
	for (int s = 1; s <= MaxClients; s++)
	{
		if (!IsClientInGame(s) || GetClientTeam(s) != TEAM_SURVIVOR || !IsPlayerAlive(s)) continue;
		if (L4D_IsPlayerPinned(s)) anyPinned = true;
		if (IsFakeClient(s) && !L4D_IsPlayerIncapacitated(s) && !L4D_IsPlayerPinned(s) && !L4D_IsPlayerHangingFromLedge(s))
		{
			standingBots++;
			if (g_bBotHealChanneled[s]) activeMedkitBots++;
		}
	}
	// Allow up to 2 bots packing concurrently when calm/preparing for upcoming Tank with >=3 standing bots; keep 1 during active fight
	int maxConcurrentMedkits = (standingBots >= 4 || (standingBots >= 3 && !hasAliveTank && !g_bHordeActive)) ? 2 : 1;

	float botPos[3], botEye[3];

	// Pass 1: Validate / finish active healing tasks
	for (int bot = 1; bot <= MaxClients; bot++)
	{
		if (!g_bBotHealing[bot]) continue;

		if (!Heal_IsBotEligibleBase(bot))
		{
			Heal_ClearBot(bot, true, 2.0);
			continue;
		}

		int itemEnt = EntRefToEntIndex(g_iBotHealWpnRef[bot]);
		bool itemGone = (itemEnt == INVALID_ENT_REFERENCE || !IsValidEntity(itemEnt)
			|| !HasEntProp(itemEnt, Prop_Send, "m_hOwnerEntity")
			|| GetEntPropEnt(itemEnt, Prop_Send, "m_hOwnerEntity") != bot);

		float elapsed = now - g_fHealStartTime[bot];

		if (g_bBotHealChanneled[bot])
		{
			int useAct = GetEntProp(bot, Prop_Send, "m_iCurrentUseAction");
			if (useAct == view_as<int>(L4D2UseAction_Healing))
			{
				g_bHealSawAction[bot] = true;
			}

			if (itemGone || (g_bHealSawAction[bot] && useAct == 0))
			{
				Heal_ClearBot(bot, true, 2.0);
				if (activeMedkitBots > 0) activeMedkitBots--;
				continue;
			}

			if (elapsed >= 7.5 || (!g_bHealSawAction[bot] && elapsed >= 2.6) || anyPinned || escapeActive)
			{
				Heal_ClearBot(bot, true, (!g_bHealSawAction[bot] && elapsed >= 2.6) ? 4.5 : 3.0);
				if (activeMedkitBots > 0) activeMedkitBots--;
				continue;
			}

			GetClientAbsOrigin(bot, botPos);
			GetClientEyePosition(bot, botEye);
			if (!Heal_IsSafeForMedkit(bot, botPos, botEye, true, tankEnts, tankPos, tankCount, witchEnts, witchPos, witchCount))
			{
				Heal_ClearBot(bot, true, 2.5);
				if (activeMedkitBots > 0) activeMedkitBots--;
				continue;
			}
		}
		else
		{
			// Mobile Pills / Adrenaline use
			if (itemGone)
			{
				Heal_ClearBot(bot, true, 1.5);
				continue;
			}
			if (elapsed >= 2.4)
			{
				Heal_ClearBot(bot, true, 3.0);
				continue;
			}
		}
	}

	// Pass 2: Evaluate idle bots needing proactive Medkit or fast anti-limp Pills/Adrenaline
	for (int bot = 1; bot <= MaxClients; bot++)
	{
		if (g_bBotHealing[bot] || now < g_fHealNextTry[bot]) continue;
		if (!Heal_IsBotEligibleBase(bot)) continue;
		if (GetEntProp(bot, Prop_Send, "m_iCurrentUseAction") != 0) continue;

		GetClientAbsOrigin(bot, botPos);
		GetClientEyePosition(bot, botEye);

		int permHp = GetClientHealth(bot);
		int tempHp = L4D_GetPlayerTempHealth(bot);
		int effHp  = permHp + tempHp;
		bool isBW  = L4D_IsPlayerOnThirdStrike(bot);

		float nearestTankDist = 999999.0;
		for (int t = 0; t < tankCount; t++)
		{
			float d = GetVectorDistance(botPos, tankPos[t]);
			if (d < nearestTankDist) nearestTankDist = d;
		}

		// ---- Option A: Mobile Pills / Adrenaline (NEVER stops movement — fixes Tank/Finale limp slowdown!) ----
		int slot4 = GetPlayerWeaponSlot(bot, 4);
		if (slot4 > MaxClients && IsValidEntity(slot4) && effHp <= 92)
		{
			char s4Cls[40];
			GetEntityClassname(slot4, s4Cls, sizeof(s4Cls));
			bool isAdren = (strcmp(s4Cls, "weapon_adrenaline") == 0);
			bool isPills = (strcmp(s4Cls, "weapon_pain_pills") == 0);

			if (isAdren || isPills)
			{
				bool alreadyLimping = (effHp <= 40);
				bool pressureNow    = (finaleOngoing || hasAliveTank || g_bHordeActive || g_bBotCatchingUp[bot]);
				bool tankClosing    = (hasAliveTank && nearestTankDist <= 680.0);

				bool wantSlot4 = false;
				if (alreadyLimping)
				{
					wantSlot4 = true;
				}
				else if (g_iHealPillsHP > 0 && pressureNow && effHp <= g_iHealPillsHP)
				{
					wantSlot4 = true;
				}
				else if (g_iHealPillsHP > 0 && tankClosing && effHp <= (g_iHealPillsHP + 6))
				{
					wantSlot4 = true;
				}
				else if (escapeActive && isAdren && (effHp <= 65 || nearestTankDist <= 750.0))
				{
					wantSlot4 = true;
				}

				// If bot ALSO has a Medkit and is completely safe to pack right now (not escaping or under immediate Tank chase),
				// let Option B pack the Medkit first instead of wasting Pills!
				if (wantSlot4 && !escapeActive && !tankClosing && !g_bCombatKitingTank[bot] && !g_bBotCatchingUp[bot])
				{
					int slot3Chk = GetPlayerWeaponSlot(bot, 3);
					if (slot3Chk > MaxClients && IsValidEntity(slot3Chk))
					{
						char s3Tmp[40];
						GetEntityClassname(slot3Chk, s3Tmp, sizeof(s3Tmp));
						if (strcmp(s3Tmp, "weapon_first_aid_kit") == 0 && (isBW || permHp <= g_iHealTempPermHP) && effHp <= 82
							&& activeMedkitBots < maxConcurrentMedkits && !anyPinned
							&& Heal_IsSafeForMedkit(bot, botPos, botEye, false, tankEnts, tankPos, tankCount, witchEnts, witchPos, witchCount))
						{
							wantSlot4 = false;
						}
					}
				}

				// Don't pop pills while a common is literally slapping face (<75u), unless already limping near Tank
				bool pointBlankCi = ((now - g_fBotNearestCommonTime[bot]) <= 0.25 && g_fBotNearestCommonDistSqr[bot] <= 5625.0);
				if (wantSlot4 && (!pointBlankCi || (alreadyLimping && tankClosing)))
				{
					g_bBotHealing[bot]       = true;
					g_bBotHealChanneled[bot] = false;
					g_iBotHealWpnRef[bot]    = EntIndexToEntRef(slot4);
					g_fHealStartTime[bot]    = now;
					g_fHealLastUseCmd[bot]   = now;
					g_fHealNextRepress[bot]  = 0.0;
					g_bHealSawAction[bot]    = false;
					g_bHealIsAdren[bot]      = isAdren;
					FakeClientCommand(bot, "use %s", s4Cls);
					continue;
				}
			}
		}

		// ---- Option B: Proactive Medkit Packing (Finale / Tank Alive / Tank Upcoming Ahead / Low HP!) ----
		if (escapeActive || anyPinned || activeMedkitBots >= maxConcurrentMedkits) continue;
		if (g_bCombatKitingTank[bot] || g_bCombatChargingDodge[bot]) continue;

		int slot3 = GetPlayerWeaponSlot(bot, 3);
		if (slot3 <= MaxClients || !IsValidEntity(slot3)) continue;

		char s3Cls[40];
		GetEntityClassname(slot3, s3Cls, sizeof(s3Cls));
		if (strcmp(s3Cls, "weapon_first_aid_kit") != 0) continue;

		bool urgentPack = isBW
			|| (prepForBoss && permHp <= g_iHealTempPermHP && effHp <= 82)
			|| (effHp <= 40); // Already yellow/red limping (<40 HP) -> always pack whenever safe!
		bool calmPack = (!prepForBoss && !g_bHordeActive
			&& g_iHealSafePermHP > 0 && permHp <= g_iHealSafePermHP && effHp <= 68
			&& (tempHp >= 8 || effHp <= 42));

		if (!urgentPack && !calmPack) continue;

		// Don't stop 5s in the middle of catching up to a sprinting human unless black-and-white or already limping
		if (g_bBotCatchingUp[bot] && !isBW && effHp > 40) continue;

		if (!Heal_IsSafeForMedkit(bot, botPos, botEye, false, tankEnts, tankPos, tankCount, witchEnts, witchPos, witchCount)) continue;

		g_bBotHealing[bot]       = true;
		g_bBotHealChanneled[bot] = true;
		g_iBotHealWpnRef[bot]    = EntIndexToEntRef(slot3);
		g_fHealStartTime[bot]    = now;
		g_fHealLastUseCmd[bot]   = now;
		g_fHealNextRepress[bot]  = 0.0;
		g_bHealSawAction[bot]    = false;
		g_bHealIsAdren[bot]      = false;
		activeMedkitBots++;

		// Immediately reset bot movement so lower-priority Formation/Scavenge/Horde BOT_CMD_MOVE stops cleanly!
		L4D2_CommandABot(bot, 0, BOT_CMD_RESET);
		FakeClientCommand(bot, "use weapon_first_aid_kit");
	}

	return Plugin_Continue;
}

// Priority 1.4 in OnPlayerRunCmd:
//   - Stationary Medkit: sets outExclusive = true (freezes movement, selects medkit, waits deploy, holds IN_ATTACK cleanly).
//   - Mobile Pills/Adrenaline: sets outExclusive = false and returns true (injects IN_ATTACK while letting movement keep running!).
bool Heal_OnPlayerRunCmd(int client, int &buttons, float vel[3], float angles[3], int &weapon, bool &outExclusive)
{
	#pragma unused angles
	outExclusive = false;
	if (!g_bBotHealing[client]) return false;

	if (!Heal_IsBotEligibleBase(client))
	{
		Heal_ClearBot(client, true, 2.0);
		return false;
	}

	int itemEnt = EntRefToEntIndex(g_iBotHealWpnRef[client]);
	if (itemEnt == INVALID_ENT_REFERENCE || !IsValidEntity(itemEnt)
		|| !HasEntProp(itemEnt, Prop_Send, "m_hOwnerEntity")
		|| GetEntPropEnt(itemEnt, Prop_Send, "m_hOwnerEntity") != client)
	{
		Heal_ClearBot(client, true, 1.5);
		return false;
	}

	float now = GetGameTime();
	int activeWpn = GetEntPropEnt(client, Prop_Send, "m_hActiveWeapon");
	if (activeWpn != itemEnt)
	{
		// Use BOTH native UserCmd weapon select and throttled FakeClientCommand for instant reliable switch!
		weapon = itemEnt;
		if ((now - g_fHealLastUseCmd[client]) >= 0.18)
		{
			g_fHealLastUseCmd[client] = now;
			if (g_bBotHealChanneled[client])      FakeClientCommand(client, "use weapon_first_aid_kit");
			else if (g_bHealIsAdren[client])      FakeClientCommand(client, "use weapon_adrenaline");
			else                                  FakeClientCommand(client, "use weapon_pain_pills");
		}
		if (g_bBotHealChanneled[client])
		{
			vel[0] = 0.0;
			vel[1] = 0.0;
			buttons &= ~(IN_ATTACK | IN_ATTACK2 | IN_JUMP | IN_USE | IN_RELOAD | IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT);
			outExclusive = true;
			return true;
		}
		return true;
	}

	// Lock out native AI weapon switches on this tick while holding our healing item!
	weapon = 0;

	float nextPrim = HasEntProp(itemEnt, Prop_Send, "m_flNextPrimaryAttack") ? GetEntPropFloat(itemEnt, Prop_Send, "m_flNextPrimaryAttack") : 0.0;
	float nextCli  = HasEntProp(client, Prop_Send, "m_flNextAttack") ? GetEntPropFloat(client, Prop_Send, "m_flNextAttack") : 0.0;
	float readyAt  = (nextPrim > nextCli) ? nextPrim : nextCli;

	if (g_bBotHealChanneled[client])
	{
		vel[0] = 0.0;
		vel[1] = 0.0;
		buttons &= ~(IN_ATTACK2 | IN_JUMP | IN_USE | IN_RELOAD | IN_DUCK | IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT);

		int useAct = GetEntProp(client, Prop_Send, "m_iCurrentUseAction");
		if (useAct == view_as<int>(L4D2UseAction_Healing))
		{
			// Actively channeling -> hold IN_ATTACK uninterrupted!
			g_bHealSawAction[client]   = true;
			g_fHealNextRepress[client] = 0.0;
			buttons |= IN_ATTACK;
		}
		else if (now < readyAt)
		{
			// Still in deploy animation -> release IN_ATTACK so first post-deploy tick fires a clean 0->1 press edge!
			buttons &= ~IN_ATTACK;
			g_fHealNextRepress[client] = readyAt + 0.35;
		}
		else if (g_fHealNextRepress[client] > 0.0 && now >= g_fHealNextRepress[client])
		{
			// Single-tick release pulse to cleanly re-trigger StartHealing if a bump delayed the first press
			buttons &= ~IN_ATTACK;
			g_fHealNextRepress[client] = now + 0.35;
		}
		else
		{
			if (g_fHealNextRepress[client] <= 0.0) g_fHealNextRepress[client] = now + 0.35;
			buttons |= IN_ATTACK;
		}

		outExclusive = true;
		return true;
	}

	// Mobile Pills / Adrenaline: wait deploy then fire clean IN_ATTACK while keeping full movement & Tank kiting alive!
	buttons &= ~(IN_ATTACK2 | IN_RELOAD);
	if (now < readyAt)
	{
		buttons &= ~IN_ATTACK;
		g_fHealNextRepress[client] = readyAt + 0.30;
	}
	else if (g_fHealNextRepress[client] > 0.0 && now >= g_fHealNextRepress[client])
	{
		buttons &= ~IN_ATTACK;
		g_fHealNextRepress[client] = now + 0.30;
	}
	else
	{
		if (g_fHealNextRepress[client] <= 0.0) g_fHealNextRepress[client] = now + 0.30;
		buttons |= IN_ATTACK;
	}
	return true;
}
