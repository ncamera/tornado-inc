# Design

## Context

The workshop already models 24 metal strips with an anchored curl followed by analytical flight. Seven timber trusses rotate and sink on a fixed schedule. Street stress, score, occupant rescue and visit logic are independent of both representations.

## Goals / Non-Goals

Preserve every fixed attachment until release. Free objects should tumble, accelerate under wind, strike obstacles, settle, and remain visible in the resulting pose across zoom and pause. Keep the scoring path deterministic. District-wide fracture and structural feedback from debris are later work.

## Decisions

- Keep a pool of exactly 24 sheet and 7 truss slots. Use simple compound box shapes approximating the corrugation center seam and major beams. Do not cook deforming triangle meshes. Cache local geometry and follow the body transform after release. Preserve a switch for controlled comparison with P03.2 in the QA replay only.
- Stage transitions remain on the street simulation. Run Chaos once per engine frame using the engine's physics substeps. Sample directional wind in world centimeters and apply force off center. Keep proxy geometry separate from both the material and visibility state. Static ground, curbs and shop shells survive camera cutaways. Update those shells when the walls collapse.
- Queue impulse-based contacts, gate resting chatter, then emit the existing metal and wood impact cues. Never credit these events. Suspend velocities explicitly when pausing and on results. Clear contact state and restore every pose on a new run.
- Assess the same real-time storm using an analytical control and physics treatment within the same Shipping executable. Collect at least three comparable runs at 1080p, separate captures from timing samples, and report medians, p95, worst frame and peak memory. Include hardware, graphics settings, timing method and limits. A zero-contact test cannot demonstrate success.

## Risks / Trade-offs

Inspect solver instability, first-frame intersections, tunneling, detached shadows, body wake after retry and stale sounds. Compound collision approximates curved material. The high-speed wind needs a stable cap and damping. A targeted test is necessary because existing fast checks integrate seconds in a single rendered frame. Keep all tests isolated, offline and independent of running player sessions.

## Iteration

Initial capture review showed detached strips flying in almost parallel arcs and retaining similar bends. The current release uses the wind direction and relative exposure at the start of the tear, with variation in seam stiffness. Six oriented boxes follow the curled strip. The 16 cm collision thickness deliberately exceeds the rendered steel thickness to improve numerical stability. Three beam boxes represent each truss. Neither construction includes every visible detail.

The first test could pass when only the floor and utility poles produced contacts. Fire a test fragment toward a tagged wall of the shop opposite the workshop, then repeat through the same space after collapse. Read the solver's disabled state and restored velocities during pause and resume. Aggregate final awake body counts by maximum and keep event totals cumulative. Use a fixed 100 percent render scale for the paired measurements.
