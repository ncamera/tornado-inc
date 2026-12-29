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

### Requirement: Local evacuation decisions

The driver SHALL brake for dangerous wind, wait for clearance and respond to collapsed frontage on the upcoming route independently of distant damage. The player SHALL be able to distinguish travel, interruption and diversion.

#### Scenario: The direct lane closes

- **WHEN** a collapse closes the direct lane before the fork
- **THEN** the driver takes the bypass, while equivalent damage away from the lane leaves a clear direct route available

#### Scenario: A closure arrives late

- **WHEN** a section ahead closes after the driver commits to the direct lane
- **THEN** the bus halts before entering that obstruction and retains its occupants

#### Scenario: The gust passes

- **WHEN** dangerous wind interrupts service and the road becomes safe again
- **THEN** the bus resumes after a clearance delay without jumping forward on the old schedule

### Requirement: Individual refuge journeys

Each of the twelve people SHALL be on foot, aboard or sheltered exactly once. Exposed groups SHALL react to danger at their stop and seek nearby cover. Shelter credit SHALL follow physical arrival.

#### Scenario: A stop is threatened

- **WHEN** a gust reaches one waiting group or its frontage falls
- **THEN** exposed residents there move to the local entrance while an unaffected stop remains available for pickup

#### Scenario: A trip completes

- **WHEN** the bus collects residents in safe conditions and reaches its destination
- **THEN** each boards at the stopped bus door, emerges at the arrival door and reaches the refuge before being counted safe

#### Scenario: The player changes perspective

- **WHEN** the player zooms or pauses during an evacuation
- **THEN** the same residents persist through camera changes and freeze with the bus during pause

### Requirement: Directional workshop fasteners

The workshop SHALL distribute roof load between distinct eave regions. A glancing hit SHALL flex attached hardware and recover on withdrawal. Sustained load SHALL start an irreversible peel at the first failed region. Reinforced roof straps SHALL prolong resistance.

#### Scenario: Change the attack angle

- **WHEN** the tornado holds near opposite ends in two fresh runs
- **THEN** the loaded fittings lift on the corresponding end and the first detached sheet changes ends before adjacent sheets release

#### Scenario: Leave and return

- **WHEN** the player withdraws before failure and waits for recovery
- **THEN** the clips settle without a tear, structural score or transfers of stored load to a different end

#### Scenario: Repeat a committed attack

- **WHEN** the player pauses, changes height and resumes a tear, then retries with the same defense
- **THEN** pose and progress persist through the view changes, the collapse awards one structural credit, and retry clears load and detached pieces

#### Scenario: Compare attachments

- **WHEN** the same concentrated attack hits a rebuilt roof with straps
- **THEN** the stressed region takes longer to release at matching wind and elapsed time

### Requirement: Sectional storefront failures

Every ordinary shop SHALL have a fixed base, separate frontage and roof sections, and exposed framing after a tear. The first lift SHALL begin in the bay nearest the attack along the frontage. Failure SHALL propagate without scaling whole walls down into rubble.

#### Scenario: Attack opposite corners

- **WHEN** the player breaks the roof from opposite ends on fresh attempts
- **THEN** the first moving section changes ends, its neighbors initially stay attached and the tear sound originates near the first section

#### Scenario: Leave the roof open

- **WHEN** the player withdraws after a tear and waits
- **THEN** roof sections reveal standing joists and the remaining frontage holds without a collapse award or road closure

#### Scenario: Finish a damaged shop

- **WHEN** the player returns, sustains pressure and changes zoom during collapse
- **THEN** full-size parts fold into low persistent wreckage, the base stays fixed and one frame reward and one fallen frontage are registered for that shop

#### Scenario: Rebuild the row

- **WHEN** the player pauses, resumes and retries after damaging a shop
- **THEN** the damage freezes through pause and retry restores intact assemblies with the current defense

### Requirement: Readable evacuation routes

The player SHALL be able to distinguish a threatened lane, a committed route and an interrupted journey at either camera scale without relying on audio or color alone. The vehicle and obstruction SHALL remain identifiable during route planning.

#### Scenario: See the last turnoff

- **WHEN** one attack closes the direct lane before the turnoff and a second run damages the opposite frontage
- **THEN** the first run warns of the obstruction before commitment and identifies the bypass afterward, while the second shows a clear lane and a direct trip

#### Scenario: Two reactions at once

- **WHEN** passengers on foot seek cover while a gust holds the bus
- **THEN** both reactions are visible simultaneously, including with audio muted, and the wind warning clears when the driver resumes

#### Scenario: Too late to divert

- **WHEN** debris blocks a committed direct trip ahead of the bus
- **THEN** the player sees that the driver is blocked and the passengers stay aboard

#### Scenario: An empty coach

- **WHEN** every resident reaches local cover before departure
- **THEN** the route guide still shows the driver's choice and waits for final arrival before retiring

#### Scenario: Follow the bus

- **WHEN** the player follows either route through pickup and unloading
- **THEN** the roof marker and turn indications help identify the coach and the rider count changes with actual boarding and arrival, independently of destruction rewards

### Requirement: Directional storm light and ground contact

The Crossing SHALL show a shaded funnel interior, directional light on its outer flow, surface-sensitive contact and a view-dependent warm reflection from the storm bank on wet pavement. Presentation SHALL preserve storm position, active width, cause of damage and player control.

#### Scenario: Turn through the light

- **WHEN** the camera turns to either side of a low pursuit over Main Street
- **THEN** the rim responds to the world light and the strongest road glints move with the reflection while the wet patches remain on the road

#### Scenario: Leave the road

- **WHEN** the player crosses from pavement onto soil and widens the storm
- **THEN** the granular verge is visually distinct from puddles, water spray gives way to dust across the edge, the contact grows with width and the next target stays identifiable

#### Scenario: Pause and plan

- **WHEN** the player pauses during a transition, resumes and zooms to route planning with reduced motion
- **THEN** the storm stays frozen while paused and retains ground contact, progress and steering through the zoom
