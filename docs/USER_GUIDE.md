[中文](使用说明.md) | **English** | [Back to Overview](README_EN.md)

# User Guide

This guide covers **prerequisites**, **installation steps**, **detailed changes over upstream plugins**, **all in-game and console commands**, and **complete ConVar references** for every plugin in `L4D2-Plugins`.

---

## 1. Prerequisites & Dependencies

Review the required extensions, library plugins, and companion files before deploying:

| Plugin | Required Prerequisites | Optional Integrations | Behavior if Optional Is Missing |
| :--- | :--- | :--- | :--- |
| **Base Runtime** | MetaMod:Source + **SourceMod 1.11+** (bundled `.smx` binaries are compiled on SourceMod 1.12) | — | SourceMod plugins cannot load |
| **`l4d2_bot_ai_suite.smx`** | **Left 4 DHooks Direct** (`left4dhooks.smx`) | 1. **DHooks** + bundled `gamedata/l4d2_bot_ai_suite.txt`<br>2. **Actions** extension (`actions.ext`)<br>3. Bundled **`l4d2_item_hint.smx`** | Without DHooks/gamedata, nav-area spit/fire blocking is skipped; without Actions, safe-revive pausing is skipped; without `l4d2_item_hint`, bot auto-marking is skipped |
| **`l4d2_item_hint.smx`** | **Left 4 DHooks Direct**, bundled `gamedata/l4d2_item_hint.txt` & `translations/l4d2_item_hint.phrases.txt` | `LMC` overlay model plugin | Missing gamedata causes `SetFailState` on load |
| **`l4d2_vote_change.smx`** | **Left 4 DHooks Direct**, **builtinvotes**, **sourcescramble**, **`l4d2_mission_manager.smx`**, map phrase files (`maps_*.phrases` / `missions_*.phrases`) | 1. **`l4dtoolz`** (`sv_maxplayers`)<br>2. `l4d2_custom_difficulty.smx`<br>3. [`l4d2_ondemand_maps`](https://github.com/CHN-WolF/l4d2_ondemand_maps)<br>4. `pause.smx` | Without `l4dtoolz`, Server Slots & `!slots` are disabled; without `l4d2_ondemand_maps`, only mounted custom maps appear; without `pause.smx`, falls back to native `sv_pausable` |
| **`sm_l4d_mapchanger.smx`** | **Left 4 DHooks Direct**, **`l4d2_mission_manager.smx`**, bundled **`translations/**/basevotes.phrases.txt`** & `sm_l4d_mapchanger.phrases.txt`, `maps_*.phrases`, `missions_*.phrases` | [`l4d2_ondemand_maps`](https://github.com/CHN-WolF/l4d2_ondemand_maps) | Keep `translations/**/basevotes.phrases.txt` even if `basevotes.smx` is removed, or map-change messages will report missing phrases |

---

## 2. Installation

This repository contains only **original and modified plugins**. Install unmodified third-party prerequisites (`Left 4 DHooks Direct`, `builtinvotes`, `sourcescramble`, `l4d2_mission_manager`, `l4dtoolz`, `Actions`, `pause`, etc.) from their official releases first. Plugin config files under `cfg/sourcemod/*.cfg` are generated automatically on first boot.

1. **Install the plugins**:
   - Copy and merge the `addons/` folder of each desired package into your server's `left4dead2/addons/` directory:
     - `l4d2_bot_ai_suite/addons/`
     - `l4d2_item_hint/addons/` (recommended alongside `l4d2_bot_ai_suite` for automatic SI/Tank/Witch and button marking)
     - `l4d2_vote_change/addons/`
     - `sm_l4d_mapchanger/addons/`
2. **Install companion server CVars**:
   - Copy `cfg/l4d2_custom_cvars.cfg` into `left4dead2/cfg/`.
   - Add `exec l4d2_custom_cvars.cfg` to your `left4dead2/cfg/server.cfg`.
3. **Optional: On-Demand Custom Map Loading**:
   - To vote and switch into large custom campaign libraries without pre-mounting all VPKs at startup, install the companion repository [`CHN-WolF/l4d2_ondemand_maps`](https://github.com/CHN-WolF/l4d2_ondemand_maps). Both `l4d2_vote_change` and `sm_l4d_mapchanger` detect and integrate with it automatically.

---

## 3. Plugin Details (Changes, Commands & ConVars)

### 1. Survivor Bot AI Suite (`l4d2_bot_ai_suite`)

- **Origin & Version**: Original, `v1.10.0` (12-module unified architecture)
- **Config File**: `cfg/sourcemod/l4d2_bot_ai_suite.cfg`

#### Commands

| Command | Access | Description |
| :--- | :---: | :--- |
| `!trigger` | Everyone | Dispatches the nearest idle bot to walk over and activate the targeted or nearby switch/finale radio |
| `!crown` | Everyone | Orders a nearby loaded shotgun or sniper bot to immediately eliminate a calm Witch |

#### ConVar Reference (96 ConVars)

##### 1.1 Human-Like Combat & Vision (`combat.inc`, 24 ConVars)

| ConVar | Default | Description |
| :--- | :---: | :--- |
| `l4d2_bot_ai_combat_enable` | `"1"` | Master toggle for smooth 360° human-like combat and teammate cover |
| `l4d2_bot_ai_combat_turn_speed` | `"480.0"` | Normal turning speed (deg/s; recommended `380–580`) |
| `l4d2_bot_ai_combat_urgent_turn_speed` | `"760.0"` | Urgent turning speed when rescuing pinned teammates or facing point-blank threats (deg/s) |
| `l4d2_bot_ai_combat_reaction_delay` | `"0.13"` | Human-like reaction delay when spotting a new flank/rear target (seconds) |
| `l4d2_bot_ai_combat_aim_sway` | `"1.1"` | Subtle handheld crosshair sway amplitude (degrees; `0` = off) |
| `l4d2_bot_ai_combat_human_fov` | `"95.0"` | Half-angle of forward vision cone (degrees; `95` = `190°` forward FOV, no wallhack) |
| `l4d2_bot_ai_combat_hear_range` | `"230.0"` | Rear blind-spot hearing radius for close threats (still requires unobstructed line of sight) |
| `l4d2_bot_ai_combat_ci_range` | `"650.0"` | Max range to engage visible Common Infected |
| `l4d2_bot_ai_combat_si_range` | `"1000.0"` | Max range to prioritize visible Special Infected |
| `l4d2_bot_ai_combat_pin_range` | `"1200.0"` | Max range to rescue pinned teammates |
| `l4d2_bot_ai_combat_cover_range` | `"650.0"` | Max firing distance when covering teammates' backs or reloads/channeling |
| `l4d2_bot_ai_combat_vip_cover_radius` | `"360.0"` | Threat intercept radius around teammates healing, reviving, defibbing, deploying ammo, or pouring gas |
| `l4d2_bot_ai_combat_reload_cover_radius` | `"280.0"` | Threat cover radius around a reloading teammate |
| `l4d2_bot_ai_combat_stagger_reload` | `"1"` | Staggered reloading (bots with remaining ammo delay reloading while a teammate reloads/heals) |
| `l4d2_bot_ai_combat_riot_flank` | `"1"` | Shove and flank behind bulletproof Riot Infected instead of wasting front shots |
| `l4d2_bot_ai_combat_shove_dist` | `"88.0"` | Distance threshold to shove point-blank Common Infected |
| `l4d2_bot_ai_combat_boomer_safe_dist` | `"175.0"` | Distance within which bots shove instead of popping Boomers near survivors |
| `l4d2_bot_ai_combat_deadstop_chance` | `"65"` | Human-like success chance (`0–100`) to deadstop pouncing Hunters/Jockeys |
| `l4d2_bot_ai_unlimited_ammo` | `"1"` | Unlimited primary reserve ammo for bots (skips M60) |
| `l4d2_bot_ai_keep_primary` | `"1"` | Allow melee/chainsaw swaps only for close-range threats (`≤125u`, no Boomer/Tank/Witch), keeping the primary weapon equipped in all other situations |
| `l4d2_bot_ai_m60_no_drop` | `"1"` | Keep bot M60 when 150 rounds run empty, auto-switch to secondary, and refill back to 150 at ammo piles (compatible with `l4d2_M60_nodrop_ammopile_patch`) |
| `l4d2_bot_ai_combat_charger_dodge` | `"1"` | Actively sidestep to a safe side when a Charger begins charging toward the bot |
| `l4d2_bot_ai_combat_tank_kite` | `"1"` | Kite Tanks at a safe distance with continuous shoot-while-retreating, NavMesh BFS corner escape, and brief point-blank punch-dodge bursts |
| `l4d2_bot_ai_combat_tank_safe_dist` | `"600.0"` | Minimum safe distance maintained from Tanks (continuously shoots while retreating, using brief forward bursts under `<195u` or fast-closing `<235u` punch danger) |

##### 1.2 Squad Assist, Catch-Up, Smart Jumping, Fireline Avoidance, Elevation & SI Marking (`squad_assist.inc` / `jump_assist.inc` / core, 11 ConVars)

| ConVar | Default | Description |
| :--- | :---: | :--- |
| `l4d2_bot_ai_catchup_dist` | `"280.0"` | Distance threshold at which lagging bots enter fast run-and-gun catch-up behind an advancing human (`0` = off) |
| `l4d2_bot_ai_smart_jump` | `"1"` | Replay verified human jump shortcuts and proactively crouch-jump over low obstacles/ledges instead of taking long detours |
| `l4d2_bot_ai_avoid_fireline` | `"1"` | Actively avoid human lines of fire (never cross muzzles; crouch in narrow 1-lane halls) |
| `l4d2_bot_ai_elevation_regroup` | `"1"` | Prioritize moving onto the human's elevated platform/stairs during waves |
| `l4d2_bot_ai_ladder_queue` | `"1"` | Queue bots one-by-one on ladders while waiting bots hold cover |
| `l4d2_bot_ai_pin_rescue` | `"1"` | Actively flank around walls to gain line of sight on pinned teammates |
| `l4d2_bot_ai_pin_rescue_range` | `"1400.0"` | Max response distance for wall-flank pin rescues |
| `l4d2_bot_ai_si_spot_range` | `"1000.0"` | Max range to spot SI and share targets across the team |
| `l4d2_bot_ai_si_voice` | `"2"` | Built-in survivor SI voice callouts (`0` = off, `1` = bots only, `2` = humans & bots) |
| `l4d2_bot_ai_si_voice_cooldown` | `"3.5"` | Minimum team-wide interval between voice callouts (seconds) |
| `l4d2_bot_ai_si_auto_mark` | `"1"` | Automatically call `l4d2_item_hint` when a bot visually spots an SI/Tank/Witch (no wallhack or spam) |

##### 1.3 Walk-to-Pickup Scavenging & Auto-Trigger (`scavenge.inc` / `autotrigger.inc`, 23 ConVars)

| ConVar | Default | Description |
| :--- | :---: | :--- |
| `l4d2_bot_ai_scavenge_enable` | `"1"` | Master toggle for walking up to visible supplies to pick them up |
| `l4d2_bot_ai_scavenge_range` | `"600.0"` | Max detection range for visible supplies |
| `l4d2_bot_ai_scavenge_pickup_dist` | `"96.0"` | Horizontal reach required before picking up (fits tables/wall cabinets; no remote vacuum) |
| `l4d2_bot_ai_scavenge_leash` | `"700.0"` | Max distance a bot may wander from humans while scavenging |
| `l4d2_bot_ai_scavenge_threat_range` | `"500.0"` | Pause scavenging when visible SI/Tank/startled Witch is within this range |
| `l4d2_bot_ai_scavenge_drop_grace` | `"6.0"` | Grace period (seconds) before bots pick up player-dropped items |
| `l4d2_bot_ai_scavenge_meds` | `"1"` | Pick up medkits, defibrillators, and upgrade packs |
| `l4d2_bot_ai_scavenge_pills` | `"1"` | Pick up pain pills and adrenaline |
| `l4d2_bot_ai_scavenge_throwables` | `"1"` | Pick up Molotovs, pipe bombs, and bile jars |
| `l4d2_bot_ai_scavenge_laser` | `"1"` | Walk up to laser sight boxes when primary weapon lacks a laser |
| `l4d2_bot_ai_scavenge_upg_ammo` | `"1"` | Walk up to deployed incendiary/explosive ammo packs to load special ammo |
| `l4d2_bot_ai_scavenge_t3` | `"1"` | Actively upgrade to T3 weapons (M60 / Grenade Launcher capped at 1 per bot squad / Chainsaw) while politely yielding to nearby humans |
| `l4d2_bot_ai_scavenge_t3_yield_dist` | `"220.0"` | Distance within which bots always yield a T3 pickup to a living human who lacks that T3 slot |
| `l4d2_bot_ai_scavenge_t3_yield_time` | `"4.0"` | Seconds bots wait after spotting a T3 weapon while a human is within 480u (continues yielding if human walks toward it) |
| `l4d2_bot_ai_scavenge_ammo_pile` | `"1"` | Walk up to ammo piles to refill empty/low M60 back to 150 rounds (or normal primaries when unlimited ammo is off) |
| `l4d2_bot_ai_trigger_enable` | `"1"` | Master toggle for walking up to trigger official/custom map switches |
| `l4d2_bot_ai_trigger_range` | `"450.0"` | Max distance to detect and walk to a switch |
| `l4d2_bot_ai_trigger_threat_range` | `"450.0"` | Prioritize combat over switches when SI/Tank is within this range |
| `l4d2_bot_ai_trigger_with_humans` | `"1"` | `0` = all-bot teams only, `1` = also trigger regular switches when humans are alive |
| `l4d2_bot_ai_trigger_finale_with_humans` | `"0"` | `0` = never start finale radios unilaterally while humans are alive, `1` = allow |
| `l4d2_bot_ai_trigger_cooldown` | `"20.0"` | Cooldown before re-triggering the same switch (seconds) |
| `l4d2_bot_ai_trigger_announce` | `"1"` | Announce in chat when a bot triggers a switch |
| `l4d2_bot_ai_trigger_auto_mark` | `"1"` | Automatically mark triggered switch positions via `l4d2_item_hint` |

##### 1.4 Physical Door Closing, Hazard Avoidance, Safe Revive, Tactical Healing, Horde Tactics, Witch Control & Radio Fix (38 ConVars)

| ConVar | Default | Description |
| :--- | :---: | :--- |
| `l4d2_bot_ai_saferoom_enable` | `"1"` | Master toggle for walking up to close the end saferoom door |
| `l4d2_bot_ai_saferoom_all_bot_only` | `"0"` | `0` = active with humans & bots, `1` = all-bot teams only |
| `l4d2_bot_ai_saferoom_delay` | `"1.0"` | Delay after everyone enters the end saferoom before closing (seconds) |
| `l4d2_bot_ai_saferoom_max_dist` | `"92.0"` | Physical proximity required next to the saferoom door before closing |
| `l4d2_bot_ai_saferoom_ignore_incap` | `"0"` | `0` = hold door open if a teammate is incapped outside, `1` = ignore |
| `l4d2_bot_ai_saferoom_retry` | `"2.5"` | Retry cooldown if closing fails or the door is reopened (seconds) |
| `l4d2_bot_ai_door_auto_close` | `"1"` | Walk up to close regular doors behind the team or during horde room defense (never closes remotely or traps teammates) |
| `l4d2_bot_ai_door_reach_dist` | `"88.0"` | Maximum physical reach to close regular doors |
| `l4d2_bot_ai_hazard_enable` | `"1"` | Master toggle for acid & fire avoidance/escape |
| `l4d2_bot_ai_hazard_spit` | `"1"` | Avoid and escape Spitter acid |
| `l4d2_bot_ai_hazard_fire` | `"1"` | Avoid and escape fire |
| `l4d2_bot_ai_hazard_escape` | `"1"` | `0` = nav routing only, `1` = force rapid escape when taking acid/fire damage |
| `l4d2_bot_ai_hazard_safe_dist` | `"96.0"` | Skip marking nav areas closer than this distance as blocked so bots never get trapped |
| `l4d2_bot_ai_hazard_cooldown` | `"1.2"` | Minimum interval between forced escapes per bot (seconds) |
| `l4d2_bot_ai_hazard_max_time` | `"1.8"` | Maximum duration of a forced escape burst (seconds) |
| `l4d2_bot_ai_safe_revive_enable` | `"1"` | Pause revives when surrounding hazards make reviving suicidal |
| `l4d2_bot_ai_safe_revive_tank_range` | `"650.0"` | Pause revive if a Tank is within this distance (`0` = ignore) |
| `l4d2_bot_ai_safe_revive_witch_range` | `"450.0"` | Pause revive if a startled Witch is within this distance (`0` = ignore) |
| `l4d2_bot_ai_safe_revive_hazard_range` | `"180.0"` | Pause revive if acid/fire is within this distance of the incapped teammate (`0` = ignore) |
| `l4d2_bot_ai_safe_revive_si_range` | `"320.0"` | Clear living SI within this range before reviving (`0` = ignore) |
| `l4d2_bot_ai_safe_revive_ci_range` | `"200.0"` | Radius used to count nearby Common Infected |
| `l4d2_bot_ai_safe_revive_ci_count` | `"6"` | Clear commons first if count in radius reaches this threshold (`0` = ignore) |
| `l4d2_bot_ai_heal_enable` | `"1"` | Proactively pack medkits on temp/low permanent HP during finales, Tanks, or upcoming Tanks ahead, and pop pills/adrenaline on the move before limping |
| `l4d2_bot_ai_heal_temp_perm_hp` | `"45"` | Permanent HP threshold (ignoring temp HP) to safely pack a medkit during finales, living Tanks, or an upcoming Tank within 20% map flow ahead while total HP `<=82` |
| `l4d2_bot_ai_heal_safe_perm_hp` | `"40"` | Permanent HP threshold to proactively pack a medkit while calm and safe with total HP `<=68` (`0` = finale/Tank only) |
| `l4d2_bot_ai_heal_pills_hp` | `"48"` | Effective HP threshold to consume Pain Pills or Adrenaline on the move during Tanks/hordes/finales/catch-up before `<40` limp speed |
| `l4d2_bot_ai_heal_tank_dist` | `"520.0"` | Minimum safe distance from a Tank required to channel a 5s medkit (closer Tanks trigger mobile pills/adrenaline instead) |
| `l4d2_bot_ai_horde_defense` | `"1"` | Hold beside the human during hordes (hug room walls/corners if near cover, or hold formation in open areas) |
| `l4d2_bot_ai_horde_rear_guard` | `"1"` | Automatically move bots behind the human's live aiming plane during hordes to cover the rear without entering the line of fire |
| `l4d2_bot_ai_horde_search_range` | `"160.0"` | Search radius around the human to detect adjacent walls/rooms/cover |
| `l4d2_bot_ai_horde_grenade` | `"1"` | Throw predictive grenades only toward incoming hordes or surrounded teammates |
| `l4d2_bot_ai_horde_grenade_cd` | `"15.0"` | Minimum team-wide cooldown between AI grenade throws (seconds) |
| `l4d2_bot_ai_horde_grenade_min_mob` | `"8"` | Minimum rushing mob size required to trigger horde grenades |
| `l4d2_bot_ai_horde_save_molo_tank` | `"1"` | Reserve Molotovs for Tanks until chapter Tank encounters are dead (and on finales), then throw live-tracked ballistic Molotovs at Tanks |
| `l4d2_bot_ai_witch_stealth` | `"1"` | Turn off flashlights, walk/crouch quietly around calm Witches, and avoid shooting/blasting near them |
| `l4d2_bot_ai_witch_crown` | `"1"` | Witch elimination mode (`0` = off, `1` = smart — respects sneaking humans, `2` = aggressive; supports both shotgun point-blank crowning and ranged sniper headshot-stagger kills) |
| `l4d2_bot_ai_witch_crown_range` | `"420.0"` | Maximum range for a shotgun bot to approach and point-blank crown a calm Witch (ranged sniper kills automatically extend to `850`) |
| `l4d2_bot_ai_saferoom_radio_fix` | `"1"` | Fix the saferoom Talk-lock bug that prevents players from using Z/X radio commands |

---

### 2. Item and Infected Marking (`l4d2_item_hint`)

- **Upstream Base**: HarryPotter `l4d2_item_hint` (`5.8-2026/11/15`)
- **Config File**: `cfg/sourcemod/l4d2_item_hint.cfg` (retains all 101 upstream visual/sound/cooldown ConVars with ready-to-use defaults)

#### Enhancements Over Upstream

1. **Survivor Bot Marking Enabled**: Relaxed the human-only restriction in `Vocalize_Listener` so living Survivor Bots can trigger `smartlook` marking.
2. **Automatic Bot Hint Localization**: When a bot triggers an infected mark with caller-language hints enabled (`l4d2_item_hint_instructorhint_translate 1`), the plugin resolves translation language from a living human teammate instead of falling back awkwardly.
3. **Registered `l4d2_item_hint` Library & 3 New Natives**:

```sourcepawn
// Mark an SI or Witch (validates alive/non-ghost state, mark flags, and skips already-marked targets)
native bool L4D2_ItemHint_MarkInfected(int client, int infected, bool bIsWitch = false);

// Check whether an SI or Witch is currently marked for the Survivor team
native bool L4D2_ItemHint_IsInfectedMarked(int infected);

// Create a Survivor-team spot marker at explicit world coordinates (used when bots trigger map switches)
native bool L4D2_ItemHint_MarkSpot(int client, const float pos[3]);
```

#### Commands & Triggers

| Command / Trigger | Access | Description |
| :--- | :---: | :--- |
| `!mark` / `sm_mark`, `!ping` / `sm_ping` | Everyone | Marks the aimed item, spot, survivor, Special Infected, or Witch |
| `Look` Vocalize / Key Combo | Everyone | Triggered via the `Look` vocalize command or button combo (default `Shift + Use`, configured by `l4d2_item_hint_sur_buttons`); `l4d2_bot_ai_suite` also calls the natives automatically |

---

### 3. Voting & Slot Management (`l4d2_vote_change`)

- **Upstream Base**: HarryPotter `[L4D1/2] New Vote System` (`1.9h-2026/10/8`)
- **Config Files**: `cfg/sourcemod/l4d2_vote_change.cfg`, menu toggles & custom votes in `addons/sourcemod/data/l4d2_vote_change.cfg`

#### Enhancements Over Upstream

1. **Merged `l4d_slot_vote`**: Built-in `!slots` / `!maxslots`, `!nospec` / `!kickspec`, and main-menu "Kick All Spectators", adding configurable slot min/max bounds, post-change `sv_maxplayers` lock, admin instant override without voting, and an optional toggle to block non-admins from initiating slot/kick-spec votes.
2. **Streamlined Command & Expanded Menus**: Main command shortened to `!vote` / `!votes`; Main Vote adds **Select Chapter in Current Campaign**, **Restart Campaign (Chapter 1)**, **Pause / Resume Game** (supports `pause.smx` with native `sv_pausable` fallback), and **Allow / Disallow Spectators to Vote**; Top Menu adds **Game Mode Switch** (Coop/Realism/Survival/Versus/Scavenge) and **13 Mutation Modes** (Ironman, Last Man on Earth, Headshot!, Bleed Out, Hard Eight, Four Swordsmen, Chainsaw Massacre, Room For One, Healthpackalypse!, Realism Versus, Gib Fest, Taaannnkk!, Healing Gnome).
3. **Optional On-Demand Map Library Integration**: Automatically detects `l4d2_ondemand_maps` so custom map menus and `!newmapvote` include unmounted campaigns and switch via `OnDemand_ChangeLevel`.

#### Commands

| Command | Access | Description |
| :--- | :---: | :--- |
| `!vote` / `!votes` | Everyone | Opens the main vote menu (Main Vote / Difficulty / Game Mode / Mutations / Custom Votes) |
| `!customvotes` | Everyone | Opens the custom vote menu directly (`data/l4d2_vote_change.cfg`) |
| `!newmapvote [keyword]` | Everyone | Fuzzy-searches and votes for custom campaigns (including unmounted on-demand maps if installed) |
| `!slots [num]` / `!maxslots [num]` | Everyone / Admin Instant | Opens slot menu or starts a slot vote (also works via console `sm_slots <num>`); admins matching `l4d2_vote_change_slot_admin_flag` apply immediately |
| `!nospec` / `!nospecs` / `!kickspec` / `!kickspecs` | Everyone / Admin Instant | Votes to kick all non-admin spectators (5-minute temp kick); admins matching `l4d2_vote_change_slot_admin_flag` kick immediately |
| `!vp` / `sm_vp` | Root Admin (`z`) | Force-passes the active vote |
| `!vc` / `sm_vc` | Root Admin (`z`) | Force-cancels the active vote |

#### ConVar Reference (13 ConVars)

| ConVar | Default | Description |
| :--- | :---: | :--- |
| `l4d2_vote_change_enable` | `"1"` | Master plugin toggle (`0` = off, `1` = on) |
| `l4d2_vote_change_delay` | `"60"` | Cooldown before starting another vote after one ends (seconds) |
| `l4d2_vote_change_required` | `"1"` | Minimum real survivor/infected players required to call a vote |
| `l4d2_vote_change_Kick_immune_flag` | `"z"` | Admin flags immune to kick & kick-spectator votes (empty = everyone, `-1` = nobody) |
| `l4d2_vote_change_ban_immune_flag` | `"z"` | Admin flags immune to ban votes (empty = everyone, `-1` = nobody) |
| `l4d2_vote_change_ban_minutes` | `"0"` | Vote ban duration in minutes (source default `"0"` = permanent; `"30"` recommended in `.cfg`) |
| `l4d2_vote_change_spectator_call_vote` | `"0"` | `1` = spectators may call votes, `0` = disallowed |
| `l4d2_vote_change_spectator_join_vote` | `"1"` | `1` = spectators may vote yes/no (automatically excluded from kick-spectator votes) |
| `l4d2_vote_change_slot_min` | `"1"` | Minimum allowed server slots (`1–31`) |
| `l4d2_vote_change_slot_max` | `"28"` | Maximum allowed server slots (`1–31`, capped by `MaxClients`) |
| `l4d2_vote_change_slot_lock` | `"1"` | Lock `sv_maxplayers` until server restart after slots are changed by vote or admin |
| `l4d2_vote_change_slot_admin_flag` | `"z"` | Admin flags permitted to change slots or kick all spectators directly without voting |
| `l4d2_vote_change_slot_player_block` | `"0"` | `1` = block non-admins from calling slot-change and kick-spectator votes |

---

### 4. Auto Map Rotation & Finale Voting (`sm_l4d_mapchanger`)

- **Upstream Base**: HarryPotter `[L4D1/2] Force Mission Changer` (`2.2h-2026/10/4`)
- **Config Files**: `cfg/sourcemod/sm_l4d_mapchanger.cfg`, rotation lists in `addons/sourcemod/configs/sm_l4d_mapchanger.*.txt`

#### Enhancements Over Upstream

1. **Optional On-Demand Map Library Integration**: Automatically detects `l4d2_ondemand_maps` so `!mapvote` fuzzy search and automatic finale vote menus include unmounted custom campaigns and switch through `OnDemand_ChangeLevel`.
2. **Empty-Server Return & Auto-Unload**: Empty-server protection routes back to the first official map via `OnDemand_ChangeLevel`, automatically unloading mounted cold campaigns.
3. **Bundled Required Translations**: Includes `translations/basevotes.phrases.txt` (with `chi` / `zho` locales) so map-change prompts remain intact even when `basevotes.smx` is removed.

#### Commands

| Command | Access | Description |
| :--- | :---: | :--- |
| `!fmc` / `!fmc_nextmap` | Everyone | Displays the scheduled or voted next map |
| `!mapvote [keyword]` | Everyone | Votes for the next campaign/map (supports fuzzy filtering and optional on-demand custom maps) |
| `!mapvotes` | Everyone | Shows current vote tallies for the next map |
| `!fmc_force` / `sm_fmc_force` | Root Admin (`z`) | Immediately forces rotation to the next map (also usable from server console) |

#### ConVar Reference (17 ConVars)

| ConVar | Default | Description |
| :--- | :---: | :--- |
| `sm_l4d_fmc_crec_coop_map` | `"3"` | Survivor wipes before forcing next map on non-finale Coop/Realism maps (`0` = off) |
| `sm_l4d_fmc_crec_coop_final` | `"3"` | Survivor wipes before forcing next map on Coop/Realism finales (`0` = off) |
| `sm_l4d_fmc_crec_survival_map` | `"5"` | Survival rounds before forcing next map (`0` = off) |
| `sm_l4d_fmc_delay_vs` | `"13.0"` | Delay before forcing map change after a Versus finale ends (seconds; `0` = off) |
| `sm_l4d_fmc_delay_survival` | `"15.0"` | Delay before forcing map change after Survival round limit (seconds; `0` = off) |
| `sm_l4d_fmc_delay_scavenge` | `"15.0"` | Delay before forcing map change after a Scavenge match ends (seconds; `0` = off) |
| `sm_l4d_fmc_coop_final_type` | `"2"` | Coop/Realism finale switch timing: `0` = off, `1` = stats start, `2` = stats end or skipped |
| `sm_l4d_fmc_announce` | `""` | Announce next mission and remaining wipe attempts in chat |
| `sm_l4d_fmc_voting_system_enabled` | `"1"` | Enable next-map/campaign voting system |
| `sm_l4d_fmc_voting_system_when` | `"1"` | When to show vote menu: `-1` = never, `0` = leaving saferoom, `1` = finale rescue starts |
| `sm_l4d_fmc_next_map_ad_mode` | `"2"` | Next-map advertisement mode: `0` = off, `1` = hint text, `2` = chat |
| `sm_l4d_fmc_next_map_ad_interval` | `"120.0"` | Interval between next-map advertisements on finales/Survival/Scavenge (seconds; `0` = off) |
| `sm_l4d_fmc_voting_ad_delay_time` | `"10.0"` | Delay after leaving start area to advertise `!mapvote` (seconds; `0` = off) |
| `sm_l4d_fmc_next_map_menu_excludes` | `"1"` | `1` = exclude currently playing map(s) from the vote menu |
| `sm_l4d_fmc_next_map_menu_options` | `"0"` | Vote menu pool: `0` = official & custom, `1` = official only, `2` = custom only |
| `sm_l4d_fmc_next_map_menu_order` | `"0"` | Vote menu order: `0` = official then custom, `1` = random |
| `sm_l4d_fmc_prevent_empty_server` | `"1"` | `1` = automatically return to the first official map when a custom map server becomes empty (triggering unload) |

---

### 5. Companion Native Server CVars

Config file path: `cfg/l4d2_custom_cvars.cfg` (loaded by adding `exec l4d2_custom_cvars.cfg` to `server.cfg`).

| Native CVar | Recommended | Description |
| :--- | :---: | :--- |
| `decalfrequency` | `0.1` | Spray cooldown (seconds) |
| `vs_max_team_switches` | `9999` | Versus team-switch limit |
| `director_cs_weapon_spawn_chance` | `1.00` | Guarantee 100% CS weapon spawns on every map |
| `z_pounce_damage_interrupt` | `150` | Hunter skeet/pounce interrupt damage threshold fix |
| `sb_max_team_melee_weapons` | `2` | Maximum bots allowed to carry melee weapons |
| `sb_use_upgrades` | `1` | Allow bots to use upgrade packs |
| `sb_separation_range` / `sb_neighbor_range` | `120` / `200` | Bot spacing and neighbor awareness ranges |
| `sb_follow_stress_factor` | `1.0` | Bot follow urgency factor |
| `sb_max_battlestation_range_from_human` / `sb_battlestation_give_up_range_from_human` | `260` / `420` | Max battlestation distance from humans and regroup threshold |
| `sb_max_scavenge_separation` | `900` | Max bot separation while scavenging |
| `sb_enforce_proximity_range` / `sb_enforce_proximity_lookat_timeout` | `99999` / `99999` | Disable vanilla long-distance bot teleporting |
| `sb_friend_immobilized_reaction_time_normal` / `_hard` / `_expert` / `_vs` | `0.15` | Reaction delay when a teammate is pinned across all difficulties (seconds) |
| `sb_min_attention_notice_time` | `0.15` | Minimum attention notice delay (seconds) |
| `sb_combat_saccade_speed` / `sb_normal_saccade_speed` | `600` / `260` | Smooth human-like combat and idle turning speeds |

---

### 6. Windows SRCDS SV Unlock Plugin (`srcds_timer_unlock`)

For Windows 10/11 servers. Loads as a native VSP plugin (works standalone or alongside Metamod/SourceMod).

- **Install**: Merge `srcds_timer_unlock\addons\` into your server's `left4dead2\addons\` folder.
- **Recommended**: Run `srcds_timer_unlock\tools\配置srcds免电源节流.bat` as administrator, choose `1`, and drop in your server root folder (e.g. `E:\l4d2`) or `srcds.exe` to prevent Windows from throttling background timers.
- **Verify**: Run `plugin_print` in the SRCDS console and look for `L4D2 SRCDS Per-Process Timer Unlock v1.1 (Zero-Driver)`, or inspect `left4dead2\addons\srcds_timer_unlock\srcds_timer_unlock.log`.

`addons/srcds_timer_unlock/srcds_timer_unlock.ini` options:

| Key | Default | Description |
| :--- | :---: | :--- |
| `TargetResolution100ns` | `5000` | Process timer resolution in 100 ns units (`5000` = 0.5 ms, `10000` = 1.0 ms, `0` = finest hardware resolution) |
| `HighResSleep1` | `1` | `1` = replace `Sleep(1)` with `CREATE_WAITABLE_TIMER_HIGH_RESOLUTION` to break the ~667 FPS alignment cap; `0` = off |
| `Sleep1TargetUs` | `500` | Target sleep microseconds when `HighResSleep1=1` (`100`–`1000`) |
| `ReassertIntervalMs` | `5000` | Re-assert interval (ms) to guard against `timeBeginPeriod(1)` resets (`0` = off) |
| `HighPriority` | `0` | `1` = set `srcds.exe` to `HIGH_PRIORITY_CLASS` |
| `LogToConsole` / `LogToFile` | `1` / `1` | Toggle console and `.log` file output |
