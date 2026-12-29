# Design

## Context

Only reference frames and design documents exist. The owner approved continuous zoom and playable checkpoints during development. The choices below implement those constraints provisionally.

## Goals / Non-Goals

P01 tests turning, breaking objects and replay in a Windows package. Keep the street small enough for frequent iteration. Photorealism, structural damage and career saves have later tests in [the roadmap](../../../../docs/CHECKPOINTS.md).

## Decisions

- **Camera.** Use a single ground anchor with continuous pitch, distance and framing curves. Derive steering from yaw alone so pitch cannot change speed. Switching pawns would complicate steering and continuity. Replay the same corner with and without a zoom sweep. Correct occlusion or path drift before adding more scenery.
- **Destruction.** Drive simple breakable targets from one wind field. Credit a target's first intact-to-broken transition. Scoring collision callbacks could reward the same debris repeatedly. Test fast passes and repeated contact to decide whether to increase simulation frequency.
- **Delivery.** Publish an immutable directory per checkpoint. Route writable files to per-build, per-profile storage before settings load. A shared install saves disk space but risks changing files in use. If space runs low, report the storage constraint and preserve all prior builds.
- **Offline play and QA.** Windows prompted the owner on each distinct Development executable. UE 5.9's Trace control listener opened TCP 1985. Use Shipping for both packaged play and checks so the engine excludes this listener. Disable unneeded messaging transports, record QA results in an isolated report and keep Windows firewall settings intact. Inspect actual endpoints on the packaged process. Keep local, non-distributed builds. Revisit networking only for an explicit future feature.

## Risks / Trade-offs

A tall prop can hide the funnel. Test camera clearance and fade only the obstruction. A single first build cannot prove coexistence on its own. Use two disposable test packages with distinct IDs and a local test shortcut before making the real shortcut. Exercise failure paths without touching a player session.
