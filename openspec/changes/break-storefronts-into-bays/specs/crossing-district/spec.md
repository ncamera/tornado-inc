## ADDED Requirements

### Requirement: Sectional storefront failures

Every ordinary shop SHALL have a fixed base, separate frontage and roof sections, and exposed framing after a tear. The first lift SHALL begin in the bay nearest the attack along the frontage. Failure SHALL propagate without scaling whole walls down into rubble.

#### Scenario: Attack opposite corners

- **WHEN** the player breaks the roof from opposite ends on fresh attempts
- **THEN** the first moving section changes ends, its neighbors initially stay attached and the tear sound originates near the first section

#### Scenario: Leave the roof open

- **WHEN** the player withdraws after a tear and waits
- **THEN** roof sections reveal standing joists and the remaining frontage holds without a collapse award or road closure

#### Scenario: Finish a damaged shop

- **WHEN** the player returns, sustains pressure and changes zoom during collapse
- **THEN** full-size parts fold into low persistent wreckage, the base stays fixed and one frame reward and one fallen frontage are registered for that shop

#### Scenario: Rebuild the row

- **WHEN** the player pauses, resumes and retries after damaging a shop
- **THEN** the damage freezes through pause and retry restores intact assemblies with the current defense
