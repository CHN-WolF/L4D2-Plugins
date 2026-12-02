Handle hRestart;//, hRestartFromVoteDetour
int iLastRoundNumber = -1, m_iRoundNumber, m_fRoundEndInterval;

enum RestartReason
{
	RestartReason_None,
	RestartReason_MissionLost
}

enum L4D2_RestartReason
{
	L4D2_RestartReason_None = 0,
	L4D2_RestartReason_MissionLost = 1,
	L4D2_RestartReason_Unknown = 2,
	L4D2_RestartReason_FinaleWon = 3,
	L4D2_RestartReason_MissionLostRematch = 4,
	L4D2_RestartReason_VersusEndRound = 5,
	L4D2_RestartReason_Transition = 6,
	L4D2_RestartReason_VersusRestart = 7,
	L4D2_RestartReason_VersusShutdown = 8,
	L4D2_RestartReason_VersusNoSwaps = 18
}
enum L4D1_RestartReason
{
	L4D1_RestartReason_None = 0,
	L4D1_RestartReason_MissionLost = 1,
	L4D1_RestartReason_FinaleWon = 3,
	L4D1_RestartReason_FinaleLost = 4,
	L4D1_RestartReason_VersusEndRound = 5,
	L4D1_RestartReason_Transition = 6,
	L4D1_RestartReason_VersusShutdown = 7
}

int g_iVersusScore[2];
char g_sCurrentMap[256];

//SM API-------------------------------

void _RL_OnPluginStart()
{
	LoadGameData();

	HookEvent("round_start_post_nav", round_start_post_nav, EventHookMode_PostNoCopy);
}

void _RL_OnMapStart()
{
	GetCurrentMap(g_sCurrentMap, sizeof(g_sCurrentMap));
}

void _RL_OnConfigsExecuted()
{
	if(g_bL4D2Version) L4D2_GetVersusCampaignScores(g_iVersusScore);
}

void _RL_OnMapEnd()
{
	iLastRoundNumber = -1;
}

void LoadGameData()
{
	GameData gamedata = new GameData(GAMEDATA_FILE);

	if(!gamedata)
		SetFailState( "Can't load gamedata \"%s.txt\" or not found", GAMEDATA_FILE );
	if((m_iRoundNumber = gamedata.GetOffset("CDirector::m_iRoundNumber")) == -1)
		SetFailState( "Offset CDirector::m_iRoundNumber invalid." );
	if((m_fRoundEndInterval = gamedata.GetOffset("CDirector::m_fRoundEndInterval")) == -1)
		SetFailState( "Offset CDirector::m_fRoundEndInterval invalid." );
		
	StartPrepSDKCall(SDKCall_Raw);
	PrepSDKCall_SetFromConf(gamedata, SDKConf_Signature, "EndScenario");
	PrepSDKCall_AddParameter(SDKType_PlainOldData, SDKPass_Plain);
	if(!(hRestart = EndPrepSDKCall())) SetFailState("Signature EndScenario invalid.");

	delete gamedata;
}

// Event-------------------------------

// Reserve the round number
static void round_start_post_nav(Event event, char[]name, bool dontBroadcast)
{
	if(iLastRoundNumber != -1)
	{
		StoreToAddress(L4D_GetPointer(POINTER_DIRECTOR)+view_as<Address>(m_iRoundNumber), iLastRoundNumber, NumberType_Int8);

		iLastRoundNumber = -1;
	}
}

//Function-------------------------------

void RestartRound(int args)
{
	if(args)
	{
		char s[12];
		GetCmdArg(1, s, sizeof s);
		RestartGame(view_as<L4D2_RestartReason>(StringToInt(s)));
	}
	else
	{
		if(g_bL4D2Version)
		{
			if(L4D2_IsGenericCooperativeMode()) 
			{
				RestartGame(L4D2_RestartReason_MissionLost);
			}
			else if(L4D_IsVersusMode()) 
			{
				if(iLastRoundNumber != -1) return; // A restart in progress, jump out

				L4D2_SetVersusCampaignScores(g_iVersusScore);
				iLastRoundNumber = LoadFromAddress(L4D_GetPointer(POINTER_DIRECTOR)+view_as<Address>(m_iRoundNumber), NumberType_Int8);				
				ServerCommand("changelevel %s", g_sCurrentMap);
			}
			else if(L4D2_IsScavengeMode()) 
			{
				ShutDownScriptedMode();
				ForceChangeLevel(g_sCurrentMap, "l4d2_vote_change result");
			}
			else
			{
				RestartGame(L4D2_RestartReason_None);
			}
		}
		else
		{
			if ( L4D_IsCoopMode() )
			{
				RestartGame_L4D1(L4D1_RestartReason_MissionLost);
			}
			else if(L4D_IsVersusMode()) 
			{
				ShutDownScriptedMode();
				ForceChangeLevel(g_sCurrentMap, "l4d2_vote_change result");
			}
			else
			{
				RestartGame_L4D1(L4D1_RestartReason_None);
			}
		}

	}
}

static void RestartGame(L4D2_RestartReason i)
{
	Address p = L4D_GetPointer(POINTER_DIRECTOR);
	SDKCall(hRestart, p, i);
	StoreToAddress(p+view_as<Address>(m_fRoundEndInterval), 1.0, NumberType_Int32);
}

static void RestartGame_L4D1(L4D1_RestartReason i)
{
	Address p = L4D_GetPointer(POINTER_DIRECTOR);
	SDKCall(hRestart, p, i);
	StoreToAddress(p+view_as<Address>(m_fRoundEndInterval), 1.0, NumberType_Int32);
}