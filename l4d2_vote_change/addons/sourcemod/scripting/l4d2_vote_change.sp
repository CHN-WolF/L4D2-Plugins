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
 * 必要安裝有
 * 	1. [left4dhooks](https://forums.alliedmods.net/showthread.php?t=321696)
 * 	2. [[INC] Multi Colors](https://github.com/fbef0102/L4D1_2-Plugins/releases/tag/Multi-Colors)
 * 	3. [builtinvotes](https://github.com/fbef0102/builtinvotes/releases)
 * 	4. [sourcescramble](https://github.com/nosoop/SMExt-SourceScramble/releases)
 * 	5. [l4dtoolz](/Tutorial_%E6%95%99%E5%AD%B8%E5%8D%80/English/Server/Install_Other_File#l4dtoolz)
 * 
 * 主列表：
 * 1. 主要投票
 * 2. 更改難度
 * 3. 自定義投票
 * 
 * 
 * 1. 主要投票
 * -換官方圖     （可以選擇關卡）
 * -三方圖       （能自動識別並新增三方圖 可以選擇關卡）
 * -重啟本關     (重新回合，非重新刷圖)
 * -踢出玩家     （不可踢出管理員）
 * -移動玩家到旁觀席
 * -回滿血
 * -伺服器人數    (4~30個位子)
 * -封禁玩家     （不可封禁管理員）
 * 
 * 
 * 2. 更改難度
 * -簡單
 * -一般
 * -進階
 * -專家
 * -專家+ (l4d2_custom_difficulty by Harry)
 * -專家++ (l4d2_custom_difficulty by Harry)
 * 
 * 3. 自定義投票 (打開文件 data\l4d2_vote_change.cfg 自行增加更多投票)
 * -倒地即死 No Incap
 * -倒地不會即死 No Incap Disable
 * 
 * 
 */

/**
 * Main Menu：
 * 1. Main Vote
 * 2、Change Difficulty
 * 3、Custom Vote
 * 
 * 
 * 1. Main Vote
 * -Valve Map     （choose map and level）
 * -Custom Map       （add custom maps, choose map and level） (automatic parsing of custom maps vpk files - no need to add map names manually)
 * -Restart ( restart round, Not restart map )
 * -Kick Player     （Can't kick admins）
 * -Move to Spec
 * -Give HP
 * -Server Slots
 * -Ban Player     （Can't ban admins）
 * 
 * 
 * 2. Change Difficulty
 * -Easy
 * -Normal
 * -Hard
 * -Expert
 * -Expert+ (l4d2_custom_difficulty by Harry)
 * -Expert++ (l4d2_custom_difficulty by Harry)
 * 
 * 3. Custom Vote (Customize vote in data\l4d2_vote_change.cfg)
 * -No Incap
 * -No Incap Disable
 * 
 */

#pragma semicolon 1
#pragma newdecls required

#include <sourcemod>
#include <sdktools>
#include <sdkhooks>
#include <dhooks> 
#include <left4dhooks> 
#include <multicolors> 
#include <builtinvotes>
#include <sourcescramble> 
#include <l4d2_mission_manager> //https://github.com/fbef0102/L4D1_2-Plugins/tree/master/l4d2_mission_manager
#undef REQUIRE_PLUGIN
#tryinclude <l4d2_custom_difficulty>
#tryinclude <ondemand_maps>
#define REQUIRE_PLUGIN

#define PLUGIN_VERSION			"1.9h-2026/10/8"
#define PLUGIN_NAME			    "l4d2_vote_change"
#define DEBUG 0

public Plugin myinfo =
{
	name = "[L4D1/2] New Vote System by Harry",
	author = "HarryPotter",
	description = "New Vote System (use L4D built-in votes UI) + Add custom vote",
	version = PLUGIN_VERSION,
	url = "https://steamcommunity.com/profiles/76561198026784913/"
};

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

    _VA_AskPluginLoad2();

    CreateNative("l4d2_vote_change_Menu", Native_Menu);
    RegPluginLibrary("l4d2_vote_change");
    
    return APLRes_Success;
}

#define CVAR_FLAGS                    FCVAR_NOTIFY
#define CVAR_FLAGS_PLUGIN_VERSION     FCVAR_NOTIFY|FCVAR_DONTRECORD|FCVAR_SPONLY

#define GAMEDATA_FILE           PLUGIN_NAME
#define TRANSLATION_FILE		PLUGIN_NAME ... ".phrases"
#define CONFIG_FILE             "configs/"  ... PLUGIN_NAME ... ".txt"
#define DATA_FILE               "data/"     ... PLUGIN_NAME ... ".cfg"

#define TEAM_SPECTATOR		1
#define TEAM_SURVIVOR		2
#define TEAM_INFECTED		3

#include "l4d2_vote_change\custommaps.sp"
#include "l4d2_vote_change\restartlevel.sp"
#include "l4d2_vote_change\variables.sp"

ConVar first_aid_kit_max_heal;
int g_iCvar_first_aid_kit_max_heal;

ConVar g_hCvarEnable, g_hCvarVoteDealy, g_hCvarVoteRequired, g_hKickImmueFlag,
    g_hBanImmueFlag, g_hBanMinutes,
    g_hSpecCallVote, g_hSpecParticipateVote,
    g_hSlotMin, g_hSlotMax, g_hSlotLock, g_hSlotAdminFlag, g_hSlotPlayerBlock;
bool g_bCvarEnable, g_bSpecCallVote, g_bSpecParticipateVote, g_bSlotPlayerBlock;
int g_iCvarVoteDealy, g_iCvarVoteRequired, g_iBanMinutes, g_iSlotMin, g_iSlotMax;
char g_sKickImmuelvl[AdminFlags_TOTAL], g_sBanImmuelvl[AdminFlags_TOTAL], g_sSlotAdminFlag[AdminFlags_TOTAL];

enum struct EPluginCvar
{
    bool m_bMenu1_changemap;
    bool m_bMenu1_changecustommap;
    bool m_bMenu1_changechapter;
    bool m_bMenu1_restartcampaign;
    bool m_bMenu1_restartmap;
    bool m_bMenu1_kick;
    bool m_bMenu1_forcespec;
    bool m_bMenu1_hp;
    bool m_bMenu1_pausegame;
    bool m_bMenu1_slot;
    bool m_bMenu1_specjoinvote;
    bool m_bMenu1_kickspec;
    bool m_bMenu1_ban;

    bool m_bMenu2_difficulty_enable;
    bool m_bMenu2_gamemode_enable;
    bool m_bMenu2_othermode_enable;
    bool m_bMenu2_formation_enable;

    bool m_bCustom_vote_enable;
}

static const char g_sGameModeIds[][] =
{
    "coop",
    "realism",
    "survival",
    "versus",
    "scavenge"
};
static const char g_sGameModeNames[][] =
{
    "战役模式 (Coop)",
    "写实模式 (Realism)",
    "生存模式 (Survival)",
    "对抗模式 (Versus)",
    "清道夫模式 (Scavenge)"
};

static const char g_sOtherModeIds[][] =
{
    "mutation8",
    "mutation1",
    "mutation2",
    "mutation3",
    "mutation4",
    "mutation5",
    "mutation7",
    "mutation10",
    "mutation11",
    "mutation12",
    "mutation14",
    "mutation19",
    "mutation20"
};
static const char g_sOtherModeNames[][] =
{
    "钢铁侠 (Ironman)",
    "最后一人 (Last Man On Earth)",
    "爆头模式 (Headshot!)",
    "流血不止 (Bleed Out)",
    "绝境求生 (Hard Eight)",
    "四剑客 (Four Swordsmen)",
    "电锯惊魂 (Chainsaw Massacre)",
    "孤胆英雄 (Room For One)",
    "没有医疗包 (Healthpackalypse!)",
    "写实对抗 (Realism Versus)",
    "无限榴弹 (Gib Fest)",
    "坦克世界 (Taaannnkk!)",
    "治疗小矮人 (Healing Gnome)"
};

static const char g_sFormationNames[][] =
{
    "模式 0: 身后 360° 菱形护卫",
    "模式 1: 前排三人环形 + 后排一人",
    "模式 2: 前排两人 + 后排两人"
};

EPluginCvar
	g_ePluginCvar;

Handle g_hVote;
Handle VoteDelayTimer;
int g_iLocalVoteDelay;

int 
    g_iSpectatePenaltyCounter[MAXPLAYERS + 1],
    g_iDesiredSlots;

char 
	g_sClientFuzzyMatching[MAXPLAYERS+1][256];

public void OnPluginStart()
{
    first_aid_kit_max_heal = FindConVar("first_aid_kit_max_heal");
    GetOfficialCvars();
    first_aid_kit_max_heal.AddChangeHook(ConVarChanged_OfficialCvars);

    _VA_OnPluginStart();
    _CM_OnPluginStart();
    _RL_OnPluginStart();

    LoadTranslations(TRANSLATION_FILE);
    LoadTranslations("maps_displayname.phrases");
    LoadTranslations("maps_map.phrases");
    LoadTranslations("missions_displaytitle.phrases");
    LoadTranslations("missions_name.phrases");

    g_hDifficulty = FindConVar("z_difficulty");

    g_hCvarEnable 		    = CreateConVar( PLUGIN_NAME ... "_enable",              "1",   "0=Plugin off, 1=Plugin on.", CVAR_FLAGS, true, 0.0, true, 1.0);
    g_hCvarVoteDealy        = CreateConVar( PLUGIN_NAME ... "_delay",               "60",  "Delay to start another vote after vote ends.", CVAR_FLAGS, true, 1.0);
    g_hCvarVoteRequired     = CreateConVar( PLUGIN_NAME ... "_required",            "1",   "Numbers of real survivor and infected player required to start a vote.", CVAR_FLAGS, true, 1.0);
    g_hKickImmueFlag        = CreateConVar( PLUGIN_NAME...  "_Kick_immune_flag",    "z",   "Players with these flags have kick immune. (Empty = Everyone, -1: Nobody)", FCVAR_NOTIFY);
    g_hBanImmueFlag         = CreateConVar( PLUGIN_NAME...  "_ban_immune_flag",     "z",   "Players with these flags have ban immune. (Empty = Everyone, -1: Nobody)", FCVAR_NOTIFY);
    g_hBanMinutes           = CreateConVar( PLUGIN_NAME...  "_ban_minutes",         "0",   "Ban how many minutes. (0 = Permanent)", FCVAR_NOTIFY, true, 0.0);
    g_hSpecCallVote         = CreateConVar( PLUGIN_NAME...  "_spectator_call_vote", "0",   "If 1, spectator can call a vote", FCVAR_NOTIFY, true, 0.0, true, 1.0);
    g_hSpecParticipateVote  = CreateConVar( PLUGIN_NAME...  "_spectator_join_vote", "1",   "If 1, spectator can participate any vote (vote yes, vote no)", FCVAR_NOTIFY, true, 0.0, true, 1.0);
    g_hSlotMin              = CreateConVar( PLUGIN_NAME...  "_slot_min",            "1",   "Minimum allowed number of server slots.", FCVAR_NOTIFY, true, 1.0, true, 31.0);
    g_hSlotMax              = CreateConVar( PLUGIN_NAME...  "_slot_max",            "28",  "Maximum allowed number of server slots.", FCVAR_NOTIFY, true, 1.0, true, 31.0);
    g_hSlotLock             = CreateConVar( PLUGIN_NAME...  "_slot_lock",           "1",   "If 1, lock server slots (sv_maxplayers) until server restarts after slot changed by vote or admin", FCVAR_NOTIFY, true, 0.0, true, 1.0);
    g_hSlotAdminFlag        = CreateConVar( PLUGIN_NAME...  "_slot_admin_flag",     "z",   "Players with these flags can change slots or kick all spectators directly without vote. (Empty = Everyone, -1 = Nobody)", FCVAR_NOTIFY);
    g_hSlotPlayerBlock      = CreateConVar( PLUGIN_NAME...  "_slot_player_block",   "0",   "If 1, non-admin cannot call vote to change slots or kick all spectators", FCVAR_NOTIFY, true, 0.0, true, 1.0);
    CreateConVar(                           PLUGIN_NAME ... "_version",       PLUGIN_VERSION, PLUGIN_NAME ... " Plugin Version", CVAR_FLAGS_PLUGIN_VERSION);
    AutoExecConfig(true,                    PLUGIN_NAME);

    GetCvars();
    g_hDifficulty.AddChangeHook(ConVarChanged_Cvars);
    g_hCvarEnable.AddChangeHook(ConVarChanged_Cvars);
    g_hCvarVoteDealy.AddChangeHook(ConVarChanged_Cvars);
    g_hCvarVoteRequired.AddChangeHook(ConVarChanged_Cvars);
    g_hKickImmueFlag.AddChangeHook(ConVarChanged_Cvars);
    g_hBanImmueFlag.AddChangeHook(ConVarChanged_Cvars);
    g_hBanMinutes.AddChangeHook(ConVarChanged_Cvars);
    g_hSpecCallVote.AddChangeHook(ConVarChanged_Cvars);
    g_hSpecParticipateVote.AddChangeHook(ConVarChanged_Cvars);
    g_hSlotMin.AddChangeHook(ConVarChanged_Cvars);
    g_hSlotMax.AddChangeHook(ConVarChanged_Cvars);
    g_hSlotLock.AddChangeHook(ConVarChanged_Cvars);
    g_hSlotAdminFlag.AddChangeHook(ConVarChanged_Cvars);
    g_hSlotPlayerBlock.AddChangeHook(ConVarChanged_Cvars);

    HookEvent("round_end",	            Event_RoundEnd,		EventHookMode_PostNoCopy);
    HookEvent("map_transition",         Event_RoundEnd,		EventHookMode_PostNoCopy); //戰役過關到下一關的時候 (沒有觸發round_end)
    HookEvent("mission_lost",           Event_RoundEnd,		EventHookMode_PostNoCopy); //戰役滅團重來該關卡的時候 (之後有觸發round_end)
    HookEvent("finale_win",             Event_RoundEnd,		EventHookMode_PostNoCopy); 

    RegConsoleCmd("sm_vote",            sm_newvotes, "Open Vote Menu.");
    RegConsoleCmd("sm_votes",           sm_newvotes, "Open Vote Menu.");
    RegConsoleCmd("sm_customvotes",     sm_customvotes, "Open Custom Vote Menu");
    RegAdminCmd("sm_vp",                sm_vp, ADMFLAG_ROOT, "Admin can force pass the current vote");
    RegAdminCmd("sm_vc",                sm_vc, ADMFLAG_ROOT, "Admin can force cancel the current vote");
    RegConsoleCmd("sm_newmapvote",      sm_newmapvote, "sm_newmapvote <string> to filter custom map name list (fuzzy matching)");
    RegConsoleCmd("sm_slots",           Cmd_SlotVote, "Vote to change server slots, Admin can change directly without vote");
    RegConsoleCmd("sm_maxslots",        Cmd_SlotVote, "Vote to change server slots, Admin can change directly without vote");
    RegConsoleCmd("sm_nospec",          Cmd_NoSpec, "Vote to kick all non-admin spectators, Admin can kick directly without vote");
    RegConsoleCmd("sm_nospecs",         Cmd_NoSpec, "Vote to kick all non-admin spectators, Admin can kick directly without vote");
    RegConsoleCmd("sm_kickspec",        Cmd_NoSpec, "Vote to kick all non-admin spectators, Admin can kick directly without vote");
    RegConsoleCmd("sm_kickspecs",       Cmd_NoSpec, "Vote to kick all non-admin spectators, Admin can kick directly without vote");
}

public void OnPluginEnd()
{
    ResetTimer();
}

public void OnAllPluginsLoaded()
{
    _VA_OnAllPluginsLoaded();
}

public void OnLibraryRemoved(const char[] name)
{
    _VA_OnLibraryRemoved();
}

public void OnLibraryAdded(const char[] name)
{
    _VA_OnLibraryAdded();
}

//Cvars-------------------------------

void ConVarChanged_OfficialCvars(ConVar hCvar, const char[] sOldVal, const char[] sNewVal)
{
	GetOfficialCvars();
}

void GetOfficialCvars()
{
	g_iCvar_first_aid_kit_max_heal = first_aid_kit_max_heal.IntValue;
}

void ConVarChanged_Cvars(ConVar hCvar, const char[] sOldVal, const char[] sNewVal)
{
	GetCvars();
}

void GetCvars()
{
    g_hDifficulty.GetString(g_sDifficulty, sizeof(g_sDifficulty));

    g_bCvarEnable           = g_hCvarEnable.BoolValue;
    g_iCvarVoteDealy        = g_hCvarVoteDealy.IntValue;
    g_iCvarVoteRequired     = g_hCvarVoteRequired.IntValue;
    g_hKickImmueFlag.GetString(g_sKickImmuelvl,sizeof(g_sKickImmuelvl));
    g_hBanImmueFlag.GetString(g_sBanImmuelvl,sizeof(g_sBanImmuelvl));
    g_iBanMinutes           = g_hBanMinutes.IntValue;
    g_bSpecCallVote         = g_hSpecCallVote.BoolValue;
    g_bSpecParticipateVote  = g_hSpecParticipateVote.BoolValue;
    g_iSlotMin              = g_hSlotMin.IntValue;
    g_iSlotMax              = g_hSlotMax.IntValue;
    if (g_iSlotMin > g_iSlotMax)
    {
        g_iSlotMin = g_iSlotMax;
    }
    g_bSlotLock             = g_hSlotLock.BoolValue;
    g_hSlotAdminFlag.GetString(g_sSlotAdminFlag, sizeof(g_sSlotAdminFlag));
    g_bSlotPlayerBlock      = g_hSlotPlayerBlock.BoolValue;
}

//Sourcemod API Forward-------------------------------

char g_sCurMap[64];
public void OnMapStart()
{
    GetCurrentMap(g_sCurMap, sizeof(g_sCurMap));

    g_hVote = null;

    for(int i = 1; i <= MaxClients; i++)
    {	
        g_iSpectatePenaltyCounter[i] = FORCESPECTATE_PENALTY;
    }

    _RL_OnMapStart();
    _CM_OnMapStart();
    _VA_OnMapStart();

    if(!g_bL4D2Version)
    {
        PrecacheSound("ui/menu_enter05.wav");
        PrecacheSound("ui/beep_synthtone01.wav");
        PrecacheSound("ui/beep_error01.wav");
    }
}

public void OnMapEnd()
{
    g_iLocalVoteDelay = 0;
    ResetTimer();

    _RL_OnMapEnd();
}

public void OnConfigsExecuted()
{
    _RL_OnConfigsExecuted();
    _CM_OnConfigsExecuted();
    LoadData();
}

public void OnClientPutInServer(int client)
{
	g_iSpectatePenaltyCounter[client] = FORCESPECTATE_PENALTY;
}

public void OnClientDisconnect(int client)
{
    if(!IsClientInGame(client)) return;

    g_cClient_VoteVariable[client].ClearVariable();
} 

//Command-------------------------------

Action sm_newvotes(int client, int args)
{
    if (client == 0)
    {
        PrintToServer("This command cannot be used by server.");
        return Plugin_Handled;
    }

    g_cClient_VoteVariable[client].ClearVariable();
    g_sClientFuzzyMatching[client][0] = '\0';
    GoToMainMenu(client);

    return Plugin_Handled;
}

Action sm_customvotes(int client, int args)
{
    if (client == 0)
    {
        PrintToServer("This command cannot be used by server.");
        return Plugin_Handled;
    }

    g_cClient_VoteVariable[client].ClearVariable();
    DisplayVoteMenu(client, eMenu_Custom);

    return Plugin_Handled;
}

Action sm_vp(int client, int args)
{
    if (client == 0)
    {
        PrintToServer("This command cannot be used by server.");
        return Plugin_Handled;
    }

    Admin_PassBuiltInVotes(client);

    return Plugin_Handled;
}

Action sm_vc(int client, int args)
{
    if (client == 0)
    {
        PrintToServer("This command cannot be used by server.");
        return Plugin_Handled;
    }

    Admin_CancelBuiltInVotes(client);

    return Plugin_Handled;
}

Action sm_newmapvote(int client, int args)
{
    if (client == 0)
    {
        PrintToServer("This command cannot be used by server.");
        return Plugin_Handled;
    }

    g_cClient_VoteVariable[client].ClearVariable();

    if (args < 1)
    {
        g_sClientFuzzyMatching[client][0] = '\0';
        DisplayVoteMenu(client, eMenu_ChangeCustomMap, g_cClient_VoteVariable[client].m_cMenuPosition.m_iChangeCustomMap);
        return Plugin_Handled;
    }

    GetCmdArgString(g_sClientFuzzyMatching[client], sizeof(g_sClientFuzzyMatching[]));
    StringToLowerCase(g_sClientFuzzyMatching[client]);

    DisplayVoteMenu(client, eMenu_ChangeCustomMap, g_cClient_VoteVariable[client].m_cMenuPosition.m_iChangeCustomMap);

    return Plugin_Handled;
}

Action Cmd_SlotVote(int client, int args)
{
    if (!g_bCvarEnable)
    {
        if (client > 0) CPrintToChat(client, "%T", "Vote is disable.", client);
        return Plugin_Handled;
    }

    if (!g_ePluginCvar.m_bMenu1_slot || L4dtoolzExtension == null)
    {
        if (client > 0) CPrintToChat(client, "%T", "Slot vote disabled", client);
        else PrintToServer("[l4d2_vote_change] Server slots change is disabled or sv_maxplayers not found.");
        return Plugin_Handled;
    }

    g_iCurrentSlots = L4dtoolzExtension.IntValue;
    int iMin = GetEffectiveSlotMin();
    int iMax = GetEffectiveSlotMax();

    if (client == 0)
    {
        if (args >= 1)
        {
            char sArg[8];
            GetCmdArg(1, sArg, sizeof(sArg));
            int iDesired = 0;
            if (sArg[0] != '\0' && StringToIntEx(sArg, iDesired) == strlen(sArg) && iDesired >= iMin && iDesired <= iMax)
            {
                int iOldSlots = g_iCurrentSlots;
                ApplyServerSlots(iDesired);
                PrintToServer("[l4d2_vote_change] Server slots changed: %d -> %d", iOldSlots, g_iCurrentSlots);
                CPrintToChatAll("%t", "Server Slots Changed", iOldSlots, g_iCurrentSlots);
                return Plugin_Handled;
            }
        }
        PrintToServer("Usage: sm_slots <%d-%d>", iMin, iMax);
        return Plugin_Handled;
    }

    bool isAdmin = HasAccessWithRoot(client, g_sSlotAdminFlag);

    if (args >= 1)
    {
        char sArg[8];
        GetCmdArg(1, sArg, sizeof(sArg));
        int iDesired = 0;
        if (sArg[0] == '\0' || StringToIntEx(sArg, iDesired) != strlen(sArg) || iDesired < iMin || iDesired > iMax)
        {
            CPrintToChat(client, "%T", "Slot usage", client, iMin, iMax, "!slots <number>");
            return Plugin_Handled;
        }

        if (iDesired == g_iCurrentSlots)
        {
            CPrintToChat(client, "%T", "Same as current slots", client, iDesired);
            return Plugin_Handled;
        }

        if (isAdmin)
        {
            int iOldSlots = g_iCurrentSlots;
            ApplyServerSlots(iDesired);
            CPrintToChatAll("%t", "Admin changed slots", client, iOldSlots, g_iCurrentSlots);
            return Plugin_Handled;
        }

        if (g_bSlotPlayerBlock)
        {
            CPrintToChat(client, "%T", "Slot vote blocked", client);
            return Plugin_Handled;
        }

        if (!CanCreateBuiltInVotes(client))
        {
            return Plugin_Handled;
        }

        g_iDesiredSlots = iDesired;
        g_eVoteType = eVote_Slot;
        CreateBuiltInVotes(client, eVote_Slot);
        return Plugin_Handled;
    }

    if (!isAdmin)
    {
        if (g_bSlotPlayerBlock)
        {
            CPrintToChat(client, "%T", "Slot vote blocked", client);
            return Plugin_Handled;
        }

        if (!CanCreateBuiltInVotes(client))
        {
            return Plugin_Handled;
        }
    }

    g_cClient_VoteVariable[client].ClearVariable();
    DisplayVoteMenu(client, eMenu_Slot);
    return Plugin_Handled;
}

Action Cmd_NoSpec(int client, int args)
{
    if (!g_bCvarEnable)
    {
        if (client > 0) CPrintToChat(client, "%T", "Vote is disable.", client);
        return Plugin_Handled;
    }

    if (!g_ePluginCvar.m_bMenu1_kickspec)
    {
        if (client > 0) CPrintToChat(client, "%T", "Kickspec vote disabled", client);
        else PrintToServer("[l4d2_vote_change] Kick spectators is disabled.");
        return Plugin_Handled;
    }

    if (CountHumanSpectators() == 0)
    {
        if (client > 0) CPrintToChat(client, "%T", "No spectators", client);
        else PrintToServer("[l4d2_vote_change] There are no spectators.");
        return Plugin_Handled;
    }

    if (client == 0)
    {
        KickAllSpectators();
        return Plugin_Handled;
    }

    if (HasAccessWithRoot(client, g_sSlotAdminFlag))
    {
        CPrintToChatAll("%t", "Admin kicked all spectators", client);
        KickAllSpectators();
        return Plugin_Handled;
    }

    if (g_bSlotPlayerBlock)
    {
        CPrintToChat(client, "%T", "Slot vote blocked", client);
        return Plugin_Handled;
    }

    if (!CanCreateBuiltInVotes(client))
    {
        return Plugin_Handled;
    }

    g_eVoteType = eVote_KickAllSpec;
    CreateBuiltInVotes(client, eVote_KickAllSpec);
    return Plugin_Handled;
}

//Event-------------------------------

void Event_RoundEnd(Event event, const char[] name, bool dontBroadcast) 
{
    //ResetTimer();
}

//Menu-------------------------------

void GoToMainMenu(int client)
{
    if (g_bCvarEnable == false)
    {
        ReplyToCommand(client, "%T", "This command is disable.", client);
        return;
    }

    if(!CanCreateBuiltInVotes(client))
    {
        return;
    }

    if (!g_bSpecCallVote && GetClientTeam(client) <= TEAM_SPECTATOR)
    {
        ReplyToCommand(client, "%T", "You are not in survivor/infected team.", client);
        return;
    }

    Menu hMenu = new Menu(Main_MenuHandler, MenuAction_DisplayItem);
    hMenu.SetTitle("%T", "Vote Menu", client);
    hMenu.AddItem("main", "Main Vote");
    if(g_ePluginCvar.m_bMenu2_difficulty_enable) hMenu.AddItem("difficulty", "Change Difficulty");
    if(g_ePluginCvar.m_bMenu2_gamemode_enable)   hMenu.AddItem("gamemode", "Game Mode");
    if(g_ePluginCvar.m_bMenu2_othermode_enable)  hMenu.AddItem("othermode", "Other Mode");
    if(g_ePluginCvar.m_bMenu2_formation_enable && g_hBotFormationMode != null) hMenu.AddItem("formation", "AI Formation");
    if(g_ePluginCvar.m_bCustom_vote_enable && g_iCustomVoteNum > 0) hMenu.AddItem("custom", "Custom Vote");
    hMenu.ExitButton = true;

    hMenu.Display(client, MENU_TIME);
}

void DisplayVoteMenu(int client, EMenuType eMenutype, int itemIndex = 0)
{
    Menu menu = null;

    switch(eMenutype)
    {
        case eMenu_Main:
        {
            menu = new Menu(Main_Menu_Handle, MenuAction_Select | MenuAction_Cancel | MenuAction_End | MenuAction_DisplayItem);
        }
        case eMenu_Difficulty:
        {
            menu = new Menu(Difficulty_Menu_Handle, MenuAction_Select | MenuAction_Cancel | MenuAction_End | MenuAction_DisplayItem);
        }
        case eMenu_Custom:
        {
            menu = new Menu(Custom_Menu_Handle, MenuAction_Select | MenuAction_Cancel | MenuAction_End | MenuAction_DisplayItem);
        }
        case eMenu_ChangeMap:
        {
            menu = new Menu(ChangeMap_Menu_Handle, MenuAction_Select | MenuAction_Cancel | MenuAction_End | MenuAction_DisplayItem);
        }
        case eMenu_ChangeCustomMap:
        {
            menu = new Menu(ChangeCustomMap_Menu_Handle, MenuAction_Select | MenuAction_Cancel | MenuAction_End | MenuAction_DisplayItem);
        }
        case eMenu_Chapter:
        {
            menu = new Menu(Chapter_Menu_Handle, MenuAction_Select | MenuAction_Cancel | MenuAction_End);
        }
        case eMenu_GameMode:
        {
            menu = new Menu(GameMode_Menu_Handle, MenuAction_Select | MenuAction_Cancel | MenuAction_End);
        }
        case eMenu_OtherMode:
        {
            menu = new Menu(OtherMode_Menu_Handle, MenuAction_Select | MenuAction_Cancel | MenuAction_End);
        }
        case eMenu_Formation:
        {
            menu = new Menu(Formation_Menu_Handle, MenuAction_Select | MenuAction_Cancel | MenuAction_End);
        }
        case eMenu_Kick:
        {
            menu = new Menu(KickPlayer_Menu_Handle, MenuAction_Select | MenuAction_Cancel | MenuAction_End | MenuAction_DisplayItem);
        }
        case eMenu_ForceSpec:
        {
            menu = new Menu(ForceSpec_Menu_Handle, MenuAction_Select | MenuAction_Cancel | MenuAction_End | MenuAction_DisplayItem);
        }
        case eMenu_Slot:
        {
            menu = new Menu(Slot_Menu_Handle, MenuAction_Select | MenuAction_Cancel | MenuAction_End | MenuAction_DisplayItem);
        }
        case eMenu_BanPlayer:
        {
            menu = new Menu(BanPlayer_Menu_Handle, MenuAction_Select | MenuAction_Cancel | MenuAction_End | MenuAction_DisplayItem);
        }
        case eMenu_BanReason:
        {
            menu = new Menu(BanReason_Menu_Handle, MenuAction_Select | MenuAction_Cancel | MenuAction_End | MenuAction_DisplayItem);
        }
    }

    if ( menu == null ) return;

    char sBuffer[128];
    char info[16], display[64];
    switch(eMenutype)
    {
        case eMenu_Main:
        {
            menu.SetTitle("%T", "Main Vote", client);

            if(g_ePluginCvar.m_bMenu1_changemap)          menu.AddItem("changemap",           "Change Valve Map");
            if(g_ePluginCvar.m_bMenu1_changecustommap)    menu.AddItem("changecustommap",     "Change Custom Map");
            if(g_ePluginCvar.m_bMenu1_changechapter)      menu.AddItem("changechapter",       "Select Chapter");
            if(g_ePluginCvar.m_bMenu1_restartcampaign)    menu.AddItem("restartcampaign",     "Restart Campaign");
            if(g_ePluginCvar.m_bMenu1_restartmap)         menu.AddItem("restartmap",          "Restart Current Chapter");
            if(g_ePluginCvar.m_bMenu1_hp)                 menu.AddItem("hp",                  "Give HP");
            if(g_ePluginCvar.m_bMenu1_pausegame)          menu.AddItem("pausegame",           "Pause / Resume Game");
            if(g_ePluginCvar.m_bMenu1_slot && L4dtoolzExtension != null)               menu.AddItem("slot",                "Server Slots");
            if(g_ePluginCvar.m_bMenu1_specjoinvote)       menu.AddItem("specjoinvote",        "Spec Join Vote");
            if(g_ePluginCvar.m_bMenu1_kickspec)           menu.AddItem("kickspec",            "Kick All Spectators");
            if(g_ePluginCvar.m_bMenu1_forcespec)          menu.AddItem("forcespec",           "Move to Spec");
            if(g_ePluginCvar.m_bMenu1_kick)               menu.AddItem("kick",                "Kick Player");
            if(g_ePluginCvar.m_bMenu1_ban)                menu.AddItem("ban",                 "Ban Player");
        }
        case eMenu_GameMode:
        {
            menu.SetTitle("%T", "Game Mode", client);
            AddModeMenuItems(menu, client, g_sGameModeIds, g_sGameModeNames, sizeof(g_sGameModeIds));
        }
        case eMenu_OtherMode:
        {
            menu.SetTitle("%T", "Other Mode", client);
            AddModeMenuItems(menu, client, g_sOtherModeIds, g_sOtherModeNames, sizeof(g_sOtherModeIds));
        }
        case eMenu_Formation:
        {
            menu.SetTitle("%T", "AI Formation", client);
            int curForm = (g_hBotFormationMode != null) ? g_hBotFormationMode.IntValue : -1;
            for(int i = 0; i < sizeof(g_sFormationNames); i++)
            {
                FormatEx(info, sizeof(info), "%d", i);
                if(i == curForm)
                {
                    FormatEx(sBuffer, sizeof(sBuffer), "%s【%T】", g_sFormationNames[i], "Current", client);
                }
                else
                {
                    FormatEx(sBuffer, sizeof(sBuffer), "%s", g_sFormationNames[i]);
                }
                menu.AddItem(info, sBuffer);
            }
        }
        case eMenu_Chapter:
        {
            menu.SetTitle("%T", "changechapter", client);
            ArrayList maps = new ArrayList(ByteCountToCells(LEN_MAP_NAME));
            ArrayList names = new ArrayList(ByteCountToCells(LEN_LOCALIZED_NAME));
            if(CollectCurrentCampaignChapters(client, maps, names))
            {
                char mName[LEN_MAP_NAME], dName[LEN_LOCALIZED_NAME];
                for(int i = 0; i < maps.Length; i++)
                {
                    maps.GetString(i, mName, sizeof(mName));
                    names.GetString(i, dName, sizeof(dName));
                    if(strcmp(mName, g_sCurMap, false) == 0)
                    {
                        FormatEx(sBuffer, sizeof(sBuffer), "%s【%T】", dName, "Current", client);
                    }
                    else
                    {
                        strcopy(sBuffer, sizeof(sBuffer), dName);
                    }
                    menu.AddItem(mName, sBuffer);
                }
            }
            else
            {
                menu.AddItem("-1", "N/A", ITEMDRAW_DISABLED);
            }
            delete maps;
            delete names;
        }
        case eMenu_Difficulty:
        {
            menu.SetTitle("%T", "Change Difficulty", client);

            if(g_bCustomDifficultyAvailable)
            {
                int iCurrentDifficultyIndex = GetCurCustomDifficultyIndex();
                int iCustomDifficultyTotal = GetCustomDifficultyTotal();
                char sCustomDifficultyName[128];

                for(int i = 1; i <= iCustomDifficultyTotal; i++)
                {
                    if(i == iCurrentDifficultyIndex )
                    {
                        FormatEx(info, sizeof(info), "%d", i);

                        GetCustomDifficultyNameByIndex(i, sCustomDifficultyName, sizeof(sCustomDifficultyName));
                        FormatEx(sBuffer, sizeof(sBuffer), "%s【%T】", sCustomDifficultyName, "Current", client);
                        menu.AddItem(info, sBuffer);
                    }
                    else
                    {
                        FormatEx(info, sizeof(info), "%d", i);

                        GetCustomDifficultyNameByIndex(i, sCustomDifficultyName, sizeof(sCustomDifficultyName));
                        FormatEx(sBuffer, sizeof(sBuffer), "%s", sCustomDifficultyName);
                        menu.AddItem(info, sBuffer);
                    }
                }

                if(iCustomDifficultyTotal == 0) menu.AddItem("disable",        "No Custom Difficulty");
            }
            else
            {
                for(int i = 0; i < sizeof(g_sOfficialDifficulty); i++)
                {
                    if(strcmp(g_sOfficialDifficulty[i], g_sDifficulty, false) == 0)
                    {
                        FormatEx(sBuffer, sizeof(sBuffer), "%T【%T】", TranslateDifficulty(g_sOfficialDifficulty[i]), client, "Current", client);
                        menu.AddItem(g_sOfficialDifficulty[i], sBuffer);
                    }
                    else
                    {
                        FormatEx(sBuffer, sizeof(sBuffer), "%T", TranslateDifficulty(g_sOfficialDifficulty[i]), client);
                        menu.AddItem(g_sOfficialDifficulty[i], sBuffer);
                    }
                }
            }
        }
        case eMenu_Custom:
        {
            menu.SetTitle("%T", "Custom Vote", client);

            CCustomMenuData cCustomMenuData;
            char sNumber[4];
            int length = g_aCCustomMenuData.Length;
            bool bHasVote;
            for(int index = 0; index < length; index++)
            {
                g_aCCustomMenuData.GetArray(index, cCustomMenuData);
                IntToString(cCustomMenuData.m_iIndex, sNumber, sizeof(sNumber));

                if(cCustomMenuData.m_bEnable)
                {
                    bHasVote = true;
                    FormatEx(sBuffer, sizeof(sBuffer), "%s", cCustomMenuData.m_sTitle);
                    menu.AddItem(sNumber,           sBuffer);
                }
                /*else
                {
                    bHasVote = true;
                    FormatEx(sBuffer, sizeof(sBuffer), "%s (%T)", cCustomMenuData.m_sTitle, "Disable", client);
                    menu.AddItem("disable",           sBuffer);
                }*/
            }

            if(bHasVote == false) menu.AddItem("disable",        "No Custom Vote");
        }

        case eMenu_ChangeMap:
        {
            menu.SetTitle("%T", "Choose_campaign", client);

            static char missionName[LEN_MISSION_NAME];
            static char slocalizedDisplayTitle[LEN_LOCALIZED_NAME];

            for (int iMission=0; iMission<LMM_GetNumberOfMissions(g_iGameMode); iMission++) 
            {
                LMM_GetMissionName(g_iGameMode, iMission, missionName, sizeof(missionName));
                if(g_aOfficialMap_MissionNameList.FindString(missionName) == -1) continue;
                LMM_GetMissionLocalizedDisplayTitle(g_iGameMode, iMission, slocalizedDisplayTitle, sizeof(slocalizedDisplayTitle), client);	

                FormatEx(info, sizeof info, "%d", iMission);
                menu.AddItem(info, slocalizedDisplayTitle);
            }
        }
        case eMenu_ChangeCustomMap:
        {
            if(strlen(g_sClientFuzzyMatching[client]) > 0)
            {
                menu.SetTitle("%T", "Choose_campaign (fuzzy matching)", client, g_sClientFuzzyMatching[client]);
            }
            else
            {
                menu.SetTitle("%T", "Choose_campaign", client);
            }

            ArrayList asort = new ArrayList(ByteCountToCells(LEN_LOCALIZED_NAME));
            StringMap smTitleToInfo = new StringMap();
            StringMap smLoadedKeys = new StringMap();
            
            int iMission;
            static char missionName[LEN_MISSION_NAME];
            static char firstMapName[LEN_MAP_NAME];
            static char slocalizedDisplayTitle[LEN_LOCALIZED_NAME];
            static char uniqueTitle[LEN_LOCALIZED_NAME];
            static char sInfoVal[16];

            for (iMission=0; iMission<LMM_GetNumberOfMissions(g_iGameMode); iMission++) 
            {
                LMM_GetMissionName(g_iGameMode, iMission, missionName, sizeof(missionName));
                if(g_aOfficialMap_MissionNameList.FindString(missionName) != -1) continue;
                LMM_GetMissionLocalizedDisplayTitle(g_iGameMode, iMission, slocalizedDisplayTitle, sizeof(slocalizedDisplayTitle), client);	

                StringToLowerCase(missionName);
                smLoadedKeys.SetValue(missionName, 1);
                if(LMM_GetNumberOfMaps(g_iGameMode, iMission) > 0)
                {
                    LMM_GetMapName(g_iGameMode, iMission, 0, firstMapName, sizeof(firstMapName));
                    StringToLowerCase(firstMapName);
                    smLoadedKeys.SetValue(firstMapName, 1);
                }

                strcopy(uniqueTitle, sizeof(uniqueTitle), slocalizedDisplayTitle);
                if(smTitleToInfo.ContainsKey(uniqueTitle))
                {
                    FormatEx(uniqueTitle, sizeof(uniqueTitle), "%s [%d]", slocalizedDisplayTitle, iMission);
                }
                FormatEx(sInfoVal, sizeof(sInfoVal), "%d", iMission);
                asort.PushString(uniqueTitle);
                smTitleToInfo.SetString(uniqueTitle, sInfoVal);
            }

            #if defined _ondemand_maps_included
            if(g_bOnDemandAvailable)
            {
                static char odKey[OD_MAX_KEY_LEN];
                static char odDisplay[OD_MAX_DISPLAY_LEN];
                static char odMission[OD_MAX_MISSION_LEN];
                static char odFirstMap[OD_MAX_MAP_LEN];
                static char odDummy[OD_MAX_DISPLAY_LEN];

                int odCount = OnDemand_GetCampaignCount();
                for(int campIdx = 0; campIdx < odCount; campIdx++)
                {
                    if(!OnDemand_GetCampaignInfo(campIdx, odKey, sizeof(odKey), odDisplay, sizeof(odDisplay), odMission, sizeof(odMission)))
                        continue;

                    bool alreadyLoaded = false;
                    if(odMission[0] != '\0')
                    {
                        StringToLowerCase(odMission);
                        if(smLoadedKeys.ContainsKey(odMission))
                            alreadyLoaded = true;
                    }
                    if(!alreadyLoaded && OnDemand_GetChapterCount(campIdx) > 0)
                    {
                        if(OnDemand_GetChapterInfo(campIdx, 0, odFirstMap, sizeof(odFirstMap), odDummy, sizeof(odDummy)))
                        {
                            StringToLowerCase(odFirstMap);
                            if(smLoadedKeys.ContainsKey(odFirstMap))
                                alreadyLoaded = true;
                        }
                    }
                    if(alreadyLoaded) continue;

                    strcopy(uniqueTitle, sizeof(uniqueTitle), odDisplay);
                    if(smTitleToInfo.ContainsKey(uniqueTitle))
                    {
                        FormatEx(uniqueTitle, sizeof(uniqueTitle), "%s (%s)", odDisplay, odKey);
                    }
                    FormatEx(sInfoVal, sizeof(sInfoVal), "od:%d", campIdx);
                    asort.PushString(uniqueTitle);
                    smTitleToInfo.SetString(uniqueTitle, sInfoVal);
                }
            }
            #endif
           
            asort.Sort(Sort_Ascending, Sort_String);
            
            bool bAtLeastOneCustonMap = false;
            bool bHasMatch = false;
            for( int i = 0; i < asort.Length; i++ )
            {
                asort.GetString(i, slocalizedDisplayTitle, sizeof(slocalizedDisplayTitle));
                if(!smTitleToInfo.GetString(slocalizedDisplayTitle, info, sizeof(info))) continue;

                if(strlen(g_sClientFuzzyMatching[client]) > 0)
                {
                    if(StrContains(slocalizedDisplayTitle, g_sClientFuzzyMatching[client], false) == -1) continue;

                    bHasMatch = true;
                }
                else
                {
                    bAtLeastOneCustonMap = true;
                }

                menu.AddItem(info, slocalizedDisplayTitle);
            }
            
            delete asort;
            delete smTitleToInfo;
            delete smLoadedKeys;

            if(strlen(g_sClientFuzzyMatching[client]) > 0)
            {
                if(!bHasMatch) menu.AddItem("-1", Translate(client, "%t", "No matching names found", ITEMDRAW_DISABLED));
            }
            else
            {
                if( !bAtLeastOneCustonMap )
                {
                    CPrintToChat(client, "%T", "No_custom_maps_yet", client);
                    delete menu;
                    return;
                }
            }
        }
        case eMenu_Kick, eMenu_ForceSpec, eMenu_BanPlayer:
        {
            //int team = GetClientTeam(client);
            char name[MAX_NAME_LENGTH], playerid[32];

            menu.SetTitle("%T", "Choose Player", client);
            
            for(int i = 1; i <= MaxClients; i++)
            {
                if(IsClientInGame(i) && !IsFakeClient(i) /*&& (GetClientTeam(i) == team || GetClientTeam(i) == TEAM_SPECTATOR)*/)
                {
                    Format(playerid,sizeof(playerid),"%i",GetClientUserId(i));
                    if(GetClientName(i,name,sizeof(name)))
                    {
                        menu.AddItem(playerid, name);						
                    }
                }		
            }
        }
        case eMenu_Slot:
        {
            if (L4dtoolzExtension != null)
            {
                g_iCurrentSlots = L4dtoolzExtension.IntValue;
            }
            menu.SetTitle("%T", "Slot menu title", client, g_iCurrentSlots);

            int iMin = GetEffectiveSlotMin();
            int iMax = GetEffectiveSlotMax();
            for(int slot = iMin; slot <= iMax; slot++)
            {
                FormatEx(info, sizeof(info), "%d", slot);
                if(g_iCurrentSlots == slot)
                {
                    FormatEx(display, sizeof(display), "%T", "slots (current)", client, slot);
                }
                else
                {
                    FormatEx(display, sizeof(display), "%T", "slots", client, slot);
                }

                menu.AddItem(info, display);
            }
        }
        case eMenu_BanReason:
        {
            menu.SetTitle("%T", "Ban Reason", client);

            int size = sizeof(g_sBanReasonItem);
            for(int item = 0; item < size; item++)
            {
                FormatEx(info, sizeof(info), "%d", item);
                if(TranslationPhraseExists(g_sBanReasonItem[item]))
                {
                    FormatEx(display, sizeof(display), "%T", g_sBanReasonItem[item], client);
                }
                else
                {
                    FormatEx(display, sizeof(display), "%s", g_sBanReasonItem[item]);
                }

                menu.AddItem(info, display);
            }
        }
    }

    menu.ExitBackButton = true;
    menu.ExitButton = true;

    menu.DisplayAt(client, itemIndex, MENU_TIME);
}

//主頁
int Main_MenuHandler(Menu menu, MenuAction action, int param1, int param2)
{
    switch (action)
    {
        case MenuAction_Select:
        {
            char item[64];
            menu.GetItem(param2, item, sizeof(item));
            if (strcmp(item, "main") == 0)
            {
                DisplayVoteMenu(param1, eMenu_Main);
            }
            else if (strcmp(item, "difficulty") == 0)
            {
                DisplayVoteMenu(param1, eMenu_Difficulty);
            }
            else if (strcmp(item, "gamemode") == 0)
            {
                DisplayVoteMenu(param1, eMenu_GameMode);
            }
            else if (strcmp(item, "othermode") == 0)
            {
                DisplayVoteMenu(param1, eMenu_OtherMode);
            }
            else if (strcmp(item, "formation") == 0)
            {
                DisplayVoteMenu(param1, eMenu_Formation);
            }
            else if (strcmp(item, "custom") == 0)
            {
                DisplayVoteMenu(param1, eMenu_Custom);
            }
        }
        case MenuAction_DisplayItem:
        {
            static char info[64];
            static char display[128];
            menu.GetItem(param2, info, sizeof(info));	
            if (strcmp(info, "main") == 0)
            {
                Format(display, sizeof(display), "%T", "Main Vote", param1);
                return RedrawMenuItem(display);
            }
            else if (strcmp(info, "difficulty") == 0)
            {
                Format(display, sizeof(display), "%T", "Change Difficulty", param1);
                return RedrawMenuItem(display);
            }
            else if (strcmp(info, "gamemode") == 0)
            {
                Format(display, sizeof(display), "%T", "Game Mode", param1);
                return RedrawMenuItem(display);
            }
            else if (strcmp(info, "othermode") == 0)
            {
                Format(display, sizeof(display), "%T", "Other Mode", param1);
                return RedrawMenuItem(display);
            }
            else if (strcmp(info, "formation") == 0)
            {
                Format(display, sizeof(display), "%T", "AI Formation", param1);
                return RedrawMenuItem(display);
            }
            else if (strcmp(info, "custom") == 0)
            {
                Format(display, sizeof(display), "%T", "Custom Vote", param1);
                return RedrawMenuItem(display);
            }
        }
        case MenuAction_End:
        {
            delete menu;
        }
    }

    return 0;
}

//主頁的第一頁
int Main_Menu_Handle(Menu menu, MenuAction action, int param1, int param2)
{
    switch (action)
    {
        case MenuAction_Cancel:
        {
            if( param2 == MenuCancel_ExitBack )
            {
                GoToMainMenu(param1);
            }
        }
        case MenuAction_Select:
        {
            int client = param1;
            int ItemIndex = param2;

            if(!CanCreateBuiltInVotes(client))
            {
                DisplayVoteMenu(client, eMenu_Main);
                return 0;
            }

            char item[128];
            menu.GetItem(ItemIndex, item, sizeof(item));
            
            if (strcmp(item, "changemap") == 0)
			{
				DisplayVoteMenu(client, eMenu_ChangeMap, g_cClient_VoteVariable[client].m_cMenuPosition.m_iChangeMap);
			}
            else if (strcmp(item, "changecustommap") == 0)
			{
                DisplayVoteMenu(client, eMenu_ChangeCustomMap, g_cClient_VoteVariable[client].m_cMenuPosition.m_iChangeCustomMap);
			}
            else if (strcmp(item, "changechapter") == 0)
			{
                DisplayVoteMenu(client, eMenu_Chapter);
			}
            else if (strcmp(item, "restartcampaign") == 0)
			{
                ArrayList maps = new ArrayList(ByteCountToCells(LEN_MAP_NAME));
                ArrayList names = new ArrayList(ByteCountToCells(LEN_LOCALIZED_NAME));
                bool ok = CollectCurrentCampaignChapters(client, maps, names);
                if(ok && maps.Length > 0)
                {
                    maps.GetString(0, g_cBuildVote_Variable.m_sMapLevel, sizeof(CFinalBuildVoteVariable::m_sMapLevel));
                    names.GetString(0, g_cBuildVote_Variable.m_sMapDisplay, sizeof(CFinalBuildVoteVariable::m_sMapDisplay));
                    g_eVoteType = eVote_RestartCampaign;
                    CreateBuiltInVotes(client, eVote_RestartCampaign);
                }
                else
                {
                    CPrintToChat(client, "%T", "No Campaign Chapters", client);
                    DisplayVoteMenu(client, eMenu_Main);
                }
                delete maps;
                delete names;
			}
            else if (strcmp(item, "restartmap") == 0)
			{
                g_eVoteType     = eVote_RestartMap;
                CreateBuiltInVotes(client, eVote_RestartMap);
			}
            else if (strcmp(item, "pausegame") == 0)
			{
                g_cBuildVote_Variable.m_bDesiredPause = !IsGameCurrentlyPaused();
                g_eVoteType = eVote_PauseGame;
                CreateBuiltInVotes(client, eVote_PauseGame);
			}
            else if (strcmp(item, "specjoinvote") == 0)
			{
                g_cBuildVote_Variable.m_bDesiredSpecJoin = !g_bSpecParticipateVote;
                g_eVoteType = eVote_SpecJoinVote;
                CreateBuiltInVotes(client, eVote_SpecJoinVote);
			}
            else if (strcmp(item, "kick") == 0)
			{
                DisplayVoteMenu(client, eMenu_Kick);
			}
            else if (strcmp(item, "forcespec") == 0)
			{
                DisplayVoteMenu(client, eMenu_ForceSpec);
			}
            else if (strcmp(item, "hp") == 0)
			{
                g_eVoteType     = eVote_HP;
                CreateBuiltInVotes(client, eVote_HP);
			}
            else if (strcmp(item, "slot") == 0)
			{
                if (!HasAccessWithRoot(client, g_sSlotAdminFlag) && g_bSlotPlayerBlock)
                {
                    CPrintToChat(client, "%T", "Slot vote blocked", client);
                    DisplayVoteMenu(client, eMenu_Main);
                    return 0;
                }
                DisplayVoteMenu(client, eMenu_Slot);
			}
            else if (strcmp(item, "kickspec") == 0)
			{
                if (CountHumanSpectators() == 0)
                {
                    CPrintToChat(client, "%T", "No spectators", client);
                    DisplayVoteMenu(client, eMenu_Main);
                    return 0;
                }

                if (HasAccessWithRoot(client, g_sSlotAdminFlag))
                {
                    CPrintToChatAll("%t", "Admin kicked all spectators", client);
                    KickAllSpectators();
                    return 0;
                }

                if (g_bSlotPlayerBlock)
                {
                    CPrintToChat(client, "%T", "Slot vote blocked", client);
                    DisplayVoteMenu(client, eMenu_Main);
                    return 0;
                }

                g_eVoteType     = eVote_KickAllSpec;
                CreateBuiltInVotes(client, eVote_KickAllSpec);
			}
            else if (strcmp(item, "ban") == 0)
			{
                DisplayVoteMenu(client, eMenu_BanPlayer);
			}
            else
            {
                DisplayVoteMenu(client, eMenu_Main);
            }
        }
        case MenuAction_DisplayItem:
        {
            static char info[64];
            static char display[128];
            menu.GetItem(param2, info, sizeof(info));	
            if (strcmp(info, "changemap") == 0)
            {
                Format(display, sizeof(display), "%T", "changemap", param1);
                return RedrawMenuItem(display);
            }
            else if (strcmp(info, "changecustommap") == 0)
            {
                Format(display, sizeof(display), "%T", "changecustommap", param1);
                return RedrawMenuItem(display);
            }
            else if (strcmp(info, "changechapter") == 0)
            {
                Format(display, sizeof(display), "%T", "changechapter", param1);
                return RedrawMenuItem(display);
            }
            else if (strcmp(info, "restartcampaign") == 0)
            {
                Format(display, sizeof(display), "%T", "restartcampaign", param1);
                return RedrawMenuItem(display);
            }
            else if (strcmp(info, "restartmap") == 0)
            {
                Format(display, sizeof(display), "%T", "restartmap", param1);
                return RedrawMenuItem(display);
            }
            else if (strcmp(info, "pausegame") == 0)
            {
                Format(display, sizeof(display), "%T", IsGameCurrentlyPaused() ? "pausegame_resume" : "pausegame_pause", param1);
                return RedrawMenuItem(display);
            }
            else if (strcmp(info, "specjoinvote") == 0)
            {
                Format(display, sizeof(display), "%T", g_bSpecParticipateVote ? "specjoinvote_disallow" : "specjoinvote_allow", param1);
                return RedrawMenuItem(display);
            }
            else if (strcmp(info, "kick") == 0)
            {
                Format(display, sizeof(display), "%T", "kick", param1);
                return RedrawMenuItem(display);
            }
            else if (strcmp(info, "forcespec") == 0)
            {
                Format(display, sizeof(display), "%T", "forcespec", param1);
                return RedrawMenuItem(display);
            }
            else if (strcmp(info, "hp") == 0)
            {
                Format(display, sizeof(display), "%T", "hp", param1);
                return RedrawMenuItem(display);
            }
            else if (strcmp(info, "slot") == 0)
            {
                Format(display, sizeof(display), "%T", "slot", param1);
                return RedrawMenuItem(display);
            }
            else if (strcmp(info, "kickspec") == 0)
            {
                Format(display, sizeof(display), "%T", "kickspec", param1);
                return RedrawMenuItem(display);
            }
            else if (strcmp(info, "ban") == 0)
            {
                Format(display, sizeof(display), "%T", "ban", param1);
                return RedrawMenuItem(display);
            }
        }
        case MenuAction_End:
        {
            delete menu;
        }
    }

    return 0;
}

//換官方圖頁
int ChangeMap_Menu_Handle(Menu menu, MenuAction action, int param1, int param2)
{
    switch (action)
    {
        case MenuAction_Cancel:
        {
            if( param2 == MenuCancel_ExitBack )
            {
                DisplayVoteMenu(param1, eMenu_Main);
            }
        }
        case MenuAction_Select:
        {
            int client = param1;
            int ItemIndex = param2;

            g_cClient_VoteVariable[client].m_cMenuPosition.m_iChangeMap = menu.Selection;

            if(!CanCreateBuiltInVotes(client))
            {
                DisplayVoteMenu(client, eMenu_ChangeMap, g_cClient_VoteVariable[client].m_cMenuPosition.m_iChangeMap);
                return 0;
            }

            int missionIndex;
            static char sMissionIndex[4];
            static char slocalizedDisplayTitle[LEN_MISSION_NAME];
            menu.GetItem(ItemIndex, sMissionIndex, sizeof(sMissionIndex), _, slocalizedDisplayTitle, sizeof(slocalizedDisplayTitle));
            missionIndex = StringToInt(sMissionIndex);
            
            CreateDefmapMenu(client, missionIndex, slocalizedDisplayTitle);
        }
        case MenuAction_End:
        {
            delete menu;
        }
    }

    return 0;
}

//換三方圖頁
int ChangeCustomMap_Menu_Handle(Menu menu, MenuAction action, int param1, int param2)
{
    switch (action)
    {
        case MenuAction_Cancel:
        {
            if( param2 == MenuCancel_ExitBack )
            {
                DisplayVoteMenu(param1, eMenu_Main);
            }
        }
        case MenuAction_Select:
        {
            int client = param1;
            int ItemIndex = param2;

            int missionIndex;
            static char sMissionIndex[16];
            static char slocalizedDisplayTitle[LEN_LOCALIZED_NAME];
            menu.GetItem(ItemIndex, sMissionIndex, sizeof(sMissionIndex), _, slocalizedDisplayTitle, sizeof(slocalizedDisplayTitle));

            if(StrEqual(sMissionIndex, "-1"))
            {
                DisplayVoteMenu(client, eMenu_ChangeCustomMap);
                return 0;
            }

            g_cClient_VoteVariable[client].m_cMenuPosition.m_iChangeCustomMap = menu.Selection;

            if(!CanCreateBuiltInVotes(client))
            {
                DisplayVoteMenu(client, eMenu_ChangeCustomMap, g_cClient_VoteVariable[client].m_cMenuPosition.m_iChangeCustomMap);
                return 0;
            }

            #if defined _ondemand_maps_included
            if(strncmp(sMissionIndex, "od:", 3) == 0 && g_bOnDemandAvailable)
            {
                int campIndex = StringToInt(sMissionIndex[3]);
                CreateOnDemandCustomMapMenu(client, campIndex, slocalizedDisplayTitle);
                return 0;
            }
            #endif

            missionIndex = StringToInt(sMissionIndex);
            CreateCustomMapMenu(client, missionIndex, slocalizedDisplayTitle);
        }
        case MenuAction_End:
        {
            delete menu;
        }
    }

    return 0;
}

//踢人頁
int KickPlayer_Menu_Handle(Menu menu, MenuAction action, int param1, int param2)
{
    switch (action)
    {
        case MenuAction_Cancel:
        {
            if( param2 == MenuCancel_ExitBack )
            {
                DisplayVoteMenu(param1, eMenu_Main);
            }
        }
        case MenuAction_Select:
        {
            int client = param1;
            int ItemIndex = param2;

            if(!CanCreateBuiltInVotes(client))
            {
                DisplayVoteMenu(client, eMenu_Kick);
                return 0;
            }

            char item[128], name[64];
            GetMenuItem(menu, ItemIndex, item, sizeof(item), _, name, sizeof(name));
            int player = StringToInt(item);
            player = GetClientOfUserId(player);
            if(!player || !IsClientInGame(player))
            {
                CPrintToChat(client, "%T", "Not In Game", client);
                DisplayVoteMenu(client, eMenu_Kick);
                return 0;
            }

            if (player == client)
            {
                CPrintToChat(client, "%T", "Kick Yourself", client);
                DisplayVoteMenu(client, eMenu_Kick);
                return 0;
            }

            if(HasAccessWithoutRoot(player, g_sKickImmuelvl))
            {
                CPrintToChat(client, "%T", "is immune to be kicked", client, player);
                CPrintToChat(player, "%T", "tries to kick you", player, client);

                DisplayVoteMenu(client, eMenu_Kick);
                return 0;
            }
            
            g_cBuildVote_Variable.m_iInitiator_UserId = GetClientUserId(client);
            g_cBuildVote_Variable.m_iChosenPlayer_UserId = GetClientUserId(player);
            FormatEx(g_cBuildVote_Variable.m_sChosenPlayer_Name, sizeof CFinalBuildVoteVariable::m_sChosenPlayer_Name, "%s", name);
            GetClientAuthId(player, AuthId_Steam2, g_cBuildVote_Variable.m_sChosenPlayer_SteamId, sizeof(CFinalBuildVoteVariable::m_sChosenPlayer_SteamId));

            g_eVoteType     = eVote_Kick;
            CreateBuiltInVotes(client, eVote_Kick);
        }
        case MenuAction_End:
        {
            delete menu;
        }
    }

    return 0;
}

//強制旁觀頁
int ForceSpec_Menu_Handle(Menu menu, MenuAction action, int param1, int param2)
{
    switch (action)
    {
        case MenuAction_Cancel:
        {
            if( param2 == MenuCancel_ExitBack )
            {
                DisplayVoteMenu(param1, eMenu_Main);
            }
        }
        case MenuAction_Select:
        {
            int client = param1;
            int ItemIndex = param2;

            if(!CanCreateBuiltInVotes(client))
            {
                DisplayVoteMenu(client, eMenu_ForceSpec);
                return 0;
            }

            char item[128], name[64];
            GetMenuItem(menu, ItemIndex, item, sizeof(item), _, name, sizeof(name));
            int player = StringToInt(item);
            player = GetClientOfUserId(player);
            if(!player || !IsClientInGame(player))
            {
                CPrintToChat(client, "%T", "Not In Game", client);
                DisplayVoteMenu(client, eMenu_ForceSpec);
                return 0;
            }

            if (player == client)
            {
                CPrintToChat(client, "%T", "Spec Yourself", client);
                DisplayVoteMenu(client, eMenu_ForceSpec);
                return 0;
            }

            g_cBuildVote_Variable.m_iChosenPlayer_UserId = GetClientUserId(player);
            FormatEx(g_cBuildVote_Variable.m_sChosenPlayer_Name, sizeof CFinalBuildVoteVariable::m_sChosenPlayer_Name, "%s", name);
            GetClientAuthId(player, AuthId_Steam2, g_cBuildVote_Variable.m_sChosenPlayer_SteamId, sizeof(CFinalBuildVoteVariable::m_sChosenPlayer_SteamId));

            g_eVoteType     = eVote_ForceSpec;
            CreateBuiltInVotes(client, eVote_ForceSpec);
        }
        case MenuAction_End:
        {
            delete menu;
        }
    }

    return 0;
}

//伺服器增減旁觀位子頁
int Slot_Menu_Handle(Menu menu, MenuAction action, int param1, int param2)
{
    switch (action)
    {
        case MenuAction_Cancel:
        {
            if( param2 == MenuCancel_ExitBack )
            {
                DisplayVoteMenu(param1, eMenu_Main);
            }
        }
        case MenuAction_Select:
        {
            int client = param1;
            int ItemIndex = param2;

            char item[128];
            GetMenuItem(menu, ItemIndex, item, sizeof(item));
            int iDesired = StringToInt(item);

            if (L4dtoolzExtension != null)
            {
                g_iCurrentSlots = L4dtoolzExtension.IntValue;
            }

            if (iDesired == g_iCurrentSlots)
            {
                CPrintToChat(client, "%T", "Same as current slots", client, iDesired);
                DisplayVoteMenu(client, eMenu_Slot);
                return 0;
            }

            if (HasAccessWithRoot(client, g_sSlotAdminFlag))
            {
                int iOldSlots = g_iCurrentSlots;
                ApplyServerSlots(iDesired);
                CPrintToChatAll("%t", "Admin changed slots", client, iOldSlots, g_iCurrentSlots);
                return 0;
            }

            if (g_bSlotPlayerBlock)
            {
                CPrintToChat(client, "%T", "Slot vote blocked", client);
                return 0;
            }

            if(!CanCreateBuiltInVotes(client))
            {
                DisplayVoteMenu(client, eMenu_Slot);
                return 0;
            }

            g_iDesiredSlots = iDesired;

            g_eVoteType     = eVote_Slot;
            CreateBuiltInVotes(client, eVote_Slot);
        }
        case MenuAction_End:
        {
            delete menu;
        }
    }

    return 0;
}

//封禁玩家頁
int BanPlayer_Menu_Handle(Menu menu, MenuAction action, int param1, int param2)
{
    switch (action)
    {
        case MenuAction_Cancel:
        {
            if( param2 == MenuCancel_ExitBack )
            {
                DisplayVoteMenu(param1, eMenu_Main);
            }
        }
        case MenuAction_Select:
        {
            int client = param1;
            int ItemIndex = param2;

            if(!CanCreateBuiltInVotes(client))
            {
                DisplayVoteMenu(client, eMenu_BanPlayer);
                return 0;
            }

            char item[128], name[64];
            GetMenuItem(menu, ItemIndex, item, sizeof(item), _, name, sizeof(name));
            g_cClient_VoteVariable[client].m_iBanPlayer_UserId = StringToInt(item);
            g_cClient_VoteVariable[client].m_sBanPlayer_Name = name;

            DisplayVoteMenu(client, eMenu_BanReason);
        }
        case MenuAction_End:
        {
            delete menu;
        }
    }

    return 0;
}

//封禁玩家的理由頁
int BanReason_Menu_Handle(Menu menu, MenuAction action, int param1, int param2)
{
    switch (action)
    {
        case MenuAction_Cancel:
        {
            if( param2 == MenuCancel_ExitBack )
            {
                DisplayVoteMenu(param1, eMenu_BanPlayer);
            }
        }
        case MenuAction_Select:
        {
            int client = param1;
            int ItemIndex = param2;

            if(!CanCreateBuiltInVotes(client))
            {
                DisplayVoteMenu(client, eMenu_BanPlayer);
                return 0;
            }

            char item[128], reason[64];
            GetMenuItem(menu, ItemIndex, item, sizeof(item), _, reason, sizeof(reason));
            int player = g_cClient_VoteVariable[client].m_iBanPlayer_UserId;
            player = GetClientOfUserId(player);

            if(!player || !IsClientInGame(player))
            {
                CPrintToChat(client, "%T", "Not In Game", client);
                DisplayVoteMenu(client, eMenu_BanPlayer);
                return 0;
            }

            if (player == client)
            {
                CPrintToChat(client, "%T", "Ban Yourself", client);
                DisplayVoteMenu(client, eMenu_BanPlayer);
                return 0;
            }

            if(HasAccessWithoutRoot(player, g_sBanImmuelvl))
            {
                CPrintToChat(client, "%T", "is immune to be banned", client, player);
                CPrintToChat(player, "%T", "tries to ban you", player, client);

                DisplayVoteMenu(client, eMenu_BanPlayer);
                return 0;
            }

            g_cBuildVote_Variable.m_iInitiator_UserId = GetClientUserId(client);
            g_cBuildVote_Variable.m_iChosenPlayer_UserId = GetClientUserId(player);
            FormatEx(g_cBuildVote_Variable.m_sChosenPlayer_Name, sizeof CFinalBuildVoteVariable::m_sChosenPlayer_Name, "%s", g_cClient_VoteVariable[client].m_sBanPlayer_Name);
            GetClientAuthId(player, AuthId_Steam2, g_cBuildVote_Variable.m_sChosenPlayer_SteamId, sizeof(CFinalBuildVoteVariable::m_sChosenPlayer_SteamId));
            FormatEx(g_cBuildVote_Variable.m_sChosenPlayer_Reason, sizeof CFinalBuildVoteVariable::m_sChosenPlayer_Reason, "%s", reason);

            g_eVoteType     = eVote_Ban;
            CreateBuiltInVotes(client, eVote_Ban);
        }
        case MenuAction_End:
        {
            delete menu;
        }
    }

    return 0;
}

//主頁的第二頁: 選擇難度
int Difficulty_Menu_Handle(Menu menu, MenuAction action, int param1, int param2)
{
    switch (action)
    {
        case MenuAction_Cancel:
        {
            if( param2 == MenuCancel_ExitBack )
            {
                GoToMainMenu(param1);
            }
        }
        case MenuAction_Select:
        { 
            int client = param1;
            int ItemIndex = param2;

            if(!CanCreateBuiltInVotes(client))
            {
                DisplayVoteMenu(client, eMenu_Difficulty);
                return 0;
            }

            char item[128];
            GetMenuItem(menu, ItemIndex, item, sizeof(item));

            if(g_bCustomDifficultyAvailable)
            {
                if (strcmp(item, "disable") == 0)
                {
                    DisplayVoteMenu(param1, eMenu_Difficulty);
                    return 0;
                }
                int index = StringToInt(item);

                g_cClient_VoteVariable[client].m_iCustomDifficultyIndex = index;
                if(g_cClient_VoteVariable[client].m_iCustomDifficultyIndex == GetCurCustomDifficultyIndex())
                {
                    CPrintToChat(client, "%T", "Same as current difficulty", client);
                    DisplayVoteMenu(param1, eMenu_Difficulty);
                    return 0;
                }

                g_cBuildVote_Variable.m_iCustomDifficultyIndex                = g_cClient_VoteVariable[client].m_iCustomDifficultyIndex;
                g_eVoteType                                                   = eVote_Difficulty;
                CreateBuiltInVotes(client, eVote_Difficulty);
            }
            else
            {
                if (strcmp(item, "Easy") == 0)
                {
                    g_cClient_VoteVariable[client].m_sOfficialDifficulty = "Easy";
                }
                else if (strcmp(item, "Normal") == 0)
                {
                    g_cClient_VoteVariable[client].m_sOfficialDifficulty = "Normal";
                }
                else if (strcmp(item, "Hard") == 0)
                {
                    g_cClient_VoteVariable[client].m_sOfficialDifficulty = "Hard";
                }
                else if (strcmp(item, "Impossible") == 0)
                {
                    g_cClient_VoteVariable[client].m_sOfficialDifficulty = "Impossible";
                }
                else // disable
                {
                    DisplayVoteMenu(param1, eMenu_Difficulty);
                    return 0;
                }

                if(strcmp(g_cClient_VoteVariable[client].m_sOfficialDifficulty, g_sDifficulty, false) == 0 )
                {
                    CPrintToChat(client, "%T", "Same as current difficulty", client);
                    DisplayVoteMenu(param1, eMenu_Difficulty);
                    return 0;
                }

                FormatEx(g_cBuildVote_Variable.m_sOfficialDifficulty, sizeof CFinalBuildVoteVariable::m_sOfficialDifficulty, "%s", g_cClient_VoteVariable[client].m_sOfficialDifficulty);
                g_eVoteType                                                 = eVote_Difficulty;
                CreateBuiltInVotes(client, eVote_Difficulty);
            }
        }
        case MenuAction_End:
        {
            delete menu;
        }
    }

    return 0;
}

//自定義投票頁
int Custom_Menu_Handle(Menu menu, MenuAction action, int param1, int param2)
{
    switch (action)
    {
        case MenuAction_Cancel:
        {
            if( param2 == MenuCancel_ExitBack )
            {
                GoToMainMenu(param1);
            }
        }
        case MenuAction_Select:
        {
            int client = param1;
            int ItemIndex = param2;

            g_cClient_VoteVariable[client].m_cMenuPosition.m_iCustomVote = menu.Selection;

            if(!CanCreateBuiltInVotes(client))
            {
                DisplayVoteMenu(client, eMenu_Custom, g_cClient_VoteVariable[client].m_cMenuPosition.m_iCustomVote);
                return 0;
            }

            char item[128];
            menu.GetItem(ItemIndex, item, sizeof(item));
            if (strcmp(item, "disable") == 0)
            {
                DisplayVoteMenu(client, eMenu_Custom, g_cClient_VoteVariable[client].m_cMenuPosition.m_iCustomVote);
                return 0;
            }

            int index = StringToInt(item);
            g_cClient_VoteVariable[client].m_iCustomVoteIndex        = index;
            
            if(g_cClient_VoteVariable[client].m_iCustomVoteIndex == 0)
            {
                CPrintToChat(client, "%T", "You did not choose any vote", client);
                DisplayVoteMenu(client, eMenu_Custom, g_cClient_VoteVariable[client].m_cMenuPosition.m_iCustomVote);
                return 0;
            }

            if(g_aCCustomMenuData.Length < g_cClient_VoteVariable[client].m_iCustomVoteIndex)
            {
                LogError("Custom Vote Index does not exist: %d", g_cClient_VoteVariable[client].m_iCustomVoteIndex);
                CPrintToChat(client, "Error, Index does not exist: %d", g_cClient_VoteVariable[client].m_iCustomVoteIndex);
                DisplayVoteMenu(client, eMenu_Custom, g_cClient_VoteVariable[client].m_cMenuPosition.m_iCustomVote);
                return 0;
            }

            g_cBuildVote_Variable.m_iCustomVoteIndex                 = g_cClient_VoteVariable[client].m_iCustomVoteIndex;
            g_eVoteType     = eVote_MenuCustom;
            CreateBuiltInVotes(client, eVote_MenuCustom);
        }
        case MenuAction_DisplayItem:
        {
            static char info[64];
            static char display[128];
            menu.GetItem(param2, info, sizeof(info));	
            if (strcmp(info, "vote") == 0)
            {
                Format(display, sizeof(display), "%T", "vote", param1);
                return RedrawMenuItem(display);
            }
        }
        case MenuAction_End:
        {
            delete menu;
        }
    }

    return 0;
}

//builtinvotes-------------------------------

//投票資格
bool CanCreateBuiltInVotes(int client)
{
    if (g_bCvarEnable == false)
    {
        CPrintToChat(client, "%T", "Vote is disable.", client);
        return false;
    }

    if (!g_bSpecCallVote && GetClientTeam(client) <= TEAM_SPECTATOR)
    {
        CPrintToChat(client, "%T", "You are not in survivor/infected team. (C)", client);
        return false;
    }

    int count;
    for(int i = 1; i <= MaxClients; i++)
    {
        if(!IsClientInGame(i)) continue;

        if(IsFakeClient(i)) continue;

        if(!g_bSpecCallVote && GetClientTeam(i) <= TEAM_SPECTATOR) continue;

        count++;
    }

    if (count < g_iCvarVoteRequired)
    {
        CPrintToChat(client, "%T", "Not enough players", client, g_iCvarVoteRequired);
        return false;
    }

    if (IsBuiltinVoteInProgress())
    {
        CPrintToChat(client, "%T", "You cannot start vote", client);
        return false;
    }

    if (VoteDelayTimer != null)
    {
        CPrintToChat(client, "%T", "You must wait", client, g_iLocalVoteDelay);

        return false;
    }

    return true;
}

//發起投票的黑窗頁面
void CreateBuiltInVotes(int client, EVoteType eVotetype)
{
    /* create vote */
    for(int player = 0; player <= MaxClients; player++)
    {
        g_cClient_VoteVariable[player].ClearVariable();
    }

    g_hVote = CreateBuiltinVote(VoteActionHandler, BuiltinVoteType_Custom_YesNo, BuiltinVoteAction_Cancel | BuiltinVoteAction_VoteEnd | BuiltinVoteAction_End);

    char sBuffer[256];
    int target;
    for(int player = 0; player <= MaxClients; player++)
    {
        if(player > 0)
        {
            if(!IsClientInGame(player)) continue;

            if(IsFakeClient(player)) continue;

            target = player;
        }
        else
        {
            if(client == 0) target = LANG_SERVER;
            else target = client;
        }

        sBuffer[0] = '\0';
        switch(eVotetype)
        {
            case eVote_ChangeMap:
            {
                FormatEx(sBuffer, sizeof(sBuffer), "%T", "Change Map to", target, g_cBuildVote_Variable.m_sMapDisplay);
            }
            case eVote_ChangeCustomMap:
            {
                FormatEx(sBuffer, sizeof(sBuffer), "%T", "Change Map to", target, g_cBuildVote_Variable.m_sMapDisplay);
            }
            case eVote_RestartMap:
            {
                FormatEx(sBuffer, sizeof(sBuffer), "%T", "Restart Level", target);
            }
            case eVote_RestartCampaign:
            {
                FormatEx(sBuffer, sizeof(sBuffer), "%T", "Restart Campaign", target);
            }
            case eVote_GameMode:
            {
                FormatEx(sBuffer, sizeof(sBuffer), "%T", "Change GameMode Vote", target, g_cBuildVote_Variable.m_sTargetGameModeDisplay);
            }
            case eVote_Formation:
            {
                FormatEx(sBuffer, sizeof(sBuffer), "%T", "Change Formation Vote", target, g_sFormationNames[g_cBuildVote_Variable.m_iDesiredFormation]);
            }
            case eVote_SpecJoinVote:
            {
                FormatEx(sBuffer, sizeof(sBuffer), "%T", g_cBuildVote_Variable.m_bDesiredSpecJoin ? "Allow Spec Join Vote" : "Disallow Spec Join Vote", target);
            }
            case eVote_PauseGame:
            {
                FormatEx(sBuffer, sizeof(sBuffer), "%T", g_cBuildVote_Variable.m_bDesiredPause ? "Pause Game Vote" : "Resume Game Vote", target);
            }
            case eVote_Kick:
            {
                FormatEx(sBuffer, sizeof(sBuffer), "%T", "Kick Player", target, g_cBuildVote_Variable.m_sChosenPlayer_Name);
            }
            case eVote_ForceSpec:
            {
                FormatEx(sBuffer, sizeof(sBuffer), "%T", "Move Player to Spec", target, g_cBuildVote_Variable.m_sChosenPlayer_Name);
            }
            case eVote_HP:
            {
                FormatEx(sBuffer, sizeof(sBuffer), "%T", "Full Health", target);
            }
            case eVote_Slot:
            {
                FormatEx(sBuffer, sizeof(sBuffer), "%T", "Server Slots", target, g_iDesiredSlots);
            }
            case eVote_KickAllSpec:
            {
                FormatEx(sBuffer, sizeof(sBuffer), "%T", "Kick All Spectators", target);
            }
            case eVote_Ban:
            {
                FormatEx(sBuffer, sizeof(sBuffer), "%T", "Ban Player Reason", target, g_cBuildVote_Variable.m_sChosenPlayer_Name, g_cBuildVote_Variable.m_sChosenPlayer_Reason);
            }
            case eVote_Difficulty:
            {
                if(g_bCustomDifficultyAvailable)
                {
                    static char sCustomDifficultyName[128];
                    GetCustomDifficultyNameByIndex(g_cBuildVote_Variable.m_iCustomDifficultyIndex, sCustomDifficultyName, sizeof(sCustomDifficultyName));
                    FormatEx(sBuffer, sizeof(sBuffer), "%T", "Change Custom Difficulty vote title", target, sCustomDifficultyName);
                }
                else
                {
                    FormatEx(sBuffer, sizeof(sBuffer), "%T", "Change difficulty vote title", target, TranslateDifficulty(g_cBuildVote_Variable.m_sOfficialDifficulty), target);
                }
            }
            case eVote_MenuCustom:
            {
                CCustomMenuData cCustomMenuData;
                g_aCCustomMenuData.GetArray(g_cBuildVote_Variable.m_iCustomVoteIndex-1, cCustomMenuData);
                FormatEx(sBuffer, sizeof(sBuffer), "%s", cCustomMenuData.m_sTitle);
            }
        }

        if(player == 0)
        {
            SetBuiltinVoteArgument(g_hVote, sBuffer); // Sets the vote's argument for votes that support arguments
            SetBuiltinVoteInitiator(g_hVote, client); // Set the player who initiated the vote.
        }
        else
        {
            CPrintToChat(player, "%T", "Initiates Vote", player, client, sBuffer);
        }
    }

    int iNumPlayers;
    int[] iPlayers = new int[MaxClients];
    for (int i=1; i<=MaxClients; i++)
    {
        if (!IsClientInGame(i) || IsFakeClient(i) || ((!g_bSpecParticipateVote || eVotetype == eVote_KickAllSpec) && GetClientTeam(i) <= TEAM_SPECTATOR) )
        {
            continue;
        }
        
        iPlayers[iNumPlayers++] = i;
    }

    SetBuiltinVoteResultCallback(g_hVote, CallVoteResultHandler);
    DisplayBuiltinVote(g_hVote, iPlayers, iNumPlayers, VOTE_TIME);
    if(g_bL4D2Version) FakeClientCommand(client, "Vote Yes");

    if(!g_bL4D2Version) EmitSoundToAll("ui/beep_synthtone01.wav");
}

void Admin_PassBuiltInVotes(int client)
{
    if(g_hVote != null)
    {
        CPrintToChatAll("%t", "forces to pass (C)", client);

        char sBuffer[256];
        FormatEx(sBuffer, sizeof(sBuffer), "%T", "forces to pass", LANG_SERVER, client);
        DisplayBuiltinVotePass(g_hVote, sBuffer);
        CreateTimer(1.5, Timer_VotePass, _, TIMER_FLAG_NO_MAPCHANGE);
        delete g_hVote;
    }
}

void Admin_CancelBuiltInVotes(int client)
{
    if(g_hVote != null)
    {
        CPrintToChatAll("%t", "forces to cancel (C)", client);
        
        DisplayBuiltinVoteFail(g_hVote, BuiltinVoteFail_Loses);
        delete g_hVote;
    }
}

void CallVoteResultHandler(Handle vote, int num_votes, int num_clients, const int[][] client_info, int num_items, const int[][] item_info)
{
    //PrintToChatAll("CallVoteResultHandler");
    for (int i=0; i<num_items; i++)
    {
        if (item_info[i][BUILTINVOTEINFO_ITEM_INDEX] == BUILTINVOTES_VOTE_YES)
        {
            if (item_info[i][BUILTINVOTEINFO_ITEM_VOTES] > (num_votes / 2))
            {
                DisplayBuiltinVotePass(vote, "Vote Pass...");

                if(!g_bL4D2Version) EmitSoundToAll("ui/menu_enter05.wav");
                
                CreateTimer(3.0, Timer_VotePass, _, TIMER_FLAG_NO_MAPCHANGE);

                return;
            }
        }
    }

    DisplayBuiltinVoteFail(vote, BuiltinVoteFail_Loses);
    if(!g_bL4D2Version) EmitSoundToAll("ui/beep_error01.wav");
    if( g_eVoteType == eVote_MenuCustom)
    {
        if(g_aCCustomMenuData.Length < g_cBuildVote_Variable.m_iCustomVoteIndex)
        {
            LogError("Custom Vote Index does not exist: %d", g_cBuildVote_Variable.m_iCustomVoteIndex);
            return;
        }

        CCustomMenuData cCustomMenuData;
        g_aCCustomMenuData.GetArray(g_cBuildVote_Variable.m_iCustomVoteIndex-1, cCustomMenuData);
        CPrintToChatAll("%s", cCustomMenuData.m_sFailMsg);
    }
}

// 有人投票且通過時: CallVoteResultHandler -> BuiltinVoteAction_End (顯示投票未通過畫面)
// 有人投票且沒通過時: CallVoteResultHandler -> BuiltinVoteAction_End (顯示投票通過畫面)
// 有人投票且投票時間到時: CallVoteResultHandler -> BuiltinVoteAction_End (顯示投票通過或未通過畫面)
// 無人投票且投票時間到時: CallVoteResultHandler -> BuiltinVoteAction_Cancel->BuiltinVoteAction_End (顯示投票未通過畫面)
// 有人投票且被強制結束時: BuiltinVoteAction_Cancel->BuiltinVoteAction_End (沒經過CallVoteResultHandler，顯示投票未通過畫面)
// 無人投票且被強制結束時: BuiltinVoteAction_Cancel->BuiltinVoteAction_End (沒經過CallVoteResultHandler，顯示投票未通過畫面)
int VoteActionHandler(Handle vote, BuiltinVoteAction action, int param1, int param2)
{
    switch (action)
    {
        case BuiltinVoteAction_End:
        {
            delete vote;
            g_hVote = null;
            VoteEnd();
        }
        case BuiltinVoteAction_Cancel:
        {
            //DisplayBuiltinVoteFail(vote, view_as<BuiltinVoteFailReason>(param1));
        }
        case BuiltinVoteAction_Select:
        {
            //char InfoBuf[32];
            //GetBuiltinVoteItem(vote, param2, InfoBuf, sizeof(InfoBuf));
            //F1=Yes, F2=No
            //PrintToChatAll("%N %s", param1, InfoBuf);
        }
    }

    return 0;
}

void VoteEnd()
{
    g_iLocalVoteDelay = g_iCvarVoteDealy;
    delete VoteDelayTimer;
    VoteDelayTimer = CreateTimer(1.0, Timer_VoteDelay, _, TIMER_REPEAT);

    for(int player = 0; player <= MaxClients; player++)
    {
        g_cClient_VoteVariable[player].ClearVariable();
    }
}

void ResetTimer()
{
    delete VoteDelayTimer;
}

//Timer & Frame-------------------------------

//投票通過
Action Timer_VotePass(Handle timer)
{
    switch(g_eVoteType)
    {
        case eVote_ChangeMap:
        {
            ChangeLevelEx(g_cBuildVote_Variable.m_sMapLevel, "l4d2_vote_change Result");
        }
        case eVote_ChangeCustomMap:
        {
            ChangeLevelEx(g_cBuildVote_Variable.m_sMapLevel, "l4d2_vote_change Result");
        }
        case eVote_RestartCampaign:
        {
            ChangeLevelEx(g_cBuildVote_Variable.m_sMapLevel, "l4d2_vote_change RestartCampaign");
        }
        case eVote_RestartMap:
        {
            RestartRound(0);
        }
        case eVote_GameMode:
        {
            g_hConVarGameMode.SetString(g_cBuildVote_Variable.m_sTargetGameMode);
            CPrintToChatAll("%t", "GameMode Changed", g_cBuildVote_Variable.m_sTargetGameModeDisplay);
            ChangeLevelEx(g_sCurMap, "l4d2_vote_change GameMode");
        }
        case eVote_Formation:
        {
            if(g_hBotFormationMode != null)
            {
                g_hBotFormationMode.SetInt(g_cBuildVote_Variable.m_iDesiredFormation);
                CPrintToChatAll("%t", "Formation Changed", g_sFormationNames[g_cBuildVote_Variable.m_iDesiredFormation]);
            }
        }
        case eVote_SpecJoinVote:
        {
            g_hSpecParticipateVote.SetBool(g_cBuildVote_Variable.m_bDesiredSpecJoin);
            CPrintToChatAll("%t", g_cBuildVote_Variable.m_bDesiredSpecJoin ? "Spec Join Allowed" : "Spec Join Disallowed");
        }
        case eVote_PauseGame:
        {
            ApplyGamePauseState(g_cBuildVote_Variable.m_bDesiredPause);
        }
        case eVote_Kick:
        {
            int player = GetClientOfUserId(g_cBuildVote_Variable.m_iChosenPlayer_UserId);
            if(player && IsClientInGame(player))
            {
                KickClient(player, "%T", "You have been kicked due to vote", player);
            }

            CPrintToChatAll("%t", "has been kicked due to vote", g_cBuildVote_Variable.m_sChosenPlayer_Name);
            //有使用sourceban++不會記錄
            //使用BanIdentity不會立即踢人
            BanIdentity(g_cBuildVote_Variable.m_sChosenPlayer_SteamId, 
                        10, 
                        BANFLAG_AUTHID, 
                        "You have been kicked due to vote", 
                        "sm_addban", 
                        0);
        }
        case eVote_ForceSpec:
        {
            int player = GetClientOfUserId(g_cBuildVote_Variable.m_iChosenPlayer_UserId);
            if(player && IsClientInGame(player))
            {
                CPrintToChatAll("%t", "has been force spectated", g_cBuildVote_Variable.m_sChosenPlayer_Name);
                ChangeClientTeam(player, TEAM_SPECTATOR);
                CreateTimer(1.0, Timer_forcespectate, g_cBuildVote_Variable.m_iChosenPlayer_UserId, TIMER_REPEAT | TIMER_FLAG_NO_MAPCHANGE);
            }
            else
            {
                CPrintToChatAll("%t", "is not in game", g_cBuildVote_Variable.m_sChosenPlayer_Name);	
            }
        }
        case eVote_HP:
        {
            for( int i = 1; i <= MaxClients; i++ ) 
            {
                if (IsClientInGame(i) && GetClientTeam(i) == L4D_TEAM_SURVIVOR && IsPlayerAlive(i))
                 {
                    GiveHP(i);
                }
            }

            CPrintToChatAll("%t", "Give Survivors full health");	
        }
        case eVote_Slot:
        {
            int iOldSlots = g_iCurrentSlots;
            ApplyServerSlots(g_iDesiredSlots);

            CPrintToChatAll("%t", "Server Slots Changed", iOldSlots, g_iCurrentSlots);
        }
        case eVote_KickAllSpec:
        {
            KickAllSpectators();
        }
        case eVote_Ban:
        {
            int player = GetClientOfUserId(g_cBuildVote_Variable.m_iChosenPlayer_UserId);
            if(player && IsClientInGame(player))
            {
                //KickClient(player, "%T", "You have been banned due to vote", player);
                
                // 註解原因: sourceban++不會記錄
                // 使用 BanClient會立即踢人
                //BanClient(client, g_iCvarBanDuration, BANFLAG_AUTHID, reason, reason);      

                // 有使用sourceban++會記錄 (有名子顯示)
                // 使用sm_ban 會立即踢人
                ServerCommand("sm_ban #%d %d \"%s\"", g_cBuildVote_Variable.m_iChosenPlayer_UserId, g_iBanMinutes, g_cBuildVote_Variable.m_sChosenPlayer_Reason);
                
                /*
                // 不會被sourceban++記錄到數據庫中
                // 使用BanIdentity不會立即踢人
                BanIdentity(g_cBuildVote_Variable.m_sChosenPlayer_SteamId, 
                            g_iBanMinutes, 
                            BANFLAG_AUTHID, 
                            g_cBuildVote_Variable.m_sChosenPlayer_Reason, 
                            "sm_addban", 
                            0);*/
            }
            else
            {
                if(HasAccessbySteamId2(g_cBuildVote_Variable.m_sChosenPlayer_SteamId, g_sBanImmuelvl))
                {
                    CPrintToChatAll("%t", "is immune to be banned (S)", g_cBuildVote_Variable.m_sChosenPlayer_Name);
                    
                    return Plugin_Continue;
                }

                // 會被sourceban++記錄到數據庫中 (沒名子)
                ServerCommand("sm_addban %d \"%s\" \"%s\"", g_iBanMinutes, g_cBuildVote_Variable.m_sChosenPlayer_SteamId, g_cBuildVote_Variable.m_sChosenPlayer_Reason);
            }

            if(g_iBanMinutes == 0) CPrintToChatAll("%t", "banned permanently", g_cBuildVote_Variable.m_sChosenPlayer_Name);
            else CPrintToChatAll("%t", "banned temporarily", g_cBuildVote_Variable.m_sChosenPlayer_Name);
        }
        case eVote_Difficulty:
        {
            if(g_bCustomDifficultyAvailable)
            {
                LoadCustomDifficultyByIndex(g_cBuildVote_Variable.m_iCustomDifficultyIndex);
            }
            else
            {
                g_hDifficulty.SetString(g_cBuildVote_Variable.m_sOfficialDifficulty);
            }
        }
        case eVote_MenuCustom:
        {
            if(g_aCCustomMenuData.Length < g_cBuildVote_Variable.m_iCustomVoteIndex)
            {
                LogError("Custom Vote Index does not exist: %d", g_cBuildVote_Variable.m_iCustomVoteIndex);
                return Plugin_Continue;
            }

            CCustomMenuData cCustomMenuData;
            g_aCCustomMenuData.GetArray(g_cBuildVote_Variable.m_iCustomVoteIndex-1, cCustomMenuData);
            ServerCommand("%s", cCustomMenuData.m_sCmd);

            CPrintToChatAll("%s", cCustomMenuData.m_sPassMsg);
        }
    }

    return Plugin_Continue;
}

Action Timer_VoteDelay(Handle timer, any client)
{
    g_iLocalVoteDelay--;

    if(g_iLocalVoteDelay<=0)
    {
        VoteDelayTimer = null;
        return Plugin_Stop;
    }

    return Plugin_Continue;
}

Action Timer_forcespectate(Handle timer, any userid)
{
    static bool bClientJoinedTeam = false;		//did the client try to join the infected?

    int client = GetClientOfUserId(userid);
    if (!client || !IsClientInGame(client) || IsFakeClient(client)) return Plugin_Stop; //if client disconnected or is fake client

    if (g_iSpectatePenaltyCounter[client] != 0)
    {
        if (GetClientTeam(client) == TEAM_SURVIVOR || GetClientTeam(client) == TEAM_INFECTED)
        {
            ChangeClientTeam(client, 1);
            CPrintToChat(client, "%T", "You have been voted to be forcespectated", client, g_iSpectatePenaltyCounter[client]);
            bClientJoinedTeam = true;	//client tried to join the infected again when not allowed
        }
		else if(GetClientTeam(client) == TEAM_SPECTATOR && IsClientIdle(client))
		{
			L4D_TakeOverBot(client);
			ChangeClientTeam(client, TEAM_SPECTATOR);
			CPrintToChat(client, "%T", "You have been voted to be forcespectated", client, g_iSpectatePenaltyCounter[client]);
			bClientJoinedTeam = true;	//client tried to join the infected again when not allowed
		}

        g_iSpectatePenaltyCounter[client]--;
        return Plugin_Continue;
    }
    else if (g_iSpectatePenaltyCounter[client] == 0)
    {
        if (GetClientTeam(client) == TEAM_SURVIVOR || GetClientTeam(client) == TEAM_INFECTED)
        {
            ChangeClientTeam(client, TEAM_SPECTATOR);
            bClientJoinedTeam = true;
        }
        if (GetClientTeam(client) == TEAM_SPECTATOR && bClientJoinedTeam)
        {
            CPrintToChat(client, "%T", "You can join team now", client);	//only print this hint text to the spectator if he tried to join the infected team, and got swapped before
        }
        bClientJoinedTeam = false;

        g_iSpectatePenaltyCounter[client] = FORCESPECTATE_PENALTY;
        return Plugin_Stop;
    }

    return Plugin_Continue;
}

// Map Changer-------------------------------

// 換官方圖頁 (選擇關卡)
int Menu_OfficialMapHandler(Menu menu, MenuAction action, int client, int ItemIndex)
{
    switch( action )
    {
        case MenuAction_End:
            delete menu;

        case MenuAction_Cancel:
        {
            if( ItemIndex == MenuCancel_ExitBack )
            {
                DisplayVoteMenu(client, eMenu_ChangeMap, g_cClient_VoteVariable[client].m_cMenuPosition.m_iChangeMap);
            }
        }
        
        case MenuAction_Select:
        {
            if(!CanCreateBuiltInVotes(client))
            {
                DisplayVoteMenu(client, eMenu_ChangeMap, g_cClient_VoteVariable[client].m_cMenuPosition.m_iChangeMap);
                return 0;
            }
            
            int mapIndex;
            static char sMapIndex[4];
            menu.GetItem(ItemIndex, sMapIndex, sizeof(sMapIndex));
            mapIndex = StringToInt(sMapIndex);
            g_iClientMapIndex[client] = mapIndex;

            static char sMissionName[LEN_MISSION_NAME], sMapName[LEN_MAP_NAME], display[LEN_MISSION_NAME+LEN_MAP_NAME];
            LMM_GetMissionName(g_iGameMode, g_iClientMissionIndex[client], sMissionName, sizeof sMissionName);
            LMM_GetMapName(g_iGameMode, g_iClientMissionIndex[client], mapIndex, sMapName, sizeof sMapName);
            FormatEx(display, sizeof(display), "%s - %s", sMissionName, sMapName);

            FormatEx(g_cBuildVote_Variable.m_sMapLevel, sizeof CFinalBuildVoteVariable::m_sMapLevel, "%s", sMapName);
            FormatEx(g_cBuildVote_Variable.m_sMapDisplay, sizeof CFinalBuildVoteVariable::m_sMapDisplay, "%s", display);

            g_eVoteType     = eVote_ChangeMap;
            CreateBuiltInVotes(client, eVote_ChangeMap);
        }
    }

    return 0;
}

// 換三方圖頁 (選擇關卡)
int Menu_CustomMapHandler(Menu menu, MenuAction action, int client, int ItemIndex)
{
	switch( action )
	{
		case MenuAction_End:
			delete menu;

		case MenuAction_Cancel:
        {
			if( ItemIndex == MenuCancel_ExitBack )
            {
				DisplayVoteMenu(client, eMenu_ChangeCustomMap, g_cClient_VoteVariable[client].m_cMenuPosition.m_iChangeCustomMap);
            }
        }
		case MenuAction_Select:
		{
            if(!CanCreateBuiltInVotes(client))
            {
                DisplayVoteMenu(client, eMenu_ChangeCustomMap, g_cClient_VoteVariable[client].m_cMenuPosition.m_iChangeCustomMap);
                return 0;
            }

            int mapIndex;
            static char sMapIndex[8];
            menu.GetItem(ItemIndex, sMapIndex, sizeof(sMapIndex));
            mapIndex = StringToInt(sMapIndex);
            g_iClientMapIndex[client] = mapIndex;

            static char sMissionName[LEN_MISSION_NAME], sMapName[LEN_MAP_NAME], display[LEN_MISSION_NAME+LEN_MAP_NAME];
            #if defined _ondemand_maps_included
            if(g_bClientUsingOnDemand[client] && g_bOnDemandAvailable)
            {
                static char odKey[OD_MAX_KEY_LEN], odDisplay[OD_MAX_DISPLAY_LEN], chapDisplay[OD_MAX_DISPLAY_LEN];
                if(!OnDemand_GetCampaignInfo(g_iClientMissionIndex[client], odKey, sizeof(odKey), odDisplay, sizeof(odDisplay))
                    || !OnDemand_GetChapterInfo(g_iClientMissionIndex[client], mapIndex, sMapName, sizeof(sMapName), chapDisplay, sizeof(chapDisplay)))
                {
                    DisplayVoteMenu(client, eMenu_ChangeCustomMap, g_cClient_VoteVariable[client].m_cMenuPosition.m_iChangeCustomMap);
                    return 0;
                }
                FormatEx(display, sizeof(display), "%s - %s", odDisplay, chapDisplay);
            }
            else
            #endif
            {
                LMM_GetMissionName(g_iGameMode, g_iClientMissionIndex[client], sMissionName, sizeof sMissionName);
                LMM_GetMapName(g_iGameMode, g_iClientMissionIndex[client], mapIndex, sMapName, sizeof sMapName);
                FormatEx(display, sizeof(display), "%s - %s", sMissionName, sMapName);
            }

            FormatEx(g_cBuildVote_Variable.m_sMapLevel, sizeof CFinalBuildVoteVariable::m_sMapLevel, "%s", sMapName);
            FormatEx(g_cBuildVote_Variable.m_sMapDisplay, sizeof CFinalBuildVoteVariable::m_sMapDisplay, "%s", display);

            g_eVoteType     = eVote_ChangeCustomMap;
            CreateBuiltInVotes(client, eVote_ChangeCustomMap);
        }
	}
	return 0;
}

void LoadData()
{
    char sPath[PLATFORM_MAX_PATH];
    BuildPath(Path_SM, sPath, sizeof(sPath), "%s", DATA_FILE);

    if( !FileExists(sPath) )
    {
        SetFailState("File Not Found: %s", sPath);
        return;
    }

    // Load config
    KeyValues hData = new KeyValues(PLUGIN_NAME);
    if (!hData.ImportFromFile(sPath)) {
        SetFailState("File Format Not Correct: %s", sPath);
        delete hData;
    }

    if(hData.JumpToKey("Menu_1"))
    {
        g_ePluginCvar.m_bMenu1_changemap = view_as<bool>(hData.GetNum("changemap", 1));
        g_ePluginCvar.m_bMenu1_changecustommap = view_as<bool>(hData.GetNum("changecustommap", 1));
        g_ePluginCvar.m_bMenu1_changechapter = view_as<bool>(hData.GetNum("changechapter", 1));
        g_ePluginCvar.m_bMenu1_restartcampaign = view_as<bool>(hData.GetNum("restartcampaign", 1));
        g_ePluginCvar.m_bMenu1_restartmap = view_as<bool>(hData.GetNum("restartmap", 1));
        g_ePluginCvar.m_bMenu1_kick = view_as<bool>(hData.GetNum("kick", 1));
        g_ePluginCvar.m_bMenu1_forcespec = view_as<bool>(hData.GetNum("forcespec", 1));
        g_ePluginCvar.m_bMenu1_hp = view_as<bool>(hData.GetNum("hp", 1));
        g_ePluginCvar.m_bMenu1_pausegame = view_as<bool>(hData.GetNum("pausegame", 1));
        g_ePluginCvar.m_bMenu1_slot = view_as<bool>(hData.GetNum("slot", 1));
        g_ePluginCvar.m_bMenu1_specjoinvote = view_as<bool>(hData.GetNum("specjoinvote", 1));
        g_ePluginCvar.m_bMenu1_kickspec = view_as<bool>(hData.GetNum("kickspec", 1));
        g_ePluginCvar.m_bMenu1_ban = view_as<bool>(hData.GetNum("ban", 1));

        hData.GoBack();
    }
    else
    {
        SetFailState("File Format Not Correct: %s", sPath);
        delete hData;
    }

    if(hData.JumpToKey("Menu_2"))
    {
        g_ePluginCvar.m_bMenu2_difficulty_enable = view_as<bool>(hData.GetNum("difficulty_enable", 1));
        g_ePluginCvar.m_bMenu2_gamemode_enable = view_as<bool>(hData.GetNum("gamemode_enable", 1));
        g_ePluginCvar.m_bMenu2_othermode_enable = view_as<bool>(hData.GetNum("othermode_enable", 1));
        g_ePluginCvar.m_bMenu2_formation_enable = view_as<bool>(hData.GetNum("formation_enable", 1));

        hData.GoBack();
    }
    else
    {
        SetFailState("File Format Not Correct: %s", sPath);
        delete hData;
    }

    if(hData.JumpToKey("Custom"))
    {
        g_ePluginCvar.m_bCustom_vote_enable = view_as<bool>(hData.GetNum("custom_vote_enable", 1));

        g_iCustomVoteNum = hData.GetNum("num", 0);
        char sNumber[4];
        for(int index = 1; index <= g_iCustomVoteNum; index++)
        {
            IntToString(index, sNumber, sizeof(sNumber));
            if(hData.JumpToKey(sNumber))
            {
                CCustomMenuData cCustomMenuData;

                cCustomMenuData.m_iIndex = index;
                cCustomMenuData.m_bEnable = view_as<bool>(hData.GetNum("enable", 0));
                hData.GetString("title", cCustomMenuData.m_sTitle, sizeof(CCustomMenuData::m_sTitle));
                hData.GetString("cmd", cCustomMenuData.m_sCmd, sizeof(CCustomMenuData::m_sCmd));
                hData.GetString("pass_msg", cCustomMenuData.m_sPassMsg, sizeof(CCustomMenuData::m_sPassMsg));
                hData.GetString("fail_msg", cCustomMenuData.m_sFailMsg, sizeof(CCustomMenuData::m_sFailMsg));
                
                g_aCCustomMenuData.PushArray(cCustomMenuData);

                hData.GoBack();
            }
        } 

        hData.GoBack();
    }
    else
    {
        SetFailState("File Format Not Correct: %s", sPath);
        delete hData;
    }

    delete hData;
}

//Function-------------------------------

void GiveHP(int client)
{
    int attacker = L4D_GetPinnedInfected(client);
    if(attacker > 0 && IsClientInGame(attacker))
    {
        ForcePlayerSuicide(attacker);
    }

    int give_flags = GetCommandFlags("give");
    SetCommandFlags("give", give_flags & ~FCVAR_CHEAT);
    if (L4D_IsPlayerHangingFromLedge(client))//懸掛
    {
        FakeClientCommand(client, "give health");
    }
    else if (L4D_IsPlayerIncapacitated(client))//倒地
    {
        FakeClientCommand(client, "give health");
        SetEntPropFloat(client, Prop_Send, "m_healthBufferTime", GetGameTime());
        SetEntPropFloat(client, Prop_Send, "m_healthBuffer", 0.0);
    }
    else if(GetClientHealth(client) < g_iCvar_first_aid_kit_max_heal) //血量低於最大值
    {
        FakeClientCommand(client, "give health");
        SetEntPropFloat(client, Prop_Send, "m_healthBufferTime", GetGameTime());
        SetEntPropFloat(client, Prop_Send, "m_healthBuffer", 0.0);
    }

    SetCommandFlags("give", give_flags);
}

bool IsClientIdle(int client)
{
	if(GetClientTeam(client) != TEAM_SPECTATOR)
		return false;
	
	for(int i = 1; i <= MaxClients; i++)
	{
		if(IsClientInGame(i) && IsFakeClient(i) && GetClientTeam(i) == TEAM_SURVIVOR && IsPlayerAlive(i))
		{
			if(HasEntProp(i, Prop_Send, "m_humanSpectatorUserID"))
			{
				if(GetClientOfUserId(GetEntProp(i, Prop_Send, "m_humanSpectatorUserID")) == client)
						return true;
			}
		}
	}
	return false;
}

bool HasAccessWithoutRoot(int client, char[] sAcclvl)
{
	// no permissions set
	if (strlen(sAcclvl) == 0)
		return true;

	else if (StrEqual(sAcclvl, "-1"))
		return false;

	// check permissions
	int userFlags = GetUserFlagBits(client);
	if ( (userFlags & ReadFlagString(sAcclvl)))
	{
		return true;
	}

	return false;
}

bool HasAccessWithRoot(int client, char[] sAcclvl)
{
	if (strlen(sAcclvl) == 0)
		return true;

	else if (StrEqual(sAcclvl, "-1"))
		return false;

	int userFlags = GetUserFlagBits(client);
	if ( (userFlags & ReadFlagString(sAcclvl)) || (userFlags & ADMFLAG_ROOT) )
	{
		return true;
	}

	return false;
}

int GetEffectiveSlotMax()
{
	int iMax = g_iSlotMax;
	if (iMax > MaxClients) iMax = MaxClients;
	if (iMax < 1) iMax = 1;
	return iMax;
}

int GetEffectiveSlotMin()
{
	int iMax = GetEffectiveSlotMax();
	int iMin = g_iSlotMin;
	if (iMin < 1) iMin = 1;
	if (iMin > iMax) iMin = iMax;
	return iMin;
}

void ApplyServerSlots(int iDesired)
{
	if (L4dtoolzExtension == null) return;

	g_bChangingSlot = true;
	L4dtoolzExtension.SetInt(iDesired);
	if (g_cvarSvVisibleMaxPlayers != null)
	{
		g_cvarSvVisibleMaxPlayers.SetInt(iDesired);
	}
	g_iCurrentSlots = L4dtoolzExtension.IntValue;
	g_bChangingSlot = false;
	g_bHasVoteChangeSlot = true;
}

int CountHumanSpectators()
{
	int iSpecs = 0;
	for (int i = 1; i <= MaxClients; i++)
	{
		if (IsClientInGame(i) && !IsFakeClient(i) && GetClientTeam(i) == TEAM_SPECTATOR)
		{
			iSpecs++;
		}
	}
	return iSpecs;
}

void KickAllSpectators()
{
	int iSpecs = 0;
	char reason[255];
	char sName[MAX_NAME_LENGTH];

	for (int i = 1; i <= MaxClients; i++)
	{
		if (IsClientInGame(i) && !IsFakeClient(i) && GetClientTeam(i) == TEAM_SPECTATOR)
		{
			if (HasAccessWithRoot(i, g_sKickImmuelvl))
			{
				GetClientName(i, sName, sizeof(sName));
				CPrintToChatAll("%t", "ADM IMMUNE", sName);
				continue;
			}

			FormatEx(reason, sizeof(reason), "%T", "Spectator kick reason", i);
			BanClient(i, 5, BANFLAG_AUTHID, reason, reason, "No Spec, please leave");
			iSpecs++;
		}
	}

	if (iSpecs > 0)
	{
		CPrintToChatAll("%t", "All spectators kicked");
	}
}

//可以離線查詢
bool HasAccessbySteamId2(char[] steamid, char[] g_sAcclvl)
{
	// no permissions set
	if (strlen(g_sAcclvl) == 0)
		return true;

	else if (StrEqual(g_sAcclvl, "-1"))
		return false;

	// check permissions
	AdminId id = FindAdminByIdentity(AUTHMETHOD_STEAM, steamid);
	if(id == INVALID_ADMIN_ID) return false;

	int flag = id.GetFlags(Access_Real);
	if ( flag & ReadFlagString(g_sAcclvl))
	{
		return true;
	}

	return false;
}

char[] TranslateDifficulty(const char[] sDifficulty)
{
    char buffer[64];
    if (strcmp(sDifficulty, "easy", false) == 0)
    {
        FormatEx(buffer, sizeof(buffer), "Easy");
    }
    else if (strcmp(sDifficulty, "normal", false) == 0)
    {
        FormatEx(buffer, sizeof(buffer), "Normal");
    }
    else if (strcmp(sDifficulty, "hard", false) == 0) 
    {
        FormatEx(buffer, sizeof(buffer), "Advanced");
    }
    else if (strcmp(sDifficulty, "impossible", false) == 0)
    {
        FormatEx(buffer, sizeof(buffer), "Expert");
    }
    else
    {
        FormatEx(buffer, sizeof(buffer), "Unknown");
    }

    return buffer;
}

//Native-------------------------------

// native void l4d2_vote_change_Menu(int client, int menu);
public int Native_Menu(Handle plugin, int numParams)
{
    int client = GetNativeCell(1);
    EMenuType menu = view_as<EMenuType>(GetNativeCell(2));

    if (client == 0 || !IsClientInGame(client) || IsFakeClient(client))
    {
        return 0;
    }

    DisplayVoteMenu(client, menu);

    return 0;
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

void ChangeLevelEx(const char[] mapName, const char[] reason)
{
	if(g_bL4D2Version) ShutDownScriptedMode();
	#if defined _ondemand_maps_included
	if(g_bOnDemandAvailable)
	{
		OnDemand_ChangeLevel(mapName, reason);
	}
	else
	#endif
	{
		ForceChangeLevel(mapName, reason);
	}
}

bool IsGameCurrentlyPaused()
{
	if(g_bPauseLibraryAvailable)
	{
		return IsInPause();
	}
	return g_bFallbackPaused;
}

void ApplyGamePauseState(bool bPause)
{
	if(g_bPauseLibraryAvailable)
	{
		ServerCommand(bPause ? "sm_forcepause" : "sm_forceunpause");
		return;
	}

	if(g_hSvPausable != null)
	{
		g_hSvPausable.SetBool(true);
	}
	ServerCommand("pause");
	g_bFallbackPaused = bPause;
	CPrintToChatAll("%t", bPause ? "Game Paused" : "Game Resumed");
}

void AddModeMenuItems(Menu menu, int client, const char[][] modeIds, const char[][] modeNames, int count)
{
	char sBuffer[128];
	for(int i = 0; i < count; i++)
	{
		if(strcmp(modeIds[i], g_sGameMode, false) == 0)
		{
			FormatEx(sBuffer, sizeof(sBuffer), "%s【%T】", modeNames[i], "Current", client);
		}
		else
		{
			strcopy(sBuffer, sizeof(sBuffer), modeNames[i]);
		}
		menu.AddItem(modeIds[i], sBuffer);
	}
}

bool CollectCurrentCampaignChapters(int client, ArrayList maps, ArrayList names)
{
	char mName[LEN_MAP_NAME], dName[LEN_LOCALIZED_NAME];
	int numMissions = LMM_GetNumberOfMissions(g_iGameMode);
	for(int iMission = 0; iMission < numMissions; iMission++)
	{
		int numMaps = LMM_GetNumberOfMaps(g_iGameMode, iMission);
		bool matched = false;
		for(int iMap = 0; iMap < numMaps; iMap++)
		{
			LMM_GetMapName(g_iGameMode, iMission, iMap, mName, sizeof(mName));
			if(strcmp(mName, g_sCurMap, false) == 0)
			{
				matched = true;
				break;
			}
		}

		if(matched)
		{
			for(int iMap = 0; iMap < numMaps; iMap++)
			{
				LMM_GetMapName(g_iGameMode, iMission, iMap, mName, sizeof(mName));
				LMM_GetMapLocalizedDisplayName(g_iGameMode, iMission, iMap, dName, sizeof(dName), client);
				maps.PushString(mName);
				names.PushString(dName);
			}
			return true;
		}
	}

	#if defined _ondemand_maps_included
	if(g_bOnDemandAvailable)
	{
		int campCount = OnDemand_GetCampaignCount();
		for(int c = 0; c < campCount; c++)
		{
			int chCount = OnDemand_GetChapterCount(c);
			bool matched = false;
			for(int ch = 0; ch < chCount; ch++)
			{
				if(OnDemand_GetChapterInfo(c, ch, mName, sizeof(mName), dName, sizeof(dName))
					&& strcmp(mName, g_sCurMap, false) == 0)
				{
					matched = true;
					break;
				}
			}

			if(matched)
			{
				for(int ch = 0; ch < chCount; ch++)
				{
					if(OnDemand_GetChapterInfo(c, ch, mName, sizeof(mName), dName, sizeof(dName)))
					{
						maps.PushString(mName);
						names.PushString(dName);
					}
				}
				return true;
			}
		}
	}
	#endif

	return false;
}

int Chapter_Menu_Handle(Menu menu, MenuAction action, int param1, int param2)
{
	switch (action)
	{
		case MenuAction_Cancel:
		{
			if(param2 == MenuCancel_ExitBack)
			{
				DisplayVoteMenu(param1, eMenu_Main);
			}
		}
		case MenuAction_Select:
		{
			int client = param1;
			if(!CanCreateBuiltInVotes(client))
			{
				DisplayVoteMenu(client, eMenu_Chapter);
				return 0;
			}

			char sMap[LEN_MAP_NAME], sDisplay[LEN_LOCALIZED_NAME];
			menu.GetItem(param2, sMap, sizeof(sMap), _, sDisplay, sizeof(sDisplay));
			if(strcmp(sMap, "-1") == 0)
			{
				DisplayVoteMenu(client, eMenu_Main);
				return 0;
			}

			if(strcmp(sMap, g_sCurMap, false) == 0)
			{
				CPrintToChat(client, "%T", "Same as current chapter", client);
				DisplayVoteMenu(client, eMenu_Chapter);
				return 0;
			}

			FormatEx(g_cBuildVote_Variable.m_sMapLevel, sizeof(CFinalBuildVoteVariable::m_sMapLevel), "%s", sMap);
			FormatEx(g_cBuildVote_Variable.m_sMapDisplay, sizeof(CFinalBuildVoteVariable::m_sMapDisplay), "%s", sDisplay);
			g_eVoteType = eVote_ChangeMap;
			CreateBuiltInVotes(client, eVote_ChangeMap);
		}
		case MenuAction_End:
		{
			delete menu;
		}
	}
	return 0;
}

int HandleModeMenuSelection(Menu menu, MenuAction action, int param1, int param2, EMenuType menuType, const char[][] modeIds, const char[][] modeNames, int count)
{
	switch (action)
	{
		case MenuAction_Cancel:
		{
			if(param2 == MenuCancel_ExitBack)
			{
				GoToMainMenu(param1);
			}
		}
		case MenuAction_Select:
		{
			int client = param1;
			if(!CanCreateBuiltInVotes(client))
			{
				DisplayVoteMenu(client, menuType);
				return 0;
			}

			char sModeId[32];
			menu.GetItem(param2, sModeId, sizeof(sModeId));
			if(strcmp(sModeId, g_sGameMode, false) == 0)
			{
				CPrintToChat(client, "%T", "Same as current gamemode", client);
				DisplayVoteMenu(client, menuType);
				return 0;
			}

			strcopy(g_cBuildVote_Variable.m_sTargetGameMode, sizeof(CFinalBuildVoteVariable::m_sTargetGameMode), sModeId);
			strcopy(g_cBuildVote_Variable.m_sTargetGameModeDisplay, sizeof(CFinalBuildVoteVariable::m_sTargetGameModeDisplay), sModeId);
			for(int i = 0; i < count; i++)
			{
				if(strcmp(modeIds[i], sModeId, false) == 0)
				{
					strcopy(g_cBuildVote_Variable.m_sTargetGameModeDisplay, sizeof(CFinalBuildVoteVariable::m_sTargetGameModeDisplay), modeNames[i]);
					break;
				}
			}

			g_eVoteType = eVote_GameMode;
			CreateBuiltInVotes(client, eVote_GameMode);
		}
		case MenuAction_End:
		{
			delete menu;
		}
	}
	return 0;
}

int GameMode_Menu_Handle(Menu menu, MenuAction action, int param1, int param2)
{
	return HandleModeMenuSelection(menu, action, param1, param2, eMenu_GameMode, g_sGameModeIds, g_sGameModeNames, sizeof(g_sGameModeIds));
}

int OtherMode_Menu_Handle(Menu menu, MenuAction action, int param1, int param2)
{
	return HandleModeMenuSelection(menu, action, param1, param2, eMenu_OtherMode, g_sOtherModeIds, g_sOtherModeNames, sizeof(g_sOtherModeIds));
}

int Formation_Menu_Handle(Menu menu, MenuAction action, int param1, int param2)
{
	switch (action)
	{
		case MenuAction_Cancel:
		{
			if(param2 == MenuCancel_ExitBack)
			{
				GoToMainMenu(param1);
			}
		}
		case MenuAction_Select:
		{
			int client = param1;
			if(g_hBotFormationMode == null)
			{
				CPrintToChat(client, "%T", "Formation Not Loaded", client);
				GoToMainMenu(client);
				return 0;
			}

			if(!CanCreateBuiltInVotes(client))
			{
				DisplayVoteMenu(client, eMenu_Formation);
				return 0;
			}

			char sInfo[8];
			menu.GetItem(param2, sInfo, sizeof(sInfo));
			int desired = StringToInt(sInfo);
			if(desired == g_hBotFormationMode.IntValue)
			{
				CPrintToChat(client, "%T", "Same as current formation", client);
				DisplayVoteMenu(client, eMenu_Formation);
				return 0;
			}

			g_cBuildVote_Variable.m_iDesiredFormation = desired;
			g_eVoteType = eVote_Formation;
			CreateBuiltInVotes(client, eVote_Formation);
		}
		case MenuAction_End:
		{
			delete menu;
		}
	}
	return 0;
}