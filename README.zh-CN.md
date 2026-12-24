<picture>
  <source media="(prefers-color-scheme: dark)" srcset="brand/independent-on-dark.svg">
  <img src="brand/independent-on-light.svg" alt="GENESIS for AIVERSE ENGINE" width="520">
</picture>

[English](README.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Deutsch](README.de.md) · [Français](README.fr.md)

# AIVERSE GENESIS SDK

设定行星参数，世界就会自己长出生物：种群在重力、大气、光照和气候下演化，GENESIS 返回植物和动物的配方。

**[Morphospace 1.0 · 程序化身体结构与带骨骼的 GLB 导出](docs/morphospace-contract.md)**

第一阶段原型。尚未通过 Q1 验收。参见[质量标准](docs/morphospace-q1.md)。

[状态](STATUS.md) · [路线图](ROADMAP.md)

**[身体结构的演化](docs/origins.md)** · **[同一起始种群在六颗行星上的演化](docs/biosphere.md)** · **[共同祖先对照实验](docs/fauna.md)** · **[一组行星参数，一套现成生物](docs/world.md)** · **[内部器官与能量消耗](docs/physiology.md)**

GENESIS 生成带纹理的 GLB 模型和 PNG 渲染图。Origins 模拟身体对称性、摄食方式和附肢数量如何随环境而变化。图库还展示了基于现有植物、动物和穿着衣服的成年人模型生成的变体。

[![身体结构的演化](docs/origins/worlds.png)](docs/origins.md)

[10 种植物 · 10 种动物 · 10 个人物](docs/collection.md) · [树木的程序化生长](docs/growth.md) · [大气成分与自然选择](docs/atmosphere.md) · [0.5 g · 1 g · 2 g](docs/gallery.md) · [C++ API](src/Genesis.h) · [GLB + PNG](docs/model.md)

[![Tree](docs/gallery/tree-1000.png)](docs/gallery.md) | [![Deer](docs/gallery/deer-1000.png)](docs/gallery.md) | [![Human](docs/gallery/human-1000.png)](docs/gallery.md)
:---:|:---:|:---:
4.72 m | 1.66 m | 1.76 m

## 安装

在游戏项目中运行下方命令，将 JSON 配置加入 game.json，然后使用 aiversebuild 重新构建。

```sh
# 6 MB, docs/package.md
git clone --depth 1 --filter=blob:none --no-checkout https://github.com/chromealex/AIVERSE-SDK-GENESIS.git plugins/genesis
git -C plugins/genesis show HEAD:tools/package/sdk.txt | git -C plugins/genesis sparse-checkout set --no-cone --stdin
git -C plugins/genesis checkout
```

```json
{"plugins":{"genesis":{}}}
```

## 使用

用行星参数和设计简报调用 world；加上 "schema" 可固定代码所依赖的响应版本。宿主通过 pump() 返回 JSON。请按离线示例生成 GLB 和 PNG。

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

[开发者指南](docs/guide.md) · [API](docs/api.md) · [游戏模板](templates/planet-game/README.md) · [示例游戏](examples/game/README.md) · [GLB + PNG](docs/model.md) · [plugin.json](plugin.json)

## 限制与许可

已在 Linux、macOS 和 Windows 上测试。身体带有行走、奔跑、游泳和飞行动画。写实度取决于源模型和照明。30 个源模型遵循 CC0。SDK 采用 Apache-2.0 许可证，用它制作的游戏可以出售。网站及其场景、模型和图片仅限非商业用途（PolyForm Noncommercial 1.0.0、CC BY-NC 4.0）。[paper/](paper) 中的论文及其数据采用 CC BY 4.0。各文件夹的归属见 [LICENSE](LICENSE)；如需商业许可，请提交 [issue](https://github.com/chromealex/AIVERSE-SDK-GENESIS/issues)。第三方的地图、数据和模型保留各自的条款（[NOTICE](NOTICE)）。许可证不包括 GENESIS 和 AIVERSE 的名称与标志。Virtual Earth 科研方向已从 SDK 中拆分并冻结。
