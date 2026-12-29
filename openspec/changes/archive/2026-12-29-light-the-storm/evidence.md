# P03.9 · After the rain

UE 5.9.0 Win64 Shipping, revision c85d1a8. Compare with [P03.8 The last turnoff](../2026-12-28-show-evacuation-route-choices/evidence.md). See the [play guide](../../../../README.md) for controls and reproduction commands.

## Play the shoulder

Stay focused, follow Main Street past the shops and turn into the open space before the grain elevator. Compare the low streaks of water on the pavement to the dust that rises at the field edge. Widen the storm and zoom out as you steer back across the street. With reduced motion the loose wisps recede and the camera holds a steadier distance.

## Corrections from the first pass

- The old film showed brown dust on the road and bright disconnected bands across the funnel. Replaced the widget material on the circulating column with a dedicated density atlas multiplied by linear vertex colors. Shading uses direction, estimated optical depth and a view-dependent rim. The sky bank remains a separate layer. Road spray and dust blend over a patch of ground at each individual parcel.
- The first pass made the distant road pale while the bottom of the frame remained dark. The second pass spreads a softer amber reflection across the thin film on damp aggregate and reduces the distant contribution. The reflected opening follows a world direction. It approximates light from the shelf cloud, so intervening walls and traffic do not occlude that contribution.
- Changing spray exposed a second problem. The bare ground near the silos looked polished. A dedicated material now breaks up the soil with clods, stones and damp compressed tracks. Field furrows lose contrast with distance.
- The first rim still left gaps in the lower stem. Added 44 samples at each visible tangent, with the stronger response on the sunward side. The contact darkens inward and the foot flares. The effect is an optical approximation using sorted quads. It does not simulate pressure, cloud condensation or light transport through a physical volume.
- Review found that the initial shoulder image was requested at the curb but rendered one simulation step later. The revised test keeps the measured position for the capture, holds through two pause frames and checks the model and clock before resuming. The mesh hash includes parcel vertices, UVs, lighting and chips. It does not imply pixel-identical temporal antialiasing.

## Inspect the light

Use the standard 1080p Crossing replay from Tools/Record-StormFootage.ps1. Compared frames 40, 72, 110, 225 and 331 with the same P03.8 replay. The final recording verified 360 decoded frames, 720 simulation ticks and the same 25 logged states, including the 1.09915 maximum consecutive camera range ratio, 24 loose panels, seven trusses, six sheltered residents, two credited shop collapses and 3,300 points. Gameplay stayed live through the high view and return.

Frame 110 samples below use median and 95th percentile brightness in 8-bit image space with weights 0.2126, 0.7152 and 0.0722 for red, green and blue. Warmth is the median of red minus blue. These compare registered views without claiming calibrated light intensity. The asphalt patch spans 49 pixels per side. Funnel patches span 29.

| Frame 110 patch center | P03.8 median / P95 | First pass | P03.9 | Warmth before → after |
| --- | ---: | ---: | ---: | ---: |
| Asphalt (360, 910) | 36 / 40 | 37 / 42 | 62 / 81 | −19 → +16 |
| Asphalt (430, 845) | 44 / 51 | 46 / 61 | 85 / 118 | −18 → +34 |
| Interior (607, 356) | 35 / 40 | 43 / 49 | 28 / 32 | 0 → +6 |
| Sunward flow (689, 354) | 65 / 81 | 36 / 44 | 79 / 130 | +1 → +37 |

The [close concept](../../../../concepts/the-crossing.png) has a warm strip along the road, a dark stem and a bright twisting edge. These traits are now visible together as the steel tears. In the two 45° diagnostic turns the highlights shift, and the center line is visible beyond the spray. At aerial height the bus guide remains visible and the field loses the flat sheen of the first pass. The shot still has a brighter sky, more regular roof shapes and smaller airborne debris than the target. Plain silos, coarse soil detail at low altitude and simplified pedestrians remain visible. The sparse HUD in the target leaves more room for the sky.

## Performance

Windows 10 Pro 19045, Ryzen 9 7900X, RTX 4070, D3D12, driver 32.0.15.8108. Ran Tools/Test-StormPhysics.ps1 with the default output and again with `-BenchmarkResolution 3840x2160`. Each call ran a functional test with four 1080p stills and a separate process with three pairs of uncaptured rapid zoom and collapse trials. Native render scale 100%, shadows/effects/post 3, AA 2, VSync off, offscreen. No simultaneous compile or footage collection during the final timed trials.

