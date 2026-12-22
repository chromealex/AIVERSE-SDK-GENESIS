// What earthquakes left on the Earth (examples/planet/Scars.h): steps and gashes of their measured size that tiles of any size agree on,
// ground from satellite pictures that opens, meets its surroundings and refuses a broken file, and no trees inside buildings with models.
#include "../examples/planet/Scars.h"
#include <cstdio>
#include <string>

using namespace genesis::planet;
namespace {
constexpr double R=6371000;
constexpr int N=128, W=N+3;
int failures=0;
void check(bool ok,const char* what,double value) {
    if (ok) return;
    ++failures;
    std::fprintf(stderr,"FAILED %s: %g\n",what,value);
}
struct Ball final : Surface {
    double radius() const override { return R; }
    double height(Vec,double) const override { return 100; }
    double sea() const override { return 0; }
    void fill(const Tile&,int n,double* h,Cover* c) const override {
        Cover wood; wood.color[0]=wood.color[1]=wood.color[2]=110; wood.trees=200;
        for (int i=0;i<(n+3)*(n+3);++i) { *h++=100; if (c) *c++=wood; }
    }
};
Tile over(double lat,double lon,int level) {
    double a=0, b=0; const int f=faceOf(direction(lat,lon),a,b); const double s=std::ldexp(2.0,-level);
    return {f,level,std::int32_t(std::floor((a+1)/s)),std::int32_t(std::floor((b+1)/s))};
}
struct Baked { std::vector<double> h; std::vector<Cover> c; };
Baked bake(const Surface& s,const Tile& t) { Baked b{std::vector<double>(W*W),std::vector<Cover>(W*W)}; s.fill(t,N,b.h.data(),b.c.data()); return b; }
/// A place `along` of the way through the middle piece of a line and `aside` metres to its right.
Vec beside(const Rift& r,double aside) {
    const std::size_t i=r.line.size()/2; const Vec a=direction(r.line[i-1].lat,r.line[i-1].lon), b=direction(r.line[i].lat,r.line[i].lon), up=normalize(a+b);
    return normalize(up+normalize(cross(b-a,up))*(aside/R));
}
const Rift& rift(std::string_view id) { for (const auto& r:kRifts) if (id==r.id) return r; std::fprintf(stderr,"no rift %s\n",std::string(id).c_str()); std::exit(1); }
std::vector<std::uint8_t> picture(int w,std::uint8_t trees) {      // red ground without a sea
    std::vector<std::uint8_t> o(std::size_t(w)*std::size_t(w)*16,0); const std::size_t square=std::size_t(w)*std::size_t(w)*4;
    for (std::size_t i=0;i<square;i+=4) { o[i]=200; o[i+1]=60; o[i+2]=40; o[square+i]=trees; o[3*square+i+2]=255; }
    return o;
}
}

