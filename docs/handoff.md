# GENESIS · хэндофф

Обновлено 23 декабря 2026. Короткая передача дел для следующих сессий и людей; подробности — в [STATUS.md](../STATUS.md), план — в [ROADMAP.md](../ROADMAP.md), карта систем — в [README.md](README.md).

## Вода: плёнка под водой, дно, берег рек у моря · 26 декабря 2026

Пин `e1eb91bc` стоит на ветке движка `claude/project-thread-qqteu1` поверх `f18acca3` (PR 705 в `5.2.0`, ещё не влит): ветку не удалять, пока пин не вернётся на `5.2.0`. Сеть света на дне больше не рвётся в
стеклянные листы, и вода не встаёт стеной, пока грузится точный берег. Камера ложится на дно (15 см), плитка, которая на миг приняла море за сушу, не выбрасывает её из воды. Реку и лагуну у самого моря в открытой местности больше не красит карта
города поверх песка: там стоит вода моря (`Patch::tidal`, шейдер `Cities.h`). На границе океана и реки, какой её проводит карта, дно не поднимается порогом (`Shore::Mask::all`).

## Накат волн на берег · 23 декабря 2026

Пин `f18acca3` стоит на ветке движка `5.2.0` (PR 679, 687 и 689: ил в воде по месту, `SeaHost::murk`; цвет мутной воды по месту и видимость под водой, `NereidSea::water`): волна выкатывается на песок и отходит (`seaSwash()` и `beach()` в `NereidSea`, см. `docs/nereid/spectral-sea.md` движка). Второй экземпляр шейдера для телефонов, `PLAIN` в `examples/world/world.js`, менять вместе с движком. Низкие берега Земли теперь сходят к воде пляжем: `Heights.h`, `ashore()`. Не измерено: скорость на телефоне, вид на Windows.

## Пин движка 5.2.0: погода PHYSIS · 23 декабря 2026

Пин `62fa405f35d4666ee1f0f1a718d8d4f060ef19ec` стоит на ветке `5.2.0`. От прежнего `aba3bbed` его отделяют погода и молнии PHYSIS (PR 676), запись о прибое (PR 675), панели Studio и починка сборки clang. Сцена `examples/world` теперь берёт из PHYSIS скорость капель, видимость, ветер урагана и молнии: [weather.md](weather.md).

## Пин движка 5.2.0 · 23 декабря 2026

Пин `d9b1ccf8b0` стоит на ветке движка `feature/aiv661_nereid_run_up` поверх `5.2.0`: волна выкатывается на песок и отходит (`seaSwash()` и `beach()` в `NereidSea`, см. `docs/nereid/spectral-sea.md` движка). Ветку не удалять, пока пин не вернётся на `5.2.0`. Второй экземпляр шейдера для телефонов, `PLAIN` в `examples/world/world.js`, менять вместе с движком. Низкие берега Земли теперь сходят к воде пляжем: `Heights.h`, `ashore()`. Не измерено: скорость на телефоне, вид на Windows.

## Пин движка на ветке PR 673: прибой без зубцов · 23 декабря 2026

Пин `61c1902413ad39314e60096b2a8cce0c48abd081` — голова PR 673 движка поверх `5.1.0` (`65fd4be8`), сам PR ещё не влит: ветку `feature/aiv661_nereid_surf_lines` не удалять, пока пин не вернётся на `5.1.0`. На Linux прошли 14 тестов моря, на Mac (Metal) — оба, что запускались: `nereid_sea_renderer` и `ecs_nereid_spectral_sea_test`. Windows и скорость на телефоне не проверены. В облегчённом рисунке для телефона (`PLAIN` в `world.js`) при малом разрешении тонкие линии пены у берега рвутся на штрихи.

## Пин движка 5.1.0: светлые дальние кроны Terra · 23 декабря 2026

В `5.1.0` влит PR 671 (`65d26da9764eb923cbb8bcd05a3722b9004513df`): дальние кроны выросших деревьев больше не темнеют пятнами. При включённых тенях карточка всё ещё светлее модели: дуб на 9%, липа на 17%. На Mac голова `a8e8ac4b` прошла быструю проверку: 1077 из 1086, 7 пропущены, `aiverse_ui_viewport_tests` и `online_backend` упали и прошли при повторе. На дереве после вливания (`06a224ce`) запущены только тесты деревьев, моря, ландшафта и ветра: 139 из 139. Полной проверки этого дерева на Mac не было, она нужна перед `main` движка. На Windows `terraweave_grown_plants` раньше падал до первой проверки; исправлено, но прогон в CI к моменту вливания не закончился.

## Пин движка 5.1.0: пальма и городские деревья Terra · 23 декабря 2026

В `5.1.0` влит PR 669 (`d8f2725fee2a1033c0b4863fc70ca090c8feb7dc`): кокосовая пальма, семь городских деревьев, дальние деревья держат контур и свет ближних. На Mac голова PR прошла быструю проверку: 1077 из 1085, 7 пропущены, `model_inspector_mcp` не уложился в 30 секунд под нагрузкой и прошёл при повторе. Пока она шла, в `5.1.0` вошёл PR 668 (море). Общих файлов у них нет; объединённое дерево собрано на Linux, 21 из 21 теста деревьев, моря и механик прошли. Полной проверки на Mac для объединённого дерева не было, она нужна перед `main` движка.

## Пин движка 5.1.0: деревья Terra и веб-сборка · 23 декабря 2026

В `5.1.0` влиты PR 662 (веб-сборка фоновой компиляции шейдеров) и PR 661 (деревья TerraWeave растут к свету, листья из геометрии). Дерево файлов совпало с проверенным на Mac: 1076 из 1085 тестов движка прошли сразу, 7 пропущены, порог скорости `aiverse_tests` прошёл при повторе, `authority_server_handoff` нестабилен и на базе. Пин SDK поднят на `89c1eb64ee488a66f7acfd9475c5b7633dc6b430`. CTest на Linux в обоих числовых режимах: 309 из 309 (`export_engines` нужен пакет `usd-core`). Пальма, саванна и городские породы ещё в ветке движка `claude/terra-palm`, без PR.

## Пин движка 5.1.0: долгие кадры на Android · 22 декабря 2026

AIVERSE PR 659 влит в `5.1.0` одним коммитом `9cca2a4ccffe150db6079456fd0032beac358935` после быстрой проверки движка на Mac (1081/1081). Пин SDK поднят на него в `AGENTS.md`, `src/Api.h`, `docs/api.md`, `CITATION.cff` и `STATUS.md`. Пин приносит и остальные 158 коммитов `5.1.0` после `5c337ff1`. `consumer_check.py --target native` на пине проходит. CTest на Mac в обоих числовых режимах проходит, 261/261; `morph_parity` здесь нужен Python 3.12, под Homebrew 3.10 расходится последний бит.

Проверка на Galaxy A05s со сборкой `genesis_wild` на новом пине:
- свежая установка, medium, клавиша каждую секунду во время загрузки: 0 ANR; 60 событий закрыто во время кадров дольше 2 с; первый кадр шёл 52 с;
- повторный запуск medium: 57 программ из кэша за 0,8 с;
- mobile, 900 кадров: 34 мс на кадр, 29,1 fps.

