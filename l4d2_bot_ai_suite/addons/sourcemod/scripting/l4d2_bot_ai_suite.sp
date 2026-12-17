#pragma semicolon 1
#pragma newdecls required

#include <sourcemod>
#include <sdktools>
#include <sdkhooks>
#include <left4dhooks>

#undef REQUIRE_EXTENSIONS
#include <dhooks>
#include <actions>
#define REQUIRE_EXTENSIONS

#include "bot_ai_suite/common.inc"
#include "bot_ai_suite/hazard.inc"
#include "bot_ai_suite/saferoom.inc"
#include "bot_ai_suite/safe_revive.inc"
#include "bot_ai_suite/tactical_heal.inc"
#include "bot_ai_suite/scavenge.inc"
#include "bot_ai_suite/autotrigger.inc"
#include "bot_ai_suite/witch.inc"
#include "bot_ai_suite/jump_assist.inc"
#include "bot_ai_suite/squad_assist.inc"
#include "bot_ai_suite/combat.inc"
#include "bot_ai_suite/horde_tactics.inc"

ConVar g_hSuiteRadioFix;
ConVar g_hSuiteAvoidFireline;
bool   g_bSuiteRadioFix = true;
float  g_fSuiteRadioCD[MAXPLAYERS + 1];

public Plugin myinfo =
{
	name        = "[L4D2] Survivor Bot AI Suite (All-in-One)",
	author      = "Antigravity",
	description = "Unified Survivor Bot AI suite: human-like real-vision hitbox combat, recoil control & Tank kite, Charger dodge, riot flank, staggered reload & 7-tier cover, tactical horde rear-guard defense & live ballistic grenades, proactive temp-HP/upcoming-Tank medkit & anti-limp pills/adrenaline, smart human-shortcut & obstacle vault jumping, anti-ledge-fall guard, fast run-and-gun catch-up, Witch stealth/shotgun-crown/sniper-headshot, saferoom radio fix, unlimited reserve ammo, M60 no-drop, keep primary, SI voice/marking, gun-first pin rescue, ladder queue, T3/ammo walk-to-pickup, auto-trigger, physical door closing, spit/fire avoidance, and safe revive.",
	version     = SUITE_VERSION,
	url         = ""
};

public APLRes AskPluginLoad2(Handle myself, bool late, char[] error, int err_max)
{
	if (GetEngineVersion() != Engine_Left4Dead2)
	{
		strcopy(error, err_max, "This plugin only supports Left 4 Dead 2.");
		return APLRes_SilentFailure;
	}

	MarkNativeAsOptional("L4D2_ItemHint_MarkInfected");
	MarkNativeAsOptional("L4D2_ItemHint_IsInfectedMarked");
	MarkNativeAsOptional("L4D2_ItemHint_MarkSpot");
	RegPluginLibrary("l4d2_bot_ai_suite");
	return APLRes_Success;
}

void Suite_RefreshItemHintFeature()
{
	bool hasLib = LibraryExists("l4d2_item_hint");
	g_bItemHintMarkInfectedOk = (hasLib
		&& GetFeatureStatus(FeatureType_Native, "L4D2_ItemHint_MarkInfected") == FeatureStatus_Available
		&& GetFeatureStatus(FeatureType_Native, "L4D2_ItemHint_IsInfectedMarked") == FeatureStatus_Available);
	g_bItemHintMarkSpotOk     = (hasLib
		&& GetFeatureStatus(FeatureType_Native, "L4D2_ItemHint_MarkSpot") == FeatureStatus_Available);
}

public void OnAllPluginsLoaded()
{
	Suite_RefreshItemHintFeature();
	SafeRevive_OnLibrariesChanged();
	Combat_RefreshExternalPatches();
}

public void OnLibraryAdded(const char[] name)
{
	if (StrEqual(name, "l4d2_item_hint")) Suite_RefreshItemHintFeature();
	if (StrEqual(name, "actionslib")) SafeRevive_OnLibrariesChanged();
}

public void OnLibraryRemoved(const char[] name)
{
	if (StrEqual(name, "l4d2_item_hint")) Suite_RefreshItemHintFeature();
	if (StrEqual(name, "actionslib")) SafeRevive_OnLibrariesChanged();
}

