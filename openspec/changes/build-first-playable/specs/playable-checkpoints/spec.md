# Spec Delta

## Purpose

Keep earlier Windows builds playable while another version is developed and tested.

## ADDED Requirements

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
