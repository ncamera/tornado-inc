# Tornado Inc project guidance

Keep repository content in English. Read GOAL.md, GAME_DESIGN.md, docs/CHECKPOINTS.md and the relevant OpenSpec change before development. Preserve the owner's continuous zoom decision. The goal file alone does not start development.

## Autonomous development

During an active development goal, the owner authorizes the whole routine cycle of proposal, implementation, verification, sync and archive. This instruction takes precedence over generic skill prompts to wait between phases. A planning-only request still ends with planning. Respect explicit approval boundaries, preserve player data and continue independent work if a dependency is blocked.

- Use the local OpenSpec skills. Name each change, scope it to a playable improvement and record decisions with tradeoffs, observable scenarios and tasks. Keep proposed features distinct from tested behavior. Run `openspec validate --all --strict --no-interactive` before and after archiving. Sync only verified behavior. Update links when changes move.
- Coordinate independent specialists for design and parallel work. Review the full milestone diff, including new files, independently. Return findings to their authors and verify fixes before committing. Keep progress and handoff state in the coordinator's local register. Keep secrets, machine paths and raw logs out of public evidence.
- Use the checkpoint handoff in docs/CHECKPOINTS.md. Treat each version as a local delivery. Keep running games, earlier versions and saves intact. Prove the release criteria in packaged play before claiming completion.
