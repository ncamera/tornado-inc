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
