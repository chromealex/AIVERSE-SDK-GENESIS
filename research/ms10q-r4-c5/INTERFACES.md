# C5 → C23 · 462913bb
Единственный файл morphospace/r4/materials.py. После attribution.assign,
mesh.finish и r4.uv.build, перед glb.export и q1.bind

    from morphospace.r4 import materials
    pbr = materials.build(plan, surface, fields, seed)

fields = covers.resolve(vector,plan). UV сохраняет faceParts и joins,
исходные индексы как первые копии, source_indices для копий либо
точно совпадающие позиции. face_parts при наличии должен совпадать.
Выход materials и faceMaterials как в Q1. Порядок примитивов по
traits.COVERS, внутри примитива стабильный порядок входных граней.
Ошибка ValueError прекращает пробу. Без изменения поверхности, переноса
по похожести и замены карты. Зависимости из SDK, стандартная библиотека.
