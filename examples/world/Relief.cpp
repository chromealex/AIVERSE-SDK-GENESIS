// The packed heights of the Earth for the page: tiles of 256 x 256 as Terrain Tiles have them, 2 KB each instead of 85 (tools/globe/earth_relief.py,
// tools/desktop/Relief.h). One worker opens them for all (ground-worker.js, `relief`): a tile is grown from the wider ones, so the whole chain above it
// has to be here, and what one tile needs its neighbours need too.
//
//   relief_open(index);  while (*relief_lacks(z,x,y)) relief_put(number, bytes);  relief_tile(z,x,y), relief_names()
#include "../../tools/desktop/Relief.h"
#include <cstring>
#include <emscripten.h>
#include <string>
#include <unordered_map>

namespace {
using namespace genesis::relief;

int top=-1;
std::vector<std::uint32_t> starts;                          // where the files begin
std::vector<std::vector<std::uint32_t>> ranks;              // of the tiles of a zoom along the Hilbert curve: number among those kept + 1, 0: grown
std::vector<std::uint32_t> places; std::vector<std::uint16_t> sizes; std::vector<std::uint8_t> marks;
std::unordered_map<std::uint32_t,std::vector<std::uint8_t>> packed;      // two kilobytes each: they stay
struct Tile { Field h; int by=0; std::uint64_t used=0; };
std::unordered_map<std::uint32_t,Tile> tiles; std::uint64_t now=0; std::size_t most=240;
std::string words, names; std::vector<std::uint8_t> out(N*N*3);

std::uint32_t key(int z, int x, int y) { return std::uint32_t(z)<<28|std::uint32_t(x)<<14|std::uint32_t(y); }
std::uint32_t rank(int z, int x, int y) {
    std::uint32_t d=0;
    for (int s=1<<z>>1;s;s>>=1) { const int a=(x&s)>0, c=(y&s)>0; d+=std::uint32_t(s)*std::uint32_t(s)*std::uint32_t((3*a)^c); x&=s-1; y&=s-1; if (!c) { if (a) { x=s-1-x; y=s-1-y; } std::swap(x,y); } }
    return ranks[std::size_t(z)][d];
}
/// The four wider tiles a tile grows from; the first is the one it lies in.
template<class F> void wider(int z, int x, int y, F&& f) {
    const int n=1<<(z-1); for (int j=0;j<2;++j) for (int k=0;k<2;++k) { const int a=k ? (x&1 ? 1 : -1) : 0, b=j ? (y&1 ? 1 : -1) : 0; f(a,b,((x>>1)+a+n)%n,std::clamp((y>>1)+b,0,n-1)); }
}
const Tile& tile(int z, int x, int y) {
    const auto k=key(z,x,y); if (const auto i=tiles.find(k); i!=tiles.end()) { i->second.used=++now; return i->second; }
    Tile t; Field g(N*N,0.f);
    if (z) {
        const float* at[3][3]={}; wider(z,x,y,[&](int a, int b, int p, int q) { const auto& w=tile(z-1,p,q); at[b+1][a+1]=w.h.data(); if (!a && !b) t.by=w.by; });
        g=grow([&](int p, int q) { return at[q<0 ? 0 : q<N ? 1 : 2][p<0 ? 0 : p<N ? 1 : 2][(q&255)*N+(p&255)]; },x&1,y&1,z);
    }
    if (const auto r=rank(z,x,y)) if (const auto i=packed.find(r-1); i!=packed.end() && i->second.size()>=5) { g=read(i->second.data(),i->second.size(),g,z,Model{}); t.by=marks[r-1]; }
    t.h=std::move(g); t.used=++now; return tiles[k]=std::move(t);
}
void lacks(int z, int x, int y, std::vector<std::uint32_t>& list) {
    if (tiles.count(key(z,x,y))) return;
    if (const auto r=rank(z,x,y); r && !packed.count(r-1) && std::find(list.begin(),list.end(),r-1)==list.end()) list.push_back(r-1);
    if (z) wider(z,x,y,[&](int, int, int p, int q) { lacks(z-1,p,q,list); });
}
}

extern "C" {
/// The index out of zlib; the last zoom, -1: it does not open. keep: how many tiles stay, a quarter of a megabyte each.
EMSCRIPTEN_KEEPALIVE int relief_open(const std::uint8_t* p, int size, int keep) {
    const auto* end=p+size; if (size<6 || std::memcmp(p,"GRL1",4) || p[4]>12) return -1;
    const int zooms=p[4]+1, files=p[5]; p+=6; if (end-p<files*4) return -1; starts.resize(std::size_t(files)); std::memcpy(starts.data(),p,starts.size()*4); p+=files*4;
    std::uint32_t n=0; ranks.assign(std::size_t(zooms),{});
    for (int z=0;z<zooms;++z) { const std::size_t c=std::size_t(1)<<2*z, bytes=std::max<std::size_t>(c/8,1); if (std::size_t(end-p)<bytes) return -1; auto& r=ranks[std::size_t(z)]; r.resize(c); for (std::size_t i=0;i<c;++i) r[i]=p[i/8]>>(i%8)&1 ? ++n : 0; p+=bytes; }
    if (std::size_t(end-p)!=std::size_t(n)*3) return -1;
    sizes.resize(n); std::memcpy(sizes.data(),p,n*2); marks.assign(p+n*2,end); places.resize(n); std::uint32_t at=0; for (std::uint32_t i=0;i<n;++i) { places[i]=at; at+=sizes[i]; }
    most=std::size_t(std::max(keep,60)); return top=zooms-1;
}
/// What is still to be downloaded before relief_tile(): "number file from size", one a line, in the order they lie.
EMSCRIPTEN_KEEPALIVE const char* relief_lacks(int z, int x, int y) {
    words.clear(); if (z<0 || z>top) return words.c_str();
    std::vector<std::uint32_t> list; lacks(z,x,y,list); std::sort(list.begin(),list.end());
    for (const auto i:list) { std::size_t f=starts.size()-1; while (f && starts[f]>places[i]) --f; words+=std::to_string(i)+' '+std::to_string(f)+' '+std::to_string(places[i]-starts[f])+' '+std::to_string(sizes[i])+'\n'; }
    return words.c_str();
}
EMSCRIPTEN_KEEPALIVE void relief_put(int number, const std::uint8_t* p, int size) { packed[std::uint32_t(number)].assign(p,p+size); }
/// Three bytes a pixel as in a tile of the archive: metres and 32768 more, in 256, 1 and 1/256.
EMSCRIPTEN_KEEPALIVE const std::uint8_t* relief_tile(int z, int x, int y) {
    const auto& t=tile(z,x,y); auto* o=out.data();
    for (const float h:t.h) { const int q=std::clamp(int(std::floor((double(h)+32768)*256+.5)),0,0xffffff); *o++=std::uint8_t(q>>16); *o++=std::uint8_t(q>>8); *o++=std::uint8_t(q); }
    names.clear(); constexpr const char* all[]={"etopo1","pgdc","srtm","gmted","gmted_mea075"}; for (int i=0;i<5;++i) if (t.by>>i&1) names+=(names.empty() ? "" : ", ")+std::string(all[i]);
    while (tiles.size()>most) { auto old=tiles.begin(); for (auto i=tiles.begin();i!=tiles.end();++i) if (i->second.used<old->second.used) old=i; tiles.erase(old); }
    return out.data();
}
EMSCRIPTEN_KEEPALIVE const char* relief_names() { return names.c_str(); }
}
