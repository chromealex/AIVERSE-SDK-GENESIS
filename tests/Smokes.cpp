// The places of Smokes.h: each has its card, and the trail of Chelyabinsk lies on the measured way.
//   world_smokes examples/places/earth.json
#include "../examples/world/Smokes.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
#include <string>

namespace gw=genesis::world;
namespace gp=genesis::planet;
namespace {
int failures=0;
void check(bool ok, const std::string& what, double value) { if (ok) return; ++failures; std::fprintf(stderr,"FAILED %s: %g\n",what.c_str(),value); }
double number(const std::string& text, std::size_t from, const char* key) { const auto i=text.find(key,from); return i==std::string::npos ? NAN : std::atof(text.c_str()+i+std::string_view(key).size()); }
}
int main(int argc, char** argv) {
    std::ifstream in(argc>1 ? argv[1] : ""); const std::string text{std::istreambuf_iterator<char>(in),{}};
    constexpr double R=6371000;
    std::set<std::string_view> ids;
    for (const auto& p:gw::kSmokePlaces) {
        const std::string id(p.id); check(ids.insert(p.id).second,id+" twice",0);
        const auto at=text.find("\"id\": \""+id+"\""); check(at!=std::string::npos,id+" has no card",0); if (at==std::string::npos) continue;
        const double away=gp::length(gp::direction(p.lat,p.lon)-gp::direction(number(text,at,"\"lat\": "),number(text,at,"\"lon\": ")))*R;
        check(away<(p.kind==gw::SmokePlace::Trail ? 40000 : 1500),id+" is far from its card, m",away);
    }
    // CBET 3423: longitude, latitude, km. Every point of ours above 14.9 km lies on the line between two of these.
    constexpr double way[][3]{{64.266,54.508,91.8},{61.913,54.788,41.0},{61.455,54.836,31.7},{61.159,54.867,25.8},{60.920,54.891,21.1},{60.606,54.922,14.9}};
    const auto place=[](double lat, double lon, double km) { return gp::direction(lat,lon)*(R+km*1000); };
    double before=1e9;
    for (const auto& q:gw::kTrail) {
        check(q.high<before,"the trail does not go down, km",q.high); before=q.high;
        check(q.high>60 || q.high<26 || (q.wide>=1 && q.wide<=1.8),"radius of the thick trail, km",q.wide);
        double off=1e30;
        for (std::size_t i=0;i+1<std::size(way);++i) if (q.high<=way[i][2] && q.high>=way[i+1][2]) {
            const double k=(way[i][2]-q.high)/(way[i][2]-way[i+1][2]);
            off=std::min(off,gp::length(place(q.lat,q.lon,q.high)-place(way[i][1]+(way[i+1][1]-way[i][1])*k,way[i][0]+(way[i+1][0]-way[i][0])*k,q.high))); }
        check(off<150,"the trail leaves the measured way, m",off);
    }
    gw::Smokes smokes([](int, gw::Vec) { return 0.; },[](int) { return nullptr; });
    check(smokes.choose("chelyabinsk"),"the trail is not chosen",0); check(!smokes.choose("nyos") && !smokes.choose(""),"a place of today waits for its card",0);
    std::printf("%zu places over the land, %d wrong\n",std::size(gw::kSmokePlaces),failures);
    return failures ? 1 : 0;
}
