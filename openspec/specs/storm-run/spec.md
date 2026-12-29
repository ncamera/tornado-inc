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
