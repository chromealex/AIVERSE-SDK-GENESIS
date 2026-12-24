<picture>
  <source media="(prefers-color-scheme: dark)" srcset="brand/independent-on-dark.svg">
  <img src="brand/independent-on-light.svg" alt="GENESIS for AIVERSE ENGINE" width="520">
</picture>

[English](README.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Deutsch](README.de.md) · [Français](README.fr.md)

# AIVERSE GENESIS SDK

Lege die Parameter eines Planeten fest, und die Welt lässt ihre eigenen Lebewesen wachsen: Populationen entwickeln sich unter Schwerkraft, Luft, Licht und Klima, und GENESIS liefert Rezepte für Pflanzen und Tiere.

**[Morphospace 1.0 · Prozedurale Körperbaupläne und GLB-Export mit Skelett](docs/morphospace-contract.md)**

Prototyp der ersten Stufe. Die Q1-Abnahme steht aus. Siehe [Qualitätskriterien](docs/morphospace-q1.md).

[Status](STATUS.md) · [Roadmap](ROADMAP.md)

**[Entwicklung verschiedener Körperformen](docs/origins.md)** · **[Sechs Planeten, eine Ausgangspopulation](docs/biosphere.md)** · **[Kontrollversuch mit einem gemeinsamen Vorfahren](docs/fauna.md)** · **[Ein Planet, ein fertiger Satz Lebewesen](docs/world.md)** · **[Innere Organe und Energieverbrauch](docs/physiology.md)**

GENESIS erzeugt texturierte GLB-Modelle und PNG-Aufnahmen. Origins simuliert, wie sich Symmetrie, Ernährung und Anzahl der Gliedmaßen unter verschiedenen Umweltbedingungen ändern. Die Galerie zeigt außerdem Varianten vorhandener Pflanzen, Tiere und bekleideter Erwachsener.

[![Entwicklung verschiedener Körperformen](docs/origins/worlds.png)](docs/origins.md)

[10 Pflanzen · 10 Tiere · 10 Menschen](docs/collection.md) · [Prozedurales Baumwachstum](docs/growth.md) · [Atmosphäre und Selektion](docs/atmosphere.md) · [0.5 g · 1 g · 2 g](docs/gallery.md) · [C++ API](src/Genesis.h) · [GLB + PNG](docs/model.md)

[![Tree](docs/gallery/tree-1000.png)](docs/gallery.md) | [![Deer](docs/gallery/deer-1000.png)](docs/gallery.md) | [![Human](docs/gallery/human-1000.png)](docs/gallery.md)
:---:|:---:|:---:
4.72 m | 1.66 m | 1.76 m

## Installation

Führe den Befehl im Spielprojekt aus. Ergänze game.json um den JSON-Block und baue das Projekt mit aiversebuild neu.

```sh
# 6 MB, docs/package.md
git clone --depth 1 --filter=blob:none --no-checkout https://github.com/chromealex/AIVERSE-SDK-GENESIS.git plugins/genesis
git -C plugins/genesis show HEAD:tools/package/sdk.txt | git -C plugins/genesis sparse-checkout set --no-cone --stdin
git -C plugins/genesis checkout
```

```json
{"plugins":{"genesis":{}}}
```

## Verwendung

Rufe world mit Planetenparametern und einem Designer-Briefing auf; "schema" legt die Antwortversion fest, für die dein Code geschrieben ist. Der Host liefert die JSON-Antwort über pump(). Das Offline-Beispiel zeigt die Ausgabe von GLB und PNG.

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

[Entwicklerhandbuch](docs/guide.md) · [API](docs/api.md) · [Spielvorlage](templates/planet-game/README.md) · [Beispielspiel](examples/game/README.md) · [GLB + PNG](docs/model.md) · [plugin.json](plugin.json)

## Grenzen und Lizenzen

Unter Linux, macOS und Windows getestet. Körper kommen mit Clips zum Gehen, Laufen, Schwimmen und Fliegen. Der Fotorealismus hängt vom Ausgangsmodell und der Beleuchtung ab. Die 30 Ausgangsmodelle stehen unter CC0. Das SDK steht unter Apache-2.0: Damit erstellte Spiele dürfen verkauft werden. Die Website, ihre Szene, Modelle und Bilder dürfen nur nichtkommerziell genutzt werden (PolyForm Noncommercial 1.0.0, CC BY-NC 4.0). Die Artikel und ihre Daten in [paper/](paper) stehen unter CC BY 4.0. Welcher Ordner wozu gehört, steht in [LICENSE](LICENSE); eine kommerzielle Erlaubnis bitte per [Issue](https://github.com/chromealex/AIVERSE-SDK-GENESIS/issues) anfragen. Karten, Daten und Modelle Dritter behalten ihre eigenen Bedingungen: [NOTICE](NOTICE). Die Namen und Logos GENESIS und AIVERSE fallen nicht unter die Lizenz. Der Forschungszweig Virtual Earth wurde aus dem SDK ausgelagert und eingefroren.
