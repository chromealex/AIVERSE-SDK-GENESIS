# Morphospace 1.0 · отчёт о качестве поверхности

[Зарегистрированный протокол Q1](morphospace-q1.md) задаёт пороги,
бюджеты и порядок проверки. Ниже зафиксирован план измерений. Приёмка открыта.

## Решение до реализации

Предлагается адаптивное построение эллиптических сечений по осям каждой
части с уточнением по локальной кривизне и сшивкой в зонах примыкания.
Частота выборки должна зависеть от формы сечения и поворота оси. Это
позволяет сохранить тонкую пластинку рядом с крупной осью. Риски — стыки,
пересечения и поворот локального базиса. Их проверяем после декодирования
GLB, включая все примитивы и скин. Гарантии по построению пока нет.

Сглаживание поверхности прежней сетки не восстанавливает утраченные части.
Глобальное увеличение разрешения слишком дорого для разномасштабных ветвей.
Независимые замкнутые трубки создают внутренние грани на стыках. Нормали,
процедурный рельеф и PRISMA сами по себе не восстанавливают силуэт.

## Исходные данные и ограничения

На исходном плане с seed 42 у папоротника 777 частей. Минимальный диаметр
около 0,062 мм при D около 1,392 м. Величины относятся к входу. Их сохранение
в итоговой сетке нужно измерить. Порог толщины выбран как инженерное
ограничение для пакета, без вывода о физике растений.

## Сравнение до и после

Для каждой формы в обеих версиях и обоих режимах записать число частей
плана и измеренных областей, максимальные ошибки длины и обеих полуосей,
максимальный угол и p95, ступени, отклонения нормалей, треугольники и лимит,
время одного GLB (медиана и максимум), размер, SHA и результат проверок
материала. Нет измерения — нет зачёта. Визуальные сравнения доступны
только после закрытия двух ответов. До этого отчёт содержит только числа.

## Stage 1 · isolated adaptive field experiment R4

Frozen C23 35cca8e9 was staged independently of R3 using the unchanged R2 native bridge, E2 inputs and S1.1. These are engineering measurements. The default generation path remains R2.

| Per numeric mode | R2 exports | R4 exports | Unresolved contact | Gap | Leaf limit |
|---|---:|---:|---:|---:|---:|
| Original inputs | 12/28 | 0/28 | 24 | 0 | 4 |
| Midpoints | 13/182 | 0/182 | 171 | 2 | 9 |
| Event instants | unmeasured | 0/878 | 808 | 8 | 62 |

The 12046-point admission table matched the control in both directions and modes. The original and midpoint refusal journals matched across processes. C13 independent replay passed. Both targeted synthetic checks passed, both real qualification tests failed. No real surface reached decoded validation. The synthetic single-part control reached 1932 triangles and 169932 bytes. Its result gives no evidence of preserved contacts on the real inputs. No full-grid export, runtime qualification or human session.

## Stage 1 · R4.1 bounded contact search

Frozen C23 25818cda replaces five modules in a separate package. Six identical inputs with 109 mandatory parent links were evaluated in each native mode, twice with independent process hash seeds. All four canonical journals agree. Each positive witness was checked against both signed field values and its original owners.

| Six-probe observation | R4 | R4.1 |
|---|---:|---:|
| Confirmed common interiors | 92 | 100 |
| Unresolved | 17 | 9 |
| Certified gaps | 0 | 0 |
| Exported | 0 | 0 |

All 92 previous witnesses were preserved exactly. Eight new witnesses resolve previous uncertainty. All six inputs still contain an unresolved contact. No real lattice, decoded geometry, weld, skin, materials or S1.1 measurements were reached. The two replay checks passed and paired acceptance failed. The extension to the full matrix remains closed. Shared interior alone does not establish a valid exterior seam.
