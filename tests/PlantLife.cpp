// Plant life follows the planet: Earth's wind sways trees a little and grass a lot, thin air
// barely moves them, dense air bends them hard; trees take decades to grow and grass one
// season; Earth's temperate forests leaf out, flower, colour and drop their leaves in the
// right months, conifers hold snow, the rainforest stays green. Writes the reports to a file
// for mode parity.
#include "PlantLife.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace pl=aiverse::genesis::plantlife;
namespace bm=aiverse::genesis::biome;
namespace pp=aiverse::genesis::plantplan;
using pl::I;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
std::string dumped;

const pp::Plan& layer(const std::vector<pp::Plan>& f,pp::Layer l) {
    for (const auto& p:f) if (p.layer==l) return p;
    throw std::runtime_error("no layer");
}
// Year positions (0 = northern spring equinox): mid-January, mid-April, mid-July, mid-October.
constexpr I jan=785, apr=70, jul=320, oct=570;

const bm::Biome* find(const bm::Atlas& a,bm::Kind k,int hemisphere) {
    const bm::Biome* best=nullptr;
    for (const auto& b:a.biomes)
        if (b.kind==k && (hemisphere==0 || b.hemisphere==hemisphere) && (!best || b.areaPpm>best->areaPpm)) best=&b;
    return best;
}

void report(const std::string& name,const bm::Planet& p) {
    const auto atlas=bm::atlas(p);
    const auto air=pl::air(p.env);
    dumped+=name+" air "+std::to_string(air.speedMms)+" "+std::to_string(air.loadPermille)+" "+std::to_string(air.gustPeriodMs)+"\n";
    for (const auto& b:atlas.biomes) {
        const auto c=pl::calendar(b);
        dumped+=name+" biome "+std::to_string(b.id)+" "+bm::name(b.kind)+"\n";
        for (const auto& plan:b.plants) dumped+=pl::json(plan,air,c,bm::detail::local(p,b.meanMilliC,b.rainYearMm,b.fluxMean))+"\n";
    }
}

void wind() {
    bm::Planet earth;
    const auto a=pl::air(earth.env);
    CHECK(a.speedMms>3000 && a.speedMms<4000 && a.loadPermille>850 && a.loadPermille<1150);
    const auto flora=pp::flora(earth.env);
    const auto tree=pl::sway(layer(flora,pp::Layer::canopy),a);
    const auto bush=pl::sway(layer(flora,pp::Layer::shrub),a);
    const auto grass=pl::sway(layer(flora,pp::Layer::ground),a);
    const auto kelp=pl::sway(layer(flora,pp::Layer::aquatic),a);
    // A 20 m tree swings at a few tenths of a hertz, a degree or two; grass fast and far.
    CHECK(tree.frequencyMilliHz>=200 && tree.frequencyMilliHz<=600);
    CHECK(tree.swingMrad>=8 && tree.swingMrad<=60);
    CHECK(bush.frequencyMilliHz>tree.frequencyMilliHz && grass.frequencyMilliHz>bush.frequencyMilliHz);
    CHECK(grass.swingMrad>tree.swingMrad*3 && grass.swingMrad<=500);
    CHECK(tree.flutterMrad>0 && tree.gustMrad>tree.swingMrad);
    CHECK(kelp.water && kelp.swingMrad>grass.swingMrad && kelp.frequencyMilliHz<200);
    std::cout<<"earth wind "<<a.speedMms<<" mm/s load "<<a.loadPermille<<"; tree "<<tree.frequencyMilliHz<<" mHz swing "
             <<tree.swingMrad<<" mrad, grass "<<grass.frequencyMilliHz<<" mHz "<<grass.swingMrad<<" mrad, kelp "<<kelp.swingMrad<<"\n";

    // Same plans in thin and in dense air: the load, not the plan, sets the bend.
    auto thin=earth.env; thin.pressure_Pa=10000;
    auto dense=earth.env; dense.pressure_Pa=500000;
    const auto at=pl::air(thin), ad=pl::air(dense);
    CHECK(at.loadPermille<a.loadPermille/2);
    CHECK(ad.loadPermille>a.loadPermille*2);
    const auto& tp=layer(flora,pp::Layer::canopy);
    CHECK(pl::sway(tp,at).swingMrad<tree.swingMrad && pl::sway(tp,ad).swingMrad>tree.swingMrad);
    // Their own plans too: the dense planet's grass still bends more; its canopy is a stiff
    // succulent column that hardly moves.
    const auto denseFlora=pp::flora(dense);
    CHECK(pl::sway(layer(denseFlora,pp::Layer::ground),ad).leanMrad>grass.leanMrad);
    const auto& denseTop=layer(denseFlora,pp::Layer::canopy);
    if (denseTop.stem==pp::Stem::succulent) CHECK(pl::sway(denseTop,ad).swingMrad<tree.swingMrad);

    // A gust front reaches a plant downwind later, at the wind speed.
    const auto& gp=layer(flora,pp::Layer::ground);
    auto s=pl::sway(gp,a);
    s.swingMrad=0; s.flutterMrad=0;   // gust part only
    const I dx=a.speedMms*2;            // two seconds downwind (wind blows toward +x)
    for (I t=0;t<20000;t+=250) {
        const auto here=pl::bend(s,a,t,0,0,1), there=pl::bend(s,a,t+2000,dx,0,2);
        CHECK(here.downMrad==there.downMrad);
    }
    // Instances swing out of step.
    const auto g=pl::sway(gp,a);
    int differ=0;
    for (std::uint64_t k=0;k<16;++k) if (pl::bend(g,a,5000,0,0,k).downMrad!=pl::bend(g,a,5000,0,0,k+100).downMrad) ++differ;
    CHECK(differ>=12);
    // Bends stay within lean + swing + gust.
    for (I t=0;t<30000;t+=37) {
        const auto b=pl::bend(g,a,t,t*13,-t*7,std::uint64_t(t));
        CHECK(b.downMrad>=g.leanMrad-g.swingMrad && b.downMrad<=g.leanMrad+g.swingMrad+g.gustMrad);
    }
}

