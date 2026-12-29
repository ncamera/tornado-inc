# Design

## Context

P01 has 12 shops with facades 12.3 m off the road axis. The landmark is beyond the current boundary. Hiding a shop currently restores its original poses. Reusing this restoration after a break can undo damage.

## Goals / Non-Goals

Ship a replayable local two-visit encounter. Keep Wind Test as the control case. The campaign, city traffic and production materials will build on these interactions.

## Decisions

- **Controls.** Start on The Crossing. Tab selects a mode from the title and returns to the title from pause or results. F toggles a 1.5-second transition from 8.5 m at 84 m/s to 22 m at 51 m/s. Shift reduces travel from 15 to 2.5 m/s. A broad slow pass should reach opposing fronts. Balance against a narrow strike using replayed routes.
- **Targets.** Extend the eastern edge to 215 m. Sample wind near each facade and at the eastern grain elevator. Accumulate stress only above resistance, with cooling between exposures and irreversible failure stages. Separate damage poses from visibility. Guide the player to the next support. Prefer material-specific failure to a shared hit counter. Adjust if a brief fast pass can level a reinforced building.
- **Rewards.** Keep 100 points per prop, add 1000 per shop and 4000 for the elevator. Multiply consecutive structural rewards up to three times within ten seconds. Do not let prop points extend the structural chain. Use the first route completed to choose the countermeasure. For a loss use the larger fraction of a goal achieved.
- **Response.** Model a small bus evacuation with visible groups, an alternate road and a shelter. Roof straps increase resistance on a shop-led return. Earlier departure reduces the time to intercept the bus on an elevator-led return. Offer faster transitions or a longer chain window. Retry retains the current visit context.
- **Delivery.** Use Shipping only for playing and automated QA. Run P01 checks in Wind Test and extend verification with an independent Crossing scenario. Release an intermediate checkpoint if a playable improvement is ready ahead of the full encounter.

## Risks / Trade-offs

Wide wind can hide targets. Use a reduced visual scaling factor for the dense core and maintain the full dust footprint. Short tests can miss frame-rate sensitivity, so compare scripted sweeps at multiple frame rates. First-pass evacuees and structures are deliberately simple to make route and state changes visible.
