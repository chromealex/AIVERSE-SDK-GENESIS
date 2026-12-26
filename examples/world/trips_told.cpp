// Who goes where in a town of a planet, with what and when (src/Trips.h, docs/trips.md):
//   trips_told YEAR PEOPLE HOUSEHOLD BUILD < numbers.json      BUILD: hours that a square metre of their houses took; LAND_M2=ground a head; HOME_M2=floor a head; RIVAL=0..1; BOUGHT=share of their stuffs from beyond; RIDE=m/s,seconds to wait
#include "Means.h"
#include "ShelterSite.h"
#include "Trips.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <iterator>

int main(int argc, char** argv) {
    using namespace aiverse::genesis; if (argc<5) { std::fprintf(stderr,"trips_told YEAR PEOPLE HOUSEHOLD BUILD < numbers.json\n"); return 2; } const auto env=[](const char* n, double other) { const char* e=std::getenv(n); return e ? std::atof(e) : other; };
    const std::string numbers{std::istreambuf_iterator<char>(std::cin),{}}; const ::genesis::planet::Json j(numbers); const auto at=::genesis::world::shelterSite(j); if (!at.present) { std::puts("nobody lives there"); return 1; } const double year=std::atof(argv[1]);
    const means::People people(::genesis::world::shelterHome(at),at.seed,at.folk,year); const auto m=people.at(year); purpose::Town t; t.place=at.place; t.body=at.body; t.time=m.time; t.can=people.life.at(year); t.then=people.years.at(year); t.people=std::atof(argv[2]); t.household=std::atof(argv[3]); t.gathered=m.gathered; t.rival=env("RIVAL",0); t.landM2=env("LAND_M2",80);
    t.homeM2=t.household*env("HOME_M2",3*t.body.lie()); t.floorHours=std::atof(argv[4])/std::max(1.,t.time.patience)+3*t.time.hand; t.deals=purpose::dealing(env("BOUGHT",0),t.then); if (const char* ride=std::getenv("RIDE")) { t.rideMps=std::atof(ride); if (const char* c=std::strchr(ride,',')) t.waitS=std::atof(c+1); }
    const auto now=[] { return std::chrono::steady_clock::now(); }; const auto t0=now(); const auto plan=purpose::plan(t); const auto t1=now(); const auto sky=trips::sky(t.place.warmC,t.place.dayC,j.yes("locked"),at.folk.day,at.folk.coldC,at.folk.hotC); const auto d=trips::day(t,plan,sky,people.frame); const auto t2=now(); const auto ms=[](auto a, auto b) { return std::chrono::duration<double,std::milli>(b-a).count(); };
    std::printf("%s year %.0f, %.0f people of %.1f kg, a hand does %.1f times, fields %.2f of the work, %.0f C +-%.0f; needs %.0f ms, trips %.1f ms\n",j.word("name").c_str(),year,t.people,t.body.kg,t.time.hand,t.time.farm,t.place.warmC,t.place.dayC,ms(t0,t1),ms(t1,t2));
    std::printf("water %.0f kg a day%s; carriers: %s, %.0f kg at %.1f m/s; a head is on its way %.2f h a day; worked hours",d.waterKg,d.piped ? " by pipe" : "",carriage::told(d.carrier,false).c_str(),d.cartKg,d.cartMps,d.onWayH); for (double v:d.work) std::printf(" %.0f",9*v); std::puts("");
    static constexpr const char* go[]{"foot","ride","wing","cart"}; for (const auto& q:d.all) { std::printf("%7.3f a day %-4s %6.1f kg there %6.1f kg back %5.1f h for %8.0f  ",q.aDay,go[int(q.go)],q.thereKg,q.backKg,q.stays,q.share); for (double v:q.leave) std::printf("%c",v<.005 ? '.' : char('0'+std::min(9,int(v*30)))); std::printf(" "); for (double v:q.home) std::printf("%c",v<.005 ? '.' : char('0'+std::min(9,int(v*30)))); std::printf("  %s\n",q.en.c_str()); }
    return 0;
}
