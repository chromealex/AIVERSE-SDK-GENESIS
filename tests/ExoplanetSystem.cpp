// Several stars and moons (src/ExoplanetSystem.h, keys `companions` and `host`
// of `exoplanet`) against measured systems: the known circumbinary planets keep
// their orbits and get their published light, the moons of the Solar System
// stay where they are, Io is heated and eclipsed as measured. Writes the replies
// for mode parity.
#include "ExoplanetReply.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace aiverse;
namespace ex=aiverse::genesis::exoplanet;
namespace o=ex::orbits;
using V=plugins::json::Value;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::to_string(__LINE__)+": " #test); } while(false)

namespace {
std::string dumped;
V ask(const std::string& args,bool expected=true) {
    plugins::Result result;
    plugins::call("genesis","exoplanet",args,[&](const plugins::Result& r) { result=r; });
    plugins::pump();
    if (result.ok!=expected) std::cerr<<args<<" -> "<<result.error<<"\n";
    CHECK(result.ok==expected);
    dumped+=args+"\n"+(expected ? result.data : result.error)+"\n";
    return plugins::json::parseOr(result.data);
}
bool near(double a,double b,double tolerance) { return std::fabs(a-b)<=tolerance; }
bool has(const V& r,const char* key) { return r.find("derived")->find(key)!=nullptr; }
double got(const V& r,const char* key) { const V* q=r.find("derived")->find(key); CHECK(q!=nullptr); return q->find("value")->num(); }
bool says(const V& r,const char* text) {
    for (const auto& n : r.find("notes")->arr) if (n.str().find(text)!=std::string::npos) return true;
    return false;
}
std::string stage(const V& r) { return r.find("verdict")->find("stage")->str(); }
bool lasts(const V& r) { return r.find("verdict")->find("orbitStable")==nullptr; }

// Planets round two stars (masses, the pair's orbit, the planet's): Doyle et al. 2011,
// Welsh et al. 2012, Orosz et al. 2012, Kostov et al. 2014-2020, Welsh et al. 2015.
void known() {
    struct Row { const char* name; double m1,m2,ab,eb,ap; };
    const Row rows[]={{"Kepler-16 b",.6897,.20255,.22431,.15944,.7048},{"Kepler-34 b",1.0479,1.0208,.22882,.52087,1.0896},
        {"Kepler-35 b",.8877,.8094,.17617,.1421,.60347},{"Kepler-38 b",.949,.249,.1469,.1032,.4644},{"Kepler-47 b",.957,.342,.08145,.0288,.2877},
        {"Kepler-413 b",.82,.5423,.10148,.0365,.3553},{"Kepler-453 b",.944,.1951,.18539,.0524,.7903},{"Kepler-1647 b",1.2207,.9678,.1276,.1602,2.7205}};
    for (const auto& r : rows) {
        std::vector<o::Body> v{{r.m1},{r.m2,r.ab,r.eb}};
        const double M=o::centralMass(v,r.ap);
        const auto room=o::room(v,r.ap,M);
        if (!(room.around && room.ratio>1)) throw std::runtime_error(std::string("unstable: ")+r.name);
        // Published: the period of Kepler-16 b is 14 % over the critical one, Kepler-38's critical period is 81 days.
        const double period=o::periodDays(room.criticalAU,M);
        if (r.m1==.6897) CHECK(near(std::pow(room.ratio,1.5),1.14,0.005) && near(room.criticalAU,0.646,0.001));
        if (r.m1==.949) CHECK(near(period,81,1));
    }
    // A planet of alpha Centauri A lasts to ~2.8 AU (Wiegert & Holman 1997: 2.7-3 in the plane).
    std::vector<o::Body> cen{{1.079},{0.909,23.3,0.5195}};
    const double M=o::centralMass(cen,1);
    CHECK(near(o::room(cen,1,M).criticalAU,2.74,0.1) && near(M,1.079,1e-12));
}

// The mean of 1/r^2 against a direct average over both orbits.
void light() {
    for (double ab : {0.1,0.2,0.4}) for (double mu : {0.1,0.3,0.5}) {
        std::vector<o::Body> v{{1-mu},{mu,ab,0}};
        o::centralMass(v,1); o::weigh(v,1);
        double s0=0, s1=0;
        const int n=3600;
        for (int i=0;i<n;++i) {
            const double c=std::cos(2*o::pi*(i+0.5)/n), x=ab*mu, y=ab*(1-mu);
            s0+=1/(1+x*x+2*x*c); s1+=1/(1+y*y-2*y*c);
        }
        CHECK(near(v[0].weight,s0/n,1e-6) && near(v[1].weight,s1/n,1e-6));
    }
    std::vector<o::Body> v{{1},{1,5,0}};
    o::centralMass(v,1); o::weigh(v,1);
    double s=0;
    const int n=3600;
    for (int i=0;i<n;++i) s+=1/(1+25-10*std::cos(2*o::pi*(i+0.5)/n));
    CHECK(near(v[1].weight,s/n,1e-6));
}

const char* const kepler16=R"("starMassSun":0.6897,"starRadiusSun":0.6489,"starTemperatureK":4450,"companions":[{"starMassSun":0.20255,"starRadiusSun":0.22623,"starTemperatureK":3311,"semiMajorAU":0.22431,"eccentricity":0.15944}])";
void planets() {
    // The own three-body trajectory of Kepler-16 (docs/multiple.md): mean radius 0.694 AU, extremes
    // 0.654-0.734, mean light 438.5 W/m2, brightest 557; its faintest moment is an eclipse of the stars.
    auto r=ask(std::string("{")+kepler16+R"(,"semiMajorAU":0.6944,"eccentricity":0.0577,"massEarth":1})");
    CHECK(near(got(r,"fluxEarth")*1361.16/438.47,1,0.01));
    CHECK(near(got(r,"fluxBrightestEarth")*1361.16/557.2,1,0.05));
    CHECK(near(got(r,"otherStarsFluxEarth")*1361.16/16.65,1,0.03));
    CHECK(lasts(r) && says(r,"within 10 %"));
    CHECK(r.find("stars")->arr.size()==2 && r.find("stars")->arr[1].find("planetCirclesIt")->b);

    // Kepler-1647 b: in the conservative zone at every moment of its orbit (Kostov et al. 2016); ~1100 days.
    r=ask(R"({"starMassSun":1.2207,"starRadiusSun":1.7903,"starTemperatureK":6210,"ageGyr":4.4,"semiMajorAU":2.7205,"eccentricity":0.0581,"massEarth":483,"radiusEarth":11.87,
        "companions":[{"starMassSun":0.9678,"starRadiusSun":0.9663,"starTemperatureK":5770,"semiMajorAU":0.1276,"eccentricity":0.1602}]})");
    CHECK(near(got(r,"periodDays"),1107.6,8) && near(got(r,"fluxEarth"),0.71,0.03));
    CHECK(r.find("zone")->find("always")->str()=="conservative" && lasts(r));

