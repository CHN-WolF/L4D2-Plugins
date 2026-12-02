LMM_GAMEMODE g_iGameMode;

StringMap g_hCampaignByMap;
StringMap g_hNameByMap;

ArrayList g_aMapOrder;
ArrayList g_aOfficialMap_MissionNameList;

ConVar g_hConVarGameMode;
char g_sGameMode[32];

int g_iClientMapIndex[MAXPLAYERS+1];
int g_iClientMissionIndex[MAXPLAYERS+1];
bool g_bClientUsingOnDemand[MAXPLAYERS+1];

//SM API-------------------------------

void _CM_OnPluginStart()
{
	g_hConVarGameMode = FindConVar("mp_gamemode");
	g_hConVarGameMode.GetString(g_sGameMode, sizeof(g_sGameMode));
	g_hConVarGameMode.AddChangeHook(ConVarChangedCallback);

	BuildCustomMap();
}

static char g_sCurMap[64];
void _CM_OnMapStart()
{
	GetCurrentMap(g_sCurMap, sizeof(g_sCurMap));
}

void _CM_OnConfigsExecuted()
{
	g_iGameMode = LMM_GetCurrentGameMode();
}

//Cvars-------------------------------

static void ConVarChangedCallback (ConVar convar, const char[] oldValue, const char[] newValue)
{
	strcopy(g_sGameMode, sizeof(g_sGameMode), newValue);

	g_iGameMode = LMM_GetCurrentGameMode();
}

//Function-------------------------------

