<picture>
  <source media="(prefers-color-scheme: dark)" srcset="brand/independent-on-dark.svg">
  <img src="brand/independent-on-light.svg" alt="GENESIS for AIVERSE ENGINE" width="520">
</picture>

[English](README.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Deutsch](README.de.md) · [Français](README.fr.md)

# AIVERSE GENESIS SDK

Defina os parâmetros de um planeta e o mundo faz crescer as próprias criaturas: as populações evoluem sob gravidade, ar, luz e clima, e o GENESIS devolve receitas de plantas e animais.

**[Morphospace 1.0 · Planos corporais procedurais e exportação GLB com esqueleto](docs/morphospace-contract.md)**

Protótipo da etapa 1. A aprovação Q1 continua pendente. Consulte os [critérios de qualidade](docs/morphospace-q1.md).

[Status](STATUS.md) · [Roteiro](ROADMAP.md)

**[Evolução dos planos corporais](docs/origins.md)** · **[Uma população inicial em seis planetas](docs/biosphere.md)** · **[Controle com ancestral comum](docs/fauna.md)** · **[Um planeta, um conjunto pronto de criaturas](docs/world.md)** · **[Órgãos internos e gasto de energia](docs/physiology.md)**

O GENESIS gera modelos GLB com texturas e imagens PNG. O experimento Origins simula como a simetria, a alimentação e o número de apêndices variam conforme o ambiente. A galeria também inclui variantes de modelos de plantas, animais e adultos vestidos.

[![Evolução dos planos corporais](docs/origins/worlds.png)](docs/origins.md)

[10 plantas · 10 animais · 10 pessoas](docs/collection.md) · [Crescimento procedural de árvores](docs/growth.md) · [Atmosfera e seleção](docs/atmosphere.md) · [0.5 g · 1 g · 2 g](docs/gallery.md) · [C++ API](src/Genesis.h) · [GLB + PNG](docs/model.md)

[![Tree](docs/gallery/tree-1000.png)](docs/gallery.md) | [![Deer](docs/gallery/deer-1000.png)](docs/gallery.md) | [![Human](docs/gallery/human-1000.png)](docs/gallery.md)
:---:|:---:|:---:
4.72 m | 1.66 m | 1.76 m

## Instalação

Execute o comando no projeto do jogo. Adicione o bloco JSON ao game.json e recompile com aiversebuild.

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

Chame world com os parâmetros do planeta e um briefing de design; a chave "schema" fixa a versão da resposta para a qual seu código foi escrito. O motor entrega a resposta JSON por pump(). Para obter GLB e PNG, siga o exemplo de geração offline.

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

[Guia do desenvolvedor](docs/guide.md) · [API](docs/api.md) · [Modelo de jogo](templates/planet-game/README.md) · [Jogo de exemplo](examples/game/README.md) · [GLB + PNG](docs/model.md) · [plugin.json](plugin.json)

## Limites e licenças

Testado no Linux, macOS e Windows. Os corpos vêm com clipes de andar, correr, nadar e voar. O fotorrealismo depende do modelo original e da iluminação. Os 30 modelos de origem são CC0. O SDK é distribuído sob a licença Apache-2.0: você pode vender jogos feitos com ele. O site, sua cena, seus modelos e imagens são apenas para uso não comercial (PolyForm Noncommercial 1.0.0, CC BY-NC 4.0). Os artigos e seus dados em [paper/](paper) estão sob CC BY 4.0. [LICENSE](LICENSE) diz qual pasta é qual; para uma permissão comercial, abra uma [issue](https://github.com/chromealex/AIVERSE-SDK-GENESIS/issues). Mapas, dados e modelos de terceiros mantêm suas próprias condições: [NOTICE](NOTICE). A licença não abrange os nomes e logotipos GENESIS e AIVERSE. A linha de pesquisa Virtual Earth foi separada do SDK e congelada.
