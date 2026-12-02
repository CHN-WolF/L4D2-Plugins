/**
 * SourceMod is licensed under the GNU General Public License, version 3.  
 */

/**
 * Important Agreements
 * Half-Year warranty since deal, fix any bug for free
 * 
 * If Distribute, copy or share this code without permission, will void the warranty and we will not support anymore 
 * 
 * You can install on server and use the function of this plugin to receive sponsorships
 * 
 * You are free to modify source code for your convenience, but this will void the warranty. 
 * In case of bugs or malfunctions resulting from such modifications, we will not be responsible.
 * 
 * Once you receive this sp file, you are deemed to have agreed, understood and applied to the content above.
 * 
 * -----------------------------------------------------------------------------
 * 付費插件使用說明書
 * 以交易日期計算只有半年保固期，半年內插件有問題或者出現bug或者有優化可以免費更新修復到好
 * 
 * 未經同意，隨意散播發布、複製、分享這個插件與這個插件的代碼，將失去保固期並不再提供支援
 * 
 * 你可以使用、安裝到伺服器上、用此插件的功能營利或獲得贊助
 * 
 * 你可以修改源碼，以利於自己能方便使用，但這將導致保固期失效；出現Bug或不能正常使用的情況，後果自行承擔
 * 
 * 一旦拿到此插件源碼即視為您對該內容已認同、了解及適用
 * 
 * -----------------------------------------------------------------------------
 * 付费插件使用说明书
 * 以交易日期计算只有半年保固期，半年内插件有问题或者出现bug或者有优化可以免费更新修复到好
 *
 * 未经同意，随意散播发布、复制、分享这个插件与这个插件的代码，将失去保固期并不再提供支援
 *
 * 你可以使用、安装到伺服器上、用此插件的功能营利或获得赞助
 *
 * 你可以修改源码，以利于自己能方便使用，但这将导致保固期失效；出现Bug或不能正常使用的情况，后果自行承担
 *
 * 一旦拿到此插件源码即视为您对该内容已认同、了解及适用
 */

/**
 * 1. 最終章可以投票決定下一張地圖 (可以自己排地圖順序)
 * 2. 三方圖沒人時自動換回官方圖第一張 (可以自己排官方圖順序)
 * 3. 支援生存模式、清道夫模式
 * 4. sm_mapvote <模糊詞> 可以進行模糊查詢地圖
 */

/**
 * Such an idiot "Krufftys Killers": Ask me question during the night and think I am 7/24 service
 * image: https://ibb.co/sppQkyqX
 * profile: https://forums.alliedmods.net/member.php?u=244526, https://steamcommunity.com/profiles/76561197991694064
 */

#pragma semicolon 1
#pragma newdecls required //強制1.7以後的新語法
#include <sourcemod>
#include <sdktools>
#include <multicolors>
#include <left4dhooks>
#include <l4d2_mission_manager> //https://github.com/fbef0102/L4D1_2-Plugins/tree/master/l4d2_mission_manager
#undef REQUIRE_PLUGIN
#tryinclude <ondemand_maps>
#define REQUIRE_PLUGIN

bool g_bOnDemandAvailable;

#define Version "2.2h-2026/10/4"

public Plugin myinfo = 
{
	name = "[L4D1/2] Force Mission Changer",
	author = "Dionys, Jeremy Villanueva, Harry",
	description = "Force change to next mission when current mission end.",
	version = Version,
	url = "https://steamcommunity.com/profiles/76561198026784913"
};


GlobalForward g_hCreateChangeMapTimer;
bool g_bL4D2Version;
public APLRes AskPluginLoad2(Handle myself, bool late, char[] error, int err_max)
{
	EngineVersion test = GetEngineVersion();

	if( test == Engine_Left4Dead )
	{
		g_bL4D2Version = false;
	}
	else if( test == Engine_Left4Dead2 )
	{
		g_bL4D2Version = true;
	}
	else
	{
		strcopy(error, err_max, "Plugin only supports Left 4 Dead 1 & 2.");
		return APLRes_SilentFailure;
	}

	if( !IsDedicatedServer() )
	{
		strcopy(error, err_max, "Get a dedicated server. This plugin does not work on Listen servers.");
		return APLRes_SilentFailure;
	}

	g_hCreateChangeMapTimer = new GlobalForward("l4d_mapchanger_OnCreateChangeMapTimer", ET_Ignore, Param_String, Param_Float);

	RegPluginLibrary("sm_l4d_mapchanger");

	return APLRes_Success; 
}

#define WAIT_TIME_BEFORE_SWITCH_COOP_FAIL			6.0
#define WAIT_TIME_BEFORE_SWITCH_COOP_WIN			6.0

#define SOUND_NEW_VOTE_START	"ui/Beep_SynthTone01.wav"
#define SOUND_NEW_VOTE_WINNER	"ui/alert_clink.wav"

ConVar CheckRoundCounterCoop, CheckRoundCounterCoopFinal, ChDelayVS, 
	ChDelaySurvival, ChDelayScavenge, CheckRoundCounterSurvival, ChCOOPFinalType, cvarAnnounce, h_GameMode,
	g_hCVar_NextMapAdMode, g_hCVar_VotingEnabled, g_hCVar_VotingWhen, g_hCVar_NextMapAdInterval, g_hCVar_VotingAdDelayTime,
	g_hCVar_NextMapMenuExcludes, g_hCVar_NextMapMenuOptions, g_hCVar_NextMapMenuOrder, g_hCVar_PreventEmptyServer;
	
int g_iCVar_NextMapAdMode, g_iCVar_VotingWhen, g_iCVar_NextMapMenuOptions, g_iCVar_NextMapMenuOrder;
bool g_bCVar_VotingEnabled, g_bCVar_NextMapMenuExcludes, g_bCVar_PreventEmptyServer;
float g_fCVar_NextMapAdInterval, g_fCVar_VotingAdDelayTime;

LMM_GAMEMODE g_iGameMode;
char next_mission_def_coop[64];
char next_mission_def_survival[64];
char next_mission_def_versus[64];
char next_mission_def_scavenge[64];
char next_mission_type[64];
char next_mission_map[64];
char coop_versus_nextlevel[64];
char next_mission_name[64];
bool cvarAnnounceValue, g_bHasRoundEnd, g_bIsFinalMap, g_bChangeAnotherChapter, g_bIsChangeingMap;
float ChDelayVSValue, ChDelaySurvivalValue, ChDelayScavengeValue;
int CoopRoundEndCounter = 0;
int CheckRoundCounterCoopFinalValue, CheckRoundCounterCoopValue, CheckRoundCounterSurvivalValue,
	g_iCvarChCOOPFinalType;

//Voting Variables					
bool g_bClientShownVoteAd[MAXPLAYERS + 1];				//If the client has seen the ad already
bool g_bClientVoted[MAXPLAYERS + 1];					//If the client has voted on a map
// For Coop/Versus: missionIndex of the winning campaign
// For Scavenge/Survival: uniqueID of the winning map
int g_iClientVote[MAXPLAYERS + 1];						//The value of the clients vote
// Only updated by findVoteWinner()
int g_iWinningMapIndices[MAXPLAYERS + 1];				//Winning map/campaigns' indices
int g_iWinningMapIndices_Len;
int g_iWinningMapVotes;									//Winning map/campaign's number of votes, 0 = no one voted yet
Handle g_hCheckEmptyTimer, g_hDisplayVoteAdToAllTimer, 
	g_hAdvertiseNextMapTimer;

ArrayList g_aOfficialMap;
Handle g_hChangeMapTimer;

char 
	g_sClientFuzzyMatching[MAXPLAYERS+1][256];

UserMsg 
	g_umDisconnectToLobby;

bool 
	g_bUMHooked,
	g_bSurvivalStart;

