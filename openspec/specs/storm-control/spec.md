# storm-control Specification

## Purpose

Let the player steer one tornado at street and district scales during the same run.

## Requirements

### Requirement: Continuous live zoom
The player SHALL retain directional control and sight of the ground contact point throughout continuous zoom between offset rooftop pursuit and an oblique aerial view.

#### Scenario: Change height mid-turn
- **WHEN** the player steers around a corner, pulls back, stops at intermediate heights and returns to pursuit
- **THEN** the funnel follows the turn without a camera cut or an input reversal and the clock continues at its normal rate

#### Scenario: Zoom beside a tall obstruction
- **WHEN** a roof would hide the base during zoom
- **THEN** the player can still locate the contact point and see the route ahead without a camera jump or a change to the tornado's path

### Requirement: Wind shape and fine steering
The Crossing SHALL allow continuous steering while the player changes between wide coverage and a narrow high-intensity core. The player SHALL be able to reduce travel speed independently.

#### Scenario: Change shape while moving
- **WHEN** the player widens the funnel and slows down on the approach to a shop
- **THEN** the displayed wind speed decreases with width, the visible circulation grows over time and the player moves more slowly without losing extra wind intensity

#### Scenario: Change view during transition
- **WHEN** the player zooms or orbits during a shape transition
- **THEN** the transition continues without resetting wind or accumulated structural stress

### Requirement: Storm visibility around the workshop

The live district SHALL keep the funnel offset in pursuit, expose a usable area around ground contact through obstructing workshop geometry and preserve steering through a wide collapse and return from altitude.

#### Scenario: Look through the workshop

- **WHEN** the player orbits behind the intact roof beside the first stop
- **THEN** a cutaway reveals the contact area while preserving visible surroundings, building state and collision

#### Scenario: Steer past the tearing roof

- **WHEN** wide wind lifts the shop roof and the player pulls back to choose a new route
- **THEN** individual sheets peel at varied angles, a road remains visible beside the storm, and returning to pursuit shows the same debris field and evacuation
