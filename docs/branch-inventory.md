# Инвентаризация веток · 14–15 декабря 2026

База: `main` `2c67040e`. Полный бэкап всех 635 ссылок сделан `git bundle --all`
до любых изменений и хранится вне репозитория. Ветки не удалялись.

| Трек | Веток | Состояние | Решение |
|---|---|---|---|
| Этапы 1–47, VE1.x, MOL1, планетарные и химические ветки | ~285 | Старше `main`. Код сквошен в `main` по этапам ROADMAP: 97–99 % строк кода старых SDK-веток (`plugin`, `anatomy`, `tree-growth`, `fauna`, `physiology`, `biosphere`) найдены в `main`. Уникальное в основном `research/` | Не вливать. Научные — в архив исследований |
| Core 2.0 / 2.1 (`core20-*`, `core21-*`) | 51 | После `main`. Хаб `codex/genesis-core21-integration`, ~5,6 тыс. строк `src/Core20*.h`, `src/Core21*.h` | Отложено: 14 конфликтов с Morphospace (CMake, `Plugin.cpp`, README ×9, ROADMAP). Смешаны ECS-популяция и климат/химия |
| Morphospace (`morphospace10-*`, `ms10q-*`) | 206 | После `main`. Хаб `codex/genesis-ms10q-fix-package` `b045fa4c`, модули закреплены по SHA в `research/ms10q-r42-c17/branches.tsv` | Влит хаб `b045fa4c`. Отдельные ветки не вливались, их SHA закреплены в handoff |

## Интеграционная ветка `codex/genesis-sdk-integration`

- `main` + слияние `b045fa4c` (генератор `morphospace/`, `src/Morphospace.h`,
  метод `morphospace`, тесты).
- CTest по умолчанию: 16/16 (с `ecosystem_0/1`, `ecosystem_forms_0/1`) в режимах 0 и 1 (`plugin`, `snapshot`, `q1_control`,
  `q1_events`, `q1_membership`, `q1_negative`, `q1_control_parity`).
- Рантайм экосистемы `src/Ecosystem.h` и метод `ecosystem`: порт популяции
  Core 2.1 `6cfd16a2` без климата и химии, паритет с Core 2.1 побитно
  ([docs/ecosystem.md](ecosystem.md)). Сами `Core20*`/`Core21*` не вливались.
  Геном из восьми генов (`src/Genome.h`) задаёт цену и риски особи и её
  вектор `morphospace/1`; отбор по гравитации и опасности проверяется тестами.
  Ветки `core20-*`/`core21-*` на GitHub отсутствуют; коммиты Core 2.0/2.1
  доступны только как предки `codex/genesis-morphospace10-coordination`.
- Приёмка Q1 вынесена под `-DGENESIS_MORPH_ACCEPTANCE=ON` без изменения порогов.
  Сейчас она не проходит, как и в handoff R4.2: `morphospace_0/1` падают на
  `arthropod` (`unmatched crossing incidence`), `q1_references_0/1` — 2 из 28.

## Разделение научного трека · 14 декабря 2026

- Из SDK удалены 790 файлов научного трека: `research/` (кроме `morphospace10-*`
  и `ms10q-*`), `data/`, научные `docs/`, `examples/`, `tests/` и модули `src/`.
  Методы `earth*`, `chemistry`, `geochemistry`, `elements`, `intelligence`,
  `planetHistory`, `coevolution` и диагностические убраны из плагина.
- Ответы оставшихся методов побайтно совпадают с `b16b160` в режимах 0 и 1.
- Экспорт для репозитория `AIVERSE-GENESIS-research`: git bundle с историей
  (`git filter-repo` от `b16b160`, 58 коммитов), сборка и `plugin_0/1` зелёные.

## Ветки на GitHub · 15 декабря 2026

База: `main` `501c24b0` (= `codex/genesis-sdk-integration`). На GitHub 152 ветки. После этого влит PR 115.
Ветка считается влитой, если её вершина — предок `main` или предок head-коммита
влитого PR (PR вливаются сквошем, поэтому сами коммиты в `main` не попадают).
Все 114 закрытых PR влиты. SHA каждой ветки сохранены до удаления, восстановить
любую можно по SHA или по `refs/pull/<n>/head`.

| Группа | Веток | Решение |
|---|---|---|
| `claude/*` и `codex/genesis-morphospace10-package`, `codex/genesis-ms10q-fix-package`, работа которых уже в `main` (54 по влитым PR, включая PR 115, 6 — предки `main`) | 60 | Удалить |
| `codex/genesis-sdk-integration` | 1 | Оставить: интеграционная ветка, подтягивается до `main` |
| `claude/project-thread-f64ida` (PR 111) | 1 | Оставить: открытый PR |
| `claude/genesis-engine-pin-0b01ff9f` | 1 | Оставить: невлитая попытка поднять пин движка до `0b01ff9f` (без PR) |
| `codex/genesis-*` научного трека (атмосфера, океан, геохимия, происхождение жизни…) и Morphospace (`ms10q-r3/r4/r41/r42-c*`, `morphospace10-coordination`) | 88 | Оставить: не влиты в `main`. `codex/genesis-morphospace10-coordination` хранит коммиты Core 2.0/2.1 как предков. Удалять только после переноса в репозиторий исследований |

Удаление веток через прокси облачной сессии запрещено (403), поэтому их удаляют с Mac
одной командой: `git push origin --delete <ветки>` по списку «Удалить».
