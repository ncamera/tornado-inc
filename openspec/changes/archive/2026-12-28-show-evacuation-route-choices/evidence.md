# P03.8 · The last turnoff

UE 5.9.0 Win64 Shipping, revision 18b8259. Compare with [P03.7 Main Street](../2026-12-28-break-storefronts-into-bays/evidence.md). The [play guide](../../../../README.md) has controls and capture instructions.

## Try the fork

Stay focused. Follow the center line past the main junction and knock down the second shop on the right before the bus leaves. Circle back to collapse the red workshop, then clear the bus lane. The coach waits out the gust while six people head to the cellar. Follow the other six to safety. Try the opposite shop beyond the junction on a second attempt.

A cross marks closed frontage. Dashes follow the driver's current plan to the final stop. Solid amber marks the committed route. The readout switches from distance to the fork to distance left. A late blockage shortens the line and stops the coach. In pursuit, look for the green and white roof mark and corner lamps. Reduced motion keeps indicators steady through a turn and removes wheel spray.

## What the tests caught

- A single status used to hide a wind interruption while people ran to cover. Both reactions now appear together. The guide initially disappeared after twelve cellar arrivals even though the empty coach remained active. Independent review caught that case. The final build keeps following the empty coach through a diversion to the last stop.
- The first recorded pair passed the projected-center checks, yet the upper shop hid the boarding door around 31 seconds and the last awning hid pedestrians after arrival. The second camera path uses ordinary steering, orbit and zoom to reposition. Added tests for sight lines to boarding riders, the door, the last shop and the correct curb side during unloading. These tests cover selected obstacles. They cannot establish visibility by themselves.
- The full films use focused wind from the normal start, mirrored lateral input at the first attack and a common return to the workshop. Steering changes later to follow the driver's chosen route. No actor relocation, clock jump or change of simulation speed is used in either journey. The separate diagnostic stills include controlled views and accelerated setup.

## Journey evidence

Run Tools/Record-StormFootage.ps1 against the Shipping package, once each with `-Route Direct` and `-Route Detour`. Repeat both with `-Preview` for muted, enlarged, high-contrast, reduced-motion play without capture. Both recordings use the same 60 Hz world cadence and collect every second tick. Each 84-second recording verified 5,040 steps and 2,520 decoded 1280×720 frames at 30 fps, with frame order, timestamp and freeze checks. All videos are silent. The ordinary capture selects standard movement with captions. The launcher suppresses audio output during recording.

| Event in elapsed game seconds | Direct | South bypass |
| --- | ---: | ---: |
| First shop frame falls | 9.150 | 9.150 |
| Moving coach brakes for gust | 15.367 | 15.367 |
| First group starts running | 16.017 | 16.017 |
| Workshop frame falls | 18.350 | 18.350 |
| Sixth cellar arrival | 18.633 | 18.633 |
| Wind hold clears | 21.750 | 21.750 |
| First to last boarding | 30.450–32.933 | 30.450–32.933 |
| Driver commits | 35.317 | 35.650 |
| First to last exit | 59.033–61.450 | 74.350–76.767 |
| Last arrival inside | 69.617 | 80.200 |

The bypass delayed the last pedestrian arrival by 10.583 seconds. The bus arrives from the other direction, so passengers have a shorter walk after its later arrival. Each attempt finished with twelve sheltered and no one aboard or outside. Two structural credits earned 3,000 points and nine props added 900. No rider event scored. Within each route, standard and comfort replays matched at all 92 logged state samples after excluding presentation fields, and all 36 individual state transitions matched.

The film follows the same workshop attack and stop sequence, then follows different streets. Inspection at 16–19 s shows wind hold alongside residents seeking cover. At 29–33 s the earlier wall no longer hides the boarding group. At 34–40 s a dashed route becomes solid at commitment. The direct unloading sequence is visible from above the end awning. At 76 s on the bypass the group walks toward the shelter, visible beside a foreground pole. Riders remain small in the wide view. Body poses and crowd behavior are still simplified. The red workshop now sits near the bus as in the [close target](../../../../concepts/the-crossing.png), while the funnel, street reflections and distant scenery still need art work.

## Regression and timing

The packaged suite passed 113 checks at 1280×720, 2560×1080 and 3840×2160 and 116 with audio at 1920×1080. Each produced 59 images. Coverage includes visibility of route states, a late obstruction, both stop groups reaching cellars, pause and retry, moving wheel spray and a steady turn signal with reduced motion. The earlier 360-frame 1080p workshop film still passed.

Tools/Test-StormPhysics.ps1, Windows 10 Pro 19045, Ryzen 9 7900X, RTX 4070 driver 32.0.15.8108. Native 1080p offscreen at 100%, shadows/effects/post 3, AA 2, VSync off. The six uncaptured trials replay the paired collapse and rapid zoom. They do not profile the entire evacuation.

| Trial | Samples | Median ms | P95 ms | Worst ms | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| Analytical, pooled | 5,369 | 4.15 | 5.36 | 16.59 | 1,187.88 |
| Physical 1 | 1,838 | 4.04 | 5.36 | 13.89 | 1,155.27 |
| Physical 2 | 1,839 | 4.09 | 5.14 | 18.53 | 1,170.67 |
| Physical 3 | 1,805 | 4.17 | 5.32 | 8.61 | 1,217.96 |
| P03.8 physical | 5,482 | 4.10 | 5.27 | 18.53 | 1,217.96 |
| P03.7 physical | 5,376 | 4.18 | 5.48 | 18.18 | 1,169.80 |

Three physical trials each released 24 sheets and seven trusses with 31 active bodies at peak, zero invalid poses and 3,200 points. P95 improved by about 3.8% on this PC. The worst interval exceeded 16.67 ms and peak memory increased by 48.16 MiB. Thread and GPU attribution remain unverified.

## Delivery

The P03.8-18b8259 folder includes Crossing.mp4, Direct.mp4, Detour.mp4 and Evacuation.mp4, plus seven inspection stills. The side-by-side comparison uses synchronized game clocks, with 2,520 decoded frames over 84 seconds. Compared the copied launcher, Shipping executable, films and stills against their source hashes. Concurrent copies preserved independent mute settings. The invalid shortcut promotion test retained the previous target.

The final folder passed 113 checks, a relaunch and the separate physics checks, with 59 standard and four physics images. Verified Play Latest points at that folder. Previous packages were retained. The final runs sampled the launcher and game 61, 10 and 55 times respectively without observing a TCP or UDP endpoint. The enabled Windows firewall log had no matching game or Unreal tool events during the monitored period. Sampling can miss short-lived endpoints. No firewall rule changes or elevation were needed.
