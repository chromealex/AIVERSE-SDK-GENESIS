# GENESIS SDK · передача работы

## 14 декабря 2026 · передача другому агенту · R4.2 остановлен

[Полный handoff с результатами, командами и ограничениями](../research/ms10q-r42-c17/HANDOFF.md)
и [ветки с точными SHA](../research/ms10q-r42-c17/branches.tsv).
Подтверждены 102 из 109 соединений, семь неопределённы. Пять проб
остановлены при проверке контактов, одна на лимите дерева. Экспортов
0/6. Целевой CTest 4/5, штатный прогон прерван. Приёмка не пройдена.
Мониторинг отключён. Этап 1 открыт, H1 закрыт, этапы 2+ не согласованы.

## R4.2 · C17

Verify certificates for unresolved parent contacts and retain all R4.1 controls. No admission without strict overlap. See research/ms10q-r42-c17/PROTOCOL.md. H1 closed.

## R4.1 · C17

Compare frozen adaptive contact proof with R4 in a separate package on six original probes and 109 links. See research/ms10q-r41-c17/PROTOCOL.md. H1 closed.

## R4 · C17

Isolate adaptive SDF after C23 freeze. At each stage including partial work commit a separate HANDOFF.md with code SHA, checks, failures and next step. Audit all outgoing history then push only the integration branch and verify origin SHA. Unsafe history blocks transfer. See research/ms10q-r4-c17/PROTOCOL.md. H1 closed.

## R3 / S1.1 · C17

Compare three section validators on identical exports, separately from candidate seam geometry. See research/ms10q-r3-c17/PROTOCOL.md. H1 closed.

## S1 · С17

Раздельный контроль измерений после заморозки С4. Предрегистрация research/ms10q-sections-c17/PROTOCOL.md. Генератор R2 сохраняется. H1 закрыт.

## R2 · С17

База 858c9e01. Передача E2 928f3211, 12046 допусков, 7 экспортов на 182 середины. R1 в полном повторе. Критерии R2 в research/ms10q-r2-c17/PROTOCOL.md. H1 закрыт.

## R1 · 14 декабря 2026 · С17

E1 a6201108, передача 1c583c49. Принята 1 из 14 форм, CTest 10/15, по 46 отказов толщины на seed. R1 в работе по research/ms10q-repair-c17/PROTOCOL.md. Сетка и пороги сохранены. H1 закрыт.

## Q1 · E1 · 14 декабря 2026 · согласовано до реализации

Владелец разрешил дискретное появление и исчезновение частей.
[Поправка E1](morphospace-q1.md). Описание С25 в `83dcf049`,
`research/ms10q-fix-transitions/DESIGN.md`. Чистая база `8666103b`.
Старый путь оставлен для сравнения. В исходной проверке толщины отказали
378 и 388 из 5455 точек соответственно. В предыдущем полном пакете
`7a14478c` пройдены 8/13 CTest и одна из 14 форм. Результатов V2 ещё нет.
С17 ведёт fix-package, С7/23/21 продолжают multi-ветки. Другие владельцы
используют `codex/genesis-ms10q-events-<owner>`. Изменения плана версионировать.
Не ослаблять Q1. Единственный просмотр владельца запрещён до полной приёмки
технических требований. Этапы 2+ закрыты.

- С1 `wood`
- С2 `thin`
- С3 `texture`
- С4 `detail`
- С5 `pbr`
- С6 `stations`
- С7 `joints`
- С8 `uv`
- С9 `smooth`
- С10 `pbrcheck`
- С11 `budget`
- С12 `contacts`
- С13 `blind`
- С14 `baseline`
- С15 `negative`
- С16 `report`
- С17 `package`
- С18 `identity`
- С19 `animals`
- С20 `plants`
- С21 `replay`
- С22 `rig`
- С23 `mesh`
- С24 `geometry`
- С25 `transitions`

## Q1 · 14 декабря · до новой реализации

Чистый пакет до изменений `bf80cebe`, 7/7 CTest только старого среза.
[Пороговые значения](morphospace-q1.md) и [отчёт](morphospace.md).
Ветки `codex/genesis-ms10q-<owner>`. Интеграция С17, независимая проверка С13.
Прежние листы исключены. Пока Q1 не принят, не показывать владельцу изображения
или ссылки на них. Только один просмотр итогового набора. Существенная смена
геометрии после просмотра требует другого человека. Запуск этапов 2–6 запрещён.

- С1 `botany` — Ботанические детали
- С2 `leaf` — Тонкие части
- С3 `texture` — Текстуры
- С4 `detail` — Проверка деталей
- С5 `pbr` — Материалы
- С6 `frames` — Сечения
- С7 `joints` — Соединения
- С8 `uv` — Координаты материалов
- С9 `smooth` — Метрики гладкости
- С10 `pbrcheck` — Независимый аудит материалов
- С11 `budget` — Производительность
- С12 `contacts` — Сложные контакты
- С13 `blind` — Независимая приёмка
- С14 `baseline` — Базовая линия
- С15 `negative` — Отрицательные примеры
- С16 `report` — Рендер и отчёт
- С17 `package` — Интеграция
- С18 `traits` — Схема покровов
- С19 `animals` — Планы животных
- С20 `plants` — Планы растений
- С21 `replay` — Воспроизводимость
- С22 `rig` — Скин
- С23 `mesh` — Поверхность
- С24 `geometry` — Геометрическая приёмка
- С25 `glb` — Экспорт и переходы

## Morphospace 1.0 · старт 13 декабря 2026

**Активен только этап 1.** [План](../ROADMAP.md). База исследовательского стенда
`6cfd16a2b30020a27e904a5f61bdec56bdb5e48b`. Ветка координации
`codex/genesis-morphospace10-coordination`. Движок и порядок проверки в
[AGENTS.md](../AGENTS.md). Сборка вне checkout в BUILD_ROOT.
Старые эксперименты остаются справочными. Открытые пункты 23–57 приостановлены.
До согласования не начинать физические ограничения и новые калибровки.

### Уточнение приёмки и поставки

- Стенд С17 `ea8f9de2` содержит `docs/morphospace-contract.md`,
  `morphospace/schema.json`, `morphospace/traits.py` и 14 GLB режима 0.
  Снимок ECS создаётся в C++, построение формы выполняется офлайн в Python.
  На этапе 6 обязателен полный генератор C++ в плагине без Python в игре и Studio.
  GLB должен побайтово совпасть с Python в обоих режимах. Контракт С17 и схема
  С18 переносимы по замыслу, не допускается зависимость семантики от NumPy.
  Сейчас фиксируем переносимый контракт и эталоны. Этапы 2–6 на согласовании. Не запускать их без одобрения.
- С13 и С16 готовят отдельную слепую проверку человеком. До ответов скрыть
  ключ, подписи и результаты модели. Фиксировать версию, порядок, хеши, ответы
  и пропуски. Оценки человека и модели раздельны. Ожидаем ответы владельца.
  Класс засчитывается только при верном ответе и владельца, и С13. Нужны
  14/14. До фиксации обоих ответов не раскрывать ключи. Протокол H1 и бланк
  формирует С13 в `research/morphospace10-validation/` ветки
  `codex/genesis-morphospace10-validation`.
- Предложение от 14 декабря в ROADMAP разделяет условия, допущение пользователя
  о появлении жизни и условные распределения форм. Этап 3 строит историю среды,
  этап 4 проверяет бюджет до первой формы, этап 5 проверяет Землю без подсказок.
  Бюджет 100 мс по p95 предложен для согласования. Замеров и теста ещё нет.
- Стенд `codex/genesis-morphospace10-integration` содержит историю Core.
  Для поставки использовать `codex/genesis-morphospace10-delivery` от
  `447cb6b9` и выборочный перенос в `codex/genesis-morphospace10-package`.
  Не переносить Core, его журналы, цели сборки и зависимости. Проверить diff,
  сборку и CTest обоих режимов на отделённой версии. Никакого слияния в main
  до согласования. Наличие GLB на стенде не подтверждает поставку.

### Порядок работы и границы

Ветки `codex/genesis-morphospace10-<owner>` и передачи
`research/morphospace10-<owner>/HANDOFF.md`. С17 публикует интерфейсы в
`docs/morphospace-contract.md`, С18 фиксирует схему признаков. С1–12, С14 и С15
поставляют по одному вектору данных в `morphospace/references/<owner>.json`
и проверки. Имена эталонов не участвуют в выборе геометрии. С16 ведёт
`docs/morphospace.md`. С17 собирает пакет и записывает SHA включённых модулей.
С13 независимо проверяет результат. Только координатор обновляет эту передачу
и план. Не сливать в main и не публиковать.

| С | owner | Задание |
|---|---|---|
| 1 | `tree` | Дерево. Ствол, ярусы ветвей, крона и листья. Проверь изменение порядка ветвления. |
| 2 | `grass` | Трава. Кустящийся злак с узкими гибкими листьями и разной высотой побегов. |
| 3 | `shrub` | Кустарник. Несколько одревесневших осей от основания, габитус и ветвление. |
| 4 | `fern` | Папоротник. Розетка, оси вай и повторное деление пластинки. |
| 5 | `cactus` | Кактусоподобное. Суккулентные ребристые стебли, боковые побеги, редуцированные листья. |
| 6 | `fish` | Рыба. Осевой профиль, хвост, парные и непарные плавники, голова. |
| 7 | `quadruped` | Четвероногое. Плечевой и тазовый пояс, четыре суставные опоры, шея и голова. |
| 8 | `bird` | Птица. Крылья, хвостовой веер, клюв, две ноги, перьевой покров. |
| 9 | `arthropod` | Членистоногое. Экзоскелет, сегменты, сочленённые придатки и усики. |
| 10 | `biped` | Двуногий гуманоид. Вертикальная ось, таз, кисти и стопы. Нейтральная непрозрачная одежда, без наготы. |
| 11 | `serpent` | Змееподобное. Удлинённая гибкая ось, отсутствие конечностей, сужение к хвосту. |
| 12 | `medusa` | Медузообразное. Радиальная симметрия, купол и венец щупалец. |
| 13 | `validation` | Независимая приёмка. До просмотра результатов зарегистрируй проверку распознавания всех 14 вслепую по перемешанным кадрам без меток, проверку утечек и независимый повтор SDK. Фиксируй ответы, ошибки и неопределённые оценки. Не выдавай самооценку за внешнее исследование. Не изменяй генератор. |
| 14 | `cephalopod` | Головоногое. Мантия, голова, глаза и венец из восьми рук. |
| 15 | `hexapod` | Шестиконечное наземное. Три пары опор под массивным телом, отличать от членистоногого. |
| 16 | `render` | Рендеры и отчёт. Подготовь воспроизводимый захват через AIVERSE Renderer3D и PRISMA. Зафиксируй ракурсы, свет, активные эффекты. Реальные кадры 14 форм и переходов, слепой набор С13. Ты владелец docs/morphospace.md и docs/morphospace/ с таблицей схемы С18, проверками, допущениями и ограничениями. |
| 17 | `integration` | Интеграция SDK. Веди общую ветку интеграции. Сразу опубликуй docs/morphospace-contract.md с точками входа компонентов и протоколом взаимодействия, согласуй с С18. Владеешь общим кодом плагина, CMake, ECS, запуском, девятью README и последующим статусом delivery. Сверяй ветки по SHA, включай только нужные файлы. Подключи генератор и тесты в пакет, прогони CTest обоих режимов, передай С13/16/21 реальные результаты. ROADMAP и docs/handoff.md оставь координатору. |
| 18 | `traits` | Схема признаков. Срочно выпусти общий версионированный контракт в morphospace/traits.py и morphospace/schema.json. Единицы, диапазоны, валидация, seed, симметрия, сегменты, оси, покровы, сенсоры, произвольные придатки, ветвление и листья. Согласуй с С17 и передай SHA через ветку. |
| 19 | `animals` | Анатомия животных. Общий компоновщик животного из признаков в morphospace/animals.py на основе origin_body и fauna. Оси, сегменты, симметрия, придатки, покровы и сенсоры, радиальные и двусторонние планы. Собери требования С6–12,14,15. |
| 20 | `plants` | Архитектура растений. Общий генератор растений в morphospace/plants.py с повторным использованием идей grow.py. Оси, стволы и стебли, ветвление, листья, аналоги. Собери требования С1–5, согласуй скелет с С22. |
| 21 | `replay` | Детерминизм и регрессия. Подготовь в tests/morphospace_replay.py повтор производства всех GLB в двух процессах и обоих режимах пакета, сравнение байтов и SHA256, проверку seed и отсутствия внешних мешей. Передай С17 команды CTest и проверь сам на сборках С17. |
| 22 | `rig` | Скелет и скин. Общий построитель иерархии костей, привязок, обратных матриц и весов для растений и животных в morphospace/rig.py. Проверь bind pose, деформацию и стыки, согласуй с С19/20/25. |
| 23 | `mesh` | Общая геометрия. Сделай общий слой поверхностей, сечений и бесшовных соединений morphospace/mesh.py. Нормали, ориентация, ненулевые площади. Обрабатывай коллизии на стыках без исключения их из проверки. Согласуй с С19/20/22/24. |
| 24 | `geometry` | Геометрическая проверка. Автотест tests/morphospace_geometry.py для декодированного GLB. Проверяй пересечения треугольников включая копланарные и между примитивами, вырождение, нормали, скин, границы. Допустим только общий симплекс смежных граней. Добавь отрицательные примеры. Проверь эталоны и выборку переходов С25. |
| 25 | `transitions` | Интерполяция и GLB. Общая интерполяция непрерывных признаков и смены топологии в morphospace/transitions.py и детерминированный экспорт morphospace/glb.py на базе fauna_mesh.py. Для всех 91 пар задай путь, граничные и внутренние образцы, контроль скачков. Особо проверь переходы между растениями и животными. Не маскируй подмену готовых фигур. |