static void BuildCustomMap()
{
	g_aMapOrder = new ArrayList(ByteCountToCells(LEN_MAP_NAME));
	g_hNameByMap = new StringMap();
	g_hCampaignByMap = new StringMap();

	if(g_bL4D2Version)
	{
		AddMap("#L4D360UI_CampaignName_C1", "#L4D360UI_LevelName_COOP_C1M1", "c1m1_hotel");
		AddMap("#L4D360UI_CampaignName_C1", "#L4D360UI_LevelName_COOP_C1M2", "c1m2_streets");
		AddMap("#L4D360UI_CampaignName_C1", "#L4D360UI_LevelName_COOP_C1M3", "c1m3_mall");
		AddMap("#L4D360UI_CampaignName_C1", "#L4D360UI_LevelName_COOP_C1M4", "c1m4_atrium");
		AddMap("#L4D360UI_CampaignName_C2", "#L4D360UI_LevelName_COOP_C2M1", "c2m1_highway");
		AddMap("#L4D360UI_CampaignName_C2", "#L4D360UI_LevelName_COOP_C2M2", "c2m2_fairgrounds");
		AddMap("#L4D360UI_CampaignName_C2", "#L4D360UI_LevelName_COOP_C2M3", "c2m3_coaster");
		AddMap("#L4D360UI_CampaignName_C2", "#L4D360UI_LevelName_COOP_C2M4", "c2m4_barns");
		AddMap("#L4D360UI_CampaignName_C2", "#L4D360UI_LevelName_COOP_C2M5", "c2m5_concert");
		AddMap("#L4D360UI_CampaignName_C3", "#L4D360UI_LevelName_COOP_C3M1", "c3m1_plankcountry");
		AddMap("#L4D360UI_CampaignName_C3", "#L4D360UI_LevelName_COOP_C3M2", "c3m2_swamp");
		AddMap("#L4D360UI_CampaignName_C3", "#L4D360UI_LevelName_COOP_C3M3", "c3m3_shantytown");
		AddMap("#L4D360UI_CampaignName_C3", "#L4D360UI_LevelName_COOP_C3M4", "c3m4_plantation");
		AddMap("#L4D360UI_CampaignName_C4", "#L4D360UI_LevelName_COOP_C4M1", "c4m1_milltown_a");
		AddMap("#L4D360UI_CampaignName_C4", "#L4D360UI_LevelName_COOP_C4M2", "c4m2_sugarmill_a");
		AddMap("#L4D360UI_CampaignName_C4", "#L4D360UI_LevelName_COOP_C4M3", "c4m3_sugarmill_b");
		AddMap("#L4D360UI_CampaignName_C4", "#L4D360UI_LevelName_COOP_C4M4", "c4m4_milltown_b");
		AddMap("#L4D360UI_CampaignName_C4", "#L4D360UI_LevelName_COOP_C4M5", "c4m5_milltown_escape");
		AddMap("#L4D360UI_CampaignName_C5", "#L4D360UI_LevelName_COOP_C5M1", "c5m1_waterfront");
		AddMap("#L4D360UI_CampaignName_C5", "#L4D360UI_LevelName_COOP_C5M2", "c5m2_park");
		AddMap("#L4D360UI_CampaignName_C5", "#L4D360UI_LevelName_COOP_C5M3", "c5m3_cemetery");
		AddMap("#L4D360UI_CampaignName_C5", "#L4D360UI_LevelName_COOP_C5M4", "c5m4_quarter");
		AddMap("#L4D360UI_CampaignName_C5", "#L4D360UI_LevelName_COOP_C5M5", "c5m5_bridge");
		AddMap("#L4D360UI_CampaignName_C6", "#L4D360UI_LevelName_COOP_C6M1", "c6m1_riverbank");
		AddMap("#L4D360UI_CampaignName_C6", "#L4D360UI_LevelName_COOP_C6M2", "c6m2_bedlam");
		AddMap("#L4D360UI_CampaignName_C6", "#L4D360UI_LevelName_COOP_C6M3", "c6m3_port");
		AddMap("#L4D360UI_CampaignName_C7", "#L4D360UI_LevelName_COOP_C7M1", "c7m1_docks");
		AddMap("#L4D360UI_CampaignName_C7", "#L4D360UI_LevelName_COOP_C7M2", "c7m2_barge");
		AddMap("#L4D360UI_CampaignName_C7", "#L4D360UI_LevelName_COOP_C7M3", "c7m3_port");
		AddMap("#L4D360UI_CampaignName_C8", "#L4D360UI_LevelName_COOP_C8M1", "c8m1_apartment");
		AddMap("#L4D360UI_CampaignName_C8", "#L4D360UI_LevelName_COOP_C8M2", "c8m2_subway");
		AddMap("#L4D360UI_CampaignName_C8", "#L4D360UI_LevelName_COOP_C8M3", "c8m3_sewers");
		AddMap("#L4D360UI_CampaignName_C8", "#L4D360UI_LevelName_COOP_C8M4", "c8m4_interior");
		AddMap("#L4D360UI_CampaignName_C8", "#L4D360UI_LevelName_COOP_C8M5", "c8m5_rooftop");
		AddMap("#L4D360UI_CampaignName_C9", "#L4D360UI_LevelName_COOP_C9M1", "c9m1_alleys");
		AddMap("#L4D360UI_CampaignName_C9", "#L4D360UI_LevelName_COOP_C9M2", "c9m2_lots");
		AddMap("#L4D360UI_CampaignName_C10", "#L4D360UI_LevelName_COOP_C10M1", "c10m1_caves");
		AddMap("#L4D360UI_CampaignName_C10", "#L4D360UI_LevelName_COOP_C10M2", "c10m2_drainage");
		AddMap("#L4D360UI_CampaignName_C10", "#L4D360UI_LevelName_COOP_C10M3", "c10m3_ranchhouse");
		AddMap("#L4D360UI_CampaignName_C10", "#L4D360UI_LevelName_COOP_C10M4", "c10m4_mainstreet");
		AddMap("#L4D360UI_CampaignName_C10", "#L4D360UI_LevelName_COOP_C10M5", "c10m5_houseboat");
		AddMap("#L4D360UI_CampaignName_C11", "#L4D360UI_LevelName_COOP_C11M1", "c11m1_greenhouse");
		AddMap("#L4D360UI_CampaignName_C11", "#L4D360UI_LevelName_COOP_C11M2", "c11m2_offices");
		AddMap("#L4D360UI_CampaignName_C11", "#L4D360UI_LevelName_COOP_C11M3", "c11m3_garage");
		AddMap("#L4D360UI_CampaignName_C11", "#L4D360UI_LevelName_COOP_C11M4", "c11m4_terminal");
		AddMap("#L4D360UI_CampaignName_C11", "#L4D360UI_LevelName_COOP_C11M5", "c11m5_runway");
		AddMap("#L4D360UI_CampaignName_C12", "#L4D360UI_LevelName_COOP_C12M1", "C12m1_hilltop");
		AddMap("#L4D360UI_CampaignName_C12", "#L4D360UI_LevelName_COOP_C12M2", "C12m2_traintunnel");
		AddMap("#L4D360UI_CampaignName_C12", "#L4D360UI_LevelName_COOP_C12M3", "C12m3_bridge");
		AddMap("#L4D360UI_CampaignName_C12", "#L4D360UI_LevelName_COOP_C12M4", "C12m4_barn");
		AddMap("#L4D360UI_CampaignName_C12", "#L4D360UI_LevelName_COOP_C12M5", "C12m5_cornfield");
		AddMap("#L4D360UI_CampaignName_C13", "#L4D360UI_LevelName_COOP_C13M1", "c13m1_alpinecreek");
		AddMap("#L4D360UI_CampaignName_C13", "#L4D360UI_LevelName_COOP_C13M2", "c13m2_southpinestream");
		AddMap("#L4D360UI_CampaignName_C13", "#L4D360UI_LevelName_COOP_C13M3", "c13m3_memorialbridge");
		AddMap("#L4D360UI_CampaignName_C13", "#L4D360UI_LevelName_COOP_C13M4", "c13m4_cutthroatcreek");
		AddMap("#L4D360UI_CampaignName_C14", "#L4D360UI_LevelName_COOP_C14M1", "c14m1_junkyard");
		AddMap("#L4D360UI_CampaignName_C14", "#L4D360UI_LevelName_COOP_C14M2", "c14m2_lighthouse");
	}
	else
	{
		AddMap("#L4D360UI_Campaign_Hospital", 			"#L4D360UI_Chapter_Apartment", 		"l4d_hospital01_apartment");
		AddMap("#L4D360UI_Campaign_Hospital", 			"#L4D360UI_Chapter_Subway", 		"l4d_hospital02_subway");
		AddMap("#L4D360UI_Campaign_Hospital", 			"#L4D360UI_Chapter_Sewers", 		"l4d_hospital03_sewers");
		AddMap("#L4D360UI_Campaign_Hospital", 			"#L4D360UI_Chapter_Hospital", 		"l4d_hospital04_interior");
		AddMap("#L4D360UI_Campaign_Hospital", 			"#L4D360UI_Chapter_Rooftop", 		"l4d_hospital05_rooftop");
		AddMap("L4D360UI_Campaign_Hospital_VS", 		"L4D360UI_Chapter_Apartment_VS", 	"l4d_vs_hospital01_apartment");
		AddMap("L4D360UI_Campaign_Hospital_VS", 		"L4D360UI_Chapter_Subway_VS", 		"l4d_vs_hospital02_subway");
		AddMap("L4D360UI_Campaign_Hospital_VS", 		"L4D360UI_Chapter_Sewers_VS", 		"l4d_vs_hospital03_sewers");
		AddMap("L4D360UI_Campaign_Hospital_VS", 		"L4D360UI_Chapter_Hospital_VS", 	"l4d_vs_hospital04_interior");
		AddMap("L4D360UI_Campaign_Hospital_VS", 		"L4D360UI_Chapter_Rooftop_VS", 		"l4d_vs_hospital05_rooftop");

		AddMap("#L4D360UI_Campaign_Smalltown",   		"#L4D360UI_Chapter_Caves", 			"l4d_smalltown01_caves");
		AddMap("#L4D360UI_Campaign_Smalltown",   		"#L4D360UI_Chapter_Drainage", 		"l4d_smalltown02_drainage");
		AddMap("#L4D360UI_Campaign_Smalltown",   		"#L4D360UI_Chapter_Smalltown", 		"l4d_smalltown03_ranchhouse");
		AddMap("#L4D360UI_Campaign_Smalltown",   		"#L4D360UI_Chapter_MainStreet", 	"l4d_smalltown04_mainstreet");
		AddMap("#L4D360UI_Campaign_Smalltown",   		"#L4D360UI_Chapter_Boat", 			"l4d_smalltown05_houseboat");
		AddMap("L4D360UI_Campaign_Smalltown_VS",    	"L4D360UI_Chapter_Caves_VS", 		"l4d_vs_smalltown01_caves");
		AddMap("L4D360UI_Campaign_Smalltown_VS",    	"L4D360UI_Chapter_Drainage_VS", 	"l4d_vs_smalltown02_drainage");
		AddMap("L4D360UI_Campaign_Smalltown_VS",    	"L4D360UI_Chapter_Smalltown_VS", 	"l4d_vs_smalltown03_ranchhouse");
		AddMap("L4D360UI_Campaign_Smalltown_VS",    	"L4D360UI_Chapter_MainStreet_VS",  	"l4d_vs_smalltown04_mainstreet");
		AddMap("L4D360UI_Campaign_Smalltown_VS",    	"L4D360UI_Chapter_Boat_VS", 		"l4d_vs_smalltown05_houseboat");

		AddMap("#L4D360UI_Campaign_Airport",   			"#L4D360UI_Chapter_Greenhouse", 	"l4d_airport01_greenhouse");
		AddMap("#L4D360UI_Campaign_Airport",   			"#L4D360UI_Chapter_Offices", 		"l4d_airport02_offices");
		AddMap("#L4D360UI_Campaign_Airport",   			"#L4D360UI_Chapter_Garage", 		"l4d_airport03_garage");
		AddMap("#L4D360UI_Campaign_Airport",   			"#L4D360UI_Chapter_Airport", 		"l4d_airport04_terminal");
		AddMap("#L4D360UI_Campaign_Airport",   			"#L4D360UI_Chapter_Runway", 		"l4d_airport05_runway");
		AddMap("L4D360UI_Campaign_Airport_VS",   		"L4D360UI_Chapter_Greenhouse_VS", 	"l4d_vs_airport01_greenhouse");
		AddMap("L4D360UI_Campaign_Airport_VS",   		"L4D360UI_Chapter_Offices_VS", 		"l4d_vs_airport02_offices");
		AddMap("L4D360UI_Campaign_Airport_VS",   		"L4D360UI_Chapter_Garage_VS", 		"l4d_vs_airport03_garage");
		AddMap("L4D360UI_Campaign_Airport_VS",   		"L4D360UI_Chapter_Airport_VS", 		"l4d_vs_airport04_terminal");
		AddMap("L4D360UI_Campaign_Airport_VS",   		"L4D360UI_Chapter_Runway_VS", 		"l4d_vs_airport05_runway");

		AddMap("#L4D360UI_HilltopCampaignTitle",   		"#L4D360UI_Chapter_Hilltop", 		"l4d_farm01_hilltop");
		AddMap("#L4D360UI_HilltopCampaignTitle",   		"#L4D360UI_Chapter_TrainTunnel", 	"l4d_farm02_traintunnel");
		AddMap("#L4D360UI_HilltopCampaignTitle",   		"#L4D360UI_Chapter_Bridge", 		"l4d_farm03_bridge");
		AddMap("#L4D360UI_HilltopCampaignTitle",   		"#L4D360UI_Chapter_Barn", 			"l4d_farm04_barn");
		AddMap("#L4D360UI_HilltopCampaignTitle",   		"#L4D360UI_Chapter_Farm", 			"l4d_farm05_cornfield");
		AddMap("L4D360UI_HilltopCampaignTitle_VS",   	"L4D360UI_Chapter_Hilltop_VS", 		"l4d_vs_farm01_hilltop");
		AddMap("L4D360UI_HilltopCampaignTitle_VS",   	"L4D360UI_Chapter_TrainTunnel_VS", 	"l4d_vs_farm02_traintunnel");
		AddMap("L4D360UI_HilltopCampaignTitle_VS",   	"L4D360UI_Chapter_Bridge_VS", 		"l4d_vs_farm03_bridge");
		AddMap("L4D360UI_HilltopCampaignTitle_VS",   	"L4D360UI_Chapter_Barn_VS", 		"l4d_vs_farm04_barn");
		AddMap("L4D360UI_HilltopCampaignTitle_VS",   	"L4D360UI_Chapter_Farm_VS", 		"l4d_vs_farm05_cornfield");

		AddMap("#L4D360UI_Campaign_Garage",   			"#L4D360UI_Chapter_Alleys", 					"l4d_garage01_alleys");
		AddMap("#L4D360UI_Campaign_Garage",   			"#L4D360UI_Chapter_Depot", 						"l4d_garage02_lots");

		AddMap("#L4D_Mission_River_Title",   			"#L4D360UI_Chapter_Docks", 						"l4d_river01_docks");
		AddMap("#L4D_Mission_River_Title",   			"#L4D360UI_Chapter_Barge", 						"l4d_river02_barge");
		AddMap("#L4D_Mission_River_Title",   			"#L4D360UI_Chapter_Port", 						"l4d_river03_port");

		AddMap("#L4D360UI_Campaign_Lighthouse",   		"#L4D360UI_Holdout_Chapter_Lighthouse", 		"l4d_sv_lighthouse");
	}

	g_aOfficialMap_MissionNameList = new ArrayList(ByteCountToCells(LEN_MISSION_NAME));
	if(g_bL4D2Version)
	{
		g_aOfficialMap_MissionNameList.PushString("L4D2C1");
		g_aOfficialMap_MissionNameList.PushString("L4D2C2");
		g_aOfficialMap_MissionNameList.PushString("L4D2C3");
		g_aOfficialMap_MissionNameList.PushString("L4D2C4");
		g_aOfficialMap_MissionNameList.PushString("L4D2C5");
		g_aOfficialMap_MissionNameList.PushString("L4D2C6");
		g_aOfficialMap_MissionNameList.PushString("L4D2C7");
		g_aOfficialMap_MissionNameList.PushString("L4D2C8");
		g_aOfficialMap_MissionNameList.PushString("L4D2C9");
		g_aOfficialMap_MissionNameList.PushString("L4D2C10");
		g_aOfficialMap_MissionNameList.PushString("L4D2C11");
		g_aOfficialMap_MissionNameList.PushString("L4D2C12");
		g_aOfficialMap_MissionNameList.PushString("L4D2C13");
		g_aOfficialMap_MissionNameList.PushString("L4D2C14");
	}
	else
	{
		g_aOfficialMap_MissionNameList.PushString("Hospital");
		g_aOfficialMap_MissionNameList.PushString("Garage");
		g_aOfficialMap_MissionNameList.PushString("SmallTown");
		g_aOfficialMap_MissionNameList.PushString("Airport");
		g_aOfficialMap_MissionNameList.PushString("Farm");
		g_aOfficialMap_MissionNameList.PushString("River");
		g_aOfficialMap_MissionNameList.PushString("Lighthouse");
	}
}

