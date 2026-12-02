#define MENU_TIME MENU_TIME_FOREVER
#define VOTE_TIME 20
#define FORCESPECTATE_PENALTY 5
#define SLOT_MIN 4
#define SLOT_MAX MaxClients

char g_sBanReasonItem[][] = 
{
    "Cheat",
    "Insult",
    "Advertis",
    "Asshole",
    "Suck my dick",
    "Other reason",
};

char g_sOfficialDifficulty[][] = 
{
    "Easy",
    "Normal",
    "Hard",
    "Impossible",
};

#if !defined _l4d2_custom_difficulty_included_
	native bool GetCustomDifficultyNameByIndex(int index, char[] buffer, int maxlength);
    native int GetCurCustomDifficultyIndex();
    native int GetCustomDifficultyTotal();
    native bool LoadCustomDifficultyByIndex(int index);
#endif

void _VA_AskPluginLoad2()
{
    MarkNativeAsOptional("GetCustomDifficultyNameByIndex");
    MarkNativeAsOptional("GetCurCustomDifficultyIndex");
    MarkNativeAsOptional("GetCustomDifficultyTotal");
    MarkNativeAsOptional("LoadCustomDifficultyByIndex");
    MarkNativeAsOptional("IsInPause");
}

native bool IsInPause();

// Variable

ConVar g_hDifficulty;
char g_sDifficulty[64];

ConVar L4dtoolzExtension, g_cvarSvVisibleMaxPlayers, g_hBotFormationMode, g_hSvPausable;
int g_iCurrentSlots;
bool g_bChangingSlot, g_bHasVoteChangeSlot, g_bSlotLock, g_bFallbackPaused;

enum EMenuType
{
    eMenu_None = 0,
    eMenu_Main,
    eMenu_Difficulty,
    eMenu_Custom,
    eMenu_ChangeMap,
    eMenu_ChangeCustomMap,
    eMenu_Chapter,
    eMenu_GameMode,
    eMenu_OtherMode,
    eMenu_Formation,
    eMenu_Kick,
    eMenu_ForceSpec,
    eMenu_Slot,
    eMenu_BanPlayer,
    eMenu_BanReason,
    
    //eMenu_SILimit,
}

enum EVoteType
{
    eVote_None,
    eVote_ChangeMap,
    eVote_ChangeCustomMap,
    eVote_RestartMap,
    eVote_RestartCampaign,
    eVote_GameMode,
    eVote_Formation,
    eVote_SpecJoinVote,
    eVote_PauseGame,
    eVote_Kick,
    eVote_ForceSpec,
    eVote_HP,
    eVote_Slot,
    eVote_KickAllSpec,
    eVote_Ban,
    eVote_Difficulty,
    eVote_MenuCustom,
}
EVoteType g_eVoteType = eVote_None;

enum struct CMenuPosition
{
    int m_iChangeMap;
    int m_iChangeCustomMap;
    int m_iCustomVote;
}

enum struct CCustomMenuData
{
    int m_iIndex;
    bool m_bEnable;
    char m_sTitle[128];
    char m_sCmd[256];
    char m_sPassMsg[256];
    char m_sFailMsg[256];
}

ArrayList
    g_aCCustomMenuData;

enum struct CBuildVoteVariable
{
    CMenuPosition m_cMenuPosition;

    int m_iBanPlayer_UserId;
    char m_sBanPlayer_Name[MAX_NAME_LENGTH];
    char m_sBanPlayer_Reason[MAX_NAME_LENGTH];

    char m_sOfficialDifficulty[64];
    int m_iCustomDifficultyIndex;

    int m_iCustomVoteIndex;

    void ClearVariable()
    {
        this.m_cMenuPosition.m_iChangeMap = 0;
        this.m_cMenuPosition.m_iChangeCustomMap = 0;
        this.m_cMenuPosition.m_iCustomVote = 0;

        this.m_iBanPlayer_UserId        = 0;
        this.m_sBanPlayer_Name[0]       = '\0';
        this.m_sBanPlayer_Reason[0]     = '\0';
        FormatEx(this.m_sOfficialDifficulty, sizeof(this.m_sOfficialDifficulty), "%s", g_sDifficulty);
        //sm1.12 之後的一些編譯器版本字串長度如果不一樣會導致遊戲崩潰
        //this.m_sOfficialDifficulty      = g_sDifficulty;
        this.m_iCustomDifficultyIndex   = 0;

        this.m_iCustomVoteIndex         = 0;
    }
}
CBuildVoteVariable g_cClient_VoteVariable[MAXPLAYERS+1];

