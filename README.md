# Tornado Inc

Steer a tornado through a world that rebuilds against your last attack. Pull back from a collapsing roof to pick your next route while the clock keeps running.

**Preproduction.** The live zoom direction is approved. The images are concept art. The first standalone Windows build is planned.

![The Crossing, close pursuit](concepts/the-crossing.png)

## Project files

- [Development goal](GOAL.md) and [game design](GAME_DESIGN.md)
- [Playable checkpoints, test scenarios and delivery paths](docs/CHECKPOINTS.md)
- [First playable proposal](openspec/changes/build-first-playable/proposal.md) and [implementation checklist](openspec/changes/build-first-playable/tasks.md)
- [The Divide, aerial steering](concepts/the-divide.png) and [image prompts](concepts/PROMPTS.md)

## Specifications

This project uses [OpenSpec](https://github.com/Fission-AI/OpenSpec) with its [Codex skills](.agents/skills/) and [MIT notice](.agents/skills/OPENSPEC-LICENSE.txt). The initial setup uses CLI 1.14.3. Run the following from the repository root with Node.js and npm installed.

```powershell
npx --yes @fission-ai/openspec@1.14.3 list
npx --yes @fission-ai/openspec@1.14.3 validate --all --strict --no-interactive
```

Active proposals live in `openspec/changes/`. Verified behavior moves into `openspec/specs/` when a change is completed. Archived changes retain the reasoning and evidence. Update the build status and links above as milestones ship.