public void OnPluginStart()
{
	LoadTranslations("common.phrases");
	LoadTranslations("basevotes.phrases");
	LoadTranslations("sm_l4d_mapchanger.phrases");
	LoadTranslations("maps_displayname.phrases");
	LoadTranslations("maps_map.phrases");
	LoadTranslations("missions_displaytitle.phrases");
	LoadTranslations("missions_name.phrases");
	
	h_GameMode = FindConVar("mp_gamemode");

	CheckRoundCounterCoop 			= CreateConVar("sm_l4d_fmc_crec_coop_map", 				"3", 				"Quantity of rounds (tries) events survivors wipe out before force of changelevel on non-final maps in coop/realism (0=Off)", FCVAR_NOTIFY, true, 0.0);
	CheckRoundCounterCoopFinal 		= CreateConVar("sm_l4d_fmc_crec_coop_final",			"3", 				"Quantity of rounds (tries) events survivors wipe out before force of changelevel on final maps in coop/realism (0=Off)", FCVAR_NOTIFY, true, 0.0);
	CheckRoundCounterSurvival 		= CreateConVar("sm_l4d_fmc_crec_survival_map", 			"5", 				"Quantity of rounds (tries) events survivors wipe out before force of changelevel in survival. (0=Off)", FCVAR_NOTIFY, true, 0.0);
	ChDelayVS 						= CreateConVar("sm_l4d_fmc_delay_vs", 					"13.0", 			"After final map finishes, delay before force of changelevel in versus. (0=Don't force to change map)", FCVAR_NOTIFY, true, 0.0);
	ChDelaySurvival 				= CreateConVar("sm_l4d_fmc_delay_survival", 			"15.0", 			"After quantity of survival rounds (tries), delay before force of changelevel in survival. (0=Don't force to change map)", FCVAR_NOTIFY, true, 0.0);
	if(g_bL4D2Version) 
		ChDelayScavenge 			= CreateConVar("sm_l4d_fmc_delay_scavenge", 			"15.0", 			"After scavenge match ends, delay before force of changelevel in scavenge. (0=Don't force to change map)", FCVAR_NOTIFY, true, 0.0);
	ChCOOPFinalType					= CreateConVar("sm_l4d_fmc_coop_final_type", 			"2", 				"In coop/realism final map, when to change next map?\n0=Don't force to change map\n1=Campaign stats starts\n2=Campaign stats end or players press space to skip credit", FCVAR_NOTIFY, true, 0.0, true, 2.0);
	cvarAnnounce 					= CreateConVar("sm_l4d_fmc_announce", 					"", 				"Enables next mission and how many chances left to advertise to players.", FCVAR_NOTIFY, true, 0.0, true, 1.0 );
	
	g_hCVar_VotingEnabled 			= CreateConVar("sm_l4d_fmc_voting_system_enabled", 		"1", 				"If 1, Enables players to vote for the next map or campaign.", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hCVar_VotingWhen 				= CreateConVar("sm_l4d_fmc_voting_system_when", 		"1", 				"When to display vote menu to player in coop/versus/realim?\n-1=No Display, 0=When survivors leave the saferoom, 1=When final rescue starts", FCVAR_NOTIFY, true, -1.0, true, 1.0);
	g_hCVar_NextMapAdMode 			= CreateConVar("sm_l4d_fmc_next_map_ad_mode", 			"2", 				"How the next campaign/map is advertised during a finale and scavenge/survival map [0 = DISABLED, 1 = HINT TEXT, 2 = CHAT TEXT]", FCVAR_NOTIFY, true, 0.0, true, 2.0);
	g_hCVar_NextMapAdInterval 		= CreateConVar("sm_l4d_fmc_next_map_ad_interval", 		"120.0", 			"Time in seconds between advertisements for the next campaign/map on finales and scavenge/survival maps. (0=Off)", FCVAR_NOTIFY, true, 0.0);
	g_hCVar_VotingAdDelayTime 		= CreateConVar("sm_l4d_fmc_voting_ad_delay_time", 		"10.0", 			"Time in seconds to wait after survivors leave the start area to advertise voting system. (0=Off)", FCVAR_NOTIFY, true, 0.0);
	g_hCVar_NextMapMenuExcludes 	= CreateConVar("sm_l4d_fmc_next_map_menu_excludes", 	"1", 				"If 1, Excludes current map(s) from the map voting menu", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hCVar_NextMapMenuOptions 		= CreateConVar("sm_l4d_fmc_next_map_menu_options", 		"0", 				"Controls the maps shown in the next map voting menu [0 = Official and addon maps, 1 = Official maps only, 2 = Addon maps only]", FCVAR_NOTIFY, true, 0.0, true, 2.0);
	g_hCVar_NextMapMenuOrder		= CreateConVar("sm_l4d_fmc_next_map_menu_order", 		"0", 				"Controls the order of maps shown in the next map voting menu [0 = Official then addon maps, 1 = Random]", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	g_hCVar_PreventEmptyServer 		= CreateConVar("sm_l4d_fmc_prevent_empty_server", 		"1", 				"If 1, The server automatically switch to the first available official map when no one is playing a 3-rd map", FCVAR_NOTIFY, true, 0.0, true, 1.0);
	
	AutoExecConfig(true, "sm_l4d_mapchanger");

	GetCvars();
	GameModeCheck();
	h_GameMode.AddChangeHook(ConVarGameMode);
	CheckRoundCounterCoop.AddChangeHook(ConVarChanged_Cvars);
	CheckRoundCounterCoopFinal.AddChangeHook(ConVarChanged_Cvars);
	CheckRoundCounterSurvival.AddChangeHook(ConVarChanged_Cvars);
	ChDelayVS.AddChangeHook(ConVarChanged_Cvars);
	ChDelaySurvival.AddChangeHook(ConVarChanged_Cvars);
	if(g_bL4D2Version) ChDelayScavenge.AddChangeHook(ConVarChanged_Cvars);
	ChCOOPFinalType.AddChangeHook(ConVarChanged_Cvars);
	cvarAnnounce.AddChangeHook(ConVarChanged_Cvars);
	g_hCVar_NextMapAdMode.AddChangeHook(ConVarChanged_Cvars);
	g_hCVar_VotingEnabled.AddChangeHook(ConVarChanged_Cvars);
	g_hCVar_VotingWhen.AddChangeHook(ConVarChanged_Cvars);
	g_hCVar_NextMapAdInterval.AddChangeHook(ConVarChanged_Cvars);
	g_hCVar_VotingAdDelayTime.AddChangeHook(ConVarChanged_Cvars);
	g_hCVar_NextMapMenuExcludes.AddChangeHook(ConVarChanged_Cvars);
	g_hCVar_NextMapMenuOptions.AddChangeHook(ConVarChanged_Cvars);
	g_hCVar_NextMapMenuOrder.AddChangeHook(ConVarChanged_Cvars);
	g_hCVar_PreventEmptyServer.AddChangeHook(ConVarChanged_Cvars);

	HookEvent("round_start", 				Event_RoundStart);
	HookEvent("round_end", 					Event_RoundEnd2,		EventHookMode_PostNoCopy);
	HookEvent("map_transition", 			Event_RoundEnd2,		EventHookMode_PostNoCopy); 
	HookEvent("mission_lost", 				Event_RoundEnd2,		EventHookMode_PostNoCopy);
	HookEvent("finale_win", 				Event_RoundEnd2,		EventHookMode_PostNoCopy);

	HookEvent("round_end", 					Event_RoundEnd);
	HookEvent("mission_lost", 				Event_MissionLost);
	HookEvent("finale_win", 				Event_FinalWin);
	HookEvent("player_disconnect", 			Event_PlayerDisconnect);

	if(g_bL4D2Version) 
	{
		HookEvent("survival_round_start",   Event_SurvivalRoundStart,		EventHookMode_PostNoCopy); //生存模式之下計時開始之時 (一代沒有此事件)
		HookEvent("scavenge_round_start",   Event_ScavengeRoundStart,		EventHookMode_PostNoCopy); //清道夫模式之下計時開始之時 (一代沒有清道夫模式)
		HookEvent("scavenge_match_finished", 	Event_ScavengeMapFinished,	EventHookMode_PostNoCopy);
	}
	else
	{
		HookEvent("create_panic_event" , 	Event_SurvivalRoundStart,		EventHookMode_PostNoCopy); //一代生存模式之下計時開始觸發屍潮
	}
	HookEvent("map_transition", 			map_transition,		EventHookMode_PostNoCopy); //1. all survivors make it to saferoom in and server is about to change next level in coop mode (does not trigger round_end), 2. all survivors make it to saferoom in versus

	HookEvent("finale_radio_start", 	OnFinaleStart_Event, EventHookMode_PostNoCopy); //final starts, all final maps trigger

	RegConsoleCmd("sm_fmc_nextmap", Cmd_NextMap, "Display Next Map");
	RegConsoleCmd("sm_fmc", Cmd_NextMap, "Display Next Map");
	RegConsoleCmd("sm_mapvote", Cmd_MapVote, "Vote the next map. sm_mapvote <string> to filter map name list (fuzzy matching)");
	RegConsoleCmd("sm_mapvotes", Cmd_MapVotes, "See all the votes");
	RegAdminCmd("sm_fmc_force", sm_fmc_force, ADMFLAG_ROOT, "Adm forces to change next map/level. Can be used by server");

	// 所有人即將被彈回大廳的時候 
	// 觸發時間點: 
	// 1. 對抗/清道夫結束後重新投票, 但投票失敗或結束
	// 2. 戰役最終結算畫面結束時或所有玩家同意跳過
	g_umDisconnectToLobby = GetUserMessageId("DisconnectToLobby");

	if(g_bL4D2Version)
	{
		// 對抗/清道夫結束後出現"重新投票對局"
		HookUserMessage(GetUserMessageId("PZEndGamePanelMsg"), PZEndGamePanelMsg, true);
	}

	// 戰役上救援通關之後出現"結算畫面"
	HookUserMessage(GetUserMessageId("StatsCrawlMsg"), umStatsCrawlMsgStart, false, umStatsCrawlMsgPost);
}

public void OnAllPluginsLoaded() 
{
	g_bOnDemandAvailable = LibraryExists("ondemand_maps");
	OnLMMUpdateList();
}

public void OnLibraryAdded(const char[] name)
{
	if (StrEqual(name, "ondemand_maps"))
		g_bOnDemandAvailable = true;
}

public void OnLibraryRemoved(const char[] name)
{
	if (StrEqual(name, "ondemand_maps"))
		g_bOnDemandAvailable = false;
}

public void OnPluginEnd() {
	SM_FreeLists();
}

// l4d2_mission_manager API

public void OnLMMUpdateList()
{
	SM_FreeLists();
	SM_InitLists();
	LoadMissionList(LMM_GAMEMODE_COOP);
	LoadMissionList(LMM_GAMEMODE_VERSUS);
	if(g_bL4D2Version) LoadMissionList(LMM_GAMEMODE_SCAVENGE);
	LoadMissionList(LMM_GAMEMODE_SURVIVAL);
	
	//DumpMissionInfo(LMM_GAMEMODE_COOP);
	//DumpMissionInfo(LMM_GAMEMODE_VERSUS);
	//DumpMissionInfo(LMM_GAMEMODE_SCAVENGE);
	//DumpMissionInfo(LMM_GAMEMODE_SURVIVAL);

	//LoadCustomCoopFinaleList();
	//DumpCustomCoopFinaleList();
}

// cvar

void ConVarChanged_Cvars(ConVar convar, const char[] oldValue, const char[] newValue)
{
	GetCvars();
}

void GetCvars()
{
	CheckRoundCounterCoopValue = CheckRoundCounterCoop.IntValue;
	CheckRoundCounterCoopFinalValue = CheckRoundCounterCoopFinal.IntValue;
	CheckRoundCounterSurvivalValue = CheckRoundCounterSurvival.IntValue;
	ChDelayVSValue = ChDelayVS.FloatValue;
	ChDelaySurvivalValue = ChDelaySurvival.FloatValue;
	if(g_bL4D2Version) ChDelayScavengeValue = ChDelayScavenge.FloatValue;
	g_iCvarChCOOPFinalType = ChCOOPFinalType.IntValue;
	cvarAnnounceValue = cvarAnnounce.BoolValue;
	g_iCVar_NextMapAdMode 		= g_hCVar_NextMapAdMode.IntValue;
	g_bCVar_VotingEnabled 		= g_hCVar_VotingEnabled.BoolValue;
	g_iCVar_VotingWhen			= g_hCVar_VotingWhen.IntValue;
	g_fCVar_NextMapAdInterval 	= g_hCVar_NextMapAdInterval.FloatValue;
	g_fCVar_VotingAdDelayTime 	= g_hCVar_VotingAdDelayTime.FloatValue;
	g_bCVar_NextMapMenuExcludes	= g_hCVar_NextMapMenuExcludes.BoolValue;
	g_iCVar_NextMapMenuOptions	= g_hCVar_NextMapMenuOptions.IntValue;
	g_iCVar_NextMapMenuOrder 	= g_hCVar_NextMapMenuOrder.IntValue;
	g_bCVar_PreventEmptyServer	= g_hCVar_PreventEmptyServer.BoolValue;
}

void ConVarGameMode(ConVar cvar, const char[] sOldValue, const char[] sintValue)
{
	GameModeCheck();
}

bool g_bMapStarted;
char g_sCurrentMap[LEN_MAP_NAME];
public void OnMapStart()
{
	g_bIsChangeingMap = false;
	g_bMapStarted = true;
	CoopRoundEndCounter = 0;

	GetCurrentMap(g_sCurrentMap, sizeof(g_sCurrentMap));	//Get the current map from the game

	//Precache sounds
	PrecacheSound(SOUND_NEW_VOTE_START);
	PrecacheSound(SOUND_NEW_VOTE_WINNER);
	
	ResetAllVotes();				//Reset every player's vote

	ServerCommand("sm_nextmap ''");

	g_bIsFinalMap = L4D_IsMissionFinalMap(true);
}

public void OnMapEnd()
{
	g_bMapStarted = false;

	delete g_hCheckEmptyTimer;
	delete g_hDisplayVoteAdToAllTimer;
	delete g_hAdvertiseNextMapTimer;
	delete g_hChangeMapTimer;

	UnhookDisconnectToLobby();
}

public void OnConfigsExecuted()
{
	GameModeCheck();

	GetCvars();

	//LoadCustomCoopFinaleList();
	LoadData();
}

Action Cmd_NextMap(int client, int args)
{
	if (client == 0)
	{
		PrintToServer("[TS] This command cannot be used by server.");
		return Plugin_Handled;
	}

	if(g_bL4D2Version && g_iGameMode == LMM_GAMEMODE_SCAVENGE) {
		DisplayNextMapTo_Scavenge(client, false);
	} 
	else if(g_iGameMode == LMM_GAMEMODE_SURVIVAL) {
		DisplayNextMapTo_Survival(client, false);
	}
	else {
		DisplayNextMapToCoopVS(client, false);
	}

	return Plugin_Handled;
}

Action PZEndGamePanelMsg(UserMsg msg_id, BfRead hMsg, const int[] players, int playersNum, bool reliable, bool init)
{
	if( (g_iGameMode == LMM_GAMEMODE_VERSUS && ChDelayVSValue > 0.0) ||
		(g_iGameMode == LMM_GAMEMODE_SCAVENGE && ChDelayScavengeValue > 0.0))
	{
		return Plugin_Handled;
	}
	
	return Plugin_Continue;
}

Action umStatsCrawlMsgStart(UserMsg msg_id, BfRead msg, const int[] players, int playersNum, bool reliable, bool init) {
	if (!g_bIsFinalMap)
		return Plugin_Continue;

	if (g_iGameMode == LMM_GAMEMODE_COOP && g_iCvarChCOOPFinalType == 2)
	{
		CreateTimer(5.0, Timer_StatsCrawlMsgStart, _, TIMER_FLAG_NO_MAPCHANGE);

		HookDisconnectToLobby();
	}

	return Plugin_Continue;
}

void umStatsCrawlMsgPost(UserMsg msg_id, bool sent) {
	if (!g_bIsFinalMap)
		return;

	if (g_iGameMode == LMM_GAMEMODE_COOP && g_iCvarChCOOPFinalType == 1)
		RequestFrame(NextFrame_CoopChangeMap, 5.0);
}

Action umDisconnectToLobby(UserMsg msg_id, BfRead hMsg, const int[] players, int playersNum, bool reliable, bool init)
{
	UnhookUserMessage(g_umDisconnectToLobby, umDisconnectToLobby, true);
	g_bUMHooked = false;

	if( (g_iGameMode == LMM_GAMEMODE_VERSUS && ChDelayVSValue > 0.0) ||
		(g_bL4D2Version && g_iGameMode == LMM_GAMEMODE_SCAVENGE && ChDelayScavengeValue > 0.0))
	{
		if(g_hChangeMapTimer != null)
			return Plugin_Handled;
	}

	if(g_iGameMode == LMM_GAMEMODE_COOP && g_bIsFinalMap && g_iCvarChCOOPFinalType > 0)
	{
		if(g_iCvarChCOOPFinalType == 2) RequestFrame(NextFrame_CoopChangeMap, 1.0);
		
		return Plugin_Handled;
	}

	return Plugin_Continue;
}

//-------------------------------Event-------------------------------

//Event fired when a player disconnects from the server
void Event_PlayerDisconnect(Event event, const char[] strName, bool bDontBroadcast) 
{
	// event.GetBool("bot") always return false in l4d1/2
	if(event.GetBool("bot")) return;

	static char networkid[32];
	event.GetString("networkid", networkid, sizeof(networkid));
	// "networkid" is "BOT" is fake client
	if(strcmp(networkid, "BOT", false) == 0) return;

	int userid = event.GetInt("userid");
	int client = GetClientOfUserId(userid);
	if(userid > 0 && client == 0 && IsEmptyServer(0)) //player leaves during map change
	{
		delete g_hCheckEmptyTimer;
		g_hCheckEmptyTimer = CreateTimer(5.0, Timer_CheckEmptyServer, _, TIMER_REPEAT);
		return;
	}

	if(client && !IsFakeClient(client) && IsEmptyServer(client)) //檢查是否還有玩家以外的人還在伺服器
	{
		//Reset the client's votes
		g_bClientVoted[client] = false;
		g_iClientVote[client] = -1;
		
		//Check to see if there is a new vote winner
		//SetTheCurrentVoteWinner();
		
		delete g_hCheckEmptyTimer;
		g_hCheckEmptyTimer = CreateTimer(5.0, Timer_CheckEmptyServer, _, TIMER_REPEAT);
	}
}

//Event fired when a map is finished for scavenge
void Event_ScavengeMapFinished(Event hEvent, const char[] strName, bool bDontBroadcast) 
{
	//Change to the next Scavenge map
	if(g_iGameMode == LMM_GAMEMODE_SCAVENGE && ChDelayScavengeValue > 0 )
	{
		HookDisconnectToLobby();
		ChangeScavengeMap();
	}
}

void Event_SurvivalRoundStart(Event event, const char[] name, bool dontBroadcast) 
{
	if(g_bSurvivalStart || L4D_GetGameModeType() != GAMEMODE_SURVIVAL) return;

	g_bSurvivalStart = true;

	VoteStart();
}

void Event_ScavengeRoundStart(Event event, const char[] name, bool dontBroadcast) 
{
	VoteStart();
}

void Event_RoundStart(Event event, const char[] name, bool dontBroadcast) 
{
	g_bSurvivalStart = false;
	g_bHasRoundEnd = false;

	if(g_iGameMode == LMM_GAMEMODE_COOP)
	{
		int left;
		if(g_bIsFinalMap)
		{
			if(CheckRoundCounterCoopFinalValue > 0 && CoopRoundEndCounter > 0) 
			{
				left = CheckRoundCounterCoopFinalValue-CoopRoundEndCounter;//Intentos - Intentos Realizados
				if(left > 0 && cvarAnnounceValue) CPrintToChatAll("%t","Finale Tries Left", left);
				if(left == 1)
				{
					if(cvarAnnounceValue)
					{
						DisplayNextMapToAll();
					}
				}
			}
		}
		else
		{
			if(CheckRoundCounterCoopValue > 0 && CoopRoundEndCounter > 0) 
			{
				left = CheckRoundCounterCoopValue - CoopRoundEndCounter;
				if(left > 0 && cvarAnnounceValue) CPrintToChatAll("%t","Tries Left", left);
			}
		}
	}
	else if(g_iGameMode == LMM_GAMEMODE_SURVIVAL)
	{
		int left;
		if(CheckRoundCounterSurvivalValue > 0 && CoopRoundEndCounter > 0) 
		{
			left = CheckRoundCounterSurvivalValue - CoopRoundEndCounter;
			if(left > 0 && cvarAnnounceValue) CPrintToChatAll("%t","Tries Left", left);
		}
	}

	// Display advertising for the next campaign or map
	if(g_fCVar_NextMapAdInterval > 0.0)
	{
		delete g_hAdvertiseNextMapTimer;
		g_hAdvertiseNextMapTimer = CreateTimer(g_fCVar_NextMapAdInterval, Timer_AdvertiseNextMap, _, TIMER_REPEAT);
	}
}

void Event_RoundEnd(Event event, const char[] name, bool dontBroadcast) 
{
	if(g_bHasRoundEnd == true) return;
	g_bHasRoundEnd = true;

	if(g_iGameMode == LMM_GAMEMODE_VERSUS && InSecondHalfOfRound() && g_bIsFinalMap)
	{
		if( ChDelayVSValue > 0 )
		{
			HookDisconnectToLobby();
			CheckMapForChangeCoopVS(ChDelayVSValue);
		}
	}
	else if(g_iGameMode == LMM_GAMEMODE_SURVIVAL)
	{
		CoopRoundEndCounter++;
		
		if(CheckRoundCounterSurvivalValue > 0 && CoopRoundEndCounter >= CheckRoundCounterSurvivalValue)
		{
			if( ChDelaySurvivalValue > 0)
			{
				CPrintToChatAll("%t","Force Pass Map No Tries Left", CheckRoundCounterSurvivalValue);
				ChangeSurvivalMap();
			}
		}
	}
}


void Event_RoundEnd2(Event event, const char[] name, bool dontBroadcast) 
{
	delete g_hCheckEmptyTimer;
	delete g_hDisplayVoteAdToAllTimer;
	delete g_hAdvertiseNextMapTimer;
}

void Event_FinalWin(Event event, const char[] name, bool dontBroadcast) 
{
	if(g_bIsFinalMap && g_iGameMode == LMM_GAMEMODE_COOP && g_iCvarChCOOPFinalType > 0)
	{
		DisplayNextMapToAll();
	}
}

void Event_MissionLost(Event event, const char[] name, bool dontBroadcast) 
{
	if(g_iGameMode == LMM_GAMEMODE_COOP)
	{
		CoopRoundEndCounter += 1;//Intentos Realizados +1
		if(g_bIsFinalMap)
		{
			if(CheckRoundCounterCoopFinalValue > 0 && CoopRoundEndCounter >= CheckRoundCounterCoopFinalValue)
			{
				CPrintToChatAll("%t","Force Pass Campaign No Tries Left", CheckRoundCounterCoopFinalValue);
				CheckMapForChangeCoopVS(WAIT_TIME_BEFORE_SWITCH_COOP_FAIL);
			}
		}
		else
		{
			if(CheckRoundCounterCoopValue > 0 && CoopRoundEndCounter >= CheckRoundCounterCoopValue)
			{
				CPrintToChatAll("%t","Force Pass Map No Tries Left", CheckRoundCounterCoopValue);

				if(g_bChangeAnotherChapter)
				{
					CreateChangeMapTimer(next_mission_map, WAIT_TIME_BEFORE_SWITCH_COOP_FAIL);
				}
				else
				{
					if(strlen(coop_versus_nextlevel) > 0) CreateChangeMapTimer(coop_versus_nextlevel, WAIT_TIME_BEFORE_SWITCH_COOP_FAIL);
					else CPrintToChatAll("Error! Next level not found!!");
				}
			}		
		}
	}
}

void map_transition(Event event, const char[] name, bool dontBroadcast) 
{
	if(g_bChangeAnotherChapter)
	{
		if(g_iGameMode == LMM_GAMEMODE_COOP)
		{
			CreateChangeMapTimer(next_mission_map, WAIT_TIME_BEFORE_SWITCH_COOP_WIN);
		}
	}
}

void OnFinaleStart_Event(Event event, const char[] name, bool dontBroadcast) 
{
	if(g_iGameMode == LMM_GAMEMODE_COOP || g_iGameMode == LMM_GAMEMODE_VERSUS)
	{
		if(g_iCVar_VotingWhen == 1)
		{
			VoteStart();
		}
	}
}

void LoadData()
{
	GameModeCheck();
	
	char FMC_FileSettings[128];
	BuildPath(Path_SM, FMC_FileSettings, sizeof(FMC_FileSettings), "data/sm_l4d_mapchanger.txt");
	if( !FileExists(FMC_FileSettings) )
	{
		SetFailState("data/sm_l4d_mapchanger.txt does not exits !!!");
		return;
	}

	//if(g_bIsFinalMap == false)
	//{
	//	g_bIsFinalMap = OnFinaleCoopVS();
	//}

	KeyValues hKVSettings = new KeyValues("ForceMissionChangerSettings");
	if(!FileToKeyValues(hKVSettings, FMC_FileSettings))
	{
		SetFailState("Force Mission Changer settings not found! Shutdown.");
		delete hKVSettings;
	}

	next_mission_def_coop = "";
	next_mission_def_survival = "";
	next_mission_def_versus = "";
	next_mission_def_scavenge = "";
	if(hKVSettings.JumpToKey("default"))
	{
		hKVSettings.GetString("coop_final_nextmap", next_mission_def_coop, sizeof(next_mission_def_coop), "");
		hKVSettings.GetString("versus_final_nextmap", next_mission_def_versus, sizeof(next_mission_def_versus), "");
		hKVSettings.GetString("survival_nextmap", next_mission_def_survival, sizeof(next_mission_def_survival), "");
		hKVSettings.GetString("scavenge_nextmap", next_mission_def_scavenge, sizeof(next_mission_def_scavenge), "");

		hKVSettings.GoBack();
	}

	coop_versus_nextlevel[0] = '\0'; 
	next_mission_map = "none";
	next_mission_name = "none";
	next_mission_type = "none";
	g_bChangeAnotherChapter = false;

	if(!g_bIsFinalMap)
	{
		int ent = FindEntityByClassname(-1, "info_changelevel");
		if(ent == -1)
		{
			ent = FindEntityByClassname(-1, "trigger_changelevel");
		}

		if(ent != -1)
		{
			GetEntPropString(ent, Prop_Data, "m_mapName", coop_versus_nextlevel, sizeof(coop_versus_nextlevel));
		}

		if(!IsMapValid(coop_versus_nextlevel)) coop_versus_nextlevel[0] = '\0'; 
	}

	if(g_iGameMode == LMM_GAMEMODE_COOP)
	{
		if(g_bIsFinalMap)
		{
			if(hKVSettings.JumpToKey(g_sCurrentMap))
			{
				hKVSettings.GetString("coop_final_nextmap", next_mission_map, sizeof(next_mission_map), next_mission_map);//Force Next Campaign,Def Next Map
				//LogMessage("next mission map: %s",next_mission_map);
				hKVSettings.GetString("coop_final_nextname", next_mission_name, sizeof(next_mission_name), next_mission_map);
				//LogMessage("next mission name: %s",next_mission_name);
			}
		}
		else
		{
			if(hKVSettings.JumpToKey(g_sCurrentMap))
			{
				hKVSettings.GetString("coop_chapter_nextmap", next_mission_map, sizeof(next_mission_map), "none");//Force Next chapter
				hKVSettings.GetString("coop_chapter_nextname", next_mission_name, sizeof(next_mission_name), "none");
			}

			if (strcmp(next_mission_map, "none", false) != 0) g_bChangeAnotherChapter = true;

			//LogMessage("sm_l4d_mapchanger: Next stage: %s", next_mission_map);
		}
	}
	else if(g_iGameMode == LMM_GAMEMODE_VERSUS)
	{
		if(hKVSettings.JumpToKey(g_sCurrentMap))
		{
			if(g_bIsFinalMap)
			{
				hKVSettings.GetString("versus_final_nextmap", next_mission_map, sizeof(next_mission_map), "none");//Force Next Campaign,Def Next Map
				//LogMessage("next_mission map: %s",next_mission_map);
				hKVSettings.GetString("versus_final_nextname", next_mission_name, sizeof(next_mission_name), "none");
				//LogMessage("next mission name: %s",next_mission_name);
			}
			else
			{
				hKVSettings.GetString("versus_chapter_nextmap", next_mission_map, sizeof(next_mission_map), "none");//Force Next Campaign,Def Next Map
				hKVSettings.GetString("versus_chapter_nextname", next_mission_name, sizeof(next_mission_name), "none");

				if (strcmp(next_mission_map, "none", false) != 0) g_bChangeAnotherChapter = true;
			}
		}
	}
	else if(g_iGameMode == LMM_GAMEMODE_SURVIVAL)
	{
		if(hKVSettings.JumpToKey(g_sCurrentMap))
		{
			hKVSettings.GetString("survival_nextmap", next_mission_map, sizeof(next_mission_map), "none");
			hKVSettings.GetString("survival_nextname", next_mission_name, sizeof(next_mission_name), "none");
		}
	}
	else if(g_bL4D2Version && g_iGameMode == LMM_GAMEMODE_SCAVENGE)
	{
		if(hKVSettings.JumpToKey(g_sCurrentMap))
		{
			hKVSettings.GetString("scavenge_nextmap", next_mission_map, sizeof(next_mission_map), "none");
			hKVSettings.GetString("scavenge_nextname", next_mission_name, sizeof(next_mission_name), "none");
		}
	}
	delete hKVSettings;
		
	if (strcmp(next_mission_map, "none", false) != 0)
	{
		if (!IsMapValid(next_mission_map))
		{
			FormatEx(next_mission_name, sizeof(next_mission_name), "%s", next_mission_map);
			FormatEx(next_mission_type, sizeof(next_mission_type), "invalid map");
			next_mission_map = "none";
			return;
		}
		
		if(strcmp(next_mission_type, "none") == 0) FormatEx(next_mission_type, sizeof(next_mission_type), "next map set by data");
	}
	else
	{
		if(g_iGameMode == LMM_GAMEMODE_COOP)
		{
			if(g_bIsFinalMap)
			{
				if(strlen(next_mission_def_coop) > 0)
				{
					FormatEx(next_mission_name, sizeof(next_mission_name), "%s", next_mission_def_coop);
					FormatEx(next_mission_type, sizeof(next_mission_type), "default map");
					FormatEx(next_mission_map, sizeof next_mission_map, "%s", next_mission_def_coop);
				}
				else
				{
					FormatEx(next_mission_name, sizeof(next_mission_name), "none");
					FormatEx(next_mission_type, sizeof(next_mission_type), "none");
				}
			}
			else
			{
				if(strlen(coop_versus_nextlevel) > 0)
				{
					FormatEx(next_mission_type, sizeof(next_mission_type), "coop next level");
				}
				else
				{
					FormatEx(next_mission_type, sizeof(next_mission_type), "coop next level not found");
				}
			}
		}
		else if(g_iGameMode == LMM_GAMEMODE_VERSUS)
		{
			if(g_bIsFinalMap)
			{
				if(strlen(next_mission_def_versus) > 0)
				{
					FormatEx(next_mission_name, sizeof(next_mission_name), "%s", next_mission_def_versus);
					FormatEx(next_mission_type, sizeof(next_mission_type), "default map");
					FormatEx(next_mission_map, sizeof next_mission_map, "%s", next_mission_def_versus);
				}
				else
				{
					FormatEx(next_mission_name, sizeof(next_mission_name), "none");
					FormatEx(next_mission_type, sizeof(next_mission_type), "none");
				}
			}
			else
			{
				if(strlen(coop_versus_nextlevel) > 0)
				{
					FormatEx(next_mission_type, sizeof(next_mission_type), "versus next level");
				}
				else
				{
					FormatEx(next_mission_type, sizeof(next_mission_type), "versus next level not found");
				}
			}
		}
		else if(g_iGameMode == LMM_GAMEMODE_SURVIVAL)
		{
			if(strlen(next_mission_def_survival) > 0)
			{
				FormatEx(next_mission_name, sizeof(next_mission_name), "%s", next_mission_def_survival);
				FormatEx(next_mission_type, sizeof(next_mission_type), "default map");
				next_mission_map = next_mission_def_survival;
			}
			else
			{
				FormatEx(next_mission_name, sizeof(next_mission_name), "none");
				FormatEx(next_mission_type, sizeof(next_mission_type), "none");
			}
		}
		else if(g_bL4D2Version && g_iGameMode == LMM_GAMEMODE_SCAVENGE)
		{
			if(strlen(next_mission_def_survival) > 0)
			{
				FormatEx(next_mission_name, sizeof(next_mission_name), "%s", next_mission_def_scavenge);
				FormatEx(next_mission_type, sizeof(next_mission_type), "default map");
				next_mission_map = next_mission_def_scavenge;
			}
			else
			{
				FormatEx(next_mission_name, sizeof(next_mission_name), "none");
				FormatEx(next_mission_type, sizeof(next_mission_type), "none");
			}
		}
	}
}

void GameModeCheck()
{
	if(!g_bMapStarted) return; 

	int entity = CreateEntityByName("info_gamemode");
	if( IsValidEntity(entity) )
	{
		DispatchSpawn(entity);
		HookSingleEntityOutput(entity, "OnCoop", OnGamemode, true);
		HookSingleEntityOutput(entity, "OnSurvival", OnGamemode, true);
		HookSingleEntityOutput(entity, "OnVersus", OnGamemode, true);
		HookSingleEntityOutput(entity, "OnScavenge", OnGamemode, true);
		ActivateEntity(entity);
		AcceptEntityInput(entity, "PostSpawnActivate");
		if( IsValidEntity(entity) ) // Because sometimes "PostSpawnActivate" seems to kill the ent.
			RemoveEdict(entity); // Because multiple plugins creating at once, avoid too many duplicate ents in the same frame
	}
}

void OnGamemode(const char[] output, int caller, int activator, float delay)
{
	if( strcmp(output, "OnCoop") == 0 )
		g_iGameMode = LMM_GAMEMODE_COOP;
	else if( strcmp(output, "OnSurvival") == 0 )
		g_iGameMode = LMM_GAMEMODE_SURVIVAL;
	else if( strcmp(output, "OnVersus") == 0 )
		g_iGameMode = LMM_GAMEMODE_VERSUS;
	else if( strcmp(output, "OnScavenge") == 0 )
		g_iGameMode = LMM_GAMEMODE_SCAVENGE;
	else
		g_iGameMode = LMM_GAMEMODE_COOP;
}

bool InSecondHalfOfRound() {
    return view_as<bool>(GameRules_GetProp("m_bInSecondHalfOfRound"));
}

/**
 * -------------------------------ACS-------------------------------
 */

//-------------------------------Command-------------------------------

//Command that a player can use to vote/revote for a map/campaign
Action Cmd_MapVote(int client, int args) 
{
	if(client <= 0)
	{
		PrintToServer("You cannot vote for a map from the server console, use the in-game chat");
		return Plugin_Handled;
	}

	if(!g_bCVar_VotingEnabled) 
	{
		ReplyToCommand(client, "%T", "Voting is disable", client);
		return Plugin_Handled;
	}
	
	if(!OnFinaleOrScavengeMapOrSurvivalMap()) 
	{
		CPrintToChat(client, " %T", "Voting is not available", client);
		return Plugin_Handled;
	}
	
	//Open the vote menu for the client if they arent using the server console
	
	if (args < 1)
	{
		g_sClientFuzzyMatching[client][0] = '\0';
		VoteMenuDraw(client);
	}
	else
	{
		GetCmdArgString(g_sClientFuzzyMatching[client], sizeof(g_sClientFuzzyMatching[]));
		StringToLowerCase(g_sClientFuzzyMatching[client]);
		VoteMenuDraw(client, g_sClientFuzzyMatching[client]);
	}

	return Plugin_Handled;
}

//Command that a player can use to see the total votes for all maps/campaigns
Action Cmd_MapVotes(int client, int args) 
{
	static char localizedName[LEN_MISSION_NAME];

	if(!g_hCVar_VotingEnabled.BoolValue) {
		ReplyToCommand(client, "%T", "Voting is disable", client);
		return Plugin_Handled;
	}
	
	if(!OnFinaleOrScavengeMapOrSurvivalMap()) {
		CPrintToChat(client, "%T", "Voting is not available", client);
		return Plugin_Handled;
	}

	if(!hasVoted())
	{
		CPrintToChat(client, "%T", "No votes yet", client);
		return Plugin_Handled;
	}
			
	//Show message to all the players of the new vote winner
	if(g_bL4D2Version && g_iGameMode == LMM_GAMEMODE_SCAVENGE) {
		DisplayNextMapTo_Scavenge(client, false);
	}
	else if(g_iGameMode == LMM_GAMEMODE_SURVIVAL) {
		DisplayNextMapTo_Survival(client, false);
	}
	else {
		DisplayNextMapToCoopVS(client, false);
	}

	int iNumberOfOptions = GetNumOfMenuOption();
		
	//Loop through all maps and display the ones that have votes
	int[] iMapVotes = new int[iNumberOfOptions];
	
	for(int iOption = 0; iOption < iNumberOfOptions; iOption++)	{
		iMapVotes[iOption] = 0;
		
		//Tally votes for the current map
		for(int iPlayer = 1; iPlayer <= MaxClients; iPlayer++)
			if(g_iClientVote[iPlayer] == iOption)
				iMapVotes[iOption]++;
		
		//Display this particular map and its amount of votes it has to the client
		if(iMapVotes[iOption] > 0)	{
			if (g_bL4D2Version && g_iGameMode == LMM_GAMEMODE_SCAVENGE) {
				int missionIndex;
				int mapIndex = LMM_DecodeMapUniqueID(g_iGameMode, missionIndex, iOption);
				LMM_GetMapLocalizedDisplayName(g_iGameMode, missionIndex, mapIndex, localizedName, sizeof(localizedName), client);
				CPrintToChat(client, "{green}          %s: {olive}%d %T", localizedName, iMapVotes[iOption], "Votes", client);
			} else if (g_iGameMode == LMM_GAMEMODE_SURVIVAL) {
				int missionIndex;
				int mapIndex = LMM_DecodeMapUniqueID(g_iGameMode, missionIndex, iOption);
				LMM_GetMapLocalizedDisplayName(g_iGameMode, missionIndex, mapIndex, localizedName, sizeof(localizedName), client);
				CPrintToChat(client, "{green}          %s: {olive}%d %T", localizedName, iMapVotes[iOption], "Votes", client);
			} else {
				GetMissionDisplayTitleEx(iOption, localizedName, sizeof(localizedName), client);
				CPrintToChat(client, "{green}         %s: {olive}%d %t", localizedName, iMapVotes[iOption], "Votes", client);
			}
				
		}
	}

	return Plugin_Handled;
}

Action sm_fmc_force(int client, int args) 
{
	if(g_bIsFinalMap)
	{
		if (strcmp(next_mission_map, "none", false) != 0)
		{
			CreateChangeMapTimer(next_mission_map, 5.0);
			if(client == 0)
			{
				PrintToServer("Force to change next map: %s, name: %s, type: %s", next_mission_map, next_mission_name, next_mission_type);
				CPrintToChatAll("%t", "Server Forces to change next map", next_mission_map, next_mission_name);
			}
			else
			{
				CPrintToChatAll("%t", "Admin Forces to change next map", client, next_mission_map, next_mission_name);
			}
		}
		else
		{
			static char mapName[LEN_MAP_NAME];
			static char sDisplayTitle[LEN_MISSION_DISPLAYTITLE];
			int cycleIndex = 0;
			if (!NextMapFromRotation_CoopVS(cycleIndex))
				return Plugin_Handled;

			SM_GetFirstMapName(g_iGameMode, cycleIndex, mapName, sizeof(mapName));
			LMM_GetMissionDisplayTitle(g_iGameMode, cycleIndex, sDisplayTitle, sizeof(sDisplayTitle));
			CreateChangeMapTimer(mapName, 5.0);
			
			if(client == 0)
			{
				PrintToServer("Force to change next map: %s, mission: %s", mapName, sDisplayTitle);
				CPrintToChatAll("%t", "Server Forces to change next map", mapName, sDisplayTitle);
			}
			else
			{
				CPrintToChatAll("%t", "Admin Forces to change next map", client, mapName, sDisplayTitle);
			}
		}
	}
	else
	{
		if(g_bChangeAnotherChapter)
		{
			CreateChangeMapTimer(next_mission_map, 5.0);
			if(client == 0)
			{
				PrintToServer("Force to change next level: %s, name: %s, type: %s", next_mission_map, next_mission_name, next_mission_type);
				CPrintToChatAll("%t", "Server Forces to change next level", next_mission_map, next_mission_name);
			}
			else
			{
				CPrintToChatAll("%t", "Admin Forces to change next level", client, next_mission_map, next_mission_name);
			}

			return Plugin_Handled;
		}
		
		if(strlen(coop_versus_nextlevel) > 0)
		{
			CreateChangeMapTimer(coop_versus_nextlevel, WAIT_TIME_BEFORE_SWITCH_COOP_FAIL);

			if(client == 0)
			{
				PrintToServer("Force to change next level: %s, type: %s", coop_versus_nextlevel, next_mission_type);
				CPrintToChatAll("%t", "Server Forces to change next level (2)", coop_versus_nextlevel);
			}
			else
			{
				CPrintToChatAll("%t", "Admin Forces to change next level (2)", client, coop_versus_nextlevel);
			}
		}
		else
		{
			if(client == 0)
			{
				PrintToServer("Coop/Versus next level not found");
			}
			else
			{
				CPrintToChat(client, "%T", "Coop/Versus next level not found", client);
			}
		}
	}

	return Plugin_Handled;
}

//-------------------------------Left4Dhooks API Forward-------------------------------

public void L4D_OnFirstSurvivorLeftSafeArea_Post(int client)
{
	if(g_iGameMode == LMM_GAMEMODE_COOP || g_iGameMode == LMM_GAMEMODE_VERSUS)
	{
		if(g_iCVar_VotingWhen == 0)
		{
			VoteStart();
		}
	}
}

public void L4D2_OnEndVersusModeRound_Post() 
{
	if(g_bChangeAnotherChapter)
	{
		if(g_iGameMode == LMM_GAMEMODE_VERSUS && InSecondHalfOfRound())
		{
			ServerCommand("sm_nextmap %s", next_mission_map);
		}
	}
}

//-------------------------------Timer & Frame-------------------------------

void NextFrame_CoopChangeMap(float time)
{
	CheckMapForChangeCoopVS(time);
}

Action Timer_AdvertiseNextMap(Handle timer) {

	if (!OnFinaleOrScavengeMapOrSurvivalMap())
	{
		g_hAdvertiseNextMapTimer = null;
		return Plugin_Stop;
	}

	if(g_fCVar_NextMapAdInterval > 0.0 && g_iCVar_NextMapAdMode > 0)
	{
		DisplayNextMapToAll();
	}
	
	return Plugin_Continue;
}

//Timer to show the menu to the players if they have not voted yet
Action Timer_DisplayVoteAdToAll(Handle hTimer, any iData) 
{
	if(g_fCVar_VotingAdDelayTime == 0.0 || !OnFinaleOrScavengeMapOrSurvivalMap())
	{
		g_hDisplayVoteAdToAllTimer = null;
		return Plugin_Stop;
	}

	for(int client = 1;client <= MaxClients; client++) 
	{
		if( !g_bClientShownVoteAd[client] && !g_bClientVoted[client] &&
			IsClientInGame(client) && !IsFakeClient(client) )
		{
			g_sClientFuzzyMatching[client][0] = '\0';
			VoteMenuDraw(client);

			switch(g_iCVar_NextMapAdMode) 
			{
				case 0: continue;
				case 1: PrintHintText(client, "%T", "Map vote advertise", client, "!mapvote", "!mapvotes");
				case 2: CPrintToChat(client, "%T", "Map vote advertise (C)", client, "!mapvote", "!mapvotes");
			}
		}
	}
	
	return Plugin_Continue;
}

Action Timer_CheckEmptyServer(Handle timer, any param) {
	static int counter = 0;
	if (IsEmptyServer())
	{
		counter++;
		if (counter > 10) {	// Idle for 50s
			counter = 0;
			
			static char mapName[LEN_MAP_NAME];
			SM_GetFirstMapName(g_iGameMode, 0, mapName, sizeof(mapName));
			LogMessage("Empty server is running 3-rd map, switching to the first official map!");
			
			//ShutDownScriptedMode(); i guess we would need the signiture here :P
			#if defined _ondemand_maps_included
			if (g_bOnDemandAvailable)
			{
				OnDemand_ChangeLevel(mapName, "Empty server with 3-rd map");
			}
			else
			#endif
			{
				ForceChangeLevel(mapName, "Empty server with 3-rd map");
			}
			g_hCheckEmptyTimer = null;
			return Plugin_Stop;
		}

		return Plugin_Continue;
	}

	counter = 0;
	g_hCheckEmptyTimer = null;
	return Plugin_Stop;
}

Action Timer_StatsCrawlMsgStart(Handle timer)
{
	DisplayNextMapToAll();

	CPrintToChatAll("%t", "Campaign_Credit" );

	return Plugin_Continue;
}

//-------------------------------Menu-------------------------------

#define MMC_ITEM_LEN_INFO 16
#define MMC_ITEM_LEN_NAME 16
#define MMC_ITEM_IDONTCARE_TEXT "I dont care"
#define MMC_ITEM_ALLMAPS_TEXT "All maps"
#define MMC_ITEM_MISSION_TEXT "Mission"
#define MMC_ITEM_MAP_TEXT "Map"
bool ShowMissionChooser(int client, bool isMap, bool isVote, int prevLevelMenuPage=0, const char sFilterWord[256] = "") {
	if(client < 1 || IsClientInGame(client) == false || IsFakeClient(client) == true)
		return false;

	//Create the menu
	Menu chooser = new Menu(MissionChooserMenuHandler, MenuAction_Select | MenuAction_DisplayItem | MenuAction_End);

  	// Setup the title and "I dont care" option
	char sBuffer[64];
	if (isMap) 
	{
		if(strlen(sFilterWord) > 0)
		{
			chooser.SetTitle("%T", "Choose a Map (fuzzy matching)", client, sFilterWord);
		}
		else
		{
			chooser.SetTitle("%T", "Choose a Map", client);
			if (isVote) {
				FormatEx(sBuffer, sizeof(sBuffer), "%T", "I dont care", client);
				chooser.AddItem(MMC_ITEM_IDONTCARE_TEXT, sBuffer);
			}
			FormatEx(sBuffer, sizeof(sBuffer), "%T", "All maps" , client);
			chooser.AddItem(MMC_ITEM_ALLMAPS_TEXT, sBuffer);
		}
	} else {
		if(strlen(sFilterWord) > 0)
		{	
			chooser.SetTitle("%T", "Choose a Mission (fuzzy matching)", client, sFilterWord);
		}
		else
		{
			chooser.SetTitle("%T", "Choose a Mission", client);
			if (isVote) {
				FormatEx(sBuffer, sizeof(sBuffer), "%T", "I dont care", client);
				chooser.AddItem(MMC_ITEM_IDONTCARE_TEXT, sBuffer);
			}
		}
	}

	// Determine the map list shown in the menu
	int curCycleIndex = SM_GetCycleIndexFromMapName(g_iGameMode, g_sCurrentMap);  // -1 if not found
	//int cycledCount = SM_GetCycledMissionCount(g_iGameMode);
	int cycleIndices_maxlen = SM_GetMissionCount(g_iGameMode);
	int[] cycleIndices = new int[cycleIndices_maxlen];
	int cycleIndices_len = 0;
	static char mapName[LEN_MAP_NAME];
	int iMission;
	// Go through each mission, add valid options to int[] cycleIndices
	for(int cycleIndex = 0; cycleIndex < cycleIndices_maxlen; cycleIndex++) {
		if (isVote) {
			// Exclude the current map (g_hCVar_NextMapMenuExcludes)
			if (g_bCVar_NextMapMenuExcludes && curCycleIndex == cycleIndex) continue;
	
			if (g_iCVar_NextMapMenuOptions == 1) // 只保留官方地圖
			{
				iMission = SM_GetMissionIndex(g_iGameMode, cycleIndex);
				LMM_GetMissionName(g_iGameMode, iMission, mapName, sizeof(mapName));
				if(g_aOfficialMap.FindString(mapName) == -1) continue;
				//LogMessage("official mapName: %s (%d)", mapName, cycleIndex);
			}
			else if (g_iCVar_NextMapMenuOptions == 2) // 只保留非官方地圖
			{
				iMission = SM_GetMissionIndex(g_iGameMode, cycleIndex);
				LMM_GetMissionName(g_iGameMode, iMission, mapName, sizeof(mapName));
				if(g_aOfficialMap.FindString(mapName) > -1) continue;
				//LogMessage("custom mapName: %s (%d)", mapName, cycleIndex);
			}
			// Exclude maps with different types
			//if (g_iCVar_NextMapMenuOptions == 3 && (cycleIndex < cycledCount) != (curCycleIndex < cycledCount)) continue;
		}
		cycleIndices[cycleIndices_len] = cycleIndex;
		cycleIndices_len++;
	}

	if (isVote && g_iCVar_NextMapMenuOrder == 1) 
	{
		int iSwap, temp;
		for (int i = 0; i<cycleIndices_len; i++) {
			iSwap = i + GetRandomInt(0, cycleIndices_len-i-1);
			temp = cycleIndices[i];
			cycleIndices[i] = cycleIndices[iSwap];
			cycleIndices[iSwap] = temp;
		}
	}

	static char sInfo[16];
	static char slocalizedDisplayTitle[LEN_LOCALIZED_NAME];
	bool bHasMatch = false;
	StringMap smLoadedKeys = new StringMap();
	static char loadedMission[LEN_MISSION_NAME];
	static char loadedFirstMap[LEN_MAP_NAME];
	for (int i = 0; i < cycleIndices_len; i++) 
	{
		//LogMessage("cycleIndices[i]: %d", cycleIndices[i]);

		FormatEx(sInfo, sizeof sInfo, "%d", cycleIndices[i]);
		iMission = SM_GetMissionIndex(g_iGameMode, cycleIndices[i]);

		LMM_GetMissionName(g_iGameMode, iMission, loadedMission, sizeof(loadedMission));
		StringToLowerCase(loadedMission);
		smLoadedKeys.SetValue(loadedMission, 1);
		if (LMM_GetNumberOfMaps(g_iGameMode, iMission) > 0)
		{
			LMM_GetMapName(g_iGameMode, iMission, 0, loadedFirstMap, sizeof(loadedFirstMap));
			StringToLowerCase(loadedFirstMap);
			smLoadedKeys.SetValue(loadedFirstMap, 1);
		}

		// Display Title name (after translate)
		LMM_GetMissionLocalizedDisplayTitle(g_iGameMode, iMission, slocalizedDisplayTitle, sizeof(slocalizedDisplayTitle), client);	
		if(strlen(sFilterWord) > 0 && StrContains(slocalizedDisplayTitle, sFilterWord, false) == -1) continue;

		chooser.AddItem(sInfo, slocalizedDisplayTitle);
		bHasMatch = true;
	}

	#if defined _ondemand_maps_included
	if (!isMap && g_bOnDemandAvailable && (!isVote || g_iCVar_NextMapMenuOptions != 1))
	{
		ArrayList odSort = new ArrayList(ByteCountToCells(OD_MAX_DISPLAY_LEN));
		StringMap odTitleToIdx = new StringMap();
		static char odKey[OD_MAX_KEY_LEN];
		static char odDisplay[OD_MAX_DISPLAY_LEN];
		static char odUnique[OD_MAX_DISPLAY_LEN];
		static char odMission[OD_MAX_MISSION_LEN];
		static char odFirstMap[OD_MAX_MAP_LEN];
		static char odDummy[OD_MAX_DISPLAY_LEN];

		int odCount = OnDemand_GetCampaignCount();
		for (int campIdx = 0; campIdx < odCount; campIdx++)
		{
			if (!OnDemand_GetCampaignInfo(campIdx, odKey, sizeof(odKey), odDisplay, sizeof(odDisplay), odMission, sizeof(odMission)))
				continue;

			bool alreadyLoaded = false;
			if (odMission[0] != '\0')
			{
				StringToLowerCase(odMission);
				if (smLoadedKeys.ContainsKey(odMission))
					alreadyLoaded = true;
			}
			if (!alreadyLoaded && OnDemand_GetChapterCount(campIdx) > 0)
			{
				if (OnDemand_GetChapterInfo(campIdx, 0, odFirstMap, sizeof(odFirstMap), odDummy, sizeof(odDummy)))
				{
					StringToLowerCase(odFirstMap);
					if (smLoadedKeys.ContainsKey(odFirstMap))
						alreadyLoaded = true;
				}
			}
			if (alreadyLoaded) continue;

			if (strlen(sFilterWord) > 0 && StrContains(odDisplay, sFilterWord, false) == -1)
				continue;

			strcopy(odUnique, sizeof(odUnique), odDisplay);
			if (odTitleToIdx.ContainsKey(odUnique))
			{
				FormatEx(odUnique, sizeof(odUnique), "%s (%s)", odDisplay, odKey);
			}
			odSort.PushString(odUnique);
			odTitleToIdx.SetValue(odUnique, campIdx);
		}

		odSort.Sort(Sort_Ascending, Sort_String);
		for (int i = 0; i < odSort.Length; i++)
		{
			odSort.GetString(i, odUnique, sizeof(odUnique));
			int campIdx = -1;
			if (!odTitleToIdx.GetValue(odUnique, campIdx))
				continue;

			FormatEx(sInfo, sizeof(sInfo), "od:%d", campIdx);
			chooser.AddItem(sInfo, odUnique);
			bHasMatch = true;
		}
		delete odSort;
		delete odTitleToIdx;
	}
	#endif
	delete smLoadedKeys;

	if(strlen(sFilterWord) > 0 && !bHasMatch)
	{
		chooser.AddItem("-1", Translate(client, "%t", "No matching names found"), ITEMDRAW_DISABLED);
	}
	else
	{
		//Add an exit button
		chooser.ExitButton = true;
	}

	//And finally, show the menu to the client
	chooser.DisplayAt(client, prevLevelMenuPage, MENU_TIME_FOREVER);

	return true;	
}

int MissionChooserMenuHandler(Menu menu, MenuAction action, int client, int item) {
	if (action == MenuAction_End) {
		delete menu;
		return 0;
	}
	
	static char menuInfo[MMC_ITEM_LEN_INFO];
	static char menuName[MMC_ITEM_LEN_NAME];
	int cycleIndex, iMission;
	
	// Change the map to the selected item.
	if(action == MenuAction_Select)	
	{
		if (item < 0) { // Not a valid map option
			return 0;
		}

		// Find out the current menu mode
		menu.GetItem(item, menuInfo, sizeof(menuInfo), _, menuName, sizeof(menuName));
		if (StrEqual(menuInfo, MMC_ITEM_IDONTCARE_TEXT, false))
		{
			// "I dont care" is selected
			VoteMenuHandler(client, true, -1, -1);
			//PrintToServer("\"I dont care\" is selected");
			return 0;
		}
		 // "All map" is selected, prepare map list for all missions
		else if (StrEqual(menuInfo, MMC_ITEM_ALLMAPS_TEXT, false))
		{
			// "All map" is selected, prepare map list for all missions
			ShowMapChooser(client, true, -1, menu.Selection);
		}
		else 
		{
			if( (g_bL4D2Version && g_iGameMode == LMM_GAMEMODE_SCAVENGE) || g_iGameMode == LMM_GAMEMODE_SURVIVAL)
			{
				// A mission is selected, prepare a map list for the selected mission
				menu.GetItem(item, menuInfo, sizeof(menuInfo), _, menuName, sizeof(menuName));
				cycleIndex = StringToInt(menuInfo);

				ShowMapChooser(client, true, cycleIndex, menu.Selection);
			}
			else
			{
				// Voting for a mission
				menu.GetItem(item, menuInfo, sizeof(menuInfo), _, menuName, sizeof(menuName));
				#if defined _ondemand_maps_included
				if (strncmp(menuInfo, "od:", 3) == 0 && g_bOnDemandAvailable)
				{
					int campIdx = StringToInt(menuInfo[3]);
					iMission = LMM_GetNumberOfMissions(g_iGameMode) + campIdx;
					VoteMenuHandler(client, false, iMission, -1);
					return 0;
				}
				#endif
				cycleIndex = StringToInt(menuInfo);
				iMission = SM_GetMissionIndex(g_iGameMode, cycleIndex);
				VoteMenuHandler(client, false, iMission, -1);
			}
		}
	}
	
	return 0;
}

bool ShowMapChooser(int client, bool isVote, int cycleIndex, int prevLevelMenuPage) {
	if(client <= 0 || !IsClientInGame(client) || IsFakeClient(client))
		return false;
	
	static char menuInfo[MMC_ITEM_LEN_INFO];
	// Use menu info to store value of isVote and prevLevelMenuPage
	FormatEx(menuInfo, sizeof(menuInfo), "%d,%d", (isVote ? 1 : 0), prevLevelMenuPage);
	
	//Create the menu
	Menu chooser = CreateMenu(MapChooserMenuHandler, MenuAction_Select | MenuAction_DisplayItem | MenuAction_End | MenuAction_Cancel);
	
	if(strlen(g_sClientFuzzyMatching[client]) > 0)
	{
		chooser.SetTitle("%T", "Choose a Map (fuzzy matching)", client, g_sClientFuzzyMatching[client]);
	}
	else
	{
		chooser.SetTitle("%T", "Choose a Map", client);
	}
	
	static char menuName[MMC_ITEM_LEN_NAME];
	int missionIndex;
	if (cycleIndex < 0) {
		// Show all maps at once
		for (cycleIndex = 0; cycleIndex<SM_GetMissionCount(g_iGameMode); cycleIndex++) {
			missionIndex = SM_GetMissionIndex(g_iGameMode, cycleIndex);
			for (int mapIndex=0; mapIndex<LMM_GetNumberOfMaps(g_iGameMode, missionIndex); mapIndex++) {
				FormatEx(menuName, sizeof(menuName), "%d,%d", missionIndex, mapIndex);
				chooser.AddItem(menuInfo, menuName);
			}			
		}
	} else {
		missionIndex = SM_GetMissionIndex(g_iGameMode, cycleIndex);
		for (int mapIndex=0; mapIndex<LMM_GetNumberOfMaps(g_iGameMode, missionIndex); mapIndex++) {
			FormatEx(menuName, sizeof(menuName), "%d,%d", missionIndex, mapIndex);
			chooser.AddItem(menuInfo, menuName);
		}
	}
	
	//Add an exitBack button
	chooser.ExitBackButton = true;
	
	//And finally, show the menu to the client
	chooser.Display(client, MENU_TIME_FOREVER);
	
	//Play a sound to indicate that the user can vote on a map
	EmitSoundToClient(client, SOUND_NEW_VOTE_START);
	
	return true;	
}

int MapChooserMenuHandler(Menu menu, MenuAction action, int client, int item) {
	if (action == MenuAction_End) {
		delete menu;
		return 0;
	}
	
	static char menuInfo[MMC_ITEM_LEN_INFO];
	static char menuName[MMC_ITEM_LEN_NAME];
	static char localizedName[LEN_LOCALIZED_NAME];

	static char buffer_split[3][MMC_ITEM_LEN_NAME];
	
	if (action == MenuAction_Cancel) 
	{
		if (item == MenuCancel_ExitBack) 
		{
			// Open main menu
			menu.GetItem(0, menuInfo, sizeof(menuInfo));
			ExplodeString(menuInfo, ",", buffer_split, 3, MMC_ITEM_LEN_NAME);
			bool isVote = StringToInt(buffer_split[0]) == 1;
			int prevLevelMenuPage = StringToInt(buffer_split[1]);

			if(strlen(g_sClientFuzzyMatching[client]) > 0)
			{
				ShowMissionChooser(client, true, isVote, prevLevelMenuPage, g_sClientFuzzyMatching[client]);
			}
			else
			{
				ShowMissionChooser(client, true, isVote, prevLevelMenuPage);
			}
		}
	} else if (action == MenuAction_DisplayItem) {
		menu.GetItem(item, menuInfo, sizeof(menuInfo), _, menuName, sizeof(menuName));
		ExplodeString(menuName, ",", buffer_split, 3, MMC_ITEM_LEN_NAME);
		int missionIndex = StringToInt(buffer_split[0]);
		int mapIndex = StringToInt(buffer_split[1]);
		LMM_GetMapLocalizedDisplayName(g_iGameMode, missionIndex, mapIndex, localizedName, sizeof(localizedName), client);
		RedrawMenuItem(localizedName);
	} else if (action == MenuAction_Select)	{
		if (item < 0) { // Not a valid map option
			return 0;
		}
		
		if (IsVoteInProgress()) {
			ReplyToCommand(client, "%T", "Vote in Progress", client);
			return 0;
		}
		
		menu.GetItem(item, menuInfo, sizeof(menuInfo), _, menuName, sizeof(menuName));
		ExplodeString(menuName, ",", buffer_split, 3, MMC_ITEM_LEN_NAME);
		int missionIndex = StringToInt(buffer_split[0]);
		int mapIndex = StringToInt(buffer_split[1]);

		if (strncmp(menuInfo, "1", 1, false) == 0) {
			// Vote mode
			VoteMenuHandler(client, false, missionIndex, mapIndex);
		}
	}
	return 0;
}

void CreateChangeMapTimer(const char[] mapName, float delay = 5.0) {
	
	delete g_hChangeMapTimer;

	DataPack dp;
	g_hChangeMapTimer = CreateDataTimer(delay, Timer_ChangeMap, dp);
	dp.WriteString(mapName);

	if (g_hCreateChangeMapTimer.FunctionCount)
	{
		Call_StartForward(g_hCreateChangeMapTimer);
		Call_PushString(mapName);
		Call_PushFloat(delay);
		Call_Finish();
	}	
}

Action Timer_ChangeMap(Handle timer, DataPack dp) 
{
	g_hChangeMapTimer = null;

	static char mapName[LEN_MAP_NAME];
	
	dp.Reset();
	dp.ReadString(mapName, sizeof(mapName));
	
	ShutDownScriptedMode();
	#if defined _ondemand_maps_included
	if (g_bOnDemandAvailable)
	{
		OnDemand_ChangeLevel(mapName, "sm_l4d_mapchanger Result");
	}
	else
	#endif
	{
		ForceChangeLevel(mapName, "sm_l4d_mapchanger Result");
	}

	return Plugin_Continue;
}

/*======================================================================================
###############                   V O T E   M E N U                       ##############
======================================================================================*/


//Draw the menu for voting
void VoteMenuDraw(int client, const char sFilterWord[256] = "") {
	if(client < 1 || !IsClientInGame(client) || IsFakeClient(client))
		return;
	
	//Populate the menu with the maps in rotation for the corresponding game mode
	if( (g_bL4D2Version && g_iGameMode == LMM_GAMEMODE_SCAVENGE) || g_iGameMode == LMM_GAMEMODE_SURVIVAL) {
		ShowMissionChooser(client, true, true, _, sFilterWord);	// Choose maps
	} else {
		ShowMissionChooser(client, false, true, _, sFilterWord);	// Choose missions
	}
	
	g_bClientShownVoteAd[client] = true;
	//Play a sound to indicate that the user can vote on a map
	EmitSoundToClient(client, SOUND_NEW_VOTE_START);
}

//Handle the menu selection the client chose for voting
void VoteMenuHandler(int client, bool dontCare, int missionIndex, int mapIndex) {
	g_bClientVoted[client] = true;
	
	//Set the players current vote
	if(dontCare) {
		g_iClientVote[client] = -1;
	} else {
		if( (g_bL4D2Version && g_iGameMode == LMM_GAMEMODE_SCAVENGE) || g_iGameMode == LMM_GAMEMODE_SURVIVAL) {
			g_iClientVote[client] = LMM_GetMapUniqueID(g_iGameMode, missionIndex, mapIndex);
		} else {
			g_iClientVote[client] = missionIndex;
		}
	}
			
	//Check to see if theres a new winner to the vote
	SetTheCurrentVoteWinner();
		
	//Display the appropriate message to the voter
	static char localizedName[LEN_MISSION_NAME];
	if(dontCare) {
		PrintHintText(client, "%T", "You did not vote", client, "!mapvote");
	} else if( g_bL4D2Version && g_iGameMode == LMM_GAMEMODE_SCAVENGE ) {
		LMM_GetMapLocalizedDisplayName(g_iGameMode, missionIndex, mapIndex, localizedName, sizeof(localizedName), client);
		PrintHintText(client, "%T", "You voted for", client, localizedName, "!mapvote", "!mapvotes");
	} else if(g_iGameMode == LMM_GAMEMODE_SURVIVAL) {
		LMM_GetMapLocalizedDisplayName(g_iGameMode, missionIndex, mapIndex, localizedName, sizeof(localizedName), client);
		PrintHintText(client, "%T", "You voted for", client, localizedName, "!mapvote", "!mapvotes");
	} else {
		GetMissionDisplayTitleEx(missionIndex, localizedName, sizeof(localizedName), client);
		//LogMessage("You voted for: %s (%d)", localizedName, missionIndex);
		PrintHintText(client, "%T", "You voted for", client, localizedName, "!mapvote", "!mapvotes");
	}
}

/*======================================================================================
#########       M I S C E L L A N E O U S   V O T E   F U N C T I O N S        #########
======================================================================================*/
int GetNumOfMenuOption() {
	if( g_bL4D2Version && g_iGameMode == LMM_GAMEMODE_SCAVENGE )
		return LMM_GetMapUniqueIDCount(g_iGameMode);
	else if(g_iGameMode == LMM_GAMEMODE_SURVIVAL)
		return LMM_GetMapUniqueIDCount(g_iGameMode);
	else
	{
		int baseCount = LMM_GetNumberOfMissions(g_iGameMode);
		#if defined _ondemand_maps_included
		if (g_bOnDemandAvailable)
			baseCount += OnDemand_GetCampaignCount();
		#endif
		return baseCount;
	}
}

bool hasVoted() {
	return g_iWinningMapVotes > 0;
}

// Find the campaigns with the highest number of votes
// g_iWinningMapIndices will contain an array of campaign indices
// The length is indicated by g_iWinningMapIndices_Len,
// -1 means no one has voted yet
void findVoteWinner() {
	int iNumberOfOptions = GetNumOfMenuOption();
	int[] iMapVotes = new int[iNumberOfOptions];

	g_iWinningMapVotes = 0;

	//Loop through all options and get the highest voted option
	for(int iOption = 0; iOption < iNumberOfOptions; iOption++) {
		iMapVotes[iOption] = 0;

		//Tally votes for the current option
		for(int iPlayer = 1; iPlayer <= MaxClients; iPlayer++)
			if(g_iClientVote[iPlayer] == iOption)
				iMapVotes[iOption]++;
		
		//Check if the current option has more votes than the currently highest voted option
		if(iMapVotes[iOption] > g_iWinningMapVotes) {
			g_iWinningMapVotes = iMapVotes[iOption];
		}
	}
	
	// Clear previous results
	g_iWinningMapIndices_Len = 0;
	int size = sizeof(g_iWinningMapIndices);
	for (int i=0; i < size; i++) {
		g_iWinningMapIndices[i] = 0;
	}
	
	if (g_iWinningMapVotes == 0)
		return;	// No one voted yet

	for(int iOption = 0; iOption < iNumberOfOptions; iOption++) {
		if (iMapVotes[iOption] == g_iWinningMapVotes) {
			g_iWinningMapIndices[g_iWinningMapIndices_Len] = iOption;
			g_iWinningMapIndices_Len++;
		}
	}
}

//Resets all the votes for every player
void ResetAllVotes() {
	for(int client = 1; client <= MaxClients; client++) {
		g_bClientVoted[client] = false;
		g_iClientVote[client] = -1;
		
		//Reset so that the player can see the advertisement
		g_bClientShownVoteAd[client] = false;
	}

	//Reset the winning map to NULL
	g_iWinningMapVotes = 0;
	g_iWinningMapIndices_Len = 0;
	for (int i = 0; i< sizeof(g_iWinningMapIndices); i++) {
		g_iWinningMapIndices[i] = 0;
	}
}

//-------------------------------A C S   C H A N G E   M A P -------------------------------

bool IsEmptyServer(int exclude = 0) {
	if (!g_bCVar_PreventEmptyServer)
		return false;	// Feature disabled
		
	for (int client = 1; client <= MaxClients; client++) {
		if (client == exclude) continue;

		if(IsClientConnected(client) && !IsFakeClient(client))
		{
			if(IsClientInGame(client))
			{
				return false;
			}
			else
			{
				// 幽靈人口: 有client, IsClientConnected: true, IsClientInGame: false, userid: -1
				// 幽靈人口常發生於換圖時離線，踢不掉，status看不到
				int userid = GetClientUserId(client);
				if(userid > 0) return false;
			}
		}
	}

	int missionIndex;
	LMM_FindMapIndexByName(g_iGameMode, missionIndex, g_sCurrentMap);
	
	for (int cycleIndex=0; cycleIndex<SM_GetCycledMissionCount(g_iGameMode); cycleIndex++) {
		if (SM_GetMissionIndex(g_iGameMode, cycleIndex) == missionIndex)
			return false;	// Current map/mission is in cycle
	}

	// Current map/mission is not in cycle
	return true;
}

//Check to see if the current map is a finale, and if so, switch to the next campaign
void CheckMapForChangeCoopVS(float time) 
{
	if(g_bIsChangeingMap) return;
	
	static char mapName[LEN_MAP_NAME];
	static char localizedName[LEN_LOCALIZED_NAME];

	//有投票的地圖
	if(g_bCVar_VotingEnabled && hasVoted())
	{
		int winningMapIndex = GetRandomInt(0, g_iWinningMapIndices_Len-1);
		winningMapIndex = g_iWinningMapIndices[winningMapIndex];
		int lmmMissionCount = LMM_GetNumberOfMissions(g_iGameMode);
		#if defined _ondemand_maps_included
		if (g_bOnDemandAvailable && winningMapIndex >= lmmMissionCount)
		{
			int campIdx = winningMapIndex - lmmMissionCount;
			static char odDummy[OD_MAX_DISPLAY_LEN];
			if (OnDemand_GetChapterInfo(campIdx, 0, mapName, sizeof(mapName), odDummy, sizeof(odDummy)) && mapName[0] != '\0')
			{
				for (int client = 1; client <= MaxClients; client++) {
					if (IsClientInGame(client) && !IsFakeClient(client)) {
						GetMissionDisplayTitleEx(winningMapIndex, localizedName, sizeof(localizedName), client);
						CPrintToChat(client, "%T", "Switching to the vote winner", client, localizedName);
					}
				}
				CreateChangeMapTimer(mapName, time);
				g_bIsChangeingMap = true;
			}
			else
			{
				LogError("Error: On-demand campaign index %d has no valid start map.", campIdx);
			}
			return;
		}
		#endif
		LMM_GetMapName(g_iGameMode, winningMapIndex, 0, mapName, sizeof(mapName));
		if(IsMapValid(mapName)) {
			for (int client = 1; client <= MaxClients; client++) {
				if (IsClientInGame(client) && !IsFakeClient(client)) {
					LMM_GetMissionLocalizedDisplayTitle(g_iGameMode, winningMapIndex, localizedName, sizeof(localizedName), client);
					CPrintToChat(client, "%T", "Switching to the vote winner", client, localizedName);
				}
			}
			
			CreateChangeMapTimer(mapName, time);
			g_bIsChangeingMap = true;
		}
		else
		{
			LogError("Error: %s is an invalid map name, attempting normal map rotation.", mapName);
		}

		return;
	}

	// 沒人投票　=> data/sm_l4d_mapchanger.txt 已經定義下一張地圖 或 sm_l4d_fmc_def_coop指令預設的地圖
	if (strcmp(next_mission_map, "none", false) != 0)
	{
		if(TranslationPhraseExists(next_mission_name))
		{
			CPrintToChatAll("%t", "Switching campaign to (T)", next_mission_name);
		}
		else
		{
			CPrintToChatAll("%t", "Switching campaign to", next_mission_name);
		}

		CreateChangeMapTimer(next_mission_map, time);
		g_bIsChangeingMap = true;

		return;
	}

	// 查找每一個mission最後一關，如果跟現在的匹配代表是最後一關，依照configs\sm_l4d_mapchanger.coop.txt順序決定下一張地圖
	for(int cycleIndex = 0; cycleIndex < SM_GetMissionCount(g_iGameMode); cycleIndex++)
	{
		SM_GetLastMapName(g_iGameMode, cycleIndex, mapName, sizeof(mapName));
		if(StrEqual(g_sCurrentMap, mapName, false)) 
		{
			//If no map was chosen in the vote, then go with the automatic map rotation
			
			if(cycleIndex >= SM_GetCycledMissionCount(g_iGameMode) - 1)	//Check to see if it reaches/exceed the end of official map list
				cycleIndex = 0;					//If so, start the array over by setting to -1 + 1 = 0
			else
				cycleIndex++;
				
			SM_GetFirstMapName(g_iGameMode, cycleIndex, mapName, sizeof(mapName));
			int iMission = SM_GetMissionIndex(g_iGameMode, cycleIndex);
			if(IsMapValid(mapName)) {
				for (int client = 1; client <= MaxClients; client++) {
					if (IsClientInGame(client) && !IsFakeClient(client)) {
						LMM_GetMissionLocalizedDisplayTitle(g_iGameMode, iMission, localizedName, sizeof(localizedName), client);
						CPrintToChat(client, "%T", "Switching campaign to", client, localizedName);
					}
				}
				
				CreateChangeMapTimer(mapName);
				g_bIsChangeingMap = true;
			}
			else
			{
				LogError("Error: %s is an invalid map name, unable to switch map.", mapName);
			}

			return;
		}
	}

	// 自定義的最終章關卡，依照configs\sm_l4d_mapchanger.coop.txt順序決定下一張地圖
	// 三方圖則切換到官方第一張
	if(g_bIsFinalMap)
	{
		int cycleIndex = 0;
		if (!NextMapFromRotation_CoopVS(cycleIndex))
			return;

		SM_GetFirstMapName(g_iGameMode, cycleIndex, mapName, sizeof(mapName));
		int iMission = SM_GetMissionIndex(g_iGameMode, cycleIndex);
		if(IsMapValid(mapName)) {
			for (int client = 1; client <= MaxClients; client++) {
				if (IsClientInGame(client) && !IsFakeClient(client)) {
					LMM_GetMissionLocalizedDisplayTitle(g_iGameMode, iMission, localizedName, sizeof(localizedName), client);
					CPrintToChat(client, "%T", "Switching campaign to", client, localizedName);
				}
			}
			
			CreateChangeMapTimer(mapName);
			g_bIsChangeingMap = true;
		}
		else
		{
			LogError("Error: %s is an invalid map name, unable to switch map.", mapName);
		}
	}
}

//Change to the next scavenge map
void ChangeScavengeMap() 
{
	static char mapName[LEN_MAP_NAME];
	static char localizedName[LEN_LOCALIZED_NAME];
	int cycleCount = SM_GetMissionCount(g_iGameMode);

	//有投票的地圖
	if(g_bCVar_VotingEnabled && hasVoted()) {
		int winningMapIndex = GetRandomInt(0, g_iWinningMapIndices_Len-1);
		winningMapIndex = g_iWinningMapIndices[winningMapIndex];
		int missionIndex;
		int mapIndex = LMM_DecodeMapUniqueID(g_iGameMode, missionIndex, winningMapIndex);
		LMM_GetMapName(g_iGameMode, missionIndex, mapIndex, mapName, sizeof(mapName));
		if(IsMapValid(mapName)) {
			for (int client = 1; client <= MaxClients; client++) {
				if (IsClientInGame(client) && !IsFakeClient(client)) {
					LMM_GetMapLocalizedDisplayName(g_iGameMode, missionIndex, mapIndex, localizedName, sizeof(localizedName), client);
					CPrintToChat(client, "%T", "Switching to the vote winner", client, localizedName);
				}
			}
			
			CreateChangeMapTimer(mapName, ChDelayScavengeValue);
		}
		else
		{
			LogError("Error: %s is an invalid map name, attempting normal map rotation.", mapName);
		}
		
		return;
	}
	
	// 沒人投票　=> data/sm_l4d_mapchanger.txt 已經定義下一張地圖 或 sm_l4d_fmc_def_scavenge指令預設的地圖
	if (strcmp(next_mission_map, "none", false) != 0)
	{
		if(TranslationPhraseExists(next_mission_name))
		{
			CPrintToChatAll("%t", "Switching map to (T)", next_mission_name);
		}
		else
		{
			CPrintToChatAll("%t", "Switching map to", next_mission_name);
		}

		CreateChangeMapTimer(next_mission_map, ChDelayScavengeValue);

		return;
	}
	
	//查找每一個mission，如果跟現在的匹配代表是清道夫地圖，依照configs\sm_l4d_mapchanger.scavenge.txt順序決定下一張地圖
	for(int cycleIndex = 0; cycleIndex < cycleCount; cycleIndex++)	
	{
		int missionIndex = SM_GetMissionIndex(g_iGameMode, cycleIndex);
		int mapCount = LMM_GetNumberOfMaps(g_iGameMode, missionIndex);
		for (int mapIndex = 0; mapIndex<mapCount; mapIndex++) 
		{
			LMM_GetMapName(g_iGameMode, missionIndex, mapIndex, mapName, sizeof(mapName));

			if(StrEqual(g_sCurrentMap, mapName, false)) {
				// Check to see if its the end of the array
				// If so, start the array over
				if (mapIndex == mapCount - 1) {	// Last map of a mission
					mapIndex = 0;	// Switch to the first map of the next mission
							
					if (cycleIndex == SM_GetCycledMissionCount(g_iGameMode) - 1) {	// End of mission cycle
						cycleIndex = 0;
					} else {
						cycleIndex++;
					}
					// Find out the new cycleIndex
					missionIndex = SM_GetMissionIndex(g_iGameMode, cycleIndex);
				} else {
					mapIndex++;		// Move to next map
				}
				
				LMM_GetMapName(g_iGameMode, missionIndex, mapIndex, mapName, sizeof(mapName));
				//Make sure the map is valid before changing and displaying the message
				if(IsMapValid(mapName)) {
					for (int client = 1; client <= MaxClients; client++) {
						if (IsClientInGame(client) && !IsFakeClient(client)) {
							LMM_GetMapLocalizedDisplayName(g_iGameMode, missionIndex, mapIndex, localizedName, sizeof(localizedName), client);
							CPrintToChat(client, "%T", "Switching map to", client, localizedName);
						}
					}	

					CreateChangeMapTimer(mapName, ChDelayScavengeValue);
				}
				else
				{
					LogError("Error: %s is an invalid map name, unable to switch map.", mapName);
				}

				return;
			}
		}
	}
}

//Change to the next survival map
void ChangeSurvivalMap() 
{
	static char mapName[LEN_MAP_NAME];
	static char localizedName[LEN_LOCALIZED_NAME];
	int cycleCount = SM_GetMissionCount(g_iGameMode);

	//有投票的地圖
	if(g_bCVar_VotingEnabled && hasVoted()) 
	{
		int winningMapIndex = GetRandomInt(0, g_iWinningMapIndices_Len-1);
		winningMapIndex = g_iWinningMapIndices[winningMapIndex];
		int missionIndex;
		int mapIndex = LMM_DecodeMapUniqueID(g_iGameMode, missionIndex, winningMapIndex);
		LMM_GetMapName(g_iGameMode, missionIndex, mapIndex, mapName, sizeof(mapName));
		if(IsMapValid(mapName)) 
		{
			for (int client = 1; client <= MaxClients; client++) {
				if (IsClientInGame(client) && !IsFakeClient(client)) {
					LMM_GetMapLocalizedDisplayName(g_iGameMode, missionIndex, mapIndex, localizedName, sizeof(localizedName), client);
					CPrintToChat(client, "%T", "Switching to the vote winner", client, localizedName);
				}
			}
			
			CreateChangeMapTimer(mapName, ChDelaySurvivalValue);
		}
		else
		{
			LogError("Error: %s is an invalid map name, attempting normal map rotation.", mapName);
		}

		return;
	}

	// 沒人投票　=> data/sm_l4d_mapchanger.txt 已經定義下一張地圖 或 sm_l4d_fmc_def_survival指令預設的地圖
	if (strcmp(next_mission_map, "none", false) != 0)
	{
		if(TranslationPhraseExists(next_mission_name))
		{
			CPrintToChatAll("%t", "Switching map to (T)", next_mission_name);
		}
		else
		{
			CPrintToChatAll("%t", "Switching map to", next_mission_name);
		}
		
		CreateChangeMapTimer(next_mission_map, ChDelaySurvivalValue);

		return;
	}

	//查找每一個mission，如果跟現在的匹配代表是生存地圖，依照configs\sm_l4d_mapchanger.survival.txt順序決定下一張地圖
	for(int cycleIndex = 0; cycleIndex < cycleCount; cycleIndex++)
	{
		int missionIndex = SM_GetMissionIndex(g_iGameMode, cycleIndex);
		int mapCount = LMM_GetNumberOfMaps(g_iGameMode, missionIndex);
		for (int mapIndex = 0; mapIndex<mapCount; mapIndex++) {
			LMM_GetMapName(g_iGameMode, missionIndex, mapIndex, mapName, sizeof(mapName));

			if(StrEqual(g_sCurrentMap, mapName, false)) {
				// Check to see if its the end of the array
				// If so, start the array over
				if (mapIndex == mapCount - 1) {	// Last map of a mission
					mapIndex = 0;	// Switch to the first map of the next mission
							
					if (cycleIndex == SM_GetCycledMissionCount(g_iGameMode) - 1) {	// End of mission cycle
						cycleIndex = 0;
					} else {
						cycleIndex++;
					}
					// Find out the new cycleIndex
					missionIndex = SM_GetMissionIndex(g_iGameMode, cycleIndex);
				} else {
					mapIndex++;		// Move to next map
				}
				
				LMM_GetMapName(g_iGameMode, missionIndex, mapIndex, mapName, sizeof(mapName));
				//Make sure the map is valid before changing and displaying the message
				if(IsMapValid(mapName)) {
					for (int client = 1; client <= MaxClients; client++) {
						if (IsClientInGame(client) && !IsFakeClient(client)) {
							LMM_GetMapLocalizedDisplayName(g_iGameMode, missionIndex, mapIndex, localizedName, sizeof(localizedName), client);
							CPrintToChat(client, "%T", "Switching map to", client, localizedName);
						}
					}	

					CreateChangeMapTimer(mapName, ChDelaySurvivalValue);

					return;
				}
				else
				{
					LogError("Error: %s is an invalid map name, unable to switch map.", mapName);
				}

				return;
			}
		}
	}
}

/*=========================================================
#########       Mission Cycle Data Storage        #########
=========================================================*/
#define LEN_CFG_LINE 256
#define LEN_CFG_SEGMENT 128
#define CHAR_CustomMap_SEPARATOR "// 3-rd maps(Do not delete/modify this line!) 三方圖列表(勿刪除或修改此行)!"

ArrayList g_hInt_MapIndexes[COUNT_LMM_GAMEMODE];
int g_int_OfficialCyclingCount[COUNT_LMM_GAMEMODE];
ArrayList g_hStr_MyCoopFinales;

void SM_InitLists() {
	for (int gamemode=0; gamemode<COUNT_LMM_GAMEMODE; gamemode++) {
		g_hInt_MapIndexes[gamemode] = new ArrayList(1);
		g_int_OfficialCyclingCount[gamemode] = 0;
	}

	g_hStr_MyCoopFinales = new ArrayList(LEN_MAP_NAME);

	g_aOfficialMap = new ArrayList(ByteCountToCells(8));
	
	if(g_bL4D2Version)
	{
		g_aOfficialMap.PushString("L4D2C1");
		g_aOfficialMap.PushString("L4D2C2");
		g_aOfficialMap.PushString("L4D2C3");
		g_aOfficialMap.PushString("L4D2C4");
		g_aOfficialMap.PushString("L4D2C5");
		g_aOfficialMap.PushString("L4D2C6");
		g_aOfficialMap.PushString("L4D2C7");
		g_aOfficialMap.PushString("L4D2C8");
		g_aOfficialMap.PushString("L4D2C9");
		g_aOfficialMap.PushString("L4D2C10");
		g_aOfficialMap.PushString("L4D2C11");
		g_aOfficialMap.PushString("L4D2C12");
		g_aOfficialMap.PushString("L4D2C13");
		g_aOfficialMap.PushString("L4D2C14");
	}
	else
	{
		g_aOfficialMap.PushString("Hospital");
		g_aOfficialMap.PushString("Garage");
		g_aOfficialMap.PushString("SmallTown");
		g_aOfficialMap.PushString("Airport");
		g_aOfficialMap.PushString("Farm");
		g_aOfficialMap.PushString("River");
		g_aOfficialMap.PushString("Lighthouse");
	}
}

void SM_FreeLists() {
	for (int gamemode=0; gamemode<COUNT_LMM_GAMEMODE; gamemode++) {
		delete g_hInt_MapIndexes[gamemode];
	}

	delete g_hStr_MyCoopFinales;
}

ArrayList SM_GetMissionIndexList(LMM_GAMEMODE gamemode) {
	return g_hInt_MapIndexes[view_as<int>(gamemode)];
}

void SM_SetOfficialCyclingCount(LMM_GAMEMODE gamemode, int count) {
	g_int_OfficialCyclingCount[view_as<int>(gamemode)] = count;
}

// Used by the ACS
int SM_GetCycledMissionCount(LMM_GAMEMODE gamemode) {
	return g_int_OfficialCyclingCount[view_as<int>(gamemode)];
}

int SM_GetMissionCount(LMM_GAMEMODE gamemode){
	return SM_GetMissionIndexList(gamemode).Length;
}

int SM_GetMissionIndex(LMM_GAMEMODE gamemode, int cycleIndex) {
	ArrayList missionIndexList = SM_GetMissionIndexList(gamemode);
	if (missionIndexList == null) {
		return -1;
	}

	return missionIndexList.Get(cycleIndex);
}

int SM_GetCycleIndex(LMM_GAMEMODE gamemode, int missionIndex) {
	ArrayList missionIndexList = SM_GetMissionIndexList(gamemode);
	if (missionIndexList == null) {
		return -1;
	}

	return missionIndexList.FindValue(missionIndex);
}

int SM_GetFirstMapName(LMM_GAMEMODE gamemode, int cycleIndex, char[] mapname, int length){
	return LMM_GetMapName(gamemode, SM_GetMissionIndex(gamemode, cycleIndex), 0, mapname, length);
}

int SM_GetLastMapName(LMM_GAMEMODE gamemode, int cycleIndex, char[] mapname, int length){
	int iMission = SM_GetMissionIndex(gamemode, cycleIndex);
	int mapCount = LMM_GetNumberOfMaps(gamemode, iMission);
	return LMM_GetMapName(gamemode, iMission, mapCount-1, mapname, length);
}

int SM_GetCycleIndexFromMapName(LMM_GAMEMODE gamemode, const char[] mapname) {
  int missionIndex = -1;
  int mapIndex = LMM_FindMapIndexByName(gamemode, missionIndex, mapname);
  if (mapIndex == -1)
    return -1;

  return SM_GetCycleIndex(gamemode, missionIndex);
}

/*====================================================
#########       Mission Cycle Parsing        #########
====================================================*/
// Get the path of the mission cycle file, max length of char[] path = PLATFORM_MAX_PATH
// Return the actual length of the path, -1 if failed
int GetMissionCycleFilePath(LMM_GAMEMODE gamemode, char[] path) 
{
	if(g_bL4D2Version)
	{
		switch (gamemode) {
			case LMM_GAMEMODE_COOP: {
				return BuildPath(Path_SM, path, PLATFORM_MAX_PATH, "configs/sm_l4d_mapchanger.coop.txt");
			}
			case LMM_GAMEMODE_VERSUS: {
				return BuildPath(Path_SM, path, PLATFORM_MAX_PATH, "configs/sm_l4d_mapchanger.versus.txt");
			}
			case LMM_GAMEMODE_SCAVENGE: {
				return BuildPath(Path_SM, path, PLATFORM_MAX_PATH, "configs/sm_l4d_mapchanger.scavenge.txt");
			}
			case LMM_GAMEMODE_SURVIVAL: {
				return BuildPath(Path_SM, path, PLATFORM_MAX_PATH, "configs/sm_l4d_mapchanger.survival.txt");
			}
			default: {
				return -1;
			}
		}
	}
	else
	{
		switch (gamemode) {
			case LMM_GAMEMODE_COOP: {
				return BuildPath(Path_SM, path, PLATFORM_MAX_PATH, "configs/sm_l4d_mapchanger.coop.txt");
			}
			case LMM_GAMEMODE_VERSUS: {
				return BuildPath(Path_SM, path, PLATFORM_MAX_PATH, "configs/sm_l4d_mapchanger.versus.txt");
			}
			case LMM_GAMEMODE_SURVIVAL: {
				return BuildPath(Path_SM, path, PLATFORM_MAX_PATH, "configs/sm_l4d_mapchanger.survival.txt");
			}
			default: {
				return -1;
			}
		}
	}
}

bool HasMissionCycleFile(LMM_GAMEMODE gamemode) {
	char path[PLATFORM_MAX_PATH];
	if (GetMissionCycleFilePath(gamemode, path) == -1)
		return false;

	return FileExists(path);
}

File OpenMissionCycleFile(LMM_GAMEMODE gamemode, const char[] mode) {
	char path[PLATFORM_MAX_PATH];
	if (GetMissionCycleFilePath(gamemode, path) == -1)
		return null;
	
	return OpenFile(path, mode);
}

void PopulateDefaultMissionCycle(LMM_GAMEMODE gamemode, File missionCycleFile) 
{
	if(g_bL4D2Version)
	{
		switch (gamemode) {
			case LMM_GAMEMODE_COOP, LMM_GAMEMODE_VERSUS: {
				missionCycleFile.WriteLine("L4D2C1");
				missionCycleFile.WriteLine("L4D2C2");
				missionCycleFile.WriteLine("L4D2C3");
				missionCycleFile.WriteLine("L4D2C4");
				missionCycleFile.WriteLine("L4D2C5");
				missionCycleFile.WriteLine("L4D2C6");
				missionCycleFile.WriteLine("L4D2C7");
				missionCycleFile.WriteLine("L4D2C8");
				missionCycleFile.WriteLine("L4D2C9");
				missionCycleFile.WriteLine("L4D2C10");
				missionCycleFile.WriteLine("L4D2C11");
				missionCycleFile.WriteLine("L4D2C12");
				missionCycleFile.WriteLine("L4D2C13");
				missionCycleFile.WriteLine("L4D2C14");
			}
			case LMM_GAMEMODE_SCAVENGE: {
				missionCycleFile.WriteLine("L4D2C1");
				missionCycleFile.WriteLine("L4D2C2");
				missionCycleFile.WriteLine("L4D2C3");
				missionCycleFile.WriteLine("L4D2C4");
				missionCycleFile.WriteLine("L4D2C5");
				missionCycleFile.WriteLine("L4D2C6");
				missionCycleFile.WriteLine("L4D2C7");
				missionCycleFile.WriteLine("L4D2C8");
				missionCycleFile.WriteLine("L4D2C9");
				missionCycleFile.WriteLine("L4D2C10");
				missionCycleFile.WriteLine("L4D2C11");
				missionCycleFile.WriteLine("L4D2C12");
				missionCycleFile.WriteLine("L4D2C14");
			}
			case LMM_GAMEMODE_SURVIVAL: {
				missionCycleFile.WriteLine("L4D2C1");
				missionCycleFile.WriteLine("L4D2C2");
				missionCycleFile.WriteLine("L4D2C3");
				missionCycleFile.WriteLine("L4D2C4");
				missionCycleFile.WriteLine("L4D2C5");
				missionCycleFile.WriteLine("L4D2C6");
				missionCycleFile.WriteLine("L4D2C7");
				missionCycleFile.WriteLine("L4D2C8");
				missionCycleFile.WriteLine("L4D2C9");
				missionCycleFile.WriteLine("L4D2C10");
				missionCycleFile.WriteLine("L4D2C11");
				missionCycleFile.WriteLine("L4D2C12");
				missionCycleFile.WriteLine("L4D2C13");
				missionCycleFile.WriteLine("L4D2C14");
			}
		}
	}
	else
	{
		switch (gamemode) {
			case LMM_GAMEMODE_COOP, LMM_GAMEMODE_VERSUS: {
				missionCycleFile.WriteLine("Hospital");
				missionCycleFile.WriteLine("Garage");
				missionCycleFile.WriteLine("SmallTown");
				missionCycleFile.WriteLine("Airport");
				missionCycleFile.WriteLine("Farm");
				missionCycleFile.WriteLine("River");
			}
			case LMM_GAMEMODE_SURVIVAL: {
				missionCycleFile.WriteLine("Hospital");
				missionCycleFile.WriteLine("Garage");
				missionCycleFile.WriteLine("SmallTown");
				missionCycleFile.WriteLine("Airport");
				missionCycleFile.WriteLine("Farm");
				missionCycleFile.WriteLine("River");
				missionCycleFile.WriteLine("Lighthouse");
			}
		}
	}
}

void LoadMissionList(LMM_GAMEMODE gamemode) {
	ArrayList missionIndexList = SM_GetMissionIndexList(gamemode);

	static char buffer[LEN_CFG_LINE];
	File missionCycleFile;
	static char missionName[LEN_MISSION_NAME];
	static char gamemodeName[LEN_GAMEMODE_NAME];
	LMM_GamemodeToString(gamemode, gamemodeName, sizeof(gamemodeName));
	
	// Create default mission cycle file if not existed yet
	if (!HasMissionCycleFile(gamemode)){
		missionCycleFile = OpenMissionCycleFile(gamemode, "w+");
		missionCycleFile.WriteLine("// Mission Name List (see txt files in missions.cache folder)");
		missionCycleFile.WriteLine("// Automatic parsing of custom maps vpk files - no need to add mission names manually");
		missionCycleFile.WriteLine("// 地圖Mission Name列表 (Mission Name可以從missions.cache資料夾內查看)");
		missionCycleFile.WriteLine("// 此插件會自動新增三方圖的Mission Name，無須手動新增");
		PopulateDefaultMissionCycle(gamemode, missionCycleFile);
		missionCycleFile.WriteLine(CHAR_CustomMap_SEPARATOR);
		delete missionCycleFile;
	}
	
	missionCycleFile = OpenMissionCycleFile(gamemode, "r");
	missionCycleFile.ReadLine(buffer, sizeof(buffer));
	bool bSetOfficialCyclingCount = false;
	while(!missionCycleFile.EndOfFile() && missionCycleFile.ReadLine(buffer, sizeof(buffer))) 
	{
		ReplaceString(buffer, sizeof(buffer), "\n", "");
		TrimString(buffer);
		if (strlen(buffer) <= 0)
		{
			// Ignore
		}
		else if(strncmp(buffer, "//", 2, false) == 0)
		{
			if (!bSetOfficialCyclingCount && StrContains(buffer, CHAR_CustomMap_SEPARATOR) >= 0) {
				SM_SetOfficialCyclingCount(gamemode, missionIndexList.Length);
				bSetOfficialCyclingCount = true;
			}

			// Ignore comments
		} 
		else 
		{
			int iMission = LMM_FindMissionIndexByName(gamemode, buffer);
			if (iMission >= 0) {	// The mission is valid
				//LogMessage("buffer: %s, %d (Gamemode: %s)", buffer, iMission, gamemodeName);
				missionIndexList.Push(iMission);
			} else {
				//LogMessage("Mission \"%s\" (Gamemode: %s) is not in the mission cache or no longer exists!\n", buffer, gamemodeName);
			}
		}
	}
	delete missionCycleFile;

	// Missions in missionIndexList are in the cyclic order and all valid
	// But l4d2_mission_manager may have some new missions
	// Then append new missions to the end of mission cycle and store the new mission cycle!
	missionCycleFile = OpenMissionCycleFile(gamemode, "a");
	for (int iMission=0; iMission<LMM_GetNumberOfMissions(gamemode); iMission++) {
		if (missionIndexList.FindValue(iMission) < 0) {
			// Found a new mission
			LMM_GetMissionName(gamemode, iMission, missionName, sizeof(missionName));
			missionCycleFile.WriteLine(missionName);
			missionIndexList.Push(iMission);
			//LogMessage("Found new %s mission \"%s\" !", gamemodeName, missionName);
		}
	}
	
	delete missionCycleFile;
	// Mission list is complete and finalized

	//LogMessage("length: %d (Gamemode: %s)", SM_GetMissionCount(gamemode), gamemodeName);
}

/*void DumpMissionInfo(LMM_GAMEMODE gamemode) 
{
	static char gamemodeName[LEN_GAMEMODE_NAME];
	LMM_GamemodeToString(gamemode, gamemodeName, sizeof(gamemodeName));

	ArrayList missionIndexList = SM_GetMissionIndexList(gamemode);
	int missionCount = SM_GetMissionCount(gamemode);
	
	static char missionName[LEN_MISSION_NAME];
	static char firstMap[LEN_MAP_NAME];
	static char lastMap[LEN_MAP_NAME];
	static char localizedName[LEN_MISSION_NAME];

	LogMessage("Gamemode = %s (%d missions, %d in cycle)", gamemodeName, missionCount, SM_GetCycledMissionCount(gamemode));

	for (int cycleIndex=0; cycleIndex<missionCount; cycleIndex++) {
		int iMission = missionIndexList.Get(cycleIndex);
		int mapCount = LMM_GetNumberOfMaps(gamemode, iMission);
		LMM_GetMissionName(gamemode, iMission, missionName, sizeof(missionName));
		SM_GetFirstMapName(gamemode, cycleIndex, firstMap, sizeof(firstMap));
		SM_GetLastMapName(gamemode, cycleIndex, lastMap, sizeof(lastMap));
		if (LMM_GetMissionLocalizedName(gamemode, iMission, localizedName, sizeof(localizedName), LANG_SERVER)) {
			LogMessage("%d.%s (%s) = %s -> %s (%d maps)", cycleIndex+1, localizedName, missionName, firstMap, lastMap, mapCount);
		} else {
			LogMessage("%d.%s <Missing localization> = %s -> %s (%d maps)", cycleIndex+1, missionName, firstMap, lastMap, mapCount);
		}
	}
	LogMessage("-------------------");
}

//  ######### Custom Coop Finale List Parsing  #########
bool LoadCustomCoopFinaleList() {
	char path[PLATFORM_MAX_PATH];
	int path_len = BuildPath(Path_SM, path, sizeof(path), "configs/finale.coop.txt");
	if (path_len == -1)
		return false;

	File finaleListFile;

	if (!FileExists(path)){
		LogError("File does not exist: %s", path);
		delete finaleListFile;
		return true;
	}

	finaleListFile = OpenFile(path, "r");
	if (finaleListFile == null)
		return false;

	// Start parsing the file
	static char buffer[128];
	finaleListFile.ReadLine(buffer, sizeof(buffer));
	while(!finaleListFile.EndOfFile() && finaleListFile.ReadLine(buffer, sizeof(buffer))) {
		ReplaceString(buffer, sizeof(buffer), "\n", "");
		TrimString(buffer);
		if(strncmp(buffer, "//", 2, false) == 0) continue;

		int missionIndex;
		int iMap = LMM_FindMapIndexByName(LMM_GAMEMODE_COOP, missionIndex, buffer);
		if (iMap > -1) {
			g_hStr_MyCoopFinales.PushString(buffer);
		} else {
			//LogError("Map \"%s\" (From finale.coop.txt) is invalid!\n", buffer);
		}
	}
	delete finaleListFile;

	return true;
}

void DumpCustomCoopFinaleList() {
	static char buffer[LEN_MAP_NAME];
	int len = GetArraySize(g_hStr_MyCoopFinales);

	//PrintToServer("%d valid custom coop finales from finale.coop.txt:", len);

	for (int i=0; i<len; i++) {
		g_hStr_MyCoopFinales.GetString(i, buffer, sizeof(buffer));
		//PrintToServer("%d. %s", i+1, buffer);
	}
}
*/
/*======================================================================================
#################            A C S   A D V E R T I S I N G             #################
======================================================================================*/
// Assume g_iWinningMapIndices_Len >= 1
// maxlen = (LEN_MISSION_NAME + 4) * g_iWinningMapIndices_Len
void GetWinnerListForDisplay_Scavenge(int client, char[] strbuf, int maxlen) {
	static char localizedName[LEN_MISSION_NAME];
	static char colorizedName[LEN_MISSION_NAME + 4];

	int missionIndex;
	int mapIndex = LMM_DecodeMapUniqueID(g_iGameMode, missionIndex, g_iWinningMapIndices[0]);

	LMM_GetMapLocalizedDisplayName(g_iGameMode, missionIndex, mapIndex, localizedName, sizeof(localizedName), client);
	Format(strbuf, maxlen, "%s", localizedName);

	for (int i = 1; i<g_iWinningMapIndices_Len; i++) {
		mapIndex = LMM_DecodeMapUniqueID(g_iGameMode, missionIndex, g_iWinningMapIndices[0]);
		LMM_GetMapLocalizedDisplayName(g_iGameMode, missionIndex, mapIndex, localizedName, sizeof(localizedName), client);
		FormatEx(colorizedName, sizeof(colorizedName), ", %s", localizedName);
		StrCat(strbuf, maxlen, colorizedName);
	}
}

void GetWinnerListForDisplay_Survival(int client, char[] strbuf, int maxlen) {
	static char localizedName[LEN_MISSION_NAME];
	static char colorizedName[LEN_MISSION_NAME + 4];

	int missionIndex;
	int mapIndex = LMM_DecodeMapUniqueID(g_iGameMode, missionIndex, g_iWinningMapIndices[0]);

	LMM_GetMapLocalizedDisplayName(g_iGameMode, missionIndex, mapIndex, localizedName, sizeof(localizedName), client);
	FormatEx(strbuf, maxlen, "%s", localizedName);

	for (int i = 1; i<g_iWinningMapIndices_Len; i++) {
		mapIndex = LMM_DecodeMapUniqueID(g_iGameMode, missionIndex, g_iWinningMapIndices[0]);
		LMM_GetMapLocalizedDisplayName(g_iGameMode, missionIndex, mapIndex, localizedName, sizeof(localizedName), client);
		FormatEx(colorizedName, sizeof(colorizedName), ", %s", localizedName);
		StrCat(strbuf, maxlen, colorizedName);
	}
}

void GetMissionDisplayTitleEx(int optionIdx, char[] buffer, int maxlen, int client) {
	int lmmCount = LMM_GetNumberOfMissions(g_iGameMode);
	#if defined _ondemand_maps_included
	if (g_bOnDemandAvailable && optionIdx >= lmmCount) {
		static char odKey[OD_MAX_KEY_LEN];
		if (!OnDemand_GetCampaignInfo(optionIdx - lmmCount, odKey, sizeof(odKey), buffer, maxlen)) {
			strcopy(buffer, maxlen, "Unknown");
		}
		return;
	}
	#endif
	LMM_GetMissionLocalizedDisplayTitle(g_iGameMode, optionIdx, buffer, maxlen, client);
}

void GetWinnerListForDisplay_CP_VS(int client, char[] strbuf, int maxlen) {
	static char localizedName[LEN_LOCALIZED_NAME];
	static char colorizedName[LEN_LOCALIZED_NAME + 4];

	GetMissionDisplayTitleEx(g_iWinningMapIndices[0], localizedName, sizeof(localizedName), client);
	FormatEx(strbuf, maxlen, "%s", localizedName);

	for (int i = 1; i<g_iWinningMapIndices_Len; i++) {
		GetMissionDisplayTitleEx(g_iWinningMapIndices[i], localizedName, sizeof(localizedName), client);
		FormatEx(colorizedName, sizeof(colorizedName), ", %s", localizedName);
		StrCat(strbuf, maxlen, colorizedName);
	}
}

bool NextMapFromRotation_Scavenge(int& missionIndex_ret, int& mapIndex_ret) {
	static char mapName[LEN_MAP_NAME];
	int cycleCount = SM_GetMissionCount(g_iGameMode);

	//Go through all maps and to find which map index it is on, and then switch to the next map
	for (int cycleIndex = 0; cycleIndex < cycleCount; cycleIndex++) {
		int missionIndex = SM_GetMissionIndex(g_iGameMode, cycleIndex);
		int mapCount = LMM_GetNumberOfMaps(g_iGameMode, missionIndex);
		for (int mapIndex = 0; mapIndex<mapCount; mapIndex++) {
			LMM_GetMapName(g_iGameMode, missionIndex, mapIndex, mapName, sizeof(mapName));

			if (StrEqual(g_sCurrentMap, mapName, false)) {
				if (mapIndex >= mapCount - 1) {	// Last map of a mission
					mapIndex = 0;	// Switch to the first map of the next mission

					if (cycleIndex >= SM_GetCycledMissionCount(g_iGameMode) - 1) {	// End of mission cycle
						cycleIndex = 0;
					}
					else {
						cycleIndex++;
					}
					// Find out the new cycleIndex
					missionIndex = SM_GetMissionIndex(g_iGameMode, cycleIndex);
				}
				else {
					mapIndex++;		// Move to next map
				}

				missionIndex_ret = missionIndex;
				mapIndex_ret = mapIndex;
				return true;
			}
		}
	}

	LogError("SM MapChanger was unable to locate the current map (%s) in the map cycle (Scavenge)!", g_sCurrentMap);
	return false;
}

bool NextMapFromRotation_Survival(int& missionIndex_ret, int& mapIndex_ret) {
	static char mapName[LEN_MAP_NAME];
	int cycleCount = SM_GetMissionCount(g_iGameMode);

	int missionIndex, mapCount;
	//Go through all maps and to find which map index it is on, and then switch to the next map
	for (int cycleIndex = 0; cycleIndex < cycleCount; cycleIndex++) {
		missionIndex = SM_GetMissionIndex(g_iGameMode, cycleIndex);
		mapCount = LMM_GetNumberOfMaps(g_iGameMode, missionIndex);
		for (int mapIndex = 0; mapIndex<mapCount; mapIndex++) {
			LMM_GetMapName(g_iGameMode, missionIndex, mapIndex, mapName, sizeof(mapName));

			if (StrEqual(g_sCurrentMap, mapName, false)) {
				if (mapIndex >= mapCount - 1) {	// Last map of a mission
					mapIndex = 0;	// Switch to the first map of the next mission

					if (cycleIndex >= SM_GetCycledMissionCount(g_iGameMode) - 1) {	// End of mission cycle
						cycleIndex = 0;
					}
					else {
						cycleIndex++;
					}
					// Find out the new cycleIndex
					missionIndex = SM_GetMissionIndex(g_iGameMode, cycleIndex);
				}
				else {
					mapIndex++;		// Move to next map
				}

				missionIndex_ret = missionIndex;
				mapIndex_ret = mapIndex;
				return true;
			}
		}
	}

	LogError("SM MapChanger was unable to locate the current map (%s) in the map cycle (Survival)!", g_sCurrentMap);
	return false;
}

bool NextMapFromRotation_CoopVS(int& cycleIndex_ret) {
	static char mapName[LEN_MAP_NAME];
	int cycleCount = SM_GetMissionCount(g_iGameMode);

	// Not voted yet, display the next map in rotation
	//Go through all maps and to find which map index it is on, and then switch to the next map
	for (int cycleIndex = 0; cycleIndex < cycleCount; cycleIndex++) {
		SM_GetLastMapName(g_iGameMode, cycleIndex, mapName, sizeof(mapName));
		if (StrEqual(g_sCurrentMap, mapName, false)) {
			if (cycleIndex >= SM_GetCycledMissionCount(g_iGameMode) - 1) {	//Check to see if its the end of the array
				cycleIndex_ret = 0;					//If so, start the array over by setting to -1 + 1 = 0
			} else {
				cycleIndex_ret = cycleIndex + 1;
			}
			return true;
		}
	}

	// If in Coop mode, also check the custom finale list
	if (g_iGameMode == LMM_GAMEMODE_COOP) {
		for (int i=0; i<GetArraySize(g_hStr_MyCoopFinales); i++) {
			g_hStr_MyCoopFinales.GetString(i, mapName, sizeof(mapName));
			if(StrEqual(g_sCurrentMap, mapName, false)) {
				int iMission;
				LMM_FindMapIndexByName(g_iGameMode, iMission, mapName);
				// Locate the current mission in the mission cycle list
				for (int cycleIndex = 0; cycleIndex < cycleCount; cycleIndex++) {
					if (SM_GetMissionIndex(g_iGameMode, cycleIndex) == iMission) {
						if (cycleIndex >= SM_GetCycledMissionCount(g_iGameMode) - 1) {	//Check to see if its the end of the array
							cycleIndex_ret = 0;					//If so, start the array over by setting to -1 + 1 = 0
						} else {
							cycleIndex_ret = cycleIndex + 1;
						}
						return true;
					}
				}
			}
		}
	}

	LogError("SM MapChanger was unable to locate the current map (%s) in the map cycle (Coop/Versus/Realism)!", g_sCurrentMap);
	return false;
}

// Display nothing if not on the last map
void DisplayNextMapToAll() {
	for (int client = 1; client <= MaxClients; client++) {
		if (IsClientInGame(client) && !IsFakeClient(client)) {
			if( g_bL4D2Version && g_iGameMode == LMM_GAMEMODE_SCAVENGE) {
				DisplayNextMapTo_Scavenge(client, false);
			} else if(g_iGameMode == LMM_GAMEMODE_SURVIVAL) {
				DisplayNextMapTo_Survival(client, false);
			} else {
				DisplayNextMapToCoopVS(client, false);
			}
		}
	}
}

void DisplayNextMapToCoopVS(int client, bool replyCMD) {
	int strbuf_len = (LEN_LOCALIZED_NAME + 4) * g_iWinningMapIndices_Len;
	char[] strbuf = new char[strbuf_len];

	//If there is a winner to the vote display the winner if not display the next map in rotation
	if (g_bIsFinalMap) 
	{
		if(hasVoted() && g_iWinningMapVotes > 0)
		{
			GetWinnerListForDisplay_CP_VS(client, strbuf, strbuf_len);
			
			if (replyCMD) {
				ReplyToCommand(client, "%T: %s.",
					g_iWinningMapIndices_Len == 1 ?
					"The next campaign is currently" :
					"The next campaign will be one of",
					client, strbuf);
			} else if(g_iCVar_NextMapAdMode == 1) {
				PrintHintText(client, "%T: %s.",
					g_iWinningMapIndices_Len == 1 ?
						"The next campaign is currently" :
						"The next campaign will be one of",
					client, strbuf);
			} else if(g_iCVar_NextMapAdMode == 2)	{
				CPrintToChat(client, "%T: {green}%s{default}.",
					g_iWinningMapIndices_Len == 1 ?
						"The next campaign is currently (C)" :
						"The next campaign will be one of (C)",
					client, strbuf);
			}
		}
		else
		{
			if (strcmp(next_mission_map, "none", false) == 0)
			{
				int cycleIndex = 0;
				if (!NextMapFromRotation_CoopVS(cycleIndex))
					return;

				char localizedName[LEN_MISSION_NAME];

				//Display the next map in the rotation in the appropriate way
				int iMission = SM_GetMissionIndex(g_iGameMode, cycleIndex);
				LMM_GetMissionLocalizedDisplayTitle(g_iGameMode, iMission, localizedName, sizeof(localizedName), client);

				if (replyCMD) {
					ReplyToCommand(client, "%T: %s.", "The next campaign is currently", client, localizedName);
				} else if (g_iCVar_NextMapAdMode == 1) {
					PrintHintText(client, "%T: %s.", "The next campaign is currently", client, localizedName);
				} else if (g_iCVar_NextMapAdMode == 2) {
					CPrintToChat(client, "%T: {green}%s{default}.", "The next campaign is currently (C)", client, localizedName);
				}

				return;
			}
		
			if(TranslationPhraseExists(next_mission_name))
			{
				//Display the next map in the rotation in the appropriate way
				if (replyCMD) {
					ReplyToCommand(client, "%T: %T.", "The next map is currently", client, next_mission_name, client);
				} else if (g_iCVar_NextMapAdMode == 1) {
					PrintHintText(client, "%T: %T.", "The next map is currently", client, next_mission_name, client);
				} else if (g_iCVar_NextMapAdMode == 2) {
					CPrintToChat(client, "%T: {green}%T{default}.", "The next map is currently (C)", client, next_mission_name, client);
				}
			}
			else
			{
				//Display the next map in the rotation in the appropriate way
				if (replyCMD) {
					ReplyToCommand(client, "%T: %s.", "The next map is currently", client, next_mission_name);
				} else if (g_iCVar_NextMapAdMode == 1) {
					PrintHintText(client, "%T: %s.", "The next map is currently", client, next_mission_name);
				} else if (g_iCVar_NextMapAdMode == 2) {
					CPrintToChat(client, "%T: {green}%s{default}.", "The next map is currently (C)", client, next_mission_name);
				}
			}
		}
	} 
	else 
	{
		if (strcmp(next_mission_map, "none", false) != 0)
		{
			if(TranslationPhraseExists(next_mission_name))
			{
				//Display the next map in the rotation in the appropriate way
				if (replyCMD) {
					ReplyToCommand(client, "%T: %T.", "The next map is currently", client, next_mission_name, client);
				} else if (g_iCVar_NextMapAdMode == 1) {
					PrintHintText(client, "%T: %T.", "The next map is currently", client, next_mission_name, client);
				} else if (g_iCVar_NextMapAdMode == 2) {
					CPrintToChat(client, "%T: {green}%T{default}.", "The next map is currently (C)", client, next_mission_name, client);
				}
			}
			else
			{
				//Display the next map in the rotation in the appropriate way
				if (replyCMD) {
					ReplyToCommand(client, "%T: %s.", "The next map is currently", client, next_mission_name);
				} else if (g_iCVar_NextMapAdMode == 1) {
					PrintHintText(client, "%T: %s.", "The next map is currently", client, next_mission_name);
				} else if (g_iCVar_NextMapAdMode == 2) {
					CPrintToChat(client, "%T: {green}%s{default}.", "The next map is currently (C)", client, next_mission_name);
				}
			}

			return;
		}

		if(strlen(coop_versus_nextlevel) > 0)
		{
			//Display the next map in the rotation in the appropriate way
			if (replyCMD) {
				ReplyToCommand(client, "%T: %s.", "The next map is currently", client, coop_versus_nextlevel);
			} else if (g_iCVar_NextMapAdMode == 1) {
				PrintHintText(client, "%T: %s.", "The next map is currently", client, coop_versus_nextlevel);
			} else if (g_iCVar_NextMapAdMode == 2) {
				CPrintToChat(client, "%T: {green}%s{default}.", "The next map is currently (C)", client, coop_versus_nextlevel);
			}
		}
	}
}

void DisplayNextMapTo_Scavenge(int client, bool replyCMD) {
	int strbuf_len = (LEN_MISSION_NAME + 4) * g_iWinningMapIndices_Len;
	char[] strbuf = new char[strbuf_len];

	if(hasVoted() && g_iWinningMapVotes > 0) {
		GetWinnerListForDisplay_Scavenge(client, strbuf, strbuf_len);

		if (replyCMD) {
			ReplyToCommand(client, "%T: %s.",
				g_iWinningMapIndices_Len == 1 ?
				"The next map is currently" :
				"The next map will be one of",
				client, strbuf);
		} else if(g_iCVar_NextMapAdMode == 1) {
			PrintHintText(client, "%T: %s.",
				g_iWinningMapIndices_Len == 1 ?
					"The next map is currently" :
					"The next map will be one of",
				client, strbuf);
		} else if(g_iCVar_NextMapAdMode == 2)	{
			CPrintToChat(client, "%T: {green}%s{default}.",
				g_iWinningMapIndices_Len == 1 ?
					"The next map is currently (C)" :
					"The next map will be one of (C)",
				client, strbuf);
		}
	} else {
		if (strcmp(next_mission_map, "none", false) == 0)
		{
			int missionIndex, mapIndex;
			if (!NextMapFromRotation_Scavenge(missionIndex, mapIndex))
				return;

			static char localizedName[LEN_MISSION_NAME];
			// Display the result to everyone
			LMM_GetMapLocalizedDisplayName(g_iGameMode, missionIndex, mapIndex, localizedName, sizeof(localizedName), client);

			//Display the next map in the rotation in the appropriate way
			if (replyCMD) {
				ReplyToCommand(client, "%T: %s.", "The next map is currently", client, localizedName);
			} else if (g_iCVar_NextMapAdMode == 1) {
				PrintHintText(client, "%T: %s.", "The next map is currently", client, localizedName);
			} else if (g_iCVar_NextMapAdMode == 2) {
				CPrintToChat(client, "%T: {green}%s{default}.", "The next map is currently (C)", client, localizedName);
			}
		}
		else
		{
			if(TranslationPhraseExists(next_mission_name))
			{
				//Display the next map in the rotation in the appropriate way
				if (replyCMD) {
					ReplyToCommand(client, "%T: %T.", "The next map is currently", client, next_mission_name, client);
				} else if (g_iCVar_NextMapAdMode == 1) {
					PrintHintText(client, "%T: %T.", "The next map is currently", client, next_mission_name, client);
				} else if (g_iCVar_NextMapAdMode == 2) {
					CPrintToChat(client, "%T: {green}%T{default}.", "The next map is currently (C)", client, next_mission_name, client);
				}
			}
			else
			{
				//Display the next map in the rotation in the appropriate way
				if (replyCMD) {
					ReplyToCommand(client, "%T: %s.", "The next map is currently", client, next_mission_name);
				} else if (g_iCVar_NextMapAdMode == 1) {
					PrintHintText(client, "%T: %s.", "The next map is currently", client, next_mission_name);
				} else if (g_iCVar_NextMapAdMode == 2) {
					CPrintToChat(client, "%T: {green}%s{default}.", "The next map is currently (C)", client, next_mission_name);
				}
			}
		}
	}
}

void DisplayNextMapTo_Survival(int client, bool replyCMD) {
	int strbuf_len = (LEN_MISSION_NAME + 4) * g_iWinningMapIndices_Len;
	char[] strbuf = new char[strbuf_len];

	if(hasVoted() && g_iWinningMapVotes > 0) {
		GetWinnerListForDisplay_Survival(client, strbuf, strbuf_len);

		if (replyCMD) {
			ReplyToCommand(client, "%T: %s.",
				g_iWinningMapIndices_Len == 1 ?
				"The next map is currently" :
				"The next map will be one of",
				client, strbuf);
		} else if(g_iCVar_NextMapAdMode == 1) {
			PrintHintText(client, "%T: %s.",
				g_iWinningMapIndices_Len == 1 ?
					"The next map is currently" :
					"The next map will be one of",
				client, strbuf);
		} else if(g_iCVar_NextMapAdMode == 2)	{
			CPrintToChat(client, "%T: {green}%s{default}.",
				g_iWinningMapIndices_Len == 1 ?
					"The next map is currently (C)" :
					"The next map will be one of (C)",
				client, strbuf);
		}
	} else {
		if (strcmp(next_mission_map, "none", false) == 0)
		{
			int missionIndex, mapIndex;
			if (!NextMapFromRotation_Survival(missionIndex, mapIndex))
				return;

			static char localizedName[LEN_MISSION_NAME];
			// Display the result to everyone
			LMM_GetMapLocalizedDisplayName(g_iGameMode, missionIndex, mapIndex, localizedName, sizeof(localizedName), client);

			//Display the next map in the rotation in the appropriate way
			if (replyCMD) {
				ReplyToCommand(client, "%T: %s.", "The next map is currently", client, localizedName);
			} else if (g_iCVar_NextMapAdMode == 1) {
				PrintHintText(client, "%T: %s.", "The next map is currently", client, localizedName);
			} else if (g_iCVar_NextMapAdMode == 2) {
				CPrintToChat(client, "%T: {green}%s{default}.", "The next map is currently (C)", client, localizedName);
			}
		}
		else
		{
			if(TranslationPhraseExists(next_mission_name))
			{
				//Display the next map in the rotation in the appropriate way
				if (replyCMD) {
					ReplyToCommand(client, "%T: %T.", "The next map is currently", client, next_mission_name, client);
				} else if (g_iCVar_NextMapAdMode == 1) {
					PrintHintText(client, "%T: %T.", "The next map is currently", client, next_mission_name, client);
				} else if (g_iCVar_NextMapAdMode == 2) {
					CPrintToChat(client, "%T: {green}%T{default}.", "The next map is currently (C)", client, next_mission_name, client);
				}
			}
			else
			{
				//Display the next map in the rotation in the appropriate way
				if (replyCMD) {
					ReplyToCommand(client, "%T: %s.", "The next map is currently", client, next_mission_name);
				} else if (g_iCVar_NextMapAdMode == 1) {
					PrintHintText(client, "%T: %s.", "The next map is currently", client, next_mission_name);
				} else if (g_iCVar_NextMapAdMode == 2) {
					CPrintToChat(client, "%T: {green}%s{default}.", "The next map is currently (C)", client, next_mission_name);
				}
			}
		}
	}
}

//Tally up all the votes and set the current winner
void SetTheCurrentVoteWinner() {
	//Store the current winnder to see if there is a change
	int oldWinners[MAXPLAYERS + 1];
	int oldWinners_Len = g_iWinningMapIndices_Len;
	for (int i = 0; i < oldWinners_Len; i++) {
		oldWinners[i] = g_iWinningMapIndices[i];
	}

	//Loop through all options and get the highest voted option
	findVoteWinner();

	bool winnerChanged = false;
	if (g_iWinningMapIndices_Len == oldWinners_Len) {
		for (int i = 0; i < g_iWinningMapIndices_Len; i++) {
			if (g_iWinningMapIndices[i] != oldWinners[i]) {
				winnerChanged = true;
			}
		}
	} else {
		winnerChanged = true;
	}

	if (winnerChanged)
		DisplayNextMapToAll();
}

//Check if the current map is the last in the campaign if not in the Scavenge game mode
bool OnFinaleOrScavengeMapOrSurvivalMap() {
	if(g_bL4D2Version && g_iGameMode == LMM_GAMEMODE_SCAVENGE)
		return true;
	
	if(g_iGameMode == LMM_GAMEMODE_SURVIVAL)
		return true;

	// Coop or Versus
	// Check if the current map is in the custom finale list
	return (g_bIsFinalMap);
}

/*
bool OnFinaleCoopVS()
{
	static char lastMap[LEN_MAP_NAME];
	if (g_iGameMode == LMM_GAMEMODE_COOP) {
		for (int i=0; i<GetArraySize(g_hStr_MyCoopFinales); i++) {
			g_hStr_MyCoopFinales.GetString(i, lastMap, sizeof(lastMap));
			if(StrEqual(g_sCurrentMap, lastMap, false))
				return true;
		}
	}

	// SDKCall failed due to possible signature change, fallback to our classic method
	//Run through all the maps, if the current map is a finale map, return true
	for(int cycleIndex = 0; cycleIndex < SM_GetMissionCount(g_iGameMode); cycleIndex++) {
		SM_GetLastMapName(g_iGameMode, cycleIndex, lastMap, sizeof(lastMap));
		if(StrEqual(g_sCurrentMap, lastMap, false))
			return true;
	}

	return false;
}
*/
void VoteStart()
{
	delete g_hDisplayVoteAdToAllTimer;
	if(g_bCVar_VotingEnabled && g_fCVar_VotingAdDelayTime > 0.0)
		g_hDisplayVoteAdToAllTimer = CreateTimer(g_fCVar_VotingAdDelayTime, Timer_DisplayVoteAdToAll, _, TIMER_REPEAT);
}

void StringToLowerCase(char[] input)
{
	for (int i = 0; i < strlen(input); i++)
	{
		input[i] = CharToLower(input[i]);
	}
}

char[] Translate(int client, const char[] format, any ...)
{
	char buffer[256];
	SetGlobalTransTarget(client);
	VFormat(buffer, sizeof(buffer), format, 3);
	return buffer;
}

void HookDisconnectToLobby() {
	if (!g_bUMHooked) {
		g_bUMHooked = true;
		HookUserMessage(g_umDisconnectToLobby, umDisconnectToLobby, true);
	}
}

void UnhookDisconnectToLobby() {
	if (g_bUMHooked) {
		UnhookUserMessage(g_umDisconnectToLobby, umDisconnectToLobby, true);
		g_bUMHooked = false;
	}
}