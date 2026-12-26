// The woolly beasts of a made planet for herd_pace.cpp.
#include "herd_pace.h"
#include <fstream>
#include <iterator>
#include "Made.h"
#include "../planet/Imagine.h"

namespace gw=genesis::world; namespace gp=genesis::planet;

std::vector<PaceBeast> woolly(const std::string& file, const std::string& planet, bool people) {
    std::vector<PaceBeast> all; std::ifstream in(file,std::ios::binary); const std::string told{std::istreambuf_iterator<char>(in),{}};
    for (std::size_t at=0;(at=told.find("\"numbers\"",at))!=std::string::npos;++at) {
        const std::size_t from=told.find('{',at); std::size_t to=from; for (int d=0;to<told.size();++to) { d+=(told[to]=='{')-(told[to]=='}'); if (!d) break; }
        const std::string own=told.substr(from,to-from+1); const gp::Json j(own); gw::made::List l; if (j.word("name")!=planet || !gw::made::read(j,l.in)) continue;
        for (const auto& s:gw::made::kinds(l.in)) { if (people ? s.genome.guise<10 || s.genome.guise>13 : s.genome.coat<=.15) continue; const auto body=gw::made::C::make(s.genome,true,1.5);
            all.push_back({planet+"-"+std::to_string(all.size()),gw::made::C::glb(body),body.length,s.genome.speed}); }
        break;
    }
    return all;
}
