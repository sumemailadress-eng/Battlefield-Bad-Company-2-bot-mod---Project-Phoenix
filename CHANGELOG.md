## 3.2.5

### Tank Rework

- Tank drivers check both shoulders before passing a blocked teammate. One vehicle goes around at a time and checks for traffic again before merging. Drivers can back up or replan when the road is too narrow.
- Abrams and T-90 MG gunners scan for infantry more often, prioritize nearby anti-tank threats and pause less between bursts. Each tank uses its own MG mount height.
- Improved main gun elevation tracking, shelter departures and driving over uneven terrain. Drivers check the active Rush stage before leaving the lane.
- These changes apply to armoured vehicles across maps and modes. Tanks can still lose momentum after merging, especially in tight traffic.

**Conquest is currently the only fully supported main mode.** Rush and other modes remain in development.

## 3.2.0

**Conquest is currently the only fully supported main game mode.** Rush and other modes remain in development. More improvements are coming.

### Training snapshot

All 61 map and mode combinations contributed data, including Vietnam. This snapshot includes 75 completed rounds toward the 122-round campaign. Some layouts have partial observations.

- 69 layout profiles with 51,784 learning records and 11,755 predictive routing cells
- 62 infantry route files, 47 vehicle route files and 20 road memory files
- Combat adjustments, campaign results, coverage reports and tools to rebuild predictive profiles

### Bot changes

Drivers use recorded trouble spots when planning routes. Light vehicles can back out of jams or abandon a blocked vehicle. Tanks reposition after prolonged stops, and engineers give enemy armor higher priority. Rush defenders spread out around objectives and react to armed M-COMs. Vehicles can still get stuck and Rush stages can stall.

### Downloads

- **Project-Phoenix-BC2-3.2.0.zip** includes the mod and all training data. Extract into a fresh folder and open Phoenix-Launcher.bat.
- **Phoenix-BC2-Training-3.2.0.zip** includes the same training data and tools for an existing installation.

Stop the server before upgrading. Phoenix adds missing files automatically on attachment. To refresh older profiles, follow training/README.md and use Install-Training.ps1 with -UpdateProfiles. This backs up changed prediction and combat files and preserves local learning and routes.

## 3.1.1

Conquest is currently the only fully supported main game mode. More improvements are on the way.

