# AIVERSE GENESIS SDK

This repository is the project-local C++ plugin `genesis`. Keep the engine external
via `AIVERSE_ROOT`, pinned to `d9b1ccf8b002542927cfd411e25ff6b9edf31510`.
Before editing, read `docs/agents/using-aiverse.md` in the engine and run

```sh
python3 "$AIVERSE_ROOT/tools/agents/consumer_check.py" --engine "$AIVERSE_ROOT" --rev d9b1ccf8b002542927cfd411e25ff6b9edf31510 --target native
```

Search the engine skill catalog before extending the model. Follow the AIVERSE
plugin guide, keep the nine README translations together and preserve the brand
artwork. Use ECS for simulation state, InputFlow for controls and Renderer3D
with PRISMA for future scenes. Keep engine edits in their own repository under
its rules. Never record private machine paths. Build outside the checkout in
`BUILD_ROOT` on the designated build volume. Verify the packaged plugin in both
numeric modes. Keep examples explicit about assumptions and model limitations.

## Status

Read [docs/handoff.md](docs/handoff.md), [STATUS.md](STATUS.md) and [ROADMAP.md](ROADMAP.md) before resuming work.
Every task must point at a ROADMAP item. Keep STATUS.md short: what works, how
to build and test, known problems. Update it in the same PR as the change it
describes. The Virtual Earth and Molecular research tracks are frozen and live
outside this repository; do not add `earth*` or chemistry methods here.