| Run | Frames | Median ms | P95 ms | Worst ms | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| P03.8 physics 1080p | 5,482 | 4.10 | 5.27 | 18.53 | 1,217.96 |
| P03.9 analytical 1080p | 5,473 | 4.05 | 5.15 | 17.27 | 1,179.51 |
| Physics 1080p 1 | 1,827 | 3.99 | 5.42 | 18.90 | 1,148.42 |
| Physics 1080p 2 | 1,832 | 4.03 | 5.23 | 14.83 | 1,165.59 |
| Physics 1080p 3 | 1,822 | 4.07 | 5.31 | 10.52 | 1,216.40 |
| Physics 1080p pooled | 5,481 | 4.04 | 5.31 | 18.90 | 1,216.40 |
| Analytical 4K | 1,925 | 11.71 | 13.49 | 18.09 | 1,137.55 |
| Physics 4K 1 | 644 | 11.64 | 13.53 | 15.80 | 1,116.62 |
| Physics 4K 2 | 648 | 11.59 | 13.22 | 14.74 | 1,120.51 |
| Physics 4K 3 | 637 | 11.79 | 13.66 | 18.40 | 1,140.88 |
| Physics 4K pooled | 1,929 | 11.68 | 13.50 | 18.40 | 1,140.88 |

All six physical trials released 24 panels and seven trusses, peaked at 31 awake, reported no invalid poses and finished at 3,200 points. Contact counts varied. The 1080p P95 grew by 0.04 ms from P03.8. Both resolutions stayed below 16.67 ms at P95, both exceeded it at worst and neither exceeded 33.33 ms. These results cover a particular scene on this PC.

| Physical trial group | Valid per stream | Game thread median / P95 | Render thread median / P95 | GPU median / P95 |
| --- | ---: | ---: | ---: | ---: |
| 1080p | 5,481 | 1.17 / 2.23 ms | 1.89 / 3.48 ms | 3.44 / 4.05 ms |
| 4K | 1,929 | 1.33 / 2.42 ms | 2.02 / 3.68 ms | 10.96 / 12.13 ms |

All three streams had as many valid observations as elapsed intervals for each trial and no reported GPU history overruns. The GPU median rose by a factor of 3.19 with four times the pixels. The device is the largest measured contributor at 4K. These are concurrent distributions. Thread snapshots can repeat, and delayed GPU samples may cross a trial boundary. There is no source-frame pairing or per-pass attribution. Tools report missing readings and discontinuities separately. Peak memory is sampled process memory, excluding a separate video memory measurement.

## Packaged checks

The candidate passed 121 checks at 1280×720, 2560×1080 and 3840×2160. The 1920×1080 audio run passed 124, including pause, retry and the live stereo stream. Each produced 66 images. Inspected the street and both 45° turns, shoulder, field, wide stance and overhead return. Also checked the ultrawide pursuit, 1080p roof opening and 4K steel release. The folded sheets remain clearly separated from the darker column.

Both 84-second previews at 60 simulation steps per second used muted audio, reduced motion, high contrast and enlarged HUD. Each journey matched its P03.8 standard recording at 92 sampled states and all 36 resident transitions, excluding presentation fields. The final resident arrived at 69.617 seconds on the direct trip and 80.200 seconds on the bypass. Each finished with 12 sheltered and 3,900 points. The previews validate state and timing without recording new 84-second films.

Decoded the new 12-second film at normal pacing with FFmpeg, comparing neighboring frames at 544 pixels wide. The mean absolute luma change ranged from 0.50 to 35.74 across 359 pairs, peaking during the fast pullback at frame 168. Sampled views at half-second intervals and inspected the split screen at the workshop tear. These checks do not establish player comfort.

## Delivery

P03.9-c85d1a8 includes the silent Crossing.mp4, a synchronized Comparison.mp4 against P03.8 and ten 1080p inspection images. Both videos decoded to 360 frames over 12 seconds. Source and destination hashes matched for the launcher, Shipping game, videos and stills.

Two concurrent copies preserved separate mute settings. A rejected candidate left the test shortcut intact. The permanent package passed 121 checks, relaunch and functional physics checks with 66 standard and four physics images. Verified Play Latest points to the new executable. Earlier deliveries remain available. The launcher and game had no observed TCP or UDP endpoints in 65, 10 and 55 samples across the final runs. The enabled Windows firewall log showed no matching game or Unreal tool events during monitoring. These checks can miss transient activity. No rule changes or elevation were needed.
