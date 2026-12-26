#pragma once
// GENESIS, a people that settles: where they live, how many they are, what they learn and when, from the first camp to ships between planets.
//
// Nothing here is scenery. A band looks for water, food and level dry ground; a town grows as far as its land feeds it, sends its young away to the next
// good place when it is full, loses people in bad years and is left when too few remain. Knowledge grows with the number of heads that share it.
//
// Nobody repeats the history of the Earth. The planet and the body decide by what way a people goes (Ways): those with fire pour their houses from molten
// ground, those without grow them, where weight is small they hang on threads, in the cold they are blown from ice, in the heat cut into the rock, by the
// sea left to settle out of the water like a reef. A step (Era) is what a people has mastered on its way, not an age of ours, and every way leads to cities
// and beyond; only where nothing feeds them or no ship can leave the ground does it end, and `stalled` says why.
//
// The history is worked out once, years from `from` to `to`; year 0 is today, the past is negative. The plan of a town is played back from its founding to
// the asked year: every house is built because somebody needs it, on the next free lot along a path, and falls when it is old. So the same number of a
// planet gives the same houses at the same places for everybody, and no year has to be stored.
//
//   const auto h=nation::history(land,folk);             // seconds at most, once for a planet; land asks the ground, folk is Kindred.h
//   const auto n=nation::at(h,year);                     // era, population, list of towns without their plans
//   nation::Town t; nation::plan(h,land,i,year,t);       // plots, roads, walls, districts of one of them
//
// Plausible for a game, not a model of history. No engine, no renderer, no files. Metres of a town: x to the east, z to the north, from Town::dir.
#include "Craftwork.h"
#include "DetMath.h"
#include "Footprint.h"
#include "Kindred.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace aiverse::genesis::nation {

