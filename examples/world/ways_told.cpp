// What every way of building finds for one people in one year, weighed by one reckoning (src/Ways.h) and by what that people likes (src/Liking.h):
//   ways_told SEED PEOPLE out-prefix YEAR... < numbers.json      TRIES=n: every way tries its luck so often; PLAIN=1: nobody has a taste; RESHAPE=n: the best are tried in other shapes so often;
//   PARE=1: from those that stand is left out what gives nothing; FOUND=prefix: no search, the houses are those that an earlier run wrote down;
//   JOIN=heads:prefix: houses that an earlier run found for so few are tried side by side as one;
//   WINGS=1: they fly; LAND=n: hours a year for a square metre of ground
// A line a house goes to stdout, the best first; out-prefixYEAR-N.mass beside it.
#include "Deep.h"
#include "Liking.h"
#include "Means.h"
#include "Pieces.h"
#include "Reshape.h"
#include "ShelterSite.h"
#include "WaysKnown.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <thread>

int main(int argc, char** argv) {
    using namespace aiverse::genesis; using ::genesis::world::mass::Mass; if (argc<5) { std::fprintf(stderr,"ways_told SEED PEOPLE out-prefix YEAR...\n"); return 2; }
    const std::string numbers{std::istreambuf_iterator<char>(std::cin),{}}; const ::genesis::planet::Json j(numbers); const auto at=::genesis::world::shelterSite(j); if (!at.present) return 1;
    double last=-1e9; for (int a=4;a<argc;++a) last=std::max(last,std::atof(argv[a])); const means::People people(::genesis::world::shelterHome(at),at.seed,at.folk,last);
    for (int a=4;a<argc;++a) {
        const double year=std::atof(argv[a]); const auto m=people.at(year); cells::Site s; s.place=at.place; s.body=at.body; s.time=m.time; s.light=at.work.ground.flux; s.eyes=at.folk.bigEyes*(at.folk.day ? 1 : 3); s.people=std::atoi(argv[2]); if (std::getenv("WINGS")) s.body.flies=true; if (const char* land=std::getenv("LAND")) s.landHours=std::atof(land);      // others who live there: some fly (docs/grove.md); in a town ground is dear
        s.have=cells::stuffs(m.hands,s.body.heightM/4.5,s.time.fuelHours,s.soil,s.place.rainMm); pieces::lay(s,m.hands,s.body.heightM/4.5);
        hollows::Who who; who.wideM=s.body.wideM; who.longM=s.body.wideM*.7; who.highM=s.body.heightM; auto life=hollows::lives(who,s,at.seed); life.heads=s.people;
        const auto seed=std::uint64_t(std::atoll(argv[1])); const int hands=int(std::max(1u,std::thread::hardware_concurrency()));
        std::vector<ways::Built> found; const char* tries=std::getenv("TRIES"); if (const char* had=std::getenv("FOUND")) for (int n=0;;++n) { std::ifstream f(std::string(had)+argv[a]+"-"+std::to_string(n)+".mass",std::ios::binary); if (!f) break; const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(f),{}}; ways::Built b{"found",{},{}}; std::size_t from=0; if (b.mass.read(bytes.data(),bytes.size(),from)) found.push_back(std::move(b)); }
        else for (int k=0;k<std::max(1,tries ? std::atoi(tries) : 1);++k) for (auto& b:ways::gather(s,seed+std::uint64_t(k)*1000003,{ways::lumps(),ways::squares(s.people,m.hands),ways::outlines(who,life),ways::skins(),ways::bred(bred::Nature::of(s,at.work.ground,m.hands)),deep::dug},hands)) found.push_back(std::move(b));
        // What they like is that of their own people in that year; the houses of others they have not seen.
        taste::World world; world.starK=at.starK; world.rainMm=s.place.rainMm; const auto folk=taste::folk(at.folk,taste::kinOf(at.folk,s.place.rainMm),world); fabric::Place land; land.gravity=s.place.gravity; land.rain=s.place.rainMm; land.warm=s.place.warmC+s.place.seasonC*.7; land.cold=s.place.warmC-s.place.seasonC*.7;
        auto t=liking::taste(folk,taste::grow(folk,{{1,0,1e9,-1,0,1,0,2000}},year-3000,year).at(0,year)); t.stuff=liking::stuffs(land); const double keen=std::getenv("PLAIN") ? 0 : liking::gives(t,s.time.ease,s.time.spare); std::fprintf(stderr,"year %.0f: a house gains or loses at most %.2f of its worth by its looks\n",year,keen);
        const auto looks=[&](const Mass& m) { return liking::liked(t,m); };
        if (const char* join=std::getenv("JOIN")) { const std::string how(join); const auto mark=how.find(':'); std::vector<ways::Built> few; for (int n=0;n<2*hands && mark!=std::string::npos;++n) { std::ifstream f(how.substr(mark+1)+argv[a]+"-"+std::to_string(n)+".mass",std::ios::binary); const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(f),{}}; ways::Built b{"joined",{},{}}; std::size_t from=0; if (b.mass.read(bytes.data(),bytes.size(),from)) few.push_back(std::move(b)); } for (auto& b:ways::gathered(s,few,std::max(1,std::atoi(join)),seed,12,looks,keen,hands)) found.push_back(std::move(b)); }
        auto all=ways::weigh(s,found,looks,keen,0,hands); std::fprintf(stderr,"%zu houses found\n",found.size());
        // The best of them are tried on in other shapes (Reshape.h), RESHAPE trials each.
        if (const char* more=std::getenv("RESHAPE")) { std::vector<ways::Built> best; for (const auto& w:all) if (int(best.size())<4*hands && w.stands && std::count_if(best.begin(),best.end(),[&](const ways::Built& b) { return b.way==w.built.way; })<5) best.push_back(w.built); auto on=ways::weigh(s,ways::reshape(s,best,seed,std::atoi(more),looks,keen,hands),looks,keen,0,hands); for (auto& w:on) all.push_back(std::move(w)); std::stable_sort(all.begin(),all.end(),[](const auto& a, const auto& b) { return a.stands!=b.stands ? a.stands : a.worth>b.worth; }); }
        if (std::getenv("PARE")) { std::vector<ways::Built> less; std::vector<std::size_t> at; for (std::size_t i=0;i<all.size();++i) if (all[i].stands && all[i].worth>.6*all[0].worth) { less.push_back(all[i].built); at.push_back(i); } ways::detail::share(int(less.size()),hands,[&](int i) { auto& b=less[std::size_t(i)]; b=ways::pared(s,b,looks,keen); });
            for (std::size_t i=0;i<at.size();++i) { auto w=ways::weigh(s,{less[i]},looks,keen); if (!w.empty() && w[0].stands && w[0].worth>all[at[i]].worth) all[at[i]]=std::move(w[0]); } std::stable_sort(all.begin(),all.end(),[](const auto& a, const auto& b) { return a.stands!=b.stands ? a.stands : a.worth>b.worth; }); }
        for (std::size_t i=0;i<all.size();++i) { const auto& w=all[i]; const auto& v=w.verdict; std::printf("{\"year\":%.0f,\"n\":%zu,\"way\":\"%s\",\"stands\":%d,\"worth\":%.0f,\"liked\":%.2f,\"m2\":%.0f,\"chambers\":%d,\"net\":%.0f,\"gives\":%.0f,\"build\":%.0f,\"sleepers\":%.1f,\"nightC\":%.1f,\"lux\":%.0f,\"over\":%.2f,\"worst\":%.2f,\"loose\":%.0f,\"fine\":%.0f,\"hung\":%d,\"shade\":%.0f,\"ladder\":%.1f,\"door\":%.2f,\"mended\":%d,\"out\":%.0f}\n",year,i,w.built.way.c_str(),int(w.stands),w.worth,w.liked,w.floorM2,w.chambers,v.net,v.gives,v.build,v.sleepers,v.nightC,v.lux,v.over,v.worst,v.loose,w.block.fine,w.hung,w.shadeM2,v.ladderM,v.doorM,w.mended,w.door);
            std::vector<std::uint8_t> bytes; w.built.mass.write(bytes); std::ofstream(std::string(argv[3])+argv[a]+"-"+std::to_string(i)+".mass",std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size())); }
        std::fflush(stdout);
    }
}
