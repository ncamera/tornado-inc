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