Подробности — в [docs/bench/android](bench/android/README.md#first-launch-shader-compiles-and-not-responding). Самый первый запуск после установки по-прежнему компилирует все программы. Дальше для 30 fps с запасом нужно более дешёвое освещение земли и моря в движке для слабых GPU: одно море стоит ~27 мс.

## Lunar demo on Android phones

See tools/reproduce/lunar/{WebBudget.h,WebLean.h,WebRegolith.h,WebBlocks.h} and
docs/lunar-web/README.md, section Android phones. Measure on a real phone with the
tab visible: Chrome throttles background tabs. Triangles narrower than a pixel
cost more than pixels there, so check their count before lowering the resolution.
Close to prints smoothNormal related the pigment to 1 instead of the soil tint and
made the bed three times too dark in every profile. That is fixed.

## Boot tread away from the lunar landing origin

The Apollo 11 test projects 0.67471 N, 23.47271 E into the landing frame.
The old refinement sampled only 3 bright rib and 185 dark groove vertices
within one metre. The new mesh sampled 2866 and 5462 respectively, within
the 110000 additional vertex limit. The rover check at 40 m still passes.
The default Apollo approach shifts the camera target 6 m west at close
range. Account for that offset when comparing coordinates in the browser.

## Rover tread inspection

The WebSteps core follows the inspection point within 8 m of a wheel path or 4 m of a boot
below 35 m orbit radius. Reuse it for aim shifts under 2 m. WebTracks
retains the original route and contact masks. The native route regression
samples the Luna 21 traverse at 40 m with no EVA trail. Deep tread samples
within 2.5 m increased from 0 to 1963 within the 115000 vertex allowance.
Chrome initially crashed when VSM resized materials after the
contact draw. Allocate the second material before submission. With the
published shader pack, Luna 21 loaded at 11 m and Apollo 11 at 6.1 m
survived camera movement in Chrome WebGPU and WebGL 2. One VSM fallback
was recorded on Apollo 11. Frame pacing remains unmeasured.

## Macro ridge depth

Stage 1b06858f891dc2229b7e0d0cf0e2fbd35b131074. tools/reproduce/lunar/{Web.cpp,WebLocation.h}, docs/lunar-web/README.md, ROADMAP.md, STATUS.md, docs/delivery.json.
Native genesis_lunar_flight --test passed. Chrome WebGL 2 at 10.16 N, 111.90 E, 2 cm, level pitch, simulated 16.08 hours. Eight directions sampled. The 12 mm near plane removed broad sky gaps on the inspected ridges. A 32 km far limit made them worse and was discarded. WebGPU also sampled at 10:11. Small distant gaps remain possible. Check Safari next. Apollo 17 route data unchanged. Local only.

## Orbit heading continuity

Stage 7637a10af647d6a69605c6e9bd5128b330a223dd. tools/reproduce/lunar/{FlightCamera.h,WebLocation.h,Web.cpp}, docs/lunar-web/README.md, ROADMAP.md, STATUS.md, docs/delivery.json.
Run genesis_lunar_flight --test. The new crossing check failed before the fix and passed afterward.
Chrome WebGL 2, boots at 400 m, horizontal drag and centred wheel to 4,200 km.
Across 149 orbitView samples the old yaw dropped from 0.8067764 to 0.08 radians.
The new build stayed at 0.8067764. A separate marker round trip passed. At boots the marker was outside the view, so a scripted LRO entry followed by wheel release checked non-default heading restoration. Next verify touch and Safari. Local only.

## SDK S28 · Integrated validation

Stage d7ae70f53085f10a88988c35524713987f1fd97a. CMakeLists.txt, ROADMAP.md, docs/delivery.json and docs/morph-runtime.md. Release arm64 passed 11/11 focused CTests in 101.47 s including both plugin modes, snapshots, 216 plan comparisons, 13 offline Unreal tests and all three q1 targets. Additional grass seeds 44 and 45 returned zero crossings. Integrated serpent 42 yielded 69,892 faces twice with identical GLB bytes, 12 more than the isolated check. See STATUS.md. Check toolchain variation, connected grass bases and live editor import next.

## SDK S28 · Export checks in CTest

Stage 0ee345c6bf7b6d87caf75e6970bbf693dba3a9a4. CMakeLists.txt, docs/morph-runtime.md, ROADMAP.md, STATUS.md and docs/delivery.json.
Release arm64 with x86_64 CTest passed all eight focused tests in 51 s,
including both plugin modes and 216/216 byte-identical plans. The q1 label
ran grass (204 and 0 leaf crossings before integration) and serpent exports.
Next rerun the stricter checks with the grass and Unreal branches.

## Stage 2 · Оси поворота Walk при импорте Unreal

Этап 2ce69e194d230d037fdce941a8b8e2e7c3b97299 от f2b4ef1e. ROADMAP.md, STATUS.md,
docs/export.md, tests/unreal_import.py и tests/test_unreal_import.py.
Пройдены consumer_check native и 13 тестов Python. Первая запись отчёта
упала на float32, после преобразования в float два отчёта по пяти сохранённым
GLB побайтно совпали. На четырёх животных синтетическая проверка всех
48 перестановок осей со знаками прошла 192/192. Замена оси на ортогональную
при сохранении угла отклонена для всех 40 костей с амплитудой от 3°.
Редактор не запускался. Далее проверить реальные локальные базисы в UE 5.6
по docs/export.md. Требуется единое преобразование осей для костей ног.
Код плагина и упаковка не менялись.

## Осевые животные, сечения и стыки

ROADMAP 3 и 4. Этап `f4fd0768f8fbd29606bcf62e3d946e40b3743d6e` на `f2b4ef1e`.
Изменены src/MorphSdf.h, src/MorphRemesh.h, src/MorphLabel.h, src/MorphSheet.h,
tests/morph_axial_geometry.py, STATUS.md, ROADMAP.md и [результаты](morph-runtime.md#axial-sections-and-joins).
На обоих исходных serpent пропадало сечение a3@2.5 u. Ограничение отклонения
сплайна восстановило хвост. Переразметка по центрам граней оставила неоднозначный
стык на seed 42. Разрез по плоскости с учётом радиусов устранил дефект.

На macOS arm64 Release прошли morph_sheet, morph_q1_matrix_checks, plugin_0,
plugin_1 и `python3 -B tests/morph_axial_geometry.py "$BUILD_ROOT/morph"`.
На 42 и 43 исходный validate_q1 проверил по 126 сечений, пять стыков и одну
замкнутую компоненту. 69 880 и 70 014 треугольников. Следом проверить другие
изгибы и переходы около основания хвоста, где ошибка радиуса на 42 достигла
14,86% при допуске 15%. Полный протокол Q1 остаётся открытым.

## Ground focus and combined SDK checks

Stage bd5e7663fd5a8fb2c50f705f053c85556864f413 on 6a6d2429. See tools/reproduce/lunar/{Web.cpp,WebTerrainUV.h} and docs/lunar-web/{README.md,macro-focus.png}. Chrome WebGL 2 at 30.46349 N, 158.51842 W returned a 2 px cap and a 10 cm sharp range at 3.4 cm. Macro 1 to 3 encoded. Two orbital visits and a 3.8 m to 2 cm descent ran, with a longest sampled descent frame of 34 ms. EVA passed, tilt samples 166.80 to 167.40, LRO wheel release and marker flight passed. The 28.9 m gravel frame showed STRATA off. Next verify hatching with STRATA and check Safari.

Five focused CTests passed including both plugin modes. The x86_64 CTest driver launched a different Python architecture from the arm64 morph executable and parity failed on low float bits. Direct arm64 parity passed 216/216. Grass crossings 204 and 0, axial budget check passed, ten offline Unreal checks passed. Real editor import and Q1 geometry acceptance remain open.

## LRO approach and tilt tone

Stage f49688fae12bb3c96eecafadc1e1bc983174f4ad. See tools/reproduce/lunar/{Web.cpp,web_eva_check.cjs} and docs/lunar-web/README.md. Chrome EVA passed, the actual marker returned to 15 m after wheel release and the approach retained the crescent in a 24-frame capture. Four daylight pitches measured 166.7 to 167.1 in the green channel. The prior 166 to 121 transition reproduced in daylight. Clock follows initial longitude. Next check a cold Safari flight.

## Stage 2 · Проверка шага при импорте Unreal

Этап 3414880b3b4948ac46c6acdb094fa6dec1641b18. ROADMAP.md, STATUS.md,
docs/export.md, tests/unreal_import.py и tests/test_unreal_import.py.
Пройдены consumer_check для native и 10 тестов Python. Два запуска
предварительной проверки на пяти сохранённых GLB дали побайтно одинаковые
JSON. Четыре животных, 44 кости ног, шесть углов на кость. Синтетический
отчёт по этим данным прошёл сравнение. Тесты отклоняют пропуск кости,
остановку и сдвиг шага. Unreal Editor не найден. Далее выполнить процедуру
из [docs/export.md](export.md) в UE 5.6 и проверить имена костей и допуск
2° или 5% по реальному отчёту. Повороты с одинаковым углом вокруг разных
осей неразличимы. Код и упаковка плагина не менялись.

## Бюджет осевых животных

ROADMAP 3 и 4. Этап `90ed46f76be23ec7c35eb151972e77f17b56db9a`, база `6949b146`.
В `src/MorphRemesh.h` для тела без дополнительных органов, кроме шеи,
головы, хвоста и сенсоров, стандартный бюджет снижен до 80 000.
В `tests/MorphSheet.cpp` проверены исключения для растений, конечностей,
игрового профиля и отключённого ограничения. Обновлены ROADMAP.md,
STATUS.md и [результаты замеров](morph-runtime.md#axial-animal-budget).

На macOS arm64 в Release прошли morph_sheet и morph_q1_matrix_checks.
`python3 -B tests/morph_axial_budget.py "$BUILD_ROOT/morph"` подтвердил
на serpent 42 и 43 снижение числа треугольников с 93 222 и 92 960
до 69 840 и 69 834. В обоих GLB есть метки всех шести частей, ошибок
гладкости и предупреждений мешера нет. Проверки пакетного плагина
в обоих числовых режимах запущены отдельно. Дальше проверить сечения,
границы частей и швы у fish. Полный протокол Q1 остаётся открытым.

## Lunar shadow range, polar sampling and macro focus

Stage c594b483d149c2fc3d8183ce1068da68d6ba5518. See tools/reproduce/lunar/{Web.cpp,WebGround.h,WebShadows.h,WebLocation.h,WebOrbit.h,WebGrains.h,LunarGravel.h,WebTerrainUV.h,web/,web_check.js,web_eva_check.cjs,web_hardware_check.cjs} and docs/lunar-web/README.md. Built the browser target. Chrome EVA passed including a 1.1 m tilt from 1.04 to 3.08 mm shadow texels. The initial macro JSON parse failed on .88 and was corrected. PRISMA encoded all three levels with 2.000, 0.085 and 0.056 m focus. Marker flight, wheel release and two streamed LRO pairs passed. Nine hardware views passed before the final polar filter and unoccupied grid refinement. Native track fixtures and orbital transfer checks passed across 200 views and 2,470,505 rays. The original pole ring reproduced at 79 N and 178 E. Filtering reduced its contrast. A single 2 cm skyline check at 26.24404 N had no obvious gaps with DOF. The 49 simulated rays at 80.74717 N, 178.22508 E crossed shadow from relief 30 to 49 km away. No identical sun and yaw replay. Next check residual polar edges, the angular lip near 5.22690 N and Safari.

## Lunar approach, stone surfaces and LRO flight

Stage 8bf3f5d724f3098787308623e7ddf9fd19f69fcb. See tools/reproduce/lunar/{Web.cpp,WebGround.h,WebGrains.h,LunarGravel.h,web/,web_hardware_check.cjs,web_eva_check.cjs}, docs/lunar-web/README.md and basalt-close.png.

- Initial staging still finished synchronously on crossing 270 km. Keep the staged build through descent. Chrome WebGL2 at 980 × 550 recorded a worst animation interval of 67 ms, 50 ms on repeat and 33 ms approaching the soil. Check full-size Safari next. Geometry uploads and local walking rebases can still block.
- Built both web targets. Nine hardware cases, LRO fly-in, hidden exit button, wheel release and rock proximity passed. Separate click flight reached 15 m and returned to 4,200 km. Fourteen native route fixtures passed. EVA first timed out on the slope after a fixed delay. Waiting for the actual 2,100 m camera pose passed EVA including the tilt check.
- Rock bounds approximate the centre ray. Basalt relief and the LRO attitude are illustrative. No new simulation or raw input dispatch.

## Lunar inspection and macro focus

Stage 892287c92773a57b5c1d43a2b100acd595345380, Pages a46b8781a6ce0d8936440b037ff93d552fb1c4f8. See docs/lunar-web/README.md and tools/reproduce/lunar/{WebLocation.h,WebGrains.h,LunarGravel.h,WebTracks.h,WebAtlas.h,WebGround.h,WebRegion.h,Web.cpp,web_lro.mjs}. Regenerate atlas.bin with web_atlas.py for LATLAS02.

- Initial LRO decode entered a ground-only radius lookup and the first model used unsupported WebP textures. Skip ground contact for orbital families and bake PNG maps. Chrome WebGL2 loaded, rotated, zoomed, returned and reopened the model. The scheduled job was manually exercised successfully. Its data is predictive.
- Reserving detail across the route initially undersampled Luna 17 cleats. Rebalanced nearby cells and passed all 14 native route cases, including midpoint coverage. WebGL tested nine equipment contacts and the new LRO and macro regression. WebGPU EVA passed. At 2 cm clearance over Titov the measured horizontal focus moved from about 20 to 75 mm with pitch reduced from .68 to .064 radians. Captures in docs/lunar-web/{lro-inspect,titov,macro-focus,yutu-route}.png.
- Follow up with Safari memory and timing measurements for the larger 14.7 MB deferred pack. The focal ray intersects the terrain under rocks. No claim of per-rock picking or survey accuracy below the DEM scale.

## Lunar terrain, mission cards and motion

SDK stage e839975f93fb41f57631c27a4590f071f1e9eec5. Pages f0305b770a6fdf799c1c68a366bc0a04380f32a7.

- Under tools/reproduce/lunar, WebGround.h, WebTracks.h, WebRegion.h, WebHardware.h and WebSteps.h own terrain impressions, fitted supports and the Tranquility Base apron. WebLamps.h, WebSun.h, WebShadows.h and WebCraterLabels.h cover light and labels. Web.cpp connects them to the shared renderer. Craft.h and CraftTextures.h include the new hardware detail.
- web_cards.py, web/markers.js and web/index.html supply the catalogue and status overlay. lro_feed.py and .github/workflows/lunar-ephemeris.yml refresh JPL trajectory estimates. No telemetry or invented live rover motion. Review Chang'e 4 again before 2027 jan 20.
- Final Chrome WebGL hardware run passed all 71 sites at 14 m. Early failures included 14.55 mm at the Apollo 12 flag base after tread refinement. Protecting the flag base reduced maximum separation to 0.57 mm. Verified 79 GLB contact regions and 14 native route cases, 110 cards, visibility and orbit checks. WebGPU EVA passed. Captures in docs/lunar-web show Tycho and the Apollo 11 seismometer. Initial Tycho test timed out because the bookmark was 126.235 km and the test waited for 126.001 km. The corrected bound passed.
- Some complex ground patches fall back from STRATA to full geometry. Polar projection scale stayed fixed through the reported zoom stops but the exact historical angle was unavailable. No claim of Safari parity for this stage. Next check the outstanding historical routes and landing attitudes in docs/lunar-web/audit.md and validate night lighting on Safari.

## Regional dusk and impact follow-up

Stage c7244d6e73371bfea885626a2f797f034c0ed927. Pages c8d95a64c416d9b99df603968403bc2daa640f3c.
Under tools/reproduce/lunar, Web.cpp anchors the clock to the starting longitude and WebShadows.h holds survey coverage through pitch. WebGround.h, WebHardware.h, WebCraftExport.cpp and web_craft.py keep illustrative debris outside an uneven rim. See docs/lunar-web/README.md for the finite coverage and reconstruction limits.

Chrome WebGL 2 web_hardware_check.cjs passed 25 impact locations. Chrome WebGPU web_eva_check.cjs passed both clock modes and EVA with zero shader misses. The added slope test first timed out reusing the clock page. In a separate WebGL 2 page it passed with 2.205574 m texels at five pitches (2100 m). Three 3900 m captures gave 4.102126 m. Next check both locations on Safari and inspect distant edge aliasing.

## Lunar inspection and EVA

Stage 24409ff9826de6f7ce75539f785b2e6d8d2c2278, Pages a356ca424f37727b14d186653d3f645283dfe08e.
The SDK keeps its engine pin. Shared renderer follow-up is AIVERSE PR #656 for 5.1.0.
Under tools/reproduce/lunar, Web.cpp, WebShadows.h and WebLamps.h handle the camera and lighting.
Craft.h, WebHardware.h, web_apollo.py, web_suit.py and docs/lunar/craft supply the models.
WebSteps.h and WebSuit.h hold the trail and pose. FlightCamera.h and FlightTouch.h route input.
See docs/lunar-web/README.md for reproduction. Initial checks found an overlapping Apollo 16
marker and missing WebGPU permutations. Co-located anchors now share visibility, and the
60-program pack compiled. WebGL 2 hardware checks passed 71 locations including impacts
(maximum gap 0.598 mm, penetration 6.933 mm). 79 initial support regions passed.
A Safari Surveyor tilt fixture on the earlier lighting build retained jitter and temporal
resolve at all five stops. Final Chromium WebGL 2 and WebGPU EVA checks passed with the
NASA rig including sound toggling, sprint, jump, marks and exit. Native WebGPU recording
reported zero new programs on replay. The first-person visor limits are approximate.
Next verify the complete build on iOS Safari and profile long runs with the trail full.

## Луна · дальняя тень под курсором

Код `64d5fbbadfc6b36eeb614f77fb2ab5b2ece36d1f`. [Pages](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?v=030426b) `030426bdd4f4e19110838322c9429dff78ca5219`. Обе страницы и пакеты сверены.
В `tools/reproduce/lunar/Web.cpp` и `WebShadows.h` расширена глубина в сторону Солнца. В первой попытке тень терялась на высоте 126 м. Добавлена оценка дальнего горизонта по рельефу. [Замеры](lunar-web/README.md#distant-crater-shadows) в `tools/reproduce/lunar/web_shadow_flight.cjs`. 29 замеров под курсором на каждом бэкенде прошли. Проверены 16 м, 2 см, flight, в Safari измерены интервалы подачи кадров. Далее проверить частичное перекрытие диска Солнца на других склонах.

## Луна · тени на рассвете

Код `1ecf125591c239f7f7940198afb6e0c2545845a8`. [Pages](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?v=9363585) `936358562c04ecd21c07df2a52f470a5d4ce9cec`. Обе страницы и пакеты сверены.
В `tools/reproduce/lunar/WebShadows.h` ограничена фильтрация, расширен охват склонов. [Проверка](lunar-web/README.md#aerial-shadows) в `tools/reproduce/lunar/web_shadow_flight.cjs`. Предыдущая сборка провалила проверку задержки. В первой попытке наклон не успел примениться полностью, поэтому тест теперь ждёт поворота и проверяет высоту. На высоте 10,825 км p95 при зуме в обе стороны 51 мс WebGPU и 17 мс WebGL 2. Пройдены запуск и резервные режимы, сенсорная эмуляция обоих режимов, 16 м, 2 см и flight. Safari прошёл один цикл до горизонта и обратно. Пиковый прирост 1880 МиБ, на возврате 1549 МиБ. Далее проверить повторные циклы памяти и обзор с другим азимутом в Safari.

## Луна · сенсорный ввод

Код `17d5d6beb8a92ebe9a056910b51630ed5d23ccce`. [Pages](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/) `ad5e4432d05852fe58dee342e0ac43fb31def3bb`. Обе страницы и пакеты сверены. [Кадры и жесты](lunar-web/README.md#touch-controls).

В tools/reproduce/lunar файлы FlightTouch.h, FlightCamera.h и Web.cpp используют контекст LunarFlight.Touch, слоты касаний и оси InputFlow. web/index.html и web/markers.js дают геометрию кнопок и выбор строки. В Flight.cpp подключён CheckFlightTouch.h. В отдельном нативном запуске verifyCamera, verifyWebLocation и verifyFlightTouch прошли, включая смену привязки и сброс фокуса. web_backend_check.cjs прошёл локально. web_touch_check.cjs прошёл в Chrome с эмуляцией сенсорного ввода, 390×844 и 844×390, на WebGPU и WebGL 2 локально и на сайте. Два запуска Chrome остановлены на browser.newPage до навигации, успешный повтор WebGL 2 на сайте использовал v=ad5e443. Далее проверить реальные iOS и Android, одновременное изменение ориентации и касание.

## Луна · единый веб-плеер

Код `f653c536b34c87380bf0fca1c4d0517302dd2a7b`. [Pages](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/) `ffa94d88dbd24cd9332f5749c67983e192ff9da0`. Корень и прежний адрес vsm обслуживают идентичный плеер. HTML, JS, WASM и WGSL сверены.

В tools/reproduce/lunar скрипт web_gpu_build.sh указывает AIVERSE_WEBGPU_PACK, Web.cpp передаёт 32 логических слота на время инициализации и восстанавливает адрес. Выбор адаптера и откат принадлежат PlatformWeb. web_backend_check.cjs прошёл локально и на сайте. Chrome выбрал WebGPU (первый и повторный lunar-ready на сайте 2189 и 191 мс), Surveyor 5 на 11 м получил SunVSM. Отключение API, отказ загрузки WGSL и gfx=webgl2 дали STRATA на WebGL 2. В Safari 18.6 спуск до 2 см, наклон и возврат на сайте прошли, пик прироста 1882 МиБ. Далее проверить настоящий Safari с WebGPU и поддержку STRATA в следующем движке. [Сборка](lunar-web/README.md#virtual-sun-shadows).

## Луна · контакт опор и рассвет

Код `481cc361042bc2d0e0e63eeea51849ef5e17e0a2`. [Pages](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?site=Surveyor5&distance=11&time=13&v=ec16af1dd35fbec7fa0858829e73ce2f1c2d3294). Обе страницы, скрипты и новые пакеты сверены. [Кадры](lunar-web/README.md#orbital-markers).

В tools/reproduce/lunar файлы WebHardware.h, Web.cpp, WebGround.h и WebTracks.h ставят модель по уклону и сохраняют грунт под опорами. Craft.h исправляет ALSEP и SLIM. web_craft.py, WebCraftExport.cpp, web_stage.py и web/markers.js обслуживают 17 семейств. Первый замер после upload читал пустую сетку. Замер до upload показал 15 случаев пересечения со следами или уклоном соседнего прибора. После исправления web_hardware_check.cjs прошёл 46 моделей и одну точку падения, 8967 образцов, зазор до 0,593 мм, погружение до 6,933 мм. Surveyor 5 проверен в пяти парах ракурсов GL и VSM, web_check.js прошёл 18 кадров.

WebShadows.h сохраняет тени при пересечении 450 м, скачок доли тёмных пикселей на рассвете упал с 16,6 до 0,5 п.п. или ниже. WebTerrainUV.h сокращает повторы грунта. Safari, три возврата на орбиту, прирост 1496/1528/1527 МиБ, пик 1899 МиБ. Далее проверить контакт за пределами центральной сетки, резкое перетаскивание в WebGPU и границу фильтрации грунта.

## Луна · солнечное время и перекрестие

Код `357d2824960880655543b664e8a8ca17c33bbd0c`. [Pages](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?v=cab2158fdff1bf93ff059f82ef949121106fd2c7). Обе выдачи HTML, JS и WASM сверены. [Кадры](lunar-web/README.md#local-solar-time).

В tools/reproduce/lunar файлы FlightCamera.h и WebLocation.h задают InputFlow SolarTime, SolarReset и поворот вокруг лунной оси. Web.cpp передаёт направление диску, рельефу и освещению. В web/index.html добавлены часы и курсор 25×25 с центром 12,12. Время условное, без календарной привязки и сезонного склонения. Далее проверить свет на крутых полярных склонах.

Прошли verifyCamera, verifyWebLocation, web_check.js в Chrome для 18 поз и ?check=clock для четырёх перемоток. Камера сохраняет позу. Варианты time=0 и 12, возврат к 16:28, SVG и точка наведения проверены отдельно от кадров. В WebGPU на следе в 00:00, 08:00, 12:00 и 16:00 было 24 вызова VSM без подмены. На утреннем и вечернем кадрах тени меняют сторону.

## Луна · наведение фонаря и наклон у поверхности

Код `5a8f1c8d1767093597847ac1cb982224291be5bf`. [Pages](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?v=a593a0b9ed7e17bed76caf28a83209f8a458af4f). Сверены публичные HTML, JS и WASM обеих сборок. [Кадры](lunar-web/README.md#rendering).

В tools/reproduce/lunar файлы FlightCamera.h, WebLamps.h и Web.cpp отвечают за AimBeam, масштаб и экспозицию. WebLocation.h, WebAtlas.h, WebGround.h и WebGrains.h задают дальность, интерполяцию DEM, атрибуты грунта и порционное обновление. web/index.html и web/markers.js учитывают диапазон 625–270 км.

Нативные verifyCamera, verifyWebLocation и check_web_tracks.py прошли. В Chrome web_check.js прошёл 18 поз и отдельно 9 с ?check=beam. Приёмка в свежих сеансах после закрытия страницы в долгом сеансе. На высоте 2 см три положения курсора дали отклонение центра света до 18 px при 1280 × 720. На 114 м при −0.79901°, 15.51270° средняя яркость без интерфейса упала со 177 до 165 в последних двух сборках при одинаковой позе. check_powder_edge.py дал 0,97 для WebGL и 0,99 для WebGPU. Среза горизонта не видно в двух парах WebGL на −13.33167°, 25.25138°. В Safari за три цикла на опубликованной странице прирост достигал 1892 МиБ, при возврате 1528/1493/1492 МиБ. Цель 1 ГиБ остаётся открытой.

Дальше проверить границу камней при радиусе 1200 м и высоте 2 см, освещение у терминатора и контраст двух оболочек на 500–350 км. При повороте на 0,06 рад стабилизация около 1,09 с. Сравнение со старой опубликованной версией прервалось закрытием страницы. Ускорение не подтверждено.

## Луна · три режима орбиты

Код `e91a320dbc0bcf75ef32f4cab0eaedfd8578b607`. Pages `0b446f6e86f8b42bac69d8e1b53ac7d24e2acb37`. Публичные HTML, JS и файлы WASM сверены для обеих сборок. [Примеры](lunar-web/README.md#orbital-appearance). В tools/reproduce/lunar файлы WebOrbit.h и web/index.html включают по умолчанию нейтральное альбедо. orbit=photo сохраняет цвета, orbit=relief отключает выборку цвета на сфере, загрузку дополнительных цветовых JPEG и атлас под них. Стартовый GLB тот же.

web_orbit_check.js прошёл 200 ракурсов, 2 470 505 лучей и три режима передачи. В Chrome девять кадров на 4200, 1200, 430 км. На контрольном маршруте 32 JPEG и 7 775 413 байт в grey и photo, 16 и 4 944 838 в relief. Неверный параметр даёт grey. Без карты моря почти пропадают. web_check.js прошёл 18 поз, ошибки STRATA 0, дрейф 0,0037 мм, повторный запуск 351 и 1566 мс. check_powder_edge.py прошёл для WebGL и WebGPU, 0,93 и 0,97. Следующий шаг — уточнить рельеф на 430 км без загрузки всей карты в память.

## Луна · масштаб под курсором и непрерывность песка

Код `cf3e2bd3b70be5d0623bdb14c5a9f27e25b43e0a`. Pages `ca18496ca9e0c7d4a67e7a21871bfe5b181375cb`. Обе страницы и пакеты сверены с опубликованными. Сборка использует прежний закреплённый движок.

В tools/reproduce/lunar изменения FlightCamera.h, WebLocation.h и Web.cpp удерживают точку колеса через InputFlow, WebGround.h и WebTracks.h уточняют сетку у пятки, WebGrains.h и WebTerrainUV.h согласуют координаты, оттенок и нормали. PRISMA управляет тилт-шифтом по высоте и наклону. В промежуточной версии нечётная высота окна смещала цель на орбите. Проверены центральные пиксели 800×595 и смещённый курсор 1280×720. verifyCamera и verifyWebLocation прошли. web_check.js в Chrome прошёл 18 поз, возврат 40 м → 2 см → 40 м с ошибкой 0,0069 мм. check_web_tracks.py прошёл 61 225 проверок контакта. CTest plugin_0 и plugin_1 прошли повторно.

[Сравнение склона](lunar-web/README.md#slope-regression) при высоте 10 см. Диагностическое отключение сетки пыли убрало прямоугольник. В первой правке на общей карте 512² упал контраст по бокам до 2,90. На общей карте 1024² check_powder_edge.py показал 8,97 и 9,65 в WebGL, 10,94 и 11,31 в WebGPU. Отношение 0,93 и 0,97 вместо 0,47 и 0,54. У следа на 79, 25 и 2 см SunVSM не включал резервный режим. В WebGL обычные тени. Следующие проверки — повторяемость на среднем плане справа, длинная ходьба с переносом локальной сетки и бюджет Safari.

В Safari после трёх возвратов на орбиту прирост процесса WebContent составил 1855, 1789 и 1788 МиБ. Пиковый прирост 2089 МиБ. Цель 1 ГиБ не достигнута.

## S27 · перенос тепла, трава и проверка импорта

Код `191978450044e224927522dcc3a8bb142d38c72d`. [Диона](dione/evolution.md), tools/reproduce/dione/ocean.py, tests/dione.py. В 36 сценариях проверены энергия в пути, независимая квадратура и предел нулевой задержки. Локально plugin_0/1, migration_parity и dione_parity 4/4. Дальше проверить зависимость от начального заполнения резервуара.

[Трава](plant-memory.md), src/MorphSheet.h, tests/morph_plant_exports.py. На 42 и 43 по 73 944 треугольника, углы и нормали прошли. morph_sheet, morph_q1_matrix_checks 2/2. Полная Q1 остаётся открытой из-за пересечений у общего основания и двух пар листьев на 42, без роста числа пересечений на одинаковой архитектуре.

[Unreal](export.md), tests/unreal_import.py и tests/test_unreal_import.py. Пройдены 7 проверок Python и unreal_import_offline. Два экспорта по пять GLB дали одинаковые отчёты, пять повреждённых вариантов отклонены. UE 5.6 не запускался. Нужна проверка импорта и шести отсчётов в редакторе.

## Луна · орбита, следы и движение

Код `a0a62e008b949cc25c5a5168c47f369e03800b10`, Pages `80d439deabf02e804c92c1a67f2bdbcb3a0181e6`. [Кадры и ограничения](lunar-web/README.md). Файлы в `tools/reproduce/lunar/` включают WebTracks.h, WebGround.h, WebGrains.h, WebOrbit.h, WebShadows.h, WebLocation.h, FlightCamera.h, Web.cpp, web/index.html, web/markers.js и web_stage.py.

При выключенных тенях оставался периодический рисунок за пяткой. Вытесненный грунт теперь использует три масштаба GenNoise. Сетка под подошвой уплотнена до 72 делений, профиль ската и граница цвета разделены. Для сборки добавлена недостающая зависимость GenNoise.cpp после ошибки линковки. Проверка check_web_tracks.py прошла на пяти точках, 66 475 проверок контакта, граничных рёбер 1280. web_orbit_check.js проверил 200 ракурсов и 2 470 505 видимых лучей. Повторно проверены отпечатки WebGL и WebGPU. Радиус камней учитывается по всему контуру, включая 1334 пересечения кромки при проверке на сетке с радиусом 6 мм. Промежуточная сборка теряла MACRO после освобождения индексов на CPU. Признак пустого участка теперь сохраняется до загрузки. Маршруты и точность реконструкции описаны в документации.

На предыдущей итерации с теми же ресурсами пиковый прирост WebContent в Safari составил 2096 МиБ за три цикла. Далее измерить вклад орбитальных буферов и сократить их до видимых страниц. Цель 1 ГиБ не достигнута. Остаются ограничения детализации дальних склонов, покрытия теней у горизонта и стабильности фрагментов при смене локального начала координат.

## Луна · зернистость MACRO 3

Код `42c747808973e02762704db1d61af3893ec95071`, Pages `871d7fbefa9bc3640fa0822e2e570145491470a1`. В tools/reproduce/lunar/WebGrains.h одно процедурное поле определяет оттенок и нормали. Сравнить [WebGL 2](lunar-web/regolith.png), [WebGPU](lunar-web/regolith-vsm.png) и [низкую камеру](lunar-web/regolith-low.png). Публичные JS, HTML и WASM сверены с локальными сборками. В tools/reproduce/lunar/web_safari_memory.py добавлен --cycles 3. На Safari 18.6 через локальный сервер три спуска с наклоном вернули прирост WebContent к 1549, 1555 и 1546 МиБ при пике 1722 МиБ. На WebGPU проверены виртуальные тени. Дальше уменьшить память орбитальных ресурсов и проверить дальние склоны на скользящем ракурсе. Сравнение с референсом визуальное.

## Луна · память Safari

Код `233c950478e21620aaa3a48d26eb6f5e1a6e29fc`, WebGL Pages `321176ab77e77648e934e5db51d49c8b008f9e7c`. [Регрессия Safari](lunar-web/README.md#safari-graphics-memory-at-the-horizon), tools/reproduce/lunar/{WebStrata.h,WebIndexPages.h,Web.cpp,web_safari_memory.py,web/strata.js,web/index.html}. В Safari 18.6 системный учёт показал до 29 ГБ графической памяти. Объединение выбранных индексов в один диапазон устранило скачок на проверенных маршрутах. На сайте после 8 с с наклоном в MACRO 3 и возврата на орбиту максимальный прирост WebContent за цикл был 1940 МиБ. На 303,2 м после остановки измерено 949 МиБ. Не считать 1 ГиБ достигнутым. В WebGPU пропуски кадров приводили к старению обратной связи виртуальных теней, поэтому ожидание перенесено за пределы кадра. После исправления Chrome Metal на 2 см показал 23 приёмника и возобновление после движения. Дальше измерить память нескольких циклов, проверить размер орбитального атласа и буферы смены размера окна.

## S26 · Диона, растения и экспорт

Код `29d2b2b0c65a73cbd16ab6b763d4026c3daeebc6`. [Сценарии Дионы](dione/evolution.md), tools/reproduce/dione/ocean.py, tests/dione.py. Проверены 117 сценариев, 435 состояний и баланс энергии. Два числовых режима, locking, migration_parity и dione_parity прошли 5/5. В 36 вариантах с миграцией за 9 млрд лет океан замерзает. Следующий шаг — учесть запаздывание теплопереноса и проверить переменный нагрев.

[Растения](plant-memory.md), src/MorphSheet.h, tests/morph_plant_exports.py. Восемь GLB декодированы последовательно, пик RSS 422,3 МиБ. Топология травы исправлена, Q1 по углам и нормалям остаётся открытой. morph_sheet и morph_q1_matrix_checks прошли 2/2. [Unreal](export.md), tests/unreal_import.py и tests/test_unreal_import.py. Проверены пять GLB и три случая обработки отчёта, но UE 5.6 отсутствует. Запустить импорт в редакторе и проверить шесть поз каждого клипа. Совместный CTest для plugin_0/1, morph_sheet, dione_parity и unreal_import_offline прошёл 5/5.

## Луна · масштаб виртуальных теней

Код `f55ad8ab8ed6946437ff20e7ef28fbb8a5361d02`, Pages `dd27c6ce0bdcbf57e24f998a5d7bbb4ee7a7bc15`. В tools/reproduce/lunar/Web.cpp масштаб камеры и геометрии плавно растёт до ×128. Для ближних теней используются узлы в пределах ±61 м. [До](lunar-web/vsm-before.png) и [после](lunar-web/vsm-after.png) при 13,73760° 24,90553° и дистанции 2 см. На Chrome Metal получены 32 страницы, 240 вызовов отрисовки источников и 32 приёмников, без отказов. Проверка 16 м → 2 см → 16 м дала 6 → 21 → 6. Промежуточный вариант однажды потерял GPU, на двух финальных маршрутах не повторилось. Далее профилировать обновления страниц в покое и при перемещении.

## Луна · виртуальные тени и возврат на орбиту

Код `4250c561276ab1cbd05f11c6eb89599a36845361`, Pages `defe2217a31d15ae6220d5316bd0fc917901ff6f`. [Сборка, кадры и тесты](lunar-web/README.md).

В tools/reproduce/lunar за WebGPU отвечают web_gpu_build.sh, Web.cpp, WebShadows.h и web/index.html. При TAA движок отклонил SunVSM, с FXAA и комплектом из 39 программ WGSL пропуски шейдеров устранены. Публичный Chrome на Metal показал 4 вызова приёма теней на 16 м и 19 на 2 см, без fallback. Орбита через 2,1 с, данные поверхности через 5,9 с, между снимками 21,6 с со стабилизацией. До 24 м используется локальная область SunVSM. Потоковая STRATA доступна отдельно на WebGL 2 с обычными тенями. Для Metal в Flight.cpp проверен отдельный кадр Коперника на 2 см, 16 страниц и 36 вызовов отрисовки источников тени.

WebGrains.h и WebTerrainUV.h сглаживают переходы около метра и 590 км. На 29 кадрах разброс градиента яркости у орбитальной границы изменялся 2,63 → 2,54 → 2,59. WebOrbit.h, WebStrata.h, web/strata.js ограничивают загрузку. Web.cpp и Flight.cpp освобождают отложенные ресурсы. В публичной версии WebGL 2 за цикл орбита → 2 см → орбита число карт глубины оставалось 7, буферы 82 → 225 → 83 МиБ, пик RSS рендерера 872 МиБ. Рост до 20 ГБ не воспроизведён, локальный холодный запуск достигал 1081 МиБ. Далее проверить исходный наклон на 13,73760° 24,90553°, задержки при перемещении и совместимость STRATA с WebGPU в движке.

## Луна · свободный полёт и реголит

Код `391913a715adbb24b9d0c8b23e2b95ef0dfbbe6e`, Pages `443f5169ed89d55b9a693cb0a5c2ae8110298804`. [Кадры и воспроизведение](lunar-web/README.md), [наклон мышью](lunar-web/walk.png).

В `tools/reproduce/lunar` управление ведут FlightCamera.h и WebLocation.h. WebGround.h и WebRegion.h объединяют рельеф. В промежуточных версиях оставались шов прямоугольника, растяжение треугольников и размытие глобуса. Проверили 1,2 км у Аполлона и Коперника и 1134,2 км с WebOrbit.h и web_orbit.py. WebStrata.h, WebIndexPages.h и web/strata.js читают индексы из IndexedDB по видимости и экранной ошибке. Вершины остаются в памяти. В раннем прогоне 15 из 494 движущихся кадров использовали резервную геометрию. WebGrains.h строит частицы во время полёта. Мелкий рельеф синтетический.

Native flight --test и четыре теста lunar/dione прошли. В Chrome web_check.js прошёл 11 ракурсов. На 2200×1234 проверены 11 видимых тайлов, 16 и 5 м, 88,9, 8,5 и 2 см. На Pages первый кадр и подготовка площадки заняли 1962 и 5934 мс, повторно 418 и 1484 мс. Все 16 видимых карт повторно пришли из кеша. Проход D на 40 м дал 516 кадров без смены высоты на 225 м. На смене локального начала координат была пауза 647 мс.

Дальше вынести сборку следующего участка в фоновую задачу, удерживать положение частиц и аппарат между участками, убрать вытянутые грани крупных обломков. Проверить пик памяти с учётом GPU. Цель в 1 ГБ пока не подтверждена. В WebGL 2 остаётся обычная направленная карта теней.

## Луна · от орбиты до 2 см в браузере

Этап `2ace203b700654f7a709a43db7c29efc00b1d11a`, Pages `bd0df02ccd4ae8c36e2541cf98c964de6027bbb1`. [Кадры и управление](lunar-web/README.md), [подготовка STRATA и память](lunar-strata.md).

В `tools/reproduce/lunar/` файлы Web.cpp, WebGround.h, WebRegion.h, WebShadows.h и web/index.html отвечают за полёт, материал и тени. web_assets.py и web_stage.py готовят 2,31 МБ до первого кадра и ещё 3,82 МБ в фоне. В Chrome 1280×720 локально 419/285 мс до первого кадра, 875/711 мс до площадки. WASD, колесо, перетаскивание, H, 250 км, 5 км, 40 м, 5 м и 2 см проверены. Первая версия зависала на 68 с при компиляции аналитического зерна. Карты BAKED устранили задержку. WebGL 2 использует обычную направленную карту теней.

В Flight.cpp, Terrain.h, OrbitGrid.inl и SitePatch.h подключены подготовленные страницы. Пройдены четыре локальных теста lunar/dione, нативный --test, две серии Metal по 11 точек и контроль STRATA off. Проверка памяти measure_flight.py --motion-only завершилась кодом 1. С подготовленными страницами максимум 1 563 МБ на Apollo 11 и 1 533 МБ у Коперника. Следующий шаг — отделить память резервных индексных буферов от резидентных страниц и повторить оба маршрута. В WebRegion.h нужно убрать зависимость размера кратеров от радиуса вокруг цели и проверить края на 5 и 250 км.

## Apollo 11 · Материалы и масштаб зерна

Этап ed1d4a4766ccc971bb5d3c6773c751f8e921dfd7. [Кадры и таблицы](lunar-budget/README.md), [публичная версия](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?v=cbbd6c9). В tools/reproduce/lunar проверены Craft.h, CraftTextures.h, LanderFoil.h, FoilLoad.h, web_assets.py. Полные PBR-карты у 10 материалов, тест CheckHardware.cpp проверил 16 примитивов и 8 панелей. Первая сборка не скомпилировалась из-за пространства имён regolith в проверке камеры. После исправления прошли --test, hardware, materials, charts и CTest 4/4. На Metal маска таблички вызывала повторную сборку шейдера TAA. Обрезка по печати подняла скорость 12,2 → 181,2 кадра/с при 960×540 за 120 кадров без чтения изображения. В Chrome проверена публикация cbbd6c9, запуск 3,34/0,96 с.

Flight.cpp, SitePatch.h и Regolith.h ограничивают реальные материалы. Две серии по 11 кадров прошли check_flight.py с 14 и 17 отрицательными контролями. На площадке 16 м шесть вызовов MACRO 1, у Коперника на 8,5 и 2 см MACRO 3. Оба замера памяти завершились с кодом 1. В горизонте 966–967 МБ, спуск Apollo до 1140 МБ, Коперник до 1514 МБ. Далее проверить GPU-резиденцию при смене карт и рельефа на обоих маршрутах. Ранние кадры и замеры предыдущего этапа доступны в истории Git.

## Демонстрация Apollo 11 · Грунт, освещение и веб

Этап 96401e2564f80ad7f4199d3fba4dfdadd80ed0e5. [Демо](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/), [профиль и кадры](lunar-budget/README.md), [запуск](lunar-flight.md). Исходники в tools/reproduce/lunar. За движение отвечают FlightCamera.h и InputFlow, за рельеф SitePatch.h, LunarGravel.h, Terrain.h и Regolith.h, за фольгу LanderFoil.h. Сборка web_build.sh, упаковка web_stage.py, ветка gh-pages содержит только сайт. После изменений обновить её отдельным обычным коммитом. В Chrome с публичного URL 3,18 и 0,84 с, проверены WASD, колесо, TAA и небо.

На Mac прошли genesis_lunar_flight --test, hardware, materials, charts, CTest lunar и dione 4/4, check_flight.py --adaptive --allow-native для Коперника и Apollo 11 (--east -5), по 11 кадров с 14 и 17 отрицательными контролями. --check-ground сохранил 389 камней и 3894 размеченных ячейки. Сняты горизонт Коперника с 2 м и повторный Apollo с 16 м. Последний отличается от контрольного кадра максимум на один код канала.

Обе проверки памяти measure_flight.py и measure_demo.py завершились с кодом 1. При 960×540 пиковая память процесса в виде с горизонтом 959 МБ, на полном спуске до 1615 МБ, при экспорте PNG до 1308 МБ. Далее измерить перекрытие выгрузки GPU, загрузки карт и движущегося участка. Проверить угловатые гребни в браузере, прямоугольную табличку модуля и потерю мелких деталей на дальнем плане.

## Демо Луны · Аппараты и память

Этап 24674810d1a3f3ab494e769f3ff40a8cc69cc681. [Кадры и замеры](lunar-craft/README.md), docs/lunar/craft/{enamel.png,foil/folds.png}, tools/reproduce/lunar/{Craft.h,CraftTextures.h,FoilLoad.h,Terrain.h,CMakeLists.txt,CheckHardware.cpp,CheckMaterials.cpp,measure_memory.py}. Геометрия посадочной ступени NASA расширяется при загрузке до 59 568 треугольников. Исправлены нормали, касательные, опоры и масштаб параметров PBR. Сгенерированы две исходные карты. У золотой и серебристой изоляции один комплект 2048².

На Mac прошли genesis_lunar_hardware, genesis_lunar_materials и genesis_lunar_flight --test. Сняты Apollo 11, Chang’e 3, Surveyor 7. На Metal с прогретым кэшем A11_LM 16 м 960×540, 18 291 страница STRATA, пиковый footprint 5,127 → 3,825 ГБ, RSS 6,267 → 4,448 ГБ. Повторный запуск через measure_memory.py дал 3,839 ГБ. После --check-ground остались 392 камня и 3873 ячейки следов, 59 изменившихся пикселей. Проверено восстановление иерархии Коперника при сохранённых страницах. После смены пина проверить порядок расчёта ключа и вызова CookIo::read в SceneStaging.

Дальше измерить холодный старт, GPU и длинный пролёт. На затенённых частях мало деталей, особенно у Chang’e 3. Проверить отражённое от грунта освещение, резкую границу тени Apollo и зависимые от угла отражения на фольге. Сейчас часть бликов задана текстурой. Остальные аппараты требуют индивидуальной сверки с фотографиями.

## S25 · Возможный океан Дионы

Протокол 0ab7d679, расчёт c529f2881350e59e6e0e1c77c21ee2cc714163ca. Код tools/reproduce/dione, tests/dione.py, CMakeLists.txt, [описание и таблицы](dione/README.md). На пине 5c337ff consumer_check и 7/7 локальных CTest прошли за 4,61 с для plugin, locking, migration_parity и dione_parity. Оба числовых режима, 16 интервалов мощности и 12 сценариев оболочки. Отдельно проверены граничные значения и интеграл теплового сопротивления.

При 120 км льда проводимость даёт потери 19,13 ГВт. После вычета 2 ГВт радиогенного тепла остаётся потребность в 17,13 ГВт. Максимум по четырём условным решениям S24 составляет 14,64 ГВт. Вывод зависит от независимых границ ошибок и предположения о стационарности. Дальше стоит проверить остывание с движущейся границей льда и океана и теплоёмкостью ядра. Не переносить выводы на существование океана без этих проверок.

## Луна · Проверка возврата на площадку 20 декабря 2026

Этап f50f41d945946bed9f794415e57a3c699fdf3d31. В tools/reproduce/lunar изменены SitePatch.h, Regolith.h, Flight.cpp, Terrain.h, check_flight.py и movie.py. [Кадры и CSV](lunar-return/README.md), [проверка возврата](lunar-sites.md), [режимы полёта](lunar-flight.md). Из списка 19 декабря готов пункт 1 и кэш 16 форм из пункта 2. Загрузка на GPU по частям остаётся в работе.

Metal со STRATA и SSAA, A11_LM, 960×540. При возврате после смещения на 37 м сохранились 392 камня и 3873 ячейки следов. Максимальная разница между исходным и итоговым кадром 1/255 на канал. Проверены отложенная задача и возврат. Серии Аполлона и Коперника прошли по 11 остановок с чтением с диска и 15 и 12 отрицательными контролями соответственно. По 5 дальних кадров в 1× при физическом небе, в 40 м 2× на ось, в 4 м и ближе 4×. Короткий ролик из 6 кадров и удержания прошёл аудит. Длинный пролёт не повторяли.

На A11_LM при --east 6 --still 4 тёмная область воспроизводится в отдельном кадре и в серии на остановке 06. При --no-shadows грунт и опора видны. Проверить охват и отсечение отбрасывающей тень геометрии при приближении к опоре. Причина резкой границы пока не установлена. Нужен замер рывков при загрузке, мерцания и памяти в движении. Старые оценки памяти и число пройденных тестов ниже относятся к предыдущей сборке.

## Сходимость ядра и экспорт медузы · 20 декабря 2026

Этап 79c4855e0d0deb738d3f2dccc19510bceb3755bd. В tools/reproduce/core/{Interior.h,Study.cpp}, tests/core.py и [описании проверки](core.md) добавлен повтор итераций при расхождении на один шаг вблизи 1 нК. Пределы для физических величин сохранены. В src/MorphPlan.h и morphospace/animals.py одинаково разрешается попадание на один машинный шаг ниже оси. Тест в tests/morph_export.py.

Оба сбоя от 19 декабря закрыты. На Mac с Python 3.12 и NumPy прошли 13/13 CTest для core, locking, lunar, migration, plugin и morph_export за 73,22 с, отдельно morph_parity за 16,64 с. При первом запуске без NumPy morph_export не стартовал. На arm64 с Python 3.12 совпали 216/216 планов, с 3.10 совпали 133/216. Для воспроизведения использовать 3.12 и соответствующую бинарнику архитектуру. Проверку точного равенства планов оставили в силе.

## Science S24 · Требуемая доля момента Сатурна

Протокол 56d9ad6c от 20 декабря 2026 года, расчёт 2a4108ceddc0e95b5578beb54d7ec3c56bd3b365. Файлы tools/reproduce/migration, tests/migration.py, CMakeLists.txt, [методика](migration.md), [таблицы](migration/README.md). На пине 5c337ff прошли consumer_check и 6/6 CTest для locking, migration_parity и plugin за 7,84 с. Проверены оба числовых режима, 810 обратных расчётов по 90 строкам S22 и 12 условных оценок по астрометрии.

При времени миграции 9 млрд лет и расходе Дионы 5 ГВт пороги для 40 случаев с жёстким ядром составили 19,1–28,6%. Четыре астрометрических решения задают разные мощности нагрева Энцелада на входе. Нельзя по ним независимо измерить тот же нагрев. Следующий шаг — ограничить расхождение скоростей миграции либо получить независимую оценку тепловыделения Дионы.

## Луна: грунт вокруг камеры, память, следы и фольга · 19 декабря 2026

Коммиты в main: `5bdcc7a` (FollowPatch: грубый 4,4 см и тонкий 1 см патчи пересобираются в фоне вокруг камеры, центр на сетке 1,75 м), `4eb2ab5` (патч лежит на поверхности кольца, без уступа), `838832a` (одна копия фольги и грунтовых текстур на GPU), `9e4689a` (карты Коперника только пока он может попасть в кадр), `73e65f7` (кадры Коперника ждут рельеф). Ранее: фольга 2048² с загрузчиком (`FoilLoad.h`), тёмные панели флага, сапоги по AS11-40-5878, колея по Yutu-2, physical sky без атмосферы.

Замеры на Mac (1080p): A11, пролёт на 10 м 6,46 → 3,23 ГБ (видеопамять 4,7 → 1,45), пик за прогон 6,7 → 5,4 ГБ. Замер до последних двух коммитов, на итоговой сборке не повторён. Переход на Коперник с другой площадки 7 с вместо 2. Пролёт 80 м на 8 м/с: 60–62 FPS, на каждой смене грунта один кадр 53–67 мс, пересборка 3–6 с.

Тесты SDK: 223 из 225; не прошли `core_parity` (33 итерации вместо 34) и `morph_export` (медуза не совпала с Python), на чистом main не проверялись, к Луне, скорее всего, не относятся.

Не сделано, по порядку:
1. Постоянный участок со следами и камнями у модуля плюс второй за камерой: сейчас следы и камни пропадают за 13 м от камеры.
2. Камни готовить один раз, а не на каждой пересборке (около половины времени), и грузить новый грунт в видеопамять частями (рывок на смене).
3. GPU-близнец функции высот `terrain()` (сейчас CPU-эталон, `GPU-TWIN: exempt` до этой стадии).
4. Сжатие текстур GPU (Mac делает локально, не залито).
5. Фотореал аппаратов: серебристый майлар, опоры и стойки, посадочные опоры, лестница, сопло, пыль; Луноход-1; отражения окружения (IBL); подробная модель LM нужна лицензионная, покупка за Alex.
6. Следы сапога на 0,75 м рваные: нужна карта нормалей для подошвы.
7. Ролик-тур 300 кадров на Mac после этого.

## K2-18 b: сценарий hycean и химия водородной атмосферы · 19 декабря 2026

Просьба пользователя: проверить K2-18 b. Его условия: всё, что SDK говорит о планете, должно получаться из расчёта, а наблюдения JWST служат только проверкой, ответ заранее не задаётся.

- Каталог ([ExoplanetCatalog.h](../src/ExoplanetCatalog.h)): только измерения. Возраст 2,4 ± 0,6 млрд лет (Guinan & Engle 2019), e = 0,20 ± 0,08 (Sarkis et al. 2018). Рентген каждой звезды подписан своей статьёй (`Input::cites`).
- `hycean: true` ([Exoplanet.h](../src/Exoplanet.h)): задаётся только тонкий слой H2 над океаном (1 бар, помечен `assumed`). Температуру океана, окно жидкой воды по толщине слоя (`hyceanLiquidMinPa`, `hyceanLiquidMaxPa`, перебор 0,1–100 бар) и жизнь считает модель. В водороде O2 сгорает в воду (общее правило). K2-18 b: океан около 89 °C с микробами при слое 0,42–3,2 бар.
- Химия водородной атмосферы ([ExoplanetEnvelope.h](../src/ExoplanetEnvelope.h)): металличность по массе (Thorngren 2016), серый профиль на адиабате H2, закалка CO–CH4 и N2–NH3 (Zahnle & Marley 2014, K_zz = 1e8 принят), равновесие по JANAF, холодная ловушка воды, закон Генри в океан под hycean. Выход: `spectrum*Ppm`.
- Сверка с JWST: [validation.md](validation.md#k2-18-b-against-jwst). Сходятся H2, CH4 (в 4–7 раз ниже наблюдаемого), CO2 оболочки, альбедо. Не сходятся вода (нет холодной стратосферы в сером профиле), аммиак (нет NH4+ при pH океана) и CO2 под hycean (нет карбонатной химии океана).
- Проверка: CTest `exoplanet`, `exoplanet_validation`, `exoplanet_biosphere`, `exoplanet_minds`, `surface`, `tutorial08_minds` в режимах 0 и 1 с parity, 17 из 17 (Linux). Полный набор не запускался.
- Дальше: несерая стратосфера (охлаждение метаном) для холодной ловушки, pH океана с карбонатом и аммонием, обратная связь газов оболочки в климатическую колонку hycean (сейчас CO2 там земной, CH4 биогенный). AGENTS.md запрещает отдельные chemistry-методы; эта химия живёт внутри метода `exoplanet`, нового метода нет.

## Ролик по Луне и тени с орбиты · 19 декабря 2026

Просьба пользователя: ролик по Луне. Первый пролёт показал чёрные клинья на поверхности выше 120 км: карта теней охватывала сотни километров, и края вложенных сеток отбрасывали ложные тени. В [Flight.cpp](../tools/reproduce/lunar/Flight.cpp) теперь солнечные тени включаются только ниже 120 км (`sunShadows`); выше тени несут сами карты. Ролик: 360 кадров пролёта с 4200 км до 2 см (960×540, 24 к/с) и шесть кадров мест посадки Apollo 11 и «Лунохода-1» (Linux, llvmpipe), 30 с.

## Детальные процедурные аппараты · 18 декабря 2026

Решение пользователя: аппараты без свободных моделей детализировать процедурно. [Craft.h](../tools/reproduce/lunar/Craft.h) получил детали `torus`, `dish`, `frame`, `array`, `wheel`, `strutLeg`, `nozzle`, `ladder`; все 16 процедурных моделей пересобраны: от 720 (SLIM) до 11 004 (Луноход) треугольников. Проверка: превью всех моделей и кадр «Лунохода-1» с 9 м в движке (Linux, llvmpipe). Дальше: LRV в кадре Apollo 15 (стоит в ~90 м от LM), правка по фото отдельных аппаратов, если пользователь попросит.

## Детальный лунный модуль NASA · 18 декабря 2026

Просьба пользователя: детальные аппараты. В свободном каталоге NASA 3D Resources для поверхности Луны есть только лунный модуль Apollo. [nasa_lm.py](../tools/reproduce/lunar/nasa_lm.py) берёт из него посадочную ступень (76 частей, 47 344 треугольника, масштаб 1,45 к реальным 3,23 м и 9,4 м) и пишет `docs/lunar/craft/lm.glb`; `Sites::detailed` в [Sites.h](../tools/reproduce/lunar/Sites.h) грузит его вместо процедурного. Атрибуция в `NOTICE` и [docs/lunar-sites.md](lunar-sites.md). Проверено кадрами Apollo 11 на 14 и 30 м (Linux, llvmpipe). Для LRV, Surveyor, «Луноходов» и остальных свободных детальных моделей нет; ждём решения пользователя, детализировать ли их процедурно.

## Квадраты на близких камнях · 18 декабря 2026

Замечание пользователя: на крупном камне в кадре 8,5 см видны квадраты. Это камень 2,8 см в 4,5 см от центра. Он рисуется подразделёнными гранями (`facets` в [Regolith.h](../tools/reproduce/lunar/Regolith.h)), и у каждой грани своя плоская нормаль: аналитический путь MACRO допускает изгиб нормали не больше 5,7°. При разбиении 4 грани на экране были по 10–15 пикселей. Теперь разбиение растёт с долей кадра (`split`: больше 0,55 → 8, больше 0,38 → 6), этого требуют 3 камня. Вершин 1 652 289 (было 1 314 369), предел в `verify()` поднят до 1,7 млн. Трещины и тёмные жилы больше не проходят через узлы решётки шума (`fissure`). Тени, текстуры, нормали и цвет вершин крупных камней проверены и не виноваты. Проверка: кадры 8,5 и 2 см на Linux, llvmpipe.

## Пин движка 5.1.0 · 18 декабря 2026

AIVERSE PR 649 (линейная сборка иерархии STRATA) влит в `5.1.0` одним коммитом `5c337ff18601ffd3bfb7dd8f41c69ef091b9bb65`. Пин SDK поднят на него в `AGENTS.md`, `src/Api.h`, `docs/api.md`, `CITATION.cff` и `STATUS.md`: лунному приложению нужны потоковые страницы STRATA из PR 648/650 и 649. `consumer_check.py --target native` на пине проходит. Весь SDK собран на Linux на новом пине без ошибок, CTest 222/222 (lunar_parity сначала упал на новых ассетах `v4/region.i16`, `v5/globe.i16` и `sites.json` и исправлен: проверка теперь знает эти форматы). Дальше: квадраты на крупном валуне в кадре 8,5 см (не тени, не текстуры, не нормали и не цвет вершин; следующий шаг — рисовать только камни без грунта), тайлы 59 м под местами посадки.

## Science S23 · захват в резонанс · 18 декабря 2026

Протокол записан отдельным коммитом до расчётов: `tools/reproduce/locking/protocol.json`. [Результаты](locking/README.md) · [методика](locking.md). CTest `locking_0`, `locking_1`, `locking_parity`. При времени миграции 5–20 Gyr пара Энцелад–Диона даёт 87–348 GW, если захват держит Энцелад (Fuller, ур. 19), и 3,5–23 GW при общем k₂/Q или разделении по астрометрии Lainey 2020 с нагревом 3 GW. Вывод S21 по орбите зависит от того, какая луна держит захват. Дальше: модель спектра мод Сатурна или измеренные скорости миграции каждой луны, приливы в океане, пористый поток в ядре.

## Science S22 · ядро и момент сил · 17 декабря 2026

Протокол записан отдельным коммитом до расчётов: `tools/reproduce/core/protocol.json`. [Результаты](core/README.md) · [методика](core.md). Радиальная несжимаемая модель (камень по Максвеллу, невязкий океан, ячейки льда S21) проверена на однородном шаре, жидких пределах, мембране S21 и балансе энергии. CTest `core_0`, `core_1`, `core_parity` проходят, оба режима дают одинаковый текст, полная сетка занимает около минуты.

Вывод S21 о нехватке орбитальной мощности Энцелада держится на объединённом k₂/Q Сатурна. При k₂/Q на частоте Энцелада на 1σ выше центра покрыты все 40 проводящих случаев. Камень в сетке даёт до 21,6 GW и закрывает базальный баланс только для льда 26 км. Отдельный поиск по вязкости камня даёт 36–68 GW, но такой камень требует от орбиты 36–68 GW. Европе для проводящего льда нужен камень с вязкостью около 10¹⁶ Па·с и мощностью 0,5–1,3 TW. Дальше: ковариация решений Lainey, захват в резонанс, пористый поток в ядре Энцелада, приливы в океане.

## Плавная смена LOD при зуме · 17 декабря 2026

Замечание пользователя: при приближении видно, как переключаются уровни. Причина в двух местах. Вложенные карты сменялись за 0,30 октавы, а затем 0,70 октавы держались без изменений; переход к MACRO занимал 6–4 м. При быстром зуме колесом (до 2,5 e-кратных шагов в секунду) каждый такой переход длился около 80 мс и читался как скачок.

1. [Terrain.h](../tools/reproduce/lunar/Terrain.h): прежняя карта затухает по всей октаве, до точки смены следующей. Пиксель меняется непрерывно при любой скорости зума. В первой половине октавы кадр мягче, потому что ещё преобладает более грубая карта.
2. [Flight.cpp](../tools/reproduce/lunar/Flight.cpp): переход к MACRO3 расширен до 8–4 м. В этом диапазоне на зёрна накладываются обе карты, итог равен f·(old·грубая + (1−old)·тонкая) + (1−f)·зёрна. [Regolith.h](../tools/reproduce/lunar/Regolith.h) держит отдельные материалы для двух наложений, а более грубое приподнято на 20 мкм, чтобы сортировка прозрачных проходов рисовала его последним.
3. Проверка на Linux с программным GPU (llvmpipe, 480×270, тур 200 кадров с кадра 100, около 7 кадров на октаву). На участке 275–2 м наибольший скачок высокочастотной энергии между соседними кадрами упал с 3,38 до 1,55, а наибольшее изменение этого скачка с 3,92 до 1,38. STRATA и суперсэмплинг на этом бэкенде недоступны, поэтому кадры с Metal и запись MP4 нужно повторить на Mac. Порог ошибки STRATA (0,9 пикселя) не менялся: смена кластеров геометрии по-прежнему без морфинга.

## Передача после S21 и V3 · 17 декабря 2026

[PR #164](https://github.com/chromealex/AIVERSE-SDK-GENESIS/pull/164) вошёл в main одним коммитом `164cad466a5906b74479ec21b6c99ed356e95c8e`. Дерево совпало с `457bd33497804d640232c41b4fb6fe931c5d54c1`. [Единственный запуск CI в main](https://github.com/chromealex/AIVERSE-SDK-GENESIS/actions/runs/50129842594) прошёл 216/216 в двух числовых режимах. Нативный пролёт проверен отдельно на Metal. Движок закреплён на `cec3f65ba501b99f70aa7642b6494677e40be8cb`.

### Visual V3 · что проверить следующим

[Галерея и сравнения](lunar-v3/README.md) · [видео](lunar-v3/flight.mp4) · [трасса](lunar-v3/tour.csv) · [запуск](lunar-flight.md). Сохранять детализацию по всему кадру и проверять края. Контрольные точки — 165 (край карты), 215 (снимок пользователя, 38,65 км), 285 (гребень), 403 и 458 (грунт), 570–587 (переход к локальному материалу), 827 (2 см). На 90 парах кадров ошибка после компенсации движения снизилась с 7,18 до 4,59 из 255. Локальное мерцание возможно. Оценка по 48 зонам не гарантирует резкость каждого пикселя.

Открытые замечания пользователя после просмотра опубликованной версии остаются в работе для следующего этапа.

1. В [Flight.cpp](../tools/reproduce/lunar/Flight.cpp) и [Regolith.h](../tools/reproduce/lunar/Regolith.h) проверить момент подключения локального материала и экранный размер деталей. В кадрах 0–570 MACRO выключен, в 571–827 сразу активен MACRO3. Вызовов MACRO1 и MACRO2 нет. Проверить реальные режимы цвета, рельефа и зёрен по счётчикам движка. Не имитировать переключения цифрами HUD.
2. При приближении заметно перетекание фактуры. В [Terrain.h](../tools/reproduce/lunar/Terrain.h) разделить вклад 13 смешиваний карт и перехода с 6 до 4 м. Сравнить с прежним наклоном через `--v2-pitch` для кадров 216–365. Проверить неподвижные ориентиры, сдвиг цели на 8 км и плавность движения. Сохранить положение камней при пересечении 200 м.
3. Подпись LOD неоднозначна. Сейчас она объединяет индекс карт, глобус и метку 14 ближнего участка. STRATA показывает глубины выбранных кластеров. Для одной поверхности используется выбранная STRATA сетка либо исходная сетка. Разнести в подписи источник геометрии и масштаб материала.
4. Для полного пролёта [32 JPEG](lunar-v3/maps.csv) занимают 79 664 716 байт. При импорте часть нормалей увеличивается, ещё пять карт генерируются, включая две одинаковые пары камней. До возможного объединения ресурсов получаются 37 записей изображений. По размерам это 1 × 8192², 2 × 6144×4096, 11 × 4096², 4 × 3072², 15 × 2048² и 4 × 512². Измерить реальную резидентность и стоимость выборки отдельно. Карты высот, буферы кадра и HUD в это число не входят.

### Science S21 · пределы вывода

[Расчёты и таблицы](shell/README.md) · [методика](shell.md). Из 96 комбинаций восемь дали инверсию профиля, для 28 из оставшихся 88 прежняя модель указывает на конвекцию. В 60 остальных сценариях требуется дополнительный нагрев снизу. Для Энцелада при выбранном орбитальном моменте даже всей стационарной мощности пары с Дионой недостаточно. Дальше проверить чувствительность к моменту сил и деформируемому ядру. Обратный пример Ио подобран по теплу. Мгновенные скорости замерзания нельзя экстраполировать на миллионы лет.

## Итог V3, 17 декабря

Коммит 9afa2e8bbbf418b53232b80726dc87a4aa428fa4 на базе 6caf2e94 после регистрации d2d4da32. В [галерее](lunar-v3/README.md) доступны пары кадров 165 и 215, смещение цели на 8 км, контроль угла обзора над гребнем и MP4 1280 × 720, 24 кадра/с, 36 с. Запуск и управление описаны в [инструкции](lunar-flight.md), карты и геометрия в [описании поверхности](lunar-terrain.md). Штатный HUD берёт уровни из выбранных материалов, фактического среза STRATA и счётчиков MACRO. В кадрах 216–365 угол изменён, прежний восстанавливается флагом `--v2-pitch`. Орбитальная съёмка не определяет форму отдельных камней. Мелкая фактура и реголит смоделированы. При остром угле возможны локальная мягкость и мерцание.

Проверки на закреплённом движке прошли consumer_check, пять CTest plugin/lunar в двух режимах, нативная проверка камеры, четыре некорректных вызова, 11 стоп-кадров и 11 отрицательных контролей галереи. Дополнительно проверены все 828 поз с девятью областями и сеткой 8 × 6, 90 пар макросъёмки, контроль смещения и 864 декодированных кадра видео с паузой. На кадре 215 сдвиг цели дал медиану 203 пикселя по рельефу. Кадры со STRATA 332, с MACRO3 257. При 1600 × 900 использован штатный лимит PRISMA. Каталог материалов, относительные ссылки и приватность проверены. Далее объединить с S21 для одного запуска CI после squash.

## S21 и V3 · общая проверка

Коммит fc5928c8dab5f361895e2d37350fe258224fb51d включает работу S21 и ветку V3 по 2cf9f1c0. Входы через docs/README.md и CHANGELOG.md, [проверка тепла](shell/README.md), [лунный пролёт](lunar-v3/README.md). CTest 14/14 за 18,49 с для plugin, lunar, abyss, mantle и shell. Проверены оба числовых режима, SHA-256 ролика, ссылки в отчётах, манифест, приватность 94 файлов и diff. Metal и декодирование проверялись отдельно в V3. Итог общего запуска приведён в начале документа.

## S20 и V2 · общая проверка

Сборка c9535501e1eb21ee7dd3db00f4f7a0b461f62695 объединяет S20 с V2 из d09713a8. Входы в оба эксперимента добавлены в docs/README.md и CHANGELOG.md. Из 11 целевых CTest по plugin, lunar, abyss и mantle прошли 11 за 18,20 с. Проверены оба числовых режима, docs/delivery.json, diff и 53 изменённых файла на наличие локальных путей. Нативный пролёт проверялся отдельно в V2. Далее один общий запуск CI после squash в main.

## Что это и где лежит

GENESIS — плагин `genesis` для движка AIVERSE. Задаёшь параметры планеты, жизнь на ней вырастает сама: планы тел и растений, биомы, эволюция, живой мир в игре. Параллельно идёт научный трек по реальным экзопланетам, из него готовятся статьи A и B.

| Что | Где |
| --- | --- |
| Код SDK | GitHub `chromealex/AIVERSE-SDK-GENESIS`, ветка `main` |
| Движок | GitHub `chromealex/AIVERSE` (публичный), пин `cec3f65b` в `AGENTS.md` |
| Что работает сейчас, сборка, известные проблемы | `STATUS.md` (по-русски) |
| План | `ROADMAP.md` (этапы 0–3 и 7) |
| Карта всех систем и страниц | `docs/README.md` |
| API и схемы ответов | `docs/api.md`, метод `api`, тест `api_0/1` |
| Ветки и что с ними сделано | `docs/branch-inventory.md` |
| Статья A и её воспроизведение | `paper/A`, `tools/reproduce/reproduce.sh`, `docs/reproduce.md` |
| Шаблон игры стороннего разработчика | `templates/planet-game`, `src/Kit.h` |
| Studio-плагин (окна «Планета» и «Экзопланета») | `studio/`, `docs/studio.md` |
| Картинки, атлас, GIF анимаций | папка файлов проекта (`atlas/`, `any-planet/`, `animation/`, `repo-cleanup/`) |
| Научный архив до разделения | git bundle в файлах проекта `genesis-research/`, последний коммит с наукой в SDK `b16b160` |

## Что в main

С 14 по 15 декабря в `main` влито 52 PR (76–125 и 128), все сквошем. До PR 89 они шли через интеграционную ветку, с PR 90 идут прямо в `main`, а интеграционная ветка подтягивается до него. Ниже они сгруппированы по направлениям, новые сверху.

| Направление | PR | Что дало |
| --- | --- | --- |
| Телефоны и слабое железо | 121, 128 | тела грузятся в фоне, у копий LOD общие текстуры и анимация (олень со всеми копиями 5,8 МБ), LOD тел снова строятся, потолок треугольников по профилю, учёт перегрева, отчёт кадра `GENESIS_WILD_REPORT`, `tools/bench/wild_tiers.sh`; Linux arm64 в CI, починен разрез рта на arm64 |
| Вид тел и деревьев | 123 | гладкая кожа животного одним SDF-телом за 0,05–1 с (`src/MorphBlend.h`), кроны деревьев, читаемые издалека (`src/MorphCrown.h`) |
| Поверхность по минералам | 125 | грунт любой планеты как смесь минералов (`src/Mineral.h`), у Марса пыльные бури и иней как погода |
| Атлас жизни | 113, 118, 120 | метод `atlas`: дерево видов планеты с 3D и обоснованием каждого признака; виды атласа сразу живут в сцене и в игре; стабильные id видов (`a.<ниша>.<строение>.<биом>`, `p.<ярус>…`), которые переживают правки модели |
| Статья B | 122 | вероятностные ленты биосферы (`src/ExoplanetBiosphere.h`, ключ `biosphere` в `exoplanet`), черновик `paper/B`, `reproduce.sh --paper A\|B\|all` |
| Игры сторонних разработчиков | 114 | `src/Kit.h` и шаблон `templates/planet-game`: ответ `world` → тела с клипами за 10–100 мс → `living::World`; проверено отдельным проектом по одной документации |
| Живой мир на любой планете | 116 | `genesis_wild` на любой планете каталога: грунт, моря, жизнь, скафандр, огонь и небо по планете (`src/Surface.h`) |
| Studio | 112 | окно «Экзопланета»: каталог или своя планета → климат, возрасты, рычаги, разброс, атлас, заселение карты |
| Модель экзопланет (наука) | 76, 83, 91, 98, 101–107, 111 | метод `exoplanet` от каталожных чисел до жизни; колонка из линий HITRAN, коротковолновые полосы RRTMG-SW, облачная шапка приливно-захваченных, края зоны обитаемости, CIA N₂–N₂ и H₂, облака Венеры (744 K), разброс из ошибок каталога, измеренный XUV и укрытие атмосферы магма-океаном; береговая линия 19 из 20 при leave-one-out |
| Статья A | 108–110, 115 | черновик `paper/A`, рисунки 1–9, воспроизведение одной командой через движок, `CITATION.cff` |
| Живой мир как игра | 87, 90, 92, 94 | погода, пожары, деревни и последствия; квесты и полевой дневник; культура: орудия, торговля, войны, пути вокруг воды |
| Мультиплеер | 79, 85, 88 | lockstep до 8 игроков в окне `genesis_wild`, поздний вход, откат, общие погода и пожары |
| Тела и мешер | 78, 81, 82, 84, 89, 96, 97, 99 | лица на одном скине, мех и перья, прямоходящие тела, игровой профиль мешера (мухоловка 50 → 11 с) |
| Графика и скорость | 77, 80, 86 | AO по умолчанию, пин движка `7d8b7b3c`, луг и LOD деревьев: −0,7 мс GPU на Metal |
| Порядок | 117, 119 | инвентаризация веток, карта документации, этот хэндофф; на GitHub удалено 60 влитых веток (153 → 93) |

Полный список изменений — `CHANGELOG.md`, раздел Unreleased.

## Итог V2, 17 декабря

Коммит `2e5837e7ffcf12e08f1753c59c1a2d8b8b7d0d55` на базе V1 `72c4e095cf5446f2907ca9d2a44d2d543c61379c`. Регистрация `f72557888758a27ebb67050c976eced494e610a0`. Использованы материалы от `d3bc740a`, `615734db`, `ab23fecd` и `7a29a239`. [Результат](lunar-v2/README.md), [запуск и управление](lunar-flight.md), [высоты и STRATA](lunar-terrain.md), [грунт](lunar-regolith.md). В `tools/reproduce/lunar` добавлены приложение `genesis_lunar_flight` на Renderer3D/PRISMA, ввод через InputFlow, сборка рельефа и реголита, проверка изображений и упаковка видео. Модели V1 неизменны. Для полёта также нужен `docs/lunar/landing.i16`.

Локально прошли CTest 5 из 5 (`plugin_0`, `plugin_1`, `lunar_0`, `lunar_1`, `lunar_parity`), нативный `--test`, отказы для трёх неверных дистанций, повторная генерация сетки побайтно и проверка 11 кадров с семью отрицательными контролями. На Metal проверены 76 промежуточных кадров интеграционной сборки, 11 стоп-кадров 1600 × 900 и 828 кадров пролёта 1280 × 720. В 332 кадрах активен STRATA, в 288 — зернистый MACRO3, включая все 240 от 4 м до 2 см. На 2 см в контроле Off нет детализации, средняя абсолютная разность RGB 25,533 из 255. Повторный аудит H.264, 864 кадра с удержанием, 36 с, и проверка приватности пройдены.

Первый вариант оставлял видимую границу карты, грубые силуэты и прямоугольный край площадки. Помогли нормали у стыка, точная геометрия сферы вблизи кратера, промежуточная сетка и 1696 дополнительных камней между 17 и 320 м. Возможны небольшие различия тона, ограниченная резкость на километровом масштабе и мерцание мелких зёрен. Положение камней и все детали ниже разрешения карты смоделированы. Потоковая загрузка касается индексных страниц. Первый расчёт кэша может занять несколько минут. Следующий шаг — объединить с научным направлением в едином PR интегратора, сохранить оба хэндоффа и один итоговый CI.

## Итог V1, 17 декабря

Визуальная серия открыта отдельно от научной. План 43bf6bed702c0e02fbaac354335da03599ef4358
на базе d3cec29954450fc11beecc0cf582ad074995fdb5, нативная часть a91f0002.
Этап 99abd3171cb1d48eb29d06cc4a420ebd51fae2dc объединяет карты 6e5445d4, геометрию
6f4d449b, нативный захват 7bbc61e9 и картографические эталоны. Входы и код в
`tools/reproduce/lunar`, проверки в `tests/lunar.py`, регистрация в
`CMakeLists.txt`, `ROADMAP.md`, `STATUS.md`, `docs/delivery.json` и `CHANGELOG.md`.

- [Галерея](lunar/README.md) содержит 2 независимых GLB с текстурами (20,26 и 22,39 МБ),
  3 кадра AIVERSE и 3 отдельных проекции растров. Высоты без преувеличения.
  [Подготовка карт](lunar-maps.md) и [экспорт](lunar-geometry.md) нужны лишь для пересборки.
- [Нативный пример](lunar-native.md) собран для AIVERSE cec3f65b. Renderer3D,
  PRISMA, Metal, реальные GLB, 408320 и 524288 треугольников. Начальный
  запуск без фонового режима дал 1387² из-за ограничения окна. С
  `AIVERSE_BACKGROUND=1` повторно получили идентичные байты всех кадров,
  2048² и 2560×1600. Неверный режим и отсутствующая модель отклонены.
  В архиве без потерь сжат блок IDAT, исходные строки RGBA проверены по SHA-256.
- Точечный CTest `plugin_0`, `plugin_1`, `lunar_0`, `lunar_1`, `lunar_parity`
  прошёл 5/5 за 4,20 с. Отдельно прошли `maps.py --test`, `geometry.py --verify`,
  `check_geometry.py` и `check_native.py` на публикуемых файлах. Три [эталона](lunar.md)
  совпали побайтно в обеих числовых конфигурациях (4096² и 3072×2048).
  Проверены ссылки и приватность, в том числе в изображениях и GLB.
- Ограничения — у нативных мешей разрешение ниже исходной сетки, цвет визуальный,
  положение Солнца задано для сравнения рельефа. Другие графические платформы
  не проверялись. Полная автоматическая проверка после принятия в основную ветку.
  При смене карт повторить три проекции, экспорт и нативный захват всех видов.

## Science S21 · Нагрев внутри льда и поток снизу

Протокол c4af5099, дополнительные проверки e11746ce, реализация fb924ab099626df299a1e77a8ede14735ae7cc01 от 6caf2e94. Файлы tools/reproduce/shell, tests/shell.py, CMakeLists.txt, [методика](shell.md) и [результаты](shell/README.md). CTest 11/11 за 15,04 с по plugin, abyss, mantle и shell. Из 96 комбинаций на всех трёх сетках восемь дали инверсию профиля, ещё 28 из 88 требуют проверки конвекции. Отдельная проверка прежней модели переноса не входит в исходный план. У 60 оставшихся не хватает поступления снизу. Проверены 20 вариантов Ио и один обратный расчёт по измерениям. Следующий шаг — отдельно проверить доступную мощность резонанса при иных моментах сил и вклад деформируемого ядра. Не переносить мгновенные скорости замерзания на геологические сроки.

## Science S20 · Вязкоупругие приливы и локальный перенос

Дополнительная оценка 13b557bc438cc7aa33d36cf22d9e7ad6caa34b50 в tools/reproduce/mantle/infer.py, tests/mantle.py, docs/mantle.md и docs/mantle. CTest mantle 3/3 за 19,68 с. Удаление только Cassini из четырёх ограничений меняет медиану толщины жидкого слоя Энцелада с 3,94 км до нуля. Далее проверить на общей сборке с V2.

На основе 72c4e095. Зафиксированные планы 06a8006d и 28abe5e8, реализация 77d2107ca1c0c53996e70a2b86f7dedb2ebe1a27. Путь от [протокола и команд](mantle.md) к [данным](mantle/README.md). Файлы tools/reproduce/mantle, tools/reproduce/abyss/Ocean.h (опциональная поправка ликвидуса), tests/mantle.py, CMakeLists.txt, docs/mantle. Два запуска целевых CTest с plugin, abyss и mantle прошли 8/8 за 26,53 и 23,82 с. Во втором учтены конкуренция за водород и поля двух объёмов 16³. Проверены 430 строк граничных состояний, 84 локальных опыта и 8192 ячейки. В 215 парах нет смены конечного класса, но разница времени доступности энергии достигает 75 тыс. лет. Контрольные интервалы Каллисто и Энцелада не пройдены. Следующий шаг — сверить реологию слоёв независимо от оценок толщины. Взвешивание текущей сетки не обосновывает прогноза обитаемости.

## Итог S19, 17 декабря

Коммит 0013010ab2d2fcaaf575ca098ea874e233a60b9b на базе cfef18f001de5eb4d1f7cdaaaa37e52169b45df9. Протоколы и CLI в tools/reproduce/abyss, tests/abyss.py, CMakeLists.txt, [методика](abyss.md) и [архив](abyss/README.md). CTest 5/5 за 13,12 с (plugin_0/1, abyss_0/1, abyss_parity). Совпали обе сборки и проверены 135 пар, графика, ссылки, приватность и git diff --check. Европа и Энцелад формально проходят энергетический критерий 100 и 99,95 млн лет. На Энцеладе в расчёте приходится вывести 83% соли из раствора, а без соли океан промерзает. Ганимед и Каллисто в основном сценарии сохраняют воду над донным льдом. Пройдены лишь два широких ограничения глубины. Тепло Ио, обе толщины льда Европы и Энцелада, глубина воды Энцелада и узкий ориентир Каллисто вне интервалов. Следующий шаг после проверки интегратором — единый PR и CI основной ветки. Для уточнения физики нужны фазовая диаграмма рассола и пространственная модель проникновения через лёд.

## Модели S19, 17 декабря

Локальный коммит b2b61d80828d5633275462e64822420e5f68370c объединил Orbits.h и Vents.h из 44f6e367d2bec12f8590a41b1ea45fb27963722b и 5be46ec9603e5174ad425dbd54b8b06e36023698, протоколы в tools/reproduce/abyss и описания в docs/abyss-orbits.md и docs/abyss-vents.md. На 6625 состояниях прошли независимые балансы O₂, доноров, соли и энергии, 22 значения пути совпали с отдельной проверкой. Первоначальные множители поверхностного O₂ 0,1 и 10 сохранены отдельно от зарегистрированных 0,5 и 1,5. Далее проверить сборку, CLI и архив обоих режимов.

## Итог S18, 17 декабря

Коммит 18402922ab823194894393a5257714b55f5547f9 на базе 945242f49216a0834485c37d8b3c4073e7209066. Протоколы и CLI в tools/reproduce/horizons, tests/horizons.py, CMakeLists.txt, [методика](horizons.md) и [архив](horizons/README.md). CTest 5/5 за 17,77 с (plugin_0/1, horizons_0/1, horizons_parity), два режима дают одинаковые данные. Проверены входы S11, архив, ссылки, приватность и git diff --check. Из 90 пар планетных расчётов 2 превысили допуск 5% по времени достижения границы давления. Уточнения вынесены отдельно. Пять из 27 снежных миров дошли до предела CO₂. Проверки температуры Земли и льда обоих спутников не пройдены. При заданном эксцентриситете на Европе через 100 млн лет приливы дают 4247,68 ГВт, распад 162,91 ГВт. В изоляции без орбитальной подпитки обе модельные толщи промерзают к 31,1 млн лет. Восстановление ниши измеряется отдельно на 1200 годах при заданных кислороде и химическом питании. Следующий шаг после проверки интегратором — единый PR и CI основной ветки. Уточнить доступную мощность резонанса и перенос тепла перед экстраполяцией.

## Модели S18, 17 декабря

Коммит 5f58e5618107e9db40e529eaecf897d5124b77c1, исходные объекты 943934c575aae4a1b08f6075d5429f6cb7498e9f и ce38843803d6faac16c0c3fa94ff9d58ded8629a совпадают. План c8de8d15363e41721c1ce12c37629a5f3bbf17d5. Модули tools/reproduce/horizons/{Climate,Moons,Web}.h, ecology.py и описания docs/horizons-{climate,moons,web}.md. Обе локальные проверки --verify и общий численный расчёт прошли. Истощение энергии эксцентриситета дало первое полное промерзание через 29,825 и 31,1 млн лет при шаге 25 тыс. лет. Два запуска без дегазации вышли за допуск по сроку на исходных шагах. Сохраняем отклонения и отдельную диагностику, далее архив и сопоставления.

## Итог S17, 17 декабря

Коммит 660d80ab7e9472dc3247d0b357cd71a73273646e на базе 3f595c6529081d10c7fed6fd2d83a3c62a4bc4e1. Протоколы и CLI в tools/reproduce/thaw, tests/thaw.py, CMakeLists.txt, [методика](thaw.md) и [архив](thaw/README.md). CTest 8/8 за 47,76 с, plugin, winter и thaw в режимах 0/1, winter_parity и thaw_parity. В первой проверке рацион сравнивался на точное равенство сумм с разным порядком сложения. Расхождение в единицу младшего разряда, повтор с относительным допуском 10⁻¹³ прошёл. Входы и численный опыт не менялись. Невязка сырого газообмена 1,216×10⁻⁸, независимая оценка 1,926×10⁻¹⁰ при исходном допуске 10⁻⁸. Обе SVG проверены визуально. Проверены пути, ссылки и состав архива.

SYNTRACE 35 рядов, 34 керна, 308 пар, MAE 0,976 K против 1,219 K. PRISM3 пройден при меньшей ошибке равномерного прогрева. MARGO и Сеймур не пройдены, контроль Сеймура 12 вместо 20 базовых видов на повтор. При 10 000 ppm через 318 тыс. лет сплошной лёд сохранился на обеих сетках и в отдельном 100-летнем тесте. Длительности двух древних оледенений не воспроизведены. В отдельной ударной зиме 4 базовых и 2 высших вида, 3 новые связи без восстановления прежних. Дальше проверять радиацию при высоком CO₂ и кислородные ограничения источников до любых заявлений о выходе из оледенения.

## Модели S17, 17 декабря

Коммит 8858d72aa312260d812687dafc21ce3c7105d016, проверены объекты 19332bb9e4d780dcda76b2d7b53b8c00ec04fdb1 и 9cba29b3f4b5d01b9c1cd64d6c8053f627a3c5a5. Протоколы и код в tools/reproduce/thaw/{Climate,Web}.h, вход излучения в tools/reproduce/winter/Physics.h, методы в docs/thaw-climate.md и docs/thaw-web.md. План 8075e99d0024b2b4f0dd4717abaf421ef2a0d302. Локальная сборка обоих режимов, проверка модулей и 76 пар. Фоны жизнеспособны, в полном расчёте исходная сеть не восстановилась. Временные ряды 53 408 строк сохранились при добавлении трассы питания с 144 строками. При длительном льде чувствительность исходной оценки газообмена к округлению потребовала отдельной проверки. Далее архив, независимые сравнения и повтор S16.

## Итог S16, 17 декабря

Локальный этап `e6d30e35f79bc40c7ac239830ebc9bde101cfeba` от main `5d780ebd9b42882ed4b74b498338c6c1f4899bfb`. Код и протоколы в `tools/reproduce/winter`, команды и оговорки в [методике](winter.md), обе карты и данные в [архиве](winter/README.md). CMake и `tests/winter.py` проверяют режимы независимо и совместно. Прошли 8/8 целевых тестов (winter и geologic 0/1 и паритет, plugin 0/1), паритет S16 занял 22,66 с. Обе карты отрисованы и просмотрены, CSV совпали между режимами. Проверка 88/88 живых контролей, исходные 80 пар после добавления уточнений не изменились. SHA-256 `docs/winter/trials.csv` — `8da6ff59aa9937995c8ecd466817107dec452a01f02e6cb2d858a741689d97e3`.

Независимый PRISM3 дал MAE 1,823 K на 83 бинах в 61 ячейке. Это точность постоянных +2 K. Повторные MARGO 20,54 K и Сеймур +48 п.п. провалены. Смена альбедо даёт дополнительное отражение 85,11 Вт/м². Через 10 тыс. лет после снятия охлаждения лёд сохраняется, при фиксированном альбедо исчезает. В опыте с пылью без обратной связи корм восстанавливается за 18,81–19,25 года, 64 базовых вида остаются без сети хищников. С обратной связью исчезают все, неопределённость поздних сроков остаётся. Следующий шаг — проверить альбедо и теплоотвод на независимом сезонном ледовом покрове и замкнуть кислородную цену детрита. Не менять старые сравнения задним числом.

## Модели S16, 17 декабря

Локальный этап `cbdb3ad7b5c15659966ba1f01889f91c9fbbc44c` по плану `06af00dac650e10e0d991c7bc8d07ab8b15e03aa`. В `tools/reproduce/winter` и `docs/winter-{physics,web}.md` сведены `f00240c818c2473818bf27a86e18d57407073cb7` и `76178dc3b855835ea2ae21e8e76d114cf54eafda`. Для раздельных отключений в `tools/reproduce/geologic/Climate.h` оставлены прежние значения по умолчанию. При сверке S12 оба старых вывода совпали побайтно (8961 и 5818 строк). В S16 контроль без течений на шаге до 12500 лет дал 1,255×10⁻⁸ вместо допуска 10⁻⁸ в обмене газами. Заранее зарегистрированное после сбоя дробление только обмена до 1250 лет прошло на 80 фоновых парах. В первых испытаниях с пылью весь океан замёрз, без усиления альбедо сохранились 64 базовых вида. Следующий шаг — сверить сроки возврата пищи, провести повторное потепление, проверить оба режима и архив.

## Итог S15, 17 декабря

Ветка codex/genesis-cryosphere от b0f3ec9b434fd1df32614f34df91ee519ed4c4dc. Science S15, реализация 15441cb3462fccf489481be271378477c60969db. Пути tools/reproduce/cryosphere/{Cryosphere.cpp,Optics.h,replay.py,margo.py,margo.csv}, tests/cryosphere.py, CMakeLists.txt, docs/cryosphere.md и docs/cryosphere/README.md. Визуально проверены docs/cryosphere/winter.svg и docs/cryosphere/glacial.svg. Ранее выпущенные расчёты, API, статьи и движок не менялись.
Локально пройдены 5/5 тестов plugin_0/1, cryosphere_0/1, cryosphere_parity за 22,55 с. Две сборки совпали на 48 исходных и 32 дополнительных парах, все фоны жизнеспособны. При повторном чтении прошлой версии архива выявлена последняя цифра расхождения косинуса между ARM64 и x86_64. Вес площади округлён до 12 десятичных, повторная генерация совпала. Проверены хеш и повторное извлечение 307 пар MARGO. MAE 3,99 K против 2,32 K при нулевом похолодании, 4,10 K при сплошных 6 K, 3,99 K с прежним порогом. Сеймур пропущен на +48 п.п. против −52 п.п. в S14.
На сетке 8× все четыре повтора теряют последних потребителей между 37,694 и 38,300 года. Ранняя биомасса зависит от шага. Контрольные затраты на перемещения 0,806392→0,806854 г C при сохранении 317 дат и 1,532292 г C при 634 датах. Далее проверить физику внешнего теплового резервуара, реакцию на выход из покоя при нехватке корма и переносимость параметров на новые данные.

## Модели S15 и граница топлива, 17 декабря

Science S15 от b0f3ec9b434fd1df32614f34df91ee519ed4c4dc. План f69f0bc53093e5a3b6e296247fa5f7fb8b284432, параметры оптики и независимых проверок 1fab00715e93298964260db8d29d72079d4aa7fe, дополнительная проверка первых 40 лет 4cf20584d068d422e9c2ac78568be5757cfd3e75. Коммит 3e382b92dd693accadc014b82549be7ad948dc2d собрал 10207e529420965afab91521e31f2335d06443ca и b223b35e19499bc1d4fd5094933ff3caa58f389e. См. tools/reproduce/cryosphere/{Ice.h,Response.h,initial.csv,protocol-ice.json,protocol-response.json,protocol-reserve.json}, docs/cryosphere-ice.md и docs/cryosphere-response.md.
Исходные 576 записей оставлены без изменения. На границе исчерпания топлива после десяти лет первый повтор давал 96 и 63 вида при двух шагах из-за округления. Проверка 2, 10 и 200 лет до, на и после границы на 24/48/96/192 шагах теперь учитывает точность 1e−10 года. Вне основного опыта остатки бюджета при 2000×256 ледовых входах не превышают 4,30e−14. Все 80 фоновых проверок прошли до повторного расчёта. Далее сверить временные ряды, картограммы, оба режима и ограничения интерпретации.

## Итог S14, 17 декабря

Ветка codex/genesis-refugia от e5c1ea5dace267ab349f217fc672afbb7e8b001f. Science S14, реализация 8efa5741b3d62a7dfa1c14ca79669d2e1f728605, дополнительная проверка теплового воздействия 0ee5c7fdc6c08fe9c4103e7efdd374c9b7c474c7. Пути tools/reproduce/refugia/{Refugia.cpp,study.py,antarctic.py,antarctic.csv}, tests/refugia.py, CMakeLists.txt, docs/refugia.md и docs/refugia/README.md, включая карту docs/refugia/refuges.svg и ряды docs/refugia/trajectory.csv. Изменений публичного API, статей, движка и S13 нет.
Локально повторно пройдены 5/5 тестов plugin_0/1, refugia_0/1, refugia_parity за 26,8 с. Две сборки совпали, 144 исходных пары плюс 16 диагностических. 1152 контрольные строки исходной серии совпали после расширений. Максимальная относительная невязка 5,19e−11, чувствительность глобальной доли к дроблению шага 0,00586, стоимость переносов зависит от частоты. В Тоарском кризисе биомасса вернулась к 90% фона на отметке 475 тыс. лет, число связей порога не достигло.
Остров Сеймур, Witts et al. 2016, проверены исходный хеш и повторное извлечение таблицы. Основной промах −52 п.п., 20 синтетических полярных видов × 4 повтора без потерь против 13/25 последних находок. Повторные проверки S13 не пройдены. В K–Pg среднее 41,25 выживших с убежищами против 27 без доступа и вентиляции. При фиксации только прямой температуры у потребителей исчезли потери во всех широтах. Далее отделить термальную кривую от температурной зависимости дыхания, проверить влияние нижнего предела воды и шага миграции.

## Модели S14, 17 декабря

Science S14. Перед общими расчётами зарегистрированы план и методика 61457eb15dec05697173e5969cf807dd54d818cd и 280cc0a5062dee322934fce6e2e4bccd6601dcb3. В e8db6d9ecb02c321b92b6cc7af7879e41263170e собраны tools/reproduce/refugia/{Layers.h,Web.h,protocol-ocean.json,protocol-web.json,protocol-movement.json} и docs/{refugia-ocean.md,refugia-web.md}. Исходные ветки 76506c01419741a1b92b0b5121de5e73ce8e3cce и 2c1a1f0ee141a26591e66d833df3158ccd6d812f.
До запуска воздействий все 144 исходных контроля прошли критерий жизнеспособности. Вне этого набора при 2000×256 независимых входах невязки баланса O₂ ≤1,24e−9 и C ≤3,99e−9. Синтетическая пищевая сеть сохранила 256 видов и 512 местных популяций. Число переносов меняет суммарные потери в пути. Сравнить 317/317, 634/634 и 634/317 без подбора. Далее общий CLI и проверка независимых рядов по острову Сеймур.

## Итог S13, 17 декабря

Локальный этап `b2369364b0b537dd5ed0660a25c0ceadc6acfb08` от `b173141ba8ab79efdc62d8e211873bdd940aac1f`.
[Методы и запуск](crises.md), [отчёт и данные](crises/README.md).
Изменены `tools/reproduce/crises/{Crises.cpp,Pulse.h,Winter.h,guilds.py,guilds.csv,report.py}`,
`tests/crises.py`, `CMakeLists.txt`, `docs/crises/`, `docs/README.md`, `docs/delivery.json`, ROADMAP, STATUS и CHANGELOG.

- Пройдены проверка пина, `plugin_0/1`, `crises_0/1`, `crises_parity` (5/5, 41,40 с). Две нативные сборки совпали. Повторно проверены пакет и обе модели после обновления описания. Обработка исходного Zenodo 11400588 воспроизвела 113 записей гильдий.
- `--lagged` воспроизводит первичные 160 пар побайтно с пустыми фонами. `--sync` сохраняет отдельно 352 дополнительные пары, включая все пять долей удержания. Расхождение при передаче органики ≤ 2,2×10⁻¹⁵, сдвиг потерь при удвоении разрешения ≤ 0,00782 на пригодных фонах. Энергетический опыт отделяет температуру воды от поверхности льда. Отсутствие контрольной группы исключает оценку восстановления.
- Модель неверно ранжирует Тоарский кризис и PETM. Направление различий у хищников и базовых потребителей противоположно наблюдениям Кливлендского бассейна. K–Pg уже рассматривался в S12, совместный сценарий синтетический.

Далее отдельно проверить время вентиляции и удержание экспорта по независимым профилям кислорода до переноса на новые кризисы. Исходные данные не использовать для подгонки. Изменений публичного API и движка нет.

## Модели S13 и первый провал, 17 декабря

Ветка от `8bdea6b355f5eafa7097782e6c8e4260208652c9`. План и протокол
`4421fb355828838d60c437f0cd3ef553e4a053d3`, вторичное внешнее сравнение
`cbc8bdc3a6b6cffc1b4aad07528d6544e5ef95ed`. В `f3ae968226adf35dc2daf9e6f9e84c699d72abbc`
объединены две модели.

- [Океан](crises-ocean.md), `tools/reproduce/crises/{Ocean.h,protocol-ocean.json}`.
  Этапы `36e7ba80d661035e57cc0f73257e1097d9333cb1`, `6004503b440da3cf78f66d5eae81a083f219177b`. В контроле 2 000 × 256 ячеек погрешности кислорода, серы и растворённого углерода меньше 5×10⁻¹².
- [Трофика](crises-cascades.md), `tools/reproduce/crises/{Cascades.h,protocol-cascades.json}`.
  Этапы `441850c2b1f0f117a5083ba03b689f28ffdb360b`, `b6c75aa8581439d864d3d01c2a880e627158726c`, `6557c466798dc4a34f74b3caf672e097d057d9ea`. В синтетической полной темноте 192 первичные и 64 вторичные потери. Контроль с достаточной пищей сохранил 256 линий за 1 000 лет.

Пройдены изолированные проверки. В исходной интеграции все 160 фонов потеряли все линии, независимо от воздействия. Полное удержание 54,01 г C/м²/год при пятилетней вентиляции превысило кислородный бюджет уже на старте. Запаздывание экспорта при переменном шаге дополнительно нарушало баланс. Первичный результат воспроизведён побайтно. Дополнительный протокол `e7b7306a22c8ad8dd0e295608617f7df25093377` сохраняет первичную неудачу и задаёт отдельные проверки удержания и замерзания. Далее архивировать оба запуска и все сравнения с палеоданными.

## Итог S12, 17 декабря

Общий этап `5d7665018dad5783a2d861beaa66787123e4cf06` от `d618b5db2848a7a7e80922c705b9676797b5dd6f`.
[Методика](geologic.md), [отчёт и данные](geologic/README.md).
Изменены `tools/reproduce/geologic/{Geologic.cpp,fit.py,ocean.py,ocean.csv,first.csv,report.py}`,
`tests/geologic.py`, `CMakeLists.txt`, `docs/geologic/`, `docs/README.md`, `docs/delivery.json`, ROADMAP, STATUS и CHANGELOG.

- Закреплённый движок проверен. Дважды пройдены `plugin_0/1`, `geologic_0/1`, `geologic_parity` (5/5, повтор 10,83 с). Обе сборки совпали. Повторное преобразование 44 219 океанических пикселей NOAA дало ту же таблицу. Подмена контрольных температур не меняет ни одну из 35 оценок обучения.
- 165 обучающих и 77 контрольных ячеек в пяти отложенных полосах. MAE 2,538 °C против 3,387 до калибровки и 8,137 у медианы. Не переносить на продукцию S11.
- 580 пар, 5 800 записей. Максимальное изменение доли потерь 0,01172 при 64→128 блоках. На исходных длительностях все пять долей занижены. Фиксированные признаки ближе к известным оценкам (MAE 0,0846 против 0,1894). Изменение темпа вдвое почти не повлияло на оценку. Совпадение числа выживших четырёх повторов не характеризует всю неопределённость. API и движок не менялись.

Далее отделить вклад отбора дешёвых признаков от времени до пика кризиса и проверить перенос на другой климатический период без перенастройки по этим данным.

## Модели S12, 17 декабря

После фиксации плана и протокола `9a9c3120711fe27ad507e467bb9845df0ea3335a`
объединены две модели в `887fc567a4d16ae0c88e82d8a60571de18ae2c09`.

- [Климат и ветер](geologic-climate.md), `tools/reproduce/geologic/{Climate.h,protocol-climate.json}`.
  Этапы `3df08f8f923a10ea9d88e74dfbad54883cee75fe`, `05f9ab53b6112ec9268718f6c6cb57b8a32387b9`.
  Баланс тепла в совместном опыте замкнулся с остатком до 7,90×10⁻¹³ Вт/м².
- [Поколения](geologic-generations.md), `tools/reproduce/geologic/{Generations.h,protocol-generations.json,drift-addendum.json}`.
  Этапы `7cc242eabdd66ecbe881ec2eb7a8934a1bb3837e`, `f4ce56553426b901b2d57ce319cf312e7ba2fdf2`,
  `47062891e40cd776848b671f281b8e80f5c91822`, `fbdb7714a013248d10288c10e5aa18b630aa6d90`,
  `ce2f436f45ad565599fc589eee618170557e5f0f`.
  Исходное приближение дрейфа сохраняло среднюю гетерозиготность, но не позволяло достичь фиксации за один большой шаг с частоты 0,5.
  После отдельного уточнения протокола выполнен нейтральный контроль на 4 096 семенах и двух размерах популяции при 1, 16 и 256 разбиениях, конечные частоты совпали.

В обеих числовых сборках у объединённых моделей прошли проверки CTest, включая совместное воспроизведение и отрицательные входы. Далее зафиксировать архив, проверить описание границ вывода и сохранить парное сравнение с первым вариантом дрейфа.

## Итог S11, 17 декабря

Локальный этап `adab91e97daa19fd585cf9e40d3d0b793cfcb63c` от `ced32cf4cc672c4acbbda77511540e4aafff2871`.
[Методика и команды](systems.md), [карты и ряды](systems/README.md).
Изменены `tools/reproduce/systems/{Systems.cpp,Surface.h,Weather.h,maps.py,report.py}`,
`tools/reproduce/diversity/Diversity.cpp`, `CMakeLists.txt`, `tests/systems.py`, `docs/systems/`,
`docs/README.md`, `docs/delivery.json`, ROADMAP, STATUS и CHANGELOG.

- Release, C++20, оба режима. Прошли `plugin_0/1`, `systems_0/1`, `diversity_0/1`, `systems_parity` (7/7, повтор 13,67 с). Паритет проверяет пересчёт карт, архив и ошибки ввода. Пример с Луной и гигантом прошёл как отдельный отчёт и через stdin. SVG просмотрен.
- Все три годовых варианта прошли заранее заданные пороги. У Солнца 340,460 против 340,291 Вт/м² по F/4. Наибольшее изменение PAR одной ячейки между шагами относительно среднего по карте 5,13×10⁻⁵. Изменение светимости до 10 млрд лет наложено на неизменные орбиты, вспышки и ветер заданы сценарием.
- Ошибка по пяти известным кризисам 0,5980 → 0,3644. Фиксированные признаки дали 0,2311, все пять потерь полной модели занижены. Публичный API и движок не менялись.

Далее проверить перенос на ещё одном независимом наборе и сопоставить усреднённую подачу PAR с передачей временного ряда. Не подгонять параметры по текущей контрольной выборке.

## Динамика и наблюдения S11, 17 декабря

После фиксации протокола `16c7002ef99b55843365195a43466c9d6de9a347` объединены два этапа.

- Динамика `67482a776b81b9028cb317943c666fdc5382934e`. Исходные коммиты `e54b5f764629a8b0c19e18f963d36130d74593b5`, `9c22edb10f575bc938215a6c63b69572d191b663`, `d11ab8d6ee06222b276ed55909420e9b2154270c`. Путь `tools/reproduce/systems/{Dynamics.h,dynamics-protocol.json,example.txt}`, [описание](systems-dynamics.md). За 365,25 суток в трёх системах при 96 и 192 шагах за сутки смещение объекта при уточнении шага ≤ 9,84×10⁻⁷ а.е., изменение диссипации ≤ 5,61×10⁻⁶ относительно, ошибка баланса энергии ≤ 4,80×10⁻⁷. Явно заданный пример даёт те же координаты и тепло, что и пресет.
- Наблюдения `6c6def7cab71bb535ae651f0f8b8b6629c0180de`. Исходные коммиты `4d794eb122a71a0bc76baf0ca256583eb27eab2c`, `06a820de2586adf3be54fd8652f83a5c656207f7`. Путь `tools/reproduce/diversity/{protocol.json,Biosphere.h,marine.csv,observations.py,review.py}`, [методика](diversity.md). Пересборка выборки из исходных данных воспроизвела обе таблицы, отсутствие строки обнаружено. Для 15 105 новых измерений из 10 отчётов основной критерий не выполнен, MAE по отчётам 0,602 против 0,556 у S10. По отдельным измерениям RMSE 1,435 против 1,457. Обе сборки дали одинаковые 2 880 строк по трём картам света.

Далее сохранить воспроизводимый опыт с картами, звёздной активностью и контролями S10. Снижение ошибки на известных пяти событиях не подтверждает механизм вымирания.

## Итог S10 и S10b, 17 декабря

От `dad167fe535a6d058b64eca3dc07e61231bb63b2` до этапа
`695769fa284cd158cb3640c4ce49a5aeb32018f8` объединены две отдельные
научные CLI. [Региональный опыт](regions.md), [данные](regions/README.md)
и `tools/reproduce/regions/{Ocean.h,Regions.cpp,report.py}` связывают
выборку ¹⁴C, геологические срезы и 256 участков. В 180 расчётах 46 080
региональных записей, паритет двух сборок. Из 45 случаев 40 не прошли
исходный допуск, на 16 и 32 шагах прошли все. Остаток до 1,41e−13 г/м².
Глобальные потери во всех пяти событиях равны нулю, MAE 59,8 п.п.
Отбор по архиву не доказывает причин ошибок.

[Многозвёздный опыт](multiple.md), [архив](multiple/README.md) и
`tools/reproduce/multiple/{Thermal.h,Multiple.cpp,report.py,binary.txt}`
дают 4 варианта с шагом в 15 и 7,5 минут, а также `--custom` для 1–3 звёзд.
Контроль при средних 438,47 Вт/м² даёт 217,025 K. В расчёте
по Кеплеру-16 тепловой размах 6,40 и 0,36 K для двух теплоёмкостей.
Это условная поверхность на тестовой орбите.

Проверены пин `cec3f65b`, каталог, CMake в прежнем кэше и запуск
обоих отчётов в режимах SDK. Итоговый CTest 8/8 за 13,55 с,
`plugin_0/1`, `regions_0/1`, `multiple_0/1`, `tests/{regions,multiple}.py`.
Проверены ссылки и приватность всех 44 файлов. Далее нужны независимые
линии и временные траектории стресса, для звёзд — многолетние проверки
устойчивости и разделение спектрального критерия и физики атмосферы.

## Динамика и свет нескольких звёзд, 17 декабря

Science S10b. Этап `e4988490239918dc33e713bb5de55579cf21e375` объединил
`f4aaa07a6c1d1c7e3c4ed57d1625453c7d7c011f` и `9adbd8196977d179cd0fb118ba7c4589130957d0`.
Модули `tools/reproduce/multiple/{Orbits,Light}.h`, [орбиты](multiple-orbits.md)
и [облучение](multiple-light.md). За 10 юлианских лет шаги 1/96 и 1/192 суток
дали 0, 9, 145 и 21 эпизод затмений. Дрейф энергии звёзд не выше 4,80e−7.
Границы устойчивости применимы только к двум контрольным двойным системам.
Далее проверить ввод пользовательских систем, тепло и реакцию на PAR.

## Исходные данные S10, 17 декабря

Science S10. Основной протокол `6eff224254d07d0205f1783bd83e3b717f470907`,
дополнение и план S10b `e3bedb99cefdfab83710b4d80c58101ddf09d5cf`.
Этап `cd0e6c7360f89494bed24457c50647f78b518fba` объединил
`da2beacaf11258583559a8c16aec37e2fccb786d`, `5597725a5d8b2298086ff28b00a94b0546098036`,
`1c96082a8cdb091c55d8283d8a93abad0f8a0a73`, `8784e1a065f22e3674ed1ada12e0c4c7319968e9`.
В `tools/reproduce/regions/` находятся оба протокола источников,
`observations.py`, проверенная [выборка](regions-observations.md) и
[геология](regions-geology.md) в `Geology.h`. Сверены SHA-256 исходных данных,
29 непересекающихся групп, встроенные проверки газа и pH. На 9 контрольных
группах MAE 0,756 выше базовой 0,418. Далее проверить бюджет 256 участков
и независимые остатки по всем пяти событиям.

## Климат и отбор S9, 17 декабря

Science S9. От `0e55e6a761137aaf2321cd764b7afdf7905687e2` до этапа
`b1c9679093145a28547bc0743bd03a1226187c10` добавлены
`tools/reproduce/feedback/{Climate.h,Feedback.cpp,report.py}`, цели CMake
и `tests/feedback.py`. [Методика](climate-feedback.md) и
[архив](feedback/README.md) сохраняют исходный опыт и уточнение шага.
Проверены пин `cec3f65b`, каталог, обе конфигурации, `plugin_0/1`,
`feedback_0/1`, `feedback_parity` (5/5, 5,53 с). Внешний полный запуск
отчёта дал идентичные CSV двух сборок. В 840 точках остаток C/N/P/O₂
до 9e−10 г/м². Все 20 случаев вне допуска при 4 и 8 шагах, все
в допуске при 32 и 64, затем при 64 и 128. На 100-м году контроль
сохранил мелкую линию, без отбора исчезли обе. В контрольном расчёте
воздух остыл на 0,00274 K. Сигнал по гипоксии изменил знак с +0,50
на −0,50 при смене рациона, затемнение дало 0. Признаков устойчивого
исторического совпадения нет. Далее проверить больше независимых
линий и развести внешнее кислородное ограничение, нагрев и питание.

## Наследование и обмен в S9, 17 декабря

Science S9. Критерии зафиксированы до прогонов в `d9e1f7126536a421ccd2e70f937edc5e39bcd642`.
Дополнение `c66c50fa89b6b67616631f0ca785ba25dfee41f3` уточняет DOI, панель
и независимую перестановку диеты. Этап `4dd94fc93d51e1dd837ee33f94e807570e983c58`
объединил `1092ec8ff0b9d891c785ed29ed24deaf05d7e77f` и
`d764b571e5ca014d28f1bed687e373f9437ca8c9`. Файлы
`tools/reproduce/feedback/{Traits,Web}.h`, [признаки](feedback-traits.md),
[пищевая сеть](feedback-web.md). Совпали два режима на четырёх парах
синтетических проверок. Расхождение с прямым подсчётом 4096 пар
≤1,28e−15. На 100 тыс. проб сети остаток углерода ≤2,67e−15 г.
Искусственное расхождение признаков подтверждает работу порога изоляции.
Оно не устанавливает появления вида. Далее соединить сеть со средой,
проверить газовые балансы и исторические критерии.

## Уточнение всех чувствительных случаев S8, 17 декабря

Science S8. Дополнительный этап `caac291f10f73c4d0d5537a0cb83dbc63d7ec1e3` уточняет результаты
`89231a7fc80301aa59b224e344b8e546195f944d`. Протокол и исходные
408 строк не менялись. В `tools/reproduce/persistence/{Cycle.h,report.py}`
добавлены расчёты steady, single и no_exchange с 16, 32 и 64 шагами.
Обе конфигурации исполняются одновременно. [Сравнение](persistence/README.md)
и `docs/persistence/{refined.csv,steps.csv}` сохраняют первоначальные
промахи. Архив содержит 374 дополнительные строки, включая весь первый
набор из 221. SHA-256 LF файла refined.csv
`626a1926d36a1f53b89490fcc6efab9630ba4f066d41779364f4f74cf884ed92`.

Прошли все 11 целевых CTest. Время проверки `tests/persistence.py`
56,53 с при лимите 1200 с на тест в CI. Наибольшая абсолютная невязка
балансов во всём архиве ≤ 3,52×10⁻⁸ г/м². При 32→64 все пять случаев
прошли исходную проверку средних и состава. Изменения среднего запаса
мелкой группы для трёх новых случаев — 2,44%, 4,58% и 2,92%.
Шаг 128 не потребовался. Оценка сроков восстановления остаётся
чувствительной к шагу. Следующая проверка — калибровка весов UVA/UVB.

## Суточный цикл и долговременная проверка S8, 17 декабря

Science S8. Этап `89231a7fc80301aa59b224e344b8e546195f944d` после интеграции элементов
`d6c09518308dc5e0b1e7dc6a940333c34ecb4959` и потребителей
`865018a248bd4315f701f26d00300a269dc0f899`. Протокол
`tools/reproduce/persistence/protocol.json` зафиксирован в
`ff024bb9a03c618a5fdfcea8d8591b518d8ae805`.
[Методика](persistence.md) и [отчёт](persistence/README.md)
описывают `tools/reproduce/persistence/{Cycle.h,Persistence.cpp,report.py}`,
CMake и `tests/persistence.py`. Обновлены общие документы и запись
`docs/delivery.json`. Проверены пин `cec3f65ba501b99f70aa7642b6494677e40be8cb`
через consumer_check, схемы и контрольные суммы S6 и S7. Прошли
11 целевых CTest (plugin_0/1, absorption_0/1, production_0/1,
persistence_0/1 и паритет всех трёх серий). Полный CTest локально не запускали.
Все 408 строк `docs/persistence/scan.csv` и 221 дополнительная строка
`docs/persistence/refined.csv` в двух режимах совпали побайтно.

Первый тест неверно предполагал симметричный рост и спад кислорода.
Исправлена проверка с аналитическим временем пересечения порога.
На длинных интервалах наивное суммирование давало остаток выше 10⁻⁶ г,
применена компенсация без ослабления допуска. Невязки по C/N/P/O₂
не превышают 1,11×10⁻⁸ г/м². В пяти из 12 случаев запас малой группы
изменялся более чем на 5% при переходе от 4 к 8 шагам в сутки.
Дополнительные прогоны 16/32/64 охватили четыре сценария.
Сохраняется неопределённость для steady, single и no_exchange.
Следующий шаг — контроль с калиброванной спектральной чувствительностью
и уточнение этих трёх сеток. Движок, API и прошлые серии не менялись.

## Конкуренция и воспроизводство S8, 17 декабря

Science S8. Этап `865018a248bd4315f701f26d00300a269dc0f899` из `48bcd9886c1e042886de18d90ad5e622559fbc2e`.
В `tools/reproduce/persistence/Animals.h` и `docs/persistence-animals.md`
введены условный фильтр повреждений и восстановления, потребление
общего запаса, прирост, гибель и отдельное окисление тканей. В тесте
исполнителя на искусственном 20-летнем цикле C++17 и C++20 с 4 и 8
шагами за сутки максимальная ошибка передачи C за шаг ≤ 4,72×10⁻¹⁷ г.
Эффект UVA и UVB не калибровали на реальных организмах. Далее проверить
условия исчезновения обеих групп в полной модели и сроки восстановления
после импульса с возвратом погибшей биомассы в детрит.

## Возврат элементов S8, 17 декабря

Science S8. Этап `d6c09518308dc5e0b1e7dc6a940333c34ecb4959` из `a26f7d507c949af956910d3d44ccb81b030458ef`
по протоколу `ff024bb9a03c618a5fdfcea8d8591b518d8ae805`.
Реализация `tools/reproduce/persistence/Nutrients.h` и обоснование
в `docs/persistence-nutrients.md`. В двух сборках C++20 проверены
фиксация, детрит, ограничение O₂, замкнутая тёмная проба и 2000×365
модельных суток на двух шагах и трёх запасах. В изолированной проверке
исполнителя абсолютная невязка C/N/P ≤ 5,19×10⁻⁹ г/м². Это отдельный
контроль. В общем опыте включить углерод водорослей и обеих групп
потребителей в балансы, проверить суточные минимумы и уточнение шага.

## От освещённости к предельной плотности S7, 16 декабря

Science S7. Этап `1acd01d2713909dbd2d200c7e5a33777b0c738cc` после растений
`326ebc2acb0c6d2de4d7a48983876ce840991f83` и животных
`5916d273b4d78f1200df792d493be459653fdb20`. Сетка и проверки
записаны в `tools/reproduce/production/protocol.json` до реализации
(`0657a50e3506e1b6b9ae4f7299f3382d6ce5ac0e`).
[Методика](production.md) и [отчёт](production/README.md) описывают
`tools/reproduce/production/{Production.cpp,report.py}`, CMake и
`tests/production.py`. Обновлены общие документы и `docs/delivery.json`.
Проверены пин `cec3f65ba501b99f70aa7642b6494677e40be8cb` через consumer_check,
схема и SHA-256 исходных данных S6. Прошли восемь целевых CTest
(plugin_0/1, absorption_0/1, production_0/1 и обе проверки паритета).
Полный CTest локально не запускали. В обеих сборках, при повторном
запуске и отдельной строгой сборке C++20 идентичны все 2400 строк
`docs/production/scan.csv`. SHA-256 LF
`a075526fb72f1959f3fb74181f9e4618036b2d61b7924293b607edbac3cc56f7`.

В 1680 строках положительный предел задаёт корм. В 240 корм есть,
кислорода не хватает. В 480 нижняя граница света нулевая из-за
отсутствующих данных, в 420 из них верхняя даёт положительный предел.
Нельзя складывать независимые участки или считать поддержание покоя
воспроизводством популяции. Далее нужны меняющийся запас водорослей,
ночные минимумы O₂ и температурная зависимость. Плагин, API, движок,
прежние серии и статьи A/B не менялись.

## Пищевой и кислородный пределы S7, 16 декабря

Science S7. Этап `5916d273b4d78f1200df792d493be459653fdb20` из `da0d46ef621538603d711f35e4e5bec02c3bc8f8`.
Реализация в `tools/reproduce/production/Animals.h`, обоснование
в `docs/production-animals.md`. У исполнителя прошли C++17 с
предупреждениями как ошибками и независимая проверка 2400 вариантов
вместе с Plants.h на C++20. Максимальная абсолютная разность 5,69×10⁻¹³.
В синтетическом примере при 0,15 г C/м²/сут дополнительный расход
0,37 г O₂/м²/сут переключил предел с корма на кислород. Этот пример вне
основной сетки. Далее проверить все строки по исходному архиву S6,
разделить нулевые пределы и сохранить чувствительность к графику света.

## Первичная продукция S7, 16 декабря

Science S7. Этап `326ebc2acb0c6d2de4d7a48983876ce840991f83` из `4cff294aaab7f8c70dc2cd5c513242a1981e96ff`
по протоколу `0657a50e3506e1b6b9ae4f7299f3382d6ce5ac0e`.
В `tools/reproduce/production/Plants.h` и `docs/production-plants.md`
сопоставлены две длительности освещения с одинаковым количеством
фотонов, два уровня доступности ресурсов и 75 световых участков
с обоими пределами. Обе прямые сборки прошли 600 проверок с совпадением
по 17 значащим цифрам и погрешностью валового потока против независимой
проверки ≤ 4,45×10⁻¹⁶ г C/м²/сут. Запас растений задан, его изменение
во времени не моделируется. Далее передать избыток углерода после
замещения и чистый поток O₂ в расчёт предельной плотности.

## Поглощение в атмосфере и чистой воде S6, 16 декабря

Science S6. Этап `c038d5559043ab0910d8ff4e563fec14c485350b` после атмосферы
`44443978900053b843bc7cbbdf925dba722e190d` и воды
`c96a09e3861242758a5aa8fb6f0699d3ff3cebcf`. Протокол
`tools/reproduce/absorption/protocol.json` зафиксирован в
`cef5f3df6bddd172e9bc3e07d3a35cce5577b5be`.
Запуск и допущения в [методике](absorption.md) и [отчёте](absorption/README.md).
Изменены CMake, `tools/reproduce/absorption/{Absorption.cpp,report.py}`,
`tests/absorption.py`, запись `docs/delivery.json` и общие документы.
Проверка consumer_check прошла для пина `cec3f65ba501b99f70aa7642b6494677e40be8cb`.
Прошли восемь целевых CTest (plugin_0/1, kerr_0/1, absorption_0/1 и обе
проверки паритета). Полный CTest локально не запускали.
Все 1800 строк `docs/absorption/scan.csv` совпадают в двух режимах,
при повторном расчёте и в отдельной строгой сборке C++20. SHA-256 LF
`0fe5ef8e200b704de6a771c76fee207e37cdd9b396cf41cfd4618789fc3d3784`.

Максимальный сдвиг по спектру 2,681×10⁻⁵, по углам 2,256×10⁻⁶ доли
входящего потока соответствующей полосы. Эти проверки не устраняют пробелы
в покрытии O₂. На орбите Миллер 99,17% энергии вне диапазона модели
100–700 нм. Далее нужны коротковолновые сечения и проверка устойчивости
самой атмосферы. Глубины относятся к чистой лабораторной воде.
Плагин, интеграция с биосферой, движок и статьи A/B не менялись.

## Прямой свет в воде S6, 16 декабря

Science S6. Этап `c96a09e3861242758a5aa8fb6f0699d3ff3cebcf` из `f4ccdea19719d858f0900ea65080d40eb884acc5`.
В `tools/reproduce/absorption/{Spectrum.h,Water.h}` и
`tools/reproduce/kerr/Radiation.h` общий интегратор неба и перенос
прямого излучения до заданной глубины с учётом отражения и преломления.
Данные и ограничения в `docs/absorption-spectrum.md`,
`docs/absorption-water.md`. Повторный запуск обеих сборок дал в точности
прежний файл из 5616 строк S5. По трём разрешениям отклонение от значений
S5 для энергии, коротких волн, УФ и фотонов в 400–700 нм ≤ 3,11×10⁻¹⁵.
Повторная проверка не заменяет эксперимент на реальном водоёме.
Далее закрепить балансы, границы неизвестной части и проверки сходимости.

## Атмосферные колонки S6, 16 декабря

Science S6. Этап `44443978900053b843bc7cbbdf925dba722e190d` из `5dbd2670bf22e7ef0922b970e9e416cd2a9a579a`
после фиксации протокола `cef5f3df6bddd172e9bc3e07d3a35cce5577b5be`.
Реализация в `tools/reproduce/absorption/{Atmosphere.h,AtmosphereFits.h,fit_atmosphere.py}`,
источники в `docs/absorption-atmosphere.md`. У исполнителя прошли обе
сборки и совпали результаты для 14 длин волн. Повторное получение
коэффициентов из трёх файлов атласа даёт тот же заголовок. Поддержка
для смеси газов полная только в 205–240 нм. На остальных участках
нужно сохранить нижнюю границу поглощения и ограничить пропускание
сверху, в том числе после прохождения воды.

## Устойчивость и облучение S5, 16 декабря

Science S5. Этап `3627d366f54d1f324ee707eaaad3243359d49ab3` после орбит `09222843dec8a550bc43cdb53692f814ae6f47fc`
и излучения `124851930f8257eb0026d4d622734d4715e346e8`. Протокол
`tools/reproduce/kerr/protocol.json` зафиксирован до реализации в
`a824a480ec9c836f72b9c4ea9014dd2d7ed80846`. Запуск и ограничения описаны
в [методике](kerr.md), [полном отчёте](kerr/README.md) и `docs/delivery.json`.
Добавлены `tools/reproduce/kerr/{Kerr.cpp,report.py}`, цели CMake и
`tests/kerr.py`. Пин `cec3f65ba501b99f70aa7642b6494677e40be8cb` прошёл
consumer_check. В обеих сборках одинаковы все 5616 строк. Повторный запуск
дал тот же файл `docs/kerr/scan.csv`, SHA-256 LF
`1d8f578a3a43262437933f5cb83b9e6899679fb2294462ae7b2f6cbed9d9c5fa`.
Прошли пять целевых проверок CTest (plugin_0/1, kerr_0/1 и kerr_parity). Полный CTest
локально не запускали.

Строго устойчивы 2716 точек, дополнительный приливный критерий проходят
999, всё вместе с потоком — 181. Часы Миллер согласуются с ориентиром,
поток ниже на 27,98%. Проверка через предельный интеграл добавлена после
сравнения. Дальше независимо проверить расхождение трассировкой лучей.
Яркость звёзд и аккреции, атмосфера и эволюция орбит остались за рамками.
Прежние серии S1–S4, статьи, плагин и движок не менялись.

## Микроволновый фон S5, 16 декабря

Science S5. Этап `124851930f8257eb0026d4d622734d4715e346e8` из `56cd81d50535b2589b94d3c4f633a8d03272aa8f`.
В `tools/reproduce/kerr/Radiation.h` и `docs/kerr-radiation.md` рассчитаны
тень, сдвиг частот и приходящий спектр. На 688 геометриях при удвоении
углового разрешения с 1024 до 2048 интервалов максимальное относительное
изменение полного потока составило 1,923×10⁻⁹. Отдельная проверка
исполнителя C++17 с предупреждениями как ошибками прошла. На орбите
Миллер получили 302,47 кВт/м² вместо 420 в литературе. Следующий шаг —
сохранить расхождение и сравнительный расчёт вместе с архивом двух сборок.

## Орбиты Керра S5, 16 декабря

Science S5. Этап `09222843dec8a550bc43cdb53692f814ae6f47fc` из `b30f4ffc89e61db2f7b9e8d2cb173c6c68f494c8`
после фиксации протокола `a824a480ec9c836f72b9c4ea9014dd2d7ed80846`.
В `tools/reproduce/kerr/Orbit.h` и `docs/kerr-orbit.md` выведены устойчивая
форма ISCO, отношение хода часов и линейное растяжение на радиус Земли.
У исполнителя пройдены обе прямые сборки C++20 с предупреждениями как
ошибками, 5616 орбитальных строк совпали побайтно. У 2752 точек r ≥ ISCO.
При сравнении с 72-значным Decimal относительная ошибка dt/dτ ≤ 5,64×10⁻¹⁶.
Оценка приливов не моделирует деформацию тела. Далее интегрировать
излучение и одновременно проверить сетку в обеих сборках SDK.

## Связанные расчёты S4, 16 декабря

Этап `7175b697c2ce9454ff6bb6c787bcd2b0847f0720` от
`66ff3a4d1432cfd6e2668419d67fb3715299d29e`. Протокол до расчётов
`32db6bbb4239689dfbb71127a4f1121925d8ef4e`. В `CMakeLists.txt`
добавлены `genesis_coupled0` и `genesis_coupled1`.
[Методика](coupled-history.md) описывает запуск
`tools/reproduce/coupled/Coupled.cpp` через `report.py`.
В [архиве](coupled-history/README.md) 7 276 записей об атмосфере,
404 орбитальных, 80 по внутреннему строению и 34 сравнения с оценками.

На macOS arm64 при пине `cec3f65b` прошли оба `plugin`, оба
`coupled_history` и `coupled_history_parity` с
`tests/coupled_history.py`. Две сборки SDK дают одинаковые байты
всех трёх рядов при повторных запусках. В отдельной сборке C++17
на +50 млн лет у Титана без `-ffp-contract=off` последняя цифра
массы расплава отличалась на 2,1 × 10⁻¹² относительно. Повтор
с этим флагом полностью совпал. Исходная серия S1–S3, расчёты статей
A и B и публичный API сохранены.

Не использовать выполнение численных проверок как меру точности модели.
У земного аналога расчётный минимум воды расходится с реконструкцией
поступления в стратосферу. У спутников и новая серия выходит за
сопоставляемые интервалы. Дальше проверять вертикальные профили,
захват в резонанс и обратную связь диссипации с вязкостью льда.

## Тепловое ядро и лёд под давлением, 16 декабря

Science S4c и S4d. Этап `c81dae35fe58af274ae5c62a33181006177ec0ea`
содержит изменения `ecd40e3504342f40bbdb41962028bd0f02a8f2eb`.
[Методика](coupled-ice.md) и `tools/reproduce/coupled/Interior.h`,
`Ice.h` используют среднюю мощность [орбит](orbit-history.md) на
шаге, а для отчёта берут мгновенную мощность. У 16 вариантов и 80
срезов проверены запасы вещества, тепло, переходы фаз и повторяемость.
При удвоении разрешения по времени различие эквивалента расплава
до 0,092 км, по пространству до 0,13 км на Европе, 0,066 на Энцеладе,
5,61 на Титане. Номинальные расчёты с резонансом и без него дают
одинаковые исходные состояния Энцелада. Через 50 млн лет при связи
остаётся 12,36 км расплава, в контроле запас исчерпан. Прогноз зависит
от модели переноса. Следом сверить на двух сборках и сравнивать с
наблюдениями только значения при t = 0.

## Молодая звезда и вертикальный перенос воды, 16 декабря

Science S4a, S4e. Этап `a0ec4316c99a7098c362db192f64da5d05e25d79`
содержит изменения `a197f0874875e0331bc649235a168f26e6bc95b7`.
В `tools/reproduce/coupled/EarlyWater.h` и [описании](early-water.md)
четыре истории на каждом из четырёх аналогов с общим фоном азота
1 бар. При проверке первого шага 1 млн лет ошибка запаса достигала
0,001162 исходной массы. Уточнение раннего интервала и проверка
на половинном и четвертном шаге снизили максимум до 3,63 × 10⁻⁵.
Две нативные сборки прошли проверки и дали одинаковые 7 276 строк.
За первые 90 млн лет опыта аналог у M-карлика теряет большую часть
воды, утраченной за всю серию. У Земли холодная ловушка даёт 80,75 ppmv
при ориентире 3,5 ppmv для поступления воды в стратосферу. Следом
проверить общую сборку и таблицы. Перенос в верхнюю атмосферу требует
независимой проверки для разных газовых составов.

## Обмен энергией в паре Энцелад — Диона, 16 декабря

Science S4b. Этап `704fedfc59eceec73547a3175ba625e25e81b69f` от
`66ff3a4d1432cfd6e2668419d67fb3715299d29e`, протокол
`32db6bbb4239689dfbb71127a4f1121925d8ef4e`.
`tools/reproduce/coupled/Orbit.h` и [описание модели](orbit-history.md)
задают удерживаемое соотношение средних движений 2:1, контроль без
связи и два варианта внешнего момента. Для точной соизмеримости берём
начальную полуось Дионы 378 436 км вместо 377 700 км по каталогу.
Это условная проекция на 100 млн лет от близких к сегодняшним условий.
Захват и либрации фаз не моделируются.

Нативная сборка C++20 с предупреждениями как ошибками прошла
`orbit::verify()`, включая шаги 0,025 и 0,0125 млн лет, изолированную
систему и передачу тепла. У 404 строк максимальные относительные
невязки энергии и углового момента на положительных временах ниже
2 × 10⁻¹¹. Через 100 млн лет в связанном варианте тепло 9,23 ГВт,
в контроле практически ноль. Следом сверить тепловой интегратор с
орбитальной мощностью и воспроизводимостью обеих сборок плагина.

## Независимые сравнения шести историй, 16 декабря

Science S1–S3. Этап `84167756a406c12a1db8e03157675ad57bb5b75d`
от базы `00b41439cd137976d8e2558e7b8dd0b9dd28c21e`.
До расчётов в `76150ffe5becfa5e9178cc072cdf57742e08c8d5`
зафиксирован [протокол](../tools/reproduce/history/protocol.json).
В `ca8a1acc909b111acad6930f9bc234db7ec95394` записана первая
серия без четырёх последующих опытов чувствительности.

Команды в [методике](system-history.md). В `CMakeLists.txt` собраны
`genesis_system_history0` и `genesis_system_history1`. В
`tools/reproduce/history/` общая точка входа `History.cpp`, а
`report.py` сравнивает наборы до записи в новый каталог. На macOS arm64
при пине `cec3f65b` прошли оба `plugin`, оба `system_history`
и `system_history_parity` с `tests/system_history.py`. Строки в
[архиве](system-history/README.md) совпали с независимыми запусками
обоих расчётов побайтно. В солнечной серии 14 784 записи, у спутников
72, в сравнении 42 наблюдательных проверки и 33 строки контекста.

Результаты указывают на ограничения гипотез. При малой доле H одинаковое
удержание 99,65 % связано с пропорциональностью начального запаса и
потока массе планеты. Все три случая с общей нормировкой у Земли
остаются ниже выбранной оценки объёма океана. Замер Европы региональный.
Объём условного расплава на Титане ничего не говорит о связности воды.
Следующий шаг S4 — проверить зависимый от времени перенос водорода
и тепла, выделив новые наблюдения до сопоставления. Публичный API
и исходные расчёты статей A и B не затронуты.

## История Солнца и воды, 16 декабря

Science S1. Этап `b9cfa36345c8d4975ad958fd9e12c39f4e1b6502`
включает локальный squash `322876386deb7f5834b15fe655b4d37b87864dce`.
`tools/reproduce/history/Solar.h` и [описание](stellar-history.md)
задают возраст 100–4570 млн лет и явное исчерпание запаса.
Две нативные сборки дали одинаковые 14 784 строки. Первые 9 408 с
заголовком побайтно совпали с [первой серией](../tools/reproduce/history/first-run.md).
Относительная ошибка дозы по отношению к аналитическому интегралу
до 1,08 × 10⁻⁵. Уменьшение шага до 0,25 млн лет меняет запас не более
чем на 2,76 × 10⁻⁶ начальной массы и время исчерпания не более чем на
0,00160 млн лет. В пяти из семи исходных вариантов все три планеты
теряют всю воду. Для каждой планеты проверить общую таблицу на обоих
режимах. Малую доступность водорода и общую нормировку отмечать отдельно.

## Тепловой баланс спутников, 16 декабря

Science S2. Этап `a27aedc088295b5948fc4d1d992d44f2be9a777d`
включает локальный squash `e546f41374cb843d7c3c68a6af6f504d370d93f7`.
В `tools/reproduce/history/Ice.h` и [описании модели](moon-history.md)
зафиксированы входные величины и пределы активной толщи. Отдельная
сборка с проверками дала повторяемые 72 строки. На 288 контрольных
состояниях при шагах 0,5 и 0,25 млн лет расхождения по толщине льда
не превысили 0,072 м, по температуре 0,00155 K, по запасу тепла 0,00161 %.
При поддерживаемом эксцентриситете на Европе 3,93 км льда, на Энцеладе
30,52 км, приливное тепло Титана 295 ГВт. Все три результата выходят
за выбранные интервалы. Дальше проверить оба режима с общим отчётом
и отдельно оценить допущения о переносе тепла и состоянии глубокого льда.

## Повторная съёмка шести миров, 16 декабря

ROADMAP Stage 3, пункты 4 и 7. Этап `326a458c049ab6743533c074f7ae82e4c89918c7`
включает локальный squash `08e52f2d514931742e2591d6d83f12f824e39d4b`.
В [ролике](fauna/six-planets.mp4) 1890 кадров, 63 с H.264, 1280×720.
SHA-256 `005a21d325a52a60058717700e0708f6a29de91a0e2a58bc2e2dd6e8ece459ff`.
Проверены декодирование и кадры. Последние две главы сняты под углами
−88° и +86°. Для обзора стоп на участке отрисовано 340 травинок.
В главе с 3 g увеличен постоянный фрагмент 800×450.
В `docs/fauna/six-planets.json` изменены только эти два угла.

`tests/six_planets.py` прошёл в обоих числовых режимах. Синтетические
проверки отклоняют пропавшую, застывшую или скользящую лапу, пропуск
подъёма, слишком быстрый шаг, неподвижное тело и общее покачивание лап.
В `examples/six_planets.py` проверены 6×310 исходных кадров Metal и
по 270 показанных поз. Во всех мирах прежние маршруты. В жарком мире
на цикл приходится 39,20 кадра вместо 3,20, при 3 g — 7,11 вместо 3,68.
Все шесть повторно собранных из исходных векторов GLB побайтно совпали
с новой съёмкой. Первые четыре совпали и с исходным фильмом.
У остальных сохранились геометрия, материалы, скелеты и веса.
Повторный запуск `specimens0` при монтаже задержался. Фильм собран
через `compose` по проверенной сводке. Методика в [evolution.md](evolution.md).

Следом проверить сгибание и контакты на неровных склонах уже по
поверхности подошв. Частота шага сама по себе этого не гарантирует.

## Походка в двух последних мирах, 16 декабря

ROADMAP Stage 3, пункты 4 и 7. Этап `55dd1b37bd4614fea3bda5d231f41bf4a88e8c7e`
включает локальный squash `00953960ee2f87f4058016d8b9d7bcac4f3088c1`.
У широко расставленных лап почти весь вылет уходил в сторону.
`src/Gait.cpp` оставляет место для шага вперёд и назад и сохраняет
одинаковую колею между аллюрами. В `src/Animate.h` и
`examples/scene/Creatures.h` темп родной модели учитывает фактический
путь и масштаб. В `src/Bake.h` и `examples/scene/Lineage.h` версия
`genesis-bake/5` обновляет клипы в кэше. Журнал `examples/scene/Crowd.h`
теперь показывает концы всех лап. Подробности в [gait.md](gait.md)
и [morph-runtime.md](morph-runtime.md).

Проверены `tests/Animate.cpp`, исходные планы `tests/gait_sun.vector.json`
и `tests/gait_dense.vector.json`. На них `morph export --gaits` не дал
недостижимых целей. Максимум ошибки опоры на ключах и переходах составил
4,18 и 1,96 мкм. Расчёт поз из GLB дал ход лапы вперёд и назад
40,7 → 485,3 и 61,3 → 116,9 мм, длину шага 54 → 645 и 105 → 200 мм.
Первый `tests/morph_export.py --quick` с ARM64 Python и x86_64 morph
остановился на medusa. Повтор с обоими ARM64 прошёл, включая medusa и
49 ключей квадрупеда и гексапода. Общая проверка поз используется
также в `tests/scene_bake.py`.

Следом сверить перезаписанные главы и ход лап на показанных кадрах.
Высота корня общая для тела. Точное прилегание кожи к неровной земле
у этих моделей остаётся отдельной задачей.

## Studio и проверка файлов для Unreal, 16 декабря

ROADMAP Stage 2. Этап `b00ec40916eaa85c7932f7ca8fb654f69a613ae9`
включает локальный squash `7a5d8915c3a9f1a37f905b770d457fd0ad0e65fd`.
В Studio 4.2.0 на macOS [проверка через MCP](studio.md#три-вида-в-открытом-проекте-studio)
в `tests/studio_live.py` заняла 25,0 с от запуска приложения.
В открытом тестовом проекте подтверждены три роли, сохранение рецептов
командой `lock`, SHA-256 и точное обратное чтение. Ручная работа в
панели осталась непроверенной. Кнопка `save` сохраняет мир без закрепления
рецептов.

В [процедуре для Unreal](export.md#проверка-трёх-ролей)
`tests/unreal_import.py --preflight` прошла проверка пяти исходных GLB,
включая повтор на общей ветке. Три отрицательные пробы на рабочей ветке
отклонены. Unreal Editor не найден. Далее в тестовом проекте UE5 выполнить
`import_set` и `verify_set`, проверить воспроизведение анимаций, а в
Studio отдельно пройти сценарий дизайнера через панель.

## Одна исходная линия, шесть миров, 16 декабря

ROADMAP Stage 3. Этап `257d39adc5dd805bff3286f79b55813fb0288207`
включает локальный squash `fa07c23442a1fc9f7dc8fca25eaa810c8fbaae5e`.
В [evolution.md](evolution.md#один-предок-шесть-миров) есть
[фильм](fauna/six-planets.mp4) и [запросы](fauna/six-planets.json).
Сценарий `examples/six_planets.py` сравнивает потомков морской линии 0
и ползуна 1 после 1024 эпох. Ветки дальше различаются. Съёмка с
`GENESIS_WILD_REGIONAL=0` сохраняет планетарные тела.

На Metal получено 6 × 310 кадров. На отдельной сборке проверены скелеты,
журналы, повторяемость шести GLB и полное декодирование. На общем
дереве проверены титры и шесть планет, H.264, 1280 × 720, 1890 кадров,
63 секунды без звука. `tests/six_planets.py` прошёл с обеими сборками
specimens и отклонил подмены происхождения и родословной.
В `CMakeLists.txt` добавлен и обнаружен CTest `six_planets`. При
изменениях Evolution сверить планы и при необходимости переснять ролик.

## Модели по биомам, 16 декабря

ROADMAP 2c, 7 и 9. Этап `c2d0372eb361f7e53db8e3a16c3bf47d69853616`
включает локальные изменения `03792002` и `292e82d7`.
В `src/Living.h` сохраняется связь стада с исходным биомом.
В `examples/scene/RegionalForms.h`, `Lineage.h`, `Crowd.h`,
`Creatures.h`, `Wild.h` и `WildScene.cpp` — выбор до трёх новых
моделей на нишу, с приоритетом явно загруженных видов.
См. [living.md](living.md) и [living-ecology.md](living-ecology.md).
Отделённые спутники пока используют базовое тело. Для сравнения
`GENESIS_WILD_REGIONAL=0` сохраняет заселение и отключает местные формы.

В рабочей ветке прошли `tests/Ecology.cpp`, `tests/Kit.cpp` и
`tests/WildNet.cpp` в двух режимах. Два прогона `turntrot` с исходными
GLB сохранили животное 68 и измерения 4,471 → 0,002 и 2,795 → 0,003 мм.
На объединённом дереве повторно собраны и пройдены обе проверки Kit,
пересобраны `genesis_bake` и `genesis_wild`. В 60 кадрах Metal
совпали оба идентификатора, биома и ключа моделей из
[wild-biomes.png](fauna/wild-biomes.png). Размеры по плану
823 и 1 334 мм при 18 854 и 18 650 треугольниках. Далее проверить
выбор модели для отделившихся спутников.

После дополнительной защиты гладких тел повторно прошли `morph_sheet`
и `tests/morph_q1_smooth.py` на seed 42 и 43 с теми же хешами.
Полный журнал выбора участков папоротника в bake на seed 42 совпал
во всех 770 строках, время 968,36 → 9,83 с. Это только планирование
до построения сетки.

## Швы у животных, 16 декабря

ROADMAP 3 и 4. Этап `19e2a7fa7712e1b926d1d209cd6eb6f98eec88ea`
включает локальный squash `274805308989b958f173b4a54cc8213053a0821d`.
В `src/MorphLabel.h` ограничение смещения вершины равно четверти длины
её кратчайшего ребра. Если сглаживание не укладывается в ограничения или
проверка граней не проходит, остаётся прежняя сетка. Тесты в
`tests/MorphSheet.cpp` учитывают также шов, устранённый смещением одного
кольца, недопустимый перегиб и уже гладкую поверхность.

Прошёл `morph_sheet`. Перед добавлением проверки исходной гладкости
`tests/morph_q1_smooth.py` на объединённом мешере подтвердил
`geometry.validate_q1` и равенство GLB при 1 и 2 потоках для seed 42 и 43.
Максимальные углы 29,491° и 29,861° при 52 756 и 52 750 треугольниках.
Подробности в [morph-runtime.md](morph-runtime.md). Далее устранить
оставшиеся резкие рёбра fish и hexapod и превышения бюджета fish и serpent,
затем проверить полную матрицу Q1.

## Память генератора растений, 16 декабря

ROADMAP 3 и 5. Этап `401d0a205b4a75b2590e8546f7fbe5635d57e20e`
после плана `c54a921b`. В `src/MorphMesher.h` хранится решение по ячейке и
маска знаков углов. Порядок обхода, обработка нулевого расстояния и параметры
сетки сохранены. В `src/MorphTopology.h` разнесены по времени проходы
проверки топологии. В `src/MorphSdf.h` и `src/MorphSheet.h` консервативная
проверка границ ускоряет выбор свободных участков листьев.

На seed 42 совпали GLB кактуса в bake, кустарника в game и четвероногого
в bake до сглаживания. На кактусе RSS снизился с 2399 до 775 МиБ при
94,94 и 95,20 с. На траве в game сохранилась ошибка топологии и совпала
диагностика, RSS 2697 → 1236 МиБ. Прошли `tests/MorphSheet.cpp` в обычном
режиме и при `MORPH_DC_REBUILD=1`, а также `tests/morph_plant_memory.py`
на кактусе в game с полной перестройкой. Замеры и методика в
[plant-memory.md](plant-memory.md). Далее проверить тяжёлые растения в
bake на обоих seed и разобраться в непройденной проверке замкнутости.

## Проверка эталонов C++ для Morphospace Q1, 16 декабря

ROADMAP 3 и 4. Коммит `86fdda55a8a489c7d7a7b13503e29af8f3bcef69` из `08c78af4e499d6c7c3a429edd55870f10abdade6`. В `tests/morph_q1_matrix.py` добавлена отдельная диагностика экспорта. Шесть проверок самого инструмента в `tests/morph_q1_matrix_checks.py` прошли. Первый запуск с ограничением времени дал 14 экспортов и 14 таймаутов. Повторный запуск без этого ограничения довёл число измеренных случаев до 20, хеши 14 повторных GLB совпали. Метки частей найдены у всех 20, в лимит треугольников уложились 16. У всех 20 нашлись рёбра с углами выше 30°. Полная приёмка Q1 остаётся открытой.

[Подробные замеры](morph-runtime.md#measured-coverage-on-macos-arm64-16-dec-2026). Дальше нужно снизить стоимость расчёта тонких листьев и повторить восемь незавершённых случаев для fern, grass, shrub и tree, затем проверить гладкость и бюджеты fish и serpent.

## Три вида в Studio и заселение регионов, 16 декабря

Ветка `claude/wild-trot-terrain`. План этапов закреплён в `50db8f8bb9c3ab617a320fbd5c9319372b739dea`.

- ROADMAP 2c и 9, коммит `9fbfdd19f3b8df4f396e1fa910b409f328954fb0` из `a5922d0c1fee7b2ea3e6514008d3f1ae2353100a`. В `src/Living.h` и `examples/scene/Wild.h` пригодность места для стада зависит от годовой плотности ниши. В `examples/scene/WildNet.h` версия билета `genesis-wild-4`. Прежние клиенты не подключаются. [Описание модели](living-ecology.md#заселение-регионов-по-биомам) и [сети](multiplayer.md).
- `tests/Ecology.cpp` в двух численных режимах дал одинаковые отчёты. На границе регионов осталось 58 из 115 особей, на Земле в радиусе 450 м — 2 280 из 2 981. После повторной загрузки совпали все ID. В `tests/WildNet.cpp` прошли оба режима, подключение трёх игроков, повторное подключение на такте 300, режим rollback с подтверждением такта 600 и отказ старому билету. После пересборки `genesis_wild` пройдены `--turntrot`, `--slalom` и `--alarm`. В каждой из пяти записей Metal все 181 поза совпали по траектории, опоре и наклону с предыдущей сборкой.
- ROADMAP, этап 2, коммит `43c711cb165d365bfd911ce6ef4835e0661622e5`. В `studio/GenesisStudio.cpp` действие `genesis_catalog` с `action: "lock"` сохраняет фактические рецепты и их seed, `examples/world.py --locked` запекает выбранные виды. Ошибка чтения, подмена рецепта и повтор имени проверены в `tests/studio_species.py`. В `studio_check` прошла проверка прежних девяти операций. Правила работы с набором описаны в `skills/genesis-world/SKILL.md` и [документации Studio](studio.md#закрепить-три-вида-для-экспорта).
- В изолированном проекте Unity 6000.0.71f1 с glTFast 6.22.0 `tests/GenesisImport.cs` проверил три GLB из векторов формы и два из сохранённых рецептов животных. Проверены материалы, кости, три клипа и движение костей шага. Дерево статично. Повторный запуск другой версии генератора может изменить сетку при том же рецепте. Дальше стоит проверить [импорт в Unreal](export.md#проверка-трёх-ролей) и путь дизайнера в живой Studio с замером времени.

## Переход на рысь в поворотах и опора на неровностях, 16 декабря

Ветка `claude/wild-trot-terrain` от `ce23b41e` (PR 140). Коммит `e26a668c1d8d2dd364ac41d3904e0c327e767199`, ROADMAP 4, 7 и 9. Перед слиянием подтянут `main` до `f16af587`.

- В `examples/scene/Footing.h` и `examples/scene/Crowd.h` переступ продолжается внутри `WalkToTrot`. В начале перехода нужны две другие опоры, при смене на диагональные пары достаточно одной. Порог касания 0,9% высоты ноги ухудшал обычный шаг. Оставили его только в переходе, для остальных клипов сохранили 0,4%. На гребнях корпус следует плоскости по четырём точкам, лапы подстраиваются по высоте каждой подошвы.
- В `examples/scene/FootingCheck.cpp` на Mac прошли 56 поворотов, 32 проверки шага и 48 переходов на четырёх моделях. Ещё 16 прошли на старых GLB только с шагом. После пересборки отчёт по четырём моделям совпал побайтно. На неровной S-дуге при 60 Гц по всем лапам в опоре скольжение составило 2,880 → 0,077 мм за отсчёт (821 → 744 пары), максимальное проникновение в грунт — 63,81 → 1,78 мм.
- Офлайн-сценарий `turntrot` в `examples/scene/WildScene.cpp` проверен через `tests/wild_footing.py --turntrot` на Metal. Совпали маршрут, скорость, наклон и время клипа в 181 паре поз. В 26 позах перехода на двух дугах скольжение составило 4,471 → 0,002 мм/кадр при 30 Гц. Максимальная ошибка высоты опорной подошвы за запись составила 2,795 → 0,003 мм. Прошли также `--slalom` и `--alarm`. После обновления движка оба прохода по 180 кадров повторили с теми же результатами. Конфигурация на `cec3f65b`, к концу сборки исходники движка на `711e542015`. Изменённые `Rollback.cpp` и `Rollback.h` отсутствуют в зависимостях всех 197 единиц сборки сцены. [Условия](living.md#переход-на-рысь-в-повороте) и [сравнение в замедлении](fauna/wild-turn-trot.mp4).
- Дальше стоит проверить торможение с рыси до шага на смене дуг и предел хода лапы на высокой ступени. В чистой рыси дополнительный переступ не запускается.

## Переступ на S-образных поворотах, 16 декабря

Ветка `claude/wild-s-turns` от `3d89c9ad` (PR 139). Коммит `a92af3ec98aa6d3e28a6f3757d8ab8c16fc10a14`, ROADMAP 4, 7 и 9.

- В `examples/scene/Footing.h` и `examples/scene/Crowd.h` прогноз выноса выбирает одну лапу для переступа в `Walk`. Две другие должны быть в опоре. Сохранено ограничение 32% высоты ноги. Увеличение одного лишь выноса в первом опыте оставляло скольжение. Переносы без очереди иногда оставляли одну опору. В финальном варианте на всех проверенных маршрутах остаются минимум две.
- `examples/scene/FootingCheck.cpp` на Mac проверил 56 прежних поворотов и 32 новых прогона на четырёх моделях при 30 и 60 Гц. Ещё 16 прошли на двух старых GLB только с шагом. На S-поворотах при 60 Гц снаружи 8,249 → 0,012 мм за отсчёт по фактической высоте подошвы (550 → 413 пар). На одиночной дуге 8,928 → 0,015 мм. Максимум единичного сдвига снаружи 1,33 мм в основной серии. Коррекция меняет длительность опоры, для сравнения используйте строки `curve`.
- `examples/scene/Slalom.h` и `examples/scene/WildScene.cpp` задают офлайн-маршрут копии для отрисовки. `tests/wild_footing.py --slalom` на Metal проверил два прохода по 180 кадров, 181 пару поз, 13,687 → 0,002 мм/кадр на поворотах по всем лапам. Исправлен скачок при совпадении конца переступа и переноса в клипе, а также округление при повторной отрисовке. Прошёл обычный сценарий `--alarm`. [Видео и условия](living.md#переступ-на-s-образных-поворотах).
- Дальше стоит проверить переход с шага на рысь прямо в точке смены дуги и неровный грунт. В одном отсчёте на склоне зазор лапы, отмеченной опорной, достиг 6,32 мм. На рыси и галопе автоматический переступ не запускается.

## Итоговая проверка в main, 16 декабря

Ветка `claude/genesis-main-only-ci` от `27c4c97a` (PR 138). Коммит `52f74446976be4ae01f0895b5ef19662ed2d39e6`, ROADMAP 8.

В `.github/workflows/ci.yml` остался один автоматический запуск при push в `main`, в `.github/workflows/platforms.yml` — только ручной. Локально проверены YAML обоих файлов, фильтр ветки, один вызов CTest и отмена предыдущего запуска. Задания совпадают с исходными. После слияния проверить один успешный CI для итогового SHA в `main` и отсутствие повторного прогона при синхронизации.

## Внешний шаг и наклон в поворотах, 16 декабря

Ветка `claude/wild-outer-bank` от `7ec287aa` (PR 137). Коммит `eaf59b58bf93664d4996f3c35b346089aca52b6e`, ROADMAP 4, 7 и 9.

- В `examples/scene/Footing.h` внешний шаг учитывает радиус и темп шага, корпус наклоняется относительно склона. В `examples/scene/Crowd.h` и `examples/scene/WildScene.cpp` используются часы анимации, гравитация планеты и два переключателя для сравнения. Предел удержания точки опоры остался 32% высоты ноги. Дополнительное опускание корпуса из-за наклона ограничено 7%.
- Первое ограничение угла по досягаемости давало скачки до 13° за отсчёт. Компенсация подъёма бедра снизила максимум до 1,49° на 56 маршрутах. При тревоге длинный шаг на малой скорости давал 0,336 мм скольжения за кадр на шаге. После плавного уменьшения выноса осталось 0,001 мм/кадр.
- Mac, оба режима, 148/148 CTest. В `examples/scene/FootingCheck.cpp` проверены четыре GLB, три аллюра и четыре перехода в обе стороны. На 2 201 паре на сторону скольжение снаружи 7,34 → 5,23 мм за отсчёт, внутри 3,93 → 3,89. Проверены длина костей, пауза, прямой ход после поворота, остановка, телепортация и зависимость от гравитации.
- Metal, `tests/wild_footing.py --alarm --turn-control --bank`, углы 0° и 50°, по два прогона по 180 кадров. Пик 13,05°, на переходе шаг → рысь 2,027 → 0,034 мм/кадр. Разделять stdout и stderr при записи, иначе диагностическое сообщение рендера может разорвать строку координат. В `tests/wild_track.py` у травоядного и хищника прошёл переход 0 → 1 → 2 → 1 → 0. [Методика](living.md#внешняя-дуга-и-наклон-корпуса) и [видео](fauna/wild-bank.mp4).
- Дальше стоит проверить быстрые S-образные повороты и смену опоры на шаге. У внешних лап на шаге остаётся 8,98 мм за отсчёт на контрольных дугах.

## Внутренний шаг на поворотах, 16 декабря

Ветка `claude/wild-inside-stride` от `7def730f` (PR 136). Коммит `c23ece3a345bfe91b79fa869a61f112c3fb088a3`, ROADMAP 4, 7 и 9.

- `examples/scene/Footing.h` оценивает кривизну по перемещению и повороту животного, укорачивает вынос внутренней лапы и смещает её поперёк курса. В `Crowd.h` и `WildScene.cpp` оставлено сравнение через `GENESIS_WILD_TURN_STRIDE=0`. [Замеры и ограничения](living.md#длина-шага-на-внутренней-дуге).
- На Mac прошли все 148 CTest. В `examples/scene/FootingCheck.cpp` исправлена обнаруженная при проверке прямого хода погрешность кривизны в `Footing.h`. Проверены пауза, смена направления и три масштаба. В 56 поворотах по 90° на четырёх GLB скольжение внутри дуги снизилось с 6,11 до 3,93 мм за отсчёт, снаружи осталось 7,34 мм. По 2 201 паре на сторону.
- В `tests/wild_footing.py --alarm --turn-control` на Metal два прохода по 180 кадров с одинаковыми ID, маршрутом и временем клипа. В 12 из 84 контактов изменилось место приземления более чем на 1 мм, среднее скольжение по фазам изменилось менее чем на 0,001 мм/кадр. [Сравнение с замедлением](fauna/wild-turn.mp4).
- Дальше стоит проверить работу внешних лап, особенно на шаге, где на этой серии поворотов остаётся 10,49 мм за отсчёт. Сохранить раздельную проверку обеих сторон и прежний предел досягаемости.

## Повороты и смена аллюра, 16 декабря

Ветка `claude/wild-gait-contact` от `6d495f85` (PR 134). Коммит `6419614efa793fa1b48da38adcd3c306b008abc5`, ROADMAP 4, 7 и 9.

- `examples/world.py --wild`, `fauna.py`, `gait.py` запрашивают дополнительные аллюры. `examples/scene/Footing.h` и `Crowd.h` используют точки подошвы до выгрузки меша, `Creatures.h` согласует переход со скоростью. `WildScene.cpp` даёт локальный сценарий тревоги через `World::hazard`.
- На Mac прошли все 148 CTest. В `tests/world_lod.py` совпадают восемь двоичных блоков GLB в двух режимах. `examples/scene/FootingCheck.cpp` проверил четыре тела на 28 поворотах, четыре перехода в обе стороны по лестнице скоростей для каждого тела и отдельно старые GLB с одним шагом. На поворотах средняя абсолютная ошибка высоты подошвы не выше 0,376 мм. На рыси у нативного травоядного остаётся 5,453 мм скольжения за отсчёт.
- На Metal `tests/wild_footing.py --alarm` сравнил два прохода по 180 кадров. Первый опыт с переходом в исходном темпе дал 99,19 мм/кадр на переходе к рыси. После синхронизации осталось 2,027 мм/кадр. Для шага прошли оба замера по суставам и подошвам. `tests/wild_track.py` проверил два пролёта 0 → 1 → 2 → 1 → 0 после отключения оставшегося от замеров режима крупного плана. [Видео и команды](living.md#бегство-стада-на-metal).
- При исчерпании запаса до точки опоры лапа смещается. На дальних уровнях остаётся запечённая анимация без коррекции.

## Опора лап, 16 декабря

Ветка `claude/wild-footing` от `4e0167b4` (PR 133). Коммит `162ed432ba3e0c9520737d67c9f32b03854a8f15`, ROADMAP 4, 7 и 9.

- `examples/scene/Footing.h`, `Crowd.h`, `WildScene.cpp` используют решатель AIVERSE для ближних четырёхногих травоядных и хищников в Walk и Idle. Состояние опор живёт у отрисовщика. [Описание, команды и видео](living.md#опора-лап-на-рельеф).
- На Mac прошли все 148 CTest в двух режимах. Отдельная цель `genesis_footing` (`examples/scene/FootingCheck.cpp`) проверила два GLB из world и два нативных тела. Испытаны ровная поверхность, подъём 25%, спуск 20%, поперечный уклон, остановка, пауза, перенос и отказ при неверных цепочках.
- Metal, medium, Земля. `tests/wild_footing.py` сравнил два прохода каждой роли с одинаковыми траекториями. В 284 и 278 парах отсчётов скольжение опорного сустава снизилось с 9,138 до 0,050 и с 1,901 до 0,008 мм за кадр. `tests/wild_track.py` повторно проверил два пролёта по 180 кадров, оба 0 → 1 → 2 → 1 → 0.
- На этом этапе проверены положения конечных суставов на шаге и в покое.

## Лунные площадки: рельеф, следы, аппараты, 19 декабря

- `tools/reproduce/lunar/SitePatch.h`: патч 14 м (641², 4,4 см) с песком MACRO, камнями, отпечатками ботинок и колеями, вдавленными в высоты; четыре кольца кратеров (240 м, 1,25 км, 8 км, 64 км) по точным высотам базы (`Sites::heightAt`). Глобус опускается на `sink` (24 м), края колец уходят под него. Кольца не отбрасывают тени и показываются на 3, 20 и 110 км.
- `Craft.h`, `CraftTextures.h`: 16 аппаратов построены подробно, текстуры PBR процедурные (не фотографии). Модуль Apollo LM берётся из NASA 3D Resources (`nasa_lm.py`).
- `--tour DIR --frames N --site ID --glide M`: орбита, спуск к площадке и пролёт над поверхностью к аппарату; каждый кадр ждёт фронт STRATA (убирает мигание).
- Проверено на Linux (llvmpipe): стоп-кадры 300 м, 3 км, 30 км, 40 м и полный ролик 300 кадров. На Mac не запускалось. Пады колец отличаются по тону от фотоглобуса, кратеры колец процедурные.

## Сцена и животные, 16 декабря

Ветка `claude/wild-lod-flight` от `218a81e7` (PR 132). Коммит `0466bbc13f5412b01fa16fe9a3434001ec446589`, ROADMAP 4, 7 и 9.

- `examples/world.py --wild` сохраняет описание шага для `examples/scene/Creatures.h`. В `WildScene.cpp`, `Lineage.h` и `Crowd.h` подстановка по роли применяется после формирования генетических линий. [Команды и видео](living.md#наблюдение-за-одним-животным).
- На Mac прошли все 148 CTest, в том числе `scene_0/1`, `scene_parity`, `world_animal_lods` и `ecology_0/1`. В `tests/Ecology.cpp` за 300 шагов на карте Земли 18 переходов центра стада к лучшему корму в каждом режиме. Это отдельный опыт с коротким годом.
- Сборка `genesis_wild` на пине движка, Metal, профиль medium. `tests/wild_track.py` подтвердил два прохода по 180 кадров. В каждом один ID, уровни 0 → 1 → 2 → 1 → 0, четыре переключения во время Walk. В первом проходе через лес ветки закрывали кадр, трава грузилась вокруг игрока. Для записи выбраны углы 32° и −48°, центр подгрузки следует за животным.
- Быстрое закрытие оставляло две ложные отметки об ошибке в кэше. После изменения `Creatures.h` две отменённые линии успешно построились при повторном запуске. `bash tests/wild_retry.sh` проверил отдельно отмену и настоящую ошибку.
- Ветка не меняет модель статей A и B.

## Предыдущие изменения 16 декабря

В базе `e5b4630d` уже есть PR 124 (разум), 126 (формы тела), 127 (климат статьи A), 130 (пигменты) и 131 (Android). Следующие результаты получены в ветке `claude/paper-b-refresh`.

- `65f8ec75cc41df500dec1cd96594b63f21038eef` добавляет переходы стад за кормом в `src/Living.h` и `examples/scene/Wild.h`, три разрешения сетки в `examples/world.py` и проверку чувствительности в `tools/reproduce/SensitivityB.cpp`.
- `aa1debd0d2271de9de631071934c328174689ceb` задаёт темп шага через `examples/fauna.py` и фиксирует данные, рисунки и текст `paper/B`. По команде `bash tools/reproduce/reproduce.sh --paper B --tests all` прошли 148 из 148 тестов. При первой сборке не хватало NumPy для Intel, затем ARM Python и Intel C++ разошлись в `morph_parity` и `morph_export`. Итоговый CTest запускался с Python и C++ одной архитектуры.
- Повторные расчёты восьми CSV совпали побайтно между режимами и запусками. `bash tools/reproduce/sensitivity_b.sh` дал 120 строк, включая 30 контролей из рисунка 4. Подробности и допущения в [карте данных](../paper/B/figures.md). Tectonic собрал восемь страниц без выхода таблиц и ссылок за поля. В рукописи остаются авторские TODO.
- В `a82f2924d9c474fc67d54935f8280f20e2273e69` учтены изменения Android. `examples/scene/WildScene.cpp` прошёл синтаксическую проверку на пине движка. Все 12 повторных проверок прошли, включая экологию, сеть, экспорт, биосферу и разум.
- В [тесте миграции](living-ecology.md#переходы-между-кормовыми-участками) смену сезона воспроизводит снимок. В [проверке моделей](world.md#уровни-детализации-животных) шесть GLB сохраняют скелет и ключи движения между уровнями. Следующая проверка в игре — пройти за стадом через границу биома и проверить переход детализации в движении. Включение новых офлайн-моделей в C++-сцену остаётся отдельной задачей.
- Эксперименты по THAI Ben2, краю при 3400 K и LTT 1445 A b показывают чувствительность статьи B. Для статьи A остаётся проверить физику этих трёх расхождений независимо от калибровки.

Остальное по статье A решает владелец: авторы и соавтор-климатолог, DOI Zenodo, формулировка про использование ИИ.

## Известные слабые места

Главное слабое место — внешний вид: тела и растения пока не дотягивают до уровня симуляции под ними.

**Тела и меши**

- Приёмка Morphospace Q1 не пройдена. Исторический результат `q1_references` 2 из 28 и ошибка `morphospace_0/1` на `arthropod` относятся к прежней сборке. Диагностика C++ проверяет только часть критериев Q1.
- C++-мешер игрового профиля на части планов оставляет сложенные грани или теряет тонкие части (пластины, кувшины, ловушки) и тратит 2–11 с на тело. Для игр есть быстрая гладкая кожа `MorphBlend.h` (0,05–1 с, PR 123); тонкие органы в ней остаются лофтовыми оболочками.
- Хищник в `world` — производная тела оленя, похож на оленёнка. GLB-печь `world.py` рисует оленя.

**Мир**

- Биомы зонально симметричны: нет карты материков и течений; набор доступных видов общий, но заселение зависит от биома.
- Плотности `genesis_populate` — эвристика (правило Дамута), не симуляция.
- Многие планеты каталога в их измеренном возрасте бесплодны или только с растениями — это ожидаемо.

**Модель экзопланет (для статьи A)**

- Промахи (21 дек.): THAI Ben2 270 K против 239–245 K (нужна решённая радиационная стратосфера с нагревом ближним ИК и ночной инверсией), альбедо Hab1 0,18 против 0,22–0,28, край 8 бар CO₂ у звезды 3400 K на 13 % ближе, чем у Kopparapu (замерзание близнеца теперь сходится: свет BT-Settl, ближний ИК CO₂ из ExoRT), LTT 1445 A b в LOO береговой линии (0,95 бар; самая высокая скорость убегания при самой малой дозе, Ih et al. 2026).
- Облака Венеры хрупкие: на других планетах не выводятся, только для наблюдаемой Венеры.
- Нет: потери воды M-карликов до главной последовательности, вспышек, водородного парника, приливного нагрева, жизни на других растворителях.
- Ленты биосферы статьи B — отдельный ключ `biosphere`; `stage` по-прежнему берёт земные даты, чтобы числа статьи A не сдвинулись. `stage` значит «условия допускают до…»; шансы жизни — ключ `odds` ([validation.md](validation.md#odds-of-life)).

**Не проверено вживую**

- Studio-плагин: окна «Планета» и «Экзопланета» проверены только headless, ход агента Studio не проверен.
- Импорт GLB в Unreal. В Unity 6 проверены пять файлов в пакетном режиме.
- Новые переходы стад на телефоне не измеряли. Предыдущие замеры сцены есть в [отчёте Android](bench/android/README.md).

**Окружение**

- Из облака нельзя удалять ветки, пушить теги и делать релизы (прокси 403) — только с Mac. Хост текстур `dl.polyhaven.org` закрыт, GLB деревьев в облаке не пекутся.
- `STATUS.md` разросся до 37 КБ, хотя `AGENTS.md` просит держать его коротким.

## Как собрать, проверить и воспроизвести

Сборка идёт только вместе с движком AIVERSE на пине; на Linux в облаке около 5 минут на 4 ядрах, полный CTest ещё около 2 минут.

```sh
git clone https://github.com/chromealex/AIVERSE "$AIVERSE_ROOT"
git -C "$AIVERSE_ROOT" checkout cec3f65ba501b99f70aa7642b6494677e40be8cb
cmake -S . -B "$BUILD_ROOT/genesis" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT/genesis" -j
ctest --test-dir "$BUILD_ROOT/genesis"
```

- **Числовые режимы.** Суффикс `_0` означает детерминированный режим, `_1` — float. Тесты `*_parity` сверяют режимы. Итоговый CI проверяет оба режима одним запуском CTest после слияния.
- **CI на GitHub.** `ci.yml` запускается автоматически только на push в `main`. Для проверки Linux GCC, macOS AppleClang, Windows MSVC и сверки SHA-256 между ОС вручную запустите `Platforms`. Из облака CI читается через `commits/<sha>/check-runs` (API `actions/*` закрыт прокси).
- **Живые сцены.** `examples/scene/run.sh` (демо-сцена), `genesis_wild` (открытый мир; `GENESIS_SCENE_PLANET`, `GENESIS_SCENE_EXOPLANET`, `GENESIS_QUALITY`, `GENESIS_WILD_NET`). Первая сборка сцены около 8 минут; кадры в облаке снимаются через xvfb.
- **Статьи A и B.** `tools/reproduce/reproduce.sh`: движок на пине, сборка, CTest, данные рисунков из `genesis_paper0/1` (сверяются побайтно), рисунки в `paper/A/figures` и `paper/B/figures` (ключ `--paper A|B|all`); то же в контейнере `tools/reproduce/Dockerfile`. PDF собирается через apt texlive (`texlive-latex-extra texlive-publishers texlive-science`), для статьи B также проверена сборка Tectonic на Mac.
- **Studio headless.** Цель `studio_host` и `tests/studio_panel.mjs`, `tests/studio_exoplanet.mjs`; нужен `npm i react@18 react-dom@18`.
- **Новый файл в `src/`** добавляйте в список `files` в `CMakeLists.txt`, иначе копия пакета устареет. Новый код живого мира зовёт `dmath::` из `src/DetMath.h`, а не `std::`: иначе мультиплеер между ОС рассинхронизируется.

## Правила работы

После всех правок PR GENESIS вливаются сразу в `main`. Изменения в движке AIVERSE требуют явного согласия владельца.

1. **Ветка и PR.** Работа идёт в своей ветке `claude/...`, PR открывается в `main`. Каждая задача ссылается на пункт `ROADMAP.md`; `STATUS.md` обновляется в том же PR.
2. **Слияние.** Соберите все правки в один PR и влейте сквошем в `main`. Проверьте результат единственного автоматического CI на итоговом коммите. Синхронизируйте интеграционную ветку командой `git push origin origin/main:refs/heads/codex/genesis-sdk-integration` (из облака работает).
3. **Меняя ответ метода,** поднимите схему в методе, в `src/Api.h`, в `docs/api.md` и в `CHANGELOG.md` (раздел Unreleased; секция 0.1.0 заморожена).
4. **Релизов и тегов пока нет** по решению владельца (14 декабря).
5. **Движок AIVERSE.** Правки движка — в его репозитории по его правилам, отдельными PR; визуальный реализм (текстуры, свет, листва) делается в Terra/TerraWeave движка, а не в GENESIS.
6. **Ветки.** Удаляйте только ветки, чья работа уже в `main` (вершина — предок `main` или head влитого PR в `main`). 88 веток `codex/genesis-*` не влиты и хранят научный трек и Morphospace, а `codex/genesis-morphospace10-coordination` — единственное место коммитов Core 2.0/2.1. Удаление идёт только с Mac.
7. **Научный трек** Virtual Earth и химия заморожены и вынесены из SDK: методов `earth*` и химии в репо не добавлять. Репозиторий исследований на GitHub ещё не создан.

## ROADMAP 3, 5 · основания травы

Код 6b49e2a8521e0dc66ca04df161dba6c1bf5d5c21. См. [замеры](plant-memory.md#grass-root-clearance),
src/MorphPlan.h, morphospace/plants.py, tests/MorphSheet.cpp и
tests/morph_grass_geometry.py. Вариант с равными угловыми секторами
дал 104 пересечения листьев на 43, поэтому оставили исходные направления.
Release macOS x86_64, morph_sheet, morph_parity, morph_q1_matrix_checks,
plugin_0/1 прошли 5/5. morph_plant_exports.py --grass-only прошёл на 42 и 43.
На 42 осталось 204 пересечения треугольников листьев, на 43 ноль.
Полная morph_q1_smooth отклоняет 42 по пересечению и 43 по detached part.
Далее соединить корни общей сеткой и развести листья p11/p30 и p15/p34.

## ROADMAP 3, 5 · два ряда листьев травы

Код c0618c0a7f7d791eb7c2bfeafdf62b093cdaad66 от f2b4ef1e, src/MorphPlan.h, morphospace/plants.py,
tests/morph_grass_geometry.py и [замеры](plant-memory.md#two-ranked-grass-blades).
На macOS x86_64 Release пересечения треугольников на 42 сократились с 204 до
нуля, на 43 остался ноль. morph_plant_exports.py --grass-only прошёл на
обоих GLB. CTest morph_sheet, morph_parity, morph_q1_matrix_checks и
plugin_0/1 прошли 5/5. Совпадение JSON планов C++ и Python на 0–63
проверено отдельно на x86_64 и arm64 (64/64 на каждой). При сравнении
между архитектурами различаются младшие разряды координат стеблей.
Строгий morph_q1_smooth на 42 и 43 останавливается на detached part.
Далее соединить девять оснований в единую сетку.
