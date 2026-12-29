# Design

## Context

P03.1 voices share a mono stream. Overlapping failures overwrite a single timer. The existing audio-enabled QA path toggles mute before entering The Crossing. The camera pulls back when widening and score text pulses on every hit.

## Goals / Non-Goals

Support direction and material identification, independent of mute. Allow the player to reduce involuntary motion and improve contrast. Keep existing controls and game outcomes. A full accessibility audit, narration, radio and input remapping remain in the release roadmap.

## Decisions

- Collect typed events on the game thread at transitions and actual shard landings. A relieved structure stops straining. Coalesce nearby impacts and reserve space for failures. Never infer scoring from particles or sound. Captions use game time and sound can be absent.
- Use a bounded original stereo effects mix with a procedural wave. Filtered airflow, cracking wood, flexing metal, concrete and impact transients use different envelopes. Use position relative to the tornado and camera yaw to pan and attenuate instead of placing the listener far overhead. A centered rising reward follows credited collapses. This stereo path avoids moving long-running audio voices across the playfield at every zoom step. It does not model room acoustics.
- Keep camera distance stable across stance changes in reduced motion. Ease into the setting, slow zoom transitions, attenuate decorative streaks and suppress score pulses. Preserve both camera endpoints, yaw, wind, damage, and run time. Keep high contrast and text size independent.
- Use C to open comfort from titles and pause. Route panel keys before game input. Persist each choice in the existing checkpoint profile. Display build ID separately from the modes.

## Risks / Trade-offs

A sound device can be missing and the generator can get ahead of visual time. Cap audio lookahead and discard stale one-shots on retry or mute. Exercise mix buffers independently of device output and compare channel energy. Verify explicit audio launch and muted runs. Inspect menu and captions at multiple resolutions for text collision. Do not interpret scripted stepping as performance data.

## Verification decisions

The first audio-enabled run queued 1,280 stereo frames and failed to consume more during the four-second hidden test. Enable background rendering in the disposable audio profile and reduce outgoing QA sample amplitude after collecting the pre-output mix. Keep the procedural voice active when silent. The repeated run queued 97,024 stereo frames. Player volume settings and the Windows mixer are independent of this test.

An older two-argument launcher can treat the updated resolution argument as a player session. Require the v2 metadata marker before launching and sample endpoints during both the first launch and relaunch. When two shops fail on opposite sides, the combined caption retains both directions. Pause and retry assertions cover the mixer, voice playback, visible captions and physical clock.
