# Project Phoenix - MP bots for Battlefield: Bad Company 2

Phoenix adds AI soldiers to a **BF-Portable Bad Company 2 dedicated server**, so you can play full matches offline or on a LAN.
It doesn't change any game files. A small DLL is loaded into the running server, where it creates native AI players
and drives them through the same input path the game's own AI uses. Bots capture flags, arm and defuse M-COMs, drive
tanks, jeeps, quads and boats, fly helicopters, man stationary guns, revive, repair and resupply. They also learn each map
as they play it.

**Version 3.1.1. Conquest is currently the only fully supported main game mode.** More improvements are on the way.

The classic launcher's Hardcore option applies a 60 HP ceiling to soldiers while Phoenix runs. Restart the server after changing it. Check the Hardcore line in runtime.log to confirm which setting Phoenix read from the server instance.

Use `BotPrimaryLimits` in phoenix.ini to restrict selectable primaries per team. The default allows one Vietnam flamethrower per team. Set `BotPrimaryLimits=NAM_Flamethower_M1:0` to ban that selection, or add comma-separated entries using the kit names in runtime.log. Leave at least one eligible primary per class because BC2 supplies the default when no unlock is selected.

The full history is in [CHANGELOG.md](CHANGELOG.md), and the engine reverse-engineering notes
are in [docs/ENGINE-NOTES.md](docs/ENGINE-NOTES.md).

> Phoenix is a fan project for preserving and playing a game whose official servers are gone. It needs your own
> copy of Bad Company 2 and a BF-Portable server setup. Battlefield and Bad Company are trademarks of Electronic Arts;
> this project isn't affiliated with or endorsed by EA or DICE.

---

## Squad orders and rides in 2.0.14

Join a squad with Phoenix bots. On foot, aim at a flag or M-COM and press the order key (default Q). Phoenix uses the human order input and sight direction. You can also type `!order A` in squad chat, substituting the objective letter shown on the map. The order persists through capture until another objective is ordered, the issuer leaves the squad, or the objective disappears.

Aim at a nearby friendly bot-driven jeep or other ground transport and press Q, or type `!ride` in team chat. A driver with a spare passenger seat and a reachable shoulder within walking distance pulls over, waits up to 14 seconds after stopping, and resumes the route when you board. Chat acknowledgments use BotChat.

## Infantry, vehicles and the scoreboard

On a bot-filled server, watch the killfeed while staying away from combat. Each authoritative death is checked against the stock HUD sends. In runtime.log, native and supplemented count recipients for that death. Both are zero when no game client is connected.

US and RU bots use faction-specific names with a class tag, such as Joe McKenny [MEDIC] or Sergey Tchaikovsky [ENGINEER]. Watch the same bot on Tab across a respawn. Its tag follows the applied kit, while its name and rank stay with the player.

- Watch an attack helicopter with an empty gunner seat. A newly deployed friendly bot can join its pilot in flight. Crewed tanks and IFVs can receive gunners too.
- Watch a named bot through a death and respawn on Tab. A returning bot has priority for its previous network slot. Its match kills, deaths and kill points carry through a replacement player object. Enemy kills use the map's regular kill award.
- Check several soldiers' primaries on both sides. Choices favor weapons missing from the team. A usable M1 Garand remains a rare choice.
- On a map with an AH-64 or Mi-28, watch the pilot fire separate rocket inputs during a ground pass and pull away. Tanks facing enemy armour can stop on their route and back off if crowded and their rear is clear.
- On an infantry route, look for an actual ammo box. A bot with an empty primary checks its pistol, requests ammo through team chat and heads for a live friendly box. It can draw its primary again after a refill. Engineers check their equipped launcher and rounds before engaging vehicles.

## Test teammate supplies

With Equipment=1, carriers check their live weapon slots and look for a human within 55 metres or a bot within 22 metres with health below 90 or at most ten primary rounds in reserve. They approach before deploying. Carriers can also stage bags for humans within 20 metres. With bot chat on, a carrier can tell you when you are within eight metres of its active bag. For an in-game check, stay on foot near a friendly carrier and watch your health or reserve count. With BotChat=1 or 2, a bot recipient can thank its team for an observed bag effect. Human recipients speak for themselves. The runtime log records bag selection, active bag entities, and confirmed changes separately.

## Test ranks and bot chat

Infantry can sprint on clear forward runs over 12 metres. Enemy-spotted callouts require a visible enemy on foot and a fresh native mark credited to the speaking bot. Teams cycle through eight lines per event.

