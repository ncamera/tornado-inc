# Playable checkpoints

The owner approved continuous live zoom and playable snapshots throughout development. Players can keep playing older versions while work continues. The sequence and checks below are proposed for [Tornado Inc](../GAME_DESIGN.md). The [P01 Windows checkpoint](../openspec/changes/archive/2026-12-28-build-first-playable/evidence.md) and [P02 The Crossing](../openspec/changes/archive/2026-12-28-add-crossing-storm/evidence.md) have passed their packaged checks. Later stages remain in development.

The intermediate [P03.1 workshop build](../openspec/changes/archive/2026-12-28-detail-crossing-workshop/evidence.md) adds a framed shop and wet-weather surfaces. [P03.2 storm feedback](../openspec/changes/archive/2026-12-28-add-storm-feedback/evidence.md) adds material sounds, directional captions and comfort controls. [P03.3 physical debris](../openspec/changes/archive/2026-12-28-simulate-workshop-debris/evidence.md) adds collision-driven steel and trusses with six paired control and physics trials. [P03.4 evacuation](../openspec/changes/archive/2026-12-28-react-to-local-hazards/evidence.md) adds individual shelter journeys, wind interruptions and route decisions. Full-scene footage and visual tuning remain in development.

## What to play and what to prove

Each milestone retains earlier capabilities. Deliver smaller improvements between milestones when they change how a player steers, chooses a route or reads the consequences. Give each build a unique ID, such as `P02.1`. A partial build lists its limits and leaves the remaining milestone checks open.

| Milestone | Playtest | Evidence for completion |
| --- | --- | --- |
| P01 · Wind test | Steer down a graybox street. Turn while zooming from rooftop to aerial and back. Break props before time expires. | The funnel stays visible at ground contact. Steering and time continue through zoom. Score changes once per broken prop. Pause freezes play, expiry ends it, retry resets the street and quit exits cleanly. |
| P02 · The Crossing | In separate three-minute attempts, sweep three shops or concentrate on the elevator. Pick an upgrade and revisit the town. | Both routes can win. A brief pass leaves reinforced supports standing. Sustained force breaks them in stages. Chain timing rewards consecutive collapses without scoring fragments. Compare return visits for different defenses and evacuation behavior. |
| P03 · Living district | Watch a workshop fail near a bus stop. Repeat after blocking the street. Play muted with reduced motion. | Compare a rooftop capture to [The Crossing](../concepts/the-crossing.png). Show lifting fasteners, exposed rafters, airborne metal and a legible road. Sound follows material and impact. People seek shelter and drivers reroute or stop safely. Visual cues still communicate danger and rewards. |
| P04 · The Divide | Traverse the riverfront, then cross the bridge. Zoom rapidly during a blackout and a collapse. Repeat on low and high presets. | Compare an aerial capture to [The Divide](../concepts/the-divide.png). Lights, reflections, traffic and the damage trail reveal both routes. Zoom and detail changes preserve blocked roads, evacuation totals, damaged structures and score. |
| P05 · Campaign | Play from the Plains to fortified cities. Save, exit, resume and vary tactics across seasons. | Show the chain from prior tactic to defense, changed player decision and regional outcome. Verify upgrades persist and reach all three radio endings through documented play paths. Repeat a campaign transition after recovering an interrupted save. |
| P06 · Release candidate | Complete the tutorial, a full campaign and a replay in a clean Windows installation. Exercise the settings and stress tests below. | A fresh player can learn the controls, explain a failed attack and adapt. Record actual playtest observations separately from automated checks. Resolve progression blockers, crashes, lost saves and regressions before release. |

## Quality checks

- **Depth.** For each mechanic, record a successful use, a failure and a situation where changing tactics improves the outcome. Replay the same scenario after tuning. Keep the before and after evidence with the relevant OpenSpec change.
- **Presentation.** Inspect normal-speed footage and stills at both zoom limits. Check scale, shadows, wind direction, weight, debris collisions, visible transitions and whether the next target stays readable. Record differences from the concept frames and retest corrections.
- **Access.** Test keyboard, mouse and controller remaps, conflicts, sensitivity, inversion, dead zones and reset. Relaunch to verify persistence. Complete a round with captions, high contrast, enlarged HUD, reduced flashes and motion, and relaxed timing. Check menus at 1080p, 4K and ultrawide, including display rollback.
- **Performance.** Record revision, hardware, drivers, preset, output and render resolution. Replay the same seeded collapse and rapid zoom three times per preset on a named PC. Compare median and 95th percentile frame times, worst hitch and peak memory with the last good build. Track 60 FPS at 1080p as a provisional target. Document unavailable tests and uncertainty.

## Handing off a build

1. Package the reviewed revision to a fresh staging directory outside Git. Isolate each build's saves and settings by ID. Give QA a separate profile. Import prior saves by copy, retaining the original and a verified backup. Test recovery with malformed and interrupted writes on disposable copies.
2. Launch the standalone executable without the editor. Check the new scenario, earlier regressions, retry, quit and relaunch. Confirm that two builds can run side by side without changing each other's files. Record results, revision and known issues. Leave the last good build available if validation fails.
3. Publish the complete validated package to `%USERPROFILE%\Games\TornadoInc\Checkpoints\<ID>-<shortSHA>\`. Never overwrite an existing checkpoint or interrupt a player's process. Confirm launch from the final path before updating the local `Play Latest` shortcut. Keep packaged binaries and player data out of Git.
4. Send the player the absolute folder and executable paths, build ID, controls, changes, known issues and one challenge to try. Continue development immediately. Fold later feedback into the relevant spec and retest the affected scenarios.