public void OnPluginStart()
{
	ConVar hVer = CreateConVar("l4d2_bot_ai_suite_version", SUITE_VERSION, "L4D2 Survivor Bot AI Suite version", FCVAR_NOTIFY | FCVAR_DONTRECORD);
	if (hVer != null) hVer.SetString(SUITE_VERSION);

	g_hSuiteRadioFix = CreateConVar("l4d2_bot_ai_saferoom_radio_fix", "1", "[无线电修复] 0=关闭, 1=修复安全室/安全区内因闲聊Talk锁导致玩家按Z/X无线电发不出去的问题", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hSuiteRadioFix.AddChangeHook(Suite_OnRadioCvarChanged);
	g_hSuiteAvoidFireline = CreateConVar("l4d2_bot_ai_avoid_fireline", "1", "[防撞枪线] 0=关闭, 1=AI调整走位与站位时主动避开人类玩家枪线(不横穿枪口，窄道自动下蹲让枪线)", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hSuiteAvoidFireline.AddChangeHook(Suite_OnRadioCvarChanged);

	Hazard_Init();
	Saferoom_Init();
	SafeRevive_Init();
	Heal_Init();
	Scavenge_Init();
	Trigger_Init();
	Witch_Init();
	Jump_Init();
	Squad_Init();
	Combat_Init();
	Horde_Init();

	AutoExecConfig(true, SUITE_CFG_NAME);
	Suite_RefreshAllCvars();

	AddCommandListener(Suite_Cmd_Vocalize, "vocalize");

	HookEvent("round_start", Suite_Event_RoundStart, EventHookMode_PostNoCopy);
	HookEvent("round_end", Suite_Event_RoundEnd, EventHookMode_PostNoCopy);
	HookEvent("map_transition", Suite_Event_RoundEnd, EventHookMode_PostNoCopy);
	HookEvent("mission_lost", Suite_Event_RoundEnd, EventHookMode_PostNoCopy);
	HookEvent("finale_win", Suite_Event_RoundEnd, EventHookMode_PostNoCopy);
	HookEvent("player_now_it", Suite_Event_Biled, EventHookMode_Post);
	HookEvent("player_no_longer_it", Suite_Event_Unbiled, EventHookMode_Post);
	HookEvent("player_death", Suite_Event_PlayerDeath, EventHookMode_Post);
	HookEvent("player_team", Suite_Event_PlayerTeam, EventHookMode_Post);
	HookEvent("player_bot_replace", Suite_Event_BotReplace, EventHookMode_Post);
	HookEvent("create_panic_event", Suite_Event_PanicEvent, EventHookMode_PostNoCopy);
	HookEventEx("finale_start", Suite_Event_FinaleStart, EventHookMode_PostNoCopy);
	HookEventEx("finale_radio_start", Suite_Event_FinaleStart, EventHookMode_PostNoCopy);
	HookEventEx("gauntlet_finale_start", Suite_Event_FinaleStart, EventHookMode_PostNoCopy);
	HookEvent("weapon_fire", Suite_Event_WeaponFire, EventHookMode_Post);
	HookEvent("tank_spawn", Suite_Event_TankSpawn, EventHookMode_PostNoCopy);
	HookEvent("tank_killed", Suite_Event_TankKilled, EventHookMode_PostNoCopy);
	HookEvent("door_open", Suite_Event_DoorOpen, EventHookMode_Post);

	for (int i = 1; i <= MaxClients; i++)
	{
		BotAI_ClearSharedClientState(i);
		g_fSuiteRadioCD[i] = 0.0;
		if (IsClientInGame(i))
		{
			Suite_HookClient(i);
		}
	}

	Squad_CacheLadders();
	Saferoom_StartTimer();
	Heal_StartTimer();
	Scavenge_StartTimers();
	Trigger_StartTimers();
	Witch_StartTimer();
	Jump_StartTimer();
	Squad_StartTimers();
	Combat_StartTimer();
	Horde_StartTimer();
}

public void OnPluginEnd()
{
	Hazard_ResetAll(true);
	Hazard_Shutdown();
	Saferoom_ResetState(true);
	Heal_ResetAll(true);
	Scavenge_ResetAll(true);
	Trigger_ResetAll(true);
	Witch_ResetAll(true);
	Jump_ResetAll(true);
	Squad_ResetAll(true);
	Combat_ResetAll();
	Horde_ResetAll(true);
}

public void OnMapStart()
{
	g_iRoundTankSpawnedCount = 0;
	g_iRoundTankKilledCount  = 0;
	g_bFinaleActive          = false;
	g_fPostTriggerAlertUntil = 0.0;
	BotAI_ResetHazardCache();
	Suite_ClearAllBile();
	Hazard_ResetAll(false);
	Saferoom_OnRoundStart();
	SafeRevive_ResetAll();
	Heal_ResetAll(false);
	Heal_StartTimer();
	Scavenge_OnMapStart();
	Trigger_OnMapStart();
	Witch_ResetAll(false);
	Witch_StartTimer();
	Jump_ResetAll(false);
	Jump_StartTimer();
	Squad_ResetAll(false);
	Squad_CacheLadders();
	Squad_StartTimers();
	Combat_ResetAll();
	Combat_StartTimer();
	Horde_ResetAll(false);
	Horde_StartTimer();
}

public void OnMapEnd()
{
	g_bFinaleActive = false;
	BotAI_ResetHazardCache();
	Hazard_ResetAll(false);
	Saferoom_StopTimer();
	Heal_ResetAll(false);
	Heal_StopTimer();
	Scavenge_ResetAll(false);
	Scavenge_StopTimers();
	Trigger_ResetAll(false);
	Trigger_StopTimers();
	Witch_ResetAll(false);
	Witch_StopTimer();
	Jump_ResetAll(false);
	Jump_StopTimer();
	Squad_ResetAll(false);
	Squad_StopTimers();
	Combat_ResetAll();
	Combat_StopTimer();
	Horde_ResetAll(false);
	Horde_StopTimer();
}

public void OnConfigsExecuted()
{
	Suite_RefreshAllCvars();
}

void Suite_OnRadioCvarChanged(ConVar convar, const char[] oldValue, const char[] newValue)
{
	g_bSuiteRadioFix = g_hSuiteRadioFix.BoolValue;
	g_bAvoidFireline = g_hSuiteAvoidFireline.BoolValue;
}

void Suite_RefreshAllCvars()
{
	g_bSuiteRadioFix = g_hSuiteRadioFix.BoolValue;
	g_bAvoidFireline = g_hSuiteAvoidFireline.BoolValue;
	Hazard_RefreshCvars();
	Saferoom_RefreshCvars();
	SafeRevive_RefreshCvars();
	Heal_RefreshCvars();
	Scavenge_RefreshCvars();
	Trigger_RefreshCvars();
	Witch_RefreshCvars();
	Jump_RefreshCvars();
	Squad_RefreshCvars();
	Combat_RefreshCvars();
	Horde_RefreshCvars();
}

void Suite_Event_RoundStart(Event event, const char[] name, bool dontBroadcast)
{
	g_iRoundTankSpawnedCount = 0;
	g_iRoundTankKilledCount  = 0;
	g_bFinaleActive          = false;
	g_fPostTriggerAlertUntil = 0.0;
	BotAI_ResetHazardCache();
	Suite_ClearAllBile();
	Hazard_ResetAll(false);
	Saferoom_OnRoundStart();
	SafeRevive_ResetAll();
	Heal_ResetAll(false);
	Scavenge_ResetAll(false);
	Trigger_OnRoundStart();
	Witch_ResetAll(false);
	Jump_ResetAll(false);
	Squad_ResetAll(false);
	Squad_CacheLadders();
	Combat_ResetAll();
	Horde_ResetAll(false);
}

void Suite_Event_TankSpawn(Event event, const char[] name, bool dontBroadcast)
{
	g_iRoundTankSpawnedCount++;
}

void Suite_Event_TankKilled(Event event, const char[] name, bool dontBroadcast)
{
	g_iRoundTankKilledCount++;
}

void Suite_Event_DoorOpen(Event event, const char[] name, bool dontBroadcast)
{
	int client = GetClientOfUserId(event.GetInt("userid"));
	if (client > 0 && client <= MaxClients)
	{
		Saferoom_OnDoorOpen(client);
	}
}

void Suite_ClearAllBile()
{
	for (int i = 1; i <= MaxClients; i++)
	{
		BotAI_ClearSharedClientState(i);
		g_fSuiteRadioCD[i] = 0.0;
	}
}

void Suite_Event_WeaponFire(Event event, const char[] name, bool dontBroadcast)
{
	int client = GetClientOfUserId(event.GetInt("userid"));
	if (client > 0 && client <= MaxClients && IsClientInGame(client) && GetClientTeam(client) == TEAM_SURVIVOR)
	{
		if (!IsFakeClient(client))
		{
			g_fHumanLastFire[client] = GetGameTime();
		}
		else
		{
			Combat_OnBotWeaponFire(client);
		}
	}
}

// Fix radial radio (vocalize) silently swallowed in saferoom / safe area due to L4D2 banter Talk:1:10 world/actor locks!
Action Suite_Cmd_Vocalize(int client, const char[] command, int argc)
{
	if (!g_bSuiteRadioFix || !BotAI_IsAliveHuman(client)) return Plugin_Continue;

	char arg[32];
	if (argc >= 1)
	{
		GetCmdArgString(arg, sizeof(arg));
		TrimString(arg);
		// Never interfere with engine's automatic ambient "smartlook auto"
		if (StrContains(arg, "smartlook auto", false) != -1) return Plugin_Continue;
	}

	float now = GetGameTime();
	if (now < g_fSuiteRadioCD[client]) return Plugin_Continue;
	g_fSuiteRadioCD[client] = now + 0.35;

	static const char lockCtxs[][] =
	{
		"Talk",
		"TalkGambler",
		"TalkProducer",
		"TalkCoach",
		"TalkMechanic",
		"TalkNamVet",
		"TalkTeenGirl",
		"TalkBiker",
		"TalkManager"
	};

	for (int i = 0; i < sizeof(lockCtxs); i++)
	{
		SetVariantString(lockCtxs[i]);
		AcceptEntityInput(0, "RemoveContext");
		SetVariantString(lockCtxs[i]);
		AcceptEntityInput(client, "RemoveContext");
	}

	// Inside starting/end saferoom or safe area, cancel lingering intro banter scene on this human so radial radio speaks immediately!
	if (!L4D_HasAnySurvivorLeftSafeArea() || L4D_IsInFirstCheckpoint(client) || L4D_IsInLastCheckpoint(client))
	{
		int scene = -1;
		while ((scene = FindEntityByClassname(scene, "instanced_scripted_scene")) != -1)
		{
			if (IsValidEntity(scene) && HasEntProp(scene, Prop_Data, "m_hActor") && GetEntPropEnt(scene, Prop_Data, "m_hActor") == client)
			{
				AcceptEntityInput(scene, "Cancel");
			}
		}
	}

	return Plugin_Continue;
}

public void L4D_OnMobRushStart_Post()
{
	float now = GetGameTime();
	if (now + 24.0 > g_fPostTriggerAlertUntil) g_fPostTriggerAlertUntil = now + 24.0;
	Horde_NotifyHorde(18.0);
}

public void L4D_OnSpawnMob_Post(int amount)
{
	if (amount >= 4)
	{
		float now = GetGameTime();
		if (now + 20.0 > g_fPostTriggerAlertUntil) g_fPostTriggerAlertUntil = now + 20.0;
		Horde_NotifyHorde(18.0);
	}
}

void Suite_Event_PanicEvent(Event event, const char[] name, bool dontBroadcast)
{
	float now = GetGameTime();
	if (now + 35.0 > g_fPostTriggerAlertUntil) g_fPostTriggerAlertUntil = now + 35.0;
	Horde_NotifyHorde(22.0);
}

void Suite_Event_FinaleStart(Event event, const char[] name, bool dontBroadcast)
{
	g_bFinaleActive = true;
	float now = GetGameTime();
	if (now + 35.0 > g_fPostTriggerAlertUntil) g_fPostTriggerAlertUntil = now + 35.0;
	Horde_NotifyHorde(22.0);
}

void Suite_Event_Biled(Event event, const char[] name, bool dontBroadcast)
{
	int client = GetClientOfUserId(event.GetInt("userid"));
	if (client > 0 && client <= MaxClients)
	{
		g_bPlayerBiled[client] = true;
		if (IsClientInGame(client) && GetClientTeam(client) == TEAM_SURVIVOR)
		{
			Horde_NotifyHorde(16.0);
		}
	}
}

void Suite_Event_Unbiled(Event event, const char[] name, bool dontBroadcast)
{
	int client = GetClientOfUserId(event.GetInt("userid"));
	if (client > 0 && client <= MaxClients) g_bPlayerBiled[client] = false;
}

void Suite_ResetClientAll(int client, bool isDisconnect)
{
	if (client <= 0 || client > MaxClients) return;

	BotAI_ClearSharedClientState(client);
	g_fSuiteRadioCD[client] = 0.0;

	Hazard_ClearClient(client, false);
	Saferoom_ClearBot(client, false);
	SafeRevive_ClearClient(client);
	Heal_ClearBot(client, false);
	Scavenge_ClearBot(client, false);
	Scavenge_ClearBL(client);
	Trigger_ClearBot(client, false);
	Trigger_ClearBL(client);
	Witch_ClearClient(client);
	Jump_ClearBot(client, false);
	if (isDisconnect)
	{
		Squad_OnClientDisconnect(client);
	}
	else
	{
		Squad_ClearClient(client);
	}
	Combat_ClearBot(client);
	Horde_ClearBot(client, false);
}

void Suite_Event_PlayerDeath(Event event, const char[] name, bool dontBroadcast)
{
	int client = GetClientOfUserId(event.GetInt("userid"));
	if (client > 0 && client <= MaxClients)
	{
		Suite_ResetClientAll(client, false);
	}
}

void Suite_Event_PlayerTeam(Event event, const char[] name, bool dontBroadcast)
{
	int client = GetClientOfUserId(event.GetInt("userid"));
	int oldTeam = event.GetInt("oldteam");
	int newTeam = event.GetInt("team");
	if (client > 0 && client <= MaxClients && oldTeam != newTeam)
	{
		Suite_ResetClientAll(client, false);
	}
}

void Suite_Event_BotReplace(Event event, const char[] name, bool dontBroadcast)
{
	int player = GetClientOfUserId(event.GetInt("player"));
	int bot    = GetClientOfUserId(event.GetInt("bot"));
	if (player > 0 && player <= MaxClients) Suite_ResetClientAll(player, false);
	if (bot > 0 && bot <= MaxClients)       Suite_ResetClientAll(bot, false);
}

void Suite_Event_RoundEnd(Event event, const char[] name, bool dontBroadcast)
{
	g_bFinaleActive          = false;
	g_fPostTriggerAlertUntil = 0.0;
	BotAI_ResetHazardCache();
	Suite_ClearAllBile();
	Hazard_ResetAll(false);
	Saferoom_OnRoundEnd();
	SafeRevive_ResetAll();
	Heal_ResetAll(false);
	Scavenge_ResetAll(false);
	Trigger_ResetAll(false);
	Witch_ResetAll(false);
	Jump_ResetAll(false);
	Squad_ResetAll(false);
	Combat_ResetAll();
	Horde_ResetAll(false);
}

void Suite_HookClient(int client)
{
	SDKHook(client, SDKHook_OnTakeDamagePost, Suite_OnTakeDamagePost);
	SDKHook(client, SDKHook_WeaponDropPost, Suite_OnWeaponDropPost);
	SDKHook(client, SDKHook_WeaponCanSwitchTo, Suite_OnWeaponCanSwitchTo);
}

public void OnClientPutInServer(int client)
{
	Suite_ResetClientAll(client, false);
	Suite_HookClient(client);
}

public void OnClientDisconnect(int client)
{
	Suite_ResetClientAll(client, true);
}

void Suite_OnTakeDamagePost(int victim, int attacker, int inflictor, float damage, int damagetype)
{
	if (damage <= 0.0 || victim <= 0 || victim > MaxClients) return;

	Hazard_OnTakeDamagePost(victim, inflictor, damage);
	Saferoom_OnTakeDamagePost(victim, damage);
	Heal_OnTakeDamagePost(victim, damage);
	Scavenge_OnTakeDamagePost(victim, damage);
	Trigger_OnTakeDamagePost(victim, damage);
	Witch_OnTakeDamagePost(victim, damage);
	Squad_OnTakeDamagePost(victim, damage);
	Combat_OnTakeDamagePost(victim, attacker, damage);
}

void Suite_OnWeaponDropPost(int client, int weapon)
{
	Scavenge_OnWeaponDropPost(weapon);
}

Action Suite_OnWeaponCanSwitchTo(int client, int weapon)
{
	return Combat_OnWeaponCanSwitchTo(client, weapon);
}

public Action OnPlayerRunCmd(int client, int &buttons, int &impulse, float vel[3], float angles[3], int &weapon, int &subtype, int &cmdnum, int &tickcount, int &seed, int mouse[2])
{
	if (client <= 0 || client > MaxClients) return Plugin_Continue;

	// Track active human firing, sneaking & ladder climbs, then exit immediately for non-bot clients
	if (!IsFakeClient(client))
	{
		if (IsClientInGame(client) && GetClientTeam(client) == TEAM_SURVIVOR && IsPlayerAlive(client))
		{
			float now = GetGameTime();
			if ((buttons & IN_ATTACK) != 0)
			{
				g_fHumanLastFire[client] = now;
			}
			if ((buttons & (IN_DUCK | IN_SPEED)) != 0)
			{
				g_fHumanLastSneak[client] = now;
			}
			if (g_bSquadLadderQueue && GetEntityMoveType(client) == MOVETYPE_LADDER && now >= g_fLadderNextRecord[client])
			{
				g_fLadderNextRecord[client] = now + 0.20;
				float hPos[3];
				GetClientAbsOrigin(client, hPos);
				g_fHumanLastLadderPos[client]  = hPos;
				g_fHumanLastLadderTime[client] = now;
				Squad_RecordObservedLadder(hPos, now);
			}
			Jump_OnHumanRunCmd(client, buttons, now);
		}
		return Plugin_Continue;
	}

	if (!BotAI_IsAliveBot(client)) return Plugin_Continue;

	// Clear per-tick transient combat flags upfront so Priority 1~1.5 early returns never leave stale state
	g_bCombatFlankingRiot[client]  = false;
	g_bCombatKitingTank[client]    = false;
	g_bCombatChargingDodge[client] = false;
	g_bCombatSteadyStance[client]  = false;
	g_bBotDirectStrafe[client]     = false;

	// Priority 1: Actively holding +USE on a map button / timed switch / finale radio
	if (Trigger_OnPlayerRunCmd(client, buttons, vel, angles))
	{
		return Plugin_Changed;
	}

	// Priority 1.2: Physically looking at and closing a door within arm's reach (non-telekinetic!)
	if (Saferoom_OnPlayerRunCmd(client, buttons, vel, angles))
	{
		return Plugin_Changed;
	}

	// Priority 1.3: Active point-blank shotgun Witch crowning (holds fire during approach, crouches & blasts point-blank!)
	if (Witch_OnPlayerRunCmd_Crown(client, buttons, vel, angles))
	{
		return Plugin_Changed;
	}

	// Priority 1.4: Tactical self-healing (Medkit returns exclusively; mobile Pills/Adrenaline injects IN_ATTACK & lets movement run!)
	bool changed = false;
	bool healExclusive = false;
	if (Heal_OnPlayerRunCmd(client, buttons, vel, angles, weapon, healExclusive))
	{
		if (healExclusive) return Plugin_Changed;
		changed = true;
	}

	// Priority 1.5: Active predictive ballistic grenade throw during horde / trapped teammate / Tank Molotov
	if (Horde_OnPlayerRunCmd_Throw(client, buttons, vel, angles))
	{
		return Plugin_Changed;
	}

	// Priority 2: Human-like real-vision combat, shove, Riot flank, staggered reload & 7-tier teammate cover
	if (Combat_OnPlayerRunCmd(client, buttons, vel, angles))
	{
		changed = true;
	}

	// Priority 2.2: Smart human-shortcut & low-obstacle crouch-jump vaulting (runs after combat aim so bots can shoot mid-vault!)
	if (Jump_OnPlayerRunCmd(client, buttons, vel, angles))
	{
		changed = true;
	}

	// Priority 2.5: Tactical horde room/wall-corner backpedal & choke overwatch
	if (Horde_OnPlayerRunCmd_Defense(client, buttons, vel, angles))
	{
		changed = true;
	}

	// Priority 3: Ladder climbing queue / rim exit clearance & ending-saferoom single-door yield
	if (Squad_OnPlayerRunCmd(client, buttons, vel, angles))
	{
		changed = true;
	}

	// Priority 3.5: Quiet stealth walk & wide detour around un-startled Witches
	if (Witch_OnPlayerRunCmd_Stealth(client, buttons, vel, angles))
	{
		changed = true;
	}

	// Priority 4 (Final Movement Safety Guard): Never step into or cross a human player's gun line!
	if (BotAI_ApplyHumanFireLineAvoidance(client, buttons, vel, angles))
	{
		changed = true;
	}

	// Priority 4.5 (Final Anti-Ledge-Fall Safety Guard): Never walk or blindly jump off rooftop parapets / cliffs into ledge-hang!
	if (BotAI_ApplyLedgeFallGuard(client, buttons, vel, angles))
	{
		changed = true;
	}

	// Priority 5 (Weapon Integrity Guard): Keep bot M60 at 0 rounds without dropping, switch to secondary when empty
	if (Combat_GuardBotM60(client, buttons))
	{
		changed = true;
	}

	return changed ? Plugin_Changed : Plugin_Continue;
}
