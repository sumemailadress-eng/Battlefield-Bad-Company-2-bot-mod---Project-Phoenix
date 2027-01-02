# Project Phoenix 3.2.5 vehicle tests

All ground vehicles identified by Phoenix as armour use the same passing policy and seat-one MG engagement policy. Map and game mode determine route availability and boundaries. Neither policy depends on a named map or faction.

## Tank traffic

Drivers check both shoulders for ground support, hull clearance, current stage limits and other vehicles. A single friendly vehicle claims a pass around the blocker. At narrow exits the gate queue has priority. Where there is no safe passing lane, the driver can ask an AI leader to advance or replan. A close follower can back up when rear clearance and playable limits permit. A moving obstruction may cancel the pass.

The monitor counts pass starts, completed merges, clearance attempts and timeouts separately. A pass can be interrupted by a change of objective, vehicle loss or new traffic. A traffic observation alone does not indicate a stationary tank.

## MG gunners

Seat one prefers infantry to light vehicles, especially nearby threats and enemies attacking the hull. A closer target gets a faster first burst, followed by shorter pauses. Aim alignment, visibility, live target checks and friendly fire prediction remain active. The Abrams and T-90 use different mount heights based on their installed vehicle definitions. Other armour uses the existing default height.

## Verification

Run these from the build directory with Python and GCC on PATH.

- py harness/crew325.py
- gcc -I. harness/elevation324.c -o elevation324.exe -lm
- gcc -I. harness/vehicle323.c -o vehicle323.exe -lm

Run each compiled test program. The crew test compiles the production passing planner with controlled road inputs. It covers left and right passes, a tighter shoulder, insufficient road width, unsupported ground, active boundaries, competing pass claims, all three legs of a pass and a blocked merge.

The background observer takes a report folder and the server process ID as arguments to tools/tank-rotation.py. Its rotation.txt file updates every two seconds across rounds. Only native weapon entries count as kills. Infantry trigger samples are rate limited and cannot be used as bullet counts or hit rates.
