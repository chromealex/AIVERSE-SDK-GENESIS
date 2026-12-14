<picture>
  <source media="(prefers-color-scheme: dark)" srcset="brand/independent-on-dark.svg">
  <img src="brand/independent-on-light.svg" alt="GENESIS for AIVERSE ENGINE" width="520">
</picture>

[English](README.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Deutsch](README.de.md) · [Français](README.fr.md)

# AIVERSE GENESIS SDK

**[Morphospace 1.0 · Planos corporais procedurais e exportação GLB com esqueleto](docs/morphospace-contract.md)**

Protótipo da etapa 1. A aprovação Q1 continua pendente. Consulte os [critérios de qualidade](docs/morphospace-q1.md).

**[Validação do modelo na Terra e elementos químicos](docs/earth.md)** · **[Evolução planetária e experimentos de controle na Terra](docs/planet-history.md)**

**[Evolução conjunta do planeta e da vida · início sem O₂](docs/coevolution.md)**

**[Catálogo de planetas e camadas atmosféricas](docs/planets.md)** · **[Órgãos internos e gasto de energia](docs/physiology.md)**

**[Evolução dos planos corporais](docs/origins.md)** · **[Uma população inicial em seis planetas](docs/biosphere.md)** · **[Controle com ancestral comum](docs/fauna.md)** · **[Um planeta, um conjunto pronto de criaturas](docs/world.md)**

O GENESIS gera modelos GLB com texturas e imagens PNG. O experimento Origins simula como a simetria, a alimentação e o número de apêndices variam conforme o ambiente. A galeria também inclui variantes de modelos de plantas, animais e adultos vestidos.

[![Evolução dos planos corporais](docs/origins/worlds.png)](docs/origins.md)

[10 plantas · 10 animais · 10 pessoas](docs/collection.md) · [Crescimento procedural de árvores](docs/growth.md) · [Atmosfera e seleção](docs/atmosphere.md) · [0.5 g · 1 g · 2 g](docs/gallery.md) · [C++ API](src/Genesis.h) · [GLB + PNG](docs/model.md)

[![Tree](docs/gallery/tree-1000.png)](docs/gallery.md) | [![Deer](docs/gallery/deer-1000.png)](docs/gallery.md) | [![Human](docs/gallery/human-1000.png)](docs/gallery.md)
:---:|:---:|:---:
4.72 m | 1.66 m | 1.76 m

## Instalação

Execute o comando no projeto do jogo. Adicione o bloco JSON ao game.json e recompile com aiversebuild.

```sh
git clone https://github.com/chromealex/AIVERSE-SDK-GENESIS.git plugins/genesis
```

```json
{"plugins":{"genesis":{}}}
```

## Uso

Chame generate para calcular os parâmetros de deformação. O motor entrega a resposta JSON por pump(). Para obter GLB e PNG, siga o exemplo de geração offline.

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

## Limites e licenças

Testado no macOS com Metal. Somente poses estáticas. O fotorrealismo depende do modelo original e da iluminação. Os 30 modelos de origem são CC0. A licença do código do SDK ainda não foi definida.