### Критерии и незакрытые проверки

Все 14 форм обязательны. Ручные векторы проверяют выразительность генератора.
Переходы между группами являются геометрическим тестом, биологическая
траектория из них не следует. Проверять все 91 пары с внутренними точками
и окрестностями изменений топологии. Сохранять ошибки и seed. Приёмка требует
слепого распознавания всех форм, корректности геометрии и скина, сравнения байтов
между режимами, CTest в каждом режиме и реальных кадров AIVERSE.
На стенде проверены закреплённая ревизия, каталог навыков и native toolchain.
Реализация и результаты Morphospace ещё не приняты. При закрытии добавить SHA,
команды воспроизведения, хеши, фактическое покрытие и заключение С13.

```sh
python3 "$AIVERSE_ROOT/tools/agents/consumer_check.py" --engine "$AIVERSE_ROOT" --rev c5e0fffd57dd87bfadba64f05ce50342fc02ab11 --target native
git for-each-ref --format='%(refname:short) %(objectname:short) %(subject)' 'refs/heads/codex/genesis-morphospace10-*'
```

## Архив предыдущих версий

# GENESIS gravity prototype · 2026-12-13

## Core 2.0 и VE1.9 · состояние main на 13 декабря 2026

### Текущее состояние · 13 декабря 2026

**GENESIS Core 2.0 запущен. Ближайшая поставка — один воспроизводимый
запуск через штатный плагин.** Общая база всех 25 исполнителей
`37f5e16` в AIVERSE-SDK-GENESIS. В ней код [genesis](../plugin.json)
по-прежнему соответствует `447cb6b`, схема 25. Core 2.0 — название
интеграционного этапа. Сборка с новыми модулями ещё не принята.
Завершить отчёты M19 и MOL1 отдельно от работы над Core.

### Core 2.0 · как войти в работу

1. Сверить свою задачу ниже. Для суффикса `<owner>` используется ветка
   `codex/genesis-core20-<owner>` от `37f5e16` и папка
   `research/core20-<owner>/` для локального протокола, тестов и передачи.
   Старые эксперименты читать по SHA. Не переносить всю историю исследовательских
   веток в SDK. Не создавать повторно уже занятую ветку.
2. С17 отвечает за `docs/core20/CONTRACT.md`, `src/Core20Types.h`, общий
   C++20 API, ECS-состояние, сборку, нативный вызов и подтверждение шага.
   Это планируемые точки входа в ветке `integration`. Сначала проверить
   наличие файлов и закрепить SHA. До их выпуска готовить независимые проверки.
   Имена индивидуальных заголовков — `src/Core20<Owner>.h`, где первая
   буква суффикса заглавная. Утилиты и независимые проверки не требуют заголовка.
3. Для раннего прогона С17 подключает согласованные модули популяции,
   затрат, баланса, наследования, поведения, истории и времени. До подключения
   остальные результаты считать модульными. Сдать С17 SHA, минимальный пример
   и тест на границе модуля. В интеграционной ветке фиксировать состав сборки
   и отсутствующие подключения. Только С17 меняет общие исходники и CMake.
4. С21 готовит команды быстрой регрессии и длинного пакетного расчёта.
   С17 запускает плагин и CTest в обоих численных режимах. С13 делает
   независимый контрольный повтор. Остальные проверяют свои участки на
   общем журнале с SHA, без повторных полных сборок. С11 и С16 сводят
   результаты в отчёт. После приёмки добавить сюда проверенную команду
   запуска и фактическую ревизию SDK. До этого не объявлять выпуск готовым.

```sh
git for-each-ref --format='%(refname:short) %(objectname:short) %(subject)' \
  'refs/heads/codex/genesis-core20-*'
ref=codex/genesis-core20-integration
if git show-ref --verify --quiet "refs/heads/$ref"; then
  git ls-tree -r --name-only "$ref" -- docs/core20 src/Core20Types.h
fi
```

### Распределение Core 2.0

| Команда | Координатор | Суффикс | Зона ответственности |
|---|---|---|---|
| SDK | С17 | `integration` | Интеграция, нативный вызов и единый шаг |
| SDK | С12 | `checkpoint` | Модельное время, снимки и восстановление |
| SDK | С6 | `ancestry` | Журнал событий и родословная |
| SDK | С16 | `report` | Общий отчёт и диаграммы |
| SDK | С21 | `regression` | Регрессии и пакетный запуск |
| Климат | С1 | `atmosphere` | Излучение и строгие границы атмосферы |
| Климат | С3 | `ocean` | Океан, тепло и фазовые границы |
| Климат | С14 | `interior` | Конечные источники энергии и тепловой баланс |
| Климат | С15 | `forcing` | Датированная освещённость и фазы |
| Molecular | С23 | `chemistry` | Равновесие и точность расчёта pH |
| Molecular | С4 | `ledger` | Единый баланс вещества и энергии |
| Molecular | С20 | `flows` | Оборот вещества и повторное использование |
| Molecular | С8 | `transport` | Консервативный перенос между ячейками |
| Molecular | С19 | `coupling` | Единицы, границы сопряжения и контроль потоков |
| Эволюция | С7 | `population` | Динамическая численность и смена поколений |
| Эволюция | С2 | `maintenance` | Расходы, рождение и гибель |
| Эволюция | С5 | `inheritance` | Наследование и нейтральный контроль |
| Эволюция | С10 | `activity` | Индивидуальные решения, покой и пробуждение |
| Эволюция | С9 | `selection` | Контрасты отбора и сосуществование |
| Вычисления | С22 | `performance` | Профилирование и параллельные прогоны |
| Вычисления | С25 | `compute` | Пакетный расчёт и проверка CPU/GPU |
| Вычисления | С11 | `metrics` | Потоковые метрики и сжатие журнала |
| Валидация | С13 | `validation` | Независимая приёмка общего прогона |
| Валидация | С24 | `reference` | Независимый эталон химии |
| Валидация | С18 | `evidence` | Внешние данные и критерии устойчивости |

### Критерии первой поставки

- Начать с сохранённого контроля M19 на 8 порциях. Отдельно менять
  доступность и оборот при той же общей массе, начальное количество
  вещества и режим притока энергии. Динамическая вместимость сама
  по себе не создаёт ресурсов. Проверять, в каких окнах одновременно
  доступны родитель, энергия и вещество. Отдельно считать причины отказа.
- Цель в 1 000 поколений означает цепочку из 1 000 подтверждённых
  переходов от родителя к потомку по одной линии, основатели на глубине 0.
  Смена состояния, миграция и параллельные рождения не удлиняют эту цепочку.
  Отчитываться о максимальной глубине за всю историю и среди живых,
  рождениях и смертях за последний интервал, вымирании и доле ключей,
  достигших цели. Не добавлять принудительный оборот ради результата.
- Сохранение массы и энергии на каждом шаге, повторяемость и откат при
  ошибке проверять независимо от выживания. Учитывать нулевые исходы.
  Одновременное сосуществование измерять на живых участниках. Различать
  численную согласованность, выполнение гипотезы и сопоставимость с наблюдениями.
- Режимы неорганической химии и планетарной физики держать отдельными
  от синтетического контроля до обоснования единиц. Не обходить строгие
  отказы. Сравнение CPU/GPU и ускорение требуют реальных замеров.

Цель — проверить, какие переходы от неживой среды к устойчивой эволюции
можно объяснить и воспроизвести на разных земных условиях. Полная цепочка
до разума остаётся открытой. Наблюдавшиеся цифровые переходы, выводы
об истории Земли и визуальные результаты требуют разных проверок.
См. [обзор задачи](full-chain-research.md) и [ограничения модели](model.md).

### Исследовательские ветки и подготовка окружения

1. Работать из репозитория `AIVERSE-SDK-GENESIS`. Прочитать [AGENTS.md](../AGENTS.md).
   Движок внешний, ревизия `c5e0fffd57dd87bfadba64f05ce50342fc02ab11`.
   Задать `AIVERSE_ROOT` и отдельный внешний `BUILD_ROOT`.
2. Проверить свежие коммиты. Ветки исследований локальные, их наличие
   на другой машине не гарантировано. В старых рабочих деревьях нужды нет.
   Если объект недоступен, запросить недостающую ветку или Git-архив
   с историей. Новый клон одной `main` этих результатов не восстановит.
3. Для `codex/genesis-<этап>-<суффикс>` читать каталог
   `research/<этап>-<суффикс>/` **в этой ветке**. Начать с `HANDOFF.md`,
   при работе в процессе — с `PROTOCOL.md` и `INTERFACES.md`. Закрепить SHA
   входов перед расчётом. Изменения вести на собственной ветке, не изменяя
   результаты других координаторов.

```sh
git for-each-ref --format='%(refname:short) %(objectname:short) %(subject)' \
  'refs/heads/codex/genesis-ve19-*' 'refs/heads/codex/genesis-mol1-*'
git show d7843de:research/ve18-integration/HANDOFF.md
git show 331d532:research/ve18-benchmark/README.md
git show codex/genesis-ve19-integration:research/ve19-integration/PROTOCOL.md
git show codex/genesis-mol1-chemistry:research/mol1-chemistry/INTERFACES.md
```

