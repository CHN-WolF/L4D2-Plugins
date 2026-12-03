// ====================================================================================================
// Module 1: Spit & Fire Hazard Avoidance (NavMesh Blocking + Fast BFS Escape)
// ====================================================================================================

ConVar g_hHazEnable;
ConVar g_hHazSpit;
ConVar g_hHazFire;
ConVar g_hHazEscape;
ConVar g_hHazSafeDist;
ConVar g_hHazCooldown;
ConVar g_hHazMaxTime;

bool  g_bHazEnable = true;
bool  g_bHazSpit   = true;
bool  g_bHazFire   = true;
bool  g_bHazEscape = true;
float g_fHazSafeDistSqr = 9216.0;
float g_fHazCooldown = 1.2;
float g_fHazMaxTime  = 1.8;

bool          g_bHazGamedataReady = false;
Handle        g_hHazMarkNavBlocked = null;
DynamicDetour g_hHazDetourInferno = null;
int           g_iHazOffsetDamagingTick = 112;

float  g_fHazNextEscape[MAXPLAYERS + 1];
float  g_fHazEscapeEnd[MAXPLAYERS + 1];
float  g_fHazEscapeTarget[MAXPLAYERS + 1][3];
Handle g_hHazEscapeTimer[MAXPLAYERS + 1];