Start a fresh server with Phoenix-Launcher.bat. Each bot name has a repeatable randomized rank from 1 through 50. Check the same name in Squads before and after a respawn. Set RandomRanks=0 in phoenix.ini to use rank 0.

The launcher’s BOT CHAT button cycles through Off, Team, and Team + Banter. Restart the server to apply changes. Team is the default. Team callouts cover low health, low ammo, sustained enemy fire, an open vehicle seat and Rush objectives. A bot can thank a teammate when a deployed friendly ammo box increases its primary reserve or a medkit restores its health. A bot returning near its downed position before a scheduled respawn can thank its reviver. These acknowledgments are addressed to the team. Public banter sometimes calls out another named Phoenix bot after a likely kill.

---

## Features

### Game modes
- **Conquest**: a team director gives every bot a job. Bots attack the nearest flags in groups, defend, guard and retake
  lost flags. They stay in the capture zone until the flag falls, then move on (1.6.8: a vehicle with no route out of a
  freshly taken flag no longer holds its crew there - bots walk on to the next flag).
- **Rush**: attackers arm M-COMs and defenders defuse them. Phoenix finds the M-COM entities in server memory, works out
  which stage is active, and plans routes **into buildings and up stairs** to M-COMs placed indoors. It surveys each
  building, finds doorways and doors, and knifes doors open.
- **Squad Rush and Squad Deathmatch**: bots fight in their squads (squads 3 and 4 use the kits of teams 1 and 2).
- Hardcore and the Vietnam maps work as well.

### Soldiers
- All four kits (assault, engineer, medic, recon), with a random weapon per life taken from that kit's unlock list.
  `UnlockAll` gives bots every unlock.
- Line-of-sight checks with the server's own ray casts, reaction time, aim settling and bursts per weapon class. Bots
  aim down sights, strafe, reload, throw grenades, use the knife up close and never fire through teammates.
- Equipment: medics revive and drop med kits, assault drops ammo, engineers repair friendly vehicles (they only pull out
  the repair tool to repair) and fire launchers at armour and helicopters, and recon calls mortar strikes.
- Fireteams and real squads: bots move and fight in small groups.
- **Always on a route**: soldiers plan routes to every goal (a flag, an M-COM, a teammate) at any distance unless the
  straight line is already clear, and get back onto their route after a fight, a side-step or a push - re-planning
  from where they stand when the old route is out of reach.
- In a fight, bots strafe along their route rather than away from it (1.6.10).
- **Snipers take high ground**: recon bots regularly climb to a roof, an upper floor or a ridge that sees their flag from
  35-125 m and pick off enemies from there (1.6.10).
- **Route network** (1.7.0): every map gets foot routes between all objectives and from each team's spawns to every
  objective (planned by the bots in the background, or drawn by you in the 3D map). A soldier joins the route that ends at
  its objective, walks it to the end and goes back to it after a fight.
- Recovery when stuck: jump, crouch, knife through fences and doors, side-step or detour. A bot that is truly pinned is
  killed cleanly and respawns.

### Navigation
- Phoenix builds a **navigation grid** for each map by ray-casting the server's physics world. A* plans the routes. The
  first visit to a map takes a few minutes, and the grid is saved after that in the shared navcache,
  `<server folder>\PhoenixNavcache` (1.6.9; `NavcacheDir=` in `phoenix.ini` picks another folder).
- Stairs, ladders, doors, water and the danger zones where bots keep dying. Swimmers head for the best bank they can
  climb within 120 m, on the way to their goal, and take a route again once they are out (1.6.9).
- A bot standing on a part of the grid that isn't connected to the rest walks back to connected ground, however far,
  and takes a route from there (1.6.9).
- **Learning**: stuck spots and the move that got a bot past each one, deaths and kills, good sniper and window spots,
  and the routes human players walk and drive. All of it is saved per map in `PhoenixNavcache\<map>.learn`.

