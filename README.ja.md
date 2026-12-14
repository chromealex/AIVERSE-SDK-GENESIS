<picture>
  <source media="(prefers-color-scheme: dark)" srcset="brand/independent-on-dark.svg">
  <img src="brand/independent-on-light.svg" alt="GENESIS for AIVERSE ENGINE" width="520">
</picture>

[English](README.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Deutsch](README.de.md) · [Français](README.fr.md)

# AIVERSE GENESIS SDK

**[Morphospace 1.0 · 体の構造の手続き型生成と骨格付き GLB 出力](docs/morphospace-contract.md)**

第1段階の試作版です。Q1 の受け入れ試験は未完了です。[品質基準](docs/morphospace-q1.md)をご覧ください。

**[地球でのモデル検証と化学元素](docs/earth.md)** · **[惑星の進化と地球の対照実験](docs/planet-history.md)**

**[惑星と生命の共進化 · 初期の O₂ はゼロ](docs/coevolution.md)**

**[惑星カタログと大気層](docs/planets.md)** · **[内臓とエネルギー消費](docs/physiology.md)**

**[体の構造の進化](docs/origins.md)** · **[同じ初期集団を六つの惑星で比較](docs/biosphere.md)** · **[共通祖先を使った対照実験](docs/fauna.md)** · **[惑星パラメータから生き物一式へ](docs/world.md)**

GENESIS はテクスチャ付きの GLB モデルと PNG 画像を生成します。Origins では環境に応じて体の対称性、栄養の取り方、付属肢の数が変化します。ギャラリーには既存の植物、動物、衣服を着た成人のモデルから作成した例もあります。

[![体の構造の進化](docs/origins/worlds.png)](docs/origins.md)

[植物 10 点 · 動物 10 点 · 人物 10 点](docs/collection.md) · [樹木の手続き型生成](docs/growth.md) · [大気組成と自然選択](docs/atmosphere.md) · [0.5 g · 1 g · 2 g](docs/gallery.md) · [C++ API](src/Genesis.h) · [GLB + PNG](docs/model.md)

[![Tree](docs/gallery/tree-1000.png)](docs/gallery.md) | [![Deer](docs/gallery/deer-1000.png)](docs/gallery.md) | [![Human](docs/gallery/human-1000.png)](docs/gallery.md)
:---:|:---:|:---:
4.72 m | 1.66 m | 1.76 m

## インストール

ゲームプロジェクト内で次のコマンドを実行し、JSON を game.json に追加して aiversebuild で再ビルドします。

```sh
git clone https://github.com/chromealex/AIVERSE-SDK-GENESIS.git plugins/genesis
```

```json
{"plugins":{"genesis":{}}}
```

## 使い方

generate で変形パラメータを計算します。ホストは pump() を通して JSON を返します。GLB と PNG の生成にはオフラインの例を参照してください。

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

## 制限とライセンス

macOS と Metal で検証済みです。静止ポーズのみ対応します。写実性は元のモデルと照明に依存します。元のモデル 30 点は CC0 です。SDK コードのライセンスは未定です。