void growth() {
    bm::Planet earth;
    const auto flora=pp::flora(earth.env);
    const auto tree=pl::growth(layer(flora,pp::Layer::canopy),earth.env);
    const auto grass=pl::growth(layer(flora,pp::Layer::ground),earth.env);
    const auto kelp=pl::growth(layer(flora,pp::Layer::aquatic),earth.env);
    CHECK(tree.matureDays>20*365 && tree.matureDays<80*365 && tree.lifeDays>tree.matureDays*3);
    CHECK(grass.matureDays<365 && kelp.matureDays<365);
    CHECK(pl::sizePermille(tree,0)==tree.seedlingPermille && pl::sizePermille(tree,tree.matureDays)==1000);
    CHECK(pl::sizePermille(tree,tree.matureDays/2)>600);   // fast early
    I last=0;
    for (I d=0;d<=tree.matureDays;d+=tree.matureDays/50) { const I s=pl::sizePermille(tree,d); CHECK(s>=last); last=s; }
    // A spot renews itself: age wraps to a seedling and the generation counts up.
    const I day=tree.lifeDays-pl::ageDays(tree,42,0);
    CHECK(pl::ageDays(tree,42,day)==0 && pl::generation(tree,42,day)==pl::generation(tree,42,day-1)+1);
    // Poorer planets grow slower.
    auto cold=earth.env; cold.temperature_C=0; cold.light_permille=500;
    const auto& tc=layer(pp::flora(cold),pp::Layer::canopy);
    if (tc.viable) CHECK(pl::growth(tc,cold).matureDays*1000/std::max<I>(tc.heightMm,1) > tree.matureDays*1000/layer(flora,pp::Layer::canopy).heightMm);
    std::cout<<"earth growth: tree "<<tree.matureDays/365<<" y to full size, life "<<tree.lifeDays/365<<" y; grass "
             <<grass.matureDays<<" d; kelp "<<kelp.matureDays<<" d\n";
}

