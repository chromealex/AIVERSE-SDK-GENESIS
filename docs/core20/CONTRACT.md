# GENESIS Core 2.0 · core20/1

База 37f5e16. Общие типы [Core20Types.h](../../src/Core20Types.h).
C++20, namespace aiverse::genesis::core20. Каждый владелец добавляет
только свой src/Core20<Owner>.h с inline функциями в дочернем namespace
по суффиксу ветки. Подключать Core20Types.h. При ошибке std::invalid_argument.
С17 утверждает одно окно в ECS World, компонент State. Все аргументы
const&, кроме целых и bool по значению. Не хранить копий состояния.

## Вызовы в порядке шага

- С17 открывает State. Два Node id=0,1, founder=id, energy_J=50,
  остальные поля по умолчанию. Лоты id=0…capacity−1, cause=opening/m{id},
  0,1 pool=bound owner=id. owner=-1 у free/waste. По одному мг.
  -1 означает отсутствие ID. Все окна по 900 условных секунд, index от 0.
- С15 forcing::light(const State&) → I целые Дж всего окна,
  min(s.solar_J, 80 при index%16<8 иначе 0), flat 40.
  С14 interior::chemical(const State&) → I min(s.chemical_J,20).
  Источники заданы на входе. Шаг 450 делит дозу, решение одно.
- С7 population::order(const State&) → std::vector<I> всех ID в порядке
  SHA256 строки M19/1|pairId|index|order|id (число без n), reverse наоборот.
  С17 передаёт childId(s,rank) по позиции родителя в s.nodes с нуля,
  не в очереди. С10 activity::choose(const State&, const Offer&,
  const Node&, I child) → Choice. С2 maintenance::authorize(const Node&,
  const Choice&) → Fee. В Step choices и fees **все** по порядку С7,
  включая dead. Цена active 4, sleep 1, плюс 1 за переход. Нехватка
  означает dead и paid_J=0. Цена bind 20 отдельно в С4.
- С20 flows::match(const State&, const Step&) → Batch. По очереди пропустить
  dead, sleep, none, при base exchange и recycle, bind при остатке <20.
  Остальные проверять по M19 с учётом цели sleep и смерти. Суммы
  debit→credit для light/chemical 10→8, exchange 5→4, recycle 2→0, bind 0→0.
  Сохранять причины и отклонения С20. operationId=prefix(s)+"/C20/"+name(actor).
  С4 ledger::transfer(const State&, const Step&) → Payment. Только
  принятые bind списывают 20 и выдают 14 новому, 6 тепло. Тепло включает
  содержание, остатки умерших, потери claims. accounts отсортированы
  по id всех выживших и новых. Смерть в waste с причиной
  prefix(s)+"/C4/death/"+name(id). Для recycle и bind причина operationId.
- На каждый bind С5 inheritance::inherit(const State&, const Node& parent)
  → Bits. С6 ancestry::birth(const State&, const Node& parent, I child,
  const Bits&) → Birth с born=s.index и depth=parent.depth+1.
  С7 population::advance(const State&, const Step&) → std::vector<Node>
  закрытия по id, включая новые active с оплатой С4. С17 сводит итоги.
- С12 checkpoint::save(const State&) → std::string, checkpoint::restore(
  const std::string&) → State. Полный детерминированный снимок, защита SHA,
  проверка инвариантов. Не требует истории погибших (история в JSONL).
- Другие владельцы предлагают чистые функции, читают журнал. Климат,
  перенос, океан и химия отдельны. Мг и Дж условные. Никто кроме С17
  не зачисляет внешние порции. Не пересчитывать по площади.

Точный алгоритм M19 в 86a6b41:research/ve19-integration/INTERFACES.md,
оригиналы и журнал cd580a7. ID здесь числа, при сравнении строк и
хешировании полей наследования использовать n{id}, лот m{id}.
С10 при равенствах лексикографически по строковым именам. Правило
С5 SHA256 M19/1|pairId|index|n{id}|field, первый байт <32.
С17 списывает всё предложение света, неиспользованное в spill_J,
второй источник только по дебету. Поступления доступны со следующего окна.
Состояние на закрытии index+1. coexist число закрытий с обеими линиями.

## Плагин и журнал

Метод genesis.core20 (плагин genesis, method core20). Все поля Config
необязательны, defaults в заголовке, плюс trace=0/1 для короткого ответа
с rows. Примеры [вход](input.json) и [проекция ответа](output.json).
С21 и С13 после сборки вызывают из корня GENESIS
`sh research/core20-integration/run.sh 0 docs/core20/input.json`
(режим 0 или 1, JSON файл). stdout JSONL, последняя запись summary.
Файл результатов С17 research/core20-integration/results/first.jsonl,
затем journal.jsonl.gz. Одна строка на окно, schema="core20/1",
type="step", runId, config, index, begin_s, end_s, offer, choices, fees,
claims, rejected, births, deaths (массив ID), nodes, lots, solar_J,
chemical_J, heat_J, spill_J, maxDepth, liveDepth, coexist. Поля совпадают
с C++ типами, nodes и lots на закрытии, суммы накопленные. summary
содержит schema,type,runId,windows,alive,births,deaths,maxDepth,liveDepth,
coexist,extinct. liveDepth=-1 при пустоте. Основатели глубины 0.
Пробелы и порядок ключей не значимы. Граница теста M19 — v19p00 full
96 окон с явными исходными запасами, обе сетки и оба режима.

[Команды пакета, поток, восстановление и границы](../../research/core20-integration/README.md)
