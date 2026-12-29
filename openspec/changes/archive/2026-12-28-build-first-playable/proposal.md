# Proposal

## Why

P01 gives the player a short repeatable run while development continues. The first design risk is losing the tornado or reversing steering while pulling back from a roof to a street grid.

## What Changes

- Package a graybox Windows street where the player steers a vortex through breakable objects against a clock.
- Let the player zoom continuously, score, pause, retry and quit.
- Deliver an independent checkpoint that remains playable while another version is built.

## Capabilities

### New Capabilities

- `storm-control` covers steering and continuous camera movement.
- `storm-run` covers timed play, damage credit and replay.
- `playable-checkpoints` covers safe distribution of side-by-side local builds.

### Modified Capabilities

None.

## Impact

Introduces a UE5 project, controls, simple physics, a HUD, checks and Windows packaging. The Crossing's material failures, evacuations and return visit follow in P02.
