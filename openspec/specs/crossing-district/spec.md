# crossing-district Specification

## Purpose
Make structural damage and human adaptation visible across two playable visits to The Crossing.

## Requirements

### Requirement: Progressive collapse
Shops and the elevator SHALL suffer distinct visible stages of damage from sustained local wind. Changing the camera SHALL preserve structural state.

#### Scenario: Sweep and revisit a shop
- **WHEN** the player dwells near the eaves until a shop falls and zooms away and back
- **THEN** the player sees roof failure before collapse and the structure remains ruined

#### Scenario: Reinforced landmark
- **WHEN** the player briefly crosses the elevator, then applies sustained concentrated wind to its marked supports
- **THEN** the first pass fails to topple it and successive failures bring it down once

### Requirement: Evacuation
A bus SHALL collect waiting groups and take them to shelter, responding to a blocked route.

#### Scenario: Disrupted service
- **WHEN** damage blocks the bus's path
- **THEN** the bus takes an available alternate route or halts safely, and nobody counts as sheltered twice

### Requirement: Return visit
The first visit SHALL end with an upgrade choice and a preview of a response to the player's prior tactics.

#### Scenario: Adaptive defense
- **WHEN** the player returns after prioritizing shops or the elevator
- **THEN** the town rebuilds with stronger roof attachments or earlier evacuation respectively and the selected upgrade changes play

#### Scenario: Retry after adaptation
- **WHEN** a player retries the second visit
- **THEN** the second visit keeps its upgrade and defense while clearing local damage and score

### Requirement: Exposed workshop frame
The red workshop SHALL reveal individual rafters under a curling corrugated roof before the walls fail. Its structural credit and stress thresholds SHALL remain independent of camera distance.

#### Scenario: Corner release
- **WHEN** sustained wind tears away the roof
- **THEN** an edge rises while the opposite edge stays attached before panels leave the framing, exposing the interior

#### Scenario: Pause, inspect and retry
- **WHEN** the player pauses, resumes, zooms out, returns and retries
- **THEN** the roof stops while paused, resumes from its previous pose, stays damaged across zoom and resets fully on retry

### Requirement: Wet street legibility
Pursuit and aerial views SHALL preserve navigation and target visibility under storm lighting.

#### Scenario: Backlight and spray
- **WHEN** the player approaches the workshop with the grain elevator ahead
- **THEN** the wet street shows localized glints, road markings remain readable and shop and support feedback remains visible

### Requirement: Physical workshop debris
After release, the workshop's 24 steel sheets and seven timber trusses SHALL move as bounded physical bodies under gravity and wind. They SHALL interact with the ground and standing shops. Material impacts SHALL use measured contacts and never grant structural credit.

#### Scenario: Crossing the street
- **WHEN** a torn sheet or truss strikes a surface
- **THEN** the piece responds to contact, a forceful landing generates the matching impact cue and the score remains unchanged by the hit

#### Scenario: Wind after release
- **WHEN** the tornado moves while fragments remain airborne
- **THEN** nearby fragments react to the new wind without resetting the elapsed structural damage

#### Scenario: Inspect and restart
- **WHEN** the player pauses during flight, resumes, zooms and retries
- **THEN** debris stays frozen during pause, continues from the same pose through zoom and resets with no leftover contacts or extra score on retry
