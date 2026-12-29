# playable-checkpoints Specification

## Purpose

Keep earlier Windows builds playable while another version is developed and tested.

## Requirements

### Requirement: Offline checkpoints
The Windows game and automated checkpoint checks SHALL run locally without requiring incoming network access, firewall changes or elevation.

#### Scenario: Launch from a new checkpoint path
- **WHEN** a player or test starts a newly packaged checkpoint
- **THEN** the process runs the game without a network listener or a firewall approval request

### Requirement: Independent builds
Each published checkpoint SHALL launch without the editor and keep the player's data isolated from other builds and test sessions.

#### Scenario: New version during play
- **WHEN** a new checkpoint passes its packaged checks while a previous build is running
- **THEN** the old session continues, both versions remain launchable with independent settings and saves, and Play Latest opens the new build

#### Scenario: Failed validation
- **WHEN** a candidate fails a launch or gameplay check
- **THEN** the previous working build and shortcut remain intact and the candidate is withheld from players

### Requirement: Playable handoff
The player SHALL receive actionable launch details for every verified checkpoint while development continues.

#### Scenario: Checkpoint ready
- **WHEN** a checkpoint launches successfully from its final path after all applicable checks
- **THEN** the player receives its ID, absolute directory and executable paths, controls, changes, limitations and a challenge without needing to respond to unlock further work

### Requirement: Packaged motion evidence

Automated filming SHALL record an uninterrupted run of the physical game in a disposable offline profile at a verified simulation cadence. It SHALL remain separate from normal play and real-time performance checks.

#### Scenario: Review a recorded collapse

- **WHEN** the capture replays a successful physical workshop collapse and a full camera round trip
- **THEN** the sequence retains the game HUD, advancing clock, continuous camera and steering through the same collapse and the decoded clip contains the expected number of frames

#### Scenario: Incomplete capture

- **WHEN** frames are missing, a simulation check fails or the decoded length differs
- **THEN** the tool reports a failure and does not present the recording as verified

### Requirement: Attributed performance evidence

Offline performance trials SHALL distinguish wall time from game thread, render thread and GPU samples. Reports SHALL include the device and capture conditions, count valid samples per stream and expose missing or discontinuous data.

#### Scenario: Profile repeated destruction

- **WHEN** an uncaptured trial measures a collapse and rapid zoom with supported timers
- **THEN** independent elapsed, game, render and GPU distributions are available with coverage for that trial, without aligning delayed device measurements to the wrong simulation frame

#### Scenario: Timing unavailable

- **WHEN** a timer returns no usable data or loses history
- **THEN** the report identifies that limitation and retains measured wall time without substituting zero for missing work
