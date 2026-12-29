# P03.6 · The first loose clip

Windows x64 Shipping, UE 5.9.0, revision 1e7f309. This increment keeps the [P03.5](../2026-12-28-improve-storm-readability/evidence.md) route and changes what happens before the roof tears. See [controls and play routes](../../../../README.md).

## Choose a side

Enter The Crossing. In focused wind, approach the second shop on the right. Slow down with Shift. Watch the three attachment gauges. When the west clips rattle, retreat and watch that gauge fall. Try again at the east corner. Hold until the first sheet releases. Withdrawing now lets the roof peel away but leaves the frame standing. Return for the frame reward. On a reinforced visit, compare how long the straps resist.

In fresh packaged runs, the two concentrated attacks were at x = −4430 and −3130 cm with y = 790 cm. At 0.60 s, load reached 0.729 and the bolt head was 16.36 cm above its resting position. This includes sheet flex and exaggerated hardware movement for readability. Pausing froze the pose. At 1.60 s exactly one sheet had detached, the second strip from the west in one run and the second from the east in the other. These times differ from the initial loss of attachment below. Curling precedes rigid body release. All 24 sheets eventually released and the first collapse earned a single 1,000-point structural award. Retry cleared the load and the pieces.

Leaving after a 0.52 s brush and waiting six seconds let the clips settle with no tear, further warnings or structural credit. An overlapping wide attack still showed the active clip warning when another storefront was nearer. This case and an assertion about the first actual release were added after independent review. Re-review passed.

| Simulation updates/s | Bare tear / frame (s) | Strapped tear / frame (s) |
| --- | --- | --- |
| 30 | 0.833 / 2.000 | 2.167 / 3.333 |
| 60 | 0.833 / 2.000 | 2.150 / 3.317 |
| 120 | 0.825 / 1.983 | 2.142 / 3.300 |

Both ends matched at each rate. The roof now responds locally while the frame still uses shared resistance. This is a gameplay model. Clips travel with the metal and have no separate collision bodies.

## Picture and sound

- The silent Crossing.mp4 uses 720 simulation steps at 60 Hz sampled every other step. Verified 360 distinct 1920×1080 frames at 30 fps over 12 seconds, then decoded locally at playback speed. Inspected half-second samples at both scales. Roof strain precedes exposed wood, tumbling sheets, the two-shop chain and the pullback. Six people reach cover and the score reaches 3,300 by the return. The largest adjacent luma change occurred at frame 168 during zoom. This capture does not measure live frame rate.
- Compared with P03.5, a player can now identify the loaded end before peeling. The hardware itself is small at pursuit distance and the gauges are important from above. The six included Inspection stills show west and east loading, first release and peel from diagnostic viewpoints. The ordinary neighboring shop still throws oversize slabs. Its blank walls and the lack of a complete bus journey in the recording remain gaps against the Crossing target.
- Muted captions identified the source direction and displayed ROOF CLIPS FLEXING. The synthesized warning switched pan with source position. Raising load from 0.50 to 0.95 increased measured channel energy by a factor of 4.86. Zero gain silenced it. Live audio produced 96,512 frames in about four seconds and passed pause and retry. Listening quality still needs a human assessment.

## Uncaptured replay

Run Tools/Test-StormPhysics.ps1 against the same Shipping package. Windows 10 Pro 19045, Ryzen 9 7900X, RTX 4070 driver 32.0.15.8108. Offscreen 1920×1080, 100% render scale, shadow/effects/post groups 3, AA 2, VSync off. Three paired runs through the two-shop collapse and zoom, without image capture.

| Mode | Frames | Median ms | P95 ms | Worst ms | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| Analytic, pooled | 5,521 | 4.04 | 5.28 | 13.95 | 1,155.29 |
| Physics 1 | 1,879 | 3.95 | 5.15 | 17.41 | 1,115.25 |
| Physics 2 | 1,869 | 3.98 | 5.22 | 16.50 | 1,135.16 |
| Physics 3 | 1,857 | 4.06 | 5.21 | 15.17 | 1,160.70 |
| Physics, pooled | 5,605 | 4.00 | 5.19 | 17.41 | 1,160.70 |
| P03.5 physics | | 4.13 | 5.32 | 14.88 | 1,150.87 |

P95 remained below the provisional 16.67 ms budget. The worst frame exceeded it. All six runs scored 3,200 before the longer film route picks up another prop. Each physical trial released 24 steel sheets and seven timber trusses, peaked at 31 awake bodies and recorded floor, wall, timber and steel contacts with zero invalid bodies. Contact counts varied. A single machine and preset cannot establish minimum requirements.

## Delivery checks

Tools/Test-WindTest.ps1 passed 95 checks at both 1280×720 and 2560×1080 and 98 with audio at 1920×1080. Each run produced 48 inspection images. Two simultaneous test copies preserved opposite mute settings. A deliberately rejected package left the test shortcut unchanged.

P03.6-1e7f309 was copied into a new checkpoint directory. Verified hashes for both executables, the recording and all six detail images. From that directory, 95 checks, settings relaunch and a separate functional physics pass with four captures succeeded before the shortcut moved. Timing trials used the staged executable. The final launches showed no game endpoints in 53, 9 and 52 TCP/UDP samples respectively. The enabled Windows firewall log had no new matching game or build events during these checks. Sampling may miss short-lived endpoints. No firewall rules were changed.

Existing checkpoints and player profiles remain separate. No migration or interrupted campaign save recovery was tested. P03 is still open.