void Hazard_Init()
{
	g_hHazEnable   = CreateConVar("l4d2_bot_ai_hazard_enable", "1", "[避痰避火] 0=关闭, 1=开启电脑绕开并逃离酸液与火焰", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hHazSpit     = CreateConVar("l4d2_bot_ai_hazard_spit", "1", "[避痰避火] 0=忽略酸液, 1=绕开并逃离Spitter酸液", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hHazFire     = CreateConVar("l4d2_bot_ai_hazard_fire", "1", "[避痰避火] 0=忽略火焰, 1=绕开并逃离火焰", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hHazEscape   = CreateConVar("l4d2_bot_ai_hazard_escape", "1", "[避痰避火] 0=仅寻路绕开, 1=踩中酸液/火掉血时强制快速撤离", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hHazSafeDist = CreateConVar("l4d2_bot_ai_hazard_safe_dist", "96.0", "[避痰避火] 电脑距危险网格小于该值时不标阻，防困死", FCVAR_NOTIFY, true, 0.0, true, 300.0);
	g_hHazCooldown = CreateConVar("l4d2_bot_ai_hazard_cooldown", "1.2", "[避痰避火] 同一电脑两次触发快速撤离的最小间隔(秒)", FCVAR_NOTIFY, true, 0.2, true, 10.0);
	g_hHazMaxTime  = CreateConVar("l4d2_bot_ai_hazard_max_time", "1.8", "[避痰避火] 快速撤离指令最长持续时间(秒)", FCVAR_NOTIFY, true, 0.5, true, 5.0);

	g_hHazEnable.AddChangeHook(Hazard_OnCvarChanged);
	g_hHazSpit.AddChangeHook(Hazard_OnCvarChanged);
	g_hHazFire.AddChangeHook(Hazard_OnCvarChanged);
	g_hHazEscape.AddChangeHook(Hazard_OnCvarChanged);
	g_hHazSafeDist.AddChangeHook(Hazard_OnCvarChanged);
	g_hHazCooldown.AddChangeHook(Hazard_OnCvarChanged);
	g_hHazMaxTime.AddChangeHook(Hazard_OnCvarChanged);

	// Soft-load gamedata & DHooks detour so missing gamedata never breaks other modules
	GameData gd = new GameData(SUITE_GAMEDATA);
	if (gd == null)
	{
		LogError("[BotAISuite] gamedata/%s.txt not found; NavMesh hazard blocking disabled (BFS escape still works).", SUITE_GAMEDATA);
		return;
	}

	int off = gd.GetOffset("CNavArea::m_damagingTickCount");
	if (off != -1)
	{
		g_iHazOffsetDamagingTick = off;
	}

	StartPrepSDKCall(SDKCall_Raw);
	if (PrepSDKCall_SetFromConf(gd, SDKConf_Signature, "CNavArea::MarkAsBlocked"))
	{
		PrepSDKCall_AddParameter(SDKType_PlainOldData, SDKPass_Plain);
		PrepSDKCall_AddParameter(SDKType_CBaseEntity, SDKPass_Pointer, VDECODE_FLAG_ALLOWNULL);
		PrepSDKCall_AddParameter(SDKType_Bool, SDKPass_Plain);
		g_hHazMarkNavBlocked = EndPrepSDKCall();
	}

	if (g_hHazMarkNavBlocked != null && GetFeatureStatus(FeatureType_Native, "DynamicDetour.DynamicDetour") == FeatureStatus_Available)
	{
		g_hHazDetourInferno = new DynamicDetour(Address_Null, CallConv_THISCALL, ReturnType_Bool, ThisPointer_CBaseEntity);
		if (g_hHazDetourInferno != null && g_hHazDetourInferno.SetFromConf(gd, SDKConf_Signature, "CInferno::IsTouching<CNavArea>"))
		{
			g_hHazDetourInferno.AddParam(HookParamType_Int);
			if (g_hHazDetourInferno.Enable(Hook_Post, Hazard_DTR_OnInfernoTouchNavArea))
			{
				g_bHazGamedataReady = true;
			}
			else
			{
				LogError("[BotAISuite] Failed to enable CInferno::IsTouching<CNavArea> detour.");
			}
		}
		else
		{
			LogError("[BotAISuite] Failed to setup CInferno::IsTouching<CNavArea> signature.");
		}
	}

	delete gd;
}

void Hazard_Shutdown()
{
	if (g_hHazDetourInferno != null)
	{
		g_hHazDetourInferno.Disable(Hook_Post, Hazard_DTR_OnInfernoTouchNavArea);
		delete g_hHazDetourInferno;
	}
	delete g_hHazMarkNavBlocked;
	g_bHazGamedataReady = false;
}

void Hazard_OnCvarChanged(ConVar convar, const char[] oldValue, const char[] newValue)
{
	Hazard_RefreshCvars();
	if (!g_bHazEnable || !g_bHazEscape)
	{
		Hazard_ResetAll(true);
	}
}

void Hazard_RefreshCvars()
{
	g_bHazEnable = g_hHazEnable.BoolValue;
	g_bHazSpit   = g_hHazSpit.BoolValue;
	g_bHazFire   = g_hHazFire.BoolValue;
	g_bHazEscape = g_hHazEscape.BoolValue;

	float d = g_hHazSafeDist.FloatValue;
	g_fHazSafeDistSqr = d * d;

	g_fHazCooldown = g_hHazCooldown.FloatValue;
	g_fHazMaxTime  = g_hHazMaxTime.FloatValue;
}

void Hazard_ResetAll(bool issueReset)
{
	for (int i = 1; i <= MaxClients; i++)
	{
		Hazard_ClearClient(i, issueReset);
	}
}

void Hazard_ClearClient(int client, bool issueReset)
{
	if (client <= 0 || client > MaxClients) return;

	delete g_hHazEscapeTimer[client];
	g_fHazNextEscape[client] = 0.0;
	g_fHazEscapeEnd[client]  = 0.0;

	if (g_bHazardEscaping[client])
	{
		g_bHazardEscaping[client] = false;
		if (issueReset && BotAI_IsAliveBot(client))
		{
			L4D2_CommandABot(client, 0, BOT_CMD_RESET);
		}
	}
}

bool Hazard_IsEntityAllowed(int entity)
{
	if (entity <= MaxClients || !IsValidEntity(entity)) return false;

	char classname[32];
	GetEntityClassname(entity, classname, sizeof(classname));
	if (g_bHazSpit && strcmp(classname, "insect_swarm") == 0) return true;
	if (g_bHazFire && strcmp(classname, "inferno") == 0) return true;
	return false;
}

bool Hazard_IsActiveBot(int client)
{
	return (BotAI_IsAliveBot(client) && !L4D_IsPlayerIncapacitated(client) && !L4D_IsPlayerPinned(client));
}

bool Hazard_IsNavAreaDamaging(Address navArea)
{
	if (navArea == Address_Null || !g_bHazGamedataReady) return false;
	int tickCount = LoadFromAddress(navArea + view_as<Address>(g_iHazOffsetDamagingTick), NumberType_Int32);
	return (GetGameTickCount() <= tickCount);
}

void Hazard_GetClosestPointOnNavArea(Address navArea, const float pos[3], float outPoint[3])
{
	float nw[3], se[3];
	L4D_NavArea_GetCorner(navArea, NORTH_WEST, nw);
	L4D_NavArea_GetCorner(navArea, SOUTH_EAST, se);

	float minX = (nw[0] < se[0]) ? nw[0] : se[0];
	float maxX = (nw[0] > se[0]) ? nw[0] : se[0];
	float minY = (nw[1] < se[1]) ? nw[1] : se[1];
	float maxY = (nw[1] > se[1]) ? nw[1] : se[1];

	outPoint[0] = (pos[0] < minX) ? minX : ((pos[0] > maxX) ? maxX : pos[0]);
	outPoint[1] = (pos[1] < minY) ? minY : ((pos[1] > maxY) ? maxY : pos[1]);
	outPoint[2] = L4D_NavArea_GetZ(navArea, outPoint);
}

MRESReturn Hazard_DTR_OnInfernoTouchNavArea(int iInferno, DHookReturn hReturn, DHookParam hParams)
{
	if (!g_bHazEnable || !g_bHazGamedataReady || !hReturn.Value) return MRES_Ignored;
	if (!Hazard_IsEntityAllowed(iInferno)) return MRES_Ignored;

	Address navArea = view_as<Address>(hParams.Get(1));
	if (navArea == Address_Null) return MRES_Ignored;

	float botPos[3], closestPos[3];
	for (int i = 1; i <= MaxClients; i++)
	{
		if (!Hazard_IsActiveBot(i)) continue;
		if (L4D_GetLastKnownArea(i) == navArea) return MRES_Ignored;

		if (g_fHazSafeDistSqr > 0.0)
		{
			GetClientAbsOrigin(i, botPos);
			Hazard_GetClosestPointOnNavArea(navArea, botPos, closestPos);
			if (GetVectorDistance(botPos, closestPos, true) <= g_fHazSafeDistSqr)
			{
				return MRES_Ignored;
			}
		}
	}

	SDKCall(g_hHazMarkNavBlocked, navArea, TEAM_SURVIVOR, iInferno, true);
	return MRES_Ignored;
}

void Hazard_OnTakeDamagePost(int victim, int inflictor, float damage)
{
	if (!g_bHazEnable || !g_bHazEscape || damage <= 0.0) return;
	if (!Hazard_IsActiveBot(victim)) return;
	if (!Hazard_IsEntityAllowed(inflictor)) return;

	float now = GetGameTime();
	if (now < g_fHazNextEscape[victim]) return;

	float escapePos[3];
	if (!Hazard_FindSafeEscapePos(victim, inflictor, escapePos))
	{
		g_fHazNextEscape[victim] = now + 0.5;
		return;
	}

	g_fHazNextEscape[victim]  = now + g_fHazCooldown;
	g_fHazEscapeEnd[victim]   = now + g_fHazMaxTime;
	g_fHazEscapeTarget[victim] = escapePos;
	g_bHazardEscaping[victim] = true;

	L4D2_CommandABot(victim, 0, BOT_CMD_MOVE, escapePos);

	delete g_hHazEscapeTimer[victim];
	g_hHazEscapeTimer[victim] = CreateTimer(0.2, Hazard_Timer_CheckDone, GetClientUserId(victim), TIMER_REPEAT | TIMER_FLAG_NO_MAPCHANGE);
}

Action Hazard_Timer_CheckDone(Handle timer, int userid)
{
	int client = GetClientOfUserId(userid);
	if (client <= 0 || !Hazard_IsActiveBot(client))
	{
		if (client > 0)
		{
			g_hHazEscapeTimer[client] = null;
			g_bHazardEscaping[client] = false;
		}
		return Plugin_Stop;
	}

	float botPos[3];
	GetClientAbsOrigin(client, botPos);
	Address curArea = L4D_GetLastKnownArea(client);

	float now = GetGameTime();
	float elapsed = now - (g_fHazEscapeEnd[client] - g_fHazMaxTime);
	bool arrived  = (GetVectorDistance(botPos, g_fHazEscapeTarget[client], true) <= 3136.0);
	bool timedOut = (now >= g_fHazEscapeEnd[client]);

	// Only trust Hazard_IsNavAreaDamaging() when gamedata is loaded; otherwise verify physical clearance from active fire/spit!
	bool safeNow = false;
	if (elapsed >= 0.45)
	{
		if (g_bHazGamedataReady)
		{
			safeNow = (curArea != Address_Null && !Hazard_IsNavAreaDamaging(curArea));
		}
		else if (elapsed >= 0.60)
		{
			safeNow = !SafeRevive_IsHazardNear(botPos, 19600.0); // > 140u from active fire/spit origin
		}
	}

	if (arrived || timedOut || safeNow)
	{
		g_hHazEscapeTimer[client] = null;
		g_bHazardEscaping[client] = false;
		L4D2_CommandABot(client, 0, BOT_CMD_RESET);
		return Plugin_Stop;
	}

	return Plugin_Continue;
}

bool Hazard_FindSafeEscapePos(int client, int inflictor, float outPos[3])
{
	float botPos[3], hazardPos[3];
	GetClientAbsOrigin(client, botPos);

	bool hasHazardPos = false;
	if (inflictor > MaxClients && IsValidEntity(inflictor) && HasEntProp(inflictor, Prop_Send, "m_vecOrigin"))
	{
		GetEntPropVector(inflictor, Prop_Send, "m_vecOrigin", hazardPos);
		hasHazardPos = true;
	}

	Address startArea = L4D_GetLastKnownArea(client);
	if (startArea == Address_Null)
	{
		startArea = L4D_GetNearestNavArea(botPos, 300.0, false, false, false, TEAM_SURVIVOR);
	}

	bool found = false;
	float bestScore = 999999.0;
	float bestPos[3];

	if (startArea != Address_Null)
	{
		ArrayList queueArea  = new ArrayList();
		ArrayList queueDepth = new ArrayList();
		ArrayList visited    = new ArrayList();
		ArrayList adjList    = new ArrayList();

		queueArea.Push(startArea);
		queueDepth.Push(0);
		visited.Push(startArea);

		int head = 0;
		const int MAX_VISITED = 56;
		const int MAX_DEPTH   = 4;

		while (head < queueArea.Length)
		{
			Address curArea = queueArea.Get(head);
			int depth = queueDepth.Get(head);
			head++;

			if (depth > 0 && !L4D_NavArea_IsBlocked(curArea, TEAM_SURVIVOR, false) && !Hazard_IsNavAreaDamaging(curArea))
			{
				float areaPos[3];
				L4D_GetNavAreaCenter(curArea, areaPos);

				if (FloatAbs(areaPos[2] - botPos[2]) <= 96.0)
				{
					float distBot = GetVectorDistance(botPos, areaPos);
					float distHazard = hasHazardPos ? GetVectorDistance(hazardPos, areaPos) : distBot;

					if (distBot >= 88.0 && distHazard >= 135.0 && !SafeRevive_IsHazardNear(areaPos, 16900.0))
					{
						float score = distBot - (distHazard * 0.45);
						if (score < bestScore)
						{
							bestScore = score;
							bestPos = areaPos;
							found = true;
						}
					}
				}
			}

			if (depth >= MAX_DEPTH || visited.Length >= MAX_VISITED) continue;

			// Allow BFS traversal THROUGH blocked/damaging areas so a bot surrounded by fire-blocked tiles can still find the safe perimeter!
			for (int dir = 0; dir < 4; dir++)
			{
				adjList.Clear();
				L4D_NavArea_GetAdjacentAreas(curArea, dir, adjList);

				int count = adjList.Length;
				for (int k = 0; k < count; k++)
				{
					Address nextArea = adjList.Get(k);
					if (nextArea == Address_Null || visited.FindValue(nextArea) != -1) continue;

					float nextCenter[3];
					L4D_GetNavAreaCenter(nextArea, nextCenter);
					if (FloatAbs(nextCenter[2] - botPos[2]) > 112.0) continue;

					visited.Push(nextArea);
					queueArea.Push(nextArea);
					queueDepth.Push(depth + 1);

					if (visited.Length >= MAX_VISITED) break;
				}

				if (visited.Length >= MAX_VISITED) break;
			}
		}

		delete queueArea;
		delete queueDepth;
		delete visited;
		delete adjList;
	}

	// Physical ray fallback if BFS failed (e.g. missing/blocked navmesh corner): pick best walkable spot away from hazard
	if (!found)
	{
		float baseYaw = hasHazardPos
			? RadToDeg(ArcTangent2(botPos[1] - hazardPos[1], botPos[0] - hazardPos[0]))
			: 0.0;
		static const float offsets[8] = { 0.0, 45.0, -45.0, 90.0, -90.0, 135.0, -135.0, 180.0 };
		for (int a = 0; a < 8; a++)
		{
			float rad = DegToRad(BotAI_NormalizeAngle(baseYaw + offsets[a]));
			float cand[3];
			cand[0] = botPos[0] + Cosine(rad) * 155.0;
			cand[1] = botPos[1] + Sine(rad) * 155.0;
			cand[2] = botPos[2];

			if (!BotAI_HasWalkableDirectPath(client, botPos, cand)) continue;
			if (SafeRevive_IsHazardNear(cand, 16900.0)) continue;

			bestPos = cand;
			found   = true;
			break;
		}
	}

	if (found)
	{
		outPos = bestPos;
		return true;
	}
	return false;
}
