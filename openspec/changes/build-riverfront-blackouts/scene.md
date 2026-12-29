# First playable river scene

## Reproduction

Use the pinned Win64 Shipping build and run `Tools/Test-WindTest.ps1 -Package <package> -Divide` in PowerShell 7. The runner creates an isolated profile, enters The Crossing, leaves damage, loads The Divide through the title, then returns to Wind Test. It checks the ten results, route observations, exact profile report and ten screenshots in the requested resolution. The process check samples both launcher and child for network endpoints. It cannot detect connections shorter than a sample interval.

The initial interactive segment uses controller input for selection, steering, width, slow movement, zoom, pause, retry and district travel. The longer numerical comparisons use scripted held directions and fixed steps in the same game. They accelerate the clock between presentation samples. They do not demonstrate continuous real-time performance.

## Observations

- An early replay began 36 ticks after retry. It missed both feeders despite winning at the waterfront. Resetting immediately before observation made the input schedule start on tick one. All four passes now compare 21,600 steps, including structure credit, power, shutters and each of 24 cars. The original reference follows the feeder line across water alongside the bridge. The roadbed requires a separate on-deck run.
- Direct, east-first, west-first, delayed west and waterfront won at ticks 4,727, 4,652, 6,867, 7,587 and 1,725. Each ultimately sheltered 72 residents. East-first beat the shutters, which finished closing after the victory when the reserve came online. The complete circuit finished with 35,000 points, six sheltered and 66 waiting. The glancing run left stripped frames and no credit. Reversing slowly won at tick 8,324 for 12,000 points without replacing the original roof failure.
- A near camera across the channel could intersect the roadbed and the stays. The new sightline check tests 120 combinations of view range, contact and yaw against visible parts, including the original obstruction. It also checks that the deck remains present under a storm on the bridge. It does not judge the visual quality of a cutaway in motion.
- The first skyline overwhelmed the traffic, objective markers and HUD. The second pass groups lights by floor, varies roof treatments, adds street fixtures and uses a soft vignette behind the readouts. The bridge, cool water and illuminated bank now separate more clearly in the aerial view. The low blocks still repeat, the map lacks the concept's distant density, structural debris follows scripted trajectories and river reflections approximate highlights from selected sources. Wet pavement and light transitions need further visual work.
