// How people walk in real streets. Reads the cells of a city as drive.cpp does, lets its walkers go as the viewer does and measures what the eye
// sees at once: soles that slide over the pavement, people who go through each other, who turn or jump in no time.
//
//   E=AIVERSE; g++ -std=c++20 -O2 -fno-access-control -I. -Isrc -Iexamples/world -I$E tools/cities/walk.cpp -o walk -lz
//   ./walk DIR people.bin [seconds] [free]        free: nobody makes way, to compare
#include "examples/planet/Tiles.h"
#include "examples/world/People.h"
#include <zlib.h>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
using namespace genesis; using planet::Vec;
namespace {
constexpr double R=6371000;
std::vector<std::uint8_t> bytes(const std::filesystem::path& p) {
    std::ifstream f(p,std::ios::binary); std::vector<std::uint8_t> z{std::istreambuf_iterator<char>(f),{}}, o, b(1<<20); z_stream s{}; if (inflateInit2(&s,47)!=Z_OK) return o; s.next_in=z.data(); s.avail_in=uInt(z.size());
    for (int r=Z_OK;r==Z_OK;) { s.next_out=b.data(); s.avail_out=uInt(b.size()); r=inflate(&s,Z_NO_FLUSH); o.insert(o.end(),b.data(),b.data()+(b.size()-s.avail_out)); } inflateEnd(&s); return o; }
std::vector<std::uint8_t> plain(const std::filesystem::path& p) { std::ifstream f(p,std::ios::binary); return {std::istreambuf_iterator<char>(f),{}}; }
double degrees(Vec a, Vec b, Vec up) { return std::fabs(std::atan2(planet::dot(planet::cross(a,b),up),planet::dot(a,b)))*180/planet::kPi; }
struct Last { Vec at, way, sole[4]; bool down[4]; double t; };
}
int main(int argc, char** argv) {
    if (argc<3) return 1; const std::filesystem::path dir=argv[1]; const double run=argc>3 ? std::atof(argv[3]) : 60; const bool free=argc>4; constexpr double dt=1/30.;
    const auto file=bytes(argv[2]); world::People people; std::vector<std::uint8_t> points, index; std::vector<float> turns; if (!people.read(file.data(),file.size(),points,index,turns)) { std::puts("not people.bin"); return 1; }
    std::vector<std::pair<int,int>> all; for (const auto& e:std::filesystem::directory_iterator(dir)) { int x, y; const auto name=e.path().filename().string(); if (std::sscanf(name.c_str(),"%d-%d.bin",&x,&y)==2 || std::sscanf(name.c_str(),"transportation-%d-%d",&x,&y)==2) all.push_back({x,y}); }
    double mx=0, my=0; for (const auto& [x,y]:all) mx+=x, my+=y; mx/=double(all.size()); my/=double(all.size()); std::sort(all.begin(),all.end(),[&](auto a, auto b) { return std::hypot(a.first-mx,a.second-my)<std::hypot(b.first-mx,b.second-my); });
    town::Cell cell; const auto id=[](int x, int y) { return std::to_string(x)+"-"+std::to_string(y); }; const auto [x,y]=all.at(0);
    if (std::filesystem::exists(dir/("transportation-"+id(x,y)))) { if (!town::readTiles(std::uint32_t(x),std::uint32_t(y),plain(dir/("buildings-"+id(x,y))),plain(dir/("transportation-"+id(x,y))),plain(dir/("base-"+id(x>>1,y>>1))),cell)) return 1; }
    else { const auto raw=bytes(dir/(id(x,y)+".bin")); if (!town::read(raw.data(),raw.size(),cell)) return 1; }
    town::finish(cell); std::vector<town::Mesh> parts; for (int s=0;s<16;++s) parts.push_back(town::mesh(cell,0,R,[](Vec) { return 0.; },s));
    // The eye stands where most people pass.
    world::Frame f; f.radius=R; f.turn[0]={1,0,0}; f.turn[1]={0,1,0}; f.turn[2]={0,0,1}; f.width=1600; f.height=900; double best=-1; for (const auto& a:parts) for (const auto& l:a.lanes) if (l.phase&128) { const Vec p=Vec{a.centre[0],a.centre[1],a.centre[2]}+Vec{l.at[0],l.at[1],l.at[2]}; double n=0; for (const auto& b:parts) for (const auto& m:b.lanes) if ((m.phase&128) && m.next>0) { const Vec q=Vec{b.centre[0],b.centre[1],b.centre[2]}+Vec{m.at[0],m.at[1],m.at[2]}-p; if (planet::dot(q,q)<3600) n+=m.most*m.run/m.next; } if (n>best) best=n, f.eye=p; }
    if (best<0) { std::puts("nobody walks here"); return 0; } f.eye=f.eye+planet::normalize(f.eye)*1.7;
    static constexpr int kBone[4]{17,18,19,20}; std::map<std::uint32_t,Last> was; double slid=0, slidMost=0, cost=0, turned=0, jump=0; std::size_t steps=0, bare=0, seen=0, met=0, through=0, spun=0, jumps=0; std::map<std::pair<std::uint32_t,std::uint32_t>,double> pairs; std::vector<double> slips; std::size_t how[4]{};
    for (double t=990;t<1000+run;t+=dt) {
        people.seconds=t; people.begin(1); const auto t0=std::chrono::steady_clock::now(); for (const auto& a:parts) { const Vec c{a.centre[0],a.centre[1],a.centre[2]}; if (!a.stands.empty()) people.stay(f,c,a.stands); if (!a.lanes.empty()) people.walk(f,c,a.lanes); } auto free_=people.all_; people.end(f); cost+=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(); if (free) people.all_=free_;
        if (t<1000) continue; std::vector<const world::People::Somebody*> near; for (const auto& a:people.all_) {
            if (planet::dot(a.at,a.at)>60*60) continue; near.push_back(&a); ++seen; if (a.len!=world::People::kWalk) continue; const Vec up=a.up, fore=planet::normalize(a.way), left=planet::cross(up,fore); Last now{a.at,fore,{},{},t}; const int row=std::min(int(a.row),31), next=(row+1)%32; const double k=a.row-row;
            const std::uint8_t* head=file.data()+16+std::size_t(a.kind)*(56+21*12)+56; float J[21][3]; std::memcpy(J,head,sizeof J);
            for (int i=0;i<4;++i) { const int b=kBone[i]; double p[3]; for (int q=0;q<3;++q) { const auto on=[&](int r) { const float* m=&turns[(std::size_t(a.kind*world::People::kRows+a.first+r)*21+std::size_t(b))*12+std::size_t(q)*4]; return m[0]*(J[b][0]+(i<2 ? -.03 : .02))+m[1]*J[b][1]+m[2]*0.+m[3]; }; p[q]=(on(row)*(1-k)+on(next)*k)*a.size; } now.sole[i]=a.at+fore*p[0]+left*p[1]+up*p[2]; now.down[i]=p[2]<.028; }
            bool stands=false; if (const auto o=was.find(a.name); o!=was.end() && t-o->second.t<dt*1.5) { const auto& l=o->second; double least=9; for (int i=0;i<4;++i) if (now.down[i] && l.down[i]) { stands=true; least=std::min(least,planet::length(now.sole[i]-l.sole[i])/dt); } if (stands) { slid+=least; slips.push_back(least); slidMost=std::max(slidMost,least); ++steps; } else ++bare;
                const double w=degrees(l.way,now.way,up)/dt, v=planet::length(now.at-l.at)/dt; turned=std::max(turned,w); spun+=w>200; jump=std::max(jump,v); jumps+=v>3; }
            was[a.name]=now; }
        for (std::size_t i=0;i<near.size();++i) for (std::size_t j=i+1;j<near.size();++j) { const auto &a=*near[i], &b=*near[j]; if ((a.len!=32 && b.len!=32) || a.group==b.group) continue; const Vec d=b.at-a.at; const double n=planet::length(d); if (n<1.2) { auto& q=pairs.try_emplace({std::min(a.name,b.name),std::max(a.name,b.name)},9.).first->second; if (q>=.42 && n<.42) ++how[a.len!=32 || b.len!=32 ? 0 : planet::dot(planet::normalize(a.way),planet::normalize(b.way))>.5 ? 1 : planet::dot(planet::normalize(a.way),planet::normalize(b.way))<-.5 ? 2 : 3]; q=std::min(q,n); } }
    }
    for (const auto& [k,v]:pairs) ++met, through+=v<.42; std::sort(slips.begin(),slips.end()); const auto part=[&](double q) { return slips.empty() ? 0 : slips[std::size_t(q*double(slips.size()-1))]; };
    std::printf("%-14s %4.0f people near; the sole that stands slides %.3f m/s on average, %.3f in 95%% of cases, %.2f at most; off the ground %.1f%%; %zu met closer than 1.2 m, %zu of them through each other (one stands %zu, same way %zu, opposite %zu, across %zu); turn at most %.0f deg/s (%zu over 200), pace at most %.1f m/s (%zu over 3); %.3f ms a frame\n",dir.filename().c_str(),double(seen)*dt/run,slid/double(std::max<std::size_t>(steps,1)),part(.95),slidMost,100.*double(bare)/double(std::max<std::size_t>(steps+bare,1)),met,through,how[0],how[1],how[2],how[3],turned,spun,jump,jumps,cost*1000*dt/run);
}