### VE1.9 · обмен ресурсами и специализация · в работе

- С17 зафиксировал M19/1 в `86a6b41`. Правка примера отказа — `db68d6f`.
  Первые 16 окон `v19p00 full 900` — `86004a0`, файл
  `research/ve19-integration/results/first.jsonl`. Это часть основной серии.
- **Общий журнал С17** — `cd580a7`, файл
  `research/ve19-integration/results/journal.jsonl.gz`. Проверены SHA-256
  и покрытие. 16 парных ключей × 11 вариантов × 2 шага = 352 серии,
  44 032 окна. При сдаче сверить с заключениями С17 и С13.
  У `full` и `no_change` по 256 окон, у остальных по 96. Единица повтора —
  ключ. Шаги 900 и 450 с проверяют тот же опыт. Учитывать раннюю гибель.
- По предварительному пересчёту `full` на шаге 900 с в первых 96 окнах
  произошло 154 рождения, в следующих 160 — 2. За поздний интервал
  в 2 256 из 2 560 открытий отсутствовала свободная порция. В двух
  открытиях одновременно были свободная порция и узел с ≥45 Дж.
  В конце 256 окон все 16 популяций ещё живы, но в этот момент
  разные доминирующие профили среди живых не наблюдались. Эти числа
  задают контроль для Core, причинность требует раздельных опытов.
- Основная проверка на 96 окнах — положительная средняя парная разность
  частоты расхождения профилей `full − no_change` на обеих сетках.
  Профиль определяют по принятым действиям участника, минимум 4 действия,
  доля ведущего канала ≥ 75 %. Нужны разные ведущие каналы у разных ID.
  Отдельно проверить одновременность, передачу потомкам, обратную очередь
  и выгоду для каждого участника при отключении обмена. Роли не назначать
  заранее. Одно расхождение профилей не доказывает симбиоз или отбор.
- Только С17 подтверждает окно. С7 меняет граф, С4 считает остатки,
  С20 предлагает потоки, С2 проверяет расходы. Проследить каждую порцию
  `m0…m7` от связанного состояния через отходы и свободный запас до
  повторного использования. На каждом шаге сохранить 8 мг, проверить
  личные Дж, внешние источники, тепло и сток. Доступ к приходу только
  со следующего окна. Проверить дубликаты, откат, перезапуск и нулевой вход.
- Каналы света и химической энергии условны. В M19 правила сна отличаются
  от H18. Отдельно проверять наследование, глубину покоя, адаптацию и
  причинность воздействий. Не переносить на них выводы H18 автоматически.

### GENESIS Molecular · MOL1/1 · в работе

С23 `mol1-chemistry` — договор `975178b`, С24 `mol1-validation` —
независимый протокол `e667bc5`, С25 `mol1-compute` — план `af0ceaa`.
Для этих веток использовать префикс `codex/genesis-`. Основа —
[карбонаты](carbonate.md), [равновесия](equilibrium.md) и
[carbonateState](../src/Carbonate.h). Каталог 946 уравнений для 67 элементов
и [справочник 118 элементов](element-properties.md) имеют разное покрытие.

С23 сдал `8f2827e`. По сверке С24 `0c09a03` округление входов
на последнем шаге меняет порядок pH двух ячеек. Для Core сохранять
исходные количества и ошибку проекции отдельно. С25 проверяет пакетное
исполнение (`e63a0e5`). Эмпирическая применимость не подтверждена.

1. Первая запись С23 `8283f12`, файл `research/mol1-chemistry/first.json`.
   Две ячейки по 100 000 л при 298,15 K. Изначально 200 000 и 100 000 ммоль C,
   щёлочность 2 000 и 1 000 мкэкв/л. Каждые 900 с обменять по 10 000 л
   в обе стороны из единого начального состояния шага. Всего 16 обменов.
2. С24 независимо проверяет суммы 300 000 ммоль C и 300 000 000 мкэкв,
   а также разность количеств после шага n, равную начальной × 0,8ⁿ.
   Переносить количества, затем заново решать равновесие для pH.
   Разделять ошибки округления, баланса заряда и внешнего сравнения.
3. С25 сверяет результаты последовательного и параллельного исполнения,
   время, память и восстановление. Сравнение CPU/GPU заявлять только
   по фактическому запуску. Расписание смешения не измеряет кинетику.
   До обоснования единиц и проверки независимых данных не конвертировать
   условные мг и Дж M19 в запасы MOL1 и не переносить результат на океан.

### Владельцы веток Virtual Earth

Суффиксы сохраняются между этапами. Для VE1.9 все 22 направления
имеют префикс `codex/genesis-ve19-`. В VE1.8 участвовали 13 направлений,
остальные продолжили с VE1.7. Участие в новой версии проверять по Git.

| Зона | Координаторы и суффиксы |
|---|---|
| Среда и время | С1 `atmosphere`, С3 `water`, С12 `clock`, С14 `interior`, С15 `forcing` |
| Затраты, запасы и потоки | С2 `division`, С4 `silicon`, С20 `foodweb` |
| Изменчивость, происхождение, граф и перенос | С5 `continuity`, С6 `lineages`, С7 `collectives`, С8 `morphogenesis` |
| Отбор, поведение, статистика | С9 `ecology`, С10 `sensing`, С11 `cognition`, С21 `sensorimotor` |
| Другие независимые сравнения | С18 `paleorecord`, С19 `complexity` |
| Проверка, диаграммы, интеграция, производительность | С13 `benchmark`, С16 `visuals`, С17 `integration`, С22 `scaling` |

### Границы и воспроизведение

- До расчётов фиксировать гипотезу, единицы, пределы применимости, критерии
  отказа и сравнения. Не подгонять по выживанию. Сохранять отрицательные
  результаты. Различать отсутствие эффекта, нехватку данных и остановку
  физической модели. Резервы P16N/2 и геологические данные для слепой
  проверки оставить закрытыми до регистрации правил сопоставления.
- Ниже записаны результаты из отчётов владельцев. Для проверки архива
  H18 из корня дерева с ревизией `d7843de` достаточно выполнить первую команду.
  Вторая запускает полный опыт с подготовленным окружением. Третья
  проверяет результаты уже выполненного полного опыта.

```sh
C17_OFFLINE=1 sh research/ve18-integration/verify.sh --readback
C17_OFFLINE=1 sh research/ve18-integration/verify.sh
C17_OFFLINE=1 sh research/ve18-integration/verify.sh --audit
```

