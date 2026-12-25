// The planet's sky follows its air and its star: Earth's sky is Rayleigh-blue under a white
// Sun; a red dwarf's light is orange-red; dense air scatters more over a taller column, thin
// air barely scatters; heavy CO2 scatters more per molecule and lies lower; low gravity makes
// a tall atmosphere; a dry, low-gravity desert world fills its haze with orange dust; a warm
// ocean world with water haze. Writes the reports to a file for mode parity.
#include "Sky.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace sk=aiverse::genesis::sky;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

int main(int argc,char** argv) {
    try {
        std::string dumped;
        auto run=[&](const char* name,const sk::Environment& e) {
            const auto a=sk::air(e);
            dumped+=std::string(name)+" "+sk::json(a)+"\n";
            return a;
        };
        sk::Environment earthEnv;
        earthEnv.rain_mm=900;
        const auto earth=run("earth",earthEnv);
        CHECK(earth.starK>5700 && earth.starK<5850);
        for (auto c:earth.star) CHECK(c>980 && c<1020);
        CHECK(earth.crossPermille>990 && earth.crossPermille<1010);
        CHECK(earth.molarMg>28800 && earth.molarMg<29100);
        CHECK(earth.rayleighPermille>980 && earth.rayleighPermille<1020);
        CHECK(earth.rayleighHeightM>7900 && earth.rayleighHeightM<8100);
        CHECK(earth.columnPermille>960 && earth.columnPermille<1040);
        CHECK(earth.vapourPermille>950 && earth.vapourPermille<1050);
        CHECK(earth.dustPermille<150);
        CHECK(earth.miePermille>900 && earth.miePermille<1200);
        CHECK(earth.mieTint[2]>880);
        CHECK(earth.hazeMicroPerM>90 && earth.hazeMicroPerM<160);
        CHECK(earth.planetRadiusKm==6360);

        auto redEnv=earthEnv; redEnv.red_permille=880;
        const auto red=run("redStar",redEnv);
        CHECK(red.starK>2200 && red.starK<2600);
        CHECK(red.star[0]>1700 && red.star[2]<300);
        auto blueEnv=earthEnv; blueEnv.red_permille=300;
        const auto blue=run("blueStar",blueEnv);
        CHECK(blue.starK>13000 && blue.star[2]>1700 && blue.star[0]<800);
        CHECK(red.columnPermille==earth.columnPermille);   // the star does not change the air

        auto denseEnv=earthEnv; denseEnv.pressure_Pa=500000;
        const auto dense=run("dense5bar",denseEnv);
        CHECK(dense.rayleighPermille>4800 && dense.columnPermille>4800);
        CHECK(dense.hazeMicroPerM*10>18*earth.hazeMicroPerM);
        auto thinEnv=earthEnv; thinEnv.pressure_Pa=30000;
        const auto thin=run("thin0.3bar",thinEnv);
        CHECK(thin.columnPermille<320 && thin.miePermille<earth.miePermille);

        auto co2Env=earthEnv; co2Env.carbon_ppm=950000; co2Env.oxygen_permille=0;
        const auto co2=run("co2",co2Env);
        CHECK(co2.crossPermille>2300 && co2.molarMg>42000);
        CHECK(co2.rayleighHeightM<6000);

        auto lowEnv=earthEnv; lowEnv.gravity_mg=400;
        const auto low=run("lowGravity",lowEnv);
        CHECK(low.rayleighHeightM>19000 && low.planetRadiusKm<3000);
        CHECK(low.columnPermille>2*earth.columnPermille);
        auto heavyEnv=earthEnv; heavyEnv.gravity_mg=2000;
        const auto heavy=run("superEarth",heavyEnv);
        CHECK(heavy.rayleighHeightM<4100 && heavy.columnPermille<550);

        auto desertEnv=earthEnv; desertEnv.rain_mm=60; desertEnv.ocean_permille=150;
        desertEnv.gravity_mg=380; desertEnv.temperature_C=5;
        const auto desert=run("dustWorld",desertEnv);
        CHECK(desert.dustPermille>700);
        CHECK(desert.mieTint[0]==1000 && desert.mieTint[2]<700 && desert.mieTint[1]>desert.mieTint[2]);
        CHECK(desert.miePermille>earth.miePermille);

        auto wetEnv=earthEnv; wetEnv.ocean_permille=970; wetEnv.rain_mm=1750; wetEnv.temperature_C=28;
        const auto wet=run("warmOcean",wetEnv);
        CHECK(wet.vapourPermille>2*earth.vapourPermille && wet.dustPermille==0);
        CHECK(wet.miePermille>earth.miePermille && wet.mieTint[2]==1000);

        auto coldEnv=earthEnv; coldEnv.temperature_C=-40;
        const auto cold=run("frozen",coldEnv);
        CHECK(cold.vapourPermille<100 && cold.rayleighHeightM<7000);

        // Monotonic star colour: redder share, warmer colour.
        sk::I lastK=1000000;
        for (sk::I r=240;r<=960;r+=10) {
            const sk::I k=sk::starKelvin(r);
            CHECK(k<=lastK);
            lastK=k;
        }
        std::cout<<dumped;
        if (argc>1) std::ofstream(argv[1])<<dumped;
        std::cout<<"sky ok\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"sky check failed: "<<e.what()<<"\n";
        return 1;
    }
}
