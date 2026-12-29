# P03.3 · Physical debris

Revision `0ee08bf1c3f8e047f460847c2fb294ef5ea8dfde` on Windows 10 Pro 19045, Ryzen 9 7900X, 32 GB RAM and NVIDIA RTX 4070 with driver 581.08. UE 5.9.0 Shipping, DX12 SM6. Reproduce with the build, audio and physics commands in the project README.

## Release and impact

- Twenty-four curled strips and seven assembled timber trusses transferred to rigid bodies under load. The first pass showed excessive visual repetition. Adjusting release bends, rolls and velocities produced a mixture of nearly straight and sharply folded strips. Inspected airborne and rubble frames in both runs. Small gaps remain possible because each steel collision surface follows six segments and each truss uses three beams.
- The controlled test fired the same piece at a shop from Y = −725 cm. After 0.52 seconds, the intact wall had produced a tagged contact and the piece was at −1,107.9 cm. With the shop down, the piece reached −1,649.2 cm without shop contact. The street and walls have collision separate from the visible geometry.
- The functional run reached 160 metal, 16 wood, 97 floor and five wall or pole contact signals. Material and surface counts overlap. Wind was applied to nearby moving bodies, the lowest sampled body center reached 14 cm and no invalid pose was reported. No assertion excludes all possible edge penetrations.
- The test verified the solver disabled the 24 airborne pieces during pause and restored their poses, velocities and awake state before resumption. A rapid zoom round trip preserved 3,200 points including the two street targets. Reset cleared poses, contacts and score. NPCs can still stand in rubble. Extending their responses remains a separate task.

## Repeated measurements

The test held the wide tornado at the workshop, steered after collapse, narrowed the vortex and made two rapid zoom round trips. Each 7.5-second run used its own reset and warmup. The analytical comparison enabled the earlier workshop motion in the same build. Both variants used the same town, rendering and measurement code. The order alternated by pair. Output was 1920 × 1080 at 100 percent, shadow, effects and post-processing quality 3, temporal AA, VSync off, offscreen without sound or screenshot requests. The timer samples wall-clock intervals between player ticks. This includes CPU and graphics pipeline delays and is not a GPU-only timing. Resident memory was sampled every 20 frames.

| Motion | Trial | Frames | Median ms | P95 ms | Worst ms | Peak MiB | Peak awake |
|---|---:|---:|---:|---:|---:|---:|---:|
| Analytical | 1 | 1,739 | 4.26 | 5.62 | 15.18 | 1,035.17 | 0 |
| Analytical | 2 | 1,773 | 4.15 | 5.68 | 6.90 | 1,067.03 | 0 |
| Analytical | 3 | 1,719 | 4.33 | 5.79 | 7.29 | 1,079.72 | 0 |
| Physical | 1 | 1,771 | 4.12 | 5.68 | 18.16 | 1,048.08 | 31 |
| Physical | 2 | 1,792 | 4.19 | 5.37 | 17.95 | 1,054.25 | 31 |
| Physical | 3 | 1,656 | 4.52 | 6.03 | 22.16 | 1,094.80 | 31 |

The pooled median was 4.24 ms for analytical motion and 4.27 ms for physical motion. P95 was 5.70 and 5.69 ms respectively. Three physical frames exceeded the provisional 16.7 ms target. None of the six runs crossed 33.33 ms. These results describe one workshop, not a worst-case city. The physical runs ended with 19, 8 and 16 awake bodies. Full-scene footage, long-term settling, other hardware and final release budgets remain open.

## Handoff checks

The no-device regression passed 65 checks and captured 36 frames. The 1080p audio test passed 68 checks. Two disposable concurrent copies held opposite mute settings and failed promotion preserved the previous shortcut. Both launcher and game remained free of observed endpoints through staging, relaunch and timed trials. The permanent installation passed the regression and a further four-frame functional replay, with 52, 10 and 57 clean endpoint samples respectively. The shortcut was promoted afterward. Sampling cannot exclude very short socket lifetimes. No firewall rule changed.
