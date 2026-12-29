## ADDED Requirements

### Requirement: Workshop loading feedback

The workshop SHALL distinguish fastener loading from the actual roof tear. The warning SHALL originate at the stressed region and the player SHALL be able to identify that region with audio muted.

#### Scenario: Hold and withdraw

- **WHEN** a region reaches audible load and the player moves away
- **THEN** the fastener warning stops retriggering while the load falls and the tear and reward cues are absent

#### Scenario: Mute near a loaded end

- **WHEN** the player uses captions with muted audio near a stressed end
- **THEN** the warning names the hardware, the load indicator identifies the region and neither grants credit