### Vehicles
- Bots drive ground vehicles and boats, fly helicopters (with a geofence so they don't leave the map) and use
  stationary weapons. Each vehicle type's controls and turret are calibrated automatically the first time a bot uses it.
- **Road detection** (1.6.6): Phoenix reads the level's own road data (road objects and terrain road splines) from
  server memory. It checks every road line against the ground and makes the road cells the preferred lanes. Routes
  keep to them (1.6.9): the planner weighs the road properly, and a smoothed route may not cut a corner that costs more
  than the road it replaces.
- **Vehicle scan** (1.6.5): a one-time ray scan per map that finds kerbs, road dividers, steps and low walls a wheel
  can't cross. The planner never routes across them.
- **Routing** (1.6.6): routes always start and end in the same connected drivable area. If a flag is off the road, the
  route stops short and the crew walks the rest. Vehicles never drive blind.
- **Path following** (1.6.6): drivers follow the route line instead of cutting corners, steer back when they drift, and
  slow down for bends.
- **Hazard probes** (1.6.6): rays ahead of the bumper detect barrels, road blockers, stairs, steps and drops. The spot is
  cut from the map, along the whole line of a barrier (1.6.9), and the vehicle stops and re-routes before it hits anything.
- **Route reuse** (1.6.10): vehicle routes go first in the planner, and a route planned once from a spot to a flag is
  kept and reused by the next vehicle there, so drivers set off at once.
- **Routes included** (1.7.4): ready-made vehicle routes for Atacama Desert and Port Valdez (Conquest) come in
  `navcache/` - see [navcache/README.md](navcache/README.md). More maps will follow.
- **Road network** (1.7.3): drawn vehicle routes that share a stretch, fork or end on each other become one network of
  roads and junctions; drivers take the shortest way along it to their flag, turn at the forks and slow down for
  corners in time (a 90 degree fork at 5 m/s).
- **Vehicle routes they keep to** (1.7.0): a driver near a saved vehicle route that leads towards its flag drives it
  from start to end - aiming closer ahead, steering back from 2 m off the line, slowing down when off it, never
  re-planning around it. Only a barrier found across the route makes it go round and back onto the route. Draw them in
  the 3D map (or LearnViewer).
- **Crews** (1.6.8): when the driver gets out, a passenger moves over and drives on, or the crew gets out at once.
- When a vehicle is boxed in, it backs out the way it came. Spots where vehicles got stuck are remembered across rounds.
- **Boost uphill** (1.6.10): drivers hold Sprint (Shift) where the vehicle or the route climbs.
- **Your driving teaches them**: cells you drive are preferred routes for every bot driver, whichever team you or they
  are on, and they're kept in the map's `.learn` file. You can also **draw routes** for vehicles in the
  learning map.

### Tools
- **Phoenix-Classic-Launcher.exe** - **use this one.** One window to start the backend (XAMPP MySQL/Apache, redirector,
  emulator), the server, the bots and the game. **Stop All** shuts everything down safely. It also has bot settings, a
  map-list maker, a **Players** window that registers accounts on your BF-Portable backend, and a **LAN games** window
  that finds servers on your network and joins them. (Called `PhoenixLauncher.exe` before 1.8.3b.)
- **Phoenix-Launcher.bat** (1.7.0; backend and PLAY reworked in 1.8.6 - the classic launcher stays the fallback): the new
  launcher in Bad Company 2's olive, sand and amber. **PLAY BAD COMPANY 2** does the whole job: starts the backend,
  updates the game's LAN files from BF-Portable's `Client-Files\BFBC2`, starts the selected server if none is running,
  then the game. A new package finds the server and game paths of your previous Phoenix install by itself. Backend lights and
  start / stop (MySQL, redirector, BC2 emulator), servers 1 - 4 with live map, mode and players, start / stop / next map,
  bots that attach by themselves when a server's level is up, the bot settings, each server's map list (mode, Vietnam,
  order, rounds, play next) and the tools below. Every map has a picture (1.7.2): its overhead map, made on your PC from
  your own game files.
- **3D map + route editor** (`tools/Map3D`, 1.7.0): the "lidar" scan the bots make of each map as a 3D point cloud in your
  browser, with the flags (by their game names), every Rush stage's M-COMs, spawns, vehicles, roads and every route.
- **Map scanner** (1.7.1): **SCAN ALL MAPS** in the launcher plays every map once with Phoenix in scan mode (no bots) so
  every map is in the 3D map, with its flags or M-COMs. Maps scanned by older versions get theirs from the old bot logs. Draw, move and delete foot and vehicle routes and
  save them; the bots use them within 5 seconds. Needs Node.js.
- **LearnViewer.html**: a map of what the bots learned. It shows deaths, kills, human routes, stuck spots, the map's
  roads and where vehicles got stuck, and you can draw vehicle routes in it.
- Logs for every session go to `reports\<date-time>\runtime.log`. Windows user names are written as `~`.

---

## Requirements

- Windows 10 or 11.
- Bad Company 2 and a working **BF-Portable** BC2 setup (server `Frost.Game.Main_Win32_Final.exe`, the BFBC2 emulator
  backend and XAMPP).
- Phoenix is built for one specific server build. It checks the server executable's SHA-256 and the engine functions it
  uses before it does anything, and refuses to attach to a different build.

## Install

1. Download the latest release zip from the [Releases page](https://github.com/sumemailadress-eng/Battlefield-Bad-Company-2-bot-mod---Project-Phoenix/releases)
   (the `Project-Phoenix-BC2-...zip` under **Assets**) and extract it anywhere, for example next to your BF-Portable
   folder. That zip has `Phoenix-Classic-Launcher.exe`, `Phoenix-Launcher.bat`, `bin\PhoenixBC2.dll` and
   `bin\PhoenixAttach.exe` ready to run. Since 1.8.3b the programs are in the repository too, so **Code â†’ Download ZIP**
   and the "Source code" archives also run as they are.
   The release zip includes a `navcache` folder with the maps already surveyed and what the bots learned on them, so
   the first round on those maps starts straight away. It is merged into your `PhoenixNavcache` when the bots attach.
   **Updating from an older version?** Nothing to copy. Since 1.6.9 the maps already surveyed and everything the bots
   learned are kept in one folder next to your server, `<server folder>\PhoenixNavcache` (for example
   `D:\BF-Portable\Battlefield_bc2_Server\PhoenixNavcache`), and every install uses it. The first time a new install
   attaches, the `navcache` folder of that install is merged in. To bring in an older install's `navcache`, copy
   its files into `PhoenixNavcache`, or start the bots once from that install.
2. Open `phoenix.ini` and set the number of bots and the difficulty, or set them in the launcher.

## Play

**With the classic launcher (recommended)**
1. Run `Phoenix-Classic-Launcher.exe`.
2. Point it at your server (BF-Portable's `BFBC2.bat` or the server .exe) and your game. **Find XAMPP** fills in the
   backend programs.
3. Press **Start All**. This starts the backend, then the server, then the bots, and after the delay you set, the game.
4. Join your server. Bots join both teams a few seconds after the level is running.
5. When you're done, press **Stop All**.

**With the new launcher (still has issues)**
1. Run `Phoenix-Launcher.bat`. If it can't find your BF-Portable folder, click **PATHS**.
2. Click **START BACKEND**, pick a server card and press **START**. The bots attach as soon as the level is up (allow the
   administrator prompt if Windows asks).
3. Press **PLAY BAD COMPANY 2** and join from the server browser.
4. **STOP** closes the server; **STOP** under the backend shuts MySQL down cleanly.

**By hand**
1. Start the BC2 server the usual way.
2. Run `Start-Bots.bat`. It waits for the server. Allow the administrator prompt, because the server runs as
   administrator.
3. Join the server.
4. `Stop-Bots.bat` removes every bot. To load a new Phoenix version, restart the server first.

**The first round on a new map** is slower to get going because the bots survey the map: the navigation grid, the
stair check and the vehicle scan. Everything is saved in `PhoenixNavcache`, so the next visit starts straight away.
Until the grid is ready, bots don't drive ground vehicles.

## Settings (`phoenix.ini`)

| Setting | Default | What it does |
|---|---|---|
| `BotsPerTeam` | 15 | Bots on each team (humans are extra) |
| `FillTeamsTo` | 0 | Alternatively, fill each team up to this many players |
| `Difficulty` | 2 | 1 easy, 2 normal, 3 hard |
| `AimError` | 1.0 | Lower is more accurate |
| `RespawnDelay` | 6 | Seconds before a dead bot redeploys |
| `Vehicles` | 2 | 0 off, 1 passengers only, 2 bots drive |
| `Helicopters`, `Boats`, `StationaryWeapons` | 1 | Let bots use them |
| `Learning`, `LearnFromHumans` | 1 | Learn from play, and from human players' routes |
| `RushObjectives` | 1 | Arm and defuse M-COMs in Rush |
| `FrozenRespawn` | 30 | Seconds pinned in place before a bot is respawned |
| `KeepBotPlayers` | 1 | Dead bots keep their player, so scores add up |
| `Routes` | 1 | Bots always use the saved foot and vehicle routes (1.7.0) |
| `AutoRoutes` | 1 | Bots plan the missing spawn / objective foot routes themselves (1.7.0) |
| `ScanMode` | 0 | Map scanner: no bots, the map is surveyed flat out (the launcher's SCAN ALL MAPS sets it) (1.7.1) |
| `NavcacheDir` | (empty) | Where maps and learning are kept. Empty means `<server folder>\PhoenixNavcache` |

Every option is commented in the file itself. The settings are read when the bots attach.

## Draw routes (3D map)

1. Install [Node.js](https://nodejs.org) (LTS) once.
2. In `Phoenix-Launcher.bat` click **3D MAP + ROUTE EDITOR** (or run `node tools\Map3D\server.js` and open
   http://localhost:8644/). It finds the shared `PhoenixNavcache` by itself. A map appears once the bots have scanned it.
   **Colour by** defaults to **Map image (game)**. The editor projects the level's overhead image onto the scan.
   With a game folder selected, the launcher reads higher-resolution images in the background. Reload the map to use them.
3. Pick **Foot route** or **Vehicle route**, click along the way the bots should go, finish the route and **Save**.
   Foot routes go into `PhoenixNavcache\<map>.froutes`, vehicle routes into `PhoenixNavcache\<map>.vroutes`; the old
   files are backed up in `PhoenixNavcache\backup_3d\` first.

To get every map into the 3D map at once, use **SCAN ALL MAPS** in the launcher (pick the server first). It takes a while
(2 - 8 minutes a map), runs without bots, and puts your map list and settings back at the end.

Bots read the files again within 5 seconds, even mid-round. A soldier walks a foot route that ends at its objective;
a driver drives a vehicle route to its end.

### The older way: LearnViewer (vehicle lines only)

1. In the launcher, click **Bot learning...**, or open `LearnViewer.html` directly.
2. Click **Open navcache folder** and pick the `PhoenixNavcache` folder next to your server (the launcher names it).
3. Choose a map, click **Draw vehicle route**, click along the road, then **Finish route**, then **Save routes**. Save the
   file as `PhoenixNavcache\<map>.routes`.

Bots read the file again whenever it changes, even mid-round.

---

## Building from source

Phoenix is plain C, built with a 32-bit MinGW-w64 toolchain (gcc or clang), either on Linux or on Windows with MSYS2.

```sh
./build.sh          # bin/PhoenixBC2.dll, bin/PhoenixAttach.exe, Phoenix-Classic-Launcher.exe, harness/phoenix_harness
CC=i686-w64-mingw32-gcc ./build.sh
```

Without MinGW, on Windows with LLVM clang and the Visual Studio 2022 Build Tools (static runtime, no extra DLLs):

```sh
./build-msvc.sh     # bin/PhoenixBC2.dll (set CLANG, VC, SDK, SDKVER if your versions differ)
```

| Folder | Contents |
|---|---|
| `runtime/` | The bot runtime: world reading, bot brains, vehicles, learning, roads, the route network (`routenet.c`), indoor routes, classic launcher |
| `src/` | Navigation grid and A* (`nav.c`), the player observer and the simulation-tick hook |
| `harness/` | An offline test harness. A mock BC2 server and game simulation run the real runtime on Linux |
| `navcache/` | Vehicle routes that come with Phoenix (copied into the shared navcache when the bots attach) |
| `tools/Map3D/` | The 3D map and route editor (Node.js server + three.js page) |
| `tools/thumbs/` | `PhoenixThumbs.cs`: makes the launcher's map pictures from your own game files (compiled by the launcher) |
| `Phoenix-Launcher.ps1` | The launcher (PowerShell + WPF); `PHOENIX_LAUNCHER_TEST=1` prints what it finds |
| `viewer/` | The learning map (`learn-viewer.html`; `LearnViewer.html` is the standalone copy) |
| `backend/` | Bot accounts for the BF-Portable database |
| `docs/` | Engine notes: addresses, structures and what was learned about the BC2 server |

The harness runs whole matches without the game. Environment switches select scenarios: `RUSH`, `HOUSE`, `TOWN`,
`DIVIDER`, `BARRELS`, `COURTYARD`, `LATEBLOCK`, `LOWBLOCK`, `ROADS`, `PINTEST`, `HUMANDRIVE`, `WATERTEST`,
`LEVELCHANGE=<s>`, `STOPAT=<s>`, `VERBOSE`.

```sh
QUIET=1 RUSH=1 HOUSE=1 ./harness/phoenix_harness 400
```

## Reporting problems

Attach the `reports\<date-time>\runtime.log` from the session. Every bot decision that matters is logged there: routes,
vehicles, stuck spots, Rush objectives and road detection.

## License

[PolyForm Noncommercial 1.0.0](LICENSE). You may use, change and share Phoenix for any noncommercial purpose.

## Credits

The navigation grid and parts of the bot behaviour are adapted from the author's Battlefield 3 bot mod (AltBotMod /
Project Caspian). Thanks to the BF-Portable project for keeping Bad Company 2 playable.
