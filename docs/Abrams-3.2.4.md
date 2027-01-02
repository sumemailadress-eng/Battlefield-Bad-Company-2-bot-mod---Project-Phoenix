# Abrams elevation in Phoenix 3.2.4

## Baseline

The native killfeed on server 1 recorded the following Arica Harbor Rush rounds with 3.2.3. Counts are weapon kills. A single shot can kill multiple players.

| Round start | M1A2 cannon | T90 cannon | T90 remote gun | M1A2 driver aim reports without elevation |
| --- | ---: | ---: | ---: | ---: |
| 19:38:58 | 18 | 17 | 0 | 50 of 270 |
| 20:25:06 | 3 | 31 | 3 | 214 of 240 |

## Changes

Only the Abrams driver gets the expanded pose search. A smaller batch per game tick spreads the work. Calibration samples a quiet interval and two opposing pitch commands. It checks all three local axes, skips unstable poses and retries in the opposite direction for guns resting on a mechanical stop. An inverted axis is normalized for the Abrams pitch control. If calibration still fails the driver keeps the restricted level-fire fallback and can retry when stationary.

In the separate Arica run starting at 20:55:20, the first three successful readings were at offsets 0xb00, 0xa30 and 0xb00 in second-level pose data. All were beyond the old 0x200 window. Offsets depend on the vehicle and are measured at runtime. The native feed recorded a pair of M1A2 cannon kills at 20:57:16.

## Monitoring

Run tools/tank-rotation.py with the report directory and the server process ID. It follows runtime.log across levels until the server exits. The file rotation.txt contains the weapon kill counts for every round and estimated crossings of the Arica gate. Aim reports are periodic samples while tracking. Trigger log counts cannot measure hit percentage. The game did not expose reliable live health values for these vehicles.

## Regression check

Build harness/elevation324.c with gcc from the project root using the command at the top of that file. It checks both response signs on all three axes, missing poses, yaw drift and stationary parts. The other vehicle checks are in harness/vehicle323.c.
