## Why

In The Crossing, the player shapes wind around individual roofs and one evacuation route. The Divide should reward choosing a vulnerable waterfront or risking a crossing to attack reinforced structures. The reason to turn must be visible from the moving storm. An outage can interrupt defenses, but the player has a short window before power returns.

## What Changes

- Add a selectable, replayable river district at blue hour, retaining The Crossing and Wind Test.
- Set two timed objectives, a sequence of warehouse collapses or the two wings of a reinforced yard. Use powered shutters to change the time needed to break the yard.
- Simulate a two-bank power system, a reserve transfer and vehicles that queue or reroute around damage. Drive lighting, reflected light, hazard cues and scoring from those events.
- Carry the same live storm, clock, input, forecast, comfort settings and score through continuous zoom from street level to an overview of both banks.
- Package and profile a P04 intermediate build with a reproducible comparison to the aerial concept.

## Capabilities

### New Capabilities

- `river-district` — steer through a blackout, race the reserve transfer and read the evacuation routes.

### Modified Capabilities

- `storm-run` — add a third selectable challenge with explicit victory, loss and retry.

## Impact

The controller needs a district boundary around scene creation, time stepping, camera tuning, feedback and outcomes. River simulation, traffic, visual assets, tests and recordings are separate from the current town. Preserve offline execution, earlier packages and profiles. Regional campaign persistence and endings follow in a dedicated change.
