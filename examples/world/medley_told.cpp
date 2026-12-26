// Which houses stand in one village (src/Medley.h), out of what ways_told found for households of several sizes:
//   medley_told PEOPLE HEADS:lines:prefix...      lines: what ways_told said for so many heads; prefix: that of its houses, the year in it
// A line a form goes to stdout, the most taken first; out: which way its door looks, degrees against the clock from x of the .mass, -1: it has none to the side.
#include "Medley.h"
#include "../planet/Json.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>

int main(int argc, char** argv) {
    using namespace aiverse::genesis; if (argc<3) { std::fprintf(stderr,"medley_told PEOPLE HEADS:lines:prefix...\n"); return 2; }
    std::vector<medley::Home> all; std::vector<std::string> named, how; std::vector<double> out;
    for (int a=2;a<argc;++a) {
        std::istringstream of(argv[a]); std::string heads, lines, prefix; std::getline(of,heads,':'); std::getline(of,lines,':'); std::getline(of,prefix); std::ifstream in(lines); if (!in) { std::fprintf(stderr,"%s: not there\n",lines.c_str()); return 1; }
        for (std::string line;std::getline(in,line);) { const ::genesis::planet::Json j(line); if (j.number("stands",0)<1) continue; const std::string file=prefix+"-"+std::to_string(int(j.number("n",0)))+".mass"; std::ifstream f(file,std::ios::binary); const std::vector<std::uint8_t> b{std::istreambuf_iterator<char>(f),{}}; medley::Home h; std::size_t at=0; if (!h.mass.read(b.data(),b.size(),at)) { std::fprintf(stderr,"%s: no house\n",file.c_str()); return 1; } h.worth=j.number("worth",0); h.heads=std::max(1,std::atoi(heads.c_str())); all.push_back(std::move(h)); named.push_back(file); how.push_back(j.word("way")); out.push_back(j.number("out",-1)); }
    }
    for (const auto& f:medley::village(all,std::atoi(argv[1]))) { const auto i=std::size_t(f.home); std::printf("{\"file\":\"%s\",\"way\":\"%s\",\"heads\":%d,\"houses\":%d,\"share\":%.3f,\"each\":%.0f,\"out\":%.0f}\n",named[i].c_str(),how[i].c_str(),all[i].heads,f.houses,f.share,all[i].each(),out[i]); }
}
