# Phoenix BC2 routing data v2

All 61 catalog map and mode combinations now have a routing profile. Two Valparaiso Rush layouts bring the total to 62. The combined pack contains 29,353 aggregate rows and 4,475 routing cells. See [coverage](pack/coverage.json) and [new sessions](pack/live-sessions.json).

The 44 new histories are short bot-only samples from parallel dedicated servers. The collector required the expected level, mode, independent learning file, obstacle observations and multiple navigation-ready samples with bots alive on both of the first two teams. Server seconds include startup and grid construction. Kill-feed counts reflect logged events. The squadFallback field identifies Squad Deathmatch runs where the training build used the existing hunt behavior for bots with no assignment despite squad spawn markers. The first Laguna Presa Squad Deathmatch attempt recorded combat but no obstacle data and was excluded. A sample does not establish whole-map coverage, completed rounds, full mode support or expert play. Regular play can expand these histories. Existing .learn files take precedence.

## Use the pack

Phoenix 3.1.8 Training originally included v1. To add v2, stop the game server, extract the ZIP, open PowerShell in the extracted folder and supply your actual existing cache path.

~~~powershell
.\Install-Training.ps1 -Cache 'D:\BF-Portable\Battlefield_bc2_Server\PhoenixNavcache'
~~~

This fills missing files only. Existing .learn files stay intact. Add -UpdateProfiles to back up and replace changed .predict files. Restart the server to load new profiles. Check the Phoenix log for the map key and cell count after navigation becomes ready. Earlier builds that support .learn can use the histories. Predictive routing needs the 3.1.8 Training runtime. This download contains data and training tools only.

## Rebuild after playing

Use Python 3.10+ with the standard library. Run from this directory. Use a new output folder. The first example reproduces the pack from its sanitized histories. The second uses current local observations with the bundled histories as fallback for missing maps.

~~~powershell
py -3 train.py --cache pack\navcache --workers 4 --output rebuild
py -3 train.py --cache 'D:\BF-Portable\Battlefield_bc2_Server\PhoenixNavcache' --fallback pack\navcache --workers 4 --output next
.\Install-Training.ps1 -Cache 'D:\BF-Portable\Battlefield_bc2_Server\PhoenixNavcache' -Pack .\next -UpdateProfiles
~~~

The trainer processes independent histories concurrently offline. Play additional layouts with Phoenix learning enabled to gather new evidence. New runs stay local until separately published. No match hosting, account access or telemetry upload is involved.

## Interpretation

Each file is keyed to one Phoenix layout. The source is 18 v1 histories plus 44 live bot sessions. The compiler retains numeric records for stuck incidents and recovery outcomes, traffic, water, combat and vantage points. It strips free text and regenerates headers from the level catalog. No player names, chat logs, credentials or game assets are included.

Each PHX1 row contains integer X, Y and Z bin indices followed by infantry, wheeled and tracked movement penalties. The bins are 8 m wide, 4 m high and 8 m deep. Floor division also applies at negative coordinates. Smoothed counts of failures, recoveries and vehicle jams determine extra traversal costs. Foot and driving traffic reduce penalties. The vehicle weights are tuning choices because historical jams lack individual vehicle identities. Combat and water observations remain available to the existing learning system. The output is a routing heuristic. It cannot guarantee a clear route or predict every moving obstruction.

If the profile is missing, malformed or belongs to a different key, the runtime uses ordinary routing. Profiles never grant access to blocked terrain.
