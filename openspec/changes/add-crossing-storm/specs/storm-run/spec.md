# Spec Delta

## ADDED Requirements

### Requirement: Selectable challenge
The player SHALL be able to select the original 90-second Wind Test or a 180-second Crossing run and return to mode selection.

#### Scenario: Win either way
- **WHEN** the player collapses three shops or the elevator before time expires in The Crossing
- **THEN** the run records a win and the player may continue scoring until the timer ends

#### Scenario: Insufficient damage
- **WHEN** time expires with fewer than three fallen shops and the elevator standing
- **THEN** the result identifies the missed objective and permits retry

### Requirement: Structural chain
The Crossing SHALL reward distinct collapses in quick succession, with visible timing and sound feedback.

#### Scenario: Momentum
- **WHEN** a second structure collapses within ten seconds
- **THEN** its structural reward is multiplied and the display communicates the active chain

#### Scenario: Expired chain
- **WHEN** more than ten seconds pass without another structural collapse
- **THEN** the next collapse earns its base reward
