// The houses of a town as matter for a scene, and where each stands.
//   c++ -std=c++20 -O3 -march=native tools/world/city_forms.cpp -o city_forms -pthread && ./city_forms OUT-DIR FEW < plan.txt      ; plan.txt: city_homes.h; FEW: 0 or how many forms of houses at most
// OUT-DIR/form-N.mass (Mass.h) and OUT-DIR/places.json: {"forms":[[file,metres wide,deep,storeys,use]],"places":[[block of the plan,form,x,y,turn,scale]]}.
#include "city_homes.h"
#include <filesystem>
using namespace cityhomes;
int main(int c, char** v) {
    if (c<3) { std::fputs("city_forms OUT-DIR FEW < plan.txt\n",stderr); return 2; } Town t; if (!town(std::cin,t,std::atoi(v[2]))) return 1; const std::string out=v[1]; std::filesystem::create_directories(out); std::atomic<std::size_t> next{0}; std::atomic<bool> bad{false}; std::vector<std::thread> T; for (int k=0;k<4;++k) T.emplace_back([&] { for (std::size_t i;(i=next++)<t.forms.size();) { const auto m=hollows::mass(t.forms[i].site,t.forms[i].plan,std::uint32_t(i+1)); std::vector<std::uint8_t> b; m.write(b); std::ofstream f(out+"/form-"+std::to_string(i)+".mass",std::ios::binary); f.write(reinterpret_cast<const char*>(b.data()),std::streamsize(b.size())); if (!f || !m.good()) bad=true; } }); for (auto& q:T) q.join(); if (bad) return 1;
    std::FILE* f=std::fopen((out+"/places.json").c_str(),"w"); if (!f) return 1; std::fputs("{\"forms\":[",f); for (std::size_t i=0;i<t.forms.size();++i) std::fprintf(f,"%s[\"form-%zu.mass\",%.2f,%.2f,%d,%d]",i ? "," : "",i,t.forms[i].w,t.forms[i].d,t.forms[i].storeys,t.forms[i].use); std::fputs("],\"places\":[",f); bool first=true; for (const auto& p:t.P) if (p.form>=0) { std::fprintf(f,"%s[%d,%d,%.2f,%.2f,%.4f,%.3f]",first ? "" : ",",p.block,p.form,p.x,p.y,std::atan2(p.sn,p.c),p.k); first=false; } std::fputs("]}\n",f); std::fclose(f); std::printf("%zu forms, %zu places\n",t.forms.size(),t.P.size()); return 0;
}
