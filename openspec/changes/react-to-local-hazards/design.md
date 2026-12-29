## Context

The existing timetable can board residents regardless of the actual bus position. A single destroyed shop anywhere selects a detour. The workshop test also showed people standing in the fall zone.

## Goals / Non-Goals

Make the two stops and the east fork respond to the player with stable individual state. Preserve 12 people, the learned early warning, stage damage and uninterrupted camera C. Vehicle paths are authored for this compact district. Full city traffic, mass crowds, character assets and injury simulation are outside this increment.

## Decisions

1. Share the roof pressure model's wind speed and positions of fallen eaves with the rescue simulation each gameplay step. A citywide damage counter loses the difference between remote and route damage. A road graph per citizen adds no route choices along these two short sidewalks.
2. Track individuals through the door, ride, exit and entrance. During local danger redirect exposed waiting or boarding residents along their sidewalk to a marked storm cellar. Use a brief clearance delay for the bus so the edge of the vortex cannot toggle service every step. Shelter credit requires arrival. No score for hitting individuals.
3. Drive with acceleration and braking, steering through bends and pausing at stops. Decide the east branch before entering it. Give a late closure ahead priority over completing the timetable. Keep the detour open when a direct frontage fails. Model closures as a district traffic decision independent of individual bouncing fragments.
4. Keep rendering separate from decisions. Animate the bus, gestures and strides from state, with roof-scale detail, distinct curb markers and readable aerial status. Keep camera occlusion independent of service. Use procedural parts for this behavioral pass, retaining bespoke character art as a later production task.

## Risks / Trade-offs

A conservative halt can strand passengers. Report its reason in the HUD and exercise it separately from recoverable wind stops. Test both a clean trip and bypass, occupancy under interruptions, reset, frame cadence and profile separation. Watch frame cost of articulated parts in live Shipping runs.
