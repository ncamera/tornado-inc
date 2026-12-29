# Design

## Context

The P02 red workshop is a solid box at (-3780, 2130) cm. Two large slabs rotate away and leave a flat top. Most surfaces use identical roughness. The earlier automated route pulls the camera back before the workshop fails.

## Goals / Non-Goals

Build an original, coherent section of the approved pursuit view that survives movement and zoom. Keep the prior street layout, scoring and deterministic damage stages. Full-district physics and production art require later checkpoints.

## Decisions

- Separate visual geometry and deterministic stress. Use a shared workshop state for roof release, visible straps and frame failure. Drive a sequence of fixed-topology corrugated strips from elapsed failure time. Preserve strip length around the last attachment and release with gravity. Use the same stage and elapsed time across zoom levels. Avoid adding unconstrained simulated bodies until contact proxies exist.
- Generate original, repeatable material graphs locally. Use world coordinates for stationary surfaces and attached UVs for moving parts. Compare wet and dry roughness in a fixed camera sweep. Keep runtime builds self-contained.
- Increase variation in shop fronts and vegetation, keeping additional detail away from the sightline. Frame the funnel slightly farther to the left with warm directional lighting under a dark cloud layer. If contrast hides the road or player, favor a readable path over darker grading.

## Risks / Trade-offs

Inspect close captures for disconnected trusses, roof clipping, texture swimming, flat asphalt and objects crossing the camera. Time local assets and reject excessive draw counts. Protect profile isolation and keep all player and QA executables offline.

## Iteration

The first packaged view exposed two framing problems. A foreground shop obscured the lower workshop and dust covered the road. Reduce the wide pursuit distance from 41 to 33 meters, offset the camera by 19% of that distance and limit dust spread to 77% of the wind radius. Inspect a focused approach as well as the fixed wide one. A cylindrical cloud bank supplements the volumetric cloud layer with a darker, uneven front and a break toward the sun. Its lighting is illustrative. Trees sway around their roots and use a lower-detail mesh on the horizon.

The independent review found that the original retry script pressed R during active play. Use Escape first and capture the restored building from the same angle. Add socket sampling to the existing offline release checks and keep the Shipping compile guard because short-lived listeners can evade sampling.
