## ADDED Requirements

### Requirement: Readable evacuation routes

The player SHALL be able to distinguish a threatened lane, a committed route and an interrupted journey at either camera scale without relying on audio or color alone. The vehicle and obstruction SHALL remain identifiable during route planning.

#### Scenario: See the last turnoff

- **WHEN** one attack closes the direct lane before the turnoff and a second run damages the opposite frontage
- **THEN** the first run warns of the obstruction before commitment and identifies the bypass afterward, while the second shows a clear lane and a direct trip

#### Scenario: Two reactions at once

- **WHEN** passengers on foot seek cover while a gust holds the bus
- **THEN** both reactions are visible simultaneously, including with audio muted, and the wind warning clears when the driver resumes

#### Scenario: Too late to divert

- **WHEN** debris blocks a committed direct trip ahead of the bus
- **THEN** the player sees that the driver is blocked and the passengers stay aboard

#### Scenario: An empty coach

- **WHEN** every resident reaches local cover before departure
- **THEN** the route guide still shows the driver's choice and waits for final arrival before retiring

#### Scenario: Follow the bus

- **WHEN** the player follows either route through pickup and unloading
- **THEN** the roof marker and turn indications help identify the coach and the rider count changes with actual boarding and arrival, independently of destruction rewards