    // Kepler-47 c: 303 days, 0.87-0.9 of Earth's sunlight that hardly swings (Orosz et al. 2012).
    r=ask(R"({"starMassSun":0.957,"starRadiusSun":0.936,"starTemperatureK":5636,"starLuminositySun":0.84,"periodDays":303.2,"eccentricity":0,"massEarth":3.17,"radiusEarth":4.65,
        "companions":[{"starMassSun":0.342,"starRadiusSun":0.338,"starTemperatureK":3357,"periodDays":7.448,"eccentricity":0.023}]})");
    CHECK(near(got(r,"semiMajorAU"),0.964,0.01) && near(r.find("stars")->arr[1].find("semiMajorAU")->num(),0.0815,0.001));
    CHECK(near(got(r,"fluxEarth"),0.9,0.04) && near((got(r,"fluxBrightestEarth")-got(r,"fluxFaintestEarth"))/got(r,"fluxEarth"),0.09,0.02));
    CHECK(says(r,"held by tides"));

    // An Earth round two stars of half the Sun's light each has the Earth's climate; a tight pair keeps its X-rays up.
    const std::string earth=R"("ageGyr":4.57,"semiMajorAU":1,"massEarth":1,"radiusEarth":1)";
    const auto sun=ask(R"({"starTemperatureK":5772,"starLuminositySun":1,"starMassSun":1,)"+earth+"}");
    const auto pair=ask(R"({"starTemperatureK":5772,"starLuminositySun":0.5,"starMassSun":1,)"+earth+
        R"(,"companions":[{"starTemperatureK":5772,"starLuminositySun":0.5,"starMassSun":1,"semiMajorAU":0.2}]})");
    CHECK(!has(sun,"otherStarsFluxEarth") && sun.find("stars")==nullptr);
    CHECK(near(got(pair,"fluxEarth"),1,0.011) && near(got(pair,"runawayFluxEarth"),got(sun,"runawayFluxEarth"),0.001) && near(got(pair,"redPermille"),500,1));
    CHECK(near(got(pair,"surfaceK"),got(sun,"surfaceK"),2) && near(got(pair,"xuvTotalEarth"),1,0.02));
    const auto tight=ask(R"({"starTemperatureK":5772,"starLuminositySun":0.5,"starMassSun":1,)"+earth+
        R"(,"companions":[{"starTemperatureK":5772,"starLuminositySun":0.5,"starMassSun":1,"semiMajorAU":0.03}]})");
    CHECK(got(tight,"xuvNowEarth")>10*got(pair,"xuvNowEarth") && got(tight,"xuvTotalEarth")>got(pair,"xuvTotalEarth"));

    // Alpha Centauri A: an Earth at 1.25 AU lives with B 23 AU away; at 4 AU it is thrown out.
    const std::string b=R"(,"companions":[{"starMassSun":0.909,"starRadiusSun":0.859,"starTemperatureK":5207,"semiMajorAU":23.3,"eccentricity":0.5195}]})";
    const std::string a=R"({"starMassSun":1.079,"starRadiusSun":1.2175,"starTemperatureK":5804,"ageGyr":5,"massEarth":1,"radiusEarth":1,"semiMajorAU":)";
    r=ask(a+"1.25"+b);
    CHECK(lasts(r) && stage(r)=="animals" && got(r,"otherStarsFluxEarth")<0.002 && got(r,"eccentricity")>0.03);
    r=ask(a+"4"+b);
    CHECK(!lasts(r) && stage(r)=="none" && says(r,"throws it out"));
    // Three stars: a close pair and a far red dwarf. A white dwarf gives no X-rays.
    r=ask(std::string("{")+earth+R"(,"starMassSun":0.6,"starTemperatureK":4000,"companions":[{"starMassSun":0.5,"semiMajorAU":0.1},{"starMassSun":0.12,"semiMajorAU":9000}]})");
    CHECK(r.find("stars")->arr.size()==3 && lasts(r) && !r.find("stars")->arr[2].find("planetCirclesIt")->b);
    r=ask(std::string("{")+earth+R"(,"starMassSun":1,"starTemperatureK":5772,"starLuminositySun":1,"companions":[{"starMassSun":0.6,"starTemperatureK":10000,"starRadiusSun":0.013,"semiMajorAU":20}]})");
    CHECK(r.find("stars")->arr[1].find("whiteDwarf")!=nullptr && near(got(r,"xuvTotalEarth"),1,0.01));
}

