# Tornado Inc

Steer a tornado through a world that rebuilds against your last attack. Pull back from a collapsing roof to pick your next route while the clock keeps running.

**P01 · Wind Test.** The first Windows prototype uses a procedural street and a 90-second score challenge. The images in this README are concept art.

![The Crossing, close pursuit](concepts/the-crossing.png)

## Project files

- [Development goal](GOAL.md) and [game design](GAME_DESIGN.md)
- [Playable checkpoints, test scenarios and delivery paths](docs/CHECKPOINTS.md)
- [First playable proposal](openspec/changes/archive/2026-12-28-build-first-playable/proposal.md) and [implementation checklist](openspec/changes/archive/2026-12-28-build-first-playable/tasks.md)
- [The Divide, aerial steering](concepts/the-divide.png) and [image prompts](concepts/PROMPTS.md)

## Play Wind Test

Open `TornadoInc.exe` at the root of the complete Windows package. Enter or Space starts a run. Steer with WASD or the arrows, orbit with right mouse drag and zoom with the wheel or minus and plus. Press M for mute and Escape to pause or resume. R retries from pause or results. Q quits from a menu.

Break 12 orange barriers and drums before time expires. Try following the center line to the far intersection, then turn right twice. Each target pays 100 points. The chain shows consecutive hits within 2.2 seconds. Buildings are scenery in this prototype and hide when they would block your view.

## Build and test

Use Windows, UE 5.9.0 (CL 61469031), Visual Studio 2022 Build Tools with MSVC 14.44 and Windows SDK 10.0.26100.0. Set `UE_ROOT` to the directory containing `Engine`. The project uses the engine's empty Entry map. The game mode creates the street at runtime. In PowerShell 7, choose a new folder outside the worktree.

```powershell
$stage = Join-Path $env:TEMP ("WindTest-" + [guid]::NewGuid())
./Tools/Build-WindTest.ps1 -EngineRoot $env:UE_ROOT -Archive $stage
./Tools/Test-WindTest.ps1 -Package "$stage/Windows"
```

The build script also runs the test once. Inspect the reported QA profile's screenshots and `Saved/WindTest.txt`. Each test launches the same Shipping build as the player with a disposable user directory. The root launcher uses Windows .NET Framework 4.x and keeps player settings in the checkpoint's `Player/Saved` directory. Keep all package files together and use a writable folder. Shipping excludes the Development trace listener. The game needs no inbound network access or firewall exceptions.

## Specifications

This project uses [OpenSpec](https://github.com/Fission-AI/OpenSpec) with its [Codex skills](.agents/skills/) and [MIT notice](.agents/skills/OPENSPEC-LICENSE.txt). The initial setup uses CLI 1.14.3. Run the following from the repository root with Node.js and npm installed.

```powershell
npx --yes @fission-ai/openspec@1.14.3 list
npx --yes @fission-ai/openspec@1.14.3 validate --all --strict --no-interactive
```

Active proposals live in `openspec/changes/`. Verified behavior moves into `openspec/specs/` when a change is completed. Archived changes retain the reasoning and evidence. Update the build status and links above as milestones ship.
