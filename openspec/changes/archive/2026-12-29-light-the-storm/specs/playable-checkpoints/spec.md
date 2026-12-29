## ADDED Requirements

### Requirement: Attributed performance evidence

Offline performance trials SHALL distinguish wall time from game thread, render thread and GPU samples. Reports SHALL include the device and capture conditions, count valid samples per stream and expose missing or discontinuous data.

#### Scenario: Profile repeated destruction

- **WHEN** an uncaptured trial measures a collapse and rapid zoom with supported timers
- **THEN** independent elapsed, game, render and GPU distributions are available with coverage for that trial, without aligning delayed device measurements to the wrong simulation frame

#### Scenario: Timing unavailable

- **WHEN** a timer returns no usable data or loses history
- **THEN** the report identifies that limitation and retains measured wall time without substituting zero for missing work
