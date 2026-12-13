<picture>
  <source media="(prefers-color-scheme: dark)" srcset="brand/independent-on-dark.svg">
  <img src="brand/independent-on-light.svg" alt="GENESIS for AIVERSE ENGINE" width="520">
</picture>

[English](README.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Deutsch](README.de.md) · [Français](README.fr.md)

# AIVERSE GENESIS SDK

**[Core 2.0 · 资源有限的数字种群可选实验](docs/core20/CONTRACT.md)** · **[Core 2.1](docs/core21/CONTRACT.md)**

**[地球模型验证与化学元素](docs/earth.md)** · **[行星演化与地球对照实验](docs/planet-history.md)**

**[行星与生命的共同演化 · 初始 O₂ 为零](docs/coevolution.md)**

**[行星目录和大气分层](docs/planets.md)** · **[内部器官与能量消耗](docs/physiology.md)**

**[身体结构的演化](docs/origins.md)** · **[同一起始种群在六颗行星上的演化](docs/biosphere.md)** · **[共同祖先对照实验](docs/fauna.md)**

GENESIS 生成带纹理的 GLB 模型和 PNG 渲染图。Origins 模拟身体对称性、摄食方式和附肢数量如何随环境而变化。图库还展示了基于现有植物、动物和穿着衣服的成年人模型生成的变体。

[![身体结构的演化](docs/origins/worlds.png)](docs/origins.md)

[10 种植物 · 10 种动物 · 10 个人物](docs/collection.md) · [树木的程序化生长](docs/growth.md) · [大气成分与自然选择](docs/atmosphere.md) · [0.5 g · 1 g · 2 g](docs/gallery.md) · [C++ API](src/Genesis.h) · [GLB + PNG](docs/model.md)

[![Tree](docs/gallery/tree-1000.png)](docs/gallery.md) | [![Deer](docs/gallery/deer-1000.png)](docs/gallery.md) | [![Human](docs/gallery/human-1000.png)](docs/gallery.md)
:---:|:---:|:---:
4.72 m | 1.66 m | 1.76 m

## 安装

在游戏项目中运行下方命令，将 JSON 配置加入 game.json，然后使用 aiversebuild 重新构建。

```sh
git clone https://github.com/chromealex/AIVERSE-SDK-GENESIS.git plugins/genesis
```

```json
{"plugins":{"genesis":{}}}
```

## 使用

调用 generate 计算形变参数。宿主通过 pump() 返回 JSON。请按离线示例生成 GLB 和 PNG。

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

## 限制与许可

已在 macOS 和 Metal 上测试。仅支持静态姿势。写实度取决于源模型和照明。30 个源模型遵循 CC0。SDK 代码尚未指定许可证。
