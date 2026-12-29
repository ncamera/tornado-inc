# P03.4 · The evacuation route

## Reproduction

Build revision `a3bdddd296cc9e28b59867e72c26acd4e2b1f31a` in Win64 Shipping with the toolchain in the [play guide](../../../../README.md). Run the packaged regression, its 1080p audio variant and the physical replay using separate disposable profiles. The checked-in scripts use no player profile, editor session or network service for gameplay.

1. Start in focused mode and leave the tornado at the west end. Normal service waits twelve seconds. Residents walk to the front door, ride and leave from that door. On the direct arrival they walk around the parked vehicle to reach the entrance. Early warning brings the first pickup forward.
2. Start again and cross the first stop in focused mode. Watch the group turn and run toward the green entrance. The other group stays on the sidewalk. The HUD counts people on foot until boarding or reaching cover. There is no score for individual residents.
3. Stay in the road center past the junction, then hold the focused tornado against a storefront on the right. Clear the road once its frame falls. A collapse before the last turnoff diverts the bus via the south side. A collapse ahead after the turnoff stops it, with its passengers still aboard. A collapse across the street leaves the direct lane open.

## Test observations

The packaged trip simulation tracked twelve individual transitions through boarding, exit and refuge on each of the direct, opposite-frontage and bypass runs. The late closure kept all twelve aboard before the barrier. The west sweep ended with six destroyed shops and twelve people sheltered at each of 30, 60 and 120 simulated updates per second. The pause and zoom checks compared live state against a frozen copy and a separately stepped camera-free reference respectively.

The driver samples a lane segment and a docked door point. A 24 m/s gust suspends service until 1.2 seconds clear. One regression places the focused vortex at (7000, 2011) cm when the bus docks. Its centerline sees approximately 16.8 m/s and the door sees 37.3 m/s. All twelve stay aboard during the gust and the first half-second of calm. All reach the refuge after release. Waiting or boarding groups start seeking cover at 16 m/s or a fallen nearby frontage. These are gameplay settings.

## Presentation and performance

The 1280 × 720 suite passed 79 checks. The 1920 × 1080 audio suite passed 82, including 97,024 pre-device stereo frames over 4.002 seconds. Each captured 41 images. Inspected the new close boarding view, normal rooftop pickup, run to local cover and two views of the detour. The close inspection camera is for QA only. A bus sign and curb partially obscure the vehicle at that angle. The first test looking over the workshop also exposed narrow cutaways through its roof. The field of view near the workshop and overhead contrast need another pass. In the physical replay at 2.35 seconds, the first five people were already safe while the last member of that group reached cover. The steel released over visible trusses. A dust cloud and several similarly curved panels still compete with the important action.

The 1080p functional replay released 24 steel sheets and seven trusses. It sampled no invalid poses, checked pause and resume, registered 161 steel and 16 wood contacts and ended at 3,200 points. The separate six-trial replay used the same method as [P03.3](../2026-12-28-simulate-workshop-debris/evidence.md) on Windows 10 Pro 19045, Ryzen 9 7900X and GeForce RTX 4070 with driver 32.0.15.8108. Native 1080p, shadow, effects and post-processing quality 3, temporal AA, VSync off. No sound or frame capture during timing.

| Mode | Trial | Frames | Median ms | P95 ms | Worst ms | Peak MiB |
|---|---:|---:|---:|---:|---:|---:|
| Analytical | 1 | 1,848 | 4.01 | 5.17 | 15.68 | 1,088.10 |
| Analytical | 2 | 1,799 | 4.12 | 5.34 | 13.42 | 1,121.95 |
| Analytical | 3 | 1,778 | 4.15 | 5.51 | 6.68 | 1,135.71 |
| Physical | 1 | 1,852 | 4.00 | 5.28 | 6.62 | 1,130.83 |
| Physical | 2 | 1,825 | 4.11 | 5.23 | 6.35 | 1,121.59 |
| Physical | 3 | 1,770 | 4.24 | 5.45 | 13.39 | 1,157.99 |

The 5,447 physical tick intervals had a pooled median of 4.11 ms and P95 of 5.34 ms, compared with 4.27 and 5.69 ms for P03.3. No measured interval exceeded 16.67 ms in either mode. The increase in sampled peak physical memory from 1,094.80 to 1,157.99 MiB needs tracking. These data include CPU and rendering pipeline delays in one short scene. They cannot isolate resident cost or predict full city performance.

## Offline delivery

Two simultaneous disposable copies retained opposite mute choices. An initial run reused profiles with additional comfort options already enabled, which reversed the scripted toggles and failed three assertions per copy. Retesting with matching defaults except for mute passed. A rejected package left the test shortcut unchanged. The permanent installation passed 79 checks, the settings relaunch and a further functional physics replay. The launcher and game showed no endpoints in 50, 10 and 56 TCP/UDP samples respectively. No new matching Windows firewall events were found. These samples can miss short-lived endpoints. The previous checkpoints remained intact and the latest shortcut was verified after promotion.

## Limits

Both routes are authored. Vehicles do not collide with airborne pieces or simulate tire physics. People have individual simulation state and procedural movement but lack crowd avoidance, facial animation and independent navigation. The windows use opaque geometry and silhouettes show the number aboard. This checkpoint does not demonstrate an entire living city or final visual quality.
