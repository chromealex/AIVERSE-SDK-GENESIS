# С6 → С12, С2, С25, С23

morphospace/r4/field.py, дополнение к R4 без иных зависимостей.

- bounds(primitive, lo, hi) → (lower, upper) значения поля в метрах
  на замкнутом xyz-боксе, допускается точка. Это не радиус шара.
- witness(primitive, p) → dict с kind, value, lower, upper, margin.
  kind из inside, outside, unknown. margin = −upper для inside,
  иначе 0. Основание только для данного примитива в данной точке.
- classify(primitive, p) → строка kind. interior(primitive, p) → bool.
  Для совместного свидетельства требуется одна и та же точка у всех.
  Не менять первичный скан R4. На границе и при неопределённости
  interior возвращает False, неверный ввод даёт ValueError.

Старые prepare(plan) и distance(primitive,p) не меняются.
Вызовы позиционные, словари примитивов только из исходного prepare.