int main() {
    const Scars land(std::make_unique<Ball>());
    // The steps have the height that was measured, close to them on both sides, and are gone far away.
    for (const auto& [id,metres,near]:{std::tuple{"gekhasar",1.6,4.},std::tuple{"trench",26.,30.}}) {
        const auto& r=rift(id); const double right=land.height(beside(r,near),.5), left=land.height(beside(r,-near),.5);
        check(right-left>metres*.6 && right-left<metres*1.25,id,right-left);
        check(std::fabs(land.height(beside(r,r.fade*1.6),.5)-100)<.05,"a step that never ends",land.height(beside(r,r.fade*1.6),.5));
    }
    double deep=0; for (double x=-20;x<=20;x+=2) deep=std::max(deep,100-land.height(beside(rift("tepehan"),x),.5));
    check(deep>14 && deep<26,"the gash of Tepehan",deep);
    // Neighbours agree on their common side, and a tile on what the ground is at a place.
    for (const auto& r:kRifts) {
        const auto& s=r.line[r.line.size()/2];
        for (int level=13;level<=20;level+=(level==13 ? 3 : 2)) {
            const Tile t=over(s.lat,s.lon,level), u{t.face,t.level,t.x+1,t.y}; const auto a=bake(land,t), b=bake(land,u); double most=0;
            for (int j=0;j<W;++j) for (int k=0;k<3;++k) most=std::max(most,std::fabs(a.h[std::size_t(j*W+N+k)]-b.h[std::size_t(j*W+k)]));
            check(most<1e-3,"tiles do not meet",most);
            double off=0; for (int j=5;j<W;j+=17) for (int i=5;i<W;i+=17) off=std::max(off,std::fabs(a.h[std::size_t(j*W+i)]-land.height(normalize(t.at(double(i-1)/N,double(j-1)/N)),t.side(R)/N)));
            check(off<1e-3,"a tile and a single place differ",off);
            for (const double h:a.h) if (!std::isfinite(h)) { check(false,"not a number",level); break; }
        }
    }
    // Elsewhere nothing changes.
    { const auto a=bake(land,over(52,37,14)); double most=0; for (const double h:a.h) most=std::max(most,std::fabs(h-100)); check(most==0 && a.c[500].trees==200,"ground without a trace",most); }
    // Level ground round some buildings: as high as at the building, agreeing between tiles and with a single place.
    struct Slope final : Surface {
        double radius() const override { return R; }
        double height(Vec d,double) const override { return 100+d.y*R*.4; }
        double sea() const override { return -1e30; }
        void fill(const Tile& t,int n,double* h,Cover* c) const override { for (int j=0;j<n+3;++j) for (int i=0;i<n+3;++i) { *h++=height(normalize(t.at(double(i-1)/n,double(j-1)/n)),0); if (c) *c++=Cover{}; } }
    };
    const Scars hill(std::make_unique<Slope>());
    for (const auto& y:kYards) for (const auto& w:genesis::town::kLandmarks) if (y.name==w.name) {
        const Vec up=direction(w.lat,w.lon); const Tile t=over(w.lat,w.lon,18); const auto a=bake(hill,t); const double floor=100+up.y*R*.4; double off=0;
        check(hill.leans(t,N).size()==1 && hill.leans(over(52,37,18),N).empty(),"the tile a yard leans on",double(hill.leans(t,N).size()));
        for (int j=0;j<W;++j) for (int i=0;i<W;++i) { const Vec d=normalize(t.at(double(i-1)/N,double(j-1)/N)); const double h=a.h[std::size_t(j*W+i)]; off=std::max(off,std::fabs(h-hill.height(d,t.side(R)/N)));
            if (length(d-up)*R<y.metres-std::hypot(y.x,y.y)-1) check(std::fabs(h-floor)<1e-6,"a yard is not level",h-floor); }
        check(off<1e-3,"a yard on a tile and at a place",off);
    }
    // No forest where a building with a model stands.
    for (const auto& w:genesis::town::kLandmarks) {
        const Tile t=over(w.lat,w.lon,17); const auto a=bake(land,t); const Vec up=direction(w.lat,w.lon); int grown=0;
        for (int j=0;j<W;++j) for (int i=0;i<W;++i) if (length(normalize(t.at(double(i-1)/N,double(j-1)/N))-up)*R<w.clear && a.c[std::size_t(j*W+i)].trees) ++grown;
        check(!grown,w.name,grown);
    }
    // Pictures: asked for where they lie, opened, refused when broken, and the oldest leaves when too many are open.
    Scars seen(std::make_unique<Ball>()); const auto& p=kPlots[1]; const Tile t=over(p.lat+.01,p.lon,15);
    check(seen.wants(t,N).size()==1 && seen.wants(over(52,37,15),N).empty() && seen.wants(over(p.lat,p.lon,4),N).empty(),"wanted pictures",double(seen.wants(t,N).size()));
    const auto good=picture(64,90);
    check(seen.plot(p.id,64,256,good.data()) && seen.wants(t,N).empty(),"a picture that opens",0);
    { const auto a=bake(seen,t); const Cover& c=a.c[std::size_t(64*W+64)]; check(c.color[0]>c.color[1]+60 && c.trees>60 && c.trees<120,"the picture on the ground",c.trees); }
    { const auto a=bake(seen,t), b=bake(seen,{t.face,t.level,t.x,t.y+1}); int most=0; for (int i=0;i<W;++i) most=std::max(most,std::abs(int(a.c[std::size_t((N+1)*W+i)].color[0])-int(b.c[std::size_t(W+i)].color[0]))); check(most<=1,"a seam in the picture",most); }
    // The noise that WebP leaves in the squares of the sea digs no pits inland.
    { auto noisy=good; const std::size_t square=noisy.size()/4; for (std::size_t i=0;i<square;i+=4) { noisy[2*square+i+2]=70; noisy[3*square+i+2]=150; }
      Scars dry(std::make_unique<Ball>()); const auto& q=kPlots[2]; check(!q.limited && dry.plot(q.id,64,256,noisy.data()),"a picture inland",0); const double h=dry.height(direction(q.lat-.01,q.lon-.01),10); check(std::fabs(h-100)<1e-6,"a pit inland",h); }
    { Scars dry(std::make_unique<Ball>()); auto rough=picture(64,6); for (std::size_t i=3*64*64;i<4*64*64;++i) rough[i*4+2]=std::uint8_t(180+i%7*12); dry.plot(p.id,64,256,rough.data()); const auto a=bake(dry,t); bool same=true, bare=true;      // what the squeezing of the file leaves is neither a pit nor a tree
      for (std::size_t i=0;i<a.h.size();++i) { same&=std::fabs(a.h[i]-100)<3; bare&=a.c[i].trees==0; } check(same,"pits where the picture says nothing of heights",0); check(bare,"trees out of noise",0); }
    check(!seen.plot("nowhere",64,256,good.data()),"a picture of no place",0);
    for (int i=2;i<5;++i) check(seen.plot(kPlots[i].id,64,256,good.data()),"more pictures",i);
    check(seen.wants(t,N).size()==1,"the oldest picture stays for ever",0);
    check(!seen.plot(p.id,64,64,good.data()) && seen.wants(t,N).empty(),"a broken picture is asked for again",0);
    if (failures) return 1;
    std::printf("%d lines, %d pictures\n",int(std::size(kRifts)),int(std::size(kPlots)));
}