void moons() {
    // Every large moon of the Solar System lies inside the limits; Triton goes backwards.
    struct Row { const char* name; double host,hostR,a,e,moon,moonR,km; bool back; };
    const Row rows[]={{"Moon",1,1,1,.0167,.0123,.2727,384400,false},{"Io",317.8,11.2,5.203,.048,.0150,.2859,421800,false},
        {"Callisto",317.8,11.2,5.203,.048,.0180,.3783,1882700,false},{"Titan",95.16,9.45,9.58,.056,.0225,.4042,1221870,false},
        {"Iapetus",95.16,9.45,9.58,.056,.000302,.1153,3560820,false},{"Triton",17.15,3.88,30.07,.009,.00358,.2124,354759,true},
        {"Phobos",.1074,.532,1.524,.0934,1.8e-9,.00174,9376,false}};
    for (const auto& m : rows) {
        const double most=o::farthestM(o::hillM(m.a,m.host,1),m.e,0,m.back)/1000;
        if (!(m.km<most)) throw std::runtime_error(std::string("lost: ")+m.name);
        if (m.moon>1e-6) CHECK(m.km*1000>o::rocheM(m.host,m.moon,m.moonR*6.371e6));
    }
    CHECK(near(384400/(o::hillM(1,1,1)/1000),0.257,0.003));
    // Io spends 2.3 h of its 42.5 h in Jupiter's shadow; Callisto misses it most of the year.
    CHECK(near(o::eclipsed(7.1492e7,4.218e8,3.1),0.054,0.002));
    CHECK(o::eclipsed(7.1492e7,1.8827e9,3.1)<0.012 && o::eclipsed(7.1492e7,1.8827e9,3.1)>0.003);
    CHECK(near(o::eclipsed(7e7,7e8,0),o::eclipsed(7e7,7e8,180),1e-9));

    // Io from its orbit alone: airless, and tides beat its radioactivity many times.
    const std::string sun=R"({"starTemperatureK":5772,"starLuminositySun":1,"starMassSun":1,"ageGyr":4.57,)";
    const std::string jupiter=R"("semiMajorAU":5.203,"eccentricity":0.048,"tiltDeg":3.1,)";
    auto r=ask(sun+jupiter+R"("massEarth":0.015,"radiusEarth":0.2859,"host":{"massEarth":317.8,"radiusEarth":11.2,"distanceKm":421800,"eccentricity":0.0041,"bondAlbedo":0.5}})");
    CHECK(near(got(r,"moonPeriodDays"),1.769,0.003) && got(r,"tidalHeatMilliW")>200 && got(r,"tidalHeatMilliW")<3000 && lasts(r));
    // Jupiter shines at 124.4 K, 13.6 W/m2: 0.097 W/m2 over Io's whole surface.
    CHECK(near(got(r,"hostHeatWm2"),0.097,0.005) && says(r,"volcano")==(got(r,"tidalHeatMilliW")>=1000));
    CHECK(near(got(r,"dayHours"),42.5,0.2));

    // An Earth as a moon of a Jupiter in the Sun's zone: alive, with days as long as its month.
    const std::string earth=R"("semiMajorAU":1,"massEarth":1,"radiusEarth":1,"host":{"massEarth":317.8,"radiusEarth":11.2,)";
    const auto far=ask(sun+earth+R"("periodDays":7.155}})");
    CHECK(near(got(far,"moonDistanceKm"),1.07e6,2e4) && near(got(far,"dayHours"),24*7.155/(1-7.155/365.25),2) && lasts(far));
    CHECK(stage(far)=="animals" && far.find("verdict")->find("liquidWater")->b && says(far,"eccentricity of the moon"));
    // Closer in: more heat from the planet and its tides, a warmer sea, at last a runaway.
    double warm=got(far,"surfaceK"), heat=got(far,"hostHeatWm2");
    for (const char* d : {"600000","400000"}) {
        const auto x=ask(sun+earth+"\"distanceKm\":"+d+R"(,"eccentricity":0.01}})");
        CHECK(got(x,"hostHeatWm2")>heat && got(x,"surfaceK")>=warm-0.5);
        heat=got(x,"hostHeatWm2"); warm=got(x,"surfaceK");
    }
    r=ask(sun+earth+R"("distanceKm":150000,"internalWm2":3000,"eccentricity":0}})");
    CHECK(got(r,"heatAsFluxEarth")+got(r,"fluxEarth")>got(r,"runawayFluxEarth") && stage(r)=="none");
    // Too far, too near.
    r=ask(sun+earth+R"("distanceKm":9000000}})");
    CHECK(!lasts(r) && stage(r)=="none" && says(r,"pulls the moon away"));
    r=ask(sun+earth+R"("distanceKm":90000}})");
    CHECK(!lasts(r) && says(r,"ring"));
    r=ask(sun+earth+R"("distanceKm":7000000,"retrograde":true}})");
    CHECK(lasts(r) && says(r,"captured"));
    // A moon of a planet of two stars, at another age, with water signs and a forecast.
    r=ask(std::string("{")+kepler16+R"(,"semiMajorAU":0.7048,"massEarth":1,"radiusEarth":1,"host":{"massEarth":105.8,"radiusEarth":8.45,"distanceKm":500000}})");
    CHECK(r.find("stars")!=nullptr && got(r,"hostMassEarth")==105.8);
    ask(sun+earth+R"("distanceKm":1000000},"atAgeGyr":2,"water":true,"timeline":[1,4]})");
}

