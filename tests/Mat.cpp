// Who needs a living cover on the ground and who does not (src/Mat.h), and how it lies once it is there.
#include "../src/Mat.h"
#include <cstdio>
#include <queue>
using namespace aiverse::genesis;
static int bad=0; static void want(bool ok, const char* what) { if (!ok) { std::fprintf(stderr,"mat: %s\n",what); ++bad; } }
static mat::Place place(double warmC, double rainMm, double g=1) { mat::Place p; p.ground.gravityG=g; p.ground.warmC=p.ground.homeC=warmC; p.ground.rainMm=rainMm; p.ground.grass=.7*nation::Ground::ramp(150,900,rainMm); p.ground.trees=.5*nation::Ground::ramp(600,1400,rainMm); p.ground.of(); return p; }
int main() {
    const auto at=[](const mat::Verdict& v, mat::Gain g) { return v.hours[std::size_t(g)]; };
    // The Earth is the one planet where the answer is known: people keep gardens, ants of one mother keep a bed of fungus.
    mat::Folk man; const auto earth=mat::judge(man,place(15,900)); want(!earth.any,"people of the Earth have no such cover"); want(earth.why==mat::Why::Shared,"and that is because everybody feeds only what is theirs");
    auto hive=man; hive.whole=true; hive.people=hive.band=1e5; const auto one=mat::judge(hive,place(22,950)); want(one.any && one.why==mat::Why::Food,"a town that is one house of one mother feeds itself so"); want(at(one,mat::Gain::Shared)==0,"nobody eats what another one fed there");
    { auto houses=hive; houses.band=2000; const auto many=mat::judge(houses,place(22,950)); want(at(many,mat::Gain::Shared)<0 && many.net<one.net,"many such houses in one town are strangers to one another"); }
    auto slug=man; slug.moves=mat::Moves::Crawls; slug.kg=240; slug.foodW=270; slug.loadKg=60; slug.walkMps=.6; const auto crawls=mat::judge(slug,place(25,900)); want(crawls.any && at(crawls,mat::Gain::Drag)>50,"who drags a belly saves strength on slime"); 
    auto tree=man; tree.moves=mat::Moves::Stays; tree.kg=1400; tree.foodW=1000; const auto stays=mat::judge(tree,place(23,900)); want(stays.any && stays.why==mat::Why::Drink,"who never leaves its place drinks through it");
    want(!mat::judge(hive,place(22,40)).any && mat::judge(hive,place(22,40)).why==mat::Why::Dry,"none in a desert"); want(mat::judge(hive,place(-20,300)).why==mat::Why::Cold,"none in the frost"); want(mat::judge(hive,place(60,900)).why==mat::Why::Hot,"none where it cooks");
    { auto p=place(22,950); p.ground.oxygenPermille=0; want(mat::judge(hive,p).why==mat::Why::NoAir,"none without oxygen"); auto f=man; f.moves=mat::Moves::Floats; want(mat::judge(f,place(15,900)).why==mat::Why::NoGround,"none for who never comes down"); }
    want(mat::detail::haste(30)>mat::detail::haste(20)*1.8 && mat::detail::haste(30)<mat::detail::haste(20)*2.2 && mat::detail::haste(-5)==0 && mat::detail::haste(55)==0,"ten degrees double its haste, frost and heat stop it");

    // Eight houses on a slope down to water, a way between them.
    std::vector<mat::Mouth> mouths; for (int i=0;i<8;++i) mouths.push_back({40*std::cos(i*.785),40*std::sin(i*.785),30}); mat::Ground g; g.high=[](double x, double y) { return 6+x*.03+2*mat::detail::noise(x/50,y/50,3); }; g.dry=[](double x, double) { return x>-90; }; g.way=[](double, double y) { return std::fabs(y)-2; };
    const auto young=mat::grow(one,85,mouths,g,10,900,5), old=mat::grow(one,85,mouths,g,60,900,5), again=mat::grow(one,85,mouths,g,60,900,5); want(!young.empty() && !old.empty() && old.map==again.map,"the same numbers grow the same cover");
    want(old.coverM2>young.coverM2*1.3 && old.reachM>young.reachM,"it spreads with the years"); want(old.veins>20,"it has veins"); want(old.veinM>.02 && old.veinM<=.6 && old.deepM>=.01 && old.deepM<=.3,"it is as thick as a hand, not as a house");
    const auto thick=[&](double x, double y) { const auto* p=mat::Bed::at(old.map,old.half,x,y); return p ? int(p[0]) : -1; }; want(thick(40,12)>120,"thick at the houses"); want(thick(20,0)==0 && thick(-20,0)==0,"none on the trodden way"); int wet=0, edge=0; for (int j=0;j<mat::kSide;++j) for (int i=0;i<mat::kSide;++i) { const int t=old.map[(std::size_t(j)*mat::kSide+std::size_t(i))*4]; const double x=((i+.5)/mat::kSide*2-1)*old.half; if (x<-100 && t>20) ++wet; if (i<4 || j<4 || i>=mat::kSide-4 || j>=mat::kSide-4) edge=std::max(edge,t); } want(wet==0,"none in the water"); want(edge<14,"it ends before its map does");
    want(mat::grow(earth,110,mouths,g,60,900,5).empty(),"no cover, no map");
    if (!bad) std::printf("mat: all is well; a hive: %.0f hours a year for each, %.0f %% of its food, %.1f m a year at the edge; %d veins, the widest %.0f mm\n",one.net,one.share*100,one.frontM,old.veins,old.veinM*1000);
    return bad!=0;
}