struct V { double x=0, y=0, z=0; };
inline V operator+(V a, V b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline V operator-(V a, V b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline V operator*(V a, double k) { return {a.x*k,a.y*k,a.z*k}; }
inline double dot(V a, V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline V cross(V a, V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline double length(V a) { return std::sqrt(dot(a,a)); }
inline V unit(V a) { return a*(1/length(a)); }
/// The way east at a place, as planet::Sites has it; north is cross(up, east).
inline V east(V up) { return unit(cross(std::fabs(up.y)<.9999 ? V{0,1,0} : V{1,0,0},up)); }
inline V over(V up, double radius, double x, double z) { const V e=east(up); return unit(up*radius+e*x+cross(up,e)*z); }

inline constexpr double kNever=1e9;         // a year that does not come

inline constexpr std::array<const char*,kEras> kEraNames{"wander","rooted","shaped","driven","woven","leap","aloft","landed","ships","whole"};
enum class Stall : std::uint8_t { None, Time, Barren, Heavy, NoMoon, Gone, Hot, Narrow, Starved, Bare, Few };     // Time: they are still on the way; Heavy: no ship leaves this planet; Gone: they died out; Hot: one city over all the land would be too warm to live in; Narrow: too little dry land for it; Starved: what grows does not pay for more; Bare: neither metal nor fire to build a ship with; Few: the place feeds too few for the many trades a ship takes
inline constexpr std::array<const char*,11> kStallNames{"none","time","barren","heavy","noMoon","gone","hot","narrow","starved","bare","few"};

inline constexpr std::array<const char*,7> kCraftNames{"cast","grown","spun","frozen","carved","reef","built"}, kShapeNames{"star","spiral","web","cells","pit","terraces","streets"};
inline constexpr std::array<const char*,6> kForceNames{"sun","heat","sap","wind","tide","fuel"}, kTalkNames{"flash","roots","thrum","knock","call","wires"};
inline constexpr std::array<const char*,8> kCarryNames{"hoops","striders","threadway","gliders","burrows","skids","floats","wheels"};
inline constexpr std::array<const char*,5> kGlowNames{"ember","living","mirror","lens","lamps"};
/// Does a load need a way made for it on the ground? If not, Link::path is the straight line and nothing is to be drawn under it.
inline bool onGround(Carry c) { return c!=Carry::Gliders && c!=Carry::Burrows && c!=Carry::Floats; }

// GIVEN(eras): the words of every step of every way, and how they live at it (kLife); to be told from what has happened to them.
/// The steps of every way in words.
inline constexpr Said kSteps[7][kEras]{
    {{"Кочевье с углями","Wanderers with embers"},{"Сады на тёплых склонах","Gardens on warm slopes"},{"Дома, отлитые из грунта","Houses poured from the ground"},{"Чужая сила вместо своей","A force not their own"},{"Разговор светом","Speech by light"},{"Литой корабль уходит в небо","A cast ship leaves the ground"},{"Раковина на орбите","A shell in orbit"},{"Высадка на спутник","Landing on a moon"},{"Корабли между мирами","Ships between worlds"},{"Планета, отлитая в один город","One city poured over a world"}},
    {{"Стая без огня","A band without fire"},{"Прирученная роща","A tamed grove"},{"Выращенные дома","Houses that are grown"},{"Живые машины","Living machines"},{"Города говорят корнями","Towns that speak by roots"},{"Выращенный корабль уходит в небо","A grown ship leaves the ground"},{"Живой сад на орбите","A living garden in orbit"},{"Семена на спутнике","Seeds on a moon"},{"Живые корабли между мирами","Living ships between worlds"},{"Планета, выросшая в один город","One city grown over a world"}},
    {{"Скитальцы на верёвках","Wanderers on ropes"},{"Гнёзда над садами","Nests over gardens"},{"Дома на нитях","Houses on threads"},{"Нити тянут грузы","Threads that pull loads"},{"Дрожь нитей от города к городу","Threads that carry word"},{"Корабль уходит с высокой нити","A ship leaves from a high thread"},{"Паутина на орбите","A web in orbit"},{"Нити на спутнике","Threads on a moon"},{"Парусные корабли между мирами","Sailing ships between worlds"},{"Планета в одной паутине","A world in one web"}},
    {{"Кочевье по льду","Wanderers on the ice"},{"Сады у тёплых трещин","Gardens by warm cracks"},{"Дома, выдутые изо льда","Houses blown from ice"},{"Жар из-подо льда","Heat from under the ice"},{"Свет бежит по льду","Light that runs in ice"},{"Паровой корабль уходит в небо","A ship of steam leaves the ground"},{"Ледяная линза на орбите","A lens of ice in orbit"},{"Лёд на спутнике","Ice on a moon"},{"Корабли во льду между мирами","Ships in ice between worlds"},{"Планета под сводами изо льда","A world under vaults of ice"}},
    {{"Кочевье от тени к тени","From shade to shade"},{"Сады на дне колодцев","Gardens down in wells"},{"Города в скале","Towns inside the rock"},{"Дыхание недр","The breath of the depths"},{"Стук сквозь камень","Word knocked through rock"},{"Корабль уходит из шахты","A ship leaves its shaft"},{"Полый камень на орбите","A hollow stone in orbit"},{"Норы на спутнике","Burrows on a moon"},{"Каменные корабли между мирами","Ships of stone between worlds"},{"Планета из залов и шахт","A world of halls and shafts"}},
    {{"Кочевье вдоль прибоя","Wanderers along the surf"},{"Сады на отмелях","Gardens in the shallows"},{"Дома, осевшие из воды","Houses settled out of water"},{"Сила прилива","The strength of the tide"},{"Голоса в глубине","Voices in the deep"},{"Корабль всплывает в небо","A ship rises from the sea"},{"Капля моря на орбите","A drop of sea in orbit"},{"Риф на спутнике","A reef on a moon"},{"Корабли с морем внутри","Ships with a sea inside"},{"Планета-риф","A world that is one reef"}},
    {{"Стоянки у костра","Camps round a fire"},{"Деревни среди полей","Villages among fields"},{"Каменные города","Towns of stone"},{"Машины и фабрики","Machines and factories"},{"Города стекла и проводов","Cities of glass and wires"},{"Первая ракета","The first rocket"},{"Станция на орбите","A station in orbit"},{"Высадка на спутник","Landing on a moon"},{"Корабли между мирами","Ships between worlds"},{"Одна столица на всю планету","One capital over a world"}}};
/// How they live then, a sentence or two for a page.
inline constexpr Said kLife[7][kEras]{
    {{"Небольшие роды ходят за пищей и носят с собой угли. Каждый сам себе и сила, и ремесло.","Small bands follow their food and carry embers with them. All force is their own."},
     {"Осели у воды. Вокруг жилищ круглые сады, первые запасы и общий дом, между поселениями протоптаны тропы.","They have settled by water. Round gardens lie about the homes; there are first stores, a common house and trodden paths."},
     {"Научились плавить грунт и отливать из него раковины домов. Появились мастерские, торг, дороги и защитные валы.","They melt the ground and pour the shells of their houses. There are workshops, markets, roads and ramparts."},
     {"Жар и свет делают тяжёлую работу. Город выходит за вал, рядом с жилищами встают большие плавильни.","Heat and light do the heavy work. The town leaves its rampart; great melting halls rise."},
     {"Вспышки мачт несут слово через всю планету. Города растут вверх, всё меньше жителей кормят остальных.","Flashing masts carry word round the planet. Towns grow upwards and few feed the many."},
     {"Железный поток бежит по петле и сам держит себя за краем воздуха. По нему разгоняются литые корабли. Каждый пятый занят наукой или учёбой.","A stream of iron runs in a loop and holds itself up over the air. Cast ships gather speed along it. One in five studies."},
     {"На орбите живут постоянно, в литой раковине. Спутники видят всю планету.","Some live in orbit for good, in a cast shell. Satellites see the whole planet."},
     {"На спутнике отливают первые дома из его же грунта, и туда ходят грузы. В городах строят площадки для кораблей.","The first houses on the moon are poured of its own ground and cargo goes there. Towns build pads of their own."},
     {"Корабли ходят к другим планетам. Над городами стоят башни для них, главным занятием становится обмен.","Ships go to other planets. Towers for them stand over the towns and trade is the main work."},
     {"Города срослись, под отливками почти вся суша. Пищу растят в ярусах под искусственным светом, лишнее тепло уравновешивает заслон от звезды.","The towns have grown together and castings cover nearly all dry land. Food grows on tiers under lamps; a shade before the star makes up for the heat."}},
    {{"Стая живёт без огня, под листвой, и знает каждое растение вокруг.","A band lives without fire under the leaves and knows every plant around."},
     {"Приручили рощу: она кормит и укрывает. Поселение закручивается вокруг старого дерева.","They have tamed a grove that feeds and shelters them. The village winds round an old tree."},
     {"Дома не строят, а выращивают: семя за несколько лет становится стенами. Живые дома сами светятся ночью.","Houses are not built but grown: a seed becomes walls in some years. They shine by themselves at night."},
     {"Выведены живые машины: одни носят грузы, другие качают воду и сок. Город становится одним большим садом.","Living machines carry loads and pump water and sap. The town becomes one great garden."},
     {"Корни соединяют города, и слово идёт по ним через всю планету. Дома вырастают в высокие стволы.","Roots join the towns and carry word round the planet. Houses grow into tall stems."},
     {"Корабль выращивают целиком. Живой пузырь поднимает его над облаками, а дальше его толкает свет, который собирает целая роща.","A ship is grown whole. A living bubble lifts it over the clouds, and from there it is driven by light that a whole grove gathers."},
     {"На орбите цветёт живой сад, в нём живут и работают. Он сам делает воздух.","A living garden blooms in orbit where they live and work. It makes its own air."},
     {"На спутнике взошли первые семена: коконы с воздухом внутри. К ним ходят грузы.","The first seeds have come up on the moon: cocoons with air inside. Cargo goes to them."},
     {"Живые корабли уходят к другим планетам и в дороге растут. Между мирами меняются семенами.","Living ships go to other planets and grow on the way. Worlds trade in seeds."},
     {"Рощи-города сомкнулись, живая ткань укрыла почти всю сушу. Прежний дикий лес остался островками, а лишнее тепло уравновешивает заслон от звезды.","The groves have closed and living tissue covers nearly all dry land. The old wild wood is left in islands; a shade before the star makes up for the heat."}},
    {{"Живут на скалах и деревьях, ходят по верёвкам: при слабой тяжести высота не страшна.","They live on cliffs and trees and walk on ropes: where weight is small, height is no danger."},
     {"Гнёзда висят над садами. Под ними первые запасы, между гнёздами натянуты тропы.","Nests hang over gardens, with first stores below and ropeways between them."},
     {"Из прочной нити ткут целые дома и подвешивают их рядами. Город ложится паутиной.","Whole houses are woven of strong thread and hung in rows. The town lies like a web."},
     {"Ветер тянет нити, а нити тянут грузы. Дома поднимаются выше, у города появляются прядильни.","Wind pulls the threads and the threads pull loads. Houses hang higher and spinning halls appear."},
     {"Дрожь нити доносит слово от города к городу. Жилые гроздья висят в десятки ярусов.","A trembling thread carries word from town to town. Clusters of homes hang tens of tiers high."},
     {"Первые корабли поднимают на высокую мачту и отпускают оттуда на огне. Они везут наверх начало нити.","The first ships are raised on a high mast and leave it on fire. They carry up the beginning of a thread."},
     {"Нить протянута от земли до орбиты, и огонь больше не нужен: наверх поднимаются по ней. Там сплетена паутина, в которой живут постоянно.","A thread reaches from the ground to orbit and fire is needed no more: they climb it. A web is woven up there and some live in it for good."},
     {"На спутнике между скалами натянуты первые нити с жилищами. Туда ходят грузы.","The first threads with homes are stretched between rocks on the moon. Cargo goes there."},
     {"Корабли с огромными тонкими парусами ходят к другим планетам. Обмен становится главным занятием.","Ships with vast thin sails go to other planets. Trade is the main work."},
     {"Паутины городов сплелись в одну, она висит почти над всей сушей. Под ней полумрак, пищу растят в верхних ярусах, лишнее тепло уравновешивает заслон от звезды.","The webs have joined into one over nearly all dry land. It is dim below; food grows on the upper tiers; a shade before the star makes up for the heat."}},
    {{"Кочуют по льду от одной тёплой трещины к другой.","They wander over the ice from one warm crack to the next."},
     {"Осели у трещин, где лёд дышит теплом. Там же растут первые сады.","They have settled by cracks where the ice breathes warmth, and the first gardens grow there."},
     {"Дома выдувают изо льда, как пузыри. Они стоят тесными сотами и берегут тепло.","Houses are blown from ice like bubbles. They stand close, like cells, and keep warm."},
     {"Жар из-подо льда поднят наверх и работает за всех.","Heat from under the ice is brought up and works for all."},
     {"Свет бежит по жилам во льду и несёт слово через всю планету. Город светится изнутри.","Light runs along veins in the ice and carries word round the planet. The town glows from within."},
     {"Лёгкий пузырь поднимает корабль над облаками, а дальше луч из ледяных линз греет в нём лёд, и пар толкает его ввысь.","A light bubble lifts the ship over the clouds; from there a beam from lenses of ice heats the ice in it, and steam drives it up."},
     {"На орбите висит ледяная линза, в ней живут и собирают свет.","A lens of ice hangs in orbit; they live in it and gather light."},
     {"На спутнике выдуты первые купола, и туда ходят грузы.","The first domes are blown on the moon and cargo goes there."},
     {"Корабли в ледяной броне ходят к другим планетам. Лёд защищает их от излучения.","Ships armoured in ice go to other planets. The ice keeps radiation out."},
     {"Своды сомкнулись почти над всей сушей, под ними город во много ярусов. Больше всего сил уходит на то, чтобы не растопить собственные стены.","Vaults close over nearly all dry land with a city of many tiers beneath. Most effort goes into not melting their own walls."}},
    {{"Днём прячутся в пещерах, а идут в сумерках, от тени к тени.","They hide in caves by day and walk at dusk, from shade to shade."},
     {"Осели у глубоких колодцев. Сады растут на дне, где есть тень и вода.","They have settled at deep wells. Gardens grow at the bottom, where there is shade and water."},
     {"Дома вырезают в скале кольцами вокруг ямы. Наверху видны только входы.","Houses are cut into the rock in rings round a pit. Only the doors are seen from above."},
     {"Горячее дыхание недр крутит колёса и гонит воздух по залам.","The hot breath of the depths turns wheels and drives air through the halls."},
     {"Стук сквозь камень несёт слово через всю планету. Город уходит вниз на десятки ярусов.","Knocks through rock carry word round the planet. The town goes down tens of tiers."},
     {"Железный поток выходит из глубокой шахты, поднимается за край воздуха и возвращается под землю. По нему разгоняются корабли.","A stream of iron leaves a deep shaft, rises over the air and goes back under the ground. Ships gather speed along it."},
     {"Полый камень поднят на орбиту, в нём живут постоянно.","A hollow stone has been raised to orbit and some live in it for good."},
     {"На спутнике вырезаны первые норы, камень там защищает от излучения.","The first burrows are cut on the moon, where rock keeps radiation out."},
     {"Полые каменные корабли ходят к другим планетам.","Hollow ships of stone go to other planets."},
     {"Залы городов соединились почти под всей сушей. Сверху видны шахты и огни, а главная забота в том, как вывести наружу тепло.","The halls have joined under nearly all dry land. From above one sees shafts and lights; the great care is to let the heat out."}},
    {{"Идут вдоль прибоя и живут тем, что он приносит.","They follow the surf and live on what it brings."},
     {"Осели у отмелей и сажают сады прямо в воде. От берега отходит первый причал.","They have settled by the shallows and plant gardens in the water. The first pier leaves the shore."},
     {"Дома растят из того, что оседает из воды, как растёт риф. Они стоят рядами вдоль берега.","Houses are raised from what settles out of water, as a reef grows. They stand in rows along the shore."},
     {"Вода и ветер делают тяжёлую работу.","Water and wind do the heavy work."},
     {"Голоса в глубине слышны через весь океан. Город поднимается из воды террасами.","Voices in the deep are heard across the ocean. The town rises from the water in terraces."},
     {"Корабль всплывает из глубины в живом пузыре, поднимается над облаками, и дальше его толкает собранный свет.","A ship comes up from the deep in a living bubble, rises over the clouds, and gathered light drives it on."},
     {"На орбите держится капля моря, в ней живут постоянно.","A drop of sea is held in orbit and some live in it for good."},
     {"На спутнике заложен первый риф из его пыли и привезённой воды.","The first reef is laid on the moon from its dust and water brought along."},
     {"Корабли несут море внутри: вода защищает от излучения.","Ships carry a sea inside: the water keeps radiation out."},
     {"Риф покрыл почти всю сушу и отмели. Открытое море берегут: оно уносит тепло города.","The reef covers nearly all dry land and the shallows. The open sea is spared: it carries off the heat of the city."}},
    {{"Небольшие роды кочуют за стадами и урожаем и ставят шатры вокруг костра.","Small bands follow herds and harvests and pitch their tents round a fire."},
     {"Распахали первые поля и осели. Дома из дерева и глины стоят вдоль улицы, рядом амбары, загоны и колодец.","They have ploughed the first fields and settled. Houses of wood and clay stand along a street, with barns, pens and a well."},
     {"Научились тесать камень и плавить металл. За крепостной стеной теснятся дома, рынок и кузницы, между городами проложены мощёные дороги.","They cut stone and smelt metal. Houses, a market and smithies crowd behind the town wall, and paved roads join the towns."},
     {"Уголь из древних лесов греет котлы, пар крутит машины. Вокруг старого города растут кирпичные кварталы, фабрики и порты.","Coal from ancient forests heats boilers and steam turns machines. Blocks of brick, factories and ports grow round the old town."},
     {"Электричество освещает улицы, голос идёт по проводам и по радио. Дома из бетона и стекла поднимаются над старыми крышами.","Electricity lights the streets and voices go by wire and by radio. Houses of concrete and glass rise over the old roofs."},
     {"Обычная ракета на жидком топливе выводит первые спутники. Каждый запуск дорог, поэтому наверх берут только самое нужное.","A plain rocket on liquid fuel carries the first satellites. Every launch is dear, so only what is needed most goes up."},
     {"На орбите собрана станция, экипажи сменяют друг друга. Спутники держат связь и следят за погодой.","A station has been put together in orbit and crews take turns there. Satellites carry word and watch the weather."},
     {"Первые экипажи вернулись со спутника, теперь там строят базу. Ракеты стали возвращаться и летать снова.","The first crews have come back from the moon and a base is being built there. Rockets now return and fly again."},
     {"Большие корабли собирают на орбите, и они уходят к другим планетам. Огонь с земли нужен всё реже.","Great ships are put together in orbit and leave for other planets. Fire from the ground is needed ever less."},
     {"Столицы срослись в одну, она занимает почти всю сушу. Улицы идут ярусами, пищу растят внутри, а лишнее тепло уравновешивает заслон от звезды.","The capitals have grown into one over nearly all dry land. Streets run in tiers, food grows inside, and a shade before the star makes up for the heat."}}};
// GIVEN(crafts): ready stuffs of houses; to come out of the ground and the living.
enum class Material : std::uint8_t { Hide, Wood, Clay, Stone, Ice, Metal, Melt, Living, Thread, Shell, Brick };      // from Melt on: what the crafts Cast, Grown, Spun, Reef and Built make; Metal is used no more

// GIVEN(works): ready kinds of buildings; to come out of what has to be done in a town.
/// What a piece of land is for, whatever it looks like: a Field feeds, a Smithy makes the stuff of the craft, a Factory makes much of it, Power is where the force
/// comes from, a Mast is where word goes out, a Mill makes food last, the Hearth is the heart of a town, with or without fire. From Lander on: only on a moon (body>0).
enum class Kind : std::uint8_t { Hearth, Home, Store, Field, Pen, Well, Workshop, Smithy, Hall, Market, Mill, Factory, Power, Mast, Pad, Yard, Dock, Shrine, Tower,
    Lander, LandingPad, Habitat, Dome, Airlock, CaveShelter, SolarField, Reactor, IceMine, OreMine, Refinery, RoverPark, Greenhouse };
inline constexpr int kKinds=32;
inline constexpr std::array<const char*,kKinds> kKindNames{"hearth","home","store","field","pen","well","workshop","smithy","hall","market","mill","factory","power","mast","pad","yard","dock","shrine","tower",
    "lander","landingPad","habitat","dome","airlock","caveShelter","solarField","reactor","iceMine","oreMine","refinery","roverPark","greenhouse"};

struct Point { double x=0, z=0; };
struct Stock { double wood=0, stone=0, clay=0, ore=0, fuel=0, ice=0; };           // 0..1, what lies within reach

struct Plot {
    std::uint32_t id=0, seed=0;             // id: never given twice in the history of a nation; the highest bit is left for the houses of a District
    Kind kind=Kind::Home; Material material=Material::Wood;
    double x=0, z=0, heading=0;             // the middle; radians from north towards east, the way its front looks
    double width=5, depth=5; int storeys=1; // width along the front
    int below=0; bool round=false;          // storeys under the ground; round: width and depth are the same, no corners
    double built=0, gone=kNever, progress=1;// years: the first stake, left or pulled down; progress 0..1 of the building
    Point door; int node=0;                 // where one goes in, and the node of the roads next to it
    int beds=0, jobs=0, sleepers=0, workers=0; double wealth=0;
};
/// The same for those who live on the floor of the sea; what is empty is told as of the peoples of the reef.
inline constexpr Said kDeepSteps[kEras]{{"Кочевье по дну","Wanderers on the sea floor"},{"Подводные сады","Gardens under water"},{"",""},{"Сила течений","The strength of the currents"},{"",""},{"",""},{"",""},{"",""},{"",""},{"",""}};
inline constexpr Said kDeepLife[kEras]{{"Ходят по дну вслед за пищей и живут тем, что опускается сверху.","They follow their food over the sea floor and live on what sinks from above."},
    {"Осели там, куда ещё доходит свет, и сажают сады прямо на дне.","They have settled where light still comes and plant their gardens on the floor."},
    {"Дома растят из того, что оседает из воды, как растёт риф. Огня под водой нет, поэтому металл не плавят.","Houses are raised from what settles out of water, as a reef grows. There is no fire under water, so no metal is smelted."},
    {"Течения и живые помощники делают тяжёлую работу.","Currents and living helpers do the heavy work."},
    {"Голоса слышны через весь океан. Город растёт от дна к свету.","Voices are heard across the whole ocean. The town grows from the floor towards the light."},{"",""},{"",""},{"",""},{"",""},
    {"Риф покрыл почти всё дно, куда доходит свет. Открытую глубину берегут: она уносит тепло города.","The reef covers nearly all the floor that light comes to. The open deep is spared: it carries off the heat of the city."}};
/// The same on the dark floor under ice, on the lower side of the ice and in the clouds of a giant.
inline constexpr Said kSpringsSteps[kEras]{{"Кочевье в темноте","Wanderers in the dark"},
    {"Сады у горячих ключей","Gardens by hot springs"},
    {"",""},
    {"Жар ключей крутит колёса","The heat of the springs turns wheels"},
    {"",""},
    {"Путь сквозь лёд","The way through the ice"},
    {"",""},
    {"",""},
    {"",""},
    {"",""}};
inline constexpr Said kSpringsLife[kEras]{{"Ходят по тёмному дну от одного горячего ключа к другому. Света здесь не бывает никогда.","They walk the dark floor from one hot spring to the next. There is never any light here."},
    {"Осели у горячих ключей. В садах растёт то, что живёт без света.","They have settled by hot springs. What lives without light grows in their gardens."},
    {"",""},
    {"Горячая вода ключей крутит колёса и греет дома. Грузы тянут на плаву от посёлка к посёлку.","Hot water from the springs turns wheels and warms the houses. Loads are towed afloat from village to village."},
    {"Голоса слышны через весь океан. Посёлки стоят у ключей и говорят друг с другом.","Voices are heard across the whole ocean. Villages stand by the springs and talk to each other."},
    {"Проход проплавлен сквозь лёд, и они впервые увидели звёзды. Корабль уходит прямо с поверхности льда.","A way has been melted through the ice and they have seen the stars for the first time. The ship leaves from the surface of the ice."},
    {"",""},
    {"",""},
    {"",""},
    {"Риф покрыл почти всё дно. Лишнее тепло уносит вода, и лёд над городом становится тоньше.","The reef covers nearly all the floor. Water carries spare heat off, and the ice above the city grows thinner."}};
inline constexpr Said kRoofSteps[kEras]{{"Кочевье под сводом льда","Wanderers under the vault of ice"},
    {"Сады на нижней стороне льда","Gardens on the lower side of the ice"},
    {"Дома, вмороженные в лёд","Houses frozen into the ice"},
    {"Сила течений","The strength of the currents"},
    {"Голоса в глубине","Voices in the deep"},
    {"Путь сквозь лёд","The way through the ice"},
    {"",""},
    {"",""},
    {"",""},
    {"",""}};
inline constexpr Said kRoofLife[kEras]{{"Держатся у нижней стороны льда и собирают то, что на нём растёт. Пищи здесь очень мало.","They keep to the lower side of the ice and gather what grows on it. There is very little food here."},
    {"Осели у трещин и сажают сады прямо на льду, корнями вверх.","They have settled by the cracks and plant gardens on the ice itself, roots upwards."},
    {"Дома вмораживают в лёд, и они растут вниз, в воду. До дна не спуститься: там вода раздавит любого.","Houses are frozen into the ice and grow down into the water. Nobody can go down to the floor: the water there would crush them."},
    {"Течения крутят колёса, грузы тянут на плаву от города к городу.","Currents turn wheels, and loads are towed afloat from town to town."},
    {"Голоса слышны через весь океан. Город уходит вниз ярусами.","Voices are heard across the whole ocean. The town goes down in tiers."},
    {"Проход проплавлен сквозь лёд, и они впервые увидели звёзды. Корабль уходит прямо с поверхности льда.","A way has been melted through the ice and they have seen the stars for the first time. The ship leaves from the surface of the ice."},
    {"",""},
    {"",""},
    {"",""},
    {"Город занял почти весь ледяной свод. Больше всего сил уходит на то, чтобы он не растаял.","The city fills nearly all the vault of ice. Most effort goes into keeping it from melting."}};
inline constexpr Said kCloudsSteps[kEras]{{"Стая среди облаков","A band among the clouds"},
    {"Висячие сады","Hanging gardens"},
    {"Дома под мешками","Houses under bags"},
    {"Сила двух ветров","The strength of two winds"},
    {"Голоса сквозь облака","Voices through the clouds"},
    {"",""},
    {"",""},
    {"",""},
    {"",""},
    {"",""}};
inline constexpr Said kCloudsLife[kEras]{{"Дрейфуют вместе с ветром и кормятся живой взвесью облаков. Земли под ними нет, внизу только жар.","They drift with the wind and feed on the living dust of the clouds. There is no ground below them, only heat."},
    {"Связали мешки вместе и растят на них сады. Весь посёлок плывёт по ветру.","They have tied their bags together and grow gardens on them. The whole village drifts with the wind."},
    {"Дома растят из кожи и нитей и подвешивают под общими мешками. Ни земли, ни камня, ни металла у них нет.","Houses are grown of skin and threads and hung under shared bags. They have neither ground nor stone nor metal."},
    {"На каждой высоте дует свой ветер. Парус опускают в нижний, и он крутит колёса и ведёт весь посёлок.","Every height has a wind of its own. A sail let down into the lower one turns wheels and steers the whole village."},
    {"Низкий голос слышен за сотни километров. Посёлки окликают друг друга и по ветру сходятся для обмена.","A deep voice is heard for hundreds of kilometres. Villages call to one another and meet on the wind to trade."},
    {"",""},
    {"",""},
    {"",""},
    {"",""},
    {"",""}};
/// What is told of a step: the words of the place they live in, or where it has none those of their craft; the peoples of a dark floor share the words of the floor where no light is spoken of.
inline const Said& stepSaid(Craft c, std::size_t e, Abode a) { const Said* own=a==Abode::Floor ? kDeepSteps : a==Abode::Springs ? kSpringsSteps : a==Abode::Roof ? kRoofSteps : a==Abode::Clouds ? kCloudsSteps : nullptr; return own && *own[e].ru ? own[e] : kSteps[std::size_t(c)][e]; }
inline const Said& lifeSaid(Craft c, std::size_t e, Abode a) { const Said* own=a==Abode::Floor || (a==Abode::Springs && e==std::size_t(Era::Shaped)) ? kDeepLife : a==Abode::Springs ? kSpringsLife : a==Abode::Roof ? kRoofLife : a==Abode::Clouds ? kCloudsLife : nullptr; return own && *own[e].ru ? own[e] : kLife[std::size_t(c)][e]; }
struct Road { int from=0, to=0; std::vector<Point> way; double width=1.2; int grade=0; double built=0, gone=kNever; bool bridge=false; };      // from, to: nodes; way: both ends too; grade: 0 path, 1 earth, 2 paved, 3 highway
struct Wall { std::vector<Point> way; double high=3, built=0, gone=kNever; std::vector<int> gates; };      // closed; gates: numbers of roads
struct District { std::uint32_t id=0; double x=0, z=0, radius=0, density=0, built=0, gone=kNever; Kind kind=Kind::Home; int population=0, jobs=0; int storeys=1, below=0; };      // kind Home, Workshop, Factory, Dock or Hall: what most of it is
struct Needs { double food=0, wood=0, stone=0, water=0, safety=0; };              // 0: enough, 1: dire want
struct Jobs { double gather=0, hunt=0, farm=0, craft=0, build=0, trade=0, study=0; };      // shares of those who work, 1 together

struct Town {
    std::uint32_t id=0; int body=0;         // body: 0 the planet itself, from 1 on its moons
    V dir{0,1,0};                           // in the axes that turn with that body
    double founded=0, ended=kNever; int population=0; double radius=0; Material material=Material::Wood; bool capital=false, port=false;
    double wealth=0, power=0; Stock stock; Needs needs; Jobs jobs;
    std::uint64_t version=0;                // another one: plots or roads have changed. This and all below only from plan()
    std::vector<Point> nodes; std::vector<Plot> plots; std::vector<Road> roads; std::vector<Wall> walls; std::vector<District> districts;
};
struct Link { std::uint32_t a=0, b=0; int kind=0; double load=0, built=0; Carry carry=Carry::Hoops; std::vector<V> path; std::vector<char> wet; };      // ids of towns; kind: 0 trodden, 1 made, 2 driven by their force; carry: how, see onGround(). path: straight over the ball from at(); route() leads it over the ground; wet: 1 where a point of it needs a bridge or a ferry
struct Space { double firstLaunch=kNever, newWay=kNever, launchesPerYear=0, station=kNever, firstLanding=kNever, shipsFrom=kNever, cargoTonnes=0, broadLoad=0; std::uint32_t padTown=0; int satellites=0; V pad; };      // newWay: from when they rise by the way of their craft (a thread, a river of iron, a living bubble) and not on a rocket: at once, but a thread is let down from above, so its people need rockets first. pad: where they leave, some kilometres from padTown, or near the equator (kBelt) where the way asks for it; none: (0, 0, 0)

/// One city over all the dry land, from Era::Whole on. What ends its growth is heat: all they use turns into it, and a planet sheds only so much. Two degrees
/// more are borne, the rest is made up for by a shade before the star.
struct Whole {
    double since=kNever, population=0, most=0;                  // most: where the heat stops it
    double landKm2=0, landShare=0, built=0, sea=0;      // built: share of the dry land; sea: share of the water that is built over
    double perKm2=0, wattsEach=0, heatW=0, shade=0;   // people on a built km2; shade: share of the light of the star held back
    double fields=0, flying=0, orbitsPerDay=0;                  // fields: how many times the dry land they would need to feed all under the open sky; vehicles in the air at one time; ships to orbit in a day
};
/// What a people brings to the remaking of another world: from what year, with how much work, and what air, warmth and weight its body asks for.
struct Remaking {
    double from=kNever;                     // when they know enough to begin; kNever: not in the years counted
    double allW=0, spareW=0;                // all they use in that year, and what they could give to such a work
    double coldC=0, bestC=0, hotC=0, leastG=0, mostG=0, leastPa=0, bestPa=0, mostPa=0, leastO2Pa=0, bestO2Pa=0, mostO2Pa=0;      // O2: its share of the pressure
};
/// How thickly a place is built on: share of the ground, people on a km2 of it, storeys over and under the ground.
struct Dense { double built=0, perKm2=0; int storeys=0, below=0; };

struct Nation {
    Ways ways; std::uint64_t seed=0; double year=0, ended=kNever; Era era=Era::Wander; std::array<double,kEras> since{}; Stall stalled=Stall::None;
    double population=0, knowledge=0; Stock stock; Space space; Whole whole; Remaking remaking; footprint::Mark mark; std::vector<Town> towns; std::vector<Link> links;      // population: everybody, with those of Whole outside the towns; mark: what they have done to their planet by then
};

/// What the history asks of a planet. high, water and spot take a unit direction; water is -infinity where none stands.
struct Cover { double warm=15, soil=0, grass=0, trees=0, rock=0, sand=0, ice=0; };
struct History;
/// What the course of a people says (src/Course.h): from which year after the first camp each step is due, and what it did, stage by stage. A step it knows nothing of, or nobody can tell yet: kNever.
struct Chapter { double year=0; std::vector<Said> say; Era asks=Era::Wander; };      // asks: the step without which there is no such stage
/// How many they are in a year, how many of them the greatest town away from the sea and by it can hold, and watts a head, body and all (src/Throng.h).
struct Crowd { double year=0, people=0, inland=0, port=0, watts=0, burns=0, heats=0; };      // burns, heats: footprint::Deeds
/// What their hands and heads have learned by a year: the level in each of the six measures of Weigh.h, from heat to the sky. Told anew when one of them has gone half a level on: what is made by hand looks different then, clothes above all (src/Attire.h).
struct Learned { double year=0; std::array<double,6> level{}; };
struct Told { std::array<double,kEras> due{}; std::vector<Chapter> chapters; std::vector<Found> finds; std::vector<Crowd> crowds; std::vector<Learned> learned; Stall ends=Stall::Time; };      // ends: what holds those who come no further than was told
struct Land {
    Ground ground;                          // for Craftwork.h: cloud, light, soil, haze and star; the rest of it is taken from Land and the folk
    double mats=0;                          // 0..1: how much of the soil is under low mats of plants that are not told as grass
    std::uint64_t seed=1; double radius=6.371e6, gravityG=1, oxygenPermille=210, rainMm=900, ageGyr=4.6; int moons=0; double airPa=101325, co2Pa=30, dayHours=24;
    double sea=-std::numeric_limits<double>::infinity();      // metres over the radius
    Abode abode=Abode::Land;                // where they live. Floor: `high` is how far a place lies under the level of the sea, counted up from `sea`, so that the shores are the shores of their world from the other side; Springs, Roof and Clouds: examples/world/NationLand.h
    double iceKm=0, plenty=1;               // the ice they have to get through; how much grows there against a land in the light of the Earth: of an era that has a force not its own the root of it, for then food is made too
    double skinC=std::numeric_limits<double>::quiet_NaN();      // how warm the planet is to the sky, where that is not the warmth they live in
    std::function<bool(Craft)> rises;       // does the way of that craft lead off this planet (src/Ascent.h)? If not, only rockets do; none: it does
    Era last=Era::Whole; Stall ends=Stall::None;      // the last step that place can pay for, and why no further
    std::function<Told(const History&)> course;      // asked once, when their ways and sites are known; none: steps come by the heads that learn (people-numbers)
    double mostTown=0, mostWatts=0;         // how many can keep together, and all the power one of them can have there; 0: no bound but those of the steps
    int mostPlaces=0;                       // how many places can feed a town at all; 0: as many as are found
    int rocket=0;                           // rocketry::Reach: 0 easy, 1 hard, 2 barely, 3 never
    std::function<double(V, double step)> high, water; std::function<Cover(V, double step)> cover;
};

namespace detail {
inline std::uint64_t mix(std::uint64_t z) { z+=0x9e3779b97f4a7c15ull; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return z^z>>31; }
/// Steps for what is chosen by its size: near ties fall to the first, not to the last centimetre.
inline double coarse(double v, double n) { return std::floor(v*n+.5)/n; }
inline double chance(std::uint64_t a, std::uint64_t b=0, std::uint64_t c=0) { return double(mix(mix(mix(a)^b)^c)>>11)*0x1p-53; }
inline double ramp(double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); }
inline double power(double x, double y) { return x>0 ? dmath::exp(y*dmath::log(x)) : 0; }
inline constexpr double kPi=3.14159265358979323846, kStep=5, kRough=6500, kCore=40;      // years of one step; kCore: km over which the city of Whole thins out from an old town; kRough: metres of a mesh too wide for single valleys and lakes (planet/Regions.h), which asks a tenth of the time

/// A place where a town could stand. key: its number among all places looked at, asked: where that was; both the same whatever the last centimetres say.
struct Site { V dir; double food=0, overSea=0, waterM=1e9, toWater=0, slope=0, warm=15; bool harbour=false; Stock stock; double score=0; int key=0; V asked; };
struct Layout;
struct Life { mutable std::shared_ptr<const Layout> ground; std::uint32_t id=0; int site=0; double founded=0, ended=kNever; std::vector<float> people; };     // people: at founded+i*kStep
}

struct History {
    Craftwork work; Ways ways; std::uint64_t seed=0; kindred::Traits folk; bool any=false; Abode abode=Abode::Land; double from=0, to=0, ended=kNever, gravityG=1, mostWatts=0; int rocket=0, moons=0; bool rises=true;
    std::array<double,kEras> since{}; Stall stalled=Stall::None; std::vector<detail::Site> sites; std::vector<detail::Life> lives; std::vector<float> knowledge; std::vector<Chapter> chapters; std::vector<Found> finds; std::vector<Crowd> crowds; std::vector<Learned> learned;      // knowledge: every step; chapters, finds, crowds, learned: what Land::course told
    std::uint32_t padTown=0; V pad; double landShare=0, radius=0, before=0, cores=0, airPa=0, oxygenPermille=0, dayHours=24, skinC=15, remakes=kNever; std::vector<footprint::Mark> marks; std::vector<float> feeds; std::vector<float> dry;      // before: people when Whole began; cores: how many middles its towns have, those that share one counted once; dry: angles from places spread over the dry land to the nearest town then, sorted; marks, feeds: every step, the planet under them and what the land gives of what it gave
    Era era(double year) const { int e=0; while (e+1<kEras && since[std::size_t(e+1)]<=year) ++e; return Era(e); }
};

namespace detail {
inline std::size_t stepOf(const History& h, double year) { return std::min(std::size_t(std::max(year-h.from,0.)/kStep),h.marks.size()-1); }
/// W/m2 of light a planet of that warmth takes in, spread over the ball; the Earth 240.
inline double light(double warmC) { const double T=(warmC+273.15)/288.15; return 240*T*T*T*T; }
inline double alive(const Life& l, double year) {
    if (year<l.founded || year>=l.ended || l.people.empty()) return 0; const double u=(year-l.founded)/kStep; const auto i=std::min(std::size_t(u),l.people.size()-1), j=std::min(i+1,l.people.size()-1);
    return l.people[i]+(l.people[j]-l.people[i])*std::min(u-double(i),1.);
}

/// The best level dry ground near a place, close to water if there is any.
inline bool settle(const Land& land, const kindred::Traits& folk, V near, Site& out) {
    const double R=land.radius; const auto wet=[&](V d, double step) { const double y=land.high(d,step); return (step>=60 ? land.sea : land.water(d,step))>y; }; if (wet(near,kRough)) return false;
    // Water: outwards in eight directions until the shore, then back and forth on it.
    double best=1e9; V shore=near; bool found=false;
    for (int a=0;a<8;++a) { const double g=a*kPi/4, c=dmath::cos(g), s=dmath::sin(g); double dry=0; for (double r=600;r<std::min(best,2.5e5);r*=2) { if (!wet(over(near,R,r*c,r*s),r<1500 ? 60. : kRough)) { dry=r; continue; } double w=r; while (w-dry>12) { const double m=(w+dry)/2; (wet(over(near,R,m*c,m*s),w-dry>8000 ? kRough : w-dry>900 ? 60. : 8.) ? w : dry)=m; } if (dry<best) { best=dry; shore=over(near,R,dry*c,dry*s); found=true; } break; } }
    const V mid=found ? shore : near; double top=-1; Site q;
    for (int k=0;k<18;++k) { const double g=k*2.39996, r=(found ? 70 : 0)+(found ? 60. : 160.)*std::sqrt(double(k)); const V d=over(mid,R,r*dmath::cos(g),r*dmath::sin(g)); const double h=land.high(d,8), w=land.water(d,8); if (w>h-1) continue;
        double rise=0, wetAt=1e9, toWater=0; int flooded=0; for (int a=0;a<8;++a) { const double t=a*kPi/4, x=dmath::sin(t), z=dmath::cos(t); for (double m:{45.,130.}) { const V p=over(d,R,x*m,z*m); const double y=land.high(p,8); if (land.water(p,8)>y) { flooded+=m<100; if (m<wetAt) { wetAt=m; toWater=t; } } else rise+=std::fabs(y-h)/m; } }
        const double slope=rise/16; double s=ramp(.22,.03,slope)*(1-.18*flooded)*(found ? ramp(700,100,r) : 1)*(wetAt<1e9 ? 1.25 : 1); s=coarse(s,24); if (s>top) { top=s; q.dir=d; q.slope=slope; q.toWater=toWater; q.waterM=std::min(wetAt,found ? r : 1e9); } if (top>1.05) break; }      // good enough
    if (top<=.05) return false; auto c=land.cover(q.dir,80); c.grass=std::min(1.,c.grass+.75*land.mats*c.soil); q.warm=c.warm; q.harbour=q.waterM<200; q.overSea=land.high(q.dir,8)-land.sea;
    if (c.warm<folk.coldC || c.warm>folk.hotC || c.ice>.8) return false;
    const double grows=ramp(-6,12,c.warm)*ramp(46,32,c.warm), wet_=std::max(ramp(60,700,land.rainMm),ramp(3000,200,q.waterM)); q.food=std::clamp((.15+.75*c.grass+.35*c.trees)*grows*(.3+.7*wet_)+(q.harbour ? .18 : 0),0.,1.);
    const std::uint64_t s=mix(land.seed^std::uint64_t(std::int64_t(near.x*1e5))*7919^std::uint64_t(std::int64_t(near.y*1e5))*104729^std::uint64_t(std::int64_t(near.z*1e5))*1299709);
    q.stock.wood=std::clamp(1.3*c.trees+.15*c.grass,0.,1.); q.stock.stone=std::clamp(.25+c.rock+4*q.slope,0.,1.); q.stock.clay=std::clamp((q.waterM<900 ? .7 : .25)*(1-c.rock)*(1-c.ice),0.,1.); q.stock.ice=c.ice;
    q.stock.ore=std::clamp(chance(s,1)*1.1-.25+.4*c.rock,0.,1.); q.stock.fuel=std::clamp((chance(s,2)*1.2-.35)*ramp(2.5,4.2,land.ageGyr),0.,1.);
    q.score=coarse(top*(.1+q.food)*(.7+.3*q.stock.wood+.2*q.stock.stone),40); out=q; return q.food>.04;
}
/// Can one go there on foot?
inline bool byLand(const Land& land, V a, V b) { for (int i=1;i<8;++i) { const V m=unit(a*(1-i/8.)+b*(i/8.)); if (land.sea>land.high(m,kRough)) return false; } return true; }
/// Dry level ground for a launch pad: 3 to 9 km from the town, half a kilometre of it, rather to the east, where the rockets go.
inline V padFor(const Land& land, V town) {
    const double R=land.radius; V best=over(town,R,4000,0); double least=1e18; for (int k=0;k<48;++k) { const double a=kPi/2+(k%12-5.5)*kPi/6*(k%2 ? 1 : -1), r=3200+1500*(k/12); const V d=over(town,R,r*dmath::sin(a),r*dmath::cos(a)); const double h=land.high(d,30); double worst=0; bool wet=land.water(d,30)>h-1.5;
        for (int i=0;i<8 && !wet;++i) { const V p=over(d,R,260*dmath::sin(i*kPi/4),260*dmath::cos(i*kPi/4)); const double y=land.high(p,30); wet=land.water(p,30)>y-1; worst=std::max(worst,std::fabs(y-h)); } if (wet) continue; const double cost=worst+r*.0012+2*std::fabs(dmath::sin(a*.5-kPi/4)); if (cost<least) { least=cost; best=d; } }
    return best;
}
/// A thread and a river of iron stand by the equator: the nearest dry place within the belt to any of the towns, or nothing (0, 0, 0).
inline constexpr double kBelt=5;            // degrees
inline V beltFor(const Land& land, const std::vector<V>& towns) {
    V best{0,0,0}; double least=1e9; for (int j=-2;j<=2;++j) for (int i=0;i<360;++i) { const double a=i*kPi/180, y=dmath::sin(j*.45*kBelt*kPi/180), q=std::sqrt(1-y*y); const V d{q*dmath::cos(a),y,q*dmath::sin(a)}; double near=1e9; for (V t:towns) near=std::min(near,length(t-d)); if (near<least && land.high(d,kRough)>land.sea+5) { least=near; best=d; } }
    return best;
}
// GIVEN(sown): how far the seed of those who stand rooted is carried, as with the trees of the Earth by wind and birds; from the third era on beasts and carts carry their young.
inline constexpr double kSown=2e4;      // m
// GIVEN(people-numbers): how many live in one town in each era, set by the Earth, where no course is told; otherwise src/Throng.h reckons it out of food, carrying and walking.
/// How many they were in that year, where the course told it; people 0: it did not.
inline Crowd crowd(const std::vector<Crowd>& all, double year) {
    if (all.empty()) return {}; if (year<=all.front().year) return all.front(); for (std::size_t i=1;i<all.size();++i) if (year<all[i].year) { const auto& a=all[i-1]; const auto& b=all[i]; const double u=(year-a.year)/(b.year-a.year); const auto mix=[&](double p, double q) { return p+(q-p)*u; }; return {year,mix(a.people,b.people),mix(a.inland,b.inland),mix(a.port,b.port),mix(a.watts,b.watts),mix(a.burns,b.burns),mix(a.heats,b.heats)}; } return all.back();
}
/// People of one town that its land can feed: as the course has reckoned it, or else by the steps of the Earth.
inline double room(const Site& s, const Crowd& c, double feeds) { return std::max(12.,(s.harbour ? c.port : c.inland)*(.12+.88*s.food)*feeds); }
inline double room(const Site& s, Era e, double massKg, double feeds=1) {
    static constexpr double most[kEras]{130,900,16000,260000,1.6e6,2.4e6,3e6,3.4e6,3.8e6,4.5e6}; return std::max(30.,most[int(e)]*(.12+.88*s.food)*(e==Era::Whole ? 1 : feeds)*power(66/std::max(massKg,10.),.6)*(int(e)>=2 && s.harbour ? 1.4 : 1));
}
/// The way of a people: what its body and its planet offer most of. Numbers of taste, but each follows from something one can see on the planet.
/// The places they live at say how warm, icy, rocky and near the shore it is there; the rest is the planet's.
inline Craftwork choose(const Land& land, const kindred::Traits& folk, const std::vector<Site>& sites, double landShare) {
    Ground g=land.ground; g.seed=land.seed; g.sea=1-landShare; double warm=0, ice=0, rock=0, shore=0, trees=0, all=0; for (std::size_t i=0;i<sites.size() && i<40;++i) { const auto& q=sites[i]; const double w=q.score+1e-6; warm+=w*q.warm; ice+=w*q.stock.ice; rock+=w*q.stock.stone; trees+=w*std::max(0.,q.stock.wood-.15); shore+=w*q.harbour; all+=w; }
    g.homeC=warm/all; g.ice=ice/all; g.rock=rock/all; g.shore=shore/all; g.trees=std::max(g.trees,trees/all); g.mats=land.mats; g.gravityG=land.gravityG; g.radius=land.radius; g.ageGyr=land.ageGyr; g.airPa=land.airPa; g.oxygenPermille=land.oxygenPermille; g.rainMm=land.rainMm; g.dayHours=land.dayHours; g.moons=land.moons; g.warmC=folk.warmC; g.ember=folk.fire; g.bodyKg=folk.massKg; g.abode=land.abode; g.last=land.last; if (g.abode!=Abode::Land) { g.trees=0; g.shore=g.abode!=Abode::Clouds; } g.under=wet(g.abode); if (g.abode>Abode::Floor) g.warmC=g.homeC; return craftwork(g);
}
inline constexpr Material kStuff[7]{Material::Melt,Material::Living,Material::Thread,Material::Ice,Material::Stone,Material::Shell,Material::Brick};
/// Storeys over and under the ground for one that would have n: thin where weight is small, down where the way leads into the rock.
inline std::pair<int,int> stacked(const Ways& w, double g, int n) { const double light=std::clamp(power(1/std::max(g,.1),.6),.55,2.2); if (w.craft==Craft::Carved) return {1,std::clamp(n,1,160)}; const double tall=w.craft==Craft::Spun ? 1.7 : w.craft==Craft::Frozen || w.craft==Craft::Reef ? .8 : 1; return {std::clamp(int(n*light*tall+.5),1,160),0}; }
}

inline Whole whole(const History& h, double year);
inline double watts(const History& h, double year);

namespace detail {
/// The same ground in round numbers, so that the last digits, which differ between machines, choose no town.
inline Land rounded(const Land& land) {
    Land o=land; const auto to=[](double v, double n) { return std::fabs(v)<1e9 ? std::floor(v*n+.5)/n : v; };
    o.high=[f=land.high,to](V d, double s) { return to(f(d,s),32); }; o.water=[f=land.water,to](V d, double s) { return to(f(d,s),32); };
    o.cover=[f=land.cover,to](V d, double s) { Cover c=f(d,s); for (double* p:{&c.warm,&c.soil,&c.grass,&c.trees,&c.rock,&c.sand,&c.ice}) *p=to(*p,256); return c; }; o.sea=to(land.sea,32); return o;
}
}

/// The whole history of the people of a planet. Give it the same ground on every device: other heights make other towns; seat() then puts them on the ground
/// that is drawn. today: how old it is now, 0: old enough for a city or more, as the seed of the planet says.
inline History history(const Land& ground, const kindred::Traits& folk, double today=0) {
    using namespace detail; const Land land=rounded(ground); History h; h.seed=mix(land.seed^0x9a7101ull); h.folk=folk; h.mostWatts=land.mostWatts; h.gravityG=land.gravityG; h.abode=land.abode; const double skin=std::isnan(land.skinC) ? folk.warmC : land.skinC; h.skinC=skin; h.rocket=land.rocket;  h.moons=land.moons; h.airPa=land.airPa; h.oxygenPermille=land.oxygenPermille; h.dayHours=land.dayHours; h.since.fill(kNever); if (!folk.present) return h;
    const std::uint64_t s0=h.seed; const double R=land.radius;
    // The land: places all over the planet, then closer ones round the best of them.
    std::vector<Site> all; int asked=0; const auto look=[&](V d) { Site q; const int key=++asked; if (!settle(land,folk,d,q)) return; q.key=key; q.asked=d; for (const auto& o:all) if (length(o.dir-q.dir)*R<9000) return; all.push_back(q); };
    { constexpr int n=240; const double turn=2*kPi*chance(s0,3); std::vector<std::pair<double,V>> rough; for (int i=0;i<n;++i) { const double y=1-(2*i+1.)/n, r=std::sqrt(1-y*y), a=turn+i*2.399963229728653; const V d{r*dmath::cos(a),y,r*dmath::sin(a)}; if (land.high(d,kRough)<land.sea+2) continue; auto c=land.cover(d,kRough); c.grass=std::min(1.,c.grass+.75*land.mats*c.soil); if (c.warm<folk.coldC || c.warm>folk.hotC || c.ice>.6) continue; rough.push_back({-coarse((c.grass+.5*c.trees+.1)*ramp(-6,12,c.warm)*ramp(46,32,c.warm),40),d}); }
      std::stable_sort(rough.begin(),rough.end(),[](const auto& a, const auto& b) { return a.first<b.first; }); if (rough.size()>54) rough.resize(54); for (const auto& q:rough) look(q.second); }
    if (all.empty()) { h.stalled=Stall::Barren; return h; }
    { const V c=std::max_element(all.begin(),all.end(),[](const Site& a, const Site& b) { return a.score<b.score; })->asked; for (int i=1;i<48;++i) { const double r=14000*std::sqrt(double(i)), a=i*2.399963229728653; look(over(c,R,r*dmath::cos(a),r*dmath::sin(a))); }
      std::stable_sort(all.begin(),all.end(),[](const Site& a, const Site& b) { return a.score>b.score; }); if (all.size()>220) all.resize(220); }
    std::vector<V> dry; { constexpr int n=1200; for (int i=0;i<n;++i) { const double y=1-(2*i+1.)/n, q=std::sqrt(1-y*y), a=i*2.399963229728653; const V d{q*dmath::cos(a),y,q*dmath::sin(a)}; if (land.high(d,kRough)>land.sea) dry.push_back(d); } h.landShare=double(dry.size())/n; }
    h.work=choose(land,folk,all,h.landShare); if (folk.hive) h.work.ways={Craft::Grown,Force::Sap,Carry::Gliders,Talk::Flash,Glow::Living,Shape::Cells};      // all it has is grown, and it speaks with its crests
    h.ways=h.work.ways; h.rises=!land.rises || land.rises(h.ways.craft); h.sites=std::move(all); h.any=true; h.radius=R;

    // The clock runs from the first camp. Unless told how old they are, today is when they know enough for a city or for more, as the seed has it: a people
    // that is few learns slower and is older. At the end the clock is set back so that today is year 0.
    constexpr double kLongest=24000, kAhead=3000; double now=today>0 ? kStep*std::floor(today/kStep) : kNever; const double goal=3.8+1.5*chance(s0,5); h.from=0; h.to=today>0 ? now+kAhead : kLongest+kAhead;
    std::vector<int> held(h.sites.size(),-1); std::vector<double> rest(h.sites.size(),-kNever); const auto found=[&](int site, double year, double people) { Life l; l.id=std::uint32_t(h.lives.size()+1); l.site=site; l.founded=year; l.people={float(people)}; held[std::size_t(site)]=int(h.lives.size()); h.lives.push_back(std::move(l)); };
    found(0,h.from,double(std::clamp(folk.band,8,40))); h.since[0]=h.from;
    // GIVEN(people-numbers): what has to be known for each era, the share of town people, growth and reach by era, set by the Earth; to come out of births, food, learning and carrying.
    static constexpr double ask[kEras]{0,1,2.2,3.6,3.95,4.35,4.45,4.6,4.95,7.4}, urban[kEras]{1,.7,.25,.2,.35,.45,.5,.5,.5,.5}, grow[kEras]{.006,.010,.011,.016,.018,.014,.012,.012,.012,.012}, reach[kEras]{1.4e5,2e5,6e5,3e6,1e8,1e8,1e8,1e8,1e8,1e8};
    // With a course told, what they know follows it: at the year a step is due they know what it asks. Past the last step that is told they learn by heads as before.
    Told course; int sure=0; if (land.course) { course=land.course(h); auto& due=course.due; due[0]=0; for (int i=1;i<kEras;++i) if (due[std::size_t(i)]<kNever) sure=i; for (int i=sure-1;i>0;--i) due[std::size_t(i)]=std::min(due[std::size_t(i)],due[std::size_t(i+1)]-2*kStep); for (int i=1;i<=sure;++i) due[std::size_t(i)]=std::max(due[std::size_t(i)],due[std::size_t(i-1)]+2*kStep); h.chapters=course.chapters; h.finds=course.finds; h.crowds=course.crowds; h.learned=course.learned; }
    const auto learnt=[&](double years) { int i=0; while (i+1<sure && course.due[std::size_t(i+1)]<=years) ++i; const double a=course.due[std::size_t(i)], b=course.due[std::size_t(i+1)]; return ask[i]+(ask[i+1]-ask[i])*std::clamp((years-a)/(b-a),0.,1.); };
    std::vector<signed char> walk(h.sites.size()*h.sites.size(),-1); const auto onFoot=[&](std::size_t a, std::size_t b) { auto& q=walk[a*h.sites.size()+b]; if (q<0) walk[b*h.sites.size()+a]=q=byLand(land,h.sites[a].dir,h.sites[b].dir); return q>0; };
    const double quick=16/std::clamp(folk.grownYears,4.,60.); double know=0, feeds=0; int e=0; for (const auto& q:h.sites) feeds=std::max(feeds,q.food);
    // Their planet under them: what they clear, burn and warm comes back as food and shores (Footprint.h).
    footprint::Place place; footprint::Mark mark; place.radius=R; place.gravity=land.gravityG*9.80665; place.land=std::max(h.landShare,.001); place.co2Pa=land.co2Pa; place.iceM=60*ramp(26,12,skin); { double wood=0; for (const auto& q:h.sites) wood+=q.stock.wood; place.woods=std::clamp(wood/double(h.sites.size()),.03,.8); }
    for (double y=h.from;y<h.to;y+=kStep) {
        double people=0; int towns=0; for (const auto& l:h.lives) if (l.ended>y) { people+=l.people.back(); ++towns; } const Crowd now_=crowd(h.crowds,y); const bool told=now_.people>0; if (told) people=std::max(people,now_.people);      // most live outside the towns that are drawn
        if (!towns) { h.ended=y; h.to=y; h.stalled=Stall::Gone; break; }
        if (sure && y-h.from<=course.due[std::size_t(sure)]) know=learnt(y-h.from); else know+=kStep*6e-5*power(told ? people : people/urban[e],.2); if (land.course && sure<int(Era::Leap)) know=std::min(know,ask[sure+1]-.01); /* the course has told that they come no further */ h.knowledge.push_back(float(know)); if (h.remakes==kNever && e>=int(Era::Ships) && know>=5.4) h.remakes=y; if (now==kNever && (know>=goal || y>=kLongest)) { now=y; h.to=now+kAhead; }
        if (e+1==kEras) h.stalled=Stall::None;
        else {
            // Each people finds some things sooner and others later; where weight is small the sky is near.
            const auto due=[&](int to) { if (to<=sure) return ask[to]; return ask[to]+(to>1 ? .16*(chance(s0,62+std::uint64_t(h.ways.craft),std::uint64_t(to))-.5) : 0)+(to>=int(Era::Leap) ? .35*std::min(land.rocket,2)-.25*ramp(.7,.3,land.gravityG)+.25*ramp(0,30,land.iceKm) : 0); };
            const auto open=[&](Era to) { if (to>land.last) return land.ends; switch (to) {
                case Era::Rooted: return feeds<(h.ways.craft==Craft::Reef || h.ways.craft==Craft::Frozen ? .12 : .16) ? Stall::Barren : Stall::None;      // the sea and warm cracks feed where the ground does not
                case Era::Leap: return land.rocket>=3 ? Stall::Heavy : Stall::None;
                case Era::Landed: return land.moons<=0 ? Stall::NoMoon : Stall::None;
                case Era::Whole: return skin>28 ? Stall::Hot : h.landShare<.04 ? Stall::Narrow : Stall::None;
                default: return Stall::None; } };
            const Stall no=open(Era(e+1)); h.stalled=no!=Stall::None ? no : land.course && sure<int(Era::Leap) && e>=sure ? course.ends : Stall::Time; int to=0;
            if (no==Stall::None && know>=due(e+1)) to=e+1; else if (no==Stall::NoMoon && e+1==int(Era::Landed) && know>=due(int(Era::Ships))) to=int(Era::Ships);      // without a moon they go straight to the neighbours
            if (to) { e=to; h.since[std::size_t(e)]=y+kStep*chance(s0,40,std::uint64_t(e)); if (e==int(Era::Whole)) h.before=people; if (e+1==kEras) h.stalled=Stall::None; }
        }
        // The heat that the shade makes up for does not warm; at that step nothing is burnt any more.
        const Whole all_=whole(h,y); const double use=std::max(people,all_.population)*watts(h,y)-all_.shade*light(skin)*4*kPi*R*R; auto back=footprint::step(mark,place,{std::max(people,all_.population),std::max(use,0.),e,int(h.ways.craft),all_.built,told ? now_.burns : -1,told && all_.population<=0 ? now_.heats : 1},kStep); if (land.plenty<1) back.feeds*=e>=int(Era::Driven) ? std::sqrt(land.plenty) : land.plenty; h.marks.push_back(mark); h.feeds.push_back(float(back.feeds));
        const std::size_t n=h.lives.size(); for (std::size_t i=0;i<n;++i) { auto& l=h.lives[i]; if (l.ended<=y) continue; const Site site=h.sites[std::size_t(l.site)]; const std::uint64_t k=mix(s0^std::uint64_t(site.key)*0x51ull); const auto t=std::uint64_t((y-h.from)/kStep);
            const double fed=back.feeds*(land.abode==Abode::Land && site.overSea<back.drownedM ? .7 : 1), room_=told ? room(site,now_,e==int(Era::Whole) ? 1 : fed) : room(site,Era(e),folk.massKg+folk.mateKg,fed), full=land.mostTown>0 ? std::min(room_,land.mostTown*(.4+.6*site.food)) : room_; double p=l.people.back(), r=grow[e]*quick*kStep; p+=p*r*(1-p/full);
            const double luck=chance(k,t,1), bad=e<3 ? .011 : .002; if (luck<bad) p*=1-kindred::lost(folk.bodies,folk.keeps,1-(.35+.45*chance(k,t,2)));        // a dry year, a fever, a raid
            if (told) p=std::max(p,std::min(8.,full*.7));      // the camps that are drawn are some of many: whoever is left is joined by those around
            // The young of a full town look for a place of their own.
            if (p>full*.72 && p>(told ? 9 : 24) && (land.mostPlaces<=0 || towns<land.mostPlaces) && h.lives.size()<1000 && chance(k,t,3)<(e<2 ? .10 : .05)) { const double far=folk.rooted && e<2 ? kSown : reach[e]; int to=-1; double top=0; for (std::size_t j=0;j<h.sites.size();++j) { if (held[j]>=0 || rest[j]>y-150) continue; const double d=length(h.sites[j].dir-site.dir)*R; if (d>far) continue; const double w=h.sites[j].score/(.15+d/far); if (w>top && (e>=2 || folk.rooted || onFoot(std::size_t(h.lives[i].site),j))) { top=w; to=int(j); } }
                if (to>=0) { const double go=std::clamp(p*.22,std::min(12.,p*.5),400.); p-=go; found(to,y+kStep,go); ++towns; } }
            auto& own_=h.lives[i]; if (y<now && towns==1) p=std::max(p,14.);      // that they are here today is known
            if (p<7) { own_.ended=y+kStep*chance(k,t,4); held[std::size_t(own_.site)]=-1; rest[std::size_t(own_.site)]=y; } else own_.people.push_back(float(p)); }
    }
    if (now==kNever) now=h.to; h.from-=now; h.to-=now; if (h.ended<kNever) h.ended-=now; if (h.remakes<kNever) h.remakes-=now; for (double& q:h.since) if (q<kNever) q-=now; for (auto& q:h.chapters) q.year+=h.from; for (auto& q:h.crowds) q.year+=h.from; for (auto& q:h.learned) q.year+=h.from; for (auto& q:h.finds) if (q.year<kNever) q.year+=h.from; { auto end=h.chapters.begin(); while (end!=h.chapters.end() && end->year<std::min(h.to,h.ended) && h.since[std::size_t(end->asks)]<kNever) ++end; const double shut=end==h.chapters.end() ? std::min(h.to,h.ended) : end->year; h.chapters.erase(end,h.chapters.end()); h.finds.erase(std::remove_if(h.finds.begin(),h.finds.end(),[&](const Found& q) { return q.year>=shut && q.year<kNever; }),h.finds.end()); } for (auto& l:h.lives) { l.founded-=now; if (l.ended<kNever) l.ended-=now; }
    { double most=-1; for (const auto& l:h.lives) if (h.since[int(Era::Leap)]<kNever) { const double p=alive(l,h.since[int(Era::Leap)]), w=p>0 ? power(p,.25)*(1.4-std::fabs(l.founded>h.to ? 1 : h.sites[std::size_t(l.site)].dir.y)) : 0; if (w>most) { most=w; h.padTown=l.id; } } }      // near the equator the planet itself helps
    if (const double w=h.since[int(Era::Whole)]; w<kNever) { for (V d:dry) { double near=4; for (const auto& l:h.lives) if (l.founded<=w && l.ended>w) near=std::min(near,length(h.sites[std::size_t(l.site)].dir-d)); h.dry.push_back(float(near)); } std::sort(h.dry.begin(),h.dry.end());
        for (const auto& l:h.lives) if (l.founded<=w && l.ended>w) { const V c=h.sites[std::size_t(l.site)].dir; for (int i=0;i<40;++i) { double q=(i+.5)/40, x=1; for (int k=0;k<20;++k) x=dmath::log((1+x)/(1-q)); const double a=i*2.399963229728653; const V d=over(c,R,kCore*1000*x*dmath::sin(a),kCore*1000*x*dmath::cos(a)); bool own=land.high(d,kRough)>land.sea; const double to=length(d-c); for (const auto& o:h.lives) own=own && !(o.founded<=w && o.ended>w && length(h.sites[std::size_t(o.site)].dir-d)<to-1e-12); h.cores+=own/40.; } } }
    if (h.padTown) { V near=h.sites[std::size_t(h.lives[h.padTown-1].site)].dir; const Craft c=h.ways.craft; if ((c==Craft::Spun || c==Craft::Cast || c==Craft::Carved) && std::fabs(near.y)>dmath::sin((kBelt-.2)*kPi/180)) {
            const double y=h.since[int(Era::Leap)]; std::vector<V> towns; std::vector<std::uint32_t> ids; for (const auto& l:h.lives) if (alive(l,y)>0) { towns.push_back(h.sites[std::size_t(l.site)].dir); ids.push_back(l.id); }
            if (const V d=beltFor(land,towns); dot(d,d)>.5) { near=d; std::size_t to=0; for (std::size_t i=1;i<towns.size();++i) if (length(towns[i]-d)<length(towns[to]-d)) to=i; if (!ids.empty()) h.padTown=ids[to]; } }
        h.pad=padFor(land,near); }
    return h;
}

/// The towns of a history on another rendering of the same planet, a map half as wide or packed: a place that is under water or on a cliff there moves to the
/// nearest good one. Before the first plan(). Nothing else of the history changes.
inline void seat(History& h, const Land& land) {
    using namespace detail; const double R=land.radius; std::vector<char> used(h.sites.size(),0); for (const auto& l:h.lives) used[std::size_t(l.site)]=1;
    // How bad a place is, 0: good; and where the water is.
    const auto look=[&](V d, double* toWater, double* waterM) { const double y=land.high(d,8); if (land.water(d,8)>y-1) return 9.; double rise=0, near=1e9, way=0; int wet=0; for (double m:{45.,130.}) for (int a=0;a<8;++a) { const double t=a*kPi/4; const V p=over(d,R,m*dmath::sin(t),m*dmath::cos(t)); const double z=land.high(p,8); if (land.water(p,8)>z) { wet+=m<100 ? 2 : 1; if (m<near) { near=m; way=t; } } else rise+=std::fabs(z-y)/m; }
        if (toWater && near<1e9) { *toWater=way; *waterM=near; } return std::max(0.,rise/16-.22)*10+std::max(0,wet-9)*.5; };
    for (std::size_t i=0;i<h.sites.size();++i) if (used[i]) { Site& s=h.sites[i]; double bad=look(s.dir,nullptr,nullptr); V to=s.dir; if (bad>0) for (int k=1;k<900 && bad>0;++k) { const double q=60*std::sqrt(double(k))*(1+k*.05), a=k*2.399963229728653; const V d=over(s.dir,R,q*dmath::sin(a),q*dmath::cos(a)); if (const double b=look(d,nullptr,nullptr); b<bad) { bad=b; to=d; } } s.dir=to; look(to,&s.toWater,&s.waterM); }
    for (auto& l:h.lives) l.ground.reset();
    if (h.padTown && land.water(h.pad,30)>land.high(h.pad,30)-1.5) h.pad=padFor(land,h.pad);
}

namespace detail {
inline Town summary(const History& h, const Life& l, double year) {
    const Site& s=h.sites[std::size_t(l.site)]; const Era e=h.era(year); Town t; t.id=l.id; t.dir=s.dir; t.founded=l.founded; t.ended=l.ended; t.population=int(alive(l,year)+.5); t.port=s.harbour; t.stock=s.stock;
    const double feeds_=h.feeds[stepOf(h,year)], full=std::clamp(t.population/(h.crowds.empty() ? room(s,e,h.folk.massKg+h.folk.mateKg,feeds_) : room(s,crowd(h.crowds,year),feeds_)),0.,1.); t.wealth=std::clamp(.08*int(e)+.25*s.food+.25*full,0.,1.); const double shone=h.since[int(h.ways.glow==Glow::Living ? Era::Rooted : Era::Shaped)], lit=h.since[int(Era::Driven)]; t.power=(year<shone ? 0 : .3*ramp(shone,shone+200,year))+(year<lit ? 0 : ramp(lit,lit+80,year)*(.35+.35*t.wealth));      // their own light long before a great force
    const double a=s.stock.wood*1.0, b=s.stock.clay*(int(e)>0 ? 1. : 0), c=s.stock.stone*(int(e)>1 ? 1.1 : .3), d=s.stock.ice>.6 ? 1.5 : 0, g=int(e)==0 ? .45 : 0; const double top=std::max({a,b,c,d,g,.01}); t.material=top==d ? Material::Ice : top==c ? Material::Stone : top==b ? Material::Clay : top==a ? Material::Wood : Material::Hide; if (e>=(h.ways.craft==Craft::Built ? Era::Driven : Era::Shaped)) t.material=kStuff[int(h.ways.craft)];      // who builds as on Earth takes what lies at hand until there are kilns
    const double dry=chance(h.seed,l.id,std::uint64_t(std::floor((year-h.from)/3))); t.needs={std::clamp(full*full*.6+.4*ramp(.85,1,dry),0.,1.),std::clamp(1-s.stock.wood*1.6,0.,1.),std::clamp(.6-s.stock.stone,0.,1.),std::clamp(s.waterM/3000,0.,1.)*.7,int(e)<2 ? .3 : .1};
    auto& j=t.jobs; const auto meat=h.folk.food; if (e==Era::Wander) j={meat==kindred::Food::meat ? .1 : .4,meat==kindred::Food::plants ? .05 : .3,0,.15,.12,0,.03}; else if (e==Era::Rooted) j={.10,.06,.52,.14,.12,.03,.03}; else if (e==Era::Shaped) j={.03,.02,.45,.24,.12,.10,.04}; else { static constexpr double share[7][5]{{.30,.38,.14,.12,.06},{.16,.36,.14,.20,.14},{.10,.38,.14,.18,.20},{.08,.36,.12,.20,.24},{.06,.32,.16,.20,.26},{.05,.26,.14,.29,.26},{.12,.18,.20,.26,.24}}; const auto& q=share[int(e)-3]; j={0,0,q[0],q[1],q[2],q[3],q[4]}; }
    if (e>=Era::Shaped) switch (h.ways.craft) { case Craft::Cast: case Craft::Built: break; case Craft::Grown: j.farm*=1.5; j.craft*=.65; break; case Craft::Spun: j.build*=1.35; break; case Craft::Frozen: j.craft*=1.15; j.study*=1.1; break; case Craft::Carved: j.build*=1.6; break; case Craft::Reef: j.farm*=1.2; j.trade*=1.25; break; }
    if (t.needs.food>.6) { const double q=j.craft*.4; j.craft-=q; (int(e) ? j.farm : j.gather)+=q; }
    double sum=j.gather+j.hunt+j.farm+j.craft+j.build+j.trade+j.study; for (double* p:{&j.gather,&j.hunt,&j.farm,&j.craft,&j.build,&j.trade,&j.study}) *p/=sum; t.radius=20+3.1*std::sqrt(double(t.population))*(int(e)<3 ? 1.6 : 1.1); return t;
}
}

/// The city over all the land in a year; population 0 before Era::Whole.
inline Whole whole(const History& h, double year) {
    using namespace detail; Whole o; o.since=h.since[int(Era::Whole)]; const double area=4*kPi*h.radius*h.radius; o.landShare=h.landShare; o.landKm2=area*h.landShare*1e-6; if (year<o.since) return o;
    // Living, moving and airing takes 5 kW a head; food grown under lamps on tiers needs its own energy thirty times over, living houses do it better.
    const double eats=110*h.folk.foodKgDay/1.7; o.wattsEach=5000+eats/(h.ways.craft==Craft::Grown ? .045 : .03);
    const double sheds=1.2, sun=light(h.skinC), warmer=2, shade=.2; o.most=std::min(area*(sheds*warmer+sun*shade)/o.wattsEach,o.landKm2*60000);
    const double start=std::max(h.before,1e6), p=o.most/(1+(o.most/start-1)*dmath::exp(-.012*(year-o.since))), full=p/o.most; o.population=p; o.built=.92*std::sqrt(full); o.sea=(h.ways.craft==Craft::Reef ? .25 : h.ways.craft==Craft::Spun ? .06 : .03)*full;
    o.perKm2=p/(o.landKm2*o.built); o.heatW=p*o.wattsEach; o.shade=shade*full; o.fields=p*eats/.5/(o.landKm2*1e6); o.flying=p*(onGround(h.ways.carry) || h.ways.carry==Carry::Burrows ? .0008 : .002); o.orbitsPerDay=p*2e-7; return o;      // open fields give half a watt of food on a square metre
}
// GIVEN(people-numbers): watts a head by era, set by the Earth; to come out of what they do and what pays.
/// Watts a head: a body, then what moves for it. Each step adds up slowly over some generations.
inline double watts(const History& h, double year) {
    static constexpr double each[kEras]{0,60,350,1600,2800,3300,3600,3900,4600,0}; double w=100*h.folk.foodKgDay/1.7; const double whole_=h.since[int(Era::Whole)];
    double more=0; for (int e=1;e<int(Era::Whole);++e) if (const double s=h.since[std::size_t(e)]; s<=year) more=each[e-1]+(each[e]-each[e-1])*detail::ramp(s,s+(e<3 ? 400 : 80),year); w=h.crowds.empty() ? w+more : std::max(w,detail::crowd(h.crowds,year).watts); if (h.mostWatts>0) w=std::min(w,h.mostWatts);
    return year<whole_ ? w : w+(whole(h,year).wattsEach-w)*detail::ramp(whole_,whole_+300,year);
}
/// What they can do for another world in a year; people: all of them then. The bodies bear a little more or less air and weight than at home.
inline Remaking remaking(const History& h, double year, double people) {
    Remaking o; o.from=h.remakes; o.allW=people*watts(h,year); o.spareW=year<h.remakes ? 0 : o.allW*.08*detail::ramp(h.remakes-1,h.remakes+200,year); const double o2=h.airPa*h.oxygenPermille*.001;
    o.coldC=h.folk.coldC; o.hotC=h.folk.hotC; o.bestC=h.folk.warmC; o.leastG=.35*h.gravityG; o.mostG=1.5*h.gravityG; o.bestPa=h.airPa; o.leastPa=std::max(o2*1.05,.35*h.airPa); o.mostPa=3*h.airPa; o.bestO2Pa=o2; o.leastO2Pa=.6*o2; o.mostO2Pa=1.7*o2; return o;
}
/// How the whole planet is built over at a place, from Era::Whole on: it spreads from the towns until they meet and piles up round the old ones. The mean
/// over the dry land is Whole::built, all people together are Whole::population. Ask it as finely as the picture needs; `w` is whole(h,year).
inline Dense dense(const History& h, const Land& land, const Whole& w, V d) {
    using namespace detail; Dense o; if (w.population<=0 || h.dry.empty()) return o; double near=4; int towns=0; for (const auto& l:h.lives) if (l.founded<=w.since && l.ended>w.since) { near=std::min(near,length(h.sites[std::size_t(l.site)].dir-d)); ++towns; }
    const double ragged=1+.16*(dmath::sin(d.x*61+3*dmath::sin(d.y*47))+dmath::sin(d.z*83+2*dmath::sin(d.x*71))*.6); const double place=std::clamp(w.built*double(h.dry.size()),0.,double(h.dry.size()-1)), r=std::max(double(h.dry[std::size_t(place)]),std::sqrt(w.built*w.landKm2/std::max(towns,1)/kPi)*1000/h.radius*(w.built<.05 ? 1 : 0)), at=near*ragged;
    if (at>r*1.08) return o; o.built=std::min(1.,ramp(r*1.08,r*.92,at)); if (land.high(d,kRough)<=land.sea) { o.built*=w.sea; if (o.built<.004) return {}; }
    constexpr double core=kCore, rich=14; const double far=r*h.radius/1000/core, heap=rich*2*kPi*core*core*(1-(1+far)*dmath::exp(-far))*h.cores/std::max(w.landKm2*w.built,1.); o.perKm2=w.perKm2*(1+rich*dmath::exp(-near*h.radius/1000/core))/(1+heap);
    std::tie(o.storeys,o.below)=stacked(h.ways,h.gravityG,1+int(o.perKm2*250/.55e6)); return o;      // 250 m2 of floor for each, with works and gardens; just over half of the ground is houses
}

/// The people in a year: the towns come without their plans. Links are the nearest neighbours that trade.
inline Nation at(const History& h, double year) {
    using namespace detail; Nation n; n.seed=h.seed; n.year=year; n.ended=h.ended; n.since=h.since; n.ways=h.ways; if (!h.any) { n.stalled=h.stalled; return n; } if (year<h.from) return n; year=std::min(year,h.to-1e-6); n.era=h.era(year); n.stalled=h.stalled;
    if (!h.knowledge.empty()) n.knowledge=h.knowledge[std::min(std::size_t((year-h.from)/kStep),h.knowledge.size()-1)];
    for (const auto& l:h.lives) if (l.founded<=year && l.ended>year) { n.towns.push_back(summary(h,l,year)); n.population+=n.towns.back().population; const auto& q=n.towns.back().stock; for (double Stock::* p:{&Stock::wood,&Stock::stone,&Stock::clay,&Stock::ore,&Stock::fuel,&Stock::ice}) n.stock.*p=std::max(n.stock.*p,q.*p); }
    if (!n.towns.empty()) std::max_element(n.towns.begin(),n.towns.end(),[](const Town& a, const Town& b) { return a.population<b.population; })->capital=true;
    if (n.era>=Era::Rooted) for (std::size_t i=1;i<n.towns.size();++i) { std::size_t to=0; double near=1e9; for (std::size_t j=0;j<i;++j) if (const double d=length(n.towns[i].dir-n.towns[j].dir); d<near) { near=d; to=j; }
        Link k; k.a=n.towns[to].id; k.b=n.towns[i].id; k.carry=h.ways.carry; k.kind=n.era>=Era::Driven ? 2 : n.era>=Era::Shaped ? 1 : 0; k.built=std::max(n.towns[i].founded,h.since[1]); k.load=std::sqrt(double(n.towns[i].population)*n.towns[to].population); const int m=std::clamp(int(near*200),2,48); for (int q=0;q<=m;++q) k.path.push_back(unit(n.towns[to].dir*(1-double(q)/m)+n.towns[i].dir*(double(q)/m))); n.links.push_back(std::move(k)); }
    auto& s=n.space; s.firstLaunch=h.since[int(Era::Leap)]; if (s.firstLaunch<kNever) { const double old=std::max(year-s.firstLaunch,0.), hard=h.rocket==0 ? 1 : h.rocket==1 ? .35 : .08; s.padTown=h.padTown; s.pad=h.pad; s.station=h.since[int(Era::Aloft)]; s.newWay=!h.rises ? kNever : h.ways.craft==Craft::Spun ? s.station : h.ways.craft==Craft::Built ? h.since[int(Era::Ships)] : s.firstLaunch; s.firstLanding=h.since[int(Era::Landed)]; s.shipsFrom=h.since[int(Era::Ships)]; s.broadLoad=year<s.firstLaunch ? 0 : std::min(1+old*.35,60.); s.launchesPerYear=year<s.firstLaunch ? 0 : hard*std::min(3+old*1.6,400.); s.cargoTonnes=s.broadLoad*s.launchesPerYear*.8; s.satellites=int(std::min(s.launchesPerYear*std::min(old,15.)*.7,6000.)); }
    n.whole=whole(h,year); n.population=std::max({n.population,n.whole.population,n.whole.population>0 ? 0. : detail::crowd(h.crowds,year).people}); n.remaking=remaking(h,year,n.population); n.mark=h.marks[detail::stepOf(h,year)];
    return n;
}

/// Leads the way of a link over the ground: round water and steep slopes where that is no great detour. Pieces of about `step` metres; the ends stay.
/// A road of a hundred kilometres takes some tenths of a second, so ask for those one sees. The same land gives the same road.
inline void route(const Land& land, Link& k, double step=500) {
    using namespace detail; if (k.path.size()<2) return; const double R=land.radius; std::vector<V> way{k.path.front(),k.path.back()}; const double all=length(way[1]-way[0])*R; int halves=0; while (all/double(1<<halves)>step && halves<11) ++halves;
    for (int n=0;n<halves;++n) { std::vector<V> next; next.reserve(way.size()*2); for (std::size_t i=0;i+1<way.size();++i) { const V a=way[i], b=way[i+1], up=unit(a+b); const double far=length(b-a)*R, mesh=far>30000 ? kRough : far>3000 ? 200. : 40.; const V side=unit(cross(up,b-a)); const double ha=land.high(a,mesh), hb=land.high(b,mesh); V best=up; double least=1e300;
            for (int o=-4;o<=4;++o) { const V m=unit(up*R+side*(o*.07*far)); const double y=land.high(m,mesh); const bool wet=(mesh>=200 ? land.sea : land.water(m,mesh))>y; const double cost=std::fabs(y-(ha+hb)*.5)+std::max(0.,std::max(std::fabs(y-ha),std::fabs(y-hb))-.06*far)*4+far*.004*o*o*.25+(wet ? far : 0); if (cost<least) { least=cost; best=m; } }
            next.push_back(a); next.push_back(best); } next.push_back(way.back()); way=std::move(next); }
    k.path=std::move(way); k.wet.assign(k.path.size(),0); for (std::size_t i=0;i<k.path.size();++i) k.wet[i]=land.water(k.path[i],40)>land.high(k.path[i],40);
}

namespace detail {
struct Lot { double x=0, z=0, heading=0, key=0; Point door; int node=0; };
struct Street { int from=0, to=0; std::vector<Point> way; };
// GIVEN(layout): streets, lots and fields of a town by a ready-made rule; to be replaced by the places, ways and fields of Dwell.h (docs/dwell.md).
/// The ground of a town laid out once: paths that find their way round water and slopes, lots along them from the middle outwards, fields beyond.
struct Layout { std::vector<Point> nodes; std::vector<int> parent; std::vector<double> far; std::vector<Street> streets; std::vector<Lot> lots; std::vector<Lot> fields; std::vector<int> until; Lot dock; bool pier=false; double plaza=10; };
inline constexpr double kWide=9.5, kDeep=9.5, kFieldW=36, kFieldD=36; inline constexpr int kLots=199;

inline Layout layout(const History& h, const Land& land, const Life& l, double steep=1) {      // steep: how much more slope than at first they put up with
    const Site& s=h.sites[std::size_t(l.site)]; const std::uint64_t k=mix(h.seed^l.id*0x7331ull); const double R=land.radius, body=std::clamp(h.folk.heightM/1.72,.7,1.6), base=land.high(s.dir,4); Layout o; const Shape shape=h.ways.shape; o.plaza=(9+4*chance(k,1))*body*(shape==Shape::Pit ? 2 : 1);
    const auto level=[&](double x, double z) { const V d=over(s.dir,R,x,z); const double y=land.high(d,4); return land.water(d,4)>y-.6 ? std::nan("") : y; };
    const auto fits=[&](double x, double z, double r) { double lo=1e18, hi=-1e18; for (int i=0;i<4;++i) { const double y=level(x+(i&1 ? r : -r),z+(i&2 ? r : -r)); if (!(y==y)) return false; lo=std::min(lo,y); hi=std::max(hi,y); } return hi-lo<r*.55*steep; };
    o.nodes.push_back({}); o.parent.push_back(-1); o.far.push_back(0); std::vector<Point> trod; const auto clear=[&](double x, double z, double r, int own) { for (std::size_t i=0;i<trod.size();++i) if (int(i)<own && std::hypot(trod[i].x-x,trod[i].z-z)<r) return false; return true; };
    // A path goes on in steps of 12 m, bends a little, turns away from a slope and ends at water or at another path. curl: it winds round the middle,
    // that far off the straight way out; +-pi/2 goes in a ring.
    const auto pathFrom=[&](int from, double way, double most, std::uint64_t q, double curl=0) { int at=from; const int own=int(trod.size()); std::vector<int> made; for (double run=0;run<most;run+=12) { const Point p=o.nodes[std::size_t(at)]; const double y0=level(p.x,p.z); double best=1e9, turn=0; bool any=false; for (int i=-2;i<=2;++i) { const double a=way+i*.22+(chance(q,std::uint64_t(run),7)-.5)*.3, y=level(p.x+12*dmath::sin(a),p.z+12*dmath::cos(a)); if (!(y==y)) continue; const double cost=std::fabs(y-(y0==y0 ? y0 : base))+std::abs(i)*.35; if (cost<best) { best=cost; turn=a; any=true; } } if (!any || best>3.2*steep) break;
            const Point b{p.x+12*dmath::sin(turn),p.z+12*dmath::cos(turn)}; if (!clear(b.x,b.z,run<13 ? 9 : 24,own)) break; way=curl ? dmath::atan2(b.x,b.z)+curl : way+(turn-way)*.7; const int to=int(o.nodes.size()); o.nodes.push_back(b); o.parent.push_back(at); o.far.push_back(o.far[std::size_t(at)]+12); o.streets.push_back({at,to,{p,b}}); for (int i=1;i<=3;++i) trod.push_back({p.x+(b.x-p.x)*i/3,p.z+(b.z-p.z)*i/3}); made.push_back(to); at=to; } return made; };
    // The shape of the town: how many ways lead out and what leaves them on the sides.
    std::vector<std::vector<int>> mains; const double first=s.waterM<1e8 ? s.toWater : 2*kPi*chance(k,3); const auto side=[&](int n) { const Point a=o.nodes[std::size_t(o.parent[std::size_t(n)])], b=o.nodes[std::size_t(n)]; return dmath::atan2(b.x-a.x,b.z-a.z); };
    const int arms=shape==Shape::Spiral ? 3 : shape==Shape::Web ? 7 : shape==Shape::Cells ? 6 : shape==Shape::Pit || shape==Shape::Streets ? 4 : shape==Shape::Terraces ? 2 : 5+int(chance(k,2)*3); const bool wild=shape==Shape::Star;
    for (int i=0;i<arms;++i) mains.push_back(pathFrom(0,first+2*kPi*i/arms+(i && wild ? (chance(k,4,std::uint64_t(i))-.5)*.4 : 0),shape==Shape::Spiral ? 620 : 260,mix(k^std::uint64_t(i+11)),shape==Shape::Spiral ? 1.12 : 0));
    const auto branch=[&](std::size_t from, std::size_t every, double turn, double most, bool rings) { std::vector<std::vector<int>> made; for (std::size_t i=from;i<24;i+=every) for (std::size_t m=0;m<mains.size();++m) if (i<mains[m].size()) for (int g:{-1,1}) { const int n=mains[m][i]; const Point b=o.nodes[std::size_t(n)]; made.push_back(pathFrom(n,rings ? dmath::atan2(b.x,b.z)+g*kPi/2 : side(n)+g*turn,most,mix(k^(m*1000+i*10+std::uint64_t(g+3))),rings ? g*kPi/2*.98 : 0)); } return made; };      // nearest the middle first
    switch (shape) {
        case Shape::Star: branch(3,4,.95,120,false); break;
        case Shape::Spiral: branch(5,4,kPi/2,50,false); break;
        case Shape::Web: branch(2,3,0,300,true); break;
        case Shape::Pit: branch(3,3,0,400,true); break;
        case Shape::Terraces: branch(1,3,kPi/2,230,false); break;
        case Shape::Streets: branch(2,3,kPi/2,170,false); break;
        case Shape::Cells: { auto more=branch(2,4,kPi/3,120,false); mains=std::move(more); branch(2,4,kPi/3,72,false); break; } }
    // Lots: a ring that looks at the fire, then both sides of every path.
    const double w=kWide*body, d=kDeep*body; const auto lot=[&](double x, double z, double heading, double key, int node, double off) { if (!fits(x,z,w*.42)) return; for (const auto& q:trod) if (std::hypot(q.x-x,q.z-z)<off) return; for (const auto& q:o.lots) if (std::hypot(q.x-x,q.z-z)<w*1.12) return; o.lots.push_back({x,z,heading,key,{x+dmath::sin(heading)*d*.5,z+dmath::cos(heading)*d*.5},node}); };
    const double rim=o.plaza+d*.6; const int ring=std::max(5,int(2*kPi*rim/(w*1.2))); const double turn=2*kPi*chance(k,5); for (int i=0;i<ring;++i) { const double a=turn+2*kPi*i/ring; lot(rim*dmath::sin(a),rim*dmath::cos(a),a+kPi,rim+4*chance(k,6,std::uint64_t(i)),0,w*.62); }
    for (std::size_t i=0;i<o.streets.size();++i) { const auto& t=o.streets[i]; const Point a=t.way[0], b=t.way[1]; const double g=dmath::atan2(b.x-a.x,b.z-a.z); for (int hand:{-1,1}) { const double set=d*.5+2.2+1.6*chance(k,i,std::uint64_t(hand+9)), c=g+hand*kPi/2, u=.35+.3*chance(k,i,std::uint64_t(hand+19)); lot(a.x+(b.x-a.x)*u+set*dmath::sin(c),a.z+(b.z-a.z)*u+set*dmath::cos(c),c+kPi,o.far[std::size_t(t.to)]+14*chance(k,i,std::uint64_t(hand+29)),t.to,d*.5+1.2); } }
    std::stable_sort(o.lots.begin(),o.lots.end(),[](const Lot& a, const Lot& b) { return a.key<b.key; }); if (o.lots.size()>std::size_t(kLots)) o.lots.resize(std::size_t(kLots));
    // What feeds them lies in rounds on a loose net about the town; a house that needs the ground later takes it (until: the first lot that does).
    const double tilt=kPi*chance(k,8), ct=dmath::cos(tilt), st=dmath::sin(tilt); for (int j=-9;j<=9;++j) for (int i=-7;i<=7;++i) { const double u=i*(kFieldW+5)+(j&1 ? 20 : 0), v=j*(kFieldD+4), x=u*ct+v*st, z=v*ct-u*st, r=std::hypot(x,z); if (r<62*body || r>330 || !fits(x,z,17)) continue; bool soaked=false; for (int q=0;q<9;++q) { const double a=(q%3-1)*.5*kFieldW, b=(q/3-1)*.5*kFieldD; soaked|=std::isnan(level(x+a*ct+b*st,z+b*ct-a*st)); } if (soaked) continue; bool on=false; for (std::size_t q=0;q<trod.size() && !on;++q) { const double a=(trod[q].x-x)*ct-(trod[q].z-z)*st, b=(trod[q].x-x)*st+(trod[q].z-z)*ct; on=std::fabs(a)<kFieldW/2+1.5 && std::fabs(b)<kFieldD/2+1.5; } if (on) continue;
        int first_=1<<20; for (std::size_t q=0;q<o.lots.size();++q) { const double a=(o.lots[q].x-x)*ct-(o.lots[q].z-z)*st, b=(o.lots[q].x-x)*st+(o.lots[q].z-z)*ct; if (std::fabs(a)<kFieldW/2+w*.6 && std::fabs(b)<kFieldD/2+w*.6) { first_=int(q); break; } } if (first_<14) continue;
        int node=0; double near=1e18; for (std::size_t q=0;q<o.nodes.size();++q) if (const double e=std::hypot(o.nodes[q].x-x,o.nodes[q].z-z); e<near) { near=e; node=int(q); } const Point n=o.nodes[std::size_t(node)]; bool cut=false; for (int q=1;q<8 && !cut;++q) cut=std::isnan(level(n.x+(x-n.x)*q/8,n.z+(z-n.z)*q/8)); if (cut) continue;      // not over the water
        const double a=std::clamp((n.x-x)*ct-(n.z-z)*st,-kFieldW/2,kFieldW/2), b=std::clamp((n.x-x)*st+(n.z-z)*ct,-kFieldD/2,kFieldD/2); o.fields.push_back({x,z,tilt,r+18*chance(k,std::uint64_t(j+20),std::uint64_t(i+20)),{x+a*ct+b*st,z+b*ct-a*st},node}); o.until.push_back(first_); }
    { std::vector<std::size_t> order(o.fields.size()); for (std::size_t i=0;i<order.size();++i) order[i]=i; std::stable_sort(order.begin(),order.end(),[&](std::size_t a, std::size_t b) { return o.fields[a].key<o.fields[b].key; }); std::vector<Lot> f; std::vector<int> t; for (auto i:order) { f.push_back(o.fields[i]); t.push_back(o.until[i]); } o.fields=std::move(f); o.until=std::move(t); }
    // The pier: the first water beyond the path that goes there.
    if (s.harbour) { const double c=dmath::sin(s.toWater), q=dmath::cos(s.toWater); for (double r=20;r<260;r+=3) if (const double y=level(r*c,r*q); !(y==y)) { o.pier=true; o.dock={(r+3)*c,(r+3)*q,s.toWater,0,{(r-5)*c,(r-5)*q},0}; double near=1e18; for (std::size_t i=0;i<o.nodes.size();++i) if (const double e=std::hypot(o.nodes[i].x-o.dock.door.x,o.nodes[i].z-o.dock.door.z); e<near) { near=e; o.dock.node=int(i); } break; } }
    return o;
}
/// 31 bits: the town, the place in it (lots, from 200 fields, 510 the pier, 511 the fire, from 512 districts), how often it was built on.
inline std::uint32_t numbered(std::uint32_t town, int slot, int times) { return (town&1023u)<<21 | (std::uint32_t(slot)&1023u)<<11 | (std::uint32_t(times)&2047u); }
struct Rule { Kind kind; Era from, to; double least, each; int most; double width, depth; int jobs; double years; };
// GIVEN(works): which buildings, from which era, one for how many people; to come out of what has to be done in a town.
/// What a place needs besides houses: from which era to which, from how many people on, one for so many, no more than so many plots.
inline constexpr Rule kRules[]{
    {Kind::Store,Era::Wander,Era::Whole,18,70,8,4.5,4.5,1,45},{Kind::Workshop,Era::Wander,Era::Whole,30,90,8,6,5.5,4,60},{Kind::Shrine,Era::Wander,Era::Whole,45,2500,2,5,5,1,300},{Kind::Pen,Era::Rooted,Era::Driven,20,80,8,9,8,2,40},{Kind::Well,Era::Rooted,Era::Driven,35,220,4,2.4,2.4,0,150},
    {Kind::Hall,Era::Rooted,Era::Whole,110,4000,1,9,8.5,6,200},{Kind::Mill,Era::Rooted,Era::Shaped,150,700,2,7,7,3,90},{Kind::Smithy,Era::Shaped,Era::Driven,90,400,4,7,6.5,4,80},{Kind::Market,Era::Shaped,Era::Whole,220,6000,2,9,9,14,150},{Kind::Tower,Era::Shaped,Era::Driven,500,5000,2,5,5,2,250},
    {Kind::Factory,Era::Driven,Era::Whole,900,9000,6,9.5,9.5,60,80},{Kind::Power,Era::Driven,Era::Whole,600,60000,2,9.5,9.5,20,70},{Kind::Mast,Era::Woven,Era::Whole,700,40000,2,4,4,1,60},
    {Kind::Yard,Era::Leap,Era::Whole,3000,40000,2,9.5,9.5,40,60},{Kind::Pad,Era::Landed,Era::Whole,20000,90000,2,9.5,9.5,8,80},{Kind::Tower,Era::Ships,Era::Whole,2000,60000,3,7,7,6,120}};
}

// GIVEN(layout): which lot gets what, the square, docks and rings of the wall; to be replaced by Dwell.h.
/// The plan of one town in a year. Where there is little level ground they cut terraces. h.lives[i] is the i-th; land must be the one of history(). The first plan of a town asks
/// the ground some thousand times and keeps the answer in h, so one history belongs to one thread; the next ones take a millisecond. Ask again only when the year changes.
/// False: nobody has lived there yet, or its ruins are gone too.
inline bool plan(const History& h, const Land& land, std::size_t index, double year, Town& out) {
    using namespace detail; if (index>=h.lives.size()) return false; const Life& l=h.lives[index]; constexpr double kRuin=70; if (year<l.founded || year>l.ended+kRuin) return false;
    out=summary(h,l,year); const Site& site=h.sites[std::size_t(l.site)]; if (!l.ground) { auto o=layout(h,land,l); for (double steep:{1.8,3.}) if (o.lots.size()<120) if (auto q=layout(h,land,l,steep); q.lots.size()>o.lots.size()) o=std::move(q); l.ground=std::make_shared<Layout>(std::move(o)); } const Layout& o=*l.ground; const std::uint64_t k=mix(h.seed^l.id*0x1009ull); const double body=std::clamp(h.folk.heightM/1.72,.7,1.6); constexpr std::size_t kRuleCount=std::size(kRules); const bool curved=h.ways.craft!=Craft::Carved;
    struct Held { int plot=-1; double until=0; int rule=-1; int times=0; }; std::vector<Held> lots(o.lots.size()), fields(o.fields.size()); std::vector<Plot> all; std::vector<int> lotOf; std::vector<double> trodden(o.nodes.size(),kNever); int pier=-1, fire=-1;
    const auto touch=[&](int node, double y) { for (int n=node;n>0;n=o.parent[std::size_t(n)]) { if (trodden[std::size_t(n)]<=y) break; trodden[std::size_t(n)]=y; } };
    const auto put=[&](Kind kind, const Lot& q, int slot, int times, double y, double w, double d, double take) { Plot p; p.id=numbered(l.id,slot,times); p.seed=std::uint32_t(mix(k^p.id)); p.kind=kind; p.x=q.x; p.z=q.z; p.heading=q.heading; p.width=w*body; p.depth=d*body; p.round=curved || kind==Kind::Field || kind==Kind::Hearth || kind==Kind::Well; if (p.round && kind!=Kind::Dock) p.width=p.depth=std::min(p.width,p.depth); else p.round=false; p.built=y; p.door=q.door; p.node=q.node;
        if (kind!=Kind::Field && kind!=Kind::Dock && kind!=Kind::Hearth) { const double back=std::max(0.,(kDeep*body-p.depth)*.5-.6); p.x+=dmath::sin(q.heading)*back; p.z+=dmath::cos(q.heading)*back; p.door={p.x+dmath::sin(q.heading)*p.depth*.5,p.z+dmath::cos(q.heading)*p.depth*.5}; }
        p.progress=std::clamp((year-y)/take,0.,1.); touch(q.node,y); all.push_back(p); return int(all.size())-1; };
    // Every step is decided whole, or a house would stand elsewhere when one looks in the middle of it; what is still to come is left out at the end.
    const double last=std::min(year,l.ended);
    for (double y=l.founded;y<=last;y+=kStep) {
        const double p=alive(l,std::min(y,l.ended-1e-6)); const Era e=h.era(y); const auto t=std::uint64_t((y-l.founded)/kStep); const auto when=[&](std::uint64_t q) { return y+kStep*.92*chance(k,t,q); }; const Town now=summary(h,l,std::min(y,l.ended-1e-6));
        if (fire<0) { Lot mid; mid.heading=0; mid.door={0,1.5}; fire=put(Kind::Hearth,mid,511,0,y,2.2,2.2,.01); lotOf.push_back(-1); }
        // What is too old falls; what nobody needs is left.
        for (auto& q:lots) if (q.plot>=0 && q.until<=y) { all[std::size_t(q.plot)].gone=q.until; q.plot=-1; q.rule=-1; }
        const double kin=e<Era::Shaped ? 5.5 : 4.5; int homes=0; for (const auto& q:lots) homes+=q.plot>=0 && q.rule<0; const int want=std::min(int(std::ceil(p/kin)),145);
        for (std::size_t i=lots.size();i-->0 && homes>want+1;) if (lots[i].plot>=0 && lots[i].rule<0) { const double g=when(200+i); all[std::size_t(lots[i].plot)].gone=g; lots[i].plot=-1; --homes; }
        const auto free=[&](std::size_t from) { for (std::size_t i=from;i<lots.size();++i) if (lots[i].plot<0) return int(i); return -1; };
        for (std::size_t r=0;r<kRuleCount;++r) { const auto& rule=kRules[r]; if (e<rule.from || e>rule.to || p<rule.least) continue; int have=0; for (const auto& q:lots) have+=q.plot>=0 && q.rule==int(r); if (have>=std::min(rule.most,1+int((p-rule.least)/rule.each))) continue;
            const int i=free(rule.kind==Kind::Pen || rule.kind==Kind::Factory || rule.kind==Kind::Power || rule.kind==Kind::Smithy ? std::size_t(std::min(homes+6,int(lots.size())-12<0 ? 0 : int(lots.size())-12)) : have ? 5 : 0); if (i<0) continue; const double b=when(300+r); auto& q=lots[std::size_t(i)]; q.rule=int(r); q.until=b+rule.years*(.8+.5*chance(k,t,400+r)); q.plot=put(rule.kind,o.lots[std::size_t(i)],i,++q.times,b,rule.width,rule.depth,.3+.004*rule.years); lotOf.push_back(i); auto& a=all.back(); a.material=now.material; a.jobs=rule.jobs; a.wealth=std::min(1.,now.wealth+.15); if (e>=Era::Shaped) std::tie(a.storeys,a.below)=stacked(h.ways,h.gravityG,rule.kind==Kind::Tower ? 4 : rule.kind==Kind::Hall ? 3 : 1); }
        while (homes<want) { const int i=free(0); if (i<0) break; const double b=when(500+std::uint64_t(homes)); auto& q=lots[std::size_t(i)]; const double r=chance(k,t,700+std::uint64_t(i)), rich=std::clamp(now.wealth+(r-.5)*.5+(i<12 ? .1 : 0),0.,1.);
            Material m=now.material; if (e>=Era::Shaped && rich<.25 && now.stock.clay>.4) m=Material::Clay; static constexpr double lasts[]{14,55,70,170,30,90,140,220,45,190}; const double w=e==Era::Wander ? 3.6+1.3*r : 4.8+3.2*rich, d=e==Era::Wander ? w : 4.4+2.2*r;
            q.rule=-1; q.until=b+lasts[int(m)]*(.7+.6*chance(k,t,900+std::uint64_t(i))); q.plot=put(Kind::Home,o.lots[std::size_t(i)],i,++q.times,b,w,d,e==Era::Wander ? .03 : .45); lotOf.push_back(i); auto& a=all.back(); a.material=m; a.wealth=rich; a.beds=int(kin+1.5+(rich>.6 ? 2 : 0)); if (e>=Era::Shaped) std::tie(a.storeys,a.below)=stacked(h.ways,h.gravityG,e>=Era::Whole ? 8+int(10*rich) : e>=Era::Leap ? 4+int(6*rich) : e>=Era::Woven ? 3+int(4*rich) : e>=Era::Driven ? 2+int(2*rich) : rich>.5 ? 2 : 1); ++homes; }
        // Fields: a man of our weight needs a third of a hectare; those near the town are drawn, and only so many.
        const int need=e==Era::Wander || e==Era::Whole ? 0 : e>=Era::Woven ? int(fields.size())/2 : std::min(int(p*h.folk.foodKgDay/1.7*.30*10000/(kFieldW*kFieldD)*.16+1),int(fields.size())); int have=0; int used=0; for (std::size_t i=0;i<lots.size();++i) if (lots[i].plot>=0) used=int(i)+1;
        for (std::size_t i=0;i<fields.size();++i) { auto& q=fields[i]; const bool taken=o.until[i]<used, ask=!taken && have<need; if (ask) ++have; if (ask && q.plot<0) { q.plot=put(Kind::Field,o.fields[i],200+int(i),++q.times,when(1200+i),kFieldW/body,kFieldD/body,.6); lotOf.push_back(-1); all.back().jobs=3; } else if (q.plot>=0 && (taken || (!ask && i>std::size_t(need)+4))) { all[std::size_t(q.plot)].gone=when(1200+i); q.plot=-1; } }
        if (o.pier && pier<0 && p>40) { pier=put(Kind::Dock,o.dock,510,0,when(1900),2.4,14,.5); lotOf.push_back(-1); all.back().jobs=4; }
    }
    if (l.ended<=year) for (auto& p:all) p.gone=std::min(p.gone,l.ended);
    // A house nobody lives in stands as a ruin until the lot is used again or it has rotted away.
    std::vector<char> busy(o.lots.size(),0); for (std::size_t i=0;i<all.size();++i) if (all[i].built<=year && all[i].gone>year && lotOf[i]>=0) busy[std::size_t(lotOf[i])]=1; std::uint64_t mark=0x5eed; std::vector<char> ruined(o.lots.size(),0);
    for (std::size_t i=all.size();i-->0;) { const auto& p=all[i]; if (p.built>year) continue; const bool here=p.gone>year; if (!here) { if (p.gone<year-kRuin || p.kind==Kind::Field || p.material==Material::Hide || p.material==Material::Ice) continue; if (lotOf[i]>=0) { if (busy[std::size_t(lotOf[i])] || ruined[std::size_t(lotOf[i])]) continue; ruined[std::size_t(lotOf[i])]=1; } } out.plots.push_back(p); }
    std::stable_sort(out.plots.begin(),out.plots.end(),[](const Plot& a, const Plot& b) { return a.id<b.id; }); for (const auto& p:out.plots) mark=mix(mark^p.id^(p.gone<=year ? 0x100000000ull : 0));
    // Roads: as wide and as well made as the time and the number of feet ask.
    const Era e=h.era(last); out.nodes=o.nodes; for (const auto& s:o.streets) { const double b=trodden[std::size_t(s.to)]; if (b>year) continue; Road r; r.from=s.from; r.to=s.to; r.way=s.way; const bool main=o.far[std::size_t(s.to)]<90; r.grade=e<Era::Rooted ? 0 : e<Era::Shaped ? (main ? 1 : 0) : e<Era::Woven ? (main ? 2 : 1) : 2; static constexpr double wide[]{1.1,2.3,3.6,6}; r.width=wide[r.grade]; r.built=b; r.gone=l.ended; out.roads.push_back(std::move(r)); mark=mix(mark^std::uint64_t(s.to)*977^std::uint64_t(r.grade)); }
    // Who sleeps and who works where. What the houses near the middle do not hold lives in districts.
    int left=out.population, seats=0; std::vector<Plot*> beds; for (auto& p:out.plots) if (p.gone>year) { if (p.kind==Kind::Home && p.progress>=1) beds.push_back(&p); seats+=p.jobs; } if (!beds.empty()) { int sum=0; for (auto* p:beds) sum+=p->beds; const int inside=std::min(left,int(sum*1.25)); for (std::size_t i=0;i<beds.size();++i) { const int q=int((long long)(inside)*(i+1)/beds.size()-(long long)(inside)*i/beds.size()); beds[i]->sleepers=q; beds[i]->beds=std::max(beds[i]->beds,q); left-=q; } }
    const int hands=int(out.population*.55); for (auto& p:out.plots) if (p.gone>year && p.jobs) p.workers=std::min(p.jobs,int((long long)(p.jobs)*std::min(hands,seats)/std::max(seats,1)));
    double reach=0; for (const auto& p:out.plots) if (p.kind!=Kind::Field && p.kind!=Kind::Dock) reach=std::max(reach,std::hypot(p.x,p.z)+8);
    if (left>0 && out.population>600) { const double cell=130, each=e<Era::Driven ? 420 : e<Era::Woven ? 900 : 1500; const double R=land.radius; std::uint32_t number=0; for (int i=1;i<4000 && left>0;++i) { const double r=150+cell*.52*std::sqrt(double(i))*1.0, a=i*2.399963229728653, x=r*dmath::sin(a), z=r*dmath::cos(a); ++number; const V d=over(site.dir,R,x,z); const double y=land.high(d,30); if (land.water(d,30)>y-1 || std::fabs(land.high(over(site.dir,R,x+50,z),30)-y)>22) continue;
        bool no=false; for (int q=0;q<4 && !no;++q) { const V c=over(site.dir,R,x+(q<2 ? (q ? 46 : -46) : 0),z+(q>1 ? (q>2 ? 46 : -46) : 0)); no=land.water(c,30)>land.high(c,30)-.5; } if (e<Era::Driven) for (int q=1;q<10 && !no;++q) { const V c=over(site.dir,R,x*q/10,z*q/10); no=land.water(c,30)>land.high(c,30); }      // the other bank waits for bridges
        for (const auto& p:out.plots) if (!no && p.kind!=Kind::Field && p.gone>year) no=std::hypot(p.x-x,p.z-z)<cell*.5+4; if (no) continue; District q; q.id=numbered(l.id,512+int(number%512u),int(number/512u)); q.x=x; q.z=z; q.radius=cell*.5; q.density=std::clamp((e<Era::Driven ? .75 : 1.)*(1.1-r/9000)*std::min(1.,left/each+.2),.1,1.); q.population=std::min(left,int(each*q.density)); left-=q.population; const double c=chance(k,number,31); q.kind=c<.68 ? Kind::Home : c<.80 ? Kind::Workshop : e>=Era::Driven && r>500 ? Kind::Factory : c<.9 && r<500 ? Kind::Hall : Kind::Home; q.jobs=q.kind==Kind::Home ? q.population/5 : q.population; std::tie(q.storeys,q.below)=stacked(h.ways,h.gravityG,e<Era::Driven ? 2 : e<Era::Woven ? 4 : (e<Era::Leap ? 5 : e<Era::Ships ? 7 : e<Era::Whole ? 9 : 20)+int((e<Era::Leap ? 14 : e<Era::Ships ? 20 : e<Era::Whole ? 28 : 60)*q.density*ramp(e<Era::Whole ? 1400 : 3500,150,r))); q.built=l.founded; reach=std::max(reach,r+q.radius); out.districts.push_back(q); mark=mix(mark^q.id^std::uint64_t(q.density*16)<<40); } }
    if (left>0 && beds.empty()) for (auto& p:out.plots) if (p.kind==Kind::Hearth) { p.sleepers=left; left=0; }      // the first nights, round the fire
    if (left>0 && !beds.empty()) { beds.back()->sleepers+=left; beds.back()->beds=std::max(beds.back()->beds,beds.back()->sleepers); }
    if (!out.districts.empty()) std::erase_if(out.plots,[&](const Plot& p) { if (p.kind!=Kind::Field) return false; for (const auto& d:out.districts) if (std::hypot(p.x-d.x,p.z-d.z)<d.radius+14) return true; return false; });      // houses have taken the field
    if (reach>0) out.radius=reach;
    // Walls against raiders, while they are of use.
    const double metal=h.since[int(Era::Shaped)], since=std::max(metal+60,l.founded+80); if (year>since && year<h.since[int(Era::Driven)]+100 && out.population>450 && chance(k,55)<.6) { Wall w; w.high=(3+2*chance(k,56))*body; w.built=since; w.gone=l.ended; const int n=28; const double r=out.radius+10; for (int i=0;i<n;++i) { const double a=2*kPi*i/n, q=r*(1+.05*(chance(k,57,std::uint64_t(i))-.5)); w.way.push_back({q*dmath::sin(a),q*dmath::cos(a)}); } for (std::size_t i=0;i<out.roads.size();++i) { const auto& a=out.roads[i].way.front(); const auto& b=out.roads[i].way.back(); if ((std::hypot(a.x,a.z)<r)!=(std::hypot(b.x,b.z)<r)) w.gates.push_back(int(i)); } out.walls.push_back(std::move(w)); mark=mix(mark^0x3a11); }
    out.version=mark; return true;
}

} // namespace aiverse::genesis::nation
