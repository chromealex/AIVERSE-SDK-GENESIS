// The invented planets that have a great whirlpool (`vortex` in examples/site/alien/systems.json): the sea there is deep enough for the pit, all the way round. Compiled as it is, no engine.
#include "../examples/planet/Imagine.h"
#include "../examples/planet/Vortices.h"

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>

using namespace genesis::planet;

/// The numbers as the page hands them on: its script keeps a number as a double, so a seed past 2^53 arrives rounded, and another seed is another relief.
std::string asPage(std::string s) {
    const std::size_t at=s.find("\"seed\":")+7, end=s.find_first_not_of("0123456789",at); char b[40]; const auto r=std::to_chars(b,b+40,double(std::strtoull(s.c_str()+at,nullptr,10)),std::chars_format::scientific);
    std::string digits; const std::string t(b,r.ptr); const std::size_t e=t.find('e'); for (char c:t.substr(0,e)) if (c!='.') digits+=c; digits.resize(std::size_t(std::atoi(t.c_str()+e+1))+1,'0'); return s.replace(at,end-at,digits);
}

int main(int argc, char** argv) {
    std::ifstream file(argc>1 ? argv[1] : "examples/site/alien/systems.json"); const std::string told{std::istreambuf_iterator<char>(file),{}}; int found=0, bad=0;
    for (std::size_t at=told.find("\"vortex\":{"); at!=std::string::npos; at=told.find("\"vortex\":{",at+1)) {
        const auto number=[&](const char* key, std::size_t from) { return std::atof(told.c_str()+told.find(':',told.find(std::string("\"")+key+"\"",from))+1); };
        const double lat=number("lat",at), lon=number("lon",at), core=number("coreM",at), speed=number("speedMS",at); ++found;
        const std::size_t begin=told.find('{',told.find("\"numbers\"",at)); std::size_t end=begin; for (int deep=0;end<told.size();++end) if ((deep+=(told[end]=='{')-(told[end]=='}'))==0) break;
        const auto o=imagine(asPage(told.substr(begin,end-begin+1)),1024); const auto ground=open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}});
        const double R=ground->radius(), g=number("gravityG",begin)*9.80665, pit=speed*speed/g*kPi/2; double least=1e9;
        for (double s:{0.,1.,3.,6.,10.}) for (int i=0;i<16;++i) { const double a=i*kPi/8, r=s*core/R*180/kPi; least=std::min(least,-ground->height(direction(lat+r*std::sin(a),lon+r*std::cos(a)/std::cos(lat*kPi/180)),100)); }
        std::printf("whirlpool at %.2f %.2f: pit %.0f m, water %.0f m\n",lat,lon,pit,least); if (!(pit>300 && pit<.55*least)) { std::printf("FAILED not deep enough\n"); ++bad; }
    }
    if (!found) { std::puts("FAILED no whirlpool in the file"); ++bad; }
    return bad!=0;
}
