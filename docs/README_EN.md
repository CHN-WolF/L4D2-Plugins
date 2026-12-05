[中文](README.md) | **English**

# L4D2-Plugins

A curated collection of custom-built and enhanced Left 4 Dead 2 SourceMod plugins focused on **human-like Survivor Bot AI**, **smart marking integration**, **all-in-one voting & slot management**, and **automatic map rotation**. Each plugin is packaged in a drop-in `addons/sourcemod/` layout with compiled `.smx` binaries, source code, and companion server CVars.

> 📖 **For prerequisites, installation steps, full command lists, and every ConVar, see the [User Guide](USER_GUIDE.md).**

---

## Plugins & Enhancements

### 1. `l4d2_bot_ai_suite` — Human-Like Survivor Bot AI Suite (Original, `v1.9.0`)

An all-in-one 10-module Survivor Bot overhaul that replaces robotic behavior, wallhack snapping, and poor teamwork with natural human-like play:

- **Human-Like Vision & Combat** (`combat`): Forward 190° real field-of-view plus a 230-unit rear hearing radius (strict line-of-sight checks, no wallhacking); smooth turning speeds, normalized pitch/per-class aim points (accurately targeting head-riding Jockeys, pouncing Hunters, carrying Chargers, and elevated/uphill targets without floor-aim glitches); **active recoil compensation (`m_vecPunchAngle`) & weapon-profiled accuracy stances** (automatically stops & crouches for Snipers, AK-47, M60, SCAR, M16, Magnum, and long-range SMGs, waits for velocity settle on moving-spread snipers, and uses controlled mid/long-range bursts for high-bloom rifles while skipping crouch when peeking over low cover); **smart close-range melee vs primary switching** (draws melee/chainsaw only when non-Boomer/non-Tank enemies close within `≤125u`, swaps cleanly back to primary otherwise, and blocks premature native-AI melee/pistol swaps); **gun-first pin rescue** (shoves immediately only when the pinned teammate is within `92u` bash reach, otherwise snaps with zero delay to shoot the pinner or cut a hidden Smoker's visible tongue strand, auto-swapping off melee/GL and ignoring overlapping victim bboxes on attached pinners); **active Charger charge sidestepping** with priority focus fire; 7-tier combat & VIP cover priority (rescuing pinned teammates, shooting Tank rocks, shielding teammates while healing/reviving/defibbing/deploying ammo/pouring gas, plus urgent Tier-5 cover for swarmed/slapped/shoving teammates); smart shove-to-kill follow-up without repetitive dry-shoving; staggered reloading; shove-only close Boomers with native-AI misfire suppression; accurate one-roll Hunter/Jockey deadstops; shove-and-flank Riot Infected; **shoot-while-kiting Tank retreat** (`600u` safe distance, auto-swap off melee, continuous firing during diagonal back-strafing and NavMesh BFS corner escapes, reserving brief `≤0.95s` forward bursts strictly for imminent `<195u` punch avoidance before spinning back to shoot); unlimited primary reserve ammo (excluding M60), and built-in **M60 150-round no-drop protection** (compatible with `l4d2_M60_nodrop_ammopile_patch` or standalone without extra gamedata, auto-switching to secondary when empty and blocking native AI from re-equipping a 0-round M60).
- **Escort Formation, Fireline Avoidance & Team Coordination** (`formation`): Splits bots evenly across human players with 3 persistent formations (`!formation` auto-saves to config with optional admin-only write guard, plus `!buddy` / `!follow`); locks formation heading while stationary; continuously avoids stepping across human lines of fire and crouches in narrow 1-lane corridors; regroups onto elevated platforms/stairs, clears single-door end saferoom entries, and queues one-by-one on ladders with top-rim exit clearance; yields cleanly for ledge/incap revives and flanks around walls to rescue pinned teammates; plays built-in survivor SI voice callouts and integrates with `l4d2_item_hint` to auto-mark visible SI/Tank/Witch without wallhacking; fixes the saferoom Talk-lock bug blocking Z/X radio commands.
- **Witch Stealth Bypass, Shotgun Crowning & Sniper Headshot Kills** (`witch`): Automatically turns off flashlights, walks/crouches quietly around calm Witches, and holds bullets/grenades that would disturb them; supports both **point-blank shotgun crowning** and **ranged sniper rifle headshot-stagger kills** (Military Sniper / Hunting Rifle / AWP / Scout probing the Witch's real `HITGROUP_HEAD` hitbox with dead-stop recoil-compensated rapid headshots; respects sneaking humans and supports manual `!crown` dispatch).
- **Walk-to-Pickup Scavenging & Auto-Trigger** (`scavenge` / `autotrigger`): Physically walks up to visible supplies to pick them up (no telekinetic looting; never leaves end saferooms for outside loot; respects player drop grace periods), covering medkits/defibs/upgrades, pills/adrenaline, throwables, laser sights, teammate-deployed upgrade ammo, plus **human-priority T3 weapon upgrades (M60 / Grenade Launcher capped at 1 per bot squad / Chainsaw) and ammo pile refilling**—bots strictly yield T3 pickups while living humans are nearby or approaching and only claim them after humans pass by, while empty/low M60 bots actively refill back to 150 rounds at ammo piles and switch back; walks up to activate official/custom map switches (avoids starting finales unilaterally when humans are alive, prevents double-triggering, validates timed hold progress, supports manual `!trigger`, and **activates rear-guard watch after event switches/panic rushes so trailing bots continuously clear chasing mobs behind the squad while running**) and auto-marks triggered switches via `l4d2_item_hint`.
- **Physical Door Closing, Hazard Avoidance, Safe Revive & Horde Tactics** (`saferoom` / `hazard` / `safe_revive` / `horde_tactics`): Walks up to close end saferoom doors once the team is inside and closes normal doors behind the squad or during room defense (strict physical reach, aborts on damage, never traps teammates); DHooks nav-area blocking and emergency BFS/raycast escape from Spitter acid and fire; Actions-based safe revive that pauses risky revives near Tanks, startled Witches, acid/fire, SI, or dense commons; holds rooms/corners alongside humans during hordes without wandering off, throws predictive grenades only at real mobs or surrounded teammates (with pre-launch and pre-release teammate clearance checks), and saves Molotovs for Tanks until Tank encounters are cleared—**using an exact low-arc ballistic solver that inverts L4D2's built-in `-10°` upward toss tilt, live per-tick Tank tracking right up to release, and standstill braking so Molotovs shatter squarely at the Tank's feet instead of sailing behind him**.

→ [View prerequisites, commands, and all 99 ConVars](USER_GUIDE.md#1-survivor-bot-ai-suite-l4d2_bot_ai_suite)

### 2. `l4d2_item_hint` — Item, Infected & Spot Marking (Enhanced from HarryPotter `5.8`)

Preserves all original `!mark` / `!ping`, `Look` vocalize, and button-combo (`Shift + Use` by default) marking for items, spots, survivors, SI, and Witches, while adding full Bot ecosystem support:

- **Enabled Survivor Bot Marking**: Allows living Survivor Bots to trigger `smartlook` marks (restricted to human clients upstream).
- **Automatic Bot Hint Localization**: Resolves instructor hint phrasing using an active human teammate's client language when triggered by a bot instead of falling back awkwardly.
- **External Native API**: Registers the `l4d2_item_hint` library and exports `L4D2_ItemHint_MarkInfected` (with state checks and anti-spam deduplication), `L4D2_ItemHint_IsInfectedMarked`, and `L4D2_ItemHint_MarkSpot` (direct world-coordinate spot pings), powering `l4d2_bot_ai_suite` auto-marking of visible SI/Tank/Witch and triggered map buttons.

→ [View dependencies, triggers, and Native API details](USER_GUIDE.md#2-item-and-infected-marking-l4d2_item_hint)

### 3. `l4d2_vote_change` — All-in-One Vote & Slot Management (Enhanced from HarryPotter `1.9h`)

- **Integrated `l4d_slot_vote` & Spectator Controls**: Bundles `!slots` / `!maxslots`, `!nospec` / `!kickspec`, and a main-menu "Kick All Spectators" option with configurable slot bounds (`1–28`), post-change `sv_maxplayers` reset lock, instant admin override without voting, and an optional toggle blocking non-admins from initiating slot/kick-spec votes.
- **Streamlined Command & Expanded Vote Menus**: Simplified main command to `!vote` / `!votes`; Main Vote adds **Select Chapter in Current Campaign**, **Restart Campaign (Chapter 1)**, **Pause / Resume Game** (integrates with `pause.smx` with native `sv_pausable` fallback), and **Toggle Spectator Voting**; Top Menu adds **Game Mode Switch** (Coop/Realism/Survival/Versus/Scavenge), **13 Mutation Modes** (Ironman, Last Man on Earth, Headshot!, Hard Eight, etc.), and **AI Formation Switch** (directly linked to `l4d2_bot_ai_suite`).
- **Optional On-Demand Map Library Integration**: Automatically detects [`l4d2_ondemand_maps`](https://github.com/CHN-WolF/l4d2_ondemand_maps) so the custom map menu and `!newmapvote` fuzzy search include unmounted campaigns and mount them dynamically via `OnDemand_ChangeLevel`.

→ [View all commands and ConVars](USER_GUIDE.md#3-voting--slot-management-l4d2_vote_change)

### 4. `sm_l4d_mapchanger` — Finale Voting & Auto Map Rotation (Enhanced from HarryPotter `2.2h`)

- **Optional On-Demand Map Library Integration**: Automatically integrates with [`l4d2_ondemand_maps`](https://github.com/CHN-WolF/l4d2_ondemand_maps) so `!mapvote` fuzzy search and automatic finale vote menus include unmounted custom campaigns and switch through `OnDemand_ChangeLevel`.
- **Empty-Server Auto-Unload**: Returning an empty server from a custom campaign back to the first official map automatically unloads the mounted cold campaign.
- **Bundled Multilingual Phrases**: Ships with the required `translations/**/basevotes.phrases.txt` (including Simplified/Traditional Chinese), preventing missing-phrase errors even if `basevotes.smx` is removed.

→ [View all commands and ConVars](USER_GUIDE.md#4-auto-map-rotation--finale-voting-sm_l4d_mapchanger)

### 5. `cfg/l4d2_custom_cvars.cfg` — Companion Native Server CVars

Includes 18 curated native `sm_cvar` settings (spray cooldown, unlimited Versus team switches, 100% CSS weapon spawns, Hunter skeet interrupt fix, and Survivor Bot tuning matched to `l4d2_bot_ai_suite`). → [View CVar table](USER_GUIDE.md#5-companion-native-server-cvars)

---

## Repository Layout

```text
L4D2-Plugins/
├── l4d2_bot_ai_suite/addons/sourcemod/   # Original 10-in-1 human-like Survivor Bot AI suite
├── l4d2_item_hint/addons/sourcemod/      # Enhanced item/infected/spot marking (Bot + Native API)
├── l4d2_vote_change/addons/sourcemod/    # Enhanced voting, mode/formation switch & slot management
├── sm_l4d_mapchanger/addons/sourcemod/   # Enhanced finale voting & automatic map rotation
├── cfg/l4d2_custom_cvars.cfg             # Companion native server CVar tuning
└── docs/                                 # Bilingual documentation (README & User Guide)
```

> For complete prerequisites, installation instructions, command references, and full ConVar tables, jump to **[docs/USER_GUIDE.md](USER_GUIDE.md)** (中文: **[docs/使用说明.md](使用说明.md)**).
