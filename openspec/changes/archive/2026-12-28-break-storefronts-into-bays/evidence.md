# P03.7 · Main Street

UE 5.9.0 Win64 Shipping, revision 04eb598. The [previous build](../2026-12-28-make-workshop-fasteners-yield/evidence.md) established the red workshop as a directional target. This pass replaces the other eleven solid storefronts. See [controls and routes](../../../../README.md).

## Play two different attacks

Start The Crossing. Use Shift to move slowly in focused wind and aim just to one side of the second striped awning on the left. Back into the street as soon as the roof starts to lift. The front bays open in sequence but the frame can still hold. Return to finish the frame. Retry and attack the other half of the same shop. Compare the starting corner and listen for the direction of the tear. On a rebuilt visit, look for roof bands and yellow plates before committing to the longer attack.

The ordinary shops still share one resistance value per stage. The location at failure selects the first bay. The workshop retains separate attachment loads and 31 physical bodies. Ordinary storefronts use authored, rigid-size assemblies with a standing collision envelope. Some parts can intersect while folding. Their individual fragments do not collide with the bus, the workshop metal or one another.

## What changed in the replay

- The prior neighboring shop threw two building-width roof slabs and crushed its walls vertically. Each new roof has twelve primary panels. Recessed fronts, awnings, side openings, roof fixtures and a midfloor in taller shops follow the assemblies they belong to.
- The first package looked too orderly after the walls fell. In the second package, wall tips skew inward and folded panels slip off their supporting bays at different angles. The fixed base and all original dimensions survive. Across eleven lots and four possible starting bays, analytical final bounds stayed within 90 cm of each lot and the highest point was 287.94 cm. This measures final poses, not clearance throughout the fall.
- Independent review identified a weak exposure check. The revised check measures clearance from the eave to the nearest transformed roofing and verifies the position and span of joists in all four bays. Re-review passed. The title and comfort screens now derive the displayed checkpoint from the packaged version.

## Opposite approaches

In fresh focused runs, offset the core 495 cm west or east of the eave center. Compare an unstrapped 540 cm shop on one side of the road and a reinforced 810 cm shop on the other. Heights and defenses differ together in this comparison. Times below are observed game seconds from the start of each hold.

| Updates/s | Short shop tear | Tall strapped tear | Frame on return, either |
| --- | ---: | ---: | ---: |
| 30 | 0.833 | 2.167 | 1.167 |
| 60 | 0.833 | 2.150 | 1.167 |
| 120 | 0.825 | 2.142 | 1.158 |

All twelve trials started with just the targeted front panel moving at 0.05 s after failure. At 120 Hz the event position was checked directly. Pausing froze time and pose. Four seconds after withdrawal, each shop had 689.8 cm clear above the front frame. All four bays retained their joists, all twelve panels had moved, and no closure or structural credit occurred. Returning and zooming out produced one fallen frontage and one 1,000-point frame reward plus any independent prop credit. Retry restored the matching straps. The packaged suite also repeated the quick-pass failure, sweep, support route, bus bypass and workshop checks.

## Visual checks

Crossing.mp4 advances the physical world for 720 fixed 60 Hz steps, sampling alternate frames at 1920×1080. The silent film verified 360 distinct frames in 12 seconds. A real-time decode found the largest adjacent luma change at frame 168 during the pullback. The largest consecutive camera range ratio was 1.09915. The run finished with 3,300 points, six sheltered and 168.003 seconds remaining. This recording does not measure live frame times.

- Compared P03.6 and P03.7 at frames 40, 94, 110, 162, 225 and 340. The earlier slab obscured the left storefront at 110. The new fold exposes joists while the red workshop sheds steel across the road. From above at 225 the two damaged footprints stay distinct. On return the standing end walls show windows and trim.
- The local Comparison.mp4 places the two recordings side by side at 1280×720 per view. The ten Inspection stills show the short and tall shops at rest, first lift, open roof, wall fold and final landing. These close comparisons use diagnostic viewpoints.
- The road, bus, backlit workshop and left-third funnel align with the composition in [The Crossing](../../../../concepts/the-crossing.png). The wet road lacks the concept's warm broken highlights. Foreground roofing still has a uniform finish, the funnel lacks edge lighting, and the film ends before the complete bus trip. P03 remains open.

## Timing without recording

Tools/Test-StormPhysics.ps1 on Windows 10 Pro 19045, Ryzen 9 7900X, RTX 4070 driver 32.0.15.8108. Native 1920×1080 offscreen, shadows/effects/post 3, AA 2, VSync off. Three paired runs of two collapses and rapid zoom. The analytical control substitutes the workshop trajectories while keeping storefront motion.

| Mode | Frames | Median ms | P95 ms | Worst ms | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| Analytical, pooled | 5,397 | 4.15 | 5.35 | 16.40 | 1,137.24 |
| Physics 1 | 1,798 | 4.14 | 5.56 | 14.55 | 1,125.94 |
| Physics 2 | 1,775 | 4.19 | 5.50 | 18.18 | 1,134.79 |
| Physics 3 | 1,803 | 4.18 | 5.38 | 13.47 | 1,169.80 |
| P03.7 physics | 5,376 | 4.18 | 5.48 | 18.18 | 1,169.80 |
| P03.6 physics | 5,605 | 4.00 | 5.19 | 17.41 | 1,160.70 |

P95 rose about 5.6%, below the 10% investigation threshold. The slowest frame still missed the 16.67 ms target. Each physical trial reached 31 awake bodies, recorded steel, timber, floor and wall contacts and ended at 3,200 points with zero invalid bodies. The longer recording includes one more prop. Results cover elapsed frame intervals on a single preset and PC. Per-stage GPU timing and lower-end performance remain unverified.

## Standalone delivery

Tools/Test-WindTest.ps1 passed 105 checks at 1280×720, 2560×1080 and 3840×2160, and 108 checks at 1920×1080 with audio. Each produced 58 diagnostic images. Inspected both title screens, the comfort menu and close and aerial play. These checks used isolated, offscreen Shipping profiles. Display rollback, controller support and human usability testing remain open.

Two concurrent test copies retained opposite mute settings. An invalid candidate left the test shortcut intact. The new P03.7-04eb598 folder contains the complete game, both silent recordings and ten 1080p inspection images. Checked the two executable hashes and all added media against staging. Confirmed another 105 checks, settings relaunch and the functional physics checks from the permanent directory before switching the shortcut. The timing comparison used the staged executable.

No game endpoints appeared in 57, 10 and 52 TCP/UDP samples during these final launches. The enabled Windows firewall log showed no new matching game or build events. Sampling may miss short-lived endpoints. No firewall rules changed. Older checkpoint folders and profiles remain separate.
