// The colour of what grows follows the conditions of its world (src/Foliage.h), and the herbarium keeps to it.
#include "Foliage.h"
#include "Herbarium.h"
#include <cstdio>
using namespace aiverse::genesis;
static int bad=0;
static void check(bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAILED: %s\n",what); } }
using E=bodyplan::Environment;
static E world(int g, int p, int o, int t, int light, int red, int ocean, int rain, int co2) { E e; e.gravity_mg=g; e.pressure_Pa=p; e.oxygen_permille=o; e.temperature_C=t; e.light_permille=light; e.red_permille=red; e.ocean_permille=ocean; e.rain_mm=rain; e.carbon_ppm=co2; return e; }
static bool green(const foliage::RGB& c) { return c[1]>2*c[0] && c[1]>2*c[2]; }
static double light(const foliage::RGB& c) { return .25*c[0]+.65*c[1]+.1*c[2]; }

int main() {
    // The Earth is as it was: the same leaf as the plans of plantplan, to the last digit.
    const E earth; const auto home=foliage::leaf(earth); const auto plan=plantplan::pigment(plantplan::Leaf::broad,plantplan::Layer::canopy,plantplan::factors(earth),earth);
    check(green(home.color) && home.edgeNm==750 && home.guard==0 && home.wax==0,"the Earth is green"); for (std::size_t k=0;k<3;++k) check(std::abs(home.color[k]-double(plan[k])/1000)<1e-9,"the leaf of the Earth is that of plantplan");
    // The star: fewer photons, a longer edge.
    const auto orange=world(579,220000,220,23,857,565,450,769,1500), dwarf=world(1115,130000,180,25,993,772,500,951,2000), hot=world(864,90000,350,20,1020,440,480,860,500);
    const auto a=foliage::leaf(orange), n=foliage::leaf(dwarf), q=foliage::leaf(hot);
    check(a.edgeNm>800 && a.edgeNm<=900 && !green(a.color) && a.color[0]>a.color[1],"under an orange star bronze"); check(n.edgeNm==900 && light(n.color)<.4*light(home.color) && n.color[2]>3*n.color[0] && n.color[2]>3*n.color[1],"under a red dwarf dark, with a blue shine"); check(q.color[0]>3*q.color[1],"under a white star red");
    // The land: drought and cold redden and pale the same leaf; nothing else changed.
    E dry=earth, cold=earth; dry.rain_mm=200; cold.temperature_C=-4; const auto d=foliage::leaf(dry), c=foliage::leaf(cold);
    check(d.guard>.5 && d.wax>.05 && d.color[0]/d.color[1]>2*home.color[0]/home.color[1] && light(d.color)>light(home.color),"in drought paler and redder"); check(c.guard>.2 && c.wax==0 && c.color[0]/c.color[1]>1.5*home.color[0]/home.color[1],"in the cold redder");
    E dim=earth; dim.light_permille=600; check(foliage::leaf(dim).edgeNm>foliage::leaf(earth).edgeNm,"little light: a longer edge"); check(foliage::leaf(dim,plantplan::Layer::canopy,plantplan::Leaf::broad,true).edgeNm==750,"a given edge stays");
    // Under water the way down decides, not the drought on the shore.
    check(foliage::leaf(dry,plantplan::Layer::aquatic,plantplan::Leaf::frond).guard==0,"no drought in the sea");
    // Species differ round the colour of their planet, whatever it is.
    for (const auto& e:{orange,hot,world(690,140000,215,27,944,492,520,2600,3000)}) for (std::uint64_t seed=1;seed<=12;++seed) {
        herbarium::Input in; in.planet.env=e; in.seed=seed; in.starK=pigment::starKelvin(e.red_permille); const auto here=foliage::leaf(e).color; double sum[3]{}; int many=0;
        for (const auto& s:herbarium::make(in,16)) if (s.genome.leaf.present) { const auto& t=s.genome.leaf.top; const double l=.25*t.x+.65*t.y+.1*t.z; sum[0]+=t.x/l; sum[1]+=t.y/l; sum[2]+=t.z/l; ++many; }
        check(many>3,"plants"); check(std::abs(sum[0]/sum[1]-here[0]/here[1])<.45*here[0]/here[1]+.12,"the leaves of a planet have its colour");
    }
    std::printf("earth %.3f %.3f %.3f, orange star %.3f %.3f %.3f, red dwarf %.3f %.3f %.3f, white star %.3f %.3f %.3f, drought %.3f %.3f %.3f\n",home.color[0],home.color[1],home.color[2],a.color[0],a.color[1],a.color[2],n.color[0],n.color[1],n.color[2],q.color[0],q.color[1],q.color[2],d.color[0],d.color[1],d.color[2]);
    return bad ? 1 : 0;
}
