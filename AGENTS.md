# AIVERSE GENESIS SDK

This repository is the project-local C++ plugin `genesis`. Keep the engine external
via `AIVERSE_ROOT`, pinned to `c5e0fffd57dd87bfadba64f05ce50342fc02ab11`.
Before editing, read `docs/agents/using-aiverse.md` in the engine and run

```sh
python3 "$AIVERSE_ROOT/tools/agents/consumer_check.py" --engine "$AIVERSE_ROOT" --rev c5e0fffd57dd87bfadba64f05ce50342fc02ab11 --target native
```

Search the engine skill catalog before extending the model. Follow the AIVERSE
plugin guide, keep the nine README translations together and preserve the brand
artwork. Use ECS for simulation state, InputFlow for controls and Renderer3D
with PRISMA for future scenes. Keep engine edits in their own repository under
its rules. Never record private machine paths. Build outside the checkout in
`BUILD_ROOT` on the designated build volume. Verify the packaged plugin in both
numeric modes. Keep examples explicit about assumptions and model limitations.

## Version handoff

Read [docs/handoff.md](docs/handoff.md) before resuming work. At the start
and close of every SDK, Virtual Earth or Molecular version, the coordinator
updates this same document. Refresh the current state and next steps, keep
parallel tracks intact and retain prior results in the history. Record
owner and validation revisions, reproduction commands, measured results,
negative findings, missing checks and what actually reached the SDK.
Link to local research branches by ref and repository-relative file.