void CreateDefmapMenu(int client, int missionIndex, char[] slocalizedDisplayTitle)
{
	g_iClientMapIndex[client] = 0;
	g_iClientMissionIndex[client] = missionIndex;

	Menu menu = new Menu(Menu_OfficialMapHandler, MENU_ACTIONS_DEFAULT);
	menu.SetTitle("- %T [%s] -", "Choose_map", client, slocalizedDisplayTitle); 
	
	static char sInfo[4];
	static char slocalizedMapDisplayName[LEN_LOCALIZED_NAME];
	int NumberOfMaps = LMM_GetNumberOfMaps(g_iGameMode, missionIndex);
	for(int mapIndex = 0; mapIndex < NumberOfMaps; mapIndex++)
	{
		FormatEx(sInfo, sizeof sInfo, "%d", mapIndex);
		LMM_GetMapLocalizedDisplayName(g_iGameMode, missionIndex, mapIndex, slocalizedMapDisplayName, sizeof slocalizedMapDisplayName, client);
		menu.AddItem(sInfo, slocalizedMapDisplayName);
	}
	
	menu.ExitBackButton = true;
	menu.DisplayAt(client, 0, MENU_TIME_FOREVER);
}

void CreateCustomMapMenu(int client, int missionIndex, char[] slocalizedDisplayTitle)
{
	g_bClientUsingOnDemand[client] = false;
	g_iClientMapIndex[client] = 0;
	g_iClientMissionIndex[client] = missionIndex;

	Menu menu = new Menu(Menu_CustomMapHandler, MENU_ACTIONS_DEFAULT | MenuAction_DisplayItem);
	menu.SetTitle("- %T [%s] -", "Choose_map", client, slocalizedDisplayTitle);
		
	static char sInfo[4];
	static char slocalizedMapDisplayName[LEN_LOCALIZED_NAME];
	int NumberOfMaps = LMM_GetNumberOfMaps(g_iGameMode, missionIndex);
	for(int mapIndex = 0; mapIndex < NumberOfMaps; mapIndex++)
	{
		FormatEx(sInfo, sizeof sInfo, "%d", mapIndex);
		LMM_GetMapLocalizedDisplayName(g_iGameMode, missionIndex, mapIndex, slocalizedMapDisplayName, sizeof slocalizedMapDisplayName, client);
		menu.AddItem(sInfo, slocalizedMapDisplayName);
	}
	
	menu.ExitBackButton = true;
	menu.DisplayAt(client, 0, MENU_TIME_FOREVER);
}