enum struct CFinalBuildVoteVariable
{
    int m_iInitiator_UserId;
    int m_iChosenPlayer_UserId;
    char m_sChosenPlayer_Name[MAX_NAME_LENGTH];
    char m_sChosenPlayer_SteamId[MAX_NAME_LENGTH];
    char m_sChosenPlayer_Reason[MAX_NAME_LENGTH];
    char m_sMapLevel[LEN_MAP_NAME];
    char m_sMapDisplay[LEN_MISSION_NAME+LEN_MAP_NAME];

    char m_sOfficialDifficulty[64];
    int  m_iCustomDifficultyIndex;

    int m_iCustomVoteIndex;

    char m_sTargetGameMode[32];
    char m_sTargetGameModeDisplay[64];
    int  m_iDesiredFormation;
    bool m_bDesiredSpecJoin;
    bool m_bDesiredPause;
}
CFinalBuildVoteVariable g_cBuildVote_Variable;

int 
    g_iCustomVoteNum;

//SM API-------------------------------

void _VA_OnPluginStart()
{
    g_hDifficulty = FindConVar("z_difficulty");

    GetofficialCvars();
    g_hDifficulty.AddChangeHook(ConVarChanged_OfficialCvars);

    g_aCCustomMenuData = new ArrayList(sizeof(CCustomMenuData));
}

bool g_bCustomDifficultyAvailable;
bool g_bOnDemandAvailable;
bool g_bPauseLibraryAvailable;
void _VA_OnAllPluginsLoaded()
{
    L4dtoolzExtension = FindConVar("sv_maxplayers");
    if (L4dtoolzExtension == null)
        LogMessage("Could not find ConVar \"sv_maxplayers\". you should install L4dtoolz: https://github.com/accelerator74/l4dtoolz/releases or \"server slots\" vote is blocked");   

    g_cvarSvVisibleMaxPlayers = FindConVar("sv_visiblemaxplayers");
    if(g_cvarSvVisibleMaxPlayers == null)
        SetFailState("Could not find ConVar \"sv_visiblemaxplayers\".");

    g_hBotFormationMode = FindConVar("l4d2_bot_ai_formation_mode");
    g_hSvPausable = FindConVar("sv_pausable");
        
    OtherGetCvars();
    if(L4dtoolzExtension != null) L4dtoolzExtension.AddChangeHook(ConVarChanged_OtherCvars);

    g_bCustomDifficultyAvailable = LibraryExists("l4d2_custom_difficulty");
    g_bOnDemandAvailable = LibraryExists("ondemand_maps");
    g_bPauseLibraryAvailable = LibraryExists("pause");
}

stock void _VA_OnLibraryRemoved()
{
	g_bCustomDifficultyAvailable = LibraryExists("l4d2_custom_difficulty");
	g_bOnDemandAvailable = LibraryExists("ondemand_maps");
	g_bPauseLibraryAvailable = LibraryExists("pause");
}

stock void _VA_OnLibraryAdded()
{
	g_bCustomDifficultyAvailable = LibraryExists("l4d2_custom_difficulty");
	g_bOnDemandAvailable = LibraryExists("ondemand_maps");
	g_bPauseLibraryAvailable = LibraryExists("pause");
}

//SM API-------------------------------

void _VA_OnMapStart()
{
    delete g_aCCustomMenuData;
    g_aCCustomMenuData = new ArrayList(sizeof(CCustomMenuData));
}

//Cvars-------------------------------

static void ConVarChanged_OfficialCvars(ConVar hCvar, const char[] sOldVal, const char[] sNewVal)
{
	GetofficialCvars();
}

static void GetofficialCvars()
{
    g_hDifficulty.GetString(g_sDifficulty, sizeof(g_sDifficulty));
}

static void ConVarChanged_OtherCvars(ConVar convar, const char[] oldValue, const char[] newValue)
{
    if (g_bChangingSlot) return;

    if (g_bSlotLock && g_bHasVoteChangeSlot && L4dtoolzExtension != null)
    {
        g_bChangingSlot = true;
        L4dtoolzExtension.SetInt(g_iCurrentSlots);
        if (g_cvarSvVisibleMaxPlayers != null)
        {
            g_cvarSvVisibleMaxPlayers.SetInt(g_iCurrentSlots);
        }
        g_bChangingSlot = false;
        return;
    }

    OtherGetCvars();
}

static void OtherGetCvars()
{
    if(L4dtoolzExtension != null) g_iCurrentSlots                         = L4dtoolzExtension.IntValue;
}

//Function-------------------------------