- **Hardcore (#11)** now caps soldiers at 60 HP on both teams. Restart the server after changing Hardcore in the classic launcher.
- **Vietnam and weapon limits (#10)** keep infantry flamethrowers within 12 metres and prevent their use against vehicles. The default is one per team. Set `BotPrimaryLimits=NAM_Flamethower_M1:0` in `phoenix.ini` to ban them. You can also set limits for other selectable primary weapons.
- **Vehicle AI (#7, #10)** prioritizes enemy armour for tank drivers, corrects a sight check that could block cannon fire, and retries turret elevation calibration. Drivers brake for approaching and crossing traffic.
- **Class gadgets (#4)** pair Assault rifles with compatible 40 mm launchers, improve how medics approach and face downed teammates, and let Recon bots deploy motion sensors near visible enemies. Bots check the held gadget before using it.

## 3.1

Conquest is currently the only fully supported main game mode. More improvements are on the way.

- Bots push toward neutral and enemy flags after securing a quiet objective. Nearby defenders respond to counterattacks and rejoin the push when the threat clears.
- Ground vehicles leave more following distance at speed and spread out when parked near one another. Armoured crews can take short road diversions toward spotted enemy vehicles.
- Supported drivers use secondary weapons suited to their targets. Vehicle crews lead moving targets, including during attack helicopter rocket runs.
- Infantry check clearance before rounding walls and follow the ground through bends on inclines and declines.

## 3.0.5

Conquest attackers move on from quiet captures. Local defenders respond first to flags being taken and return to the attack after the threat clears.

## 3.0.4

Ground vehicles leave more following distance at speed. Parked friendly crews spread out earlier. Armoured drivers can take a short road diversion toward a spotted enemy ground vehicle.

## 3.0.3

Infantry check shoulder clearance and follow the ground when steering around partition walls, across slopes, and through bends in foot routes.

## 3.0.2

Vehicle crews account for target direction and projectile travel time. Attack helicopter pilots track moving ground targets through a rocket run.

## 3.0.1

- Ground crews choose supported driver-seat secondary weapons by target. Friendly ground vehicles spread out after remaining close together.

## 3.0

Conquest is currently the only fully supported main game mode. More improvements are on the way.

- Squad bots follow attack and defend orders. Use `!order B` to send your squad to flag B, or `!ride` to request a pickup from a nearby transport.
- Tank drivers hold boost on climbs and resume their route after a prolonged stop. Vehicle gunners check their aim before firing. Passengers and gunners take over or dismount when the driver leaves.
- Helicopters engage enemy aircraft and make attack runs against ground targets. Infantry take shorter pauses between bursts and tap the trigger when using a sidearm.
- US and RU bots have faction-specific names and current class tags. Optional bot chat adds squad callouts and acknowledgments.
- The 3D route editor displays BC2 minimaps over the terrain so you can follow roads and landmarks when drawing routes.

# Project Phoenix BC2 â€” changelog (newest first)

Phoenix adds AI soldiers to your BF-Portable BC2 dedicated server without changing any game files.
It loads into the running server, creates native AI players and drives them through the same input
the game's own AI used.

## Use it

**Recommended: Phoenix-Classic-Launcher.exe** (called PhoenixLauncher.exe before 1.8.3b) - see "The classic one" below.

**The new one (1.7.0, still has issues): Phoenix-Launcher.bat.** The new launcher, in Bad Company 2's colours. Start the backend, pick a server
(1 - 4, from BF-Portable's `BFBC2.bat` ... `BFBC2_4.bat`), press **START**: the bots attach by themselves as soon as the
level is up. It edits each server's map list, sets the bot settings and opens the **3D map + route editor**. The first time,
check **PATHS** if it can't find your BF-Portable folder.

**The classic one: Phoenix-Classic-Launcher.exe.** Set the server (BF-Portable's `BFBC2.bat` or the server .exe) and the game once - they
are remembered in `launcher.ini` - choose the bot settings, and press **Start All**: server, bots and (after the delay
you set) the game. Start Server / Start Bots / Stop Bots / Start Game / Logs are there separately too. Bot settings are
written into `phoenix.ini`.

The launcher also starts the **backend** first: up to three programs in order, each with its own wait - XAMPP's `mysql_start.bat` and `apache_start.bat` (**Find XAMPP** fills them in) and the redirector / emulator. A program whose .exe is already running is skipped. **Stop All** removes the bots, closes the server and any backend .exe it started, then shuts XAMPP's MySQL / Apache down safely with XAMPP's own `xampp_stop.exe`.

By hand:
1. Start your BC2 server the usual way (BF-Portable / `BFBC2.bat`).
2. Double-click **Start-Bots.bat**. You can do this before or after the map loads; it waits for the
   server. If Windows asks for administrator permission, allow it (the server runs as administrator).
3. Join the server. Bots join both teams (15 v 15 by default) a few seconds after the level is running.
4. **Stop-Bots.bat** removes every bot. To load a new Phoenix version, restart the server first.

Settings are in **phoenix.ini** (bots per team, difficulty, respawn delay, navigation). They are read when
Start-Bots.bat attaches.

## What changed in 2.0.0 - Project Phoenix 2.0

Version 2.0 joins two lines of work that both started from 1.8.5:
- The 1.8.6 - 1.8.9 test builds (made with Codex). Their sections follow.
- The launcher rework that was released alone as 1.8.6. Its section comes after the Codex ones.

One change on top of the Codex builds:
- **Shoulder parking.** 1.8.9 made light transports park on the road shoulder and get out at every flag, enemy flags
  included. In the simulator that meant 20% less driving and 20% fewer flags taken (16 Conquest games): transports
  were left behind, and no crew captured from inside the zone.
  - At an enemy flag the vehicle drives into the zone again, and its crew captures from inside.
  - It pulls onto the shoulder at a flag its team already holds, so it doesn't block the road while waiting, and the
    driver stays until the next flag.
  - At the end of a road, short of the flag, it still parks off the road and the driver walks on (as in 1.8.9).
  - Result: back to 1.8.5's distance driven and flags taken.
- **Launchers:**
  - The new launcher (Phoenix-Launcher.bat) starts the backend like the classic one: MySQL, then the redirector
    through Redirector.cmd, then the BC2 emulator once MySQL answers. Apache is optional.
  - **PLAY BAD COMPANY 2** updates the game's LAN files, starts a server if none is running, then the game.
  - It also has the Codex builds' scoreboard check (`-ScoreboardServer`).
  - A new package picks up the paths of your previous install.
  - The classic launcher (Phoenix-Classic-Launcher.exe) stays in every package.
- **Vehicles (1.8.7 - 1.8.9 test):**
  - Drivers queue and reserve lanes on the way out of the HQ.
  - They check behind before reversing, and check the ground under both wheel tracks before passing or reversing.
  - Light transports park on a road shoulder at the flag.
  - Drivers brake earlier before downhill bends.
- **Vehicles (1.8.4 - 1.8.5):**
  - Tanks fight enemy tanks instead of steering round them.
  - A tank is not abandoned where its road ends.
  - Machine gunners stay on the gun at the flag and get up to three turret tests.
  - Stationary guns are aimed again.
  - Short gaps between drawn roads are linked.
- **Infantry:**
  - Foot route entrances are checked against the walking grid.
  - Idle guards and overwatch bots turn away from walls.
  - Engineers rocket crewed armour.
  - Bots fire on the move.
  - A trapped bot redeploys.
- **Rush:**
  - Attacking fireteams vary their approach: direct, left or right.
  - Defenders run to an armed M-COM to defuse it.
- **Tools:**
  - Edit-Learned-Spot.bat removes a bad learned spot from a map's .learn file.
  - Train-Humvee-Gunner.bat runs the offline trainer for the HMMWV gunner and writes an aim profile
    (bin\PhoenixOffline.exe).
  - Check-Scoreboard.bat saves the server's player list for comparison with Tab.

## What changed in 1.8.9 test

- HQ drivers reserve narrow portions of their shared departure route. Adjacent supported lanes allow simultaneous departures. The reservation expires if a holder stops advancing for eight seconds.
- Light transports try a supported shoulder near the flag or at a nearby road end. Passengers wait for the driver to park. Drivers fall back to normal arrival behavior if both sides fail or the maneuver stalls.
- Drivers allow extra braking distance for a downhill bend ahead of the vehicle.
- Attacking Rush fireteams cycle through direct, left and right approaches. Side approaches require a usable nav point. The last approach to the M-COM and the defender's defuse take priority.
- Run Edit-Learned-Spot.bat with the server stopped, open the active map's .learn file, select a single record and click OK. The editor saves a backup beside the file. Removing a record forgets its history. Bots can learn the spot again.
- Train-Humvee-Gunner.bat runs the offline trainer for HMMWV seat 1. It compares 300 firing samples per setting in each distance band (under 50 m, 50 to under 100 m, and 100 m or more). Accepted profiles can be copied to the active Phoenix navcache as hmmwv-seat1.aim before launch. The BC2 runtime reads that profile. Its live observer does not provide an authoritative per-shot hit event.

## What changed in 1.8.8 test

Ground vehicles queue behind friendly drivers when leaving a team spawn. Passing and reversing now probe both wheel tracks along inclines and reject excessive grades, side slopes and drops.

## What changed in 1.8.7 test

- Idle infantry and overwatch guards check their view once a second. A nearby obstruction makes them look
  for an open angle. Infantry moving into a corner can try a way out behind them and keep a chosen side.
- Ground drivers check behind the bumper before applying reverse throttle at low speed. Before passing a
  stopped vehicle, they probe the ground under both wheel tracks along the proposed detour.
- To try both changes in one round, use an infantry objective inside a building and a narrow road with a
  parked vehicle. Watch which direction a guard faces and whether the driver can wait or pass on solid ground.

## What changed in 1.8.6 test

- **Scoreboard investigation.** Phoenix logs each observed player, its team, whether it is in game, whether its
  network slot matches, and whether its online identities are set. **Check-Scoreboard.bat** saves the local server's
  admin player list and `serverInfo` count for comparison with Tab. This build leaves the game's scoreboard behavior as it was.
- **Infantry route entrances.** Check the saved route entrance against the walking grid. If reaching it requires
  a detour, walk the planned approach first. Try another entrance on failure, and fall back to a grid route to the
  objective if the check times out or none of the tested entrances work. `VerifyFootRoutes=0` enables the old selection.

## Launcher rework (released alone as 1.8.6, now part of 2.0.0) - the new launcher starts the backend, updates and launches the game

Launcher only (Phoenix-Launcher.bat); no bot changes.
- **Backend:**
  - **The web server no longer stops the backend.** Apache was started directly and, when it didn't come up, the
    redirector and the BC2 emulator were never started. BC2 does not need Apache (the emulator has HTTP off, and the
    classic launcher never started it). Apache is now only started when the classic launcher's backend list has it,
    and a failure there is not fatal.
  - **The redirector is started the way the classic launcher does it:** BF-Portable's `Redirector.cmd`
    (`gosredirector.ea.com.exe /console`) in the Redirector folder, given up to 6 s, then once more as administrator.
  - **The BC2 emulator is checked properly.** It starts only once MySQL answers on port 3306, and must still be running
    a few seconds later - it quits at once when it can't reach its database. If it closes, the launcher says why
    instead of showing it as started.
- **PLAY BAD COMPANY 2 does the whole job:**
  1. Starts the backend.
  2. Updates the game's LAN files from BF-Portable's `Client-Files\BFBC2`.
     - Copies `BC2LAN.exe` and `dinput8.dll` into the game folder when they are missing or differ, keeping the
       replaced file once as `*.phoenix.bak`.
     - Copies `bfbc2.ini` when it is missing, and sets `connect_to_retail=0` if it points the game at EA's closed retail
       servers. The `host=` line is left as you set it.
  3. Starts the selected server if none is running, and waits 15 s for it to load.
  4. Starts `BFBC2Game.exe` with the classic launcher's game arguments, if you set any. It says so if the game is
     already running.
- **Paths are found by themselves:**
  - A freshly extracted package has no settings. The launcher now takes the server and game paths from the newest
    earlier Phoenix install next to it.
  - Without one, it finds the game where the EA / Origin / Steam installer registered it.
- Test mode (`PHOENIX_LAUNCHER_TEST=1`) also shows which game LAN files are present, whether the web server is part
  of the backend, and how the redirector is started.

## What changed in 1.8.5 - road to road, machine guns, tanks keep their tanks

- **Stationary guns are aimed again.** 1.8.3's "a light vehicle's driver has no gun" rule also caught stationary guns
  (their gunner sits in seat 0 and they are not armour), so their turret test was skipped and they fired where the
  gunner looked. Stationary guns (MGs, TOW, Kornet, Zu-23) are tested and aimed as before 1.8.3.
- **Vehicle machine guns get more than one chance.**
  - Live 1.8.2, the Abrams and T-90 machine-gun seats each failed their only turret test, run while the tank was
    driving, and fired blind for the rest of the round.
  - Seat 1 (the machine gun) of a ground vehicle is now tested again up to twice, 45 s apart, and a re-test waits up to
    a minute for the vehicle to slow down.
- **The machine gunner stays on the gun at the flag.** The gunner of a tank or IFV, or of a vehicle whose machine gun is
  working, no longer jumps out 55 m from the flag with the other passengers. It keeps covering the flag while the crew
  captures from inside. Other passengers still get out there.
- **Tanks are not abandoned at the end of a road.** Live, a T-90 driver parked 50 m from its flag where the road ended
  and walked off. A tank or IFV now holds there, covering the flag, for up to 45 s (less once the flag is taken), then
  drives on to another flag. Light vehicles are left there as before.
- **Road to road.**
  - A route drawn ending 8-20 m short of another road is now linked to that road. The drawn routes have 9 of these
    across 7 maps.
  - Changing roads there costs twice the gap plus 10 m, so a driver uses the link only when it saves a real detour.
    Before, it drove to the end of the road and headed across country.
- **Log:** a per-minute line of vehicle gun use - seconds firing and soldiers killed for main guns, machine guns
  aimed, machine guns firing where they look, stationary guns and helicopters. The next log shows which guns are
  working.
- Harness against 1.8.4 (Conquest, Rush, tank games, 8 seeds each): within the usual spread; ASan clean (also
  building the road network of every shipped map).

## What changed in 1.8.4 - Rush defending, tank fights, idle guns, trapped soldiers

From the 1.8.2 Port Valdez log and the Rush simulator.
- **Rush: defenders go for an armed M-COM.**
  - In the simulator, defenders were 100-200 m away when an M-COM was armed. They stopped to trade shots on the way
    and never once got there inside the 25 s fuse.
  - Now every defender of an armed M-COM runs to it, sprinting when no enemy is close and firing on the move, and
    defuses it.
  - Attackers at an M-COM (not yet armed) pull up to 8 of its defenders from 250 m, so its guards are not wiped out
    one by one. Guards also stand less while an attacker is at their M-COM.
  - The log says where the defenders were when an M-COM was armed ("objectives: M-COM A armed - defenders ...").
- **Tanks fight enemy tanks instead of driving round them.** In the live log an Abrams and a T-90 met on the road,
  each "can't get past the stopped" other, re-routed and drove off. A vehicle with an enemy crew is no longer treated
  as traffic - no waiting, going round or re-routing for it.
- **Stationary guns:**
  - A bot gets on a stationary gun only when the gun can see an enemy (not just one within 220 m behind a hill).
  - After leaving a gun with nothing to shoot, it does not get back on that gun for 3 minutes. Live, one bot got on
    and off the same gun every minute (27 times in the round).
- **Trapped soldiers respawn.** A bot that "can't get through" the same spot a second time within ~3 minutes is
  redeployed instead of being sent to another flag. Live, one bot logged it 4 times within 3 m and never got out.
- Build: the DLL is built with clang + lld again, as before 1.8.3b.
- Harness against 1.8.3 (Conquest, Rush and tank games, 8 seeds each): no regressions; ASan clean.

## What changed in 1.8.3b - both launchers in every download (packaging only)

- **The 2.1 release had no launchers.** The programs were left out of the repository, so the release's "Source code"
  zips had neither the classic launcher nor the bot DLL.
  - `bin\PhoenixBC2.dll`, `bin\PhoenixAttach.exe` and the classic launcher are now kept in the repository. Every
    download - the release zip, **Code â†’ Download ZIP** or the "Source code" archives - has them ready to run.
- **Clear names:**
  - **Phoenix-Classic-Launcher.exe** is the classic launcher (was `PhoenixLauncher.exe`). It keeps using the same
    `launcher.ini`, so your paths and settings carry over. **Use this one to play** - the new launcher still has issues.
  - **Phoenix-Launcher.bat** is the new launcher. Its CLASSIC LAUNCHER button opens the renamed exe.
- No change to the bots: the DLL is the same 1.8.3 build.

## What changed in 1.8.3 - rockets on tanks, buggy drivers drive, infantry push to the flags

- **A bot sat still in the driver's seat of a buggy.** The 'Cav' was counted as armour, so its driver kept running the
  turret test ("no input turned a turret - tried again later") and stood still for each try. While it tested, no
  other vehicle could test its own turret.
  - 'Cav' is no longer on the armour list.
  - The driver of any light vehicle (quad, jeep, buggy) skips the turret test and just drives. AA vehicles (VADS,
    Tunguska) still test.
- **Rockets on tanks, including yours.**
  - When the enemy has crewed tanks or IFVs, more bots spawn as engineers: up to 30-55% of the team, depending on
    how many tanks there are.
  - An engineer in a firefight now turns its launcher on a vehicle unless an enemy soldier is within 12 m (was 25 m).
  - Rockets reach tanks out to 190 m (was 150 m) and can be fired at a tank as close as 5 m.
  - A bot stops only for the shot itself, and moves on while it reloads.
  - After 40 s on one tank (25 s on a light vehicle) the bot leaves it alone for a while. 1.8.2 had an assault
    soldier firing 40 mm at the same vehicle 8 m away for a minute.
  - The log now gives a per-minute count of rockets and 40 mm fired at vehicles. The per-shot lines stopped after
    16, so the rest of a round was invisible.
- **Bots stood in one spot shooting instead of taking the flag.** The time a bot stands to shoot was counted per
  target, so every new enemy started the clock again.
  - It now counts per fight.
  - A bot on its way to attack a flag stands for less time and never for far-away enemies. After 9 s it fires on
    the move.
  - Recon overwatch on high ground lasts 40-60 s (was 70-110 s).
- Harness (Conquest, 300 s, against 1.8.2):
  - Fighting away from a flag: standing 31% of the time (was 69%), 6 seeds.
  - Flags captured: 39 (was 33), 6 seeds.
  - Tank games (3 seeds): rockets that hit vehicles 25 (was 11).
  - ASan clean.

## What changed in 1.8.2 - from this morning's Panama Canal log (1.8.0)

- **IFV guns pointed 30-60 degrees off.** The log showed the BMD-3 and Bradley turrets "turned 149 / 160 / -123
  degrees when tested": left where the gunner had been looking. The "forward" offset was then guessed from that, by
  rounding to a quarter turn.
  - The turret test now first looks straight ahead along the hull and waits 1.5 s, so a turret that follows the aim
    comes round to the front.
  - A turret still found turned is tested again 20 s later (twice) instead of guessed.
  - Once a vehicle of the type is tested with its turret straight, every vehicle that had a guessed offset on the
    same part gets the right one.
- **A stopped vehicle no longer closes a road.** A quad stopping for a moment at a flag closed the main road for
  4 minutes, and every driver on it re-routed ("road ahead is closed - takes another road", over and over). A vehicle
  that can't be passed now only makes that road cost more for a while.
- **"Gun it" only for real dips and climbs.** It also fired on gentle slopes ("0.0 m down, 0.0 m up"), at full
  throttle into bends. The vehicle's own pitch now counts only where the route also changes height by 1.5 m.
- Harness (Conquest, 300 s, 4 seeds, against 1.8.1):
  - 4.9 km driven a round (was 4.3).
  - Guns on target 140 s (was 135 s).
  - 11.8 vehicles destroyed (was 9.3).
  - ASan clean.

## What changed in 1.8.1 - vehicle guns aim right, drivers go faster

- **Guns aimed high.** On a vehicle whose hull axis runs backwards (the drive test finds it), the gun's target height
  was flipped as well as its direction, so the gun went up for a target below it and down for one above. Height is
  now always height.
- **A raised gun is not an offset.** If the gun was left raised (by a human, or a previous gunner) when the turret was
  tested, that angle was stored as the part's "built-in" tilt and the bot then aimed that much too high, every shot.
  Only a part modelled pointing straight up or down (60 degrees or more) gets an offset now.
- **Less hold-over.** Main guns no longer aim over the target for shell drop under 100 m, and above that only half as
  much (1.8.0 put shots 2-5 m high at 200-300 m). Machine guns get no hold-over at all.
- **On a route you drew, drivers trust it** (as in ThugBot 0.4.8): within 3 m of it, the wall feelers and the hazard
  check no longer brake, hold or re-plan for what their rays think is there (fences, kerbs, posts, the road's own
  banks). Vehicles in the way are still handled by the traffic check, and the stuck escape still backs out of anything
  real.
- **Faster through bends.**
  - Corners are measured over 12 m either side (was 8 m), so the wiggles of a hand-drawn line are no longer corners.
  - A right angle is taken at 7 m/s (was 5), a gentle bend up to 18 m/s (was 15).
  - Braking starts 3 m/s over the corner speed (was 1.5).
  - Less throttle lift while steering.
- **Following another vehicle:** a driver slows behind it only when it is catching it up.
- Harness (300 s, 3 seeds each, against 1.8.0):

  | Scenario | km driven | Gun time on target | Vehicles destroyed |
  |---|---|---|---|
  | Conquest | 4.2 (was 4.1) | 135 s (was 116 s) | 10.7 (was 9.0) |
  | Tanks | 3.6 (was 3.1) | 92 s (was 82 s) | 8.0 (was 7.3) |
  | Saved roads | 4.3 (was 4.0) | 154 s (was 103 s) | 10.7 (was 8.7) |

  ASan clean. The harness vehicles don't have a backwards hull axis or a pre-raised gun, so the two aiming bugs above
  can only be confirmed in a real game.

## What changed in 1.8.0 - IFV turrets, the Panama Canal dip, infantry against vehicles, empty driver seats, stray routes

- **IFV turrets aim right.** Each vehicle now keeps its own turret settings: the input that turns it, which way, and
  where its gun points. Before, testing the turret on a second BMD-3 or Bradley (which can have its turret part
  somewhere else in memory) overwrote the first one's settings, and the first one then aimed with the wrong input or
  180 degrees off. In the live log, the BMD-3 main gun was found "turned 180 degrees" on the first one and "0 degrees"
  on the second. Other fixes:
  - A turret that someone had already turned when it was tested no longer sets the "where the gun points" offset;
    the offset found on a fresh vehicle is used.
  - A re-test starts clean (1.7.9 kept the last test's elevation part).
  - The elevation test pushes longer and harder: IFV guns elevate slowly and came out as "no elevation found".
  - A tank's or IFV's main gun that fails its test is tried again up to three times (live, the Abrams main gun failed
    once and its driver turned the hull at targets for the rest of the round).
- **Dips and climbs: full throttle.** On a route you drew (under 4 m off it), where the route drops or climbs 2.5 m
  within the next 40 m, or the vehicle is pitched 9 degrees or more, the driver guns it: full throttle plus boost
  (Shift), no stops for "steps" or "drops", no braking for the slope in front. This is for Panama Canal's half-pipe
  channel, where the bottom and the far slope read as a step and a wall and drivers lifted off half-way. Log: "guns
  ... through the dip / climb on its route".
- **Infantry shoot at vehicles.**
  - Every class now fires its rifle at light vehicles (quads, jeeps, boats, open emplacements: the crew sits in the
    open) out to 70 m, besides helicopters. Before, rifles only fired at helicopters, so a jeep crew could drive
    through a squad untouched.
  - Launchers and 40 mm grenades still go at every enemy vehicle (40 mm now out to 90 m), and a rocket goes at armour
    before a jeep at the same range.
  - Engineers get their rockets back over time: one every 25 s, up to 5. Before, five rockets lasted a whole life.
- **A driverless vehicle: drive it or get out.** When the driver gets out, a passenger moves over to the driver's seat
  whenever the flag is more than 55 m away (was 80 m for armour, 110 m for anything else), or gets out. Passengers no
  longer sit in a vehicle nobody drives.
- **Only routes you drew.** Old LearnViewer route lines (`<map>.routes`) are used only on a map with no routes drawn in
  the 3D map. On Panama Canal a driver took one of those old lines, which the 3D map doesn't show. Also:
  - Two drawn roads count as crossing only where their lines really intersect. 1.7.9 linked any points of two routes
    within 5 m, which tied roads running side by side together.
  - Where two drawn roads meet at a sharp angle, the shared point can lie past the fork. The route used to run out to
    it and double back; that spike is now cut and the driver takes the fork directly. On your Arica Rush routes, 136
    of 3247 test trips had such a doubling back; now none do.
- More vehicle names count as armour: BTR, M113, CV90.

## What changed in 1.7.9 - drivers: forward out of the HQ, forks, traffic, jams, always a job

From a live round on Panama Canal and the vehicle driving in ThugBot 0.4.8 / FloodBots.

- **No backing up at the start.** A vehicle only reverses to turn round when its nose is really at a wall (2.5 m). 1.7.8
  also backed up whenever something stood 4 m in front and the road lay to the side - a vehicle parked in the HQ with
  another one in front of it backed out first instead of turning forwards onto the road. Once it backs round it keeps
  at it until it faces the way (1.7.8 flipped between forward and back for seconds). In the harness it now leaves a
  boxed-in spawn 3 - 9 s sooner.
- **Joining the roads ahead.** Route points the vehicle has already passed are dropped, and joining the road network
  at a point behind the vehicle costs more, so it drives on along the road it is on instead of turning back for a
  point behind it.
- **Forks and corners.** With a fork or corner coming up (5 m plus 0.6 s of travel), the driver aims 5 m down the road
  it turns onto, so it starts the turn in time and takes it on an arc. A branch you drew stopping up to 8 m short of
  another road (was 4 m) is joined to it, and roads that cross without sharing a point (points of two routes within
  5 m) are linked, so an X crossing is a junction too.
- **A vehicle in the way.** Every driver watches the next 35 m of its route for vehicles:
  - one going the same way: it follows at a gap (slows at 16 m, stops at 9 m);
  - one coming the other way: both keep right;
  - one stopped (empty: after 1 s, crewed: after 3 s): it looks for a safe way round - beside it on the right or the
    left, 1.5 m clear of both hulls, on the drive map, with nothing solid along either side of the hull - drives round
    it and straight back onto the route 10 m past it ("goes round the stopped ... and back onto its route");
  - no safe way round: it waits; still blocked after 10 s, that road is closed for a while and counted as jammed, and
    it takes another road ("can't get past the stopped ... - takes another road").
- **A vehicle is not a barrier.** A "low obstacle" that turns out to be a vehicle is traffic, not cut from the drive map
  or closed as a road. Live, a quad saw the Bradley parked beside it in the HQ as a low obstacle, closed the HQ's road
  out for 4 minutes and the drivers there found no way out. Roads are also never closed within 35 m of where the
  vehicle started, and a barrier only closes the road when it stands across the route line itself (not a wall beside
  it).
- **Jammed roads.** Where drivers get stuck, or can't get past a stopped vehicle, the road counts as jammed: it costs
  more for the next drivers' routes (the score halves every 4 minutes), so they take a different road while it keeps
  jamming ("traffic jam at ... drivers prefer another").
- **Drivers always have something to do.** A driver at a flag its team holds, with nobody attacking it, drives on at
  once: to the nearest flag the team doesn't hold, or to one under attack, or - every flag held - after 15 s on to
  the held flag nearest the enemy. Drivers are no longer made guards of held flags. Live, tanks and IFVs parked on
  their own flags and the crews got out after 25 s ("waiting too long for the next flag"). Driving 25 m now also
  counts as progress, so a vehicle working its way round near a flag is no longer abandoned after 35 s.
- Harness (300 s, 3 seeds each): Conquest vehicles drove 4.5 km a round on average (1.7.8: 3.7 km), with no "waiting
  too long" exits; a jeep parked on the road was passed on the right 7 times in 3 runs, the driver back on its route
  4 - 11 s after it started round; a jeep in a lane too narrow to pass: the driver took the other road after 10 s (3 of 3). ASan clean.

## What changed in 1.7.8 - adding maps in the launcher works

- **ADD TO LIST was broken for a single map.** Picking one map and pressing ADD TO LIST wrote its parts into
  `maplist.txt` as four bogus lines - `Levels/M`, `Levels/P`, `Levels/C`, `Levels/0` - instead of the map.
  (PowerShell unrolled the one picked map entry; picking several happened to look right in the list.) Fixed.
- **Broken lists repair themselves:** lines in `maplist.txt` that aren't a BC2 level are dropped (and duplicates removed)
  the next time the launcher shows that server's list, with a note in the status bar.
- **Double-click** a map on the right to add it.
- **Another mode or BC2/Vietnam no longer just refuses:** BC2 runs one mode per list, so adding Rush maps to a Conquest
  list (or Vietnam maps to a BC2 list) now asks whether to start a new list with the maps you picked.
- The status bar says how many picked maps were already in the list.
- **Latest navigation data included.** Vehicle routes now ship for Panama Canal, White Pass, Laguna Presa, Arica Harbor
  (Rush), Phu Bai Valley and Operation Hastings, besides Atacama Desert and Port Valdez. The package's navcache has
  every map's current grid, vehicle scan, roads, foot routes, objectives and learned data, including Laguna Presa
  Conquest (new).

## What changed in 1.7.7 - tanks fire further, drivers take another road when one is blocked

- **Tanks and IFVs engage at longer range.** A tank's or IFV's main gun now picks targets out to 450 m (it was 260 m),
  and enemy vehicles count as nearer than they are, so armour is engaged out to about 640 m. Other gun seats reach
  300 m. The aim already allows for the shell's travel time and drop. The log shows long shots: "engages an enemy
  vehicle 611 m away".
- **No extra lag from the longer range:** the gunner now checks the nearest targets first and casts at most 5
  line-of-sight rays per target pick (before, every enemy nearer than the best so far was checked - with a 450 m range
  that could be dozens of rays three times a second for each gunner).
- **A blocked road is closed for every driver.** When a driver on a saved road finds a barrier across it, or gets stuck
  there, that stretch of the road network (8 m round the spot) is closed for 4 minutes. Drivers then take the next-best
  way along the other saved roads. Log: "routes: the road at (x, z) is blocked - closed for 240 s, drivers take another
  way".
- **Drivers already on their way change road early.** A driver whose remaining route runs through a newly closed stretch
  takes another road at once ("road ahead is closed - takes another road"), instead of driving up to the barrier first.
  This check runs only when a road is closed, so it costs nothing on normal ticks.
- If the saved roads offer no other way while a road is closed, the driver uses the drive map, which has the barrier
  cut out, to go round it.
- Tested in the harness: a barrier row dropped across a saved road that has a detour. In every run where a driver
  reached the barrier (4 runs), it backed off and took the detour. Closures are cleared when the map changes.

## What changed in 1.7.6 - rubber-banding fixed (the indoor survey)

- **Cause:** the survey that looks for the way into a building (an M-COM upstairs, or any spot within 45 m that the grid
  has no route to) cast 500 rays a tick and only checked between whole points. On Atacama Desert (live log, 30 bots)
  that cost the server 13-15 ms a tick on average while a big survey ran (8474 points over 13 s), single ticks of up to
  166 ms, and the server's own log (`Instance\RuntimeLog_*.log`, `GameTimer`) showed **2-4 s lost out of every 10 s**
  exactly then (230 and 190 frames instead of 300) - the players' rubber-banding. Outside the surveys Phoenix used
  8-10 ms a tick and the server lost nothing.
- **Fix:** the survey now runs on a clock - at most 1.2 ms a tick, stopping between single rays-worth of work (one
  neighbour of one point) and going on next tick. A big survey takes longer to finish; the server no longer stalls.
- The `perf:` line now shows the survey's time separately ("indoor survey").

## What changed in 1.7.5 - the launcher sees a running server, and attaches the bots

- **A server whose level is up shows LIVE** even when its RCON doesn't answer the launcher: the launcher also reads the
  server's own log (`Instance\RuntimeLog_*.log`), which says "Loading server level ..." and "Server level ... loaded".
  1.7.2 - 1.7.4 only believed RCON, so a server that was up stayed on LOADING and the bots never attached. The card then
  says the level is up and the players are unknown, and the status line shows why RCON failed.
- **AUTO-ATTACH works for any server that is up**, also one started with BFBC2.bat or the classic launcher - once per
  server process (a server that already has Phoenix is left as it is).
- RCON is tried on 127.0.0.1 and ::1 (the server listens on "localhost" only); a server whose RCON failed is asked again
  after 60 s, so a silent RCON doesn't hold the window up.
- The server process is also found by its RCON port, when a server running as administrator hides its command line.
- Setting the game with PLAY BAD COMPANY 2 now makes the map pictures too (before, only PATHS did).

## What changed in 1.7.4 - routes come with Phoenix

- **Ready-made vehicle routes** for **Atacama Desert** (Conquest: 28 routes from the US HQ, 48 forks) and **Port Valdez**
  (Conquest: 9 routes, 18 forks), in `navcache\`. They reach the shared navcache when the bots attach, so drivers use
  them from the first round. More maps will follow in later releases.
- Route files from a release are taken when they hold more routes than yours (a bigger file); your own file is kept
  beside it as `<map>.vroutes.before-1.7.4`. A map you have no routes for simply gets them.

## What changed in 1.7.3 - drivers take the forks in your routes

- **Vehicle routes are one road network.** Drawn routes that share a stretch, fork off each other or end on another
  route (within 4 m of its line) are joined into roads and junctions. A driver now takes the shortest way along those
  roads to the point nearest its flag and turns at the forks on the way. Before, it picked ONE route and drove it to its
  end: where that route ended at a T junction (or the route that went on was a different one) it carried straight on
  towards its flag, into the wall across the junction. On the Port Valdez and Atacama routes this makes 18 and 48 forks.
- **Slowing down for corners.** Every corner in the next 60 m gets a speed to take it at (a 90 degree fork: 5 m/s, a tank
  4 m/s), measured over 8 m in and 8 m out so a corner drawn as two or three points still counts as one sharp corner. The
  driver brakes in time to make it - 1.7.2 only lifted off the throttle above 9 m/s and slid through 90 degree turns.
- Measured in the test harness on a T junction: 1.7.2 drove 60 m straight past the junction; 1.7.3 slows from 9 to 6 m/s,
  turns, and stays within 3 m of the road through both 90 degree corners.

## What changed in 1.7.2 - map pictures in the launcher

- Every map in the launcher has a picture: its overhead map, the same one the game shows as the minimap. The maps list
  shows them, the map you pick is shown large above it (name, mode, level), each server's map list shows them, and each
  server card shows the map it is playing (or will start on).
- The pictures are made on your PC from your own Bad Company 2 files (`tools\thumbs\PhoenixThumbs.cs` reads each
  level's `minimapTexture` out of the game's `.fbrb` archives) and kept in `thumbs\`. Nothing is downloaded, and no game
  pictures come with Phoenix. It happens once, in the background, the first time the launcher knows where the game is
  (PATHS, or PLAY BAD COMPANY 2); **MAP PICTURES** does it again.
- Arica Harbor and Laguna Presa have no overview in the game files: their pictures are drawn from Phoenix's own scan of
  the map instead (as soon as the bots or the map scanner have scanned it). Cold War and Heavy Metal use the overviews of
  the campaign levels they come from.

## What changed in 1.7.1 - flags and M-COMs on the 3D map, a scanner for every map, real map names

- **Map scanner: SCAN ALL MAPS** (Phoenix-Launcher). Plays every Bad Company 2 map once on the selected server with
  Phoenix in scan mode (`ScanMode=1`: no bots, the survey runs flat out) and moves the server on as soon as a map is done.
  Each map then has its scan (grid, stairs, vehicle scan), its flags - or every Rush stage's M-COMs - its spawns and its
  vehicles in the 3D map. One pass per mode (Conquest, Rush, Squad Rush, Squad Deathmatch, then the same for Vietnam,
  which needs `GameModID = VIETNAM`); the server is restarted for each pass. Choose the maps not scanned yet, or all of
  them again. The map list, ServerOptions.ini and phoenix.ini are put back afterwards (also when you press STOP SCAN or
  close the launcher). Plan on 2 - 8 minutes a map, longest for a map never scanned before.
- **Flags and M-COMs on the 3D map.** Flags show the game's own names ("A: CommCenter", "US Base") and starting owner;
  M-COMs are red crates labelled by stage ("M-COM Stage 2 A"), at their real height (some stand upstairs). The bots now
  save every Rush stage's M-COMs (the game lists all of them when the round starts), ordered from the attackers' first base.
- **Old maps filled in from the bot logs.** Maps scanned before 1.7.0 had nothing but the grid. When the 3D map starts it
  reads the bot logs of this and the other Project Phoenix folders next to it (`tools\Map3D\import-logs.js`) and saves
  each map's flags, M-COMs, spawns and vehicles - only where the bots haven't saved them themselves.
- **Map names.** The 3D map lists maps by name and mode ("Arica Harbor - Rush  [MP_006]") instead of their navcache key;
  LearnViewer adds the mode, so the Rush and Conquest versions of a map can be told apart. A one-line `<map>.name` file
  in the navcache names an old grid nothing else names.
- **Every Vietnam mode.** The server has Vietnam Rush (`NAM_MP_00xR`), Squad Rush and Squad Deathmatch as well as
  Conquest: both launchers list them, and Phoenix now plays `NAM_MP_00xR` as Rush (1.7.0 took it for Conquest).
- The launcher restarts a 3D map server left running from an older version.

## What changed in 1.7.0 - a route network bots keep to, a 3D map to draw routes, a new launcher

- **Routes bots always follow.** Every map now has a route network, kept in two files in the shared navcache
  (`PhoenixNavcache\`):
  - `<map>.froutes` - **foot routes**. The bots plan them themselves in the background, one at a time: between every pair
    of objectives (flags or M-COMs) and from each team's spawn areas to every objective (`AutoRoutes=1`). A soldier heading
    for an objective joins the route that ends there (the nearest one within 45 m), walks it point by point to its end and
    only then walks the last metres to the objective. Pushed off it in a fight, it goes back to the route, not past it.
    A planned route bots keep getting stuck on (3 times) is thrown away and planned again; a route you drew is never thrown away.
  - `<map>.vroutes` - **vehicle routes**. A driver whose vehicle is within 60 m of a route that takes it at least 30 m
    closer to its flag drives to the route and then **drives it to its end** - no corner cutting, no re-planning every
    15 s, no swapping to another route on the way. On it, the driver aims closer ahead (5 - 11 m), steers back from 2 m off
    the line, and slows down while it is off it. Only a barrier found across the route (a hazard cut) makes it go round
    and back onto the route. At the end of the route the normal road planning takes over to the flag. Lines drawn in
    LearnViewer (`<map>.routes`) count as vehicle routes too.
  - Every other driver goes back to its planned line from 3 m off it (was 5 m).
  - Both files are read again within 5 s when they change, so a route drawn mid-round is used in the same round.
  - The bots also write `<map>.objectives` (flags, M-COMs, spawns) and `<map>.vehicles` (where the vehicles stand) every
    30 s, and `live.txt` (the map being played), for the 3D map.
  - `[Routes]` in phoenix.ini: `Routes=0` turns the route network off, `AutoRoutes=0` keeps only the routes you draw.
- **3D map + route editor** (`tools\Map3D`, the "lidar" view): the navigation scan the bots make of each map - every
  walkable surface, up to 6 floors per cell, walls, ledges and roads - shown as a 3D point cloud in your browser, with the
  flags, M-COMs, spawns, vehicles and every route on top. **Draw foot routes and vehicle routes by clicking on the ground**,
  move or delete points and whole routes, and save: Phoenix uses them within 5 s. Every save backs the old files up into
  `PhoenixNavcache\backup_3d\` first. Start it from the launcher (**3D MAP**), or with `node tools\Map3D\server.js`
  and then http://localhost:8644/ - it needs [Node.js](https://nodejs.org) (the LTS installer). It finds the shared
  navcache the same way the bots do (`NavcacheDir=`, else next to the server). It never touches the server.
- **New launcher: Phoenix-Launcher.bat** (PowerShell + WPF, nothing to install). Olive, sand and amber, with:
  - the backend: MySQL (through BF-Portable's `Start-MySQL-Safe.ps1` when it is there), the web server if your
    BF-Portable has one, the redirector and the BC2 emulator (`mase_bc2.exe`), with a status light each. MySQL is
    stopped cleanly (`Stop-MySQL-Safe.bat` / `mysqladmin shutdown`), never killed;
  - servers 1 - 4 read from BF-Portable's own `BFBC2*.bat` and `Instance*\ServerOptions.ini` (name, game port, RCON port):
    live map, mode, players and round over RCON; START / STOP / RESTART / RESTART ROUND / NEXT MAP (BC2's own
    `admin.restartMap` / `admin.runNextLevel`);
  - bots per server: **AUTO-ATTACH** attaches Phoenix to that server's process as soon as its level answers, ATTACH BOTS NOW
    and REMOVE BOTS; Windows asks for permission once if the server runs as administrator;
  - bot settings for all servers in phoenix.ini: bots per team, difficulty, vehicles (off / ride / drive), helicopters,
    routes and auto routes;
  - each server's `maplist.txt`: BC2 plays one mode per list, so pick a mode (and Vietnam), add maps, reorder, remove,
    set the rounds, **PLAY THIS MAP NEXT**, or **SWITCH LIST TO MODE** (each map becomes the same map's level in that mode).
    Vietnam maps set `GameModID = VIETNAM` in ServerOptions.ini for you. The first change backs each file up as `*.phoenix.bak`;
  - tools: 3D map, LearnViewer, the bot log, the navcache folder, phoenix.ini, the classic launcher, and **PLAY BAD COMPANY 2**.
  - `PHOENIX_LAUNCHER_TEST=1` prints what it found without starting anything.
- Made for Bad Company 2's engine (Frostbite 1.5): the route network runs inside Phoenix's own BC2 runtime - its BC2
  navigation grid (6 floors per cell), its BC2 objectives and spawns, its BC2 vehicle driving. Nothing from the BF4 or
  Hardline bot mods' engine code was used; only the route file ideas and the 3D page were carried over and adapted.

## What changed in 1.6.10 - vehicles that drive at speed, routes for every driver, snipers up high

From the Panama Canal round with `Verbose=1`:

- **Vehicles crawled - fixed.** The front feelers reported their own length when they hit nothing, and at low speed that length (7-8 m) was under the 8 m "something close in front" limit: a slow vehicle always believed it was blocked, held the throttle at 0.4 and never got faster. Half of all driving samples were under 1 m/s, most with "clear 7.0". A feeler that hits nothing is now clear.
- **Vehicles driving into walls on a clear road - fixed.** Three things in the live log: (1) the front feelers started 3 m ahead of the vehicle's centre - right for a tank, but a quad is 2 m long, so with a wall 1-2 m ahead the feeler started beyond it, read "clear" and the quad drove on into the wall at full throttle; they now start at each vehicle's own bumper. (2) The escape from a dead end picked the freest heading across the front half only, whatever the route wanted, and turned towards it with the throttle on - against a wall that only pushes the nose in; now it looks all round, prefers the route's direction, and a wheeled vehicle not yet facing the way out **backs round** (wheel the other way). (3) A wheeled vehicle with its nose within 2.5-4 m of a wall and facing well away from its route backs round instead of pushing forward.
- **Routes along walls and cut corners - fixed.** Two things made vehicles clip buildings: (1) the drive map keeps the ring of cells beside a wall dear so routes run down the middle, but the map's roads and the cells a human drove overwrote it with the cheapest classes - a road or a lane you drove between two buildings drew the route along the wall; those cells now stay wall-side (dear). (2) The driver aimed at a point a speed-dependent distance ahead (or just past a corner) and only checked that its centre line stayed on the drive map - the body cut the bend and its front corner caught the building. Now, every 0.2 s, two rays from the front corners of the hull (half its width out: quad 0.8 m, wheels 1.4 m, tanks 2 m) must reach the aim point; otherwise the aim point is pulled back along the route until they do, so the vehicle keeps to its line round the corner.
- **Overshooting the end of a route - fixed.** The end of a route counted only within 8 m of its last point; a tank at 10 m/s passed that between two looks, turned round for the point now behind it and drove back and forth. Drivers now slow down in the last 30 m of route and brake from speed in the last 15 m, and a vehicle that has rolled past the end drives on towards the flag and plans on from where it is instead of turning back.
- **Stuck spots no longer split the drive map.** Each spot where a vehicle got stuck twice was cut out of the drive map for good (kept in the `.learn`). 74 of them on Panama Canal had split it into 470 pieces, and a base whose way out crossed one got routes that ended 170 m short of the flag. Spots learned in earlier rounds now make the drive map dear (routes go round them) instead of cutting it; a spot found in the current round is still cut until the round ends.
- **Vehicles keep moving.** Past the end of a route a vehicle drives on towards the flag (kept on the drive map) while the next route is planned - never stopping and never abandoned there; the crew gets out at the end of a route only within 60 m of the flag. The drive areas are relabelled at most every 5 s (a whole-map pass that cost the drivers 6-8 ms a tick).
- **Trees and posts in front of one side of the hull.** The three fanned feelers start at the middle of the bumper, so a trunk in front of one side of a tank was between them - it drove straight into a tree it had all the room to miss. Two more rays now run straight ahead from the bumper's corners (the vehicle's width); something there slows the vehicle and steers it to the other side.
- **Faster driving.** Half throttle is a crawl in BC2, and several limits held drivers there: near the flag (now 0.75 within 50 m, was 0.6 within 80 m), off the route (0.7, was 0.5), fighting (0.75, was 0.55), and the end of the route (now only for a route that really ends at the flag; 0.75 / 0.5 in the last 30 / 12 m). Harness: average speed 8.3-8.6 m/s, was 7.2-7.4.
- **Drivers waiting for the planner - the real cause.** Each call snapped the route's start and end onto the drive map again; every change to the map (another vehicle's hazard cut, a stuck spot, the cells a human drove) could move them a little, and the planner then threw the half-done search away and started again ("waited 60 s for the planner", 10 times in 8 minutes). A request now keeps its start and end until it is answered - which also saves the relabelling of the whole drive map on those calls.
- **Boost uphill.** Bot drivers hold Sprint (Shift, the vehicle boost) when the vehicle points uphill (more than ~4 degrees) or the route climbs 1.5 m or more over the next 25 m, with the throttle on and nothing close in front. With `Verbose=1` the log says when ("boosts 'BMD-3' uphill").
- **Your driving is everyone's route** (unchanged, confirmed in the log): the cells a human drives are the cheapest ground on the single drive map that every bot driver plans on - US and RU alike - from the next 30 s on, and they are saved in the map's `.learn` in `PhoenixNavcache` every minute (a 10-minute tank drive on Panama Canal added about 950 cells).
- **Drivers waiting for a route.** 11 of 18 drives ended "waited 25 s for a route": the planner had 1.5 ms a tick for 30 bots and vehicle routes queued behind soldiers. Now vehicle routes go first and get 2 ms a tick while they run; a driver waits up to 60 s while the planner is still working (and the vehicle is not marked as having no route); and **routes are kept and reused** - the next vehicle from about the same spot to the same flag drives at once (each leg checked against the drive map; a hazard cut on the route drops it).
- **Passengers trust a driver that is getting somewhere** (a road that goes round or a driver waiting for its route was "the ride is not getting closer" after 35 s).
- **Vehicles at a captured flag are taken**: bots drive when their next flag is 70 m away (60 m for armour; was 110 / 80 - Panama's flags are 94-166 m apart). With `Verbose=1` the log says when a bot leaves a nearby vehicle because its flag is too close.
- **Abandoned vehicles are taken.** Bots only looked at vehicles within 60 m, never at the other side's, and a vehicle left for want of a route was skipped for 90 s - so vehicles left out on the map stood there all round. Now an empty vehicle is considered from 100 m (armour 140 m), an empty enemy vehicle can be taken (as in BC2 - but not their helicopters or guns), the crew still goes back to the ride it came in from 120 m, and the skip is 45 s.
- **More of the map's roads used**: a road line counts when 45 % of it runs over drivable ground (was 60 %; Panama Canal's side roads were 50-56 %).
- **Strafing stays on the route**: in a fight, a bot more than 2.5 m off its route strafes back towards it, and one 1.5 m off never strafes further away; after the fight it goes on along the route (or plans a new one from where it stands).
- **Snipers go up**: every 40-80 s a recon without a high spot has an even chance of taking one - a roof, an upper floor or a ridge 35-125 m from its flag - and shoots from there.
- **Lag check**: every status line is followed by `perf:` - what Phoenix costs the server per tick (world, navigation, bots; average and worst).
- **Server lag - the navigation spikes.** The `perf:` line of the first 1.6.10 match showed navigation ticks of 75-233 ms: a stuck bot asks for its patch of the map to be surveyed again (a wall blown open, rubble), and that re-probe - thousands of rays - ran in one tick, 40 times a minute. Re-probes now run a little at a time (at most 1.5 ms a tick). The server's own log (`Instance\RuntimeLog_*.log`, the `GameTimer` lines) showed the spare time per 10 s at 0-0.9 s against 3-5 s in 1.6.8; the vehicle routes' extra planner time is 2 ms a tick (3 ms in the first 1.6.10 build). `perf:` now also splits the bots' time into thinking, driving and the movement step, and gives the rays a tick.
- The server console's `onPlayerAuthenticated NOT IMPLEMENTED` warnings are harmless: the server prints one each time a bot player gets its scoreboard identity (about 30 at the start of a round).

## What changed in 1.6.9 - one navcache for good, vehicles that keep to the road, swimmers that get out

**Your navcache is always used.** The navigation cache and everything the bots learn (stuck spots, the routes you drove, the routes you drew, the vehicle scan, the map's roads) now live in **one folder next to the BC2 server**: `<server folder>\PhoenixNavcache`, e.g. `D:\BF-Portable\Battlefield_bc2_Server\PhoenixNavcache`. Every Phoenix version and every install uses it, so unzipping a new version no longer starts every map from nothing. When the bots attach, the install's own `navcache\` folder (where older versions saved) is merged in: files the shared folder lacks are copied, a bigger `.learn` / `.routes` is taken, nothing is deleted - and a `WHERE-IS-MY-NAVCACHE.txt` there says where it went. The log says `navcache: ... (shared by every Phoenix install)`. `NavcacheDir=` in `phoenix.ini` picks another folder; the launcher's learning-map button names the folder to open.

**Vehicle routes keep to the road** (checked in the offline harness: on the road test, 71 % of the driving on the road, against 30 % in 1.6.7 and 8 % in 1.6.8).
- *The planner was greedy.* Its distance estimate counted 0.7 a metre - more than open ground (0.5) or a road (0.35) costs - so it ran straight at the flag and a road beside the line barely counted. It is 0.4 now (and the search may look at 40 000 cells, was 16 000).
- *Short cuts may not be dearer than the route.* Smoothing a route took any straight line up to 80 m that stayed on drivable ground - straight across the field beside a diagonal road. A short cut now has to cost no more than the planned stretch it replaces, the first leg from the vehicle included.
- *Barriers across the road.* A driver that sees a low obstacle ahead now follows it sideways and cuts the whole line of it from the drive map, and **stops** until the new route is there (1.6.8 drove on along the old route into the barrier it had just seen).
- *Passengers taking the wheel* get out of their seat first and then into the driver's (1.6.8 asked the game to enter the driver's seat from inside another seat).
- *A map's first round:* no ground vehicle is driven until the grid is ready, and a driver already in one gets out without the vehicle being marked as having no route (1.6.8 then kept every vehicle parked for 90 s more).

**Swimmers get back to land.** A swimmer used to head for the nearest climbable bank within 45 m and was redeployed after 25 s (38 times in one Panama Canal round). Now it picks the best bank within 120 m - climbable, on the connected map, on the way to where it is going - jumps to climb the lip once it is there, and is redeployed only when it stops getting closer for 20 s (or after 2 minutes). Out of the water, it plans a route from where it climbed out.

**Back on a route, whatever the distance.** A soldier that cannot get a route because it stands on a part of the grid that is not connected to the rest (rubble, a ledge, a roof, a bank) walks to the nearest connected ground first - however far - and plans from there, instead of walking straight at its goal ("move: Joe has no route ... back to it 23 m away first").

## What changed in 1.6.8 - off the first flag, vehicles on the roads, no crews left sitting

- **Bots no longer stay at the first flag they take.** The vehicle that spawns at a newly taken flag often had no route out ("A* exhausted after 1 nodes"). A bot got in, waited 25 s for a route, got out - and 6 s later it or a teammate got back in ("back to the ride we came in"). In the 1.6.7 log a whole team sat at CommCenter this way. Now a vehicle its crew left for want of a route (no drivable route, waited 25 s, no progress in 35 s) is left alone for 90 s, and the bots walk their route to the next flag.
- **Why there was no route: the vehicle's own hull.** The planner checks a vehicle route with physics rays that start at the vehicle - inside its own hull - so the first leg always looked obstructed and the edges round the start were blocked one by one. The 5.5 m around the vehicle are no longer ray-tested (the drive map already keeps it off walls).
- **Vehicles follow the roads.** 1.6.7 drove a straight line at the flag whenever open ground was drivable within 120 m - the most common vehicle route in the log was two points, the vehicle and the flag, across the fields beside the road. That short cut is now for the last 30 m only, and a smoothed route leg with one end on a road may leave it for 3 cells at most, so the route turns off the road where the planner turned off.
- **Passengers and gunners when the driver gets out.** Seat 0 could still name a driver who had left, so a crew sat in a parked vehicle until "the ride is not getting closer" 35 s later. A driver now counts only while the game has him controlling the vehicle. With no driver, a passenger moves over and drives when bots drive that vehicle and the flag is far enough; otherwise everyone gets out after 1.5 s.
- Built with clang (LLVM) + the Visual Studio 2022 Build Tools libraries (static runtime), see `build-msvc.sh`; the MinGW `build.sh` still works.

## What changed in 1.6.7 - always on a route

- **Back on the route after a fight.** Fighting (planted feet, strafing, a knife rush), a side-step or a push can leave a soldier metres off its route; 1.6.6 then walked straight at its old waypoint through whatever stood in between. Twice a second each bot now checks its route: a later waypoint that is closer and in clear sight is taken; more than 5 m off the current leg, or walled off from the next waypoint, and it plans a new route from where it stands ("move: Joe is 7 m off its route - a new route from here").
- **Routes at every distance.** 1.6.6 only planned routes to goals more than 6 m away and walked the last 6 m straight - into the wall between it and a flag point or an M-COM. Now a goal 1.5-6 m away is walked straight only when that straight line is the route (clear at knee and chest height, same floor); anything else gets a planned route, however close. In the test house the upstairs M-COM was armed in half the time.
- Vehicles already re-join their route line (1.6.6): a driver off the line steers back to it, and plans again when far off - also after a tank turns its hull onto a target.

## What changed in 1.6.6 - roads, vehicles that stay on them, no more ghost bots, the Atacama crash

**Ghost bots and soldiers floating into the sky - fixed.** A bot pinned in place (wedged, or standing on air) was "redeployed" with the engine's leaveGame, which only *detaches* a living soldier from its player. The soldier stayed in the world with nobody controlling it: standing still, no AI, hit reactions but no damage - and if it was detached in the middle of the little hop that frees pinned bots, it kept drifting upwards. One Panama Canal round left 109 of them. Phoenix now kills the soldier with the engine's own suicide (what the console's suicide does) and the bot respawns as the same player. Stop-Bots does the same: living bot soldiers are killed first (crews are taken out of their vehicles first), then the players are removed - no soldiers left behind.

**Crash on the change to Atacama - fixed.** The vehicle-spawner list had five labels for six kinds; the first stationary-gun spawner read past the table.

**Vehicle routing.**
- *Never drive blind.* 1.6.5 drove in a straight line at the flag whenever the planner found no route - 170 times in one round, and that is where most stairwells, dividers and alleys came from. Now a vehicle without a route waits for the planner (25 s at most) and its crew gets out if there is no road at all.
- *Connected drive areas.* Every drivable cell knows which connected area it belongs to. A route starts in the big area next to the vehicle and ends at the cell of *that* area closest to the flag. A flag in a courtyard or a building gets a route that stops short ("route ends 31 m short of it, the crew walks from there").
- *Partial routes.* A search that runs out of time still returns the route to the closest point it reached; the driver re-plans from its end.
- *No crossing a kerb or divider.* The vehicle scan's bad links are now blocked in the planner itself (1.6.5 only made the cells beside them dearer, so a route could still cross a divider).

**Driving the route.** Drivers follow the route *line* (pure pursuit): they aim at a point a speed-dependent distance ahead along the route, never past a sharp corner (they aim just beyond the corner instead of cutting across the inside), and only where the straight line to that point stays on the drive map. A driver that drifts more than 5 m off the line steers back to it slowly; 25 m off, it plans again from where it is.

**Hazards ahead of the bumper (wheeled vehicles).** Every quarter second: rays at 0.5 m over the ground ahead (barrels, road blockers, low walls - below the 1.2 m wall feelers) and the ground every 0.8 m for 5-10 m (steps, stairs, kerbs too high for the vehicle, drops). A hazard on the route within 7 m is cut from the drive map and the route planned round it *before* the bumper gets there ("Joe sees a low obstacle 6 m ahead of 'Vodnik' - 1 drive cell cut, new route").

**The map's own roads.** A BC2 level carries its roads as data: road objects (`RoadData`, the centre line the single-player AI drivers used) and terrain road decals painted along terrain splines. The server loads that data, so Phoenix now finds it with the same memory scan as the flags and vehicles, checks every line against the ground (a line that does not run over drivable ground for most of its length - a river, a cliff decal - is dropped) and makes the road cells the cheapest class after human-driven ones. The runtime log lists what was found (`roads: ...`), and the lines are saved as `navcache\<map>.roads`; the learning map draws them (layer *Map's roads*). Not every level may have this data on the server - the log says so, and vehicles then use the drive map, the vehicle scan, your driving and your drawn routes as before.

**Other.** Logs and reports no longer show the Windows user name (`C:\Users\~\`).

## What changed in 1.6.5 - a vehicle scan of every map, stuck spots remembered, backing out of alleys

**Did vehicles learn from getting stuck before? No - only for that round.** A vehicle stuck twice at a spot cut it from the drive map, but only in memory: the next round (or a server restart) it was back. Soldiers' stuck spots were saved; vehicles' were not.
- Now each spot is saved as `vstuck x y z` in the map's `.learn` file and cut from the drive map every round.
- The learning map shows these spots as crossed squares, with a "Where vehicles got stuck" list.

**Vehicle scan (roads and where a vehicle can really pass).** The drive map came from the soldiers' grid: flat, open 2.5 m cells. At that size it can't see what stops a wheel and not a soldier: a kerb, a road divider, a low wall, a flight of steps.
- Once per map, after the grid is ready, Phoenix now checks every link between two neighbouring drive cells with rays:
  - the ground every 30 cm along it (a rise of more than 0.4 m at once is a step, a kerb or a divider);
  - two rays at bumper and bonnet height (0.4 / 0.9 m).
- A thin board doesn't count, because a vehicle breaks a wooden fence. Concrete does count.
- A cell with two or more bad links leaves the drive map. A cell with one becomes the dearest kind: routes cross it only when there is no other way, and never on a short cut.
- The scan uses about 600 rays a tick, taking 20-40 s on a big map while bots play. It is saved as `navcache\<map>.dscan`, so it runs once per map. The log says `nav: vehicle scan done - N link(s) a wheel cannot cross`.
- Your driven and drawn routes always win over the scan.

**Backing out of alleys.** A stuck vehicle used to look for the freest way out across its front half and drive at it. In a dead end everything ahead is a wall, so it turned back and forth there.
- Every vehicle now drops a breadcrumb every 4 m.
- When it is boxed in, it reverses for up to 4 s with its tail towards where it was 10-20 m ago, then drives on. The log says `backing out the way it came`.

## What changed in 1.6.4 - draw the routes vehicles take, tank guns that point the right way

**Draw vehicle routes on the map.**
1. Open **Bot learning...** in the launcher, then **Open navcache folder**. Every map with a `.nav` is listed now, even one with nothing learned yet.
2. Pick the map and press **Draw vehicle route**. Click along the road from start to end. Drag to pan and scroll to zoom. **Undo point** (or Backspace) takes back the last click, **Finish route** (or Enter) ends it, and you can draw as many as you like.
3. Press **Save routes** and save `<map>.routes` into the `navcache` folder. In Chrome / Edge a Save dialog opens; other browsers download it and you move it there.

Bot drivers prefer a drawn route like one you drove: it costs 0.3 a metre against 1.0 for open ground, and it's about 7 m wide. Phoenix checks the file every 10 s, so you can draw while a round is running and the next routes use it. The side panel lists each route with **Show** and **Delete**. Phoenix never writes this file.

**Tank main guns aimed off.** Phoenix finds a turret by watching which part of the vehicle model turns when it tries the controls, then aims with that part's forward axis. On some models (the T-90 and Abrams on Panama Canal) that part's axis isn't the barrel's - it is a quarter or half turn off. So the gun was laid at the target with the wrong side, and fired sideways or behind. BC2 spawns turrets facing the hull's front, so where the part pointed before the test (to the nearest quarter turn) is now taken as "ahead". When there's an offset, the log says `turret part is turned N degrees from the gun - corrected`. Elevation gets the same correction.

## What changed in 1.6.3 - M-COMs that arm, buildings, stairs and doors

**The game refused every bot arm and defuse.** In your Arica Harbor and Atacama logs, every try at an M-COM came back "refused by the game" while the M-COM was on, unused and with no delay. That covers attackers at 1 m and defenders standing on an armed one.
- Past those checks the game's `interact` turns a player away for three more reasons:
  - a test on the soldier,
  - a test for areas where interaction is blocked,
  - the arming animation not starting for that soldier.
- All three are about a human's body and HUD. A bot that has held Interact at the M-COM for the full hold time is now let through: Phoenix asks again with those three checks skipped for that one call, then puts the game's code back.
- The log says which check stopped it ("arm animation would not start" or "soldier / area check") and "done (with the human-only checks skipped)" when the retry works.

**Ways into buildings (stairwells, upper floors, doors).** The level grid is 2.5 m a cell. A BC2 stairwell is about 1 m wide and turns back on itself, and a closed door is a panel the grid's rays see as wall. That's why ten White Pass defenders stood at the foot of the stairs under M-COM A (6.7 m up) with no route ("path 0/0").
- Phoenix now surveys the building itself at 0.5 m with rays, from the M-COM outwards. For each step it checks the floor (a stair step rises 0.55 m at most), head room and that no wall is in between. It keeps going until it is out under the open sky on the ground, then stores that way in.
- Every M-COM is surveyed when it comes on, and so is any spot within 45 m that the grid has no route to.
- A closed door is told apart from a thin wall: the panel is under 20 cm thick and set in something different (a frame, a thicker wall, or open space beside it). The survey goes through it only when there is no open way, and bots knife it open on the way in.
- Bots walk the way in step by step. They don't swerve round stair steps, which the obstacle checks took for walls. They stay off a stair's open side where they can, and climb each step before taking the next.
- A bot that makes no progress on the way in for 10 s falls back to the usual unsticking for 15 s.
- The log shows `indoor: way in to (...) found - from (...), N point(s), climbs X m, D door(s) to knife`, `indoor: X takes the surveyed way in` and `indoor: X knifes the door`.

**Helicopters stay over the battlefield.** The battlefield is the box round every flag, M-COM and spawn, plus 60 m. A helicopter nearing its edge turns on the spot back towards the middle, then flies in, instead of flying out until BC2 kills the pilot.

**Arming distance.** Bots arm from under 1.9 m (2.4 m once pressed against the crate). The M-COM's UseWithinRadius is 2 m, and 1.6 armed from up to 3.5 m.

## What changed in 1.6.2 - drivers keep to the road

- **The route planner was greedy for vehicles.** It weighted "straight at the goal" 1.5x over what the route costs, so a beeline over open ground beat a road every time, and road and human-route costs barely counted. Now that weight is 0.7, so the cheaper road (x0.5) and your routes (x0.3) win.
- **No more cutting corners off the road.** A route is smoothed into longer straight legs. 1.6.1 cut every bend straight across the field. Now a leg between two road cells must stay on road, and a leg between two cells you drove must stay on what you drove.
- **Straight drives only up close.** The "just drive straight there" shortcut is now used only up to 120 m (was 200 m); further than that, the vehicle plans a route.
- **Longer searches before a partial route.** Searches go on four times longer before settling for a part-way route.
- Phoenix can't see the game's road markings. A "road" is ground the grid measured as smooth. The roads it knows for sure are the ones you drive: every route you drive is preferred from then on, on every map.

## What changed in 1.6.1 - the Isla Inocentes crash

- **The server crashed about a minute into Isla Inocentes Rush.** When a bot swims, Phoenix marks that water on the map. 1.6.0 then threw away the vehicle route map and rebuilt it, but vehicle routes still being planned held on to the old one, and reading it crashed the server.
  - The water is now taken off the vehicle map where it is.
  - Any route still using a map that is thrown away is cancelled first.
  - The crash was reproduced offline with a memory checker and is gone in 1.6.1.
- **Only the current Rush stage.** Isla Inocentes has the M-COMs of all three stages switched on from the start, so 1.6.0 sent attackers to all six. Phoenix now remembers every M-COM it has seen this round, in order of distance from the attackers' spawns, and plays only the first stage that still has one standing (2 per stage, 1 in Squad Rush).
- **Stop All shuts MySQL down safely.** It runs XAMPP's own `xampp_stop.exe` (found next to `mysql_start.bat`), after the server and the emulator are closed, so the database is never killed mid-write.
- **Jet skis (PWC) are boats.** 1.6.0 tried to drive them on land routes.
- **Preferred human routes are used by every vehicle route.** The faster route planner had its own cost table, which still treated "humans drove here" like open ground.

## What changed in 1.6.0 - Rush that works, your driving, players and LAN games

**Rush: bots arm and defuse the M-COMs**
- Your Valparaiso log showed why nothing happened. On Rush maps the capture points are still "on": they are each side's spawn base, moving forward with every stage. 1.5.1 saw them, played Conquest on them, and never looked for the M-COMs. 1.6 ignores those bases in Rush and Squad Rush and always finds the M-COMs of the current stage.
- That also caused the swimming. The defenders' "flag" was Fishing Port, whose marker stands over the harbour. Defenders walked to it and into the water.
- An M-COM counts as in reach from 2.6 m, or from 3.5 m once the bot stops getting any closer (a crate or a wall in the way). Then the bot holds Interact for the arm or defuse time.
- When the game refuses an arm or defuse, the log says why: whether the interaction is on, how often it has been used, and its delay.

**Water**
- A swimming bot marks that water on the map's grid, and routes keep out of it from then on. It's saved in the .learn file.
- The bot then swims for the nearest bank it can climb. After 25 s in the water it is redeployed.
- A bot that keeps getting stuck at the water's edge is redeployed instead of wading round the harbour for 18 minutes (Dave did, in your log).

**Engineers: the repair tool is only out while repairing**
- After any gadget (repair tool, launcher, rockets, kit item), Phoenix selects the primary weapon directly. 1.5 pressed "switch weapon", which steps to the *next* weapon, and from the launcher the next one is the repair tool.
- A bot that has a gadget slot out with nothing to do with it gets its primary back within a second. With an enemy in sight it happens at once.
- A bot about to fire with a gadget slot in hand switches to its gun instead of firing.

**Bots learn from your driving (and your corrections)**
- 1.5 never recorded a human driving. It read the player's "entry" field as a seat number, but it is a pointer, so you never looked like a driver. Your Panama Canal log shows "drive map opened along 0 cells".
- 1.6 checks that you are in the driver's seat of a ground vehicle and records the vehicle's track, three cells wide.
- Where humans drove is no longer just *allowed* for bot drivers, it is **preferred**: it costs 0.3, against 0.5 for paved road and 1.0 for open ground. A tank route you corrected on Panama Canal is the route bots take next time.
- It is saved in that map's .learn file and shows in the learning map.
- Boats, helicopters, passenger seats and gunner seats teach nothing.

**Launcher: Players... and LAN games...**
- **Players...** lists the accounts on this PC's BF-Portable backend and registers new ones. You give a soldier name, an e-mail (the BC2 login; it does not have to be real) and a password.
  - It writes the same row and password hash as BF-Portable's website Register page (`bf.a_emu_playerinfo`), using the emulator's own database login from `BFBC2-EMU\config.ini`, so no MySQL root password is needed. MySQL has to be running; if it isn't, the launcher starts it.
  - **Remove selected...** deletes an account, after asking first. Bot accounts (9001-9048) are not listed and can't be removed here.
- **LAN games...** scans your network (the /24 around each of this PC's addresses, about 10 s). It looks for PCs running BF-Portable's BC2 emulator (TCP 18390) and BC2 servers (RCON 47400-47403, which answers `serverInfo` without a login), and also lists the servers this PC's backend knows. Each entry shows name, mode, map and players.
  - **Join** (or double-click) sets `host=` in the game's `bfbc2.ini` to that PC (`127.0.0.1` for this PC; backed up once as `bfbc2.ini.phoenix.bak`) and starts the game. Then join the server from the in-game server browser.
  - You can also type the other PC's address.
  - Your account has to exist on the PC you join, so register it there with its launcher's **Players...**.
  - The other PC needs its emulator and server running, `emulator_ip` in its `BFBC2-EMU\config.ini` set to its LAN address, and its firewall open for TCP 18390/18395 and UDP 19567 (BF-Portable's `Info\Ports for BF-Portable.txt` lists them all).

## What changed in 1.5.1 - Rush, and a map of what bots learned

**Rush and Squad Rush (bots arm and defuse now)**
- Why 1.5.0 bots ignored the M-COMs: Phoenix only looked for M-COMs when no flag object at all was in memory. Cold War Rush has inactive flag objects, so it never looked.
- And even standing on an M-COM holding Interact would not have armed it. The game processes a player's Interact in ServerPlayer::update, which it skips for AI players. 1.5.1 does what that code does for a human: when a bot has held Interact on the M-COM for the hold time, Phoenix calls the M-COM's interaction with the bot's soldier.
- M-COMs are read properly now: each has an arm interaction (type 2) and a defuse interaction (type 3), and the defuse one switches on when the M-COM is armed. Only the stage that is on is used, and the next stage is found when it starts.
- Attackers walk onto the M-COM (upstairs too - routes use the floors and bots knife doors on their way), hold Interact, arm it, then stay and defend it.
- When an M-COM is armed, up to 6 of the nearest defenders are sent from anywhere on the map to defuse it.
- When you (or any human) step up to an M-COM, arm or defuse it, the log says so, and an M-COM Phoenix did not know about starts a new search.

**What bots learned - the learning map**
- New: `LearnViewer.html`, opened from the launcher's **Bot learning...** button (or double-click it). Click **Open navcache folder** and pick this folder's `navcache`.
- For every map it draws the terrain from the bots' navigation grid. Over it: where bots die and kill, where they got stuck and what got them through (jump, knife, crouch, detour, back off), the spots cut from the map, sniper and window spots with their kills and deaths, and the routes you walked and drove.
- Hover anything for its numbers; click a row in the side lists to fly to it. Scroll to zoom, drag to pan.

## What changed in 1.5.0

From your 22:54 games on Hill 137, Phu Bai Valley and Operation Hastings, plus everything on your list.

**"<bot> switched teams" (mostly the RU side)**
- The cause: BC2 deletes an AI player when its soldier dies, so every bot life was a brand-new player. New players reuse the player numbers of the ones that left. When RU Jack got a number US Bob had just had, every client saw that number change teams and printed "switched teams" - all game long.
- 1.5 keeps a dead bot's player, the way the game keeps a human's. The bot redeploys as the same player, so there is nothing to announce and its kills and deaths add up on the scoreboard. (Phoenix flips one jump in the server's onKilled code and puts it back when bots stop.)
- `KeepBotPlayers=1` (in `[Experimental]`, also a launcher checkbox). If kept players ever refuse to redeploy, the log says so and Phoenix goes back to the old way by itself.

**Reversing when getting into a vehicle**
- The log showed it plainly: a T-54 waiting for passengers backed up 37 m, and one doing its turret test backed up 20 m. BC2's Brake input is the reverse pedal once a vehicle is slow, and bots held Brake to stop.
- Bots never press Brake now. A moving vehicle is slowed with the throttle against its motion; a slow one just idles.
- The "drives the other way round" check no longer fires on a vehicle still rolling back after a reverse (the Gaz-69 and M151 flipped twice in two seconds).

**Tanks going forward-back-forward-back**
- Stuck vehicles used to back up 0.6 s and drive at the same wall again every 2.5 s. Now a stuck vehicle looks for the freest way out. A tank pivots onto it; a wheeled vehicle backs off for a second with its nose swinging that way. Then it drives out for 2.5 s before taking its route again.
- Braking in front of an obstacle is done with the throttle, not Brake, so there is no back-and-forth.
- Routes: half the drives in your log had no route at all. A route request restarted every time the vehicle moved 4 m, so a long route was never finished. Requests now keep their starting point. If no route is found, the log says why and it is tried again in 4 s.

**Tanks not shooting while driving, gunners missing**
- The main gun fired only inside ~1.5 m of the aim point; it now fires within ~3 m and a degree (shells burst). Machine guns fire in bursts once close.
- The elevation test now tries up *and* down. The T-54, Gaz-69 and Huey logged "no elevation found" because their guns rest at one end of their travel.
- Each vehicle keeps its own turret calibration. Live, the T-54's turret was in a different place on two tanks, and the other one kept re-testing.

**Engineers and the repair tool, rockets, grenade launchers**
- On the Vietnam maps the engineer kit lists only the AT mine for the launcher slot, and Phoenix picked it - so every Vietnam engineer had mines and no RPG-7 / M72 LAW. Mines are never picked now, so the kit keeps its own launcher.
- Rockets at soldiers need a launcher, and each life has 5 rockets (one is always kept for armour).
- Assault soldiers fire their 40 mm (M79 / XM320 / GP-30) at enemy vehicles within 80 m. The buckshot and smoke versions are rarely picked.
- Engineers repair vehicles of their side that stand damaged close by: they walk up, take the repair tool out, aim at the vehicle and hold. Vehicle health is read like a soldier's; the log shows it next to each vehicle type.

**Stationary weapons**
- A bot near an empty mounted gun or launcher takes it when no enemy is within 30 m of it and there is something to shoot (enemies 40-220 m out, or it is defending).
- It leaves after 15 s with nothing to shoot, after 90 s, if an enemy gets within 10 m, or if it is needed at a flag. `StationaryWeapons=1`.

**Vietnam vehicles**
- The PBR boats were never used. Bots now drive boats when there is water towards their flag (`Boats=1`). Your navigation grids have no water on these maps, so the driver steers by looking: the longest run of water that still points at the flag. It beaches the boat near the flag and everyone gets out.
- The one-seat stationary guns are used (above).
- Some spawners on these maps never put out a vehicle in Conquest (Hill 137's "manual" ones, and the unnamed ones with "0 out"), so there is nothing there to use.

**Rush and Squad Rush**
- The M-COMs are found as the server's interaction entities. The log lists every one, with its team, hold time and position (`objectives:` lines).
- Attackers are sent to the M-COMs, walk onto them and hold Interact for the hold time to arm them. Defenders guard all M-COMs. When an attacker has been at one, the nearest defenders go and hold Interact on it to defuse.
- When an M-COM is destroyed the next stage is found by itself. `RushObjectives=1`.

**Squad Deathmatch**
- Four squads: spawn points for teams 3 and 4 are recognised, every squad gets up to 4 bots (fewer when humans are in it), and everyone not in your squad is an enemy. Teams 3 and 4 use the kits of 1 and 2 if they have none of their own.

**Learning from you**
- Bots learn the routes human players take (`LearnFromHumans=1`). Every cell a human walks through becomes a preferred route for bots on foot. Every cell a human drives through becomes drivable for bot drivers at the cheapest cost, even ground the drive map had ruled out. Where a human walks on something the grid has no floor for (a climb, a gap), that spot is probed again so bots can use it too.
- Kept in `navcache\<map>.learn` (`walk` / `drive` lines) with the rest, and faded a little each time the map loads.

**Scoreboard**
- The ghost-field comparison is now logged when a human is first seen in game, not only at the start. One game with you in it gives me the two lines to compare for the Tab list.

**Launcher**
- New checkboxes: Stationary guns, Boats, Learn from humans, Rush M-COMs, Keep bot players.

## What changed in 1.4.0 - map list maker, Hardcore, Vietnam

- **PhoenixLauncher: "Maps / Hardcore / Vietnam..."** (under the Start buttons) opens the map list maker.
  - Pick the game mode (Conquest, Rush, Squad Rush, Squad Deathmatch), then click the maps you want. They play in list order.
  - The list is ticked with what your current `maplist.txt` already has.
  - **Rounds per map** (1-9).
  - **Vietnam**: shows the five Vietnam maps (Vantage Point, Hill 137, Cao Son Temple, Phu Bai Valley, Operation Hastings; Conquest only) and sets the server's `GameModID = VIETNAM`. Unticking it sets `GameModID = BC2` again.
  - **Hardcore**: sets `vars.hardCore true` / `false`.
- **Save map list** writes into the server's instance folder (the `-serverInstancePath` in your server .bat, normally `Instance\`):
  - `maplist.txt`
  - `AdminScripts\Startup.txt` (the `vars.hardCore` line)
  - `ServerOptions.ini` (the `GameModID` line)
  The first save keeps the originals as `*.phoenix.bak` next to them. A read-only flag is cleared.
- Restart the server after saving.
- Bots play Conquest fully (flags, vehicles, helicopters). In Rush and the squad modes they fight and hunt enemies but do not arm or defuse M-COMs yet.
- `GameModID = VIETNAM` is the value the BC2 server uses for the expansion. If the server log says the Vietnam levels are not available after a restart, tell me what it prints.

## What changed in 1.3.2

- **No more "<bot> switched teams".** Every bot life is a new player, and setting its team the normal way announced a
  team switch each respawn. The team is now written before the player is registered (`QuietTeamJoin=1`). If the server
  then refuses to deploy bots, Phoenix goes back to the old way by itself and says so in the log.
- **Squads.** `RealSquads=1` is now the default: bots go into real squads of four.
- **Scoreboard hunt.** Names over heads come from the online identity, which now works; the Tab list uses something
  else. The log now writes every player field the server sends to clients, for you and for a bot
  (`players: ghost fields human: ...` / `players: ghost fields Bob: ...`) so the difference can be found.

## What changed in 1.3.1 - backend

- **Launcher + BF-Portable.** On first start, or with **Find BF-Portable**, the launcher fills in the backend from your
  BF-Portable folder: XAMPP's `mysql_start.bat`, `Redirector\Redirector.cmd` and `BFBC2-EMU\mase_bc2.exe` (in that order,
  6 / 2 / 5 s apart), and the server's `BFBC2.bat`. **Start All** then starts MySQL, the redirector, the emulator, the
  server, the bots and the game. Programs already running are skipped.
- **Bot accounts for the scoreboard (experiment).** Your own player carries the persona of your backend account (its account
  id) at +0x18; the bots only had a made-up identity at +0xB0. `backend\Add-Bot-Accounts.bat` adds one account per bot
  name to the backend (`bf.a_emu_playerinfo`, ids 9001-9048 - nothing else is touched, and the SQL file says how to remove
  them). With `ScoreboardNames=2` (default) each bot gets its account's persona in both places, the way a login does.
  Run the .bat once with MySQL up, then start a game and check Tab.

## What changed in 1.3.0

**Rockets hit.** 1.2 aimed rockets at soldiers 0.002 rad higher per metre on top of a chest aim - about 2.5 m over the
head at 50 m. Now:
- Rockets aimed at soldiers go at their feet (for the splash), with only the small arc a ~140 m/s rocket needs.
- The 40 mm grenade gets its real lob.
- Rockets at vehicles aim at the middle of the hull.

**Knife.**
- An enemy within 3 m gets the knife (one hit).
- An enemy within 7 m who is facing away, or while the bot is reloading, gets rushed and knifed.

**Supplies.**
- Medics drop medkits for a hurt teammate nearby (you first) and for themselves.
- Assault soldiers drop ammo boxes near teammates, more often next to you and after a fight.
- The log shows `supplies: ...`.

**Driving without the reversing.**
- Every BC2 ground vehicle tested so far drives the same way, so bots now drive off at once instead of running the
  rolling and reversing driving test.
- The first metres check the controls. If the vehicle disagrees, the sign is flipped and the log says
  `... the other way round - fixed`.
- Backing up when blocked is now 0.6 s.
- Tanks and IFVs turn on the spot when they have to face a new direction.

**Helicopters.**
- They take off at once with the known BC2 controls. The pad test runs only if a helicopter does not respond to them.
- Rockets and guns now aim over a distant target for the drop; 1.2 aimed straight at it, so shots fell short and low.
- Tank and gunner turrets try Roll and Pitch first. Live 1.2 showed that is how the Abrams, T-90 and AH-64 gunner
  turrets work, so turrets are found faster.

**Water (Nelson Bay).** 1.2 took swimming bots for "stuck in the air" and redeployed about 60 of them. A swimming bot
now:
- plans a new route;
- marks that water as expensive, so later routes go round it or over the bridges.

## What changed in 1.2.0 - fixes from your Atacama games, deadlier bots, a launcher

**Bugs fixed**
- **The hovering RU chopper / the bot that got out mid-air.** 1.1 forgot what a vehicle was once it had moved more
  than 12 m from its spawner, so the Mi-28 became an "unknown" vehicle and its pilot drove it like a car. Throttle held
  it in the air, steering only turned it, and the car "stuck" rules finally made the pilot jump out. Vehicles now keep
  their identity for the whole round, and anything that has flown stays a helicopter.
- **Nobody gets out of a vehicle in the air.** A pilot lands first; a passenger waits for the ground.
- **A bot that the game would not let out** sits still for a while instead of retrying every 3 s.
- **A driving test that failed once** (a tank boxed in at spawn) no longer bans that vehicle type for the whole round.
  Bots try again, and give up only after three failures.
- **A landed helicopter waiting for a passenger** that never gets out (a human, say) takes off again after 15 s.
- **Line of sight from vehicles** is now checked from just outside the hull. From inside, the check hit the vehicle
  itself, which is probably why gunners did not shoot back while you were hitting them.

**Vehicles: both teams use them**
- Crews that deploy at their base go straight into the tank or helicopter instead of walking down to it.
- Up to five drivers per team, plus every helicopter.
- Armour is always taken when a bot passes it.
- Bots board from further away.
- New vehicles (respawns, or spawners that open when a flag falls) are found within 10 s.

**Turrets**
- The test now also tries the seat's own aim direction (the mouse view). On many Frostbite vehicles the turret follows
  where the gunner looks. If yours do, the log shows `turret turns with the aim (view)`.
- Gunners can run the test on the move.
- Other seats keep still while one seat tests.
- A third push confirms the result.
- Turret guns lead moving targets.

**Driving**
- Three feelers from the front bumper steer around walls, rocks and vehicles before the vehicle hits them, and brake
  when something is close.
- The "stuck" logic only counts time spent pushing without moving. When blocked in front, the vehicle backs up a short
  way. When not blocked (wheels hung up), it rocks free. After two tries the spot is cut from the route. 1.1 reversed
  every 5 s whenever it had covered less than 3 m.

**Helicopters fight each other**
- An enemy helicopter in the air within 500 m takes priority. The pilot stands off at 150-320 m at the enemy's height
  (30-70 m), points the nose at it, leads it and fires rockets when lined up.
- Helicopter gunners shoot at enemy helicopters first.

**Deadlier soldiers**
- Tighter aim spread, quicker reactions, faster aim settling.
- Wider awareness: they hear fire and footsteps within 30 m.
- Longer engage ranges.
- They lead moving targets and hold over for bullet drop at range.
- Rockets are only fired when properly lined up.

**Bot damage to players: BotDamage=1.2.** When you lose health while a bot is shooting at you, the loss is raised by
20%. A hit that would kill you anyway is left to the game, so kills are still credited normally. Set 1.0 for normal
damage.

**Other changes**
- **15 v 15 by default** (`BotsPerTeam=15`).
- **Doors:** a bot whose route goes through a closed door (or a thin wall) right in front of it knifes it open.

**Still open: names on the scoreboard.** The server registers the bots with their names, but the BC2 client leaves AI
players off its scoreboard. That needs a change to the game client, which this mod doesn't touch.

## What changed in 1.1.0 - vehicles that fight

Your 1.0 game on Atacama showed three problems: RU barely used its vehicles, the Mi-28 was treated as a car,
and nothing in a vehicle fired. All three are addressed here.

**Every vehicle is identified.** Most BC2 vehicles have no readable name of their own (the RU T-90s, Cobra and Mi-28
showed as "(no name)"), so bots guessed. Each vehicle now takes its name and its team from the spawner that made it,
so the Mi-28 is flown as a helicopter and the T-90s are driven. The Su-39 jets in the spawner list never appear in
Conquest and are ignored. If an unnamed vehicle still turns out to fly during the driving test, it is handed to the
helicopter pilot code instead of being written off.

**Crews.** A bot whose flag is far away may deploy at the team spawn next to an idle tank, jeep or helicopter of its
own team and take it (up to three drivers per team, plus every helicopter). Bots no longer take the other team's
vehicles from its base.

**Guns.** The server's turrets are aimed with rate inputs and nobody has mapped where a BC2 vehicle keeps its turret, so
the first bot in each seat of each vehicle type finds it. It looks through the vehicle's memory for transform matrices,
moves one input at a time (CameraYaw / Yaw / Roll, then CameraPitch / Pitch), keeps the matrix that turns with it and
back again, and ignores anything that moves by itself (rotors, wheels). This takes a few seconds; a driver holds still
for it. After that:
- **Tanks and IFVs** aim the main gun at the nearest enemy soldier or enemy-crewed vehicle in sight (up to 220 m),
  slow down while fighting and fire when the gun is on target.
- **Gunner seats** (the jeep and Bradley guns, the Apache / Havoc / Hind / Black Hawk gunners) aim and fire the same way.
  A bot takes the helicopter gunner seat whenever a teammate is about to fly, and stays in it.
- **Helicopter pilots** make attack runs. Over the flag they dive nose-first at a target and fire the rockets when the
  nose is on it, break away inside 70 m, come round and go again. On the way to a flag they fire at targets in front
  of the nose.
- If no turret can be found for a seat, a tank driver turns the hull onto the target for a few seconds and fires.

The log shows each step: `turret turns with input 10 (+1)`, `gun elevates with input 9`, `turret ready`. If the same
turret path doesn't work on another vehicle of the type, the test runs again on that one.

**Rocket launchers.** Engineers now go after vehicles. When an enemy-crewed tank, jeep or boat is within 150 m, or a
helicopter within 130 m, and no enemy soldier is closer than 25 m, the engineer:
- stops;
- aims ahead of a moving target, and a little high for the rocket's drop;
- fires;
- fires again every 6-8 s while the vehicle is in sight.
The log shows each shot: `combat: <bot> fires a rocket at an enemy helicopter 104 m away`. The other classes put
rifle fire on low helicopters (within 110 m) when no soldier is in front of them.

## What changed in 1.0.0 - vehicles and helicopters

**Helicopters (new, `Helicopters=1`).** Bots fly the Apache, Havoc, Hind and Black Hawk. Nobody knows in advance how
the BC2 server's helicopter inputs behave, so the first bot pilot of each helicopter type runs a short control test
at the pad: it lifts off with full collective (Throttle) and then, hovering about 14 m up, gives a short push on
Pitch, Roll and Yaw and measures which way the helicopter tilts or turns (if the rudder isn't on Yaw it tries the A-D
input). The log shows every step (`vehicles: helicopter test - ...`). After that the pilot:
- climbs to about 35 m above the ground and cruises to its flag, climbing over hills ahead of it;
- with passengers aboard, lands on open, flat ground 40-70 m short of the flag (no roof or trees over it, nothing
  within 9 m), drops them off and takes off again;
- circles the flag at about 45 m, turning the nose onto enemies and firing when they're in front of it;
- moves on when the director gives it the next flag.
If a test input does nothing, the pilot lands, gets out and bots leave that type alone. A pilot that loses control
(more than ~70 degrees of bank or pitch) counts a crash against the type; after three, bots stop using it.
Passengers stay in while the helicopter is in the air and get out once it is on the ground near their flag.

**Getting back into vehicles.** A bot that got out of a vehicle walks back to it (up to 120 m) for the next flag
when the flag is far away - drivers always reclaim their own vehicle. Up to three drivers per team; a
driver keeps the vehicle claimed for 35 s while it walks over, so teammates don't take it.

**Better driving.**
- The route look-ahead grows with speed (8-22 m).
- Drivers brake before hairpins and sharp corners and come off the throttle when the nose is far off the route.
- A vehicle stuck twice at the same spot marks that spot as undrivable for its width and plans a new route
  around it.
- Tank and IFV crews aim the turret at the nearest visible enemy and fire bursts. Gunners in passenger seats do
  the same.
- Fixed: for one second, 14 or 30 s after boarding, every driver's controls froze (a leftover boarding timer).

**Map vehicle scan.** At each level load the log now lists every vehicle spawner on the map: what it spawns, which
team, where, whether it is enabled and its respawn delay (`vehicles: N vehicle spawner(s) on this map`). The table of
US/RU vehicles and helicopters per map is in `docs\ENGINE-NOTES.md` and below.

| Map (Conquest) | US | RU | Neutral / both |
|---|---|---|---|
| Panama Canal | M1A2, M3A3 Bradley | T-90, BMD-3 | quads, UAV |
| Laguna Alta | M3A3 Bradley | BMD-3 | quads, UAV |
| Atacama Desert | M1A2, HMMWV, **AH-64 Apache** | T-90, Cobra, **Mi-28 Havoc** | quads, UAV |
| Arica Harbor | M1A2 (*see note*) | T-90 (*see note*) | quads, UAV |
| White Pass | M3A3 Bradley | BMD-3 | quads, UAV |
| Nelson Bay | - | - | quads, UAV |
| Laguna Presa | - | BMD-3 | quads, jetskis, UAV |
| Port Valdez | **AH-64 Apache** | **Mi-28 Havoc** | CAV, quads, UAV |
| Oasis | M1A2, HMMWV | T-90, Cobra | quads, jetskis, UAV |
| Harvest Day | M1A2 | T-90 | CAV, quads, UAV |
| Heavy Metal | M1A2, **AH-64 Apache**, **UH-60 Black Hawk** | T-90, **Mi-28 Havoc**, **Mi-24 Hind** | CAV, quads, UAV |
| Vietnam maps | M48 Patton, UH-1 Huey (varies by map) | T-54, UH-1 Huey (varies by map) | patrol boats, jeeps |

Note on Arica Harbor: one source lists tanks on Conquest, another lists only quads. Your server only showed quads,
and the new spawner list in the log will settle it. Jetskis and the UAV are never used by bots.

## What changed in 0.9.0 - bots that learn

Each map now has a learned-data file, `navcache\<map>.learn`, kept next to the map's navigation grid. It's plain
text: copy the `.learn` (and the `.nav`) to another server's `navcache` folder to share it. Bots read it when the
map loads and write it every minute (and when bots are stopped). Older knowledge fades a little at each load, so
the bots keep adapting. `Learning=0` in phoenix.ini turns it off.

What they learn:
- **Stuck spots and the fix.** Where a bot got stuck, heading which way, and which action got it through: jump,
  knife, crouch, side-step or backing off. The next bot that walks into that spot does the winning action at once,
  before getting stuck. A spot that no bot ever gets through is cut out of the map grid for good, so routes avoid it.
- **Where bots die.** Deaths are counted in 10 m cells and routes cost more through deadly ground - up to six times
  the distance - so bots find other ways in. Flanking routes go round the side where fewer bots died.
- **Good positions.** Sniper and window spots score kills and deaths; spots that get kills without getting their
  sniper killed are chosen more often.

The log shows what is loaded (`learn: ... stuck spot(s), ... death cell(s) ...`) and every fix that worked
(`learn: at (x, y, z) 'jump' got a bot through`).

Also: the scoreboard identity from 0.8.1 is kept (it is harmless), but bots still don't appear on the client's
scoreboard - the game client hides them itself. Weapons and gadgets from 0.8.1 confirmed working in the log.

## What changed in 0.8.1

- **Weapons, for real.** The soldier's weapon setup matches chosen weapons against the weapon's *data* object, one
  level below the weapon asset 0.8.0 added - nothing matched, so the kit default (USAS-12) stayed. Bots now carry
  the random weapon picked for them (rifles, LMGs, SMGs, sniper rifles; shotguns rare).
- **Gadgets on the right keys.** DynamicGadget1 is each kit's fixed gadget: ammo box, medkit, the engineer's repair
  drill, the recon's C4. Rockets, the 40 mm launcher and the defibrillator are the kit's slot-2 gadget, on the
  GrenadeLauncher key. Engineers no longer "shoot" the drill, recon no longer drop C4 at their feet, and bots
  never pick AT mines or the tracer dart for those slots. The log lists every kit's gadget slots by name.
- **Vehicles on Arica Harbor.** The memory scan kept the first 64 matches of the vehicle type and on this map those
  were stale copies - the real vehicles were never seen. It now keeps up to 2048 and logs how many it found. A
  vehicle that does not roll during the steering test (against a wall) is backed up and tested again instead of
  being written off.
- **Scoreboard (experimental).** A human's scoreboard entry comes from the online identity (id + persona name) that
  their connection gives the server. Bots had none. Each bot now gets one with its name (`ScoreboardNames=1`).
  The log shows the human's identity next to the bots' so the format can be compared.

## What changed in 0.8.0

**Conquest**
- **Bots stay on a flag until it is captured.** 0.7 sent a bot elsewhere 25 s after it reached a flag unless the
  game's "being captured by" field was set - and BC2 leaves that field empty while a *neutral* flag is taken. So
  bots walked off half-captured flags. Now a bot stays while the capture bar is moving, enemies contest the flag,
  or for up to 60 s; it only leaves a flag where nothing happens.
- **They stand close to the flag.** The real capture area is level geometry, not data. Bots stand within ~6 m of
  the pole, and if a flag does not start capturing with bots on it, they move in closer (logged).
- **No more mass retreat.** A flag under attack pulls back 2-4 of the nearest bots within 90 m (0.7: up to 6 from
  160 m). A few bots hold the flags already taken (more as the team holds more), the rest push on.
- **Flanks.** About 4 in 10 attackers take a route off to one side of the direct line.
- **Snipers and window shooters.** For every flag the bots work out positions that see it: upper floors, rooftops
  and raised ground 35-125 m away for recon, upper-floor/window spots 8-40 m away for bots guarding it. Recon
  bots take one most lives, watch the flag and shoot from there for a minute or two.

**Navigation**
- **Routes no longer decay.** Every stuck spot used to cut links out of the map grid for good; now they come back
  after 90 s, and links are never cut where a teammate was in the way or on stairs (that trapped bots on one floor).
- **Blown-open walls and new rubble.** The grid is re-checked with rays around stuck bots and, every 8 s, around a
  flag - a wall blown open becomes a way through, a wreck or rubble pile becomes an obstacle.
- **Stairs.** After a map loads, every staircase link is re-checked (wall faces dropped, missed flights added,
  rail tops removed), so bots reach upper floors.
- **Vehicles drive on roads.** Drivers plan on the drivable part of the grid (open ground, roads preferred, away
  from walls) and park where the drivable route ends, then walk.

**Other**
- **Real loadouts.** Most kit weapons have no resource id, so bots could not select them and all got the kit's
  last default - the USAS-12. Phoenix now gives each bot a random weapon per slot directly (shotguns rare).
- The log names the map (`level: Levels/MP_006CQ - Arica Harbor`).
- Vehicle exits that the game refuses no longer loop.
- Scoreboard check: the server does register bots in its networked player table with their names. The log shows
  `players: Bob registered ... in the ghosted player table: yes`. If they still don't appear on your scoreboard,
  the client is filtering AI players.

## What changed in 0.7.2

- **Bots stopped walking properly after a few minutes (the main 0.7.1 bug).** Phoenix had a safety check
  from 0.6.3: if a bot moved faster than a soldier can run, it assumed the server was already moving the
  bots and switched its own movement step off. A bot riding in a vehicle tripped it, and from then on no
  bot walked properly. That is why they captured the first flag and then hung around, why the Russians never
  got anywhere, why so many bots were stuck, and why some were floating. The check is gone.
- **Walking in the sky.** The "push a pinned bot free" hop only happens from the ground now, and a bot with
  nothing under it for 4 seconds is redeployed.
- **On to the next flag.** No guards by default (`GuardEvery=0`): once a flag is captured everyone moves on
  to the next one. A flag that is being attacked is still defended. Getting stuck no longer makes a bot drop
  its flag; it re-plans around the spot, and only switches flags after failing three times.
- **Vehicles keep going.** Drivers park inside the flag zone (crews capture from inside the vehicle), wait for
  the flag to fall and drive on to the next flag. If nothing happens in 20 s they get out and capture on foot.
  Drivers wait for teammates who are walking over to get in, and bots hop back into the vehicle they came in
  (up to 70 m away) when the next flag is far.
- **Aim.** 0.7.1 had bots shoot while running to the flag, and BC2 spreads shots a lot while moving. Bots
  that see an enemy now plant their feet and aim down sights (close or on-route enemies up to 10 s, others
  5 s, recon at any range), then push on to the flag.
- **Unnamed vehicles are used too** (quads, jeeps and such have no name in the level data). The driving test
  catches anything that flies, and passengers never get out in mid-air.

## What changed in 0.7.1

- **Flags first (AltBotMod's director, ported).** Every second each team hands out jobs: *attack* a flag
  the team does not own, *defend* an owned flag that is being taken, *guard* a front-line flag (a small
  share, rotated every 90 s), or *patrol* when the team owns everything. Attacks go to the flags nearest
  the team's side first, one group per 4 bots (`GroupSize`), spread over different flags before doubling
  up, and roll forward to the next flags as flags fall. A flag the team just lost is retaken first.
- **No more idling.** A captured flag releases its attackers at once. An attack stays committed while the
  bot keeps getting closer (45 s) and while it is capturing; a bot that sat on a flag 25 s without
  capturing, or could not get through, is sent to another flag. Bots that are waiting to respawn already
  have their next flag, and deploy at the team spawn nearest it.
- **Fighting on the way.** Bots stop to fight enemies that are close (< 18 m) or on their route to the flag
  (AltBotMod's threat-in-path rule); others are shot while the bot keeps moving.
- **Following removed.** Fireteams no longer chase their leader and no longer follow the human.
- **Ledges, walls and the wooden car barriers.** Bots probe straight ahead at six heights. Something low
  with free space above (ledge, low wall, beam) is jumped while pushing forward for a second; a bar at
  head height is crouched under. If the jump fails the old escalation follows (knife it, back off, re-plan).
- **Pinned bots.** Some bots in 0.7.0 stood still for minutes with every input ignored (wedged in rubble or
  geometry). A bot that wants to walk but has not moved 0.6 m in 6 s is now pushed free with a hop away
  from the obstacle; after `FrozenRespawn` seconds (30) it is redeployed. The log shows its physics state.
- **Vehicles (experimental).** Bots whose flag is far ride along as passengers when a teammate (bot or
  human) drives a ground vehicle nearby, and get out near their flag. With `Vehicles=2` a bot can also
  drive: it takes an empty ground vehicle near its spawn, waits a few seconds for passengers, runs a short
  driving test (which input steers, which way is forward) and drives the route to its flag. The log lists
  every vehicle found and the driving test results. Helicopters, boats and emplacements are not used.

New phoenix.ini settings: `GroupSize`, `GuardEvery`, `Vehicles`, `FrozenRespawn`. `FollowHuman` is ignored.

## What changed in 0.7.0

- **All weapons.** A soldier only receives kit weapons whose unlock bit is set on its player. Human players
  get their unlocks when they connect; bots had none, so they always spawned with the default kit. Bots now
  get every unlock, and each life picks a random weapon per slot from the level's own kits - so on Vietnam
  maps they use the Vietnam kits automatically.
- **Grenades** are held for a moment and lobbed (8-35 m), every 15-30 s in a fight.
- **Equipment**: assault grenade launcher (20-80 m), engineer rockets (15-90 m), assault ammo boxes near
  teammates, medic medkits when they or a teammate are hurt, recon motion mines on flags.
- **Revive**: medics run to downed human teammates within 35 m and use the defibrillator. (Bots cannot be
  revived: the server deletes an AI player the moment its soldier dies.)
- **Fireteams**: bots on a team are grouped in fours, take their leader's flag and catch up when they fall
  more than ~25 m behind. Every minute or two a fireteam may follow a human on its team for a while.
- **Getting stuck**: progress is now measured towards the next waypoint, so strafing back and forth no
  longer hides being stuck. First a bot knifes what is in front of it (fences break), then backs off and
  jumps, then marks the spot blocked and re-plans, then side-steps, and finally picks another flag.
- The log lists what each kit contains per slot, and the first loadouts bots picked.

## What changed in 0.6.4

- **The real reason bots stood still.** Because bots are AI players, the server turns their soldier's
  physics character into an *AI character* (`CharacterEntity::setAI`). An AI character ignores throttle and
  strafe completely: it derives them from a velocity that BC2's single-player AI system would set. That
  system is not running on the multiplayer server, so the velocity stayed zero, and so did the bots.
  Crouch, jump, aim and shooting do not go through that path, which is why those worked.
- Phoenix now switches each bot's character to player-input mode (the same mode a human player's soldier
  uses) and runs its movement step every frame. If bots that try to walk still do not move within ~10 s,
  Phoenix automatically switches to driving the AI character's velocity directly instead. The log says
  which one worked: `move: bots are walking (...)`.

## What changed in 0.6.3

- **Movement, second half.** 0.6.2 set the bots' movement input but then skipped the character physics
  step because a physics flag said "the world steps this character". On this server it does not; the
  server's own per-input path always runs the step. Phoenix now always runs it. If the server ever also
  steps them (bots running at double speed), Phoenix notices and stops its own step.
- **No more "AI already spawned from the spawnPoint" dialog.** That assert is a single-player
  load/save check. Phoenix sets the assert's own "Ignore Always" switch at start, so neither you nor
  the bots trigger the dialog. (While that dialog is open the server is frozen.)
- Flags whose data radius is 1 m (seen on this map's B and C) get a 10 m capture zone.
- If a bot still does not move, the status line logs its character-physics state.

## What changed in 0.6.2

- **Bots really walk now.** The BC2 server only moves a soldier when a network input packet from a
  game client arrives for it: the connection code runs the soldier's movement step (movement input
  and, with `Physics.SingleStepCharacter`, the character physics step). AI players have no client, so
  the server read the bots' throttle for aiming and weapons but never moved them. Phoenix now runs that
  same step for every bot each server frame. `MovementStep=0` in phoenix.ini turns it off.

## What changed in 0.6.1

- **Input frames are stamped.** BC2 only applies an AI input frame if it carries the current simulation frame number
  (the native AI stamps it at state `+0xB8`). 0.6 left it at 0, so the soldier accepted aim, fire, crouch
  and jump but ignored throttle and strafe. Every input is now stamped with the server frame.
- **Real conquest flags are used.** The level's flags have radius 0 in their data (the size lives in the
  trigger), and 0.6 rejected them. They now default to a 15 m capture zone.
- **Rays see walls and buildings.** Rays now test both collision filters and keep the nearest hit, so
  paths and line of sight no longer go through houses. The navigation cache is rebuilt once.
- **No more "AI already spawned from the spawnPoint" assert.** A spawn point remembers the last AI soldier
  it produced; Phoenix releases that claim before reusing it and spreads bots over spawn points.
- **Names**: Bob, Jack, Melanie, Joe, Ana, Mike, Sarah, â€¦
- Status lines now show a few bots' position, distance walked, goal flag and movement input.

## What the bots do

- **10 v 10** (configurable), using the four kits: assault, engineer, medic and recon. Each life
  picks a class and a random weapon from that kit's own unlock list, read from the level's team data.
- **Respawn**: BC2 deletes an AI player when its soldier dies, so each life is a fresh native player. Bots
  come back after `RespawnDelay` seconds, at a spawn point near the flag they want.
- **Conquest**: bots find the level's capture points in server memory (position, radius, owner, who is
  capturing). A team director gives every bot a flag job (attack nearest-first in groups, defend, a few
  guards, retake lost flags) and bots stay inside the zone until it is captured, then move on.
- **Pathfinding with rays**: bots call the server's own physics ray-cast. While moving they probe a fan of
  directions at knee and chest height, hop low obstacles and avoid walls and drops. In the background they
  survey the whole map with rays into a navigation grid (the AltBotMod / Project Caspian grid) and then plan
  routes with A*. The first visit of a map takes a few minutes; the grid is saved in `navcache\`.
- **Combat**: line of sight by ray, reaction time, aim settling, bursts per class, aiming down sights,
  strafing, reloads, grenades and the knife at close range. They will not fire through teammates.

Not in this version: boats and the UAV, Rush / Squad Deathmatch objectives (bots hunt enemies there), engineer repairs,
scoreboard entries for bots (the BC2 server does not send AI players to the scoreboard; their kills still count).

## Logs

Each start writes `reports\<date-time>\runtime.log`. A status line every 15 s shows bots per team,
flag owners and navigation progress.

## Files

- `bin\PhoenixBC2.dll` â€” the bot runtime (loaded into the server)
- `bin\PhoenixAttach.exe` â€” loads/stops it
- `phoenix.ini` â€” settings
- `navcache\` â€” saved navigation grids (created on first use)
- `source\` â€” full source and the offline test harness