void seasons() {
    bm::Planet earth;
    const auto atlas=bm::atlas(earth);
    // Every biome with a frost season and broad-leaved trees drops them: bare in the coldest
    // month, full at the growth peak, autumn colour before the fall, blossom after the onset.
    int winterForests=0, dryForests=0;
    for (const auto& b:atlas.biomes) {
        const auto c=pl::calendar(b);
        for (const auto& tree:b.plants) {
            if (tree.layer!=pp::Layer::canopy || !pl::deciduous(tree,c)) continue;
            (c.winter ? winterForests : dryForests)++;
            int cold=0;
            for (int m=1;m<12;++m) if (b.tempMilliC[std::size_t(m)]<b.tempMilliC[std::size_t(cold)]) cold=m;
            const auto mid=[](int m){ return I((m*1000+500)/12); };
            const auto bare=pl::phase(tree,c,mid(c.winter ? cold : int(std::min_element(c.favour.begin(),c.favour.end())-c.favour.begin())));
            const auto full=pl::phase(tree,c,mid(c.peak));
            CHECK(bare.leafPermille<=200 && full.leafPermille==1000 && full.greenPermille==1000);
            bool autumn=false;
            I bloomBest=0, bloomAt=0;
            for (I t=0;t<1000;t+=5) {
                const auto ph=pl::phase(tree,c,t);
                if (ph.leafPermille>0 && ph.greenPermille<500 && ph.color[0]>full.color[0]) autumn=true;
                if (ph.bloomPermille>bloomBest) { bloomBest=ph.bloomPermille; bloomAt=t; }
            }
            CHECK(autumn && bloomBest>=800);
            const I after=((bloomAt*12-c.onset*1000)%12000+12000)%12000;   // thousandths of a month after the onset
            CHECK(after<=2000);
            std::cout<<bm::name(b.kind)<<" "<<b.id<<" (hemisphere "<<b.hemisphere<<(c.winter ? ", winter" : ", dry season")
                     <<"): bare in month "<<(c.winter ? cold : -1)<<", blossom "<<after<<"/1000 months after onset "<<c.onset<<"\n";
        }
    }
    CHECK(winterForests>=1 && dryForests>=1);
    // Conifers keep their needles and carry snow in winter, half a year apart between hemispheres.
    int conifers=0;
    for (const auto& b:atlas.biomes) {
        if (b.kind!=bm::Kind::needleForest) continue;
        const auto c=pl::calendar(b);
        const auto& pine=layer(b.plants,pp::Layer::canopy);
        CHECK(!pl::deciduous(pine,c) && c.winter);
        const I winter=b.hemisphere>0 ? jan : jul, summer=b.hemisphere>0 ? jul : jan;
        const auto w=pl::phase(pine,c,winter), s=pl::phase(pine,c,summer);
        CHECK(w.leafPermille==1000 && w.snowPermille>=800 && w.crownSnowPermille>=500);
        CHECK(s.snowPermille==0 && s.crownSnowPermille==0);
        CHECK(w.color[1]<s.color[1]);   // darker in winter
        ++conifers;
        std::cout<<"needleleaf forest "<<b.id<<": winter snow "<<w.snowPermille<<", on crowns "<<w.crownSnowPermille<<"\n";
    }
    CHECK(conifers>=2);
    // The rainforest is green all year with no snow.
    const auto* rain=find(atlas,bm::Kind::rainforest,0);
    CHECK(rain);
    const auto cr=pl::calendar(*rain);
    CHECK(cr.aseasonal);
    for (const auto& p:rain->plants) {
        CHECK(!pl::deciduous(p,cr) && !pl::dies_back(p,cr));
        for (I t=0;t<1000;t+=50) CHECK(pl::phase(p,cr,t).snowPermille==0);
    }
    // Grass browns where a dry or cold season stops it.
    for (const auto& b:atlas.biomes) {
        if (b.kind!=bm::Kind::savanna && b.kind!=bm::Kind::grassland) continue;
        const auto cb=pl::calendar(b);
        const auto& g=layer(b.plants,pp::Layer::ground);
        if (!pl::dies_back(g,cb)) continue;
        I lo=1000, hi=0;
        for (I t=0;t<1000;t+=20) { const I v=pl::phase(g,cb,t).greenPermille; lo=std::min(lo,v); hi=std::max(hi,v); }
        CHECK(hi==1000 && lo<500);
        std::cout<<bm::name(b.kind)<<" "<<b.id<<": grass green "<<lo<<".."<<hi<<"\n";
    }
}
}

int main(int argc,char** argv) {
    try {
        wind();
        growth();
        seasons();
        bm::Planet earth;
        report("earth",earth);
        bm::Planet thin; thin.env.pressure_Pa=20000; thin.env.temperature_C=0;
        report("thin",thin);
        bm::Planet dense; dense.env.pressure_Pa=400000; dense.env.gravity_mg=1500; dense.env.temperature_C=25;
        report("dense",dense);
        bm::Planet locked; locked.env.locked=1; locked.env.red_permille=850; locked.env.light_permille=700;
        report("locked",locked);
        if (argc>1) { std::ofstream out(argv[1],std::ios::binary); out<<dumped; }
        std::cout<<"plantlife ok\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"plantlife failed: "<<e.what()<<"\n";
        return 1;
    }
}
