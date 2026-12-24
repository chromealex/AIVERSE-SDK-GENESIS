// Looks at plants of the generator without a video card, and measures them.
//   flora_check SET OUT.jpg [WIDTH HEIGHT RAYS LEVEL]      every genome of a set (Samples*.h) in a row of its own picture, each filling its cell
//   flora_check SET OUT.jpg W H RAYS LEVEL NUMBER X Y Z TX TY TZ LENS     one of them from an eye to a point, metres: bark and leaves close up
//   ATLAS=1: the atlas and the rind in place of the plant. NIGHT=1: living light. SIZE=1024: pixels of the atlas. COPY=0: which individual. THREADS=2
//   GROVE=1 (SET: a planet): a piece of its woods from 1.7 m above the ground, and into OUT-above.jpg from over the crowns (Grove.h). SEED=1: another piece
#include "Tracer.h"
#include "../../src/FloraGrow.h"
#include "SamplesWood.h"
#include "SamplesLeaf.h"
#include "SamplesFlesh.h"
#include "Grove.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"
using namespace genesis::florist;

int main(int argc, char** argv) {
    if (argc<3) { std::fprintf(stderr,"flora_check wood|leaf|flesh|world OUT.jpg [WIDTH HEIGHT RAYS LEVEL [NUMBER X Y Z TX TY TZ LENS]]\n"); return 2; }
    const auto num=[&](int i, double other) { return argc>i ? std::atof(argv[i]) : other; }; const auto env=[](const char* n, int other) { const char* s=std::getenv(n); return s ? std::atoi(s) : other; };
    if (env("GROVE",0)) { aiverse::genesis::herbarium::Input in; if (!worldInput(argv[1],in)) return 1; const auto t0=std::chrono::steady_clock::now(); const auto took=[&] { return std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(); }; const int W=int(num(3,1600)), H=int(num(4,900)), rays=int(num(5,16)), hands=env("THREADS",2); Grove g(in,env("SIZE",512),env("SEED",1)), top(in,256,env("SEED",1),true); std::printf("%d plants and %d herbs on 40 x 40 m, %zu triangles with the woods round about, grown in %.1f s\n",g.plants,g.herbs,g.scene.tris.size(),took()); std::fflush(stdout);
        const std::string out=argv[2], over=out.substr(0,out.rfind('.'))+"-above.jpg"; const auto a=g.inside(W,H,rays,hands); bool ok=stbi_write_jpg(argv[2],W,H,3,a.data(),92); std::printf("inside after %.0f s\n",took()); std::fflush(stdout); const auto b=top.above(W,H,std::max(1,rays*2/3),hands); ok&=stbi_write_jpg(over.c_str(),W,H,3,b.data(),92)!=0; std::printf("above after %.0f s\n",took()); return ok ? 0 : 1; }
    const std::string set=argv[1]; const std::vector<Genome> all=set=="wood" ? samplesWood() : set=="leaf" ? samplesLeaf() : set=="flesh" ? samplesFlesh() : samplesWorld(set);
    const int W=int(num(3,1600)), H=int(num(4,1000)), rays=int(num(5,16)), level=int(num(6,0)), only=argc>7 ? int(num(7,0)) : -1, size=env("SIZE",1024), copy=env("COPY",0); if (all.empty()) return 1;
    const int n=only>=0 ? 1 : int(all.size()), cols=only>=0 ? 1 : std::max(1,int(std::ceil(std::sqrt(double(n)*W/H)))), rows=(n+cols-1)/cols, w=W/cols, h=H/rows; std::vector<std::uint8_t> sheet(std::size_t(W*H*3),30);
    for (int i=0;i<n;++i) {
        const int k=only>=0 ? only : i; if (k>=int(all.size())) return 1; const auto t0=std::chrono::steady_clock::now(); const Model m=grow(all[std::size_t(k)],size,copy+1); const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count(); const Variant& v=m.variants[std::size_t(copy)];
        std::printf("%2d: %.2f m high, %.2f m wide, triangles",k,v.height,v.crown*2); for (const auto& l:v.level) std::printf(" %d+%d",int(l.rind.index.size()/3),int(l.leaf.index.size()/3)); std::printf(", %.0f ms\n",ms); std::fflush(stdout); std::vector<std::uint8_t> p;
        if (env("ATLAS",0)) { p.assign(std::size_t(w*h*3),90); const Image* im[]={&m.leaves.colour,&m.leaves.relief,&m.rind.colour,&m.rind.relief}; const int s=std::min(w/2,h/2); for (int q=0;q<4;++q) for (int y=0;y<s;++y) for (int x=0;x<s;++x) { const auto* c=im[q]->at(x*im[q]->w/s,y*im[q]->h/s); auto* o=&p[std::size_t(((y+q/2*s)*w+x+q%2*s)*3)]; const float a=q ? 1.f : float(c[3])/255; for (int e=0;e<3;++e) o[e]=std::uint8_t(float(c[e])*a+float(((x/8+y/8)&1) ? 200 : 170)*(1-a)); } }
        else { Scene s; s.night=env("NIGHT",0); s.add(v,m,level); s.build(); V eye, to; double lens=30;
            if (argc>14) { eye={num(8,0),num(9,0),num(10,0)}; to={num(11,0),num(12,0),num(13,0)}; lens=num(14,30); } else { const double r=std::max(v.height*.56,v.crown*1.12*h/w), far=r/std::tan(lens*kPi/360)*1.05; to={0,v.height*.5,0}; eye=to+unit(V{.35,.16,1})*(far+v.crown*.4); eye.y=std::max(eye.y,.05); }
            p=s.shoot(w,h,eye,to,lens,rays,env("THREADS",2)); }
        for (int y=0;y<h;++y) std::memcpy(&sheet[std::size_t(((i/cols*h+y)*W+i%cols*w)*3)],&p[std::size_t(y*w*3)],std::size_t(w*3));
    }
    return stbi_write_jpg(argv[2],W,H,3,sheet.data(),92) ? 0 : 1;
}