- При изменениях самого SDK проверить штатный плагин в обоих численных
  режимах по [инструкции сборки](model.md#build-and-run). Исследовательские
  проверки не подтверждают готовность плагина к выпуску.

## Результаты завершённых версий Virtual Earth

| Этап | Что проверили и что осталось открытым | С17 / С13 |
|---|---|---|
| VE1.8 · H18 | 480 серий, 97 280 окон. В `pulse evolve` потомок со способностью к покою появился у 11 из 16 ключей. Два узла проснулись и затем дали потомство. Ни один не переждал во сне все восемь окон дефицита. Две последовательные передачи у 5 ключей при пороге 8. На 96 и 256 окнах преимущество над `no_use` нулевое. Проверить продолжение с перестановкой очереди. | `d7843de` / `331d532` |
| VE1.7 · B17, D17 | 320 серий по 96 окон. При исходной фазе через 4 часа с резервом заняты 16/16 ячеек, при постоянной активности 0/16. К концу суток вымерли все. В отдельном D17 нулевая цена покоя — граничная гипотеза. | `14bee20` / `b5c38ee` |
| VE1.6 · B16 | 192 серии. В 16 базовых парах все узлы потеряны к 4 500 с. Позднее зачисление энергии не увеличило расход. Пустая популяция сама не восстановилась. | `0f89543` / `b96ce0f` |
| VE1.5 · B15 | 288 серий, 4 608 окон. Синтетическая оплата нагрела воду в среднем на 0,00409 K. На 16 ключах последующие решения не изменились. | `62631c5` / `61b8912` |
| VE1.4 · O14, G14 | Не получен подтверждённый сезонный год. Строгий расчёт излучения отверг исходное состояние. Planck4 остался диагностическим. Время и бюджеты цифрового графа не переведены в физические единицы. | `8bca897` / `d73dc11` |

### Обновление при смене версии

Координатор обновляет верх этого файла при старте и сдаче каждой VE, MOL
или версии SDK. Сверить новые SHA владельцев и независимые проверки,
перенести завершённый этап в историю, записать команду воспроизведения,
результат, ограничения и первый следующий шаг. Не затирать параллельную
линию. Пока отчёт не сдан, обозначать работу как незавершённую.
Подробные `research/*/HANDOFF.md` остаются в ветках владельцев.

---

## GENESIS gravity prototype · 2026-12-13

Implementation `296b46f1765fa98363137efafad574a236edd676`, branch
`codex/genesis-plugin`, consumer of AIVERSE `c5e0fffd57dd87bfadba64f05ce50342fc02ab11`.
Source boundaries and usage are in [model.md](model.md).

- `src/Genesis.h`, `src/Genesis.cpp`, `src/Profile.cpp`, `src/Plugin.cpp`, `plugin.json` implement
  ECS population state, phenotype mapping, simulation and generation calls.
- `CMakeLists.txt`, `examples/Generate.cpp`, `tests/Check.cpp`, `tests/Package.cpp`
  exercise the native bridge and package generation. `examples/fetch.py`,
  `examples/sources.json`, `examples/bake.py` and `tests/gallery.py` handle the reviewed asset pipeline.
- Documentation includes `ROADMAP.md`, `docs/delivery.json`, nine root READMEs,
  `brand/*.svg`, `docs/gallery.md`, `docs/gallery/*.json` and `docs/gallery/*.png`.

## Local evidence

On macOS, the native consumer check validated 330 skills and the toolchain.
The commands in [model.md](model.md) built both modes in Release. The package
harness used the engine aiversebuild plugin code with and without selection
for six platform names. Both native CTest cases passed using the copied macOS
plugin. Real builds on iOS, Android, Web, Windows and Linux remain untested.

The first primitive-only prototypes failed visual review. They were removed.
An early test assumed every measurement on another planet must fall outside
Earth ranges. The 2 g deer contradicted it. Directional comparison and Earth
measurements are separate checks now. The first Renderbench probe failed
on sample count and then a missing lighting vector. The final example supplies
both. An intermediate build failed during a build-tree change. The final package
and both native executables rebuilt successfully.

Each source downloaded twice and compared byte for byte. Offline GLB bakes at
0, 32 and 192 generations increased in height for all three lines in both
numeric modes. Deterministic Earth GLBs matched a repeated bake byte for byte.
Nine 2048 × 2048 Metal captures made with the available AIVERSE Renderbench
binary, whose precise build revision was not confirmed. All nine pairs passed
`python3 tests/gallery.py "$BUILD_ROOT/grid"` including digests, normals, bounds,
and size comparisons. The Earth stag back measurement was 1.007 m.
The animal and human models remain visibly rendered. Photographic realism is
not independently validated. No animation, Studio integration, catalog release,
geological reconstruction or independent biological prediction has been tested.

Next, compare generated silhouettes to independent multi-view reference photographs
and test anatomical landmarks on additional models before extending the traits.

## GENESIS collection and ecology

Stage `7c88c5ac7895a3bad19c1b4f4d916ca8529901ca`, brand `b384cd646d0a4c4a5028b48b73548fdb0b62d88b`, sample frames `cea3d35`. Catalog revisions `bb7596e` and `25b0240` in AIVERSE-PACKAGES update the nine summaries and preview. No engine changes.

* `src/Genesis.h`, `src/Genesis.cpp`, `src/Profile.cpp`, `src/Plugin.cpp` and `examples/Generate.cpp` add the optional budget and regional anatomy. `tests/Check.cpp` exercises both packaged numeric modes. Release build and CTest passed 2/2. All seven new numeric inputs changed selection independently for the predator test.
* `examples/{bake,collection,fetch,restore}.py` and `examples/sources.json` cover 30 pinned source meshes. `tests/check_collection.py` passed on 30 real frames, 30 geometry digests and 90 gravity bakes. All 30 GLBs matched byte for byte on local replay. `tests/gallery.py` passed on the nine independent anatomy captures. `tests/reference.py` found stature within the reference interval, while outer head spans exceeded it. See `docs/model.md`.
* Metal Renderbench captured each GLB at 2048 × 2048. Its exact build revision remains unknown. Review rejected a row of shrubs, dark foliage and a poorly framed plant. Two alternative large tree downloads timed out. The final set uses smaller assets with complete checksums. Four low plants were recaptured from a higher angle.
* `docs/collection.md`, `docs/collection/results.json`, `docs/ecology.md` and `docs/orbit/` cover the release examples. Changing only orbitMilliAU from 1000 to 1400 reduced energyMilli from 143 to 74 in two tiger renders. `docs/related.md` lists comparisons and proposed next experiments.
* Catalog check passed for 43 packages. The catalog self-test passed. The separate package viewer Pages build failed during WebAssembly configuration on the description commit. The website consumes the published raw catalog, independent of that viewer.

Next measure anatomical landmarks and compare against withheld observations. Full photorealism, living food webs and reconstruction of species origins remain unverified.

## Procedural growth

Tree generation stage `cacadb43260a3fe2ae0eb53bd0fb21332efcfe77`, sample archives `f49a843`.
The plugin method and controls live in `src/Genesis.h`, `src/Profile.cpp`, `src/Plugin.cpp` and `examples/Generate.cpp`. Geometry, export and capture use `examples/grow.py` and `examples/bake.py`. See `docs/growth.md` and `docs/growth/` for measurements and downloads.

* Both packaged numeric modes passed CTest 2/2. Initial compilation rejected narrowing conversion of a rounded fixed-point value. An explicit cast corrected it.
* `tests/growth.py` verified triangle indices, nondegenerate faces, normals, fixed camera, bounds, seed changes and same-mode byte replay. The first run exposed a tilted ground ring. The final regenerated series passed at 0.8, 1 and 1.4 AU with 23, 20 and 16 branches respectively. Across modes the bounds tolerance was 2 mm. Images came from the available Metal Renderbench binary.
* `tests/gallery.py` rechecked nine regional captures. `tests/check_collection.py` passed on 30 distinct source meshes, 30 verified frames and 90 gravity bakes.
* Catalog workflow changes in AIVERSE-PACKAGES `5d35263` and `774138a` corrected the Emscripten version and missing WebGPU configure source. Run 49084650208 built and deployed. Chrome loaded the rock model on cold and repeat visits, 12 selectable entries and no page errors.
* Growth is an illustrative mapping from inherited traits to a predefined tree architecture. The next comparison isolates atmospheric composition while holding orbit fixed.

## Atmospheric composition and crown selection

Stage `dc7697e3d49b32c4c6a2d967a8efcb14255739e9`, sample archives `9b1ca94`. Native mixture checks and the inherited crown shares live in `src/Genesis.h`, `src/Genesis.cpp`, `src/Plugin.cpp` and `src/Profile.cpp`. `examples/collection.py` applies the specimen diet. `examples/grow.py` uses the selected form to change branch angles and spread. See `docs/atmosphere.md` and `docs/atmosphere/` for the setup and measured series.

* CTest 2/2 passed for both numeric modes. `tests/Check.cpp` exercises pressure, inert dilution, gas totals, both forms, inheritance through a change in conditions, and resource propagation to animals and people.
* `tests/atmosphere.py` passed on the three fixed-camera Metal captures and replays. The spreading form began at 500 per mille. After 192 steps it reached 30, 500 or 970 per mille under 180, 420 or 1000 ppm CO₂ respectively. These are illustrative outcomes of preset competing forms.
* `tests/growth.py` passed on the preceding three orbits. `tests/check_collection.py` replayed 90 meshes and checked 30 real frames. All ZIP contents were verified against the captured outputs.
* Next compare alternative crown strategies against observed canopy dimensions and add independent water supply and temperature feedback before interpreting real habitats.

## Six biosphere scenarios

Stage `ff1e64a5cb9278fb62adaabfa18db576a923bbb8`, archived samples `0660157`.
The plugin combines `src/Habitat.cpp` (water and resource budgets), `src/Community.cpp` (the engine's stepEcology, competition and bounded ancestry) and `src/Biosphere.cpp` with the Population clock in `src/Genesis.cpp`. The bridge in `src/Plugin.cpp` exposes schema 4. `examples/biosphere.py` and `examples/grow.py` produce the tree, scene and PNG from one recipe. The six measured results and actual captures are linked from `docs/biosphere.md`.

* CTest passed 2/2 on the packaged plugin in both numeric modes. `tests/Habitat.inc`, `tests/Community.inc` and `tests/Biosphere.inc` include controls for supply, competition, ancestry, invalid inputs, repeats and extinction. The first design let high gravity change shape without affecting population size. A scalar load expense above 1 g now feeds both energy strategies. At generation 192, control and 2 g producer counts were 6114 and 5451.
* `tests/morphology.py` verified six unique meshes per numeric mode and six fixed-camera Metal captures (2048 × 2048, seed 17, span 4.7). Replayed outputs matched in the reference mode. The largest measured difference between numeric modes in a displayed dimension was below 1 cm. The zero-rain case did not export a living tree. GLB, PNG, scene, backdrop and result in each ZIP were compared to the captures. The 2 g archive was recompressed after a false positive in compressed bytes and verified again.
* Regression runs passed for `tests/atmosphere.py`, `tests/growth.py`, `tests/gallery.py` and `tests/check_collection.py` (30 source meshes, 30 verified frames, 90 bakes). The available Renderbench binary revision is unconfirmed.
* These are one-region demonstrations. An inherited resource allocation and its family tree do not establish speciation. The ecosystem tracks animal guilds, with procedural morphology limited to a representative plant. Next validate held-out observations and add animal morphology tied to consumer populations.

## Shared-ancestor grazer control

Stage `4315516a27f5d32209978e13463d7c3975076db8` adds `src/Fauna.*`, the `fauna` method in `src/Plugin.cpp`, the CLI and package checks, `examples/fauna*.py`, `docs/fauna.md` and the six measurements in `docs/fauna/`.
The first capture exposed a collar seam and occluded forelegs. Revised the chest and neck, then exported explicit tangents. Both CTest cases passed with the packaged plugin. The leg checks, six GLB replays, skin matrices, geometry, archive hashes, walk loops and the existing biosphere morphology suite passed. The Khronos validator reported zero errors and warnings on each final file, with informational messages for non-power-of-two textures and unused attributes. Renderbench produced six 2048 px frames. The locked sample is historical at 139. This remains a stylized fixed ungulate plan. Next, compare freely varying consumer topology against the control.

## Independent consumer topology

Stage `ff09ef026762ace913e067f07213aefcb501f936` adds `src/Origins.*`, the origins bridge in `src/Plugin.cpp` and `examples/Generate.cpp`, the package and CTest cases, `examples/origin_body.py`, `examples/origins.py`, `docs/origins*.md`, measurements and a generation sequence. Both series are archived at `d9837336d24473d17a794236e06193489a60b424` on `codex/genesis-samples` in the fauna and origins directories.

- Release CTest passed for both numeric modes with the packaged sources. The final ocean run includes selection on expected appendage frequency, avoiding a hidden-type tie at zero expressed pairs.
- `tests/check_origins.py` with six captures passed. It checks the founders, equal-parameter runs under other names, replay in each mode, skinning, geometry, image decoding and extinction at 158 without rain. All six final anatomies agree across modes. Counts differ by up to two. `tests/check_fauna.py` still passed for the six controls.
- Khronos glTF validation returned zero errors and warnings on all six new specimens. Renderbench produced 2048 px frames. The ocean samples at 0, 24, 36, 48 and 60 reproduced the history in generation 192. Inspected both contact sheets and the timeline. Checked 12 archives against their reports and verified the GLB and PNG hashes and metadata.
- All consumer forms in this experiment have a static bind pose. Body features come from bounded trait tables. The experimental population does not deplete the background. Next investigate feedback from consumption and the cost of movement before drawing biological conclusions.

## Physiology, ecological feedback and planetary catalog

Stage `d158f4042909bb495db6c6a0ef867fec858c13a3` on `codex/genesis-physiology`. The ten sample archives on `codex/genesis-samples` at `8fa949888e526f02a48d01a76221081271f48e22` live in `physiology` and `planet-captures`.

- `src/Organs.*`, `src/Movement.*`, `src/Physiology.h`, `src/Community.*` and `src/Origins.cpp` integrate three inherited functions, locomotion costs and one reservation settled by engine ecology. `src/Genesis.*`, `src/Habitat.cpp` and `src/Plugin.cpp` cover extended conditions and the schema 7 bridge. The initial diagnostics build used const World access unsupported by the pinned ECS. Corrected the access and rebuilt.
- `data/*.json`, `examples/planets.py`, `docs/planets.md` and `docs/planets/` provide provenance, assumptions and results. `examples/physiology.py`, `docs/physiology.md` and `docs/physiology/` provide the control matrix and cutaways. Updated all nine plugin READMEs.
- Both packaged Release CTest cases passed, including `tests/Organs.inc`, `tests/Movement.inc`, `tests/Feedback.inc` and extended pressure checks. `tests/check_planets.py` verified 20 scenarios per mode including 10 atmospheric levels, actual resource counts, extinction boundaries and missing observations. Three additional boundary combinations including 10 MPa and vacuum ran through 512 generations in both modes. `tests/check_physiology.py` passed including mechanism controls and replay. Existing `tests/check_origins.py`, `tests/check_fauna.py` and `tests/morphology.py` passed with stored captures. Ten new Renderbench captures inspected, all ten GLBs had zero Khronos validation errors and warnings. Checked archive contents, embedded image metadata, paths and hashes.
- Assumed atmospheres can dominate outcomes. Do not infer extraterrestrial life or sterility. The ocean model is sensitive to depletion timing (1414 versus 1563 consumers). The next useful test is sensitivity across atmospheric compositions and resource turnover rates with observed uncertainties.

## Unseeded coevolution and oxygen accounting

Stage `f0843d49ba55ef9bb27c503f3d759251fd21be8c` on `codex/genesis-coevolution` adds `src/Epoch.h`, `src/Coevolution.*`, `src/PlanetCycle.*`, `src/Emergence.*` and `src/Alternatives.*`. The plugin bridge in `src/Plugin.cpp`, packaging checks, `examples/Generate.cpp` and `examples/planets.py` expose the experiment separately from seeded physiology. See [the report](coevolution.md), [results](coevolution.csv), [planetary profiles](layers.md), and the revised [Jupiter explanation](planets.md).

- Both packaged Release CTest cases passed, including `tests/PlanetCycle.inc`, `tests/Alternatives.inc`, `tests/Emergence.inc` and `tests/Coevolution.inc`. The final vacuum control verifies zero available gas from tick zero even with a nonzero input fraction.
- `tests/check_coevolution.py` reproduced 132 table entries across both numeric modes with per-step gas accounting. An additional cooling control in each mode produced emergence at 25 and extinction at 86, with no return through 512. The dark chemo-only control reached 239 at 192 without any free O₂ throughout. The standard two-niche model starts empty on the giant layers and remains empty there.
- `tests/check_planets.py` passed 20 scenarios per mode, `tests/check_physiology.py` passed six worlds and controls per mode and `tests/check_origins.py --native-only` passed both modes. No new animal assets or image captures were created for this population experiment.
- `examples/validate_jupiter.py` checked 252 rows of the hashed Galileo ASI descent fit. Mean absolute temperature error dropped from 6.721 to 1.351 K. The comparison shares a source with the anchors.
- Next compare independent atmospheric profiles and address water activity, vertical transport and chemical energy before interpreting cloud scenarios. The prebiotic threshold, founding counts and clocks are illustrative.

## Earth benchmarks, chemical inventories and cultural transmission

Stage `1bea8670758817656b517425b77e6597fab36f8b` on `codex/genesis-earth-cognition`. See [Earth report](earth.md), [controls](intelligence.md), [related research](related-research.md) and [geochemical coverage](speciation.md). The consumer stays on the pinned engine.

- `src/Elements.*`, `src/Element*.h`, `src/Redox.*`, `src/Solvents.*`, `src/Minerals.*`, `src/Cofactors.*` and `src/Biochemistry.*` allocate finite stocks and run four ecological proxies. `src/Intelligence.*`, `src/Learning.cpp`, `src/EarthReply.cpp`, `src/Plugin.cpp` and `examples/Generate.cpp` expose the experiment. Planning is supplied by AIVERSE. The control crossed the cumulative transmission criterion at tick 256 and the disabled transmission control never crossed it. This is not a simulation of the origin of human intelligence.
- `src/Chemistry.cpp`, `src/Ionization.h`, `src/Equilibrium.h`, `src/SpeciationData.h` and the reference scripts in `examples/` support separate diagnostics. `tests/check_chemistry.py` reproduced [118 records](element-coverage.csv) in both modes, 946 distinct reference equations covering 67 elements. Only eleven elements are coupled to the Earth model. The two sources do not constitute a single equilibrium solver.
- Release CTest passed twice with the final packaged plugin in both numeric modes. `tests/check_intelligence.py` verified 19 scenarios per mode with per-step element and energy accounting. `tests/check_coevolution.py` reproduced all 132 previous histories. `examples/earth_time.py` checked 41 capacity settings plus the time-scale test. Modern O₂ tuning left gross Archean disagreement.
- `examples/earth_biomes.py` reproduced the [site report](earth-biomes.md) from the hashed Figshare database with both bridges. An early assumption of 280 usable sites failed. Two lacked climate observations. The remaining 278 sites span 40 countries. Held-out MAE was 707.6 versus Miami 569.2 g dry mass per square metre per year. No extraplanet prediction is validated.
- Next prioritize geological oxygen sinks, time scales, independent evidence of carbon turnover and cognitive tasks outside the supplied planner.

## Earth geochemistry

Stage `57887d52ef844d2ad4e4496aca2b82be82e3cd71` on `codex/genesis-geochemistry`. [Report](earth-geochemistry.md) and [literature review](full-chain-research.md).

- `src/Elements.*`, `src/Redox.*`, `src/Geochemistry.*`, `src/OxygenSinks.*` and `src/ElementCycle.*` partition and transfer finite stocks. `src/Intelligence.*`, `src/EarthReply.cpp`, `src/Plugin.cpp` and `examples/Generate.cpp` connect the experiment. A first rebuild exposed misplaced aggregate fields. Corrected the layout and rebuilt both modes.
- Release CTest passed 2/2. `tests/check_transport.py` covered 118 elements. `tests/check_geochemistry.py` audited 12 histories per mode, `tests/check_intelligence.py` 19 per mode, `tests/check_coevolution.py` 132 histories. Chemistry and earlier Earth chronology checks passed.
- `examples/oxygen_trials.py` reproduced [105 trials](oxygen-trials.csv) in both modes. The no-process control matched all 513 legacy observations. Of 100 grid trials, 45 kept early residual oxygen at zero and none of these reached the later peak. Physical time is uncalibrated. Next test independent episodic forcing and reduced gas supply.

## Earth impacts and eruptions

Stage `50700649c0d1303f5b0a0241f07327f31f857f51` on `codex/genesis-geochemistry`. [Pulse controls](pulses.md), [impact evidence](impact-science.md) and [eruption evidence](eruption-science.md).

- `src/Intelligence.h`, `src/Intelligence.cpp` and `src/EarthReply.cpp` apply and report simultaneous perturbations. `src/Elements.cpp`, `src/Redox.*` and `src/OxygenSinks.*` track open-system supplies independently from initial inventories.
- Release CTest passed 2/2 with packaged controls in `tests/EarthCycles.inc`. The first CLI check hit the old executable during rebuilding. After linking, `tests/check_pulses.py` passed both modes, including schedule limits, malformed inputs, ordering, recovery and per-step mass and chemical potential checks. An initial ten-event series ended after the simulation horizon and was rejected. Using 14-step spacing, `examples/pulse_trials.py` reproduced [all 18 cases](pulse-trials.csv) in both modes. H₂ timing changed endpoint O₂ by 1042 ppm. Disabling H₂ oxidation eliminated the difference.
- Both bridges reproduced the 105 earlier oxygen trials and previous chronology. Transport, geochemistry, intelligence, chemistry and coevolution audits passed again. Next constrain the short-lived light forcing on a resolved time scale and compare against withheld observations. No conversion to calendar time, automatic event frequencies or extinction outcomes were fitted.

## Planetary evolution

Stage `527a24fc3e5ea77bacfd257028232ce3e2256fa9` on `codex/genesis-planet-history`. [Findings and API](planet-history.md) · [53 scenarios](planet-trials.csv) · [reference states](planet-reference.csv) · [paired chart](planet-history.svg).

- `src/Interior.h`, `src/Stellar.h`, `src/Disturbances.h`, `src/Glaciation.h`, `src/Crises.h` and `src/PlanetHistory.h` define the single-entity planetary state and updates. `src/Intelligence.*`, `src/EarthReply.cpp`, `src/Plugin.cpp` and `examples/Generate.cpp` connect the native and JSON interfaces. The engine revision is unchanged.
- Release CTest passed 2/2 on the packaged plugin. `tests/check_history.py` independently reconstructed balances, climate, ice and crisis windows for 21 histories per numeric mode and matched fingerprints. Both bridges reproduced the 53 cases and the SVG with `examples/planet_trials.py`. All eight plotted series have 513 points. The rendered chart was checked at 1160 × 858.
- Both bridges passed pulse, transport, geochemistry, intelligence, coevolution, chemistry and earlier chronology checks. All 18 pulse and 105 oxygen experiments reproduced. The 32-seed ensemble produced 15 histories with population collapses and none with a multi-line extinction. A separate prolonged heating control lost both water-based groups.
- Earth validation still fails. Reference heat flow is 29.016 TW, strong ice persists for 246 steps, and the sinks bind all 53,278 mmol of produced oxygen. Next independently constrain heat transport, pressure and climate sensitivity, and resolve short disturbances separately from geological stepping.

## Calibrated Earth controls, continents and short events

Stage `87f8f8dab4dd3801738c239f76f5590c995ef017` on `codex/genesis-earth-reconstruction`. [Validation report](earth-reconstruction.md) · [Atlas](continent-atlas.svg) · [Chronology controls](earth-calibration.csv) · [Short-event controls](earth-clock.csv).

- `src/Interior.h`, `src/Continents.h`, `src/EventClock.h`, `src/PlanetHistory.h`, `src/Intelligence.*` and `src/Biochemistry.*` couple the updated forcing and the preceding populations. `src/EarthReply.cpp`, `src/Plugin.cpp` and `examples/Generate.cpp` add schema 12, preserving the original schema 11 comparison.
- Packaged Release CTest passed 2/2. `tests/check_reconstruction.py` verified 11 histories per numeric mode including map statistics, chemical budgets, time resolution and exact legacy control. `examples/fit_interior.py --bridge` matched all 513 states of five interior histories in both modes. `examples/earth_calibration.py` reproduced 76 rows and three short-event controls twice. `examples/continent_atlas.py` produced identical SVG output in both modes and its 1600 × 1060 render was inspected.
- Reproduced the 53 previous planet scenarios, 21 independent history audits per mode, the pulse, oxygen, chronology, chemistry, intelligence, transport, geochemistry and coevolution checks. No change to the pinned engine.
- Of 12,321 thermal pairs, 34 satisfy the modern targets. Every accepted pair overheats the Archean mantle and misses both Cryogenian glaciations. A one-way pressure sink cannot explain the low Archean estimate alongside modern pressure. Next test independent atmospheric sources and separate crustal heating from mantle heat.

## Earth's crust, atmosphere and regional climate

Stage `7640c7fcae7ae4ba46467fbfc2d6f7072d8d5846` on `codex/genesis-earth-system`. [Validation report](earth-system.md) · [Atlas](climate-atlas.svg) · [64 controls](earth-system.csv).

- `src/Interior.h`, `src/Stellar.h`, `src/RegionalClimate.h`, `src/Glaciation.h`, `src/PlanetHistory.h`, `src/Geochemistry.*` and `src/Intelligence.*` couple the three heat reservoirs, finite background gas sources, latitude-dependent ice, exposure and weathering to one Earth entity. `src/EarthReply.cpp`, `src/Plugin.cpp` and `examples/Generate.cpp` expose schema 13. The pinned engine is unchanged.
- Release CTest passed 2/2. `tests/check_earth_system.py` verified 13 histories per numeric mode, including simultaneous manual, generated and background fluxes, layer balances, land/ocean maps, direct integration of dry days at 1, 17 and 30 day steps and a schema 12 control. `examples/fit_crust.py --bridge` matched all 513 states in each of five thermal runs in both modes. `examples/earth_system.py` and `examples/climate_atlas.py` reproduced the same CSV and SVG in both modes. Inspected the rendered atlas.
- Previous Earth checks passed again, including the 76 calibration histories, three clock controls, the 53 planetary scenarios, pulse, oxygen, chemistry and intelligence checks.
- All 158 accepted thermal pairs overheat the Archean mantle. Twelve pressure fits preserve different early histories. With transport set to 600 all 32 ensemble runs exhaust free oxygen. Next constrain crustal radioactivity, atmospheric mass per unit area and the latitude profile independently of O₂. The calculation still uses one biosphere and a prescribed gradient.

## Circulation, regional populations and crust exchange

Stage `6bd85802b74e5d767a268f67a851edb5479d09fa` on `codex/genesis-circulation`. [Validation report](circulation.md) · [Atlas](circulation-atlas.svg) · [48 scenarios](circulation.csv).

- `src/Atmosphere.h`, `src/Ocean.h`, `src/RegionalClimate.h`, `src/Interior.h`, `src/PlanetHistory.h`, `src/Biochemistry.*` and `src/Intelligence.*` couple heat exchange, moisture, evolving crust and 64 habitats with the existing Ecology population owner. `src/EarthReply.cpp`, `src/Plugin.cpp` and `examples/Generate.cpp` expose schema 14. The engine revision is unchanged.
- The first build exposed collisions with two existing type names. Renamed the new types to AirCirculation and HabitatBand. A small isolated habitat test exposed growth dilution by barren regions. Intrinsic growth now averages over productive area, and a founder lost on its first step gets the correct extinction time. `tests/RegionalLife.inc` covers both cases and movement between overlapping and disconnected areas.
- Packaged Release CTest passed 2/2. `tests/check_circulation.py` verified eight histories per mode, including every transfer on each ocean boundary, atmospheric water, area-weighted temperatures, layer mass and energy, chemical inventories, regional totals and a schema 13 control. `examples/circulation.py` reproduced 48 histories identically in both modes. `examples/circulation_atlas.py` reproduced the same SVG in both modes and its render was inspected. The previous 64 system, 76 calibration and 53 planetary scenarios, both prior atlases and the chemistry, oxygen, pulse, intelligence and coevolution controls passed again.
- Migration changes endpoint occupancy from 56 to 59 and the population index from 986 to 975. The crust reaches the upper thickness constraint five times in the sampled history, and the final 51.755 TW misses the modern heat target. The experiment still prescribes a starting latitude gradient and common nutrient pools. Next separate isolated basins and land masses and constrain the initial gradient and crust growth independently of biological outcomes.

## Isolation, regional phosphorus, oxygen and multicellularity

Stage `71c0d7fbeede380fec309c7f26b8a141f46b0622` on `codex/genesis-transitions`. [Validation report](transitions.md) · [Time series](transitions.svg) · [44 transition trials](transitions.csv) · [25 oxygen controls](oxygenation.csv).

- `src/Isolation.h`, `src/SpatialChemistry.h`, `src/Oxygenation.h` and `src/Multicellularity.h` use the Earth entity in `src/PlanetHistory.h` and `src/Intelligence.*`. `src/Biochemistry.*` limits local opportunity by P and reconstructs gross marker transfers from the pinned Ecology owner's ordered movements, checking every net flow. `src/EarthReply.cpp`, `src/Plugin.cpp` and `examples/Generate.cpp` expose schema 15. No change to the pinned engine.
- Packaged Release CTest passed 2/2. `tests/check_transitions.py` verified ten histories per numeric mode, including regional balances, marker differentiation, actual migration under dimming, repeated oxygen crossing, strategy shares, deterministic prefixes and the schema 14 control. `tests/Transitions.inc` also covers a sustained interval interrupted by a sink before an independent second rise.
- Both bridges reproduced the CSV files via `examples/transitions.py` and `examples/oxygenation.py`. `examples/transitions_chart.py` reproduced the same SVG in both modes and its render was inspected. Previous controls passed again, including 48 circulation, 64 Earth system, 76 calibration and 53 planetary histories, pulse, redox, chemistry, intelligence and coevolution trials.
- The baseline first produces O₂ at tick 166, then reaches 3 ppm at tick 385. The final sustained episode is about 1.09 billion years late. Three out of 16 seed controls temporarily drop below threshold. The 20% division-of-labour criterion at tick 481 is an abstract strategy threshold. The single marker cannot establish speciation. Next constrain reactive iron and productivity independently of oxygen observations.

## Inheritance, organisation, food webs and ancient Earth

Stage `641094cb262e9d6eea5a905f8a35ec057a68480f` on `codex/genesis-complexity`. [Validation report](complexity.md) · [Charts](complexity.svg) · [Calibration](ancient-earth.md).

- `src/Inheritance.h`, `src/Organization.h`, `src/FoodWeb.h`, `src/Biochemistry.*`, `src/Crises.h`, `src/PlanetHistory.h` and `src/Intelligence.*` couple selection, cell roles, collective functions and local feeding. Regional abundance belongs to Ecology. `src/EarthReply.cpp`, `src/Plugin.cpp` and `examples/Generate.cpp` expose schema 16. The pinned engine is unchanged.
- `CMakeLists.txt`, `tests/Package.cpp`, `tests/Check.cpp` and the Complexity, Inheritance, Organization and FoodWeb includes exercise the packaged plugin. Both CTest cases passed. `tests/check_complexity.py` verified nine histories per numeric mode including replay, regional totals, selectivity, costs, event sampling and the full schema 15 control. The previous transition, circulation, coupled climate, reconstruction, planetary, pulse, transport, geochemistry, intelligence, coevolution, chemistry and oxygen checks passed.
- `examples/complexity.py` reproduced [40 histories](complexity.csv) and `examples/complexity_chart.py` reproduced the SVG in the second mode. Checked the rendered chart. `examples/ancient_earth.py` reproduced [60 settings and eight additional seeds](ancient-earth.csv) in both modes. The selected case has a single oxygen rise at 2323 Ma and 62278 ppm final oxygen. No default was retuned.
- Next constrain reducing gas fluxes and organic burial independently. Check repeated rises and drops and modern oxygen. The present trait and function indices have no calibrated mapping to anatomy or biomass.

## Living carbon, respiratory selection and volcanic gases

Stage `06e48635e0f513d3716565bf2deccf22ab460186` on `codex/genesis-carbon`. [Validation report](carbon.md) · [Charts](carbon.svg) · [60 runs](carbon.csv).

- `src/Biomass.h`, `src/Respiration.h`, `src/VolcanicFlux.h`, `src/Redox.*`, `src/Geochemistry.*`, `src/Intelligence.*` and `src/PlanetHistory.h` couple six carbon labels and detritus, oxidation and burial, three respiratory strategies and finite gas supplies to the existing ECS experiment. `src/EarthReply.cpp`, `src/Plugin.cpp` and `examples/Generate.cpp` expose schema 17. The engine revision is unchanged.
- The initial zero-assimilation control still produced oxygen. Capped next-step fixation by occupied carbon quota and assimilable vacancies. Split organic C burial from P burial to isolate the response. The corrected empty control produced no living C, fixation or oxygen.
- `CMakeLists.txt`, `tests/Package.cpp`, `tests/Check.cpp` and four new includes exercise the packaged plugin. Both CTest cases passed. `tests/check_carbon.py` with the biomass, respiration and volcanic flux audits verified 18 matching histories per mode, including the two seed 8 drops, their ablations, carbon transfers, oxygen, energy, malformed settings and schema 16 equivalence. Prior Earth regression suites passed during integration. Rechecked complexity and geochemistry after separating carbon burial.
- `examples/carbon.py` and `examples/carbon_chart.py` reproduced the CSV and SVG in both numeric modes. Inspected the rendered chart. At seed 42 the additional source lowered final O₂ from 23351 to 10509 ppm. The first sustained rise remains too late. Without photosynthesis there was no living carbon, despite chemical energy.
- Next test light-independent primary production and independently constrain gas and burial fluxes. The carbon quota and phenotype weights are experimental. Regional counts remain separate from the global carbon partition.

## Dark carbon uptake, nutrients, membrane costs and oxygen transport

Stage `ed17d8061aa5263018fcf956bed41f93dd6f687b` on `codex/genesis-origins-cycle`. [Validation report](origins-cycle.md) · [Charts](origins.svg) · [52 scenarios](origins-cycle.csv) · [Early Earth](early-ecosystems.md).

- `src/Hydrothermal.h`, `src/NutrientCycles.h`, `src/Membranes.h`, `src/OceanOxygen.h`, `src/Oxygenation.h`, `src/Redox.*`, `src/Intelligence.*` and `src/PlanetHistory.h` couple the finite H₂ reserve, chemical fixation, mobile N/S partitions, membrane selection and dissolved oxygen. `src/EarthReply.cpp`, `src/Plugin.cpp` and `examples/Generate.cpp` expose schema 18. No engine changes.
- The first incremental build included a stale EarthReply object in mode 1 following the addition of a fractional mixing carry. Both the chart comparison and the schema 17 regression detected the layout mismatch. Rebuilt both bridges and the packaged plugin in a fresh Release tree. Rebuilt the affected local bridge separately and checked it against the chart and scenario tests.
- `CMakeLists.txt`, `tests/Package.cpp`, `tests/Check.cpp` and five new C++ includes exercised the packaged plugin in both modes. CTest passed 2/2. `tests/check_origins_cycle.py` and its exchange, nutrient, biomass and hydrothermal audits verified 22 matching histories per mode, including full schema 17 equivalence. Prior carbon, complexity, transition, circulation, coupled climate, reconstruction, planetary, pulse, transport, geochemistry, intelligence, coevolution, chemistry and oxygen checks passed after the clean build.
- `examples/origins_cycle.py`, `examples/origins_chart.py` and `examples/early_ecosystems.py` reproduced both tables and the SVG across numeric modes. Inspected the rendered chart. At zero light with all hydrogen reserved, biomass appeared in 16 of 16 histories with release and none without it. All 15 initial settings met the Dresser age constraint and missed modern oxygen. The screen does not identify a best history.
- Next compare independent measurements of local reducing flux and primary production. The global model still assumes a founding rule, aggregate membrane phenotypes and a simplified reference for reduced carbon. It cannot establish how the first cells formed.

## Prebiotic selection and input sensitivity

Stage `1148abe55eeb02ed08867ff4fb04fdce194fd7b1` on `codex/genesis-prebiotic`. [Validation report](prebiotic.md) · [Charts](prebiotic.svg) · [Geography](prebiotic-mobility.svg) · [Gaps](prebiotic-gaps.md).

- `src/Replicators.h`, `src/Intelligence.*`, `src/PlanetHistory.h` and `src/Biochemistry.*` implement the bounded competition, ancestry and one-time transfer to Ecology. `src/Plugin.cpp`, `src/EarthReply.cpp` and `examples/Generate.cpp` expose schema 19. No engine changes.
- Release CTest passed 2/2 on the packaged plugin in both modes with `tests/Check.cpp`, `tests/Replicators.inc`, `tests/Prebiotic.inc`, `tests/Package.cpp` and `CMakeLists.txt`. `tests/check_prebiotic.py` and `tests/check_prebiotic_ledger.py` verified 22 matching histories per mode, sparse events, ancestry, founding, negative controls, conservation and schema 18 equivalence. Prior origins, carbon, complexity, transition, circulation, coupled climate, reconstruction, planetary, pulse, transport, geochemistry, intelligence, coevolution, chemistry and oxygen regressions passed.
- `examples/prebiotic.py` and `examples/prebiotic_chart.py` reproduced 107 histories and two SVGs in both modes. Inspected both rendered figures. All 16 default populations were lost by step 70. All survived at half mobility with a different first habitat. No history reached the multicellular event.
- `examples/prebiotic_inputs.py` reproduced 192 probes in both modes. Of 96 one-at-a-time changes, 76 altered the default history and 84 altered the half-mobility history. Nine requests in each group were rejected. See `docs/prebiotic-inputs.csv` for individual results.
- Next hold geography fixed while varying the founding region, verify small migration fluxes and regional resource budgets. Copying, transfer and subsequent recruitment remain model rules. The result cannot establish an origin of life or the timing of Earth evolution.

## Regional chemical work and process clocks

Stage `27b9bc906b994a2ff210f832d47371b6673c1ced` on `codex/genesis-earth-processes`. [Validation report](earth-processes.md) · [143 runs](earth-processes.csv) · [Sources](process-regions.svg) · [Chemistry](processes.svg).

- `src/Carbonate.h`, `src/ChemicalWork.h`, `src/EarthProcesses.h`, `src/ProcessClock.h`, `src/Replicators.h` and `src/PlanetHistory.h` implement the regional accounting, thermodynamic work limits and scheduling. `src/Redox.*`, `src/Biochemistry.*` and `src/Intelligence.*` integrate them through the existing owners. `src/Plugin.cpp`, `src/EarthReply.cpp` and `examples/Generate.cpp` expose schema 20. No AIVERSE engine changes.
- Release CTest passed 2/2 on the packaged plugin. `CMakeLists.txt`, `tests/Check.cpp`, `tests/Package.cpp` and four new includes exercise the native API and package. `tests/check_earth_processes.py` verified 17 matching histories per mode with `tests/check_carbonate_map.py`, `tests/check_regional_work.py` and `tests/check_prebiotic_ledger.py` including local stocks, clocks, work, controls and schema 19 equivalence. Standalone regional checks reproduced 8 carbonate and 9 energy histories per mode. Earlier prebiotic, origins, carbon, complexity, transition, circulation, coupled climate, planetary, pulse, transport, geochemistry, intelligence, coevolution and chemistry regressions passed.
- `examples/earth_processes.py` reproduced the CSV across both modes. `examples/processes_chart.py` reproduced the chemistry SVG, and `examples/process_regions.py` regenerated the source graphic from the CSV. Inspected both renders. 24 of 64 locations led to a population and 18 retained one at tick 512. Across 36 paired runs, site 47 retained populations and site 63 never reached recruitment. No run reached the multicellular event.
- Next separate vent location from resource concentration, test multiple sources and compare local gas and water exchange against independent observations. The dilute carbonate model, gas activity proxy and prescribed generation frequency are experimental. The process does not establish a physical origin of copying or Earth chronology.

## Marine carbon and independent origins

Stage `a9d86dbd9f7da357c29bee92015257f229010f2d` on `codex/genesis-ocean-origins`. [Validation report](earth-ocean.md) · [Charts](earth-ocean.svg) · [Multicellular limits](multicell-limits.md).

- `src/MarineCarbonate.h`, `src/Carbonate.h`, `src/AirSeaCarbon.h` and `src/MarineLedger.h` implement salinity and finite air–sea CO₂ exchange. `src/SourceBank.h`, `src/EarthProcesses.h`, `src/PlanetHistory.h`, `src/Biochemistry.*`, `src/Intelligence.*` and `src/Redox.*` track local founder histories and budgets. `src/Plugin.cpp`, `src/EarthReply.cpp` and `examples/Generate.cpp` expose schema 21. No AIVERSE engine changes.
- Release CTest passed 2/2 on the packaged plugin. `CMakeLists.txt`, `tests/Check.cpp`, `tests/Package.cpp` and `tests/{AirSeaCarbon,MarineCarbonate,EarthOcean}.inc` cover the native API and package. `tests/check_earth_ocean.py` initially omitted the efficiency argument in a biomass check. After correcting that call, 18 histories per mode passed including conservation, simultaneous and staggered recruitment, site permutation and schema 20 replay. `tests/check_air_sea.py` and `tests/check_marine_carbonate.py` each passed ten histories per mode. Previous Earth processes, prebiotic, origins, carbon, circulation, geochemistry and chemistry checks passed. The 143-run schema 20 dataset and charts reproduced.
- `examples/earth_ocean.py` and `examples/ocean_chart.py` reproduced the [161 runs](earth-ocean.csv) and SVG across both modes. Inspected the rendered chart. `examples/multicell_limits.py` and `tests/check_multicell_limits.py` reproduced [704 diagnostic rows](multicell-limits.csv) from 11 histories in both modes. Six trials recruited from two sites. No trial retained a population at tick 512 or reached the multicellular event.
- Next validate climate forcing from the atmospheric fraction, local phase boundaries, ocean chemistry and migration before interpreting persistence. Salinity is constant, freezing still follows the pure water table, and post-recruitment lineages share the ecological state. The results describe a prototype with prescribed transition rules.

## PS94 pre-score protocol

Stage `447d96bad030128d8d299fc8844bac6ca8ecd427` on `codex/genesis-independent-benchmarks`. [Frozen evaluation](ps94-protocol.md), `ROADMAP.md`, `docs/delivery.json`. Verified the source SHA-256, metadata and column units, read the current solver, and passed the native consumer check at the pinned engine revision. The selection agent had already reported pH range and sample count. No prediction errors computed at this stage. Next evaluate with the unchanged SDK, then test migration and orbit diagnostics separately.

## Independent benchmarks and migration accounting

Stage `e6786b5248733806e2938b2a243d4764e79b3d05` on `codex/genesis-independent-benchmarks`. [Results](independent-benchmarks.md) · [Frozen PS94 protocol](ps94-protocol.md).

- `data/ps94.csv`, `tests/PS94.cpp` and `tests/check_ps94.py` reproduced [391 predictions](ps94-errors.csv). Positive bias 0.132600, comparable SWS solver error below 0.00051. No fitting. Keep the existing PS94 set for diagnostics and evaluate future changes against a separate cruise.
- `src/Biochemistry.h`, `src/Biochemistry.cpp`, `src/EarthReply.cpp` and `tests/EarthOcean.inc` add migration observations for the two mobile guilds. Release CTest passed 2/2. `tests/check_migration.py` matched `data/migration-48.csv` in both modes. Gross 2 and net 0 in reciprocal control. `examples/paired_sites.py` reproduced [288 paired runs](paired-sites.csv) with 96 sets of matching map samples in both modes. No change to Ecology state ownership.
- `tests/check_planet_reference.py` checked `data/climate-skin.csv` with provenance in `data/climate-sources.csv` and `data/orbit-32.csv`. The latter matched spherical and annual identities and a negative control perturbing one band was rejected. No simulation of seasonal insolation claimed. Endpoints in both modes 301.522 and 268.043 K. Packaged ocean, processes, prebiotic, circulation and transitions regression scripts passed with 18, 17, 22, 8 and 10 histories per mode.
- Next compare atmospheric partial pressure and radiative forcing at matched boundary conditions. Preserve geological holdout until the temporal mapping and observation rules are fixed.

## Coordinator controls and Atlantic pH protocol

Stage `3eb3578586fffcf3571815f615f15d073679ba56` on `codex/genesis-climate-chemistry`. Independent modules and evidence from `7ee20b8` and `c5bbcbb` preserved under [planetary](../research/planetary/HANDOFF.md) and [biosphere](../research/biosphere/HANDOFF.md), with corresponding headers in `src/planetary/` and `src/biosphere/`. Reviewed path scope and passed the native consumer check against the pinned engine. Next integrate explicit diagnostics and verify replay.

### Frozen A16N comparison before computing errors

Use the [CCHDO GO-SHIP A16N bottle file](https://cchdo.ucsd.edu/data/44623/33RO20130803_hy1.csv), SHA-256 `658daa09642f8785fb89615c7217643e24cc2a68870cdc6e5e7c391d1e4cb29f`. Require unique station, cast and sample identifiers and flag 2 for each of SALNTY, TCARBN, ALKALI, PH_SWS. Exclude missing or nonpositive values, require 5 ≤ S ≤ 40, PH_TMP = 25 °C and TA, DIC ≤ 10 000 µmol/kg. Use 0 dbar gauge as the ship laboratory assumption. Compare directly on SWS. Evaluate the unchanged volume-based solver using the PS94 density conversion and the extended mass-based solver with Lee boron, with identical selection. No pH-dependent tuning or outlier rejection. Report coverage, signed bias (model minus observed), MAE (primary), RMSE, equal-cast MAE and paired change in MAE. Retain all selected samples or fail explicitly. Archive metadata and method were inspected before registration. No prediction errors were calculated. Do not fit on this cruise or open the geological holdout.

## Schema 22 diagnostics and independent holdout

Stage `3b70183a43a50c7c9ae8ec3a88cc27990e51f52f` on `codex/genesis-climate-chemistry`. [Report and commands](earth-season.md) · [A16N](a16n-errors.csv) · [Seasonal runs](seasonal-comparison.csv).

- Integrated the column (`c9657fc`), marine alkalinity (`56eebc8`) and seasonal (`271eacb`) modules through `src/ScienceReply.h`, `src/Plugin.cpp` and `examples/Generate.cpp`. First package build failed with exit 6 because the pinned packer only stages headers beside sources. Moved Radiation, Seawater, ZonalHeat and Refugia into `src/`, updated dependent paths and verified six package selections via `tests/Package.cpp`. Release CTest passed 2/2 with `tests/Science.inc`. No AIVERSE change.
- `research/column/check.cpp` tested 225 domain combinations per mode. `research/season/check.sh` matched 23,360 orbital values, max error 5.01e-10 W/m². `examples/science.py` matched both modes, including six seasonal cases and invalid-input controls. These are separate offline queries. No change to long-term climate, recruitment or Ecology rules.
- `research/alkalinity/check.py` tested 60 PyCO2SYS controls and 391 PS94 samples. `tests/check_a16n.py` reproduced the source selection and [1,565 samples](../data/a16n.csv) from 144 casts. SWS MAE 0.153033 to 0.008875. Planetary and biosphere coordinator checks passed, including 2,477 local changes per mode, the refugia replay, original 161-run tables and 18 ocean histories per mode.
- Imported [the blind protocol](../research/blind-validation/README.md) unchanged from `2d6dd2bb8e52860c502463e596ec676507c6a845`. Local checks covered the SHA-256 manifest and nine synthetic tests. No P16N/2 comparison or access to geological evidence. Preserve the frozen references, report input coverage and register the model and predictions before any future evaluation. Next test radiative boundary conditions and numerical sensitivity independently of these held-out observations.

## Radiation and population resolution

Stage `bd59428b77bc0205f986601700ca02314ec67d7c` on `codex/genesis-radiation-replay`. [Joint report](radiation-population.md) · [Paired inputs and output](radiation-population.csv). No changes to the engine, plugin physics or thresholds.

- Imported [radiative controls](../research/radiative-benchmark/README.md) from `4aab0b94d29b267a03bcea216041f2888ee54e0d`. Switched the offline probe to the packaged Radiation.h and checked SHA-256 for both this header and the 1,539-state reference. `research/radiative-benchmark/verify.sh` passed against cached NASA and NOAA inputs. Verified three document hashes, the CERES tables, both plugin modes, 18 ice controls, water vapor and paired temperature calculations for 120 months. The derived longwave proxy cannot establish the real radiative imbalance.
- Imported [demographic validation](../research/population-resolution/HANDOFF.md) from `dbbe6c5aecdc27c34b2142c5f68614d09fe5aef0`. Corrected an obsolete link to Refugia.h found in the initial check. `research/population-resolution/verify.sh` passed, including CTest 2/2, 6,144 Ecology updates per mode and the 18-history regression. Both offline table checks passed. The alternate population resolutions hold forcing fixed, so the remaining 0.003 units in the ice-off replay cannot establish organism survival.
- `tests/check_radiation_population.py` matched both modes, 13 histories each. Verified the climate recurrence, source selection, maps, regional conditions and fractional balances. With zero air–sea exchange the count reaches zero at tick 57 before water disappears. With normal settings the last wet pathway has already been lost by the first zero. Next define abundance units, costs, physical time and independent outgoing longwave flux before changing the coupled model.

## Schema 23 coupled surface ocean

Stage `10562a0f95ced32c7a5e07727a47fdbe797a9f59` on `codex/genesis-coupled-ocean`. [Validation report](coupled-ocean.md) · [Paired cases](coupled-ocean.csv).

- Added opt-in earthCoupled in `src/Plugin.cpp`, `src/EarthReply.cpp`, `src/Intelligence.h`, `src/Intelligence.cpp` and `examples/Generate.cpp`. Surface freezing follows salinity in `src/RegionalClimate.h`. `src/MarineLedger.h` and `src/EarthProcesses.h` use `src/MarineAlkalinity.h` before exchange and during reactions. No changes to Ecology, engine, recruitment rules or validation reserves.
- Packaged Release CTest passed 2/2 including `tests/CoupledOcean.inc` via `tests/Check.cpp`. `tests/check_coupled_ocean.py` matched both modes for 24 full histories and six schema 21 controls per mode. Reproduced CSV after rebuilding. Complete schema 23 response digest e5fb5ffcfab3c49d8bcd0d75c92f41dc75e52aeeb840834f1bab2a0fc57c9140. Floating point chemistry is experimental in both builds.
- Passed `tests/check_earth_ocean.py`, `tests/check_radiation_population.py`, `examples/earth_ocean.py` (161 cases per mode), `examples/science.py`, column checks, seasonal and alkalinity replays. PS94 MAE 0.01651829 for the standalone extended diagnostic. `tests/check_frozen_protocol.py` verified the exact original sources in a temporary tree and passed all nine synthetic tests. The original source hashes intentionally describe 7ad0f6f. No held-out observations accessed.
- In region 47, seed 42, without ice feedback, water stays available. Chemistry becomes unresolved at tick 101 and local count reaches zero at 106. Next verify cold seawater chemistry and gas transfer against independent data before drawing biological conclusions. See `ROADMAP.md`, `docs/delivery.json` and [Earth controls](earth.md).

## Schema 24 cold ocean and coordinator controls

Stage `d46832bfc3da91ecf6acf731183723aa0854e9ff` on `codex/genesis-cold-ocean`. [Report and commands](cold-ocean.md) · [Cold histories](cold-ocean.csv) · [Cohort comparison](cold-cohorts.csv).

- Integrated cold total-scale carbonic acid constants, cold liquid work and finite CO2 transfer through `src/MarineAlkalinity.h`, `src/MarineLedger.h`, `src/EarthProcesses.h`, `src/ChemicalWork.h` and `src/AirSeaCarbon.h`. Added closed brine partition in `src/Seawater.h` and standalone wind flux. Plugin methods and history instrumentation in `src/ScienceReply.h`, `src/Intelligence.h`, `src/Intelligence.cpp`, `src/EarthReply.cpp`, `src/Plugin.cpp` and `examples/Generate.cpp`. Fixed an early sensitivity result where inactive cold reactions could change a shared fixation remainder. The speciation-only control now preserves temperature, atmospheric stock and local counts.
- Release CTest passed 2/2 with `tests/ColdOcean.inc` including 343 brine states. `tests/check_cold_ocean.py` and `tests/check_air_sea.py` checked 12 paired histories plus two legacy controls per mode. Full response digest a7ca81a7a711d23b5ad1f78730d966bf353fee599b04e55fd010ef27a417f167. Verified both subzero CRM points and original BCO-DMO CSV hash. MAE 0.01616, ancillary extrapolation and a 0.00907 pH discontinuity remain. No tuning. Replayed schema 23, schema 21, science diagnostics, radiative controls and nine synthetic protocol tests.
- Integrated unchanged [C2 materials](../research/population-physics/HANDOFF.md) from `5c23d8ddb712d3a1fcc0c605bfe1a212afff06ac`, including `src/population/`. Repeated table checks and 27 extractions per mode. `tests/check_cold_cohorts.py` verified four matched histories and 32 offline budget trajectories. Without ice feedback, the experimental group reaches zero at 297 with 990 milli carry. The separate synthetic cohort budget retains live carbon through 512. Reconcile resource accounting and cohort granularity before any extinction inference.
- Integrated unchanged [C3 materials](../research/planetary-validation/HANDOFF.md) from `8f3e6961f59947c83a9132ebc8f96aca4e9cef4c`. Offline `check.sh` passed including both probes and 8 audit tests. Preserve the +7.395 K scaling discrepancy while prototyping an intensive column interface. Roadmap, [Earth controls](earth.md) and `docs/delivery.json` updated. No engine changes.

## Atmospheric physics and area audit

Stage `cb774c391e761d5f62f59519e12fd2e1bc2c92f7` on `codex/genesis-atmosphere-audit`. [Joint report and commands](atmosphere-audit.md). Imported [C1](../research/atmospheric-physics/HANDOFF.md) unchanged from `486957a04b6b64f63dd7814d1d4b8d9e98847990` under `research/atmospheric-physics/` and `src/atmospheric/`. No plugin or engine model changes.

- Replayed `research/atmospheric-physics/check.sh` including the longwave and shortwave controls, high resolution enthalpy residual 4.59542e-08 W/m², 15 numerical tables, two SVGs and the observation hashes. The additional observation tests initially lacked h5py. Installed the documented versions into the external build directory and repeated all five successfully. Raw weather and collision absorption inputs were not downloaded again. Existing plugin CTest 2/2 passed.
- `tests/AtmosphereScale.cpp` and `tests/check_atmosphere_audit.py` matched both numeric builds for the two C3 dry inventories within 1e-9 after 24 hours. Historical +7.395 K shift remains. Four seasonal cases verify the outgoing clear and cloud contributions. The 12-zone case has +12.68 W/m² shortwave bias and −11.88 W/m² longwave bias. Surface bias −8.73 K against NCEP. Preserve the separate experiment pending fixed-profile validation. See [Earth controls](earth.md), `ROADMAP.md` and `docs/delivery.json`.

## Schema 25 · Surface equilibria and ocean controls

Stage `26a745e62bf230274b8c65e224e4262100ea5ce2` on `codex/genesis-ocean-equilibrium`. Protocol `186194d52ed4846f078a1796e1106b79f5716991`. [Validation report](ocean-equilibrium.md).

- `src/MarineAlkalinity.h`, `src/MarineLedger.h`, `src/EarthProcesses.h`, `src/Intelligence.{h,cpp}`, `src/EarthReply.cpp`, `src/ScienceReply.h`, `src/Plugin.cpp` and `examples/Generate.cpp` expose opt-in continuous constants and paired nutrient inputs on samples. The native sweep initially restarted at −9.9 °C after −1 °C. Correcting the test to −0.9 °C restored its intended order. Native CTest passed 2/2 with `tests/OceanBalance.inc`.
- `tests/check_ocean_samples.py` and `tests/OceanSamples.cpp` reproduced both source extracts and the PyCO2SYS comparison on 99 solutions. See `docs/ocean-metrics.csv` and `docs/ocean-samples.csv`. Both 0 °C CRM errors increased. Measured nutrients reduced MAE on 1350 A16N samples. No tuning or reserve access.
- `tests/check_ocean_balance.py` reproduced `docs/ocean-balance.csv` and both modes agreed on 12 schedules plus six complete legacy replays, SHA-256 `9a8613dd0b799767ea16e7660eafee31f1f21ec59bce89b4a62fd74f03e1f0cb`. The unmodified cold experiment passed `tests/check_cold_ocean.py` and nine synthetic checks passed in `tests/check_frozen_protocol.py`.
- `research/cohort-reconciliation` matches `676d4d8719bec0e2cfb1d72e29140e3931e56d3c`. Table and discrete checks passed. The history test also checked 1024 reference rows per mode. `research/column-scaling` matches `cdabf848ebb0ea7165f171b75680eff1e0cebe2d`. Its `check.sh` passed including seven result tests. The original strict mesh criterion still fails on 103 of 132 transitions. Neither alternative adjusts the coupled model.
- Next, verify local P and Si budgets against liquid mass, phase and independent samples before connecting either nutrient to histories. Keep P16N/2 and the geological reserve closed.

R2 · 6826b483, 12/17 CTest, 2/28 и 0/182 на режим. Сдача research/ms10q-r2-c17/HANDOFF.md. Приёмки нет.

S1 · 8558f981, парная сверка 7/7, ложный допуск С13. Сдача research/ms10q-sections-c17/HANDOFF.md.

R3/S1.1 · 192ee7f4, пакет 12/17, исходные 2/28, середины 0/182 на режим. Отказы сохранены, контроль С13 воспроизведён. research/ms10q-r3-c17/HANDOFF.md.

R4 · f258cd78, CTest 12/17, отдельная проверка 2/4. Экспортов на исходных, средних и событийных входах нет. Контроль С13 пройден. research/ms10q-r4-c17/HANDOFF.md.

R4.1 · 7740d22f, 100/109 подтверждено, 9 неизвестны, 0/6 экспортов. С13 воспроизведён. Штатный CTest 12/17, целевой 2/3. Отдельная сдача research/ms10q-r41-c17/HANDOFF.md. H1 закрыт.

## Schema 26 · World creature set

Branch `claude/project-thread-6ldfqk` on top of `codex/genesis-sdk-integration` (`b309ee83`) adds the `world` method in `src/Plugin.cpp` and `--world` in `examples/Generate.cpp`. One planet request runs `biosphere` and `fauna` and returns `creatures` with both recipes unchanged, plus `status` (`living`, `plants-only`, `barren`), the resolved `planet` and the `community` summary. `examples/world.py` bakes the set through new `build()` helpers split out of `examples/biosphere.py` and `examples/fauna.py`; `docs/world.md` holds the six preset results. `check0` and `check1` pass with new assertions that both recipes match the standalone methods byte for byte. The grazer GLB from `world.py` matched `fauna.py` by SHA-256 on `locked`. Missing check: the tree GLB through `world.py` was not baked here because texture hosts were unreachable; it calls the same `biosphere.build`. Predators, recyclers and `origins` body plans are not in the set yet.

## Schema 27 · Designer controls and Studio tool

Branch `claude/project-thread-5hw0fx` on top of `codex/genesis-sdk-integration` (`39a1a85`) extends `world` with a designer brief in `src/Design.h`: `seed` (varies unpinned planet keys, species proportions, bake seeds), `style` (`natural`, `cute`, `majestic`, `alien`), `creatures` constraints (`role` incl. `predator`, `count`, `legs`, `scary`, `minSizeMm`, `maxSizeMm`) and `budgetMs`. Predators are an art derivation of the grazer body. Recipes stay byte-identical; final art traits go into `creatures[].traits`, unmet constraints into `design.requests[].unmet`. `examples/world.py` bakes per species with `traits`, `look` and `bakeSeed`; `examples/fauna_coat.py` applies the style tint. The Studio plugin `studio/` (ABI `aiverse-studio-plugin-1`, ops `genesis_world`, `genesis_world_options`) lets the AIVERSE agent call `world`; `skills/genesis-world/SKILL.md` is the agent skill, still to be registered in the engine catalog. `check0`, `check1`, `studio_plugin`, `studio_package` pass. Missing checks: tree GLB with style was not baked (texture hosts blocked); the Studio plugin was loaded through the engine loader in a throwaway harness, not in a running Studio; bake-time constants are measured on one cloud machine.
