## MODIFIED Requirements

### Requirement: Selectable challenge

The player SHALL be able to select the original 90-second Wind Test, a 180-second Crossing run or a 180-second run in The Divide and return to mode selection. Switching districts SHALL isolate their actors, simulation, lighting, credit and objectives.

#### Scenario: Win either way

- **WHEN** the player collapses three shops or the elevator before time expires in The Crossing
- **THEN** the run records a win and the player may continue scoring until the timer ends

#### Scenario: Insufficient damage

- **WHEN** time expires with fewer than three fallen shops and the elevator standing in The Crossing
- **THEN** the result identifies the missed objective and permits retry

#### Scenario: Change district

- **WHEN** the player leaves a damaged Crossing, starts The Divide and returns to the town
- **THEN** each run starts with the intended environment, goals and clean district state, without stale vehicles, lights, sound or collisions

#### Scenario: River victory and loss

- **WHEN** the player reaches six warehouse frames or both yard wings before the clock expires
- **THEN** The Divide records victory and allows further scoring while a run reaching neither objective reports a loss and permits retry
