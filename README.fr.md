<picture>
  <source media="(prefers-color-scheme: dark)" srcset="brand/independent-on-dark.svg">
  <img src="brand/independent-on-light.svg" alt="GENESIS for AIVERSE ENGINE" width="520">
</picture>

[English](README.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Deutsch](README.de.md) · [Français](README.fr.md)

# AIVERSE GENESIS SDK

Définissez les paramètres d’une planète et le monde fait pousser ses propres créatures : les populations évoluent selon la gravité, l’air, la lumière et le climat, et GENESIS renvoie des recettes de plantes et d’animaux.

**[Morphospace 1.0 · Plans corporels procéduraux et export GLB avec squelette](docs/morphospace-contract.md)**

Prototype de l’étape 1. La validation Q1 reste incomplète. Voir les [critères de qualité](docs/morphospace-q1.md).

[État](STATUS.md) · [Feuille de route](ROADMAP.md)

**[Évolution des formes corporelles](docs/origins.md)** · **[Six planètes et une population initiale](docs/biosphere.md)** · **[Témoin avec un ancêtre commun](docs/fauna.md)** · **[Une planète, un ensemble prêt de créatures](docs/world.md)** · **[Organes internes et dépenses énergétiques](docs/physiology.md)**

GENESIS produit des modèles GLB texturés et des images PNG. Origins simule les variations de symétrie, de régime alimentaire et du nombre d’appendices selon le milieu. La galerie propose aussi des variantes de plantes, d’animaux et d’adultes habillés.

[![Évolution des formes corporelles](docs/origins/worlds.png)](docs/origins.md)

[10 plantes · 10 animaux · 10 personnes](docs/collection.md) · [Croissance procédurale des arbres](docs/growth.md) · [Atmosphère et sélection](docs/atmosphere.md) · [0.5 g · 1 g · 2 g](docs/gallery.md) · [C++ API](src/Genesis.h) · [GLB + PNG](docs/model.md)

[![Tree](docs/gallery/tree-1000.png)](docs/gallery.md) | [![Deer](docs/gallery/deer-1000.png)](docs/gallery.md) | [![Human](docs/gallery/human-1000.png)](docs/gallery.md)
:---:|:---:|:---:
4.72 m | 1.66 m | 1.76 m

## Installation

Exécutez la commande dans le projet du jeu. Ajoutez le bloc JSON à game.json et recompilez avec aiversebuild.

```sh
# 6 MB, docs/package.md
git clone --depth 1 --filter=blob:none --no-checkout https://github.com/chromealex/AIVERSE-SDK-GENESIS.git plugins/genesis
git -C plugins/genesis show HEAD:tools/package/sdk.txt | git -C plugins/genesis sparse-checkout set --no-cone --stdin
git -C plugins/genesis checkout
```

```json
{"plugins":{"genesis":{}}}
```

## Utilisation

Appelez world avec les paramètres de la planète et un brief de conception ; la clé "schema" fixe la version de réponse pour laquelle votre code est écrit. Le moteur transmet la réponse JSON via pump(). Pour obtenir le GLB et le PNG, suivez l’exemple hors ligne.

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

[Guide du développeur](docs/guide.md) · [API](docs/api.md) · [Modèle de jeu](templates/planet-game/README.md) · [Jeu d’exemple](examples/game/README.md) · [GLB + PNG](docs/model.md) · [plugin.json](plugin.json)

## Limites et licences

Testé sur Linux, macOS et Windows. Les corps ont des clips de marche, course, nage et vol. Le photoréalisme dépend du modèle source et de l’éclairage. Les 30 modèles sources sont sous CC0. Le SDK est distribué sous licence Apache-2.0 : vous pouvez vendre les jeux créés avec lui. Le site, sa scène, ses modèles et ses images sont réservés à un usage non commercial (PolyForm Noncommercial 1.0.0, CC BY-NC 4.0). Les articles et leurs données dans [paper/](paper) sont sous CC BY 4.0. [LICENSE](LICENSE) indique ce qui couvre chaque dossier ; pour une autorisation commerciale, ouvrez une [issue](https://github.com/chromealex/AIVERSE-SDK-GENESIS/issues). Les cartes, données et modèles de tiers gardent leurs propres conditions : [NOTICE](NOTICE). La licence ne couvre pas les noms et logos GENESIS et AIVERSE. Le volet de recherche Virtual Earth a été séparé du SDK et gelé.
