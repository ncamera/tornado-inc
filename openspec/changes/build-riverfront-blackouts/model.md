# The Divide · Model results

Run `./Tools/Test-DivideModel.ps1` in PowerShell 7 with Visual Studio 2022 Build Tools. This compiles the district sources and tests as a standalone C++20 process outside the worktree. The first phase also compiled inside the Win64 Shipping target with UE 5.9.0. These results cover the numerical model only. Player input, camera, sound, traffic rendering, performance and scene switching need separate checks in the package.

## Identical starting conditions

The route driver starts at (−120, 0), follows cardinal and diagonal steering intervals at 120 Hz and uses the same acceleration, speed, exposure and tick order as the district model. It does not reposition the player or grant damage. Victory time is the instant the first objective becomes true. Score is measured after the specified route, which can continue past victory.

| Route | Victory time | Points | Result |
| --- | ---: | ---: | --- |
| Direct yard rush | 39.392 s | 8,000 | First wing fell at tick 3,095. Shutters latched at 3,120. The second wing broke at 4,727. |
| East feeder first | 38.767 s | 21,500 | Deployment stalled at tick 2,741 of 3,120. Both wings fell before reserve restoration. |
| West feeder first | 57.225 s | 11,000 | Both banks stayed dark but shutters had already latched. |
| West first, wait six seconds | 63.225 s | 11,000 | The reserve restored the west bank. The eastern outage still permitted a win. |
| Waterfront | 14.375 s | 21,000 | Timed slow passes collapsed four pairs. The last pair still paid after victory. |
| Complete circuit | 14.375 s | 35,000 | Continuing after the waterfront win interrupted the transfer and brought down both reinforced wings by tick 8,199. |
| Fast pass | No victory | 0 | Roofs lifted, frames stayed up. Slowing down on return won without lifting those roofs again. |

The first prototype deliberately leaves room to turn and learn. The waterfront win arrives very early on a rehearsed input path, and direct and east-first wins differ by only 0.625 seconds. The east attack's chain is its largest advantage. The transfer itself pays no extra points. Check how often a player understands the tradeoff before tuning the defenses.

Both feeder orders passed a test one tick before, exactly on and one tick after the 19-second deadline. Additional checks cover the chain boundary, exposure recovery, stalled and latched shutters, pause, retry, loss at expiry and different frame intervals for the same control segments.

## Traffic recovery

An early version started the cars from rest and delayed departures. A later version met the departure schedule but produced overlaps at the turn. Cars now enter from upstream at 3 m/s, keep their leaders through the turn and brake before entering the intersection. An arriving car that cannot stop at a new red uses only its braking distance in the junction buffer.

Across 13 scenarios plus ten outage timings, tests retained 72 residents with no observed center-spacing violations. With both exits open, the last rider arrived at tick 10,481 (87.34 s). With the junction unpowered the last arrived at tick 15,880 (132.33 s). Power restoration shortened that to tick 10,954 (91.28 s). A late closure stranded three and sheltered 69. Closing both branches early queued all 72. In the forced 12 m / 2 m pair, the front car passed the obstacle and the second braked to rest 15 m from the fork. The same last-passage test passed under the car and exactly at the safe-stopping threshold. Mesh clearance still needs visual inspection.
