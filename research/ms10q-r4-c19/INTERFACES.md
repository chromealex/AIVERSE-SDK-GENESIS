# C19 → C23

morphospace/r4/extract.py · extract(leaves, config, value)
Возврат dict(positions=[(x,y,z),...], indices=[i,j,k,...]) или ValueError.
Метры binary64. Каждый лист (i,j,k,h) задаёт диадический целый куб С1,
value(i,j,k) даёт расстояние, отрицательное внутри. Ноль снаружи.
config содержит origin, step, depth, max_triangles, max_leaves.
Порядок вершин по отсортированным листьям, оси x,y,z, затем начальный
угол по битам. По ребру от минуса к плюсу обход правый, коллапс только
соседних повторов. Короткая диагональ, при равенстве 0–2 до обращения.
Координата вершины равна среднему линейных пересечений рёбер своего
листа. Пример синтетического вызова для полного куба

    leaves = [(i,j,k,1) for i in range(4) for j in range(4) for k in range(4)]
    config = dict(origin=(-2.,)*3, step=1., depth=2, max_triangles=900000, max_leaves=250000)
    surface = extract(leaves, config, lambda i,j,k: ((i-2)**2+(j-2)**2+(k-2)**2)**0.5-1.)
