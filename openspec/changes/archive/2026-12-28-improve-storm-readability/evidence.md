# P03.5 · Framing the storm

## Reproduce

Build Win64 Shipping at `b8623b565a938bcf03e3fa5fa77aedca55da03bd` using the [play guide](../../../../README.md). Use the v4 launcher for each isolated test. Run `Record-StormFootage.ps1` with a local FFmpeg build including libx264. The 12-second silent MP4 lives beside the checkpoint executable. No game assets, settings, captures or encoder are fetched during the replay.

The run uses a 60 Hz fixed world clock after warmup and records every other tick at native 1920 × 1080. It drives the ordinary simulation from spawn, widens, steers to the workshop, waits, crosses the lane, tightens the core, scouts the junction and returns. It checks all 720 steps and decodes all 360 frames. All timestamps were in order and all decoded checksums distinct. FFmpeg 7.1 also read both passes at source speed for frame differences. Visual review used half-second sheets from the decoded videos and selected full-size frames. The test covers one route and scripted inputs.

## What changed on screen

- In the P03.4 blind-angle capture with contact at (−4100, 280) cm and yaw −97°, roof edges and rails crossed most of the view. The new intact cutaway exposes the funnel base, curb, people and yellow bus. A post-physics check requires a 280 cm clear margin around the ray through the standing frame with both visible and hidden panels. Remaining cutaway boundaries are hard edges.
- Against [The Crossing](../../../../concepts/the-crossing.png), the wide funnel now sits at 30% of the image width in pursuit. The lane, distant silos and red roof read separately. The second recording restores a dark shelf above the warm horizon. The support label clears the tear. At 3.5 seconds, five sheets are released and six residents are in cover. By four seconds all 24 sheets have released. The seven trusses follow by five seconds. The opposite storefront still fails in oversized slabs. Individual fastener motion, stronger architectural detail and a dominant peeling corner remain open. This film stops at ordinary departure time and does not show a completed bus trip.
- Against [The Divide](../../../../concepts/the-divide.png), the high camera shows the junction and the return path. The second pass carries the focused upper column out of frame, avoiding the first pass's rounded cap. The game reaches the junction around eight seconds with 3,300 points, returning to the same damaged block at ten seconds. The byway, debris trail and surrounding farmland need stronger contrast and detail. This is the Plains town. The river, nighttime reflections and grid failure are still P04 work.

## Motion and timing

The first pullback showed an abrupt change at 5.5 seconds. The new critically damped zoom uses geometric spacing for camera distance. Its largest consecutive distance ratio at 60 Hz was 1.09915. Comparing adjacent frames with FFmpeg `scale=544:-2,signalstats`, mean absolute luma change at frame 165 fell from 34.26 to 9.36 levels. The maximum shifted from 38.44 at frame 166 to 36.88 at frame 168. Camera movement is still fast. This comparison includes changes in the sky, damage and rendering and is not a human comfort study.

Separate uncaptured real-time tests used Windows 10 Pro 19045, Ryzen 9 7900X and GeForce RTX 4070 with driver 32.0.15.8108. Native 1080p, shadows, effects and post-processing at 3, temporal AA and VSync off. See [P03.3 methodology](../2026-12-28-simulate-workshop-debris/evidence.md). These are player tick intervals including rendering pipeline delays. The fixed-step recording is excluded.

| Motion | Trial | Frames | Median ms | P95 ms | Worst ms | Peak MiB |
|---|---:|---:|---:|---:|---:|---:|
| Analytical | 1 | 1,842 | 4.04 | 5.21 | 6.42 | 1,088.14 |
| Analytical | 2 | 1,810 | 4.17 | 5.26 | 11.92 | 1,118.17 |
| Analytical | 3 | 1,794 | 4.21 | 5.36 | 11.26 | 1,127.27 |
| Physical | 1 | 1,840 | 4.07 | 5.31 | 9.08 | 1,101.23 |
| Physical | 2 | 1,825 | 4.13 | 5.28 | 13.14 | 1,117.79 |
| Physical | 3 | 1,799 | 4.21 | 5.37 | 14.88 | 1,150.87 |

All three physical trials reached 31 awake bodies. Across 5,464 physical samples the median was 4.13 ms, P95 5.32 ms, worst 14.88 ms. [P03.4](../2026-12-28-react-to-local-hazards/evidence.md) measured 4.11, 5.34 and 13.39 ms. No measured interval exceeded 16.67 ms in either mode. The separate functional replay observed 142 steel and 17 wood contacts, no invalid poses and 3,200 points. These results cover one workshop and one hardware profile.

## Verification and delivery

The 720p, 2560 × 1080 and 3840 × 2160 runs passed 80 checks each. The 1080p audio pass completed 83 checks and generated 97,536 stereo frames over 4.002 seconds. Each run captured 42 images. The enlarged comfort menu and caption layouts fit in the sampled ultrawide and 4K views. Two simultaneous test copies kept opposite sound settings and a failed promotion preserved the previous shortcut. Final installation checks passed with 42 gameplay captures plus four physical captures. The final game, relaunch and physical replay showed no endpoints in 49, 10 and 52 TCP/UDP samples. The verified clip run also passed 352 samples. Sampling can miss short-lived sockets. No new matching Windows firewall events were found. Launcher, Shipping game and MP4 copies matched the tested files before promotion.
