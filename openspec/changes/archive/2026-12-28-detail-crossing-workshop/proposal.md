# Proposal

## Why

P03 needs a close view where a player can recognize what the wind has detached. Start with a playable workshop detail pass, P03.1, before extending its material and physics work to the rest of the district.

## What Changes

- Model the red workshop as a framed building with a corrugated roof that peels in sections.
- Add original surface detail to wet roads, siding, timber and metal. Improve the cloud shelf, lighting and street detail.
- Preserve two-mode gameplay and test the same camera position through an entire failure.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `crossing-district` gains material-specific workshop failure and wet-weather visibility.

## Impact

Adds local UE authoring and runtime geometry. No network dependency. Retain the verified P02 game. District-wide collision, spatial sound, accessibility and performance baselines continue in subsequent P03 iterations.