#if defined _ondemand_maps_included
void CreateOnDemandCustomMapMenu(int client, int campIndex, char[] displayTitle)
{
	g_bClientUsingOnDemand[client] = true;
	g_iClientMapIndex[client] = 0;
	g_iClientMissionIndex[client] = campIndex;

	Menu menu = new Menu(Menu_CustomMapHandler, MENU_ACTIONS_DEFAULT);
	menu.SetTitle("- %T [%s] -", "Choose_map", client, displayTitle);

	static char sInfo[8];
	static char sMapName[OD_MAX_MAP_LEN];
	static char sChapDisplay[OD_MAX_DISPLAY_LEN];
	int numChapters = OnDemand_GetChapterCount(campIndex);
	for(int chapIndex = 0; chapIndex < numChapters; chapIndex++)
	{
		if(!OnDemand_GetChapterInfo(campIndex, chapIndex, sMapName, sizeof(sMapName), sChapDisplay, sizeof(sChapDisplay)))
			continue;

		FormatEx(sInfo, sizeof(sInfo), "%d", chapIndex);
		menu.AddItem(sInfo, sChapDisplay);
	}

	menu.ExitBackButton = true;
	menu.DisplayAt(client, 0, MENU_TIME_FOREVER);
}
#endif

void AddMap(char[] sCampaign, char[] sDisplay, char[] sMap)
{
	if( IsMapValidEx(sMap) )
	{
		g_hCampaignByMap.SetString(sMap, sCampaign, false);
		g_hNameByMap.SetString(sMap, sDisplay, false);
		g_aMapOrder.PushString(sMap);
	}
}

bool IsMapValidEx(char[] map)
{
	if( map[0] == 0 ) return false;
	static char path[PLATFORM_MAX_PATH];
	return FindMap(map, path, sizeof(path)) == FindMap_Found;
}