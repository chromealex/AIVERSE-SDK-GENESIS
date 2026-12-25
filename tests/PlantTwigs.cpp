// Every spray of leaves of the site's trees hangs on wood: a card of the finest mesh has a limb or a shoot at its foot, and
// every strand of the wood begins on other wood (tools/plants/wood.cpp). Argument: examples/atlas/plants.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>
#define STB_IMAGE_IMPLEMENTATION
#include "third_party/stb/stb_image.h"

struct P { double x, y, z; };
static double away(P a, P b) { return std::sqrt((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)+(a.z-b.z)*(a.z-b.z)); }
static double away(P p, P a, P b) { const P d{b.x-a.x,b.y-a.y,b.z-a.z}; const double q=d.x*d.x+d.y*d.y+d.z*d.z, t=q>0 ? std::clamp(((p.x-a.x)*d.x+(p.y-a.y)*d.y+(p.z-a.z)*d.z)/q,0.,1.) : 0; return away(p,{a.x+d.x*t,a.y+d.y*t,a.z+d.z*t}); }

int main(int argc, char** argv) {
    if (argc<2) return 2;
    int bad=0;
    for (const char* name:{"oak","shrub","birch","pine","spruce","umbrella-acacia","fever-tree","thorn-bush","baobab","linden","maple","plane","chestnut","poplar","silver-birch","blue-spruce",
                           "terrace","skyroof","veil","cloudtree","redwood","woven","column","elder"}) {
        std::ifstream in(std::string(argv[1])+"/"+name+".bin",std::ios::binary); const std::string packed{std::istreambuf_iterator<char>(in),{}}; int size=0;
        char* raw=stbi_zlib_decode_malloc(packed.data(),int(packed.size()),&size); if (!raw) { std::printf("%s: cannot be read\n",name); ++bad; continue; }
        const auto* b=reinterpret_cast<const std::uint8_t*>(raw); const auto word=[&](std::size_t at) { std::uint32_t v; std::memcpy(&v,b+at,4); return std::size_t(v); };
        const std::string all(raw,std::size_t(size)); std::size_t at=4+word(0)*24, wood=all.find("WOOD",at); if (wood==std::string::npos) { std::printf("%s: no wood\n",name); ++bad; std::free(raw); continue; }
        wood+=8;
        for (std::size_t i=0;i<word(0);++i) {
            const std::size_t h=4+i*24, level=word(h+4), nv=word(h+8), ni=word(h+12); const double H=double(word(h+16))/1000, W=double(word(h+20))/1000;
            if (level) { at+=nv*28+ni*2; continue; }
            std::vector<std::uint8_t> v(nv*28), x(ni*2); const auto planes=[&](std::vector<std::uint8_t>& o, std::size_t n, std::size_t wide) { for (std::size_t p=0;p<wide;++p) { std::uint8_t a=0; for (std::size_t k=0;k<n;++k) o[k*wide+p]=a=std::uint8_t(a+b[at++]); } }; planes(v,nv,28); planes(x,ni,2);
            const auto s16=[&](std::size_t k, std::size_t n) { std::int16_t q; std::memcpy(&q,&v[k*28+n*2],2); return double(q); }; const auto place=[&](std::size_t k) { return P{s16(k,0)/32767*2*W+s16(k,4)/8192,s16(k,1)/32767*2*H+s16(k,5)/8192,s16(k,2)/32767*2*W+s16(k,6)/8192}; };
            std::vector<std::uint16_t> index(ni); std::uint16_t a=0; for (std::size_t k=0;k<ni;++k) { std::uint16_t d; std::memcpy(&d,&x[k*2],2); index[k]=a=std::uint16_t(a+d); }
            // The wood that was left out, as pieces of lines, and in a grid of 25 cm.
            struct Piece { P a, b; std::size_t strand; }; std::vector<Piece> pieces; std::map<std::tuple<int,int,int>,std::vector<std::size_t>> grid; std::vector<P> starts;
            const std::size_t strands=word(wood)+word(wood+4), points=word(wood+8); const auto* counts=b+wood+12; const auto* data=counts+strands; std::vector<std::uint8_t> q(points*8);
            for (std::size_t p=0;p<7;++p) { std::uint8_t l=0; for (std::size_t k=0;k<points;++k) q[k*8+p]=l=std::uint8_t(l+*data++); }
            wood=std::size_t(data-b); const auto point=[&](std::size_t k) { std::int16_t c[3]; std::memcpy(c,&q[k*8],6); return P{c[0]*.005,c[1]*.005,c[2]*.005}; };
            const auto cell=[](double c) { return int(std::floor(c*4)); };
            const auto put=[&](P p, P e, std::size_t strand) { const std::size_t id=pieces.size(); pieces.push_back({p,e,strand}); for (int m=cell(std::min(p.x,e.x));m<=cell(std::max(p.x,e.x));++m) for (int n=cell(std::min(p.y,e.y));n<=cell(std::max(p.y,e.y));++n) for (int o=cell(std::min(p.z,e.z));o<=cell(std::max(p.z,e.z));++o) grid[{m,n,o}].push_back(id); };
            for (std::size_t s=0, p=0;s<strands;p+=counts[s++]) { starts.push_back(point(p)); for (std::size_t k=1;k<counts[s];++k) put(point(p+k-1),point(p+k),s); }
            const auto nearest=[&](P p, std::size_t but) { double d=9; for (int m=-1;m<2;++m) for (int n=-1;n<2;++n) for (int o=-1;o<2;++o) if (const auto g=grid.find({cell(p.x)+m,cell(p.y)+n,cell(p.z)+o}); g!=grid.end()) for (const auto k:g->second) if (pieces[k].strand!=but) d=std::min(d,away(p,pieces[k].a,pieces[k].b)); return d; };
            // Cards: quads whose lower edge, by the picture, is the foot. Only shoots and limbs hold them, not what the mesh already has.
            std::size_t cards=0, loose=0, adrift=0; double worst=0;
            for (std::size_t k=0;k+5<ni;k+=6) {
                std::vector<std::size_t> c(index.begin()+std::ptrdiff_t(k),index.begin()+std::ptrdiff_t(k)+6); std::sort(c.begin(),c.end()); c.erase(std::unique(c.begin(),c.end()),c.end()); if (c.size()!=4 || s16(c[0],7)<.5) continue;
                const auto down=[&](std::size_t n) { std::uint16_t t; std::memcpy(&t,&v[n*28+18],2); return t; }; std::sort(c.begin(),c.end(),[&](auto m, auto n) { return down(m)>down(n); });
                const P m=place(c[0]), n=place(c[1]); const double d=nearest({(m.x+n.x)/2,(m.y+n.y)/2,(m.z+n.z)/2},~std::size_t(0)); ++cards; worst=std::max(worst,std::min(d,9.)); loose+=d>std::max(.075,H*.0025);      // the cards of a giant are metres long
            }
            // Strands: they begin on another one or inside the wood of the mesh; a few in the middle of a thick trunk are far from its surface.
            for (std::size_t k=0;k+2<ni;k+=3) if (s16(index[k],7)<.5) { const P p=place(index[k]), e=place(index[k+1]), f=place(index[k+2]); put(p,e,strands); put(e,f,strands); put(f,p,strands); }
            for (std::size_t s=0;s<strands;++s) adrift+=nearest(starts[s],s)>.16;
            const bool column=std::string(name)=="column", thick=column || std::string(name)=="elder";      // leaves at its tips only, their shoots begin deep in the stem; limbs a metre wide hide the first half metre of theirs
            const bool wrong=cards<(column ? 400u : 1000u) || loose || adrift*(thick ? 100 : 400)>strands; bad+=wrong;
            std::printf("%s %zu: %zu cards, %zu farther than 7 cm from wood (at most %.1f cm), %zu strands, %zu begin in the air%s\n",name,word(h),cards,loose,worst*100,strands,adrift,wrong ? "  <- wrong" : "");
        }
        std::free(raw);
    }
    return bad ? 1 : 0;
}
