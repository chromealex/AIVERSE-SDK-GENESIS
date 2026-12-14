<picture>
  <source media="(prefers-color-scheme: dark)" srcset="brand/independent-on-dark.svg">
  <img src="brand/independent-on-light.svg" alt="GENESIS for AIVERSE ENGINE" width="520">
</picture>

[English](README.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Deutsch](README.de.md) · [Français](README.fr.md)

# AIVERSE GENESIS SDK

**[Morphospace 1.0 · Процедурные планы тела и экспорт GLB со скелетом](docs/morphospace-contract.md)**

Прототип этапа 1. Приёмка Q1 не пройдена. См. [критерии качества](docs/morphospace-q1.md).

**[Проверка модели на Земле и таблица элементов](docs/earth.md)** · **[Эволюция планеты и контрольные опыты на Земле](docs/planet-history.md)**

**[Совместная эволюция планеты и жизни · старт без O₂](docs/coevolution.md)**

**[Каталог планет и слои атмосферы](docs/planets.md)** · **[Внутренние органы и энергозатраты](docs/physiology.md)**

**[Эволюция планов строения тела](docs/origins.md)** · **[Одна популяция на шести планетах](docs/biosphere.md)** · **[Контроль с общим предком](docs/fauna.md)** · **[Одна планета — готовый набор существ](docs/world.md)**

GENESIS создаёт текстурированные модели GLB и кадры PNG. В опыте Origins от условий среды зависят симметрия тела, способ питания и число придатков. В галерее также есть варианты готовых моделей растений, животных и одетых взрослых людей.

[![Эволюция планов строения тела](docs/origins/worlds.png)](docs/origins.md)

[10 растений · 10 животных · 10 людей](docs/collection.md) · [Процедурный рост дерева](docs/growth.md) · [Состав атмосферы и отбор](docs/atmosphere.md) · [0.5 g · 1 g · 2 g](docs/gallery.md) · [C++ API](src/Genesis.h) · [GLB + PNG](docs/model.md)

[![Tree](docs/gallery/tree-1000.png)](docs/gallery.md) | [![Deer](docs/gallery/deer-1000.png)](docs/gallery.md) | [![Human](docs/gallery/human-1000.png)](docs/gallery.md)
:---:|:---:|:---:
4.72 m | 1.66 m | 1.76 m

## Установка

Выполните команду в проекте игры. Добавьте блок JSON в game.json и пересоберите проект через aiversebuild.

```sh
git clone https://github.com/chromealex/AIVERSE-SDK-GENESIS.git plugins/genesis
```

```json
{"plugins":{"genesis":{}}}
```

## Использование

Вызовите generate для расчёта параметров деформации. Хост передаст JSON через pump(). Для получения GLB и PNG запустите пример офлайн-генерации.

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

## Ограничения и лицензирование

Проверено на macOS с Metal. Только статичные позы. Фотореализм зависит от исходника и освещения. Все 30 исходных моделей доступны по CC0. Лицензия на код SDK пока не выбрана.
