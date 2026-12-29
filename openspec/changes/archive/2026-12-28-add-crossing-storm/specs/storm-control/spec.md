# Spec Delta

## ADDED Requirements

### Requirement: Wind shape and fine steering
The Crossing SHALL allow continuous steering while the player changes between wide coverage and a narrow high-intensity core. The player SHALL be able to reduce travel speed independently.

#### Scenario: Change shape while moving
- **WHEN** the player widens the funnel and slows down on the approach to a shop
- **THEN** the displayed wind speed decreases with width, the visible circulation grows over time and the player moves more slowly without losing extra wind intensity

#### Scenario: Change view during transition
- **WHEN** the player zooms or orbits during a shape transition
- **THEN** the transition continues without resetting wind or accumulated structural stress
