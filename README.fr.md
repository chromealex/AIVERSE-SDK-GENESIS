<picture>
  <source media="(prefers-color-scheme: dark)" srcset="brand/independent-on-dark.svg">
  <img src="brand/independent-on-light.svg" alt="GENESIS for AIVERSE ENGINE" width="520">
</picture>

[English](README.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Deutsch](README.de.md) · [Français](README.fr.md)

# AIVERSE GENESIS SDK

**[Six planètes et une population initiale](docs/biosphere.md)** · **[Témoin avec un ancêtre commun](docs/fauna.md)**

Générez des variantes 3D texturées de plantes, d’animaux et d’adultes habillés et produisez un PNG à partir du même GLB. Le modèle de sélection illustratif modifie les proportions au sein d’une lignée existante. L’espèce et l’anatomie viennent du modèle fourni.

[10 plantes · 10 animaux · 10 personnes](docs/collection.md) · [Croissance procédurale des arbres](docs/growth.md) · [Atmosphère et sélection](docs/atmosphere.md) · [0.5 g · 1 g · 2 g](docs/gallery.md) · [C++ API](src/Genesis.h) · [GLB + PNG](docs/model.md)

[![Tree](docs/gallery/tree-1000.png)](docs/gallery.md) | [![Deer](docs/gallery/deer-1000.png)](docs/gallery.md) | [![Human](docs/gallery/human-1000.png)](docs/gallery.md)
:---:|:---:|:---:
4.72 m | 1.66 m | 1.76 m

## Installation

Exécutez la commande dans le projet du jeu. Ajoutez le bloc JSON à game.json et recompilez avec aiversebuild.

```sh
git clone https://github.com/chromealex/AIVERSE-SDK-GENESIS.git plugins/genesis
```

```json
{"plugins":{"genesis":{}}}
```

## Utilisation

Appelez generate pour calculer les paramètres de déformation. Le moteur transmet la réponse JSON via pump(). Pour obtenir le GLB et le PNG, suivez l’exemple hors ligne.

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

## Limites et licences

Testé sur macOS avec Metal. Poses statiques uniquement. Le photoréalisme dépend du modèle source et de l’éclairage. Les 30 modèles sources sont sous CC0. La licence du code du SDK reste à définir.
