// Plant life follows the planet: Earth's wind sways trees a little and grass a lot, thin air
// barely moves them, dense air bends them hard; trees take decades to grow and grass one
// season; Earth's temperate forests leaf out, flower, colour and drop their leaves in the
// right months, conifers hold snow, the rainforest stays green. Writes the reports to a file
// for mode parity.
#include "PlantLife.h"
#include "PlantLifeTerra.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace pl=aiverse::genesis::plantlife;
namespace bm=aiverse::genesis::biome;
namespace pp=aiverse::genesis::plantplan;
namespace pt=aiverse::genesis::plantlife::terra;
namespace tw=aiverse::terraweave;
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
    // Dense air blows slower ((flux/density)^1/3), so the load grows as density^1/3.
    CHECK(ad.loadPermille>a.loadPermille*3/2);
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
        CHECK(w.iceMm>=100 && w.iceMm<=1500 && s.iceMm==0);   // lakes freeze over, and open again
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
        for (I t=0;t<1000;t+=50) CHECK(pl::phase(p,cr,t).snowPermille==0 && pl::phase(p,cr,t).iceMm==0);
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

// The same numbers as Terra's own plain structs (ForestWindState, CanopyPhenology, GrassSpecies).
void terra() {
    bm::Planet earth;
    const auto a=pl::air(earth.env);
    const auto flora=pp::flora(earth.env);
    const auto& tree=layer(flora,pp::Layer::canopy);
    const auto w=pt::forestWind(a,tree,30);
    // Earth's west wind blows east (+x) at 3.5 m/s.
    CHECK(w.xCmPerSec==350 && w.zCmPerSec==0 && w.gustPermille==400);
    // One sway cycle at the crown's 0.32 Hz: about 94 ticks at 30 per second.
    CHECK(w.cycleTicks>=85 && w.cycleTicks<=100);
    // Terra's root lean at the mean wind: the plan's steady lean, within Terra's 3 degree cap
    // at 50 m/s (0.21 degrees at Earth's 3.5 m/s).
    const auto s=pl::sway(tree,a);
    const I want=std::min<I>(s.leanMrad*57296/1000,3000*350/5000);
    const I got=I(w.maxLeanMilliDegrees)*350/5000;
    CHECK(std::llabs(got-want)<=2);
    // The swing goes to the GPU rig: about 0.16 m of crown tip per m/s.
    const I rig=pt::windScaleMicroMetresPerMps(tree,a);
    CHECK(rig>=120000 && rig<=200000);
    CHECK(pt::windScaleMicroMetresPerMps(tree,pl::air([&]{ auto e=earth.env; e.pressure_Pa=10000; return e; }()))<rig);
    // Terra's own sway from it stays within lean +- gust share, trees out of step.
    I lo=1<<30, hi=-(1<<30);
    for (std::uint64_t t=0;t<w.cycleTicks;++t) { const auto l=tw::forestTreeLean(w,t,7); lo=std::min<I>(lo,l.towardX); hi=std::max<I>(hi,l.towardX); CHECK(l.towardZ==0); }
    CHECK(lo>0 && hi>lo && hi<=got*15/10+1);
    CHECK(tw::forestTreeLean(w,10,1)!=tw::forestTreeLean(w,10,2));
    // Thin air: the same tree leans less; a stiff cactus flexes little in its branches.
    auto thin=earth.env; thin.pressure_Pa=10000;
    const auto at=pl::air(thin);
    // Thin air blows faster but loads less (density^1/3): the steady lean is smaller.
    CHECK(pl::sway(tree,at).leanMrad<pl::sway(tree,a).leanMrad);
    auto dense=earth.env; dense.pressure_Pa=500000;
    const auto& top=layer(pp::flora(dense),pp::Layer::canopy);
    if (top.stem==pp::Stem::succulent) CHECK(pt::forestWind(pl::air(dense),top,30).branchFlexPermille<=100);
    std::cout<<"terra wind: "<<w.xCmPerSec<<" cm/s, cycle "<<w.cycleTicks<<" ticks, maxLean "<<w.maxLeanMilliDegrees<<" mdeg, rig "<<rig<<" um per m/s\n";

    // Seasons of a winter-deciduous biome as Terra phenology and meadow grass.
    const auto atlas=bm::atlas(earth);
    int checked=0;
    for (const auto& b:atlas.biomes) {
        const auto c=pl::calendar(b);
        const pp::Plan* broad=nullptr;
        for (const auto& p:b.plants) if (p.layer==pp::Layer::canopy && pl::deciduous(p,c) && c.winter) broad=&p;
        if (!broad) continue;
        CHECK(pt::canopyHabit(*broad,c)==tw::CanopyHabit::Deciduous);
        const auto& ground=layer(b.plants,pp::Layer::ground);
        I bareCover=1000, fullCover=0, maxRed=0, minGreen=2000;
        bool summerExact=false, dryGrass=false;
        for (I t=0;t<1000;t+=10) {
            const auto ph=pl::phase(*broad,c,t);
            const auto cp=pt::canopyPhenology(*broad,ph);
            tw::validateCanopyPhenology(cp);
            bareCover=std::min<I>(bareCover,cp.broadleafCoverPermille);
            fullCover=std::max<I>(fullCover,cp.broadleafCoverPermille);
            if (ph.leafPermille==1000 && ph.greenPermille==1000 && ph.bloomPermille==0 && ph.crownSnowPermille==0)
                summerExact=summerExact || (cp.tintRPermille==1000 && cp.tintGPermille==1000 && cp.tintBPermille==1000);
            if (ph.leafPermille>0 && ph.greenPermille<300) { maxRed=std::max<I>(maxRed,cp.tintRPermille); minGreen=std::min<I>(minGreen,cp.tintGPermille); }
            tw::GrassSpecies g;
            g.head=tw::GrassHead::Panicle; g.headPermille=260;
            const auto gp=pl::phase(ground,c,t);
            pt::seasonGrass(g,ground,gp,a);
            CHECK(g.flexPermille>=900 && g.flexPermille<=1100);
            if (gp.greenPermille<200) { dryGrass=dryGrass || g.dryPermille>=800; CHECK(g.headPermille<=60); }
            dumped+="terra "+std::to_string(b.id)+" "+std::to_string(t)+" "+std::to_string(cp.broadleafCoverPermille)+" "+
                std::to_string(cp.tintRPermille)+" "+std::to_string(cp.tintGPermille)+" "+std::to_string(cp.tintBPermille)+" "+
                std::to_string(g.dryPermille)+" "+std::to_string(g.headPermille)+"\n";
        }
        CHECK(bareCover==0 && fullCover==1000 && summerExact);
        CHECK(maxRed>1300 && minGreen<1000);   // autumn: redder, less green than summer
        if (pl::dies_back(ground,c)) CHECK(dryGrass);
        std::cout<<"terra phenology "<<bm::name(b.kind)<<" "<<b.id<<": cover 0..1000, autumn tint R "<<maxRed<<" G "<<minGreen<<"\n";
        ++checked;
    }
    CHECK(checked>=1);
    // Conifers are evergreen for Terra.
    for (const auto& b:atlas.biomes) if (b.kind==bm::Kind::needleForest)
        CHECK(pt::canopyHabit(layer(b.plants,pp::Layer::canopy),pl::calendar(b))==tw::CanopyHabit::Evergreen);
}

