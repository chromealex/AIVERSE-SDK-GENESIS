# Lunar ground during an excursion

Historical capture before the [adaptive demo](../lunar-budget/README.md). A11_LM, Metal, 960 × 540. The fixed 28 m square retained 392 stones and
3,873 marked cells as the camera ground moved. The return frame differs
from the starting view by at most one code per RGB channel. This measures
settled views. It cannot rule out a hitch or shimmer during travel.

| Start at 10 m | 37 m east | Back at the module |
|---|---|---|
| ![Module and tracks](home.png) | ![Mobile ground](away.png) | ![Module after the excursion](back.png) |

[Reproduce the return and compare pixels](../lunar-sites.md) · [Flight settings](../lunar-flight.md)

## Two close views

| Apollo 11, 2 m, 6 m east | Copernicus, 2 cm |
|---|---|
| ![Footprint and small craters](site.png) | ![Regolith and rock detail](copernicus.png) |
| [11 stops](site.csv) | [11 stops](copernicus.csv) |

These are frame 09 from each capture. Frame 10 switches MACRO off at the
same pose. At the landing site the six granular draws disappear, but the
grains are too small to resolve at 2 m. At Copernicus, switching off MACRO
changes 83.47% of the cropped pixels by at least three codes. The rocks
and small-scale terrain are synthetic.

Both runs used 1× sampling with the physical sky at 200 m and farther,
2× per axis at 40 m and 4× per axis at 4 m and closer. The HUD shows
selected STRATA depths even when the globe is behind the landing mesh.
The numbers describe rendering work across the frame.

Run with the offline environment from the flight guide and a populated
STRATA disk cache.

```sh
"$bin" docs/lunar --capture "$BUILD_ROOT/site" --site A11_LM --east 6 --size 960 540
"$bin" docs/lunar --capture "$BUILD_ROOT/copernicus" --size 960 540
python3 tools/reproduce/lunar/check_flight.py --frames "$BUILD_ROOT/site" --site --disk --allow-native
python3 tools/reproduce/lunar/check_flight.py --frames "$BUILD_ROOT/copernicus" --disk --allow-native
```
