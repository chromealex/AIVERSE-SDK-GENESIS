// The stones of the ground's own pictures stand where the pictures show them: Lying.h casts the dice of mcLay() and mcCoat() of Macro.h.
// world_lying lying.bin layers.json Macro.h
#include "../examples/world/Lying.h"
#include "engine/data/Json.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>

using namespace genesis; using planet::Vec; using planet::dot;
static int bad=0;
static void check(bool ok, const char* what) { std::printf("%s: %s\n",ok ? "ok" : "FAILED",what); bad+=!ok; }
static std::string read(const char* p) { std::ifstream f(p,std::ios::binary); return {std::istreambuf_iterator<char>(f),{}}; }

struct Plain final : planet::Surface {
    double R, slope, wet; explicit Plain(double r, double s=0, double w=0) : R(r), slope(s), wet(w) {}
    double radius() const override { return R; }
    double sea() const override { return -1e18; }
    double height(Vec d, double) const override { return 700+slope*(d.y-.4)*R; }
    void fill(const planet::Tile& t, int n, double* h, planet::Cover* c) const override { for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i,++h,++c) { *h=height(t.at(double(i)/n,double(j)/n),0); *c={}; c->soil=255; c->wet=std::uint8_t(wet*255); c->color[0]=c->color[1]=c->color[2]=120; } }
};

