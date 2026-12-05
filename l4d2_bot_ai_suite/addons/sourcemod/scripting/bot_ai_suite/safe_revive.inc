// ====================================================================================================
// Module 3: Safe Revive (Abort Suicidal Revives via Optional Actions Extension)
// ====================================================================================================

ConVar g_hRevEnable;
ConVar g_hRevTankRange;
ConVar g_hRevWitchRange;
ConVar g_hRevHazardRange;
ConVar g_hRevSIRange;
ConVar g_hRevCIRange;
ConVar g_hRevCICount;

bool  g_bRevEnable = true;
bool  g_bHasActionsExt = false;
bool  g_bHasActionHandleNative = false;
bool  g_bRevOffsetReady = false;
int   g_iRevFriendOffset = 52;
float g_fRevTankSqr   = 422500.0;
float g_fRevWitchSqr  = 202500.0;
float g_fRevHazardSqr = 32400.0;
float g_fRevSISqr     = 102400.0;
float g_fRevCISqr     = 40000.0;
int   g_iRevCICount   = 6;

float g_fRevNextCheck[MAXPLAYERS + 1];
bool  g_bRevLastBlocked[MAXPLAYERS + 1];

void SafeRevive_Init()
{
	g_hRevEnable      = CreateConVar("l4d2_bot_ai_safe_revive_enable", "1", "[高危停拉人] 0=关闭, 1=开启防止电脑在Tank/火/痰/尸潮里硬拉人", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hRevTankRange   = CreateConVar("l4d2_bot_ai_safe_revive_tank_range", "650.0", "[高危停拉人] Tank距电脑或倒地队友小于该值时暂不拉人(0=忽略)", FCVAR_NOTIFY, true, 0.0, true, 3000.0);
	g_hRevWitchRange  = CreateConVar("l4d2_bot_ai_safe_revive_witch_range", "450.0", "[高危停拉人] 狂暴Witch距电脑或倒地队友小于该值时暂不拉人(0=忽略)", FCVAR_NOTIFY, true, 0.0, true, 3000.0);
	g_hRevHazardRange = CreateConVar("l4d2_bot_ai_safe_revive_hazard_range", "180.0", "[高危停拉人] 酸液/火焰距倒地队友小于该值时暂不拉人(0=忽略)", FCVAR_NOTIFY, true, 0.0, true, 1000.0);
	g_hRevSIRange     = CreateConVar("l4d2_bot_ai_safe_revive_si_range", "320.0", "[高危停拉人] 存活特感小于该距离时先清特再拉人(0=忽略)", FCVAR_NOTIFY, true, 0.0, true, 2000.0);
	g_hRevCIRange     = CreateConVar("l4d2_bot_ai_safe_revive_ci_range", "200.0", "[高危停拉人] 检测周围小僵尸密集程度的半径", FCVAR_NOTIFY, true, 50.0, true, 800.0);
	g_hRevCICount     = CreateConVar("l4d2_bot_ai_safe_revive_ci_count", "6", "[高危停拉人] 半径内小僵尸数量达到该值时先清怪再拉人(0=忽略)", FCVAR_NOTIFY, true, 0.0, true, 50.0);

	g_hRevEnable.AddChangeHook(SafeRevive_OnCvarChanged);
	g_hRevTankRange.AddChangeHook(SafeRevive_OnCvarChanged);
	g_hRevWitchRange.AddChangeHook(SafeRevive_OnCvarChanged);
	g_hRevHazardRange.AddChangeHook(SafeRevive_OnCvarChanged);
	g_hRevSIRange.AddChangeHook(SafeRevive_OnCvarChanged);
	g_hRevCIRange.AddChangeHook(SafeRevive_OnCvarChanged);
	g_hRevCICount.AddChangeHook(SafeRevive_OnCvarChanged);

	GameData gd = new GameData(SUITE_GAMEDATA);
	if (gd != null)
	{
		int off = gd.GetOffset("SurvivorReviveFriend::m_friend");
		if (off > 0)
		{
			g_iRevFriendOffset = off;
			g_bRevOffsetReady  = true;
		}
		else
		{
			LogError("[BotAISuite] Gamedata offset SurvivorReviveFriend::m_friend missing; falling back to m_reviveTarget.");
		}
		delete gd;
	}
	else
	{
		LogError("[BotAISuite] Unable to open gamedata/%s.txt for Safe Revive; falling back to m_reviveTarget.", SUITE_GAMEDATA);
	}

	SafeRevive_OnLibrariesChanged();
	if (!g_bHasActionsExt)
	{
		LogMessage("[BotAISuite] Actions extension (actionslib) not loaded yet; Safe Revive hooks will activate automatically if loaded.");
	}
}

void SafeRevive_OnLibrariesChanged()
{
	g_bHasActionsExt = LibraryExists("actionslib");
	g_bHasActionHandleNative = (g_bHasActionsExt && GetFeatureStatus(FeatureType_Native, "BehaviorAction.GetHandleEntity") == FeatureStatus_Available);
}

void SafeRevive_OnCvarChanged(ConVar convar, const char[] oldValue, const char[] newValue)
{
	SafeRevive_RefreshCvars();
}

void SafeRevive_RefreshCvars()
{
	g_bRevEnable = g_hRevEnable.BoolValue;

	float v;
	v = g_hRevTankRange.FloatValue;   g_fRevTankSqr   = (v > 0.0) ? (v * v) : 0.0;
	v = g_hRevWitchRange.FloatValue;  g_fRevWitchSqr  = (v > 0.0) ? (v * v) : 0.0;
	v = g_hRevHazardRange.FloatValue; g_fRevHazardSqr = (v > 0.0) ? (v * v) : 0.0;
	v = g_hRevSIRange.FloatValue;     g_fRevSISqr     = (v > 0.0) ? (v * v) : 0.0;
	v = g_hRevCIRange.FloatValue;     g_fRevCISqr     = v * v;
	g_iRevCICount = g_hRevCICount.IntValue;
}

void SafeRevive_ResetAll()
{
	for (int i = 1; i <= MaxClients; i++)
	{
		g_fRevNextCheck[i]   = 0.0;
		g_bRevLastBlocked[i] = false;
	}
}

void SafeRevive_ClearClient(int client)
{
	if (client > 0 && client <= MaxClients)
	{
		g_fRevNextCheck[client]   = 0.0;
		g_bRevLastBlocked[client] = false;
	}
}

public void OnActionCreated(BehaviorAction action, int actor, const char[] name)
{
	if (!g_bHasActionsExt || !BotAI_IsAliveBot(actor)) return;

	// Only guard incap/ledge revives; NEVER block liberating pinned teammates (SurvivorLiberateBesiegedFriend)!
	if (strcmp(name, "SurvivorReviveFriend") == 0)
	{
		action.OnStartPost  = SafeRevive_OnActionStartPost;
		action.OnUpdatePost = SafeRevive_OnActionUpdatePost;
	}
}

Action SafeRevive_EvalActionCached(BehaviorAction action, int actor, ActionResult result)
{
	if (!g_bRevEnable || !BotAI_IsAliveBot(actor)) return Plugin_Continue;
	if (result.type != CONTINUE) return Plugin_Continue; // Never overwrite CHANGE_TO / SUSPEND_FOR and leak sub-actions!

	float now = GetGameTime();
	bool blocked = g_bRevLastBlocked[actor];
	if (now >= g_fRevNextCheck[actor])
	{
		g_fRevNextCheck[actor]   = now + 0.25;
		int target               = SafeRevive_GetActionTarget(action, actor);
		blocked                  = SafeRevive_ShouldBlock(actor, target);
		g_bRevLastBlocked[actor] = blocked;
	}

	if (blocked)
	{
		result.type = DONE;
		return Plugin_Changed;
	}
	return Plugin_Continue;
}

Action SafeRevive_OnActionStartPost(BehaviorAction action, int actor, BehaviorAction priorAction, ActionResult result)
{
	return SafeRevive_EvalActionCached(action, actor, result);
}

Action SafeRevive_OnActionUpdatePost(BehaviorAction action, int actor, float interval, ActionResult result)
{
	return SafeRevive_EvalActionCached(action, actor, result);
}

int SafeRevive_GetActionTarget(BehaviorAction action, int actor)
{
	int target = 0;
	if (g_bRevOffsetReady && g_bHasActionHandleNative)
	{
		target = action.GetHandleEntity(g_iRevFriendOffset);
	}
	if (target <= 0 && actor > 0 && actor <= MaxClients && IsClientInGame(actor))
	{
		target = GetEntPropEnt(actor, Prop_Send, "m_reviveTarget");
	}
	if (target > 0 && target <= MaxClients && IsClientInGame(target) && GetClientTeam(target) == TEAM_SURVIVOR && IsPlayerAlive(target))
	{
		return target;
	}
	return 0;
}

bool SafeRevive_ShouldBlock(int actor, int target)
{
	if (!g_bRevEnable || !BotAI_IsAliveBot(actor)) return false;

	bool hasTarget = (target > 0 && target <= MaxClients && IsClientInGame(target) && GetClientTeam(target) == TEAM_SURVIVOR && IsPlayerAlive(target));
	if (hasTarget && L4D_IsPlayerPinned(target)) return false;
	if (g_bHazardEscaping[actor]) return true;

	float actorPos[3], actorEye[3], targetPos[3];
	GetClientAbsOrigin(actor, actorPos);
	GetClientEyePosition(actor, actorEye);

	bool isLedge = false;
	if (hasTarget)
	{
		GetClientAbsOrigin(target, targetPos);
		isLedge = L4D_IsPlayerHangingFromLedge(target);
	}

	if (g_fRevTankSqr > 0.0 || g_fRevSISqr > 0.0)
	{
		float infPos[3], infEye[3];
		for (int i = 1; i <= MaxClients; i++)
		{
			if (!IsClientInGame(i) || GetClientTeam(i) != TEAM_INFECTED || !IsPlayerAlive(i)) continue;
			if (GetEntProp(i, Prop_Send, "m_isGhost") != 0 || L4D_IsPlayerIncapacitated(i)) continue;

			int zClass = GetEntProp(i, Prop_Send, "m_zombieClass");
			bool isTank = (zClass == ZOMBIE_TANK);
			float limitSqr = isTank ? g_fRevTankSqr : g_fRevSISqr;
			if (limitSqr <= 0.0) continue;

			// Ledge pull-up prevents instant fall death -> tighten non-Tank SI abort radius!
			if (isLedge)
			{
				if (isTank && limitSqr > 202500.0) limitSqr = 202500.0; // 450^2
				else if (!isTank && limitSqr > 48400.0) limitSqr = 48400.0; // 220^2
			}

			GetClientAbsOrigin(i, infPos);
			float dActor  = GetVectorDistance(actorPos, infPos, true);
			float dTarget = hasTarget ? GetVectorDistance(targetPos, infPos, true) : 999999999.0;
			if (dActor > limitSqr && dTarget > limitSqr) continue;

			// Filter out SI/Tank on completely different floors (e.g., ground street below a rooftop ledge!) unless visibly in LOS
			float dzActor  = FloatAbs(infPos[2] - actorPos[2]);
			float dzTarget = hasTarget ? FloatAbs(infPos[2] - targetPos[2]) : dzActor;
			bool sameFloor = (dzActor <= (isTank ? 160.0 : 120.0) || dzTarget <= (isTank ? 160.0 : 120.0));

			GetClientEyePosition(i, infEye);
			bool visible = BotAI_HasSightLOS(actor, actorEye, infEye, i);

			if (isTank)
			{
				if (sameFloor || visible) return true;
			}
			else
			{
				// Never abandon a ledge/revive over an unseen Spitter/Smoker hidden behind a wall or downstairs!
				if (visible || (sameFloor && (dActor <= 19600.0 || dTarget <= 19600.0))) return true;
			}
		}
	}

	if (g_fRevWitchSqr > 0.0)
	{
		int witch = -1;
		float witchPos[3];
		while ((witch = FindEntityByClassname(witch, "witch")) != -1)
		{
			if (!IsValidEntity(witch)) continue;
			if (HasEntProp(witch, Prop_Data, "m_lifeState") && GetEntProp(witch, Prop_Data, "m_lifeState") != 0) continue;
			if (HasEntProp(witch, Prop_Data, "m_iHealth") && GetEntProp(witch, Prop_Data, "m_iHealth") <= 0) continue;
			if (GetEntPropFloat(witch, Prop_Send, "m_rage") < 0.99) continue;

			GetEntPropVector(witch, Prop_Send, "m_vecOrigin", witchPos);
			if (FloatAbs(witchPos[2] - actorPos[2]) > 160.0 && (!hasTarget || FloatAbs(witchPos[2] - targetPos[2]) > 160.0)) continue;
			if (GetVectorDistance(actorPos, witchPos, true) <= g_fRevWitchSqr) return true;
			if (hasTarget && GetVectorDistance(targetPos, witchPos, true) <= g_fRevWitchSqr) return true;
		}
	}

	if (g_fRevHazardSqr > 0.0)
	{
		if (BotAI_AreEitherHazardNear(actorPos, hasTarget, targetPos, g_fRevHazardSqr)) return true;
	}

	if (g_iRevCICount > 0)
	{
		float ciLimSqr = (isLedge && g_fRevCISqr > 25600.0) ? 25600.0 : g_fRevCISqr; // 160^2 on ledge pull
		int count = 0;
		int ci = -1;
		float ciPos[3];
		while ((ci = FindEntityByClassname(ci, "infected")) != -1)
		{
			if (!IsValidEntity(ci)) continue;
			if (GetEntProp(ci, Prop_Data, "m_lifeState") != 0 || GetEntProp(ci, Prop_Data, "m_iHealth") <= 0) continue;

			GetEntPropVector(ci, Prop_Send, "m_vecOrigin", ciPos);
			bool nearActor  = (FloatAbs(ciPos[2] - actorPos[2]) <= 96.0 && GetVectorDistance(actorPos, ciPos, true) <= ciLimSqr);
			bool nearTarget = (hasTarget && FloatAbs(ciPos[2] - targetPos[2]) <= 96.0 && GetVectorDistance(targetPos, ciPos, true) <= ciLimSqr);
			if (nearActor || nearTarget)
			{
				count++;
				if (count >= g_iRevCICount) return true;
			}
		}
	}

	return false;
}