void refusals() {
    const std::string p=R"({"planet":"earth",)";
    for (const char* bad : {R"("companions":[{"starMassSun":1}])",R"("companions":[{"semiMajorAU":10}])",R"("companions":[{"starMassSun":1,"semiMajorAU":10,"periodDays":9}])",
            R"("companions":{"starMassSun":1})",R"("companions":[{"starMassSun":1,"semiMajorAU":10,"eccentricity":1}])",R"("companions":[{"starMassSun":1,"semiMajorAU":10,"x":1}])",
            R"("companions":[{},{},{},{},{}])",R"("companions":[7])",R"("host":{"massEarth":300})",R"("host":{"distanceKm":400000})",R"("host":{"massEarth":300,"distanceKm":400000,"periodDays":3})",
            R"("host":[])",R"("host":{"massEarth":300,"distanceKm":400000,"retrograde":1})"})
        ask(p+bad+"}",false);
}
}
int main(int argc,char** argv) {
    try {
        plugins::configureGame(R"({"plugins":{"genesis":{}}})");
        known(); light(); planets(); moons(); refusals();
        if (argc>1) std::ofstream(argv[1],std::ios::binary)<<dumped;
        std::cout<<"exoplanet system: ok\n";
        return 0;
    } catch (const std::exception& e) { std::cerr<<"FAILED "<<e.what()<<"\n"; return 1; }
}
