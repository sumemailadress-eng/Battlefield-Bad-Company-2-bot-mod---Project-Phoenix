# Project Phoenix â€¢ BC2 training v3

Background campaign checkpoint with 75 of 122 full rounds recorded in the uploaded sessions. 61 of 61 map and mode combinations have supplied fresh data. The pack includes 69 layout profiles, 51,784 learning records and 11,755 predictive cells. It also includes 62 infantry route files, 47 vehicle route files and 20 road memory files. See [round progress](pack/campaign.json), [layout coverage](pack/coverage.json) and [prior samples](pack/live-sessions.json).

Live and incomplete entries contain partial observations. Full requires a terminal team score or native rotation after scoring. No time limit counts as a win. Scores are last observations, rounded up for fractional tickets. Events marked kills exclude self and generic deaths. Team assignment follows roster and slot observations. Mounted weapon counts use compound weapon tags and can include emplacements. gun pairs list sampled firing seconds and observed target deaths for main guns, calibrated MG, fallback MG, stationary and helicopter weapons. Target deaths are proximity estimates, not kill credits. Vehicle revision 1 adds ground driver samples, an early detour and tank target retention. All data is aggregated. No connection or player identities are included.

When verifiedMcom is true, Arm and Defuse count game state confirmations after a bot interaction. Earlier sessions count accepted requests only. Starts include interrupted attempts. Revision 2 widens the connected driving network and changes destinations after repeated blockages. Combat trials compare matched infantry kills with firing windows by role and range. They do not measure bullet accuracy. See [combat data](pack/combat.json) for minimum samples and adjustments. Phoenix 3.2.0 reads combat-prior.txt from its navcache folder.

Use the installer below with -UpdateProfiles to back up and replace older predictive profiles. Existing local .learn files stay in place. The game runtime and local campaign controller are separate.

## Use the pack

Stop the game server, extract the ZIP, open PowerShell in the training folder and supply your actual existing cache path.

~~~powershell
.\Install-Training.ps1 -Cache 'D:\BF-Portable\Battlefield_bc2_Server\PhoenixNavcache'
~~~

This fills missing files only. Existing .learn files stay intact. Add -UpdateProfiles to back up and replace changed .predict files and combat-prior.txt without replacing routes or road memory. Restart the server to load new profiles. Check the Phoenix log for the map key and cell count after navigation becomes ready. Earlier builds that support .learn can use the histories. Use Phoenix 3.2.0 for predictive routing and combat adjustments.

## Rebuild after playing

Use Python 3.10+ with the standard library. Run from this directory. Use a new output folder. The first example rebuilds the predictive profiles from its sanitized histories. The second uses current local observations with the bundled histories as fallback for missing maps.

~~~powershell
py -3 train.py --cache pack\navcache --workers 4 --output rebuild
py -3 train.py --cache 'D:\BF-Portable\Battlefield_bc2_Server\PhoenixNavcache' --fallback pack\navcache --workers 4 --output next
.\Install-Training.ps1 -Cache 'D:\BF-Portable\Battlefield_bc2_Server\PhoenixNavcache' -Pack .\next -UpdateProfiles
~~~

The trainer processes independent histories concurrently offline. Play additional layouts with Phoenix learning enabled to gather new evidence. New runs stay local until separately published. No match hosting, account access or telemetry upload is involved.

## Interpretation

Each file is keyed to one Phoenix layout. The source is the earlier histories with fresh observations where available. The compiler retains numeric records for stuck incidents and recovery outcomes, traffic, water, combat and vantage points. It strips free text and regenerates headers from the level catalog. No player names, chat logs, credentials or game assets are included.

Each PHX1 row contains integer X, Y and Z bin indices followed by infantry, wheeled and tracked movement penalties. The bins are 8 m wide, 4 m high and 8 m deep. Floor division also applies at negative coordinates. Smoothed counts of failures, recoveries and vehicle jams determine extra traversal costs. Foot and driving traffic reduce penalties. The vehicle weights are tuning choices because historical jams lack individual vehicle identities. Combat and water observations remain available to the existing learning system. The output is a routing heuristic. It cannot guarantee a clear route or predict every moving obstruction.

If the profile is missing, malformed or belongs to a different key, the runtime uses ordinary routing. Profiles never grant access to blocked terrain.
