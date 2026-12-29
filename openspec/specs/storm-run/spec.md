# storm-run Specification

## Purpose

Give players a repeatable timed street challenge that rewards careful steering.

## Requirements

### Requirement: Destruction credit
The run SHALL give visible feedback and award score exactly once per destroyed target.

#### Scenario: Debris reenters the funnel
- **WHEN** a target breaks and its pieces cross the same path twice
- **THEN** the player sees the break and one score increase for that target

### Requirement: Run lifecycle
The player SHALL see the clock and score, pause and resume, receive a final result at expiry, retry with a clean street and quit.

#### Scenario: Pause and finish
- **WHEN** the player pauses during motion, waits, resumes and runs out of time
- **THEN** simulation and time stay frozen during pause, continue on resume and stop awarding points at zero

#### Scenario: Replay or leave
- **WHEN** the player retries from the result screen
- **THEN** the street, timer and score reset and quitting from pause returns to the desktop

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
