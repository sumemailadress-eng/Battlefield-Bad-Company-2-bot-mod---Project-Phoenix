# Phoenix BC2 routing data v1

This pack covers 12 Conquest and 5 Rush map/mode pairs. Valparaiso Rush has two layouts with independent cache keys. The 18 histories include 27,736 numeric aggregate records. The compiler derives 3,690 cells. See [coverage.json](pack/coverage.json) for counts per layout and the 44 missing combinations. Rush observations do not imply full Rush gameplay support.

## Use the pack

Phoenix 3.1.8 Training includes this data. For a separate install, stop the game server, extract the ZIP, open PowerShell in the extracted folder and supply your actual existing cache path.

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

Each file is keyed to one Phoenix layout. The source is the newest available shared history per key, plus archived Heavy Metal and Oasis histories. The compiler retains numeric records for stuck incidents and recovery outcomes, traffic, water, combat and vantage points. It strips free text and regenerates headers from the level catalog. No player names, chat logs, credentials or game assets are included.

Each PHX1 row contains integer X, Y and Z bin indices followed by infantry, wheeled and tracked movement penalties. The bins are 8 m wide, 4 m high and 8 m deep. Floor division also applies at negative coordinates. Smoothed counts of failures, recoveries and vehicle jams determine extra traversal costs. Foot and driving traffic reduce penalties. The vehicle weights are tuning choices because historical jams lack individual vehicle identities. Combat and water observations remain available to the existing learning system. The output is a routing heuristic. It cannot guarantee a clear route or predict every moving obstruction.

If the profile is missing, malformed or belongs to a different key, the runtime uses ordinary routing. Profiles never grant access to blocked terrain.
