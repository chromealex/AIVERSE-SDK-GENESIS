<picture>
  <source media="(prefers-color-scheme: dark)" srcset="brand/independent-on-dark.svg">
  <img src="brand/independent-on-light.svg" alt="GENESIS for AIVERSE ENGINE" width="520">
</picture>

[English](README.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Deutsch](README.de.md) · [Français](README.fr.md)

# AIVERSE GENESIS SDK

Set planet parameters and the world grows its own creatures: populations evolve under gravity, air, light and climate, and GENESIS returns recipes for plants and animals.

**[Morphospace 1.0 · Procedural body plans and rigged GLB export](docs/morphospace-contract.md)**

Stage 1 prototype. Q1 acceptance is incomplete. See the [quality criteria](docs/morphospace-q1.md).

[Status](STATUS.md) · [Roadmap](ROADMAP.md)

**[Evolution of body plans](docs/origins.md)** · **[One founding population on six planets](docs/biosphere.md)** · **[Shared-ancestor control](docs/fauna.md)** · **[One planet, a ready set of creatures](docs/world.md)** · **[Internal organs and energy costs](docs/physiology.md)**

GENESIS generates textured GLBs and PNG renders. Origins simulates how symmetry, feeding and appendage count vary with the environment. The gallery also includes variations of existing models of plants, animals and clothed adults.

[![Evolution of body plans](docs/origins/worlds.png)](docs/origins.md)

[10 plants · 10 animals · 10 people](docs/collection.md) · [Procedural tree growth](docs/growth.md) · [Atmosphere and selection](docs/atmosphere.md) · [0.5 g · 1 g · 2 g](docs/gallery.md) · [C++ API](src/Genesis.h) · [GLB + PNG](docs/model.md)

[![Tree](docs/gallery/tree-1000.png)](docs/gallery.md) | [![Deer](docs/gallery/deer-1000.png)](docs/gallery.md) | [![Human](docs/gallery/human-1000.png)](docs/gallery.md)
:---:|:---:|:---:
4.72 m | 1.66 m | 1.76 m

## Install

From your game project, run the command below. Add the JSON block to game.json and rebuild with aiversebuild.

```sh
git clone https://github.com/chromealex/AIVERSE-SDK-GENESIS.git plugins/genesis
```

```json
{"plugins":{"genesis":{}}}
```

## Use

Call generate for deformation parameters. The host delivers the JSON reply through pump(). For GLB and PNG output, follow the offline example.

```cpp
#include "engine/platform/Plugins.h"
#include <iostream>

void experiment() {
    aiverse::plugins::call("genesis", "generate",
        R"({"lineage":"deer","gravityMilliG":1000,"generations":192})",
        [](const aiverse::plugins::Result& r) {
            std::cout << (r.ok ? r.data : r.error) << '\n';
        });
}
```

[GLB + PNG](docs/model.md) · [plugin.json](plugin.json)

## Limits and licensing

Tested on macOS with Metal. Static poses only. Photorealism depends on the source and lighting. The 30 source assets are CC0. No SDK code licence has been selected. The Virtual Earth research track was split out of the SDK and frozen.