int main(int argc, char** argv) {
    if (argc<4) return 2;
    const auto raw=read(argv[1]); const auto* bytes=reinterpret_cast<const std::uint8_t*>(raw.data()); world::Lying L; check(L.file(bytes,raw.size()),"the file reads");
    { world::Lying cut; check(!cut.file(bytes,raw.size()-1) && !cut.file(bytes,3),"a torn file is refused"); }
    const auto J=aiverse::Json::parse(read(argv[2]))["layers"];
    const auto kind=[&](const char* name) { const auto& m=J[name]; world::Lying::Kind k; k.patch=m.getStr("patch"); k.side=m["metres"].toDouble(1); const auto put=[](const aiverse::Json& j, std::array<double,3>& c) { for (std::size_t i=0;i<3;++i) c[i]=j[i].toDouble(.2); }; put(m["palette"][0],k.low); put(m["palette"][1],k.middle); put(m["palette"][2],k.high); put(m["mean"],k.mean); for (auto& c:k.mean) c*=m["light"].toDouble(.2); k.even=m["bed"].isArray(); return k; };
    // The dice below are written from the shader. When mcLay() or mcCoat() change, Lying.h and this test have to follow.
    const auto macro=read(argv[3]); for (const char* line:{"float a=i==0?(own.x-.5)*.5:own.x*6.2831853,c=cos(a),s=sin(a),side=mcForm[i].x; mat2 R=mat2(c,-s,-s,-c)*fit; vec2 uv=R*d/side+own.yz;","float n=max(1.,floor(8./(mcForm[i].x*.62)+.5)),cell=8./n;","bool low=f.x+f.y<1.;","vec3 own=vec3(mcHash(id,71u),mcHash(id,72u),mcHash(id,73u));"}) check(macro.find(line)!=std::string::npos,"the shader lays its pictures as this test does");
    std::map<std::string,std::vector<std::array<double,3>>> rows; { std::uint32_t n; std::memcpy(&n,bytes+4,4); std::size_t at=8+n*24; for (std::uint32_t k=0;k<n;++k) { char name[17]{}; std::uint32_t c; float side; std::memcpy(name,bytes+8+k*24,16); std::memcpy(&side,bytes+24+k*24,4); std::memcpy(&c,bytes+28+k*24,4); for (std::uint32_t i=0;i<c;++i,at+=13) { std::uint16_t x, y; std::memcpy(&x,bytes+at,2); std::memcpy(&y,bytes+at+2,2); rows[name].push_back({x/65536.,y/65536.,.0024*std::exp2(bytes[at+4]/28.)}); } } }

    for (const double R:{6371000.,3389500.,1737400.,252100.}) for (const char* name:{"soil","gravel","cobbles","regolith"}) for (const Vec where:{Vec{.3,.4,.86},Vec{-.8,.45,.40},Vec{.55,.83,-.1}}) {
        const Plain s(R); double a, b; const int face=planet::faceOf(planet::normalize(where),a,b), level=world::Lying::level(R); const double k=std::ldexp(1.,level); planet::Tile t{face,level,int((a+1)/2*k),int((b+1)/2*k)};
        std::vector<std::uint8_t> g; world::Lying::survey(s,t,g); Vec middle; std::memcpy(&middle,g.data(),sizeof middle);
        const auto K=kind(name); const auto began=std::chrono::steady_clock::now(); const auto all=L.lay(t,middle,g.data()+24,g.size()-24,{{},K},false); const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-began).count();
        const auto& F=planet::kFaces[face]; const Vec up=planet::normalize(middle), t1=planet::normalize(F.across-up*dot(up,F.across)), t2=planet::cross(up,t1); const double a0=dot(t1,F.across), b0=dot(t1,F.along), c0=dot(t2,F.along);
        const auto& there=rows[K.patch]; std::vector<std::vector<int>> grid(64*64); for (int i=0;i<int(there.size());++i) grid[std::size_t(int(there[std::size_t(i)][1]*64)*64+int(there[std::size_t(i)][0]*64))].push_back(i);
        int off=0, high=0, order=0, colour=0; double worst=0; float last=1e9f; std::set<std::array<int,3>> once; const double n=std::max(1.,std::floor(8/(K.side*.62)+.5)), cell=8/n;
        for (const auto& q:all) {
            const Vec y{2*(q.turn[0]*double(q.turn[1])-q.turn[2]*double(q.turn[3]))/(32767.*32767),1-2*(double(q.turn[0])*q.turn[0]+double(q.turn[2])*q.turn[2])/(32767.*32767),2*(q.turn[1]*double(q.turn[2])+q.turn[0]*double(q.turn[3]))/(32767.*32767)};
            const Vec P=middle+Vec{q.at[0],q.at[1],q.at[2]}, dir=planet::normalize(P), G=dir*(planet::length(P)+q.size*q.deep/200.); high+=std::fabs(planet::length(G)-R-700)>.004 || dot(y,dir)<-.3; order+=q.size>last; last=q.size; colour+=!(q.color[0]>10);
            const double cx=dot(G,F.across)/cell, cy=dot(G,F.along)/cell, i=std::floor(cx), j=std::floor(cy), f=cx-i, h=cy-j; const bool low=f+h<1; const double w[3]={low ? 1-f-h : f+h-1,low ? f : 1-f,low ? h : 1-h}; const int o[3][2]={{low ? 0 : 1,low ? 0 : 1},{low ? 1 : 0,low ? 0 : 1},{low ? 0 : 1,low ? 1 : 0}};
            const int m=w[0]>=w[1] && w[0]>=w[2] ? 0 : w[1]>=w[2] ? 1 : 2; const std::int64_t ix=std::int64_t(i)+o[m][0], iy=std::int64_t(j)+o[m][1]; const double own[3]={world::MossBed::hash(ix,iy,71),world::MossBed::hash(ix,iy,72),world::MossBed::hash(ix,iy,73)}, turn=own[0]*6.2831853, c=std::cos(turn), z=std::sin(turn);
            const double dx=(cx-double(ix))*cell, dy=(cy-double(iy))*cell, ex=dx/a0, ey=-b0/(a0*c0)*dx+dy/c0; double u=(c*ex-z*ey)/K.side+own[1], v=1-((-z*ex-c*ey)/K.side+own[2]); u-=std::floor(u); v-=std::floor(v);
            double best=1; int who=-1; for (int e=-1;e<=1;++e) for (int d=-1;d<=1;++d) for (const int r:grid[std::size_t(((int(v*64)+e+64)%64)*64+(int(u*64)+d+64)%64)]) { const auto& r_=there[std::size_t(r)]; double p=std::fabs(r_[0]-u), l=std::fabs(r_[1]-v); p=std::min(p,1-p); l=std::min(l,1-l); if (std::fabs(r_[2]/q.size-1)<.01 && std::hypot(p,l)<best) { best=std::hypot(p,l); who=r; } }
            worst=std::max(worst,best*K.side); off+=best*K.side>.0015; once.insert({who,int(ix),int(iy)});
        }
        char what[200]; std::snprintf(what,sizeof what,"%s, body of %.0f km, face %d: %d stones on their pictures, %.2f mm off at most, %.1f ms",name,R/1000,face,int(all.size()),worst*1000,ms); check(!off && !high && !order && !colour && all.size()>(K.patch=="regolith" ? 20u : 100u),what);
        // A stone seen twice may be so only over the edge of the picture.
        check(once.size()+3>=all.size(),"each stands once");
        if (R>6e6 && K.patch=="gravel") {
            // Neighbours share no stone and lose none: twice as many tiles, twice as many stones, none of them at the same place.
            planet::Tile e=t; ++e.x; std::vector<std::uint8_t> g2; world::Lying::survey(s,e,g2); Vec m2; std::memcpy(&m2,g2.data(),sizeof m2); const auto beside=L.lay(e,m2,g2.data()+24,g2.size()-24,{{},K},false); int same=0; for (const auto& p:all) for (const auto& q:beside) same+=planet::length(middle-m2+Vec{p.at[0]-double(q.at[0]),p.at[1]-double(q.at[1]),p.at[2]-double(q.at[2])})<1e-4 && p.size==q.size; check(!same,"a stone belongs to one tile");
        }
    }
    { const Plain steep(6371000,1.4), pool(6371000,0,1); planet::Tile t{0,world::Lying::level(6371000),0,0}; double a, b; const int f=planet::faceOf(planet::normalize(Vec{.9,.4,.2}),a,b); const double k=std::ldexp(1.,t.level); t={f,t.level,int((a+1)/2*k),int((b+1)/2*k)};
      for (const auto* s:{&steep,&pool}) { std::vector<std::uint8_t> g; world::Lying::survey(*s,t,g); Vec m; std::memcpy(&m,g.data(),sizeof m); check(L.lay(t,m,g.data()+24,g.size()-24,{{},kind("gravel")},false).empty(),s==&steep ? "none on a wall" : "none under water"); } }
    return bad!=0;
}
