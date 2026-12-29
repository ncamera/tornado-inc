## ADDED Requirements

### Requirement: Packaged motion evidence

Automated filming SHALL record an uninterrupted run of the physical game in a disposable offline profile at a verified simulation cadence. It SHALL remain separate from normal play and real-time performance checks.

#### Scenario: Review a recorded collapse

- **WHEN** the capture replays a successful physical workshop collapse and a full camera round trip
- **THEN** the sequence retains the game HUD, advancing clock, continuous camera and steering through the same collapse and the decoded clip contains the expected number of frames

#### Scenario: Incomplete capture

- **WHEN** frames are missing, a simulation check fails or the decoded length differs
- **THEN** the tool reports a failure and does not present the recording as verified
