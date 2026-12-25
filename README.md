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
# 6 MB, docs/package.md
git clone --depth 1 --filter=blob:none --no-checkout https://github.com/chromealex/AIVERSE-SDK-GENESIS.git plugins/genesis
git -C plugins/genesis show HEAD:tools/package/sdk.txt | git -C plugins/genesis sparse-checkout set --no-cone --stdin
git -C plugins/genesis checkout
```

```json
{"plugins":{"genesis":{}}}
```

## Use

Call world with planet parameters and a designer brief; add "schema" to pin the reply layout you were written against. The host delivers the JSON reply through pump(). For GLB and PNG output, follow the offline example.

```cpp
#include "engine/platform/Plugins.h"
#include <iostream>

void experiment() {
    aiverse::plugins::call("genesis", "world",
        R"({"preset":"earth","seed":7,"schema":29,"creatures":[{"role":"grazer"}]})",
        [](const aiverse::plugins::Result& r) {
            std::cout << (r.ok ? r.data : r.error) << '\n';
        });
}
```

[Developer guide](docs/guide.md) · [API](docs/api.md) · [Game template](templates/planet-game/README.md) · [Example game](examples/game/README.md) · [GLB + PNG](docs/model.md) · [plugin.json](plugin.json)

## Limits and licensing

Tested on Linux, macOS and Windows. Bodies come with walk, run, swim and flight clips. Photorealism depends on the source and lighting. The 30 source assets are CC0. The SDK is licensed under Apache-2.0: you may sell games made with it. The site, its scene, models and pictures are for noncommercial use only (PolyForm Noncommercial 1.0.0, CC BY-NC 4.0). The papers and their data in [paper/](paper) are under CC BY 4.0. [LICENSE](LICENSE) says which folder is which; for a commercial permission open an [issue](https://github.com/chromealex/AIVERSE-SDK-GENESIS/issues). Third-party maps, data and models keep their own terms: [NOTICE](NOTICE). The licence does not cover the GENESIS and AIVERSE names and logos. The Virtual Earth research track was split out of the SDK and frozen.
