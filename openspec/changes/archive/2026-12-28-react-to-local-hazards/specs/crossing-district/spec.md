## ADDED Requirements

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
