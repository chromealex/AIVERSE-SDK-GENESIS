<picture>
  <source media="(prefers-color-scheme: dark)" srcset="brand/independent-on-dark.svg">
  <img src="brand/independent-on-light.svg" alt="GENESIS for AIVERSE ENGINE" width="520">
</picture>

[English](README.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Deutsch](README.de.md) · [Français](README.fr.md)

# AIVERSE GENESIS SDK

Задайте параметры планеты, и мир сам вырастит своих существ: популяции эволюционируют под гравитацию, атмосферу, свет и климат, а GENESIS возвращает рецепты растений и животных.

**[Morphospace 1.0 · Процедурные планы тела и экспорт GLB со скелетом](docs/morphospace-contract.md)**

Прототип этапа 1. Приёмка Q1 не пройдена. См. [критерии качества](docs/morphospace-q1.md).

[Состояние](STATUS.md) · [План](ROADMAP.md)

**[Эволюция планов строения тела](docs/origins.md)** · **[Одна популяция на шести планетах](docs/biosphere.md)** · **[Контроль с общим предком](docs/fauna.md)** · **[Одна планета — готовый набор существ](docs/world.md)** · **[Внутренние органы и энергозатраты](docs/physiology.md)**

GENESIS создаёт текстурированные модели GLB и кадры PNG. В опыте Origins от условий среды зависят симметрия тела, способ питания и число придатков. В галерее также есть варианты готовых моделей растений, животных и одетых взрослых людей.

[![Эволюция планов строения тела](docs/origins/worlds.png)](docs/origins.md)

[10 растений · 10 животных · 10 людей](docs/collection.md) · [Процедурный рост дерева](docs/growth.md) · [Состав атмосферы и отбор](docs/atmosphere.md) · [0.5 g · 1 g · 2 g](docs/gallery.md) · [C++ API](src/Genesis.h) · [GLB + PNG](docs/model.md)

[![Tree](docs/gallery/tree-1000.png)](docs/gallery.md) | [![Deer](docs/gallery/deer-1000.png)](docs/gallery.md) | [![Human](docs/gallery/human-1000.png)](docs/gallery.md)
:---:|:---:|:---:
4.72 m | 1.66 m | 1.76 m

## Установка

Выполните команду в проекте игры. Добавьте блок JSON в game.json и пересоберите проект через aiversebuild.

```sh
# 6 MB, docs/package.md
git clone --depth 1 --filter=blob:none --no-checkout https://github.com/chromealex/AIVERSE-SDK-GENESIS.git plugins/genesis
git -C plugins/genesis show HEAD:tools/package/sdk.txt | git -C plugins/genesis sparse-checkout set --no-cone --stdin
git -C plugins/genesis checkout
```

```json
{"plugins":{"genesis":{}}}
```

## Использование

Вызовите world с параметрами планеты и брифом дизайнера; ключ "schema" закрепляет версию ответа, под которую написан ваш код. Хост передаст JSON через pump(). Для получения GLB и PNG запустите пример офлайн-генерации.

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

[Руководство разработчика](docs/guide.md) · [API](docs/api.md) · [Шаблон игры](templates/planet-game/README.md) · [Пример игры](examples/game/README.md) · [GLB + PNG](docs/model.md) · [plugin.json](plugin.json)

## Ограничения и лицензирование

Проверено на Linux, macOS и Windows. У тел есть клипы ходьбы, бега, плавания и полёта. Фотореализм зависит от исходника и освещения. Все 30 исходных моделей доступны по CC0. SDK распространяется по лицензии Apache-2.0: игры на нём можно продавать. Сайт, его сцену, модели и картинки использовать для заработка нельзя (PolyForm Noncommercial 1.0.0, CC BY-NC 4.0). Статьи и их данные в [paper/](paper) под CC BY 4.0. Что к чему относится, сказано в [LICENSE](LICENSE); за коммерческим разрешением обращайтесь через [issue](https://github.com/chromealex/AIVERSE-SDK-GENESIS/issues). Чужие карты, данные и модели остаются на своих условиях: [NOTICE](NOTICE). Названия и логотипы GENESIS и AIVERSE лицензией не отдаются. Научный трек Virtual Earth выделен из SDK и заморожен.
