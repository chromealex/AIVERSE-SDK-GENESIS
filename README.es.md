<picture>
  <source media="(prefers-color-scheme: dark)" srcset="brand/independent-on-dark.svg">
  <img src="brand/independent-on-light.svg" alt="GENESIS for AIVERSE ENGINE" width="520">
</picture>

[English](README.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Deutsch](README.de.md) · [Français](README.fr.md)

# AIVERSE GENESIS SDK

Define los parámetros de un planeta y el mundo hace crecer sus propias criaturas: las poblaciones evolucionan con la gravedad, el aire, la luz y el clima, y GENESIS devuelve recetas de plantas y animales.

**[Morphospace 1.0 · Planes corporales procedurales y exportación GLB con esqueleto](docs/morphospace-contract.md)**

Prototipo de la etapa 1. La aceptación Q1 sigue pendiente. Consulta los [criterios de calidad](docs/morphospace-q1.md).

[Estado](STATUS.md) · [Hoja de ruta](ROADMAP.md)

**[Evolución de planes corporales](docs/origins.md)** · **[Seis planetas y una población inicial](docs/biosphere.md)** · **[Control con un antepasado común](docs/fauna.md)** · **[Un planeta, un conjunto listo de criaturas](docs/world.md)** · **[Órganos internos y gasto energético](docs/physiology.md)**

GENESIS genera modelos GLB con texturas e imágenes PNG. Origins simula cómo varían la simetría, la alimentación y el número de apéndices según el entorno. La galería también incluye variantes de modelos de plantas, animales y adultos vestidos.

[![Evolución de planes corporales](docs/origins/worlds.png)](docs/origins.md)

[10 plantas · 10 animales · 10 personas](docs/collection.md) · [Crecimiento procedural de árboles](docs/growth.md) · [Atmósfera y selección](docs/atmosphere.md) · [0.5 g · 1 g · 2 g](docs/gallery.md) · [C++ API](src/Genesis.h) · [GLB + PNG](docs/model.md)

[![Tree](docs/gallery/tree-1000.png)](docs/gallery.md) | [![Deer](docs/gallery/deer-1000.png)](docs/gallery.md) | [![Human](docs/gallery/human-1000.png)](docs/gallery.md)
:---:|:---:|:---:
4.72 m | 1.66 m | 1.76 m

## Instalación

Ejecuta el comando desde el proyecto del juego. Añade el bloque JSON a game.json y vuelve a compilar con aiversebuild.

```sh
# 6 MB, docs/package.md
git clone --depth 1 --filter=blob:none --no-checkout https://github.com/chromealex/AIVERSE-SDK-GENESIS.git plugins/genesis
git -C plugins/genesis show HEAD:tools/package/sdk.txt | git -C plugins/genesis sparse-checkout set --no-cone --stdin
git -C plugins/genesis checkout
```

```json
{"plugins":{"genesis":{}}}
```

## Uso

Llama a world con los parámetros del planeta y un brief de diseño; la clave "schema" fija la versión de respuesta para la que escribiste tu código. El motor entrega la respuesta JSON mediante pump(). Para obtener GLB y PNG, sigue el ejemplo sin conexión.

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

[Guía para desarrolladores](docs/guide.md) · [API](docs/api.md) · [Plantilla de juego](templates/planet-game/README.md) · [Juego de ejemplo](examples/game/README.md) · [GLB + PNG](docs/model.md) · [plugin.json](plugin.json)

## Límites y licencias

Probado en Linux, macOS y Windows. Los cuerpos incluyen clips de caminar, correr, nadar y volar. El fotorrealismo depende del original y de la iluminación. Los 30 modelos originales son CC0. El SDK se distribuye bajo la licencia Apache-2.0: puedes vender juegos hechos con él. El sitio, su escena, sus modelos e imágenes son solo para uso no comercial (PolyForm Noncommercial 1.0.0, CC BY-NC 4.0). Los artículos y sus datos en [paper/](paper) están bajo CC BY 4.0. [LICENSE](LICENSE) indica qué carpeta es cuál; para un permiso comercial, abre un [issue](https://github.com/chromealex/AIVERSE-SDK-GENESIS/issues). Los mapas, datos y modelos de terceros conservan sus propias condiciones: [NOTICE](NOTICE). La licencia no incluye los nombres ni los logotipos GENESIS y AIVERSE. La línea de investigación Virtual Earth se separó del SDK y está congelada.