// What genesis_wild asks for: a stand's count and size from biomass, the wind of the weather, one
// plan's bend, colour, size and leaf fall as Terra's plain states.
void standing() {
    // The volume that stands (count x size^3) is the biomass, within rounding, up to the capacity.
    pl::Stand last{0,0};
    for (I b=0;b<=pl::standMaxBiomass;b+=1) {
        const auto s=pl::stand(b);
        CHECK(s.countPermille>=0 && s.countPermille<=1000 && s.sizePermille<=pl::standMaxSize);
        CHECK(s.countPermille>=last.countPermille && s.sizePermille>=last.sizePermille-12);   // integer roots step a little
        if (b>=50) {
            const I volume=s.countPermille*s.sizePermille/1000*s.sizePermille/1000*s.sizePermille/1000;
            CHECK(std::llabs(volume-b)<=b*4/100+6);
        }
        if (b%50==0) dumped+="stand "+std::to_string(b)+" "+std::to_string(s.countPermille)+" "+std::to_string(s.sizePermille)+"\n";
        last=s;
    }
    CHECK(pl::stand(1000).countPermille==1000 && pl::stand(1000).sizePermille==1000);
    CHECK(pl::stand(0).countPermille==0 && pl::stand(-5).countPermille==0 && pl::stand(9999).sizePermille>=1180);

    bm::Planet earth;
    const auto calm=pl::air(earth.env);
    const auto flora=pp::flora(earth.env);
    const auto& tree=layer(flora,pp::Layer::canopy);
    // Weather's wind: load grows with the square of the speed; "from the west" blows east.
    const auto same=pl::blowing(calm,3500,2700), storm=pl::blowing(calm,14000,1800);
    CHECK(std::llabs(same.loadPermille-calm.loadPermille)<=calm.loadPermille/8 && same.directionTenths==900);
    CHECK(storm.loadPermille>=same.loadPermille*15 && storm.loadPermille<=same.loadPermille*17 && storm.directionTenths==0 && storm.gustPeriodMs<same.gustPeriodMs);
    I before=0;
    for (I v:{0,1000,3500,8000,15000,30000,60000}) for (bool rigged:{true,false}) {
        const auto a=pl::blowing(calm,v,2700);
        const auto w=pt::plantWind(a,tree,120,rigged);
        tw::validateForestWind(w);
        CHECK(w.xCmPerSec>0 && w.zCmPerSec==0);   // never still: Terra swaps shaders when the wind stops
        if (rigged) { CHECK(w.xCmPerSec>=before); before=w.xCmPerSec; }
        dumped+="blow "+std::to_string(v)+" "+std::to_string(rigged)+" "+std::to_string(w.xCmPerSec)+" "+std::to_string(w.cycleTicks)+"\n";
    }
    // Rigged: the vector x 0.07 m per m/s x the twig's 2.2 levels is the tip's bend, lean + swing.
    const auto sw=pl::sway(tree,calm);
    const auto w=pt::plantWind(calm,tree,120,true);
    const I tip=tree.heightMm*(sw.leanMrad+sw.swingMrad)/1000, drawn=I(w.xCmPerSec)*10*7/100*22/10;
    CHECK(sw.leanMrad+sw.swingMrad<=50 && std::llabs(tip-drawn)<=tip/20);
    // In a storm no tree is dragged further than 90 mrad of its height.
    CHECK(pt::plantWind(storm,tree,120,true).zCmPerSec<0);   // blows north
    CHECK(-I(pt::plantWind(storm,tree,120,true).zCmPerSec)*10*7/100*22/10<=tree.heightMm*90/1000);

    // The month's colour itself, over leaves authored grey: summer, autumn and snow all fit.
    const auto atlas=bm::atlas(earth);
    int fallen=0;
    for (const auto& b:atlas.biomes) {
        const auto c=pl::calendar(b);
        if (!c.winter || !pl::deciduous(tree,c)) continue;
        for (I t=0;t<1000;t+=5) {
            const auto ph=pl::phase(tree,c,t);
            const auto tint=pt::foliageTint(tree,ph,600);
            const auto want=pt::crownColor(tree,ph);
            CHECK(tint.broadleafCoverPermille==1000 && tint.evergreenCoverPermille==1000);
            CHECK(std::llabs(I(tint.tintRPermille)*600/1000-want[0])<=1 && std::llabs(I(tint.tintGPermille)*600/1000-want[1])<=1);
            // Leaf fall tree by tree matches the stand's share, and a bare tree stays bare as it goes on.
            int bare=0;
            for (std::uint64_t k=0;k<2000;++k) bare+=pt::bare(ph,k*977+5) ? 1 : 0;
            CHECK(std::llabs(I(bare)*1000/2000-(1000-ph.leafPermille))<=40);
            if (ph.leafPermille==0) ++fallen;
            if (t%50==0) dumped+="tint "+std::to_string(b.id)+" "+std::to_string(t)+" "+std::to_string(tint.tintRPermille)+" "+std::to_string(tint.tintGPermille)+" "+std::to_string(tint.tintBPermille)+" "+std::to_string(bare)+"\n";
        }
        break;
    }
    CHECK(fallen>10);

    // Terra reads the size back as asked (never below a quarter); a bare plant keeps its size.
    for (I size=0;size<=1000;size+=25) for (bool bare:{false,true}) {
        const auto look=tw::plantAppearance(pt::plantState(size,bare));
        CHECK(std::llabs(I(look.sizePermille)-std::max<I>(size,250))<=1);
        CHECK(bare ? look.foliagePermille==0 : look.foliagePermille>0);
    }
}

int main(int argc,char** argv) {
    try {
        wind();
        growth();
        seasons();
        terra();
        standing();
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
