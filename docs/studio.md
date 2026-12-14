# GENESIS в AIVERSE Studio

Агент Studio работает только через MCP-инструменты `aiverse` (сервер `aiversemcp`). Манифест рантайм-плагина (`plugin.json` в корне) не может объявить MCP-инструмент, поэтому метод [`world`](world.md) доступен агенту через отдельный Studio-плагин `genesis` с ABI `aiverse-studio-plugin-1`. Studio загружает его нативный модуль при старте и регистрирует операции модуля как свои: агент видит их рядом с остальными инструментами и вызывает без оболочки и Python.

Модуль `studio/GenesisStudio.cpp` содержит сам рантайм GENESIS (все `src/*.cpp`, режим с фиксированной точкой) и собственную копию мостика плагинов движка. `world` вызывается внутри процесса тем же путём, что и в игре: `plugins::configureGame`, `plugins::call("genesis","world",…)`, `plugins::pump()`. Наружу экспортируется только `aiverseStudioPluginV1`, остальные символы скрыты, поэтому модуль не конфликтует с движком внутри Studio.

## Операции

| Операция | Параметры | Ответ |
|---|---|---|
| `genesis_world` | запрос `world`: `preset`, ключи планеты, `generations`, `seed`, `style`, `budgetMs`, `creatures`; плюс `summary` | ответ `world` как есть; с `"summary":true` у каждого существа удалено поле `recipe`, остальные поля сохранены |
| `genesis_world_options` | нет | пресеты, стили, роли и планы тела, уровни `scary`, диапазоны параметров планеты и лимиты запроса |

`summary` модуль снимает сам и передаёт `world` остальной запрос без изменений (повторно сериализованным). Ошибка запроса возвращается текстом ошибки рантайма, например `Unknown biosphere preset`. Операции, как и у всех плагинов этого ABI, требуют открытого проекта. Полная JSON-схема параметров и описание, которого агенту достаточно без навыка, отдаются модулем при загрузке (`op == ""`). Как превращать описание дизайнера в запрос и что сообщать в ответ, описано в навыке [`skills/genesis-world`](../skills/genesis-world/SKILL.md).

Пример запроса для «хищник, 4 ноги, не страшный, 2 вида, до 1,5 м»:

```json
{"preset":"earth","creatures":[{"role":"predator","count":2,"legs":4,"scary":"low","maxSizeMm":1500}],"summary":true}
```

GLB модуль не запекает: это по-прежнему делает [`examples/world.py`](world.md) с нативным примером `specimens0`.

## Сборка и проверка

```sh
cmake -S . -B "$BUILD_ROOT/native" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT/native" --target genesis_studio studio_check
ctest --test-dir "$BUILD_ROOT/native" -R studio --output-on-failure
```

Цель `genesis_studio` собирает модуль (`genesis_studio.so`, `.dylib` или `.dll`). Цель `package_studio` (её запускает и `studio_check`) складывает готовый пакет для текущей платформы в `$BUILD_ROOT/native/studio-package/genesis/`: модуль и `plugin.json`, где в `entry.native` оставлена только эта платформа, а в `files` записан настоящий SHA-256. Шаблон манифеста `studio/plugin.json` перечисляет все платформы с нулевыми хешами-заполнителями; сам по себе он не устанавливается. Тот же шаг вручную:

```sh
cmake -DMANIFEST=studio/plugin.json -DMODULE="$BUILD_ROOT/native/genesis_studio.so" \
  -DTARGET=linux-x86_64 -DOUT="$BUILD_ROOT/studio-package" -P studio/package.cmake
```

Тест `studio_plugin` (`tests/Studio.cpp`) загружает модуль через `dlopen`, как загрузчик Studio, и проверяет список операций (имена с префиксом `genesis_`, объектные схемы), `genesis_world_options`, ответ на `{"preset":"earth"}` и на тот же запрос с `summary` (JSON разбирается, `experiment` равен `world`, поля `recipe` нет, повтор даёт тот же ответ) и ошибки на неверные запросы. От номера схемы ответа и полей `design` тест не зависит. Тест `studio_package` (`tests/studio_package.py`) проверяет собранный пакет правилами Plugin Manager движка (`tools/studio-plugins/manager.py`) и сверяет хеш модуля.

## Установка

Studio ищет плагины в `~/.aiverse/StudioPlugins/<id>/` (Windows: `%LOCALAPPDATA%\AIVERSE\StudioPlugins\<id>\`). Пакет GENESIS — папка `genesis/` с `plugin.json` и модулем.

Плагин `trusted` с нативным кодом штатно устанавливается только из каталога AIVERSE-PACKAGES (Plugin Manager просит подтверждение) или в режиме Dev mode, где Studio явно предупреждает о полном доступе. Dev mode в Studio 4.x ещё не готов (этап P5 в `docs/handoff/studio-html5/plugin-extensions.md` движка). Пока его нет, для разработки собранную папку копируют вручную:

```sh
mkdir -p ~/.aiverse/StudioPlugins
cp -R "$BUILD_ROOT/native/studio-package/genesis" ~/.aiverse/StudioPlugins/
```

Это то же, что сделал бы Dev mode, только без предупреждения: модуль получает полный доступ к процессу Studio. Копируйте только то, что собрали сами. Нативный код загружается при старте, поэтому после установки, обновления или отключения перезапустите Studio. Загрузчик сверяет SHA-256 модуля с `files`; при несовпадении плагин остаётся выключенным с причиной в Plugin Manager. `AIVERSE_STUDIO_SAFE_MODE=1` запускает Studio без плагинов.

Для каталога пакет собирают отдельно для каждой платформы (`target` сборки — `linux-x86_64`, `darwin-arm64`, `windows-amd64` и т. д.) и упаковывают папку `genesis/` в zip.

## Ограничения

Вызов синхронный: Studio ждёт окончания расчёта. Чтобы агент не ждал долго, ограничивайте время через `budgetMs` или число поколений. Запрос `world` после удаления `summary` должен укладываться в 4096 байт, а параметры планеты без ключей дизайнера — в 1024. Модуль собран только в режиме с фиксированной точкой; режим с плавающей точкой даёт тот же статус и поколения, но младшие разряды чисел могут отличаться (см. [`world`](world.md)). Планы тела и прочие ограничения — те же, что у метода `world`.
