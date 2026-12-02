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
float g_fRevTankSqr   = 422500.0;
float g_fRevWitchSqr  = 202500.0;
float g_fRevHazardSqr = 32400.0;
float g_fRevSISqr     = 102400.0;
float g_fRevCISqr     = 40000.0;
int   g_iRevCICount   = 6;

float g_fRevNextCheck[MAXPLAYERS + 1];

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

	g_bHasActionsExt = LibraryExists("actionslib");
	if (!g_bHasActionsExt)
	{
		LogMessage("[BotAISuite] Actions extension (actionslib) not found; Safe Revive submodule skipped safely.");
	}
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
		g_fRevNextCheck[i] = 0.0;
	}
}

void SafeRevive_ClearClient(int client)
{
	if (client > 0 && client <= MaxClients) g_fRevNextCheck[client] = 0.0;
}

public void OnActionCreated(BehaviorAction action, int actor, const char[] name)
{
	if (!g_bRevEnable || !g_bHasActionsExt || actor <= 0 || actor > MaxClients) return;
	if (strncmp(name, "Survivor", 8) != 0) return;

	if (strcmp(name[8], "ReviveFriend") == 0 || strcmp(name[8], "LiberateBesiegedFriend") == 0)
	{
		action.OnStartPost  = SafeRevive_OnActionStartPost;
		action.OnUpdatePost = SafeRevive_OnActionUpdatePost;
	}
}

Action SafeRevive_OnActionStartPost(BehaviorAction action, int actor, BehaviorAction priorAction, ActionResult result)
{
	if (!g_bRevEnable || !BotAI_IsAliveBot(actor)) return Plugin_Continue;

	int target = SafeRevive_GetActionTarget(action);
	if (SafeRevive_ShouldBlock(actor, target))
	{
		result.type = DONE;
		return Plugin_Changed;
	}
	return Plugin_Continue;
}

Action SafeRevive_OnActionUpdatePost(BehaviorAction action, int actor, float interval, ActionResult result)
{
	if (!g_bRevEnable || !BotAI_IsAliveBot(actor)) return Plugin_Continue;

	float now = GetGameTime();
	if (now < g_fRevNextCheck[actor]) return Plugin_Continue;
	g_fRevNextCheck[actor] = now + 0.25;

	int target = SafeRevive_GetActionTarget(action);
	if (SafeRevive_ShouldBlock(actor, target))
	{
		result.type = DONE;
		return Plugin_Changed;
	}
	return Plugin_Continue;
}

int SafeRevive_GetActionTarget(BehaviorAction action)
{
	int target = action.Get(0x34) & 0xFFF;
	if (target > 0 && target <= MaxClients && IsClientInGame(target) && GetClientTeam(target) == TEAM_SURVIVOR && IsPlayerAlive(target))
	{
		return target;
	}
	return 0;
}

bool SafeRevive_IsHazardNear(const float pos[3], float rangeSqr)
{
	float entPos[3];
	int ent = -1;
	while ((ent = FindEntityByClassname(ent, "insect_swarm")) != -1)
	{
		if (IsValidEntity(ent))
		{
			GetEntPropVector(ent, Prop_Send, "m_vecOrigin", entPos);
			if (GetVectorDistance(pos, entPos, true) <= rangeSqr) return true;
		}
	}

	ent = -1;
	while ((ent = FindEntityByClassname(ent, "inferno")) != -1)
	{
		if (IsValidEntity(ent))
		{
			GetEntPropVector(ent, Prop_Send, "m_vecOrigin", entPos);
			if (GetVectorDistance(pos, entPos, true) <= rangeSqr) return true;
		}
	}
	return false;
}

bool SafeRevive_ShouldBlock(int actor, int target)
{
	if (target > 0 && L4D_IsPlayerPinned(target)) return false;

	float actorPos[3], targetPos[3];
	GetClientAbsOrigin(actor, actorPos);

	bool hasTarget = (target > 0);
	if (hasTarget) GetClientAbsOrigin(target, targetPos);

	if (g_fRevTankSqr > 0.0 || g_fRevSISqr > 0.0)
	{
		float infPos[3];
		for (int i = 1; i <= MaxClients; i++)
		{
			if (!IsClientInGame(i) || GetClientTeam(i) != TEAM_INFECTED || !IsPlayerAlive(i)) continue;
			if (GetEntProp(i, Prop_Send, "m_isGhost") != 0) continue;

			int zClass = GetEntProp(i, Prop_Send, "m_zombieClass");
			float limitSqr = (zClass == ZOMBIE_TANK) ? g_fRevTankSqr : g_fRevSISqr;
			if (limitSqr <= 0.0) continue;

			GetClientAbsOrigin(i, infPos);
			if (GetVectorDistance(actorPos, infPos, true) <= limitSqr) return true;
			if (hasTarget && GetVectorDistance(targetPos, infPos, true) <= limitSqr) return true;
		}
	}

	if (g_fRevWitchSqr > 0.0)
	{
		int witch = -1;
		float witchPos[3];
		while ((witch = FindEntityByClassname(witch, "witch")) != -1)
		{
			if (!IsValidEntity(witch)) continue;
			if (GetEntPropFloat(witch, Prop_Send, "m_rage") < 0.99) continue;
			if (HasEntProp(witch, Prop_Data, "m_iHealth") && GetEntProp(witch, Prop_Data, "m_iHealth") <= 0) continue;

			GetEntPropVector(witch, Prop_Send, "m_vecOrigin", witchPos);
			if (GetVectorDistance(actorPos, witchPos, true) <= g_fRevWitchSqr) return true;
			if (hasTarget && GetVectorDistance(targetPos, witchPos, true) <= g_fRevWitchSqr) return true;
		}
	}

	if (g_fRevHazardSqr > 0.0)
	{
		if (SafeRevive_IsHazardNear(hasTarget ? targetPos : actorPos, g_fRevHazardSqr)) return true;
	}

	if (g_iRevCICount > 0)
	{
		int count = 0;
		int ci = -1;
		float ciPos[3];
		while ((ci = FindEntityByClassname(ci, "infected")) != -1)
		{
			if (!IsValidEntity(ci)) continue;
			if (GetEntProp(ci, Prop_Data, "m_lifeState") != 0 || GetEntProp(ci, Prop_Data, "m_iHealth") <= 0) continue;

			GetEntPropVector(ci, Prop_Send, "m_vecOrigin", ciPos);
			if (GetVectorDistance(actorPos, ciPos, true) <= g_fRevCISqr
				|| (hasTarget && GetVectorDistance(targetPos, ciPos, true) <= g_fRevCISqr))
			{
				count++;
				if (count >= g_iRevCICount) return true;
			}
		}
	}

	return false;
}
