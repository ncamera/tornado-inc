# storm-feedback Specification

## Purpose
Let players recognize storm damage by sound and text, adjust the mix and limit motion without changing physical outcomes.

## Requirements

### Requirement: Directional storm effects
The game SHALL distinguish material strain, steel tearing, frame failure, support fracture and impacts by sound. Direction SHALL follow the camera heading. A centered reward SHALL acknowledge each credited collapse once.

#### Scenario: Turn beside the workshop
- **WHEN** a workshop roof tears to one side and the player faces the opposite heading in a replay
- **THEN** the louder side reverses, while moving to aerial view keeps the nearby damage audible

#### Scenario: Held and broken supports
- **WHEN** the player leaves a strained support, then returns and breaks it
- **THEN** the warning stops when pressure subsides, breaking concrete sounds on failure and only a scored collapse earns a reward

### Requirement: Readable events without sound
Directional captions SHALL show recent damage and rewards from the simulation even while muted. Pausing freezes feedback and retry clears it.

#### Scenario: Muted double collapse
- **WHEN** two shops fail together with captions on and sound off
- **THEN** feedback identifies the failure and total credited reward, stays readable through pause and clears on retry

### Requirement: Persistent comfort settings
Players SHALL have access from both titles and pause screens to reduced motion, high contrast, larger HUD text, captions and separate wind, destruction and reward levels. Preferences SHALL survive relaunch within the checkpoint.

#### Scenario: Adjust while paused
- **WHEN** the player opens comfort during pause and changes several options
- **THEN** the game stays paused until resumed and a relaunch recalls the options without changing earlier checkpoints

#### Scenario: Reduced motion sweep
- **WHEN** the player repeats a timed sweep with reduced motion and changes stance at close range
- **THEN** the stance switch keeps the camera distance stable, score text stays steady, both zoom endpoints remain available and the same controls produce the same damage and score

### Requirement: Workshop loading feedback

The workshop SHALL distinguish fastener loading from the actual roof tear. The warning SHALL originate at the stressed region and the player SHALL be able to identify that region with audio muted.

#### Scenario: Hold and withdraw

- **WHEN** a region reaches audible load and the player moves away
- **THEN** the fastener warning stops retriggering while the load falls and the tear and reward cues are absent

#### Scenario: Mute near a loaded end

- **WHEN** the player uses captions with muted audio near a stressed end
- **THEN** the warning names the hardware, the load indicator identifies the region and neither grants credit
