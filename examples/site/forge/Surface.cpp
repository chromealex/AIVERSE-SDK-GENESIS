// The ground of a planet in the page: genesis_globe (examples/Globe.cpp) as it is, run in a worker (model.js) for the tab «Собрать свою систему».
//   genesis_globe_run('{"exoplanet":{...}}', "7", "1024") -> "" and the files of examples/Globe.cpp in /globe, or what went wrong
#define main genesis_globe_main
#include "../../Globe.cpp"
#undef main
#include <emscripten/emscripten.h>

extern "C" EMSCRIPTEN_KEEPALIVE const char* genesis_globe_run(const char* planet, const char* seed, const char* width) {
    static std::string out;
    std::ostringstream said; auto* const was=std::cerr.rdbuf(said.rdbuf());
    std::string a[]{"genesis_globe",planet,"/globe","--seed",seed,"--width",width,"--face","1"}; char* argv[9]; for (int i=0;i<9;++i) argv[i]=a[i].data();
    const int code=genesis_globe_main(9,argv); std::cerr.rdbuf(was); out=code ? said.str()+"." : ""; return out.c_str();
}
