// The planet as a globe (src/Globe.h): the maps keep the numbers they were asked for, do not depend on
// the thread count, and look like the world they describe.
//   globe <output.txt>
#include "Globe.h"
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>

namespace gl=aiverse::genesis::globe;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": " #test); } while(false)

namespace {
std::string out;
gl::Maps make(const char* name,const gl::Input& in) {
    const auto m=gl::make(in);
    std::uint64_t hash=14695981039346656037ull;                       // heights to 4 m: the same picture in both modes
    for (const float v:m.height) hash=(hash^std::uint64_t(std::int64_t(std::floor(double(v)/4+.5))))*1099511628211ull;
    char s[256];
    std::snprintf(s,sizeof s,"%s ocean %.3f ice %.3f cloud %.3f trees %.3f low %.0f high %.0f craters %d heights %016llx",name,
        m.oceanShare,m.iceShare,m.cloudShare,m.treeShare,m.low,m.high,m.craters,static_cast<unsigned long long>(hash));
    out+=s; out+='\n'; std::printf("globe: %s\n",s);
    const auto n=std::size_t(m.w)*std::size_t(m.h);
    CHECK(m.h*2==m.w && m.height.size()==n);
    for (const auto* v:{&m.trees,&m.grass,&m.ice,&m.sand,&m.tone,&m.cloud,&m.cirrus,&m.cloudAmount,&m.cloudVeil,&m.cloudTop}) {
        CHECK(v->empty() || v->size()==n);
        for (const float x:*v) CHECK(x>=0 && x<=1);
    }
    for (const float h:m.height) CHECK(std::isfinite(h));
    return m;
}
gl::Input earth() {
    gl::Input in; in.width=512; in.seed=7;
    auto& e=in.planet.env;
    e.gravity_mg=1000; e.pressure_Pa=101325; e.oxygen_permille=210; e.temperature_C=15; e.light_permille=1000;
    e.ocean_permille=710; e.rain_mm=900; e.carbon_ppm=400;
    return in;
}
} // namespace

