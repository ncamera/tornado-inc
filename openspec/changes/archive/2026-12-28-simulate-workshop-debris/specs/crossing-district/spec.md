# Spec Delta

## ADDED Requirements

### Requirement: Physical workshop debris
After release, the workshop's 24 steel sheets and seven timber trusses SHALL move as bounded physical bodies under gravity and wind. They SHALL interact with the ground and standing shops. Material impacts SHALL use measured contacts and never grant structural credit.

#### Scenario: Crossing the street
- **WHEN** a torn sheet or truss strikes a surface
- **THEN** the piece responds to contact, a forceful landing generates the matching impact cue and the score remains unchanged by the hit

#### Scenario: Wind after release
- **WHEN** the tornado moves while fragments remain airborne
- **THEN** nearby fragments react to the new wind without resetting the elapsed structural damage

#### Scenario: Inspect and restart
- **WHEN** the player pauses during flight, resumes, zooms and retries
- **THEN** debris stays frozen during pause, continues from the same pose through zoom and resets with no leftover contacts or extra score on retry
