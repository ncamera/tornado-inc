## Context

In P03.6 the shop opposite the workshop throws two overlapping roof slabs about 18 m across. Walls compress vertically to 9% of their height. The shop nearest the camera shows a broad blank end wall. The street already provides shared wind, a fixed scoring system and instanced materials.

## Goals / Non-Goals

Make the impact direction, loss of cover and later collapse legible on both sides. Leave routes, retries, real workshop debris and controls intact. The goal here is authored structural motion at district scale. General fracture simulation remains future work.

## Decisions

- Build a fixed footprint plus four recessed frontage bays. Divide roofing into three ranks of four panels, support them with posts and joists, split taller shops at the intermediate floor, and group fittings with their parent assemblies. Use side returns with openings, awnings, rooftop fixtures and visible defensive straps. Prefer depth and varied material response over a flat decorative texture.
- At the existing shared roof threshold, latch the nearest bay along the frontage and send the sound there. Keep threshold and frame decisions stable so a fast pass still fails. Drive a delayed hinged release across bays and depth from elapsed simulation time. Allow wind to lift a section from its connection and carry it away from the torn area. Preserve rigid dimensions through motion. Do not drop roof panels through the occupied building during a roof-only hold.
- Fold remaining wall and post assemblies toward the interior around their feet, with layered fallen panels and wood. Keep the base fixed and bound the final debris so the lanes and evacuation entrances stay usable. Retain each shop's coarse collision proxy until collapse, the same closure signals and one frame reward. Full solver bodies on all eleven shops would compete with the 31 workshop bodies and add variability to route tests.
- Store explicit parent, pivot and role metadata. Evaluate poses once after substeps and batch dirty notifications. Keep camera clipping independent from simulation state. Do not animate or upload sleeping structures every frame.

## Risks / Trade-offs

Time-based motion can interpenetrate during a fold. Inspect both sides and heights, reveal and settled poses, shadows, ground clearance, approach, pause and retry. Check isolated attacks across 30, 60 and 120 Hz and re-run the paired collision route. Investigate a P95 regression over 10% from 5.19 ms at 1080p. Compare against the previous film and the close concept.