int main(int argc,char** argv) try {
    const auto world=make("earthlike",earth());
    CHECK(std::fabs(world.oceanShare-.71)<.02);
    CHECK(world.iceShare>.01 && world.iceShare<.25);
    CHECK(world.treeShare>.03 && world.treeShare<.29);
    CHECK(world.cloudShare>.25 && world.cloudShare<.7);
    // Clouds with a body: a layer from the dew point to the tropopause, wind of three cells.
    CHECK(world.cloudTop.size()==world.cloud.size() && world.cloudBaseM>500 && world.cloudBaseM<1500 && world.cloudTopM>9000 && world.cloudTopM<18000);
    CHECK(world.cloudWindMS>7 && world.cloudWindMS<13 && world.cloudCells==3);
    // The share of the sky is the caller's when the climate model knows it; the flat picture does not depend on it.
    const auto under=[](const gl::Maps& m) { double a=0, s=0; for (int y=0;y<m.h;++y) { const double c=std::cos((.5-(y+.5)/m.h)*3.14159265); for (int x=0;x<m.w;++x) { a+=c; if (m.cloudAmount[std::size_t(y*m.w+x)]>.2f) s+=c; } } return s/a; };
    auto dull=earth(); dull.cloudCover=.35; auto wet=earth(); wet.cloudCover=.60;
    const auto few=gl::make(dull), many=gl::make(wet);
    CHECK(std::abs(under(few)-.35)<.02 && std::abs(under(many)-.60)<.02 && few.cloud==world.cloud);
    // Under a stronger pull the same air makes a thinner layer.
    auto heavy=earth(); heavy.planet.env.gravity_mg=1600;
    CHECK(gl::make(heavy).cloudTopM<world.cloudTopM);
    // A sea frozen for good is a crust of ice: low ground without a shore, few craters, under air as well.
    auto frozen=earth(); frozen.liquidWater=false; frozen.planet.env.temperature_C=-120; frozen.planet.env.ocean_permille=900; frozen.planet.env.rain_mm=0; frozen.planet.env.pressure_Pa=46000;
    const auto shell=make("shell",frozen);
    CHECK(shell.shell && !world.shell && shell.oceanShare==0 && shell.high-shell.low<6000 && shell.craters<400);
    // A locked planet has its clouds under the star and one jet.
    auto locked=earth(); locked.planet.env.locked=1;
    const auto eye=make("locked",locked);
    CHECK(eye.cloudCells==0 && eye.cloudAmount[std::size_t((eye.h/2)*eye.w+eye.w/2)]>eye.cloudAmount[std::size_t((eye.h/2)*eye.w)]);
    CHECK(world.high>2500 && world.high<12000 && world.low<-3000 && world.plates);
    // Poles are colder than the equator, and the tropics carry more forest than the poles.
    const auto row=[&](const std::vector<float>& v,double latitude) { double a=0; const int y=int((90-latitude)/180*world.h); for (int x=0;x<world.w;++x) a+=v[std::size_t(y*world.w+x)]; return a/world.w; };
    CHECK(row(world.temperature,2)>row(world.temperature,80)+15);
    CHECK(row(world.trees,2)>row(world.trees,85));

    // The same request gives the same planet; another seed another one.
    CHECK(gl::make(earth()).height==world.height);
    auto other=earth(); other.seed=8;
    CHECK(gl::make(other).height!=world.height);

    // What a maker of planets may pose: mountains, craters, volcanoes; 1 changes nothing.
    auto same=earth(); same.rise=same.cratering=same.volcanoes=1;
    CHECK(gl::make(same).height==world.height);
    auto tall=earth(); tall.rise=2; auto flat=earth(); flat.rise=.3;
    CHECK(gl::make(tall).high>world.high*1.4 && gl::make(flat).high<world.high*.6);
    CHECK(std::fabs(gl::make(tall).oceanShare-world.oceanShare)<.01);
    auto bare=earth(); bare.liquidWater=false; bare.plants=bare.landPlants=false; bare.waterOceans=0; bare.planet.env.pressure_Pa=600; bare.planet.env.ocean_permille=bare.planet.env.rain_mm=0;
    const auto dryland=gl::make(bare); auto pocked=bare, smooth=bare, fiery=bare; pocked.cratering=2.5; smooth.cratering=0; fiery.volcanoes=4;
    CHECK(dryland.craters>100 && gl::make(pocked).craters>dryland.craters*2 && gl::make(smooth).craters==0 && gl::make(fiery).craters<dryland.craters);

    // Measured heights stay as measured.
    auto measured=earth(); measured.relief.resize(std::size_t(measured.width)*std::size_t(measured.width/2));
    for (std::size_t i=0;i<measured.relief.size();++i) measured.relief[i]=(i%512)<256 ? -3000.f : 500.f;
    const auto kept=make("measured",measured);
    CHECK(kept.height==measured.relief);
    CHECK(std::fabs(kept.oceanShare-.5)<.01);

    // A small world of thin air: no sea, no plants, no clouds, craters instead.
    auto mars=earth(); auto& e=mars.planet.env;
    e.gravity_mg=379; e.pressure_Pa=610; e.oxygen_permille=1; e.temperature_C=-63; e.light_permille=430; e.ocean_permille=0; e.rain_mm=0; e.carbon_ppm=950000;
    mars.radiusKm=3390; mars.waterOceans=.01; mars.plants=false; mars.landPlants=false; mars.liquidWater=false;
    const auto red=make("marslike",mars);
    CHECK(red.oceanShare==0 && red.treeShare==0 && red.cloudShare<.01 && red.craters>100 && red.iceShare<.2);

    // Under a deep envelope there is no ground.
    auto deep=earth(); deep.rocky=false; deep.plants=false; deep.landPlants=false; deep.liquidWater=false; deep.planet.env.ocean_permille=0;
    const auto gas=make("envelope",deep);
    CHECK(gas.low==0 && gas.high==0 && gas.craters==0);

    if (argc>1) std::ofstream(argv[1],std::ios::binary)<<out;
    return 0;
} catch(const std::exception& e) { std::fprintf(stderr,"globe: %s\n",e.what()); return 1; }
