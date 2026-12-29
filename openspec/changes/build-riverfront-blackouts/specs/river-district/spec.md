## ADDED Requirements

### Requirement: Two banks under one storm

The Divide SHALL offer a continuously steerable river crossing, vulnerable waterfront warehouses and a reinforced yard. Wind width, distance, contact time and powered shutters SHALL affect whether structures hold or fail. Distinct failures SHALL pay once with a timed chain and legible warnings.

#### Scenario: Skim and return

- **WHEN** a fast wide pass lifts the roof of a warehouse and the player returns slowly to the same exposed frame
- **THEN** a visible opening persists after the first pass, the frame falls under sustained pressure and later contact cannot score the same collapse again

#### Scenario: Concentrate against protection

- **WHEN** wide wind fails to breach a yard wing and the player narrows the storm and holds over it
- **THEN** the wing accumulates damage and fails, with a longer required exposure when its shutters have latched

### Requirement: Reserve transfer and counterplay

The simulation SHALL resolve structural damage before reserve transfer, traffic and scoring. Power state SHALL affect building lights, reflections, signal timing and the deployment of yard defenses. Battery lighting SHALL remain visible.

#### Scenario: Beat the transfer

- **WHEN** the first feeder fails and the second falls by the transfer deadline, including exactly on the deadline
- **THEN** neither bank recovers, both failures remain credited once and incomplete east shutters stop deploying

#### Scenario: Miss the window

- **WHEN** the second feeder survives the reserve deadline and fails later
- **THEN** the first bank regains power except for ruined buildings, the second bank loses it and latched shutters stay closed

#### Scenario: Rush or interrupt the shutters

- **WHEN** the player attacks the yard directly from spawn, then retries via the east feeder
- **THEN** power advances shutter deployment from the start, a direct rush meets protection on at least the second wing and a prompt feeder attack permits both wings to fall before deployment finishes

#### Scenario: Pause under load

- **WHEN** the player pauses during the transfer, resumes and changes zoom or visual quality
- **THEN** the transfer and defense clocks freeze through pause and continue afterward without losing damage, credit, traffic or the time already spent under power

### Requirement: Evacuation through a changing fork

The district SHALL account for all 72 residents throughout departure, queuing, travel and shelter. A vehicle SHALL pick an open exit at the fork, respect vehicles in front and brake at closures ahead. The player SHALL receive no points for passengers.

#### Scenario: Open exits

- **WHEN** neither evacuation road is damaged
- **THEN** all vehicles reach shelter and the junction clears

#### Scenario: Early and late blockage

- **WHEN** one exit closes while some vehicles are committed and others are approaching
- **THEN** approaching vehicles take the other road, committed vehicles with room to brake stop, and those already clear keep moving

#### Scenario: Last safe passage

- **WHEN** a road begins closing under a vehicle or inside its stopping distance
- **THEN** the hazard is signaled immediately, vehicles that cannot stop in time clear the zone before debris occupies it, and the queue behind them stays separated without reversing

#### Scenario: No open road

- **WHEN** both branches are blocked
- **THEN** the remaining vehicles wait without overlapping, disappearing or receiving shelter credit

### Requirement: Aerial route choice

The player SHALL be able to locate the storm, the waterfront trail, the bridge and the reinforced bank at blue hour. Both ends of live zoom SHALL show the effects of outages and retain the same evacuation and destruction outcomes at low and high settings.

#### Scenario: Zoom during collapse

- **WHEN** the camera moves rapidly between streets and the aerial view through a warehouse collapse and power failure
- **THEN** the ground contact remains trackable, fallen blocks stay dark, headlights continue to move on open roads and the corresponding light changes appear in the river

#### Scenario: Recover reflected lights

- **WHEN** reserve power restores an illuminated quay under a moving camera
- **THEN** water glints return at locations consistent with the active emitters, and inland lights whose reflected rays miss the river add no false highlights to the shoreline
