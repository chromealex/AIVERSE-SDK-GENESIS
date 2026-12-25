// Floating plants without a window (Pads.h, src/WaterPlants.h): where they lie, that wide tiles tell what near ones tell, and what their bodies weigh.
//   pads_check                    the checks, on a made pond
//   pads_check systems.json ID [512]    and the waters of the finest places of a planet: where to look for its plants, as rows for view.go(). 512: the planet as a phone makes it
#include "Pads.h"
#include "../planet/Imagine.h"
#include "../planet/Vistas.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <memory>

using namespace genesis::planet; namespace world=genesis::world; namespace flat=world::flat;

namespace {
int bad=0; void need(bool ok, const char* what, double got) { std::printf("%s  %s: %.3g\n",ok ? "ok " : "BAD",what,got); bad+=!ok; }
/// A pond 300 m across round the middle of a face, its bed falls softly; `flow` 0..1: how fast its water runs.
struct Pond final : Surface {
    static constexpr double R=6.371e6; Wood trees; double warm=26, flow=0, bed=.032; bool wooded=true, known=true, bog=false; int filled=0; mutable int asked=0;
    double radius() const override { return R; } double sea() const override { return -1e4; } double warmth(Vec) const override { return warm; } const Wood* wood() const override { return wooded ? &trees : nullptr; }
    double deep(Vec d) const { return (150-std::hypot(d.z*R,d.y*R)+14*std::sin(d.z*R*.05))*bed; }
    double height(Vec d, double) const override { return 100-deep(d); }
    void fill(const Tile& t, int n, double* h, Cover* c) const override { ++asked; for (int j=0;j<n+3;++j) for (int i=0;i<n+3;++i) { const Vec d=t.at(double(i-1)/n,double(j-1)/n); const int k=j*(n+3)+i; const double q=deep(d); h[k]=100+std::max(0.,-q); c[k]={}; c[k].lake=q>0 ? 255 : 0; if (known) c[k].deep=float(q); c[k].flow[0]=std::uint8_t(128+flow*127); if (bog && q>0) c[k].wet=255; } }
};
std::vector<world::Pad> read(const std::vector<std::uint8_t>& b, Vec* middle=nullptr) { std::vector<world::Pad> v; if (b.size()<=32) return v; double head[4]; std::memcpy(head,b.data(),32); if (middle) *middle={head[0],head[1],head[2]}; v.resize((b.size()-32)/sizeof(world::Pad)); std::memcpy(v.data(),b.data()+32,v.size()*sizeof(world::Pad)); return v; }
struct Sum { std::array<double,flat::kRoles> of{}; double all=0, most=0; };
/// Every near tile of the pond.
template<class F> Sum pond(const Pond& s, const F& each) {
    Sum o; const int L=world::Pads::level(s.R), mid=1<<(L-1), reach=11; std::vector<std::uint8_t> b;
    for (int y=-reach;y<reach;++y) for (int x=-reach;x<reach;++x) { world::Pads::grow(s,{0,L,mid+x,mid+y},b); Vec m; const auto v=read(b,&m); o.most=std::max(o.most,double(v.size())); for (const auto& p:v) { ++o.of[std::size_t(p.own)]; ++o.all; each(p,m+Vec{p.at[0],p.at[1],p.at[2]}); } }
    return o;
}
Sum pond(const Pond& s) { return pond(s,[](const world::Pad&, Vec) {}); }

void places(const char* file, const std::string& id, int width) {
    std::ifstream in(file,std::ios::binary); const std::string all{std::istreambuf_iterator<char>(in),{}}; const auto from=all.find("\"id\":\""+id+"\""), numbers=all.find("\"numbers\":{",from); need(from!=std::string::npos && numbers!=std::string::npos,"the planet is in the file",double(numbers)); if (bad) return;
    std::size_t end=numbers+10; int deep=0; do { deep+=all[end]=='{' ? 1 : all[end]=='}' ? -1 : 0; ++end; } while (deep && end<all.size());
    // JavaScript reads a number as a double and writes the shortest one that means the same: the page has that planet.
    std::string own=all.substr(numbers+10,end-numbers-10);
    if (const auto s=own.find("\"seed\":"); own[s+7]!='"') { const auto e=own.find(',',s); char q[40]; const double seed=std::stod(own.substr(s+7,e-s-7)); for (int n=15;n<18;++n) { std::snprintf(q,sizeof q,"%.*e",n-1,seed); if (std::stod(q)==seed) break; } std::snprintf(q,sizeof q,"%.0f",seed); std::string t=q; int keep=1; for (;keep<18;++keep) { std::string u=t; const char d=u[std::size_t(keep)]; for (std::size_t i=std::size_t(keep);i<u.size();++i) u[i]='0'; if (d>='5') { std::size_t i=std::size_t(keep); while (i-->0) { if (u[i]!='9') { ++u[i]; break; } u[i]='0'; } } if (std::stod(u)==seed) { t=u; break; } } own.replace(s+7,e-s-7,t); }
    const auto made=imagine(own,width); const auto four=[](const std::vector<std::uint8_t>& p) { std::vector<std::uint8_t> q; for (std::size_t i=0;i+2<p.size();i+=3) q.insert(q.end(),{p[i],p[i+1],p[i+2],255}); return q; }; const auto life=four(made.life), soil=four(made.ground);
    const auto s=open({made.globe,width,width/2,made.relief.data(),{width/2,width/4,life.data()},{width/2,width/4,soil.data()},{},{}}); const auto* v=vistasOf(s.get()); need(v!=nullptr,"it has places of its own",1); if (!v) return; const double R=s->radius(); const int F=world::Pads::far(R); std::vector<std::uint8_t> b;
    for (const auto* p:v->finest(24)) for (const auto* pool:{&p->pool,&p->course.spring,&p->course.end}) if (pool->a>0) {
        const Vec d=normalize(p->at+p->ahead*(pool->x/R)+p->aside*(pool->y/R)); double a, w; const int face=faceOf(d,a,w); const double k=std::ldexp(1.,F); const int X=int((a+1)/2*k), Y=int((w+1)/2*k), wide=std::clamp(int(std::max(pool->a,pool->b)/world::Pads::kFarWide)+1,1,8);
        std::array<int,flat::kRoles> n{}; Vec best{}; int most=0;
        for (int y=-wide;y<=wide;++y) for (int x=-wide;x<=wide;++x) { world::Pads::grow(*s,{face,F,X+x,Y+y},b); Vec m; const auto cells=read(b,&m); for (const auto& c:cells) ++n[std::size_t(c.own)]; if (int(cells.size())>most) most=int(cells.size()), best=m+Vec{cells[cells.size()/2].at[0],cells[cells.size()/2].at[1],cells[cells.size()/2].at[2]}; }
        const Vec e=normalize(most ? best : d); double u, z; const int side=faceOf(e,u,z), L=world::Pads::level(R); const double fine=std::ldexp(1.,L); std::vector<double> h(35*35); std::vector<Cover> c(35*35); const Tile t{side,L,int((u+1)/2*fine),int((z+1)/2*fine)}; s->fill(t,32,h.data(),c.data()); const auto& q=c[std::size_t((int(std::lround(((z+1)/2*fine-t.y)*32))+1)*35+int(std::lround(((u+1)/2*fine-t.x)*32))+1)];
        std::printf("%-9s %5.1f C  murk %.2f  deep %4.1f m  lake %4.0f x %4.0f m  cells: pad %d giant %d stand %d rosette %d carpet %d   {lat:%.6f,lon:%.6f}\n",Vista::kNames[p->kind],s->warmth(e),q.murk/255.,double(q.deep),pool->a,pool->b,n[0],n[1],n[2],n[3],n[4],latitude(e),longitude(e));
    }
}
}

int main(int count, char** arg) {
    // Where they live.
    Pond s; double deepest=0, shallowest=9, off=0; const auto warm=pond(s,[&](const world::Pad&, Vec at) { const double q=s.deep(normalize(at)); deepest=std::max(deepest,q); shallowest=std::min(shallowest,q); off=std::max(off,std::fabs(length(at)-(Pond::R+100))); });
    std::printf("a warm pond: pad %.0f giant %.0f stand %.0f rosette %.0f carpet %.0f\n",warm.of[0],warm.of[1],warm.of[2],warm.of[3],warm.of[4]);
    for (int k=0;k<flat::kRoles;++k) need(warm.of[std::size_t(k)]>0,"plants of each way to live on a warm pond",warm.of[std::size_t(k)]);
    need(shallowest>-.2,"metres of water where the driest one lies",shallowest); need(deepest<world::Pads::kDeepest+.3,"metres of water where the deepest one lies",deepest); need(off<.01,"metres from the level of the water",off); need(warm.most<=world::Pads::kPads,"plants of the fullest tile",warm.most);
    const auto with=[](auto change) { Pond q; change(q); return pond(q); };
    const auto cool=with([](Pond& q) { q.warm=9; }); need(cool.of[0]>0 && cool.of[1]==0 && cool.of[3]==0,"lilies of a cool pond, without giants and rosettes",cool.of[0]);
    need(with([](Pond& q) { q.warm=1; }).all==0,"plants of a cold pond",0); need(with([](Pond& q) { q.wooded=false; }).all==0,"plants of a planet without a wood",0);
    need(with([](Pond& q) { q.flow=.6; }).all==0,"plants of a fast river",0); const auto slow=with([](Pond& q) { q.flow=.28; }); need(slow.all>0 && slow.all<warm.all,"plants of a slow river against those of a pond",slow.all/warm.all);
    const auto bog=with([](Pond& q) { q.bog=true; }); need(bog.of[4]>warm.of[4],"duckweed of a bog against that of a pond",bog.of[4]/warm.of[4]); need(with([](Pond& q) { q.known=false; }).all>0,"plants where nobody knows the bed",1);
    { Pond q; q.bed=.9; const int f=world::Pads::far(q.R); std::vector<std::uint8_t> v; world::Pads::grow(q,{0,f,1<<(f-1),1<<(f-1)},v); need(v.empty() && pond(q).all>0,"cells of a wide tile under a steep shore",double(read(v).size())); }
    // The same numbers, the same plants.
    const int L=world::Pads::level(s.R), F=world::Pads::far(s.R), mid=1<<(L-1); std::vector<std::uint8_t> a, b; bool same=true; for (int x=-4;x<4;++x) { world::Pads::grow(s,{0,L,mid+x,mid+3},a); world::Pads::grow(s,{0,L,mid+x,mid+3},b); same&=a==b; } need(same,"a tile grown twice is the same",same);
    s.asked=0; world::Pads::grow(s,{0,L,mid+30,mid},b); need(b.empty() && s.asked==1,"looks at a dry tile",s.asked);
    // Wide tiles tell what near ones tell: where a wide one has a colony the near ones have plants of the same role.
    std::vector<std::array<double,3>> near; pond(s,[&](const world::Pad& p, Vec at) { near.push_back({at.z,at.y,double(int(p.own))}); }); int cells=0, met=0;
    for (int y=-1;y<1;++y) for (int x=-1;x<1;++x) { world::Pads::grow(s,{0,F,(1<<(F-1))+x,(1<<(F-1))+y},b); Vec m; for (const auto& p:read(b,&m)) { if (p.size<.5) continue; ++cells; const Vec at=m+Vec{p.at[0],p.at[1],p.at[2]}; for (const auto& q:near) if (q[2]==int(p.own) && std::hypot(q[0]-at.z,q[1]-at.y)<8) { ++met; break; } } }
    need(cells>30 && met>cells*.93,"share of the cells of wide tiles where near ones have the same plants",double(met)/std::max(cells,1));
    // Bodies: closed numbers, and few triangles from afar.
    const auto bodies=[&](const std::vector<flat::Species>& all, double (&most)[flat::kLevels]) { bool finite=true; for (const auto& p:all) for (int l=0;l<flat::kLevels;++l) for (int part=0;part<2;++part) { const auto m=part ? flat::flower(p,l) : flat::body(p,l); most[l]=std::max(most[l],double(m.triangles())); for (const auto i:m.index) finite&=i<m.corners.size(); for (const auto& c:m.corners) for (const float x:c.at) finite&=std::isfinite(x) && std::fabs(x)<12; } return finite; };
    double most[flat::kLevels]{}; bool finite=bodies(flat::earth(),most); std::vector<double> looks; for (std::uint64_t k=1;k<=60;++k) for (const double g:{.3,1.,2.5}) { const auto v=flat::invented({k*0x9E3779B97F4A7C15ull,g,5000,{.05,.085,.03}}); finite&=bodies(v,most); if (g==1) looks.push_back(v[0].wideM*1000+v[0].top.x*10+v[0].petals); std::array<int,flat::kRoles> has{}; for (const auto& p:v) ++has[std::size_t(p.role)]; for (const int n:has) finite&=n>0; }
    need(finite,"bodies of the Earth and of sixty planets are sound, each way to live is there",finite); for (int l=0;l<flat::kLevels;++l) std::printf("      level %d: at most %.0f triangles\n",l,most[l]); need(most[3]<60 && most[0]<4000,"triangles of the farthest body",most[3]);
    std::sort(looks.begin(),looks.end()); need(std::unique(looks.begin(),looks.end())-looks.begin()==60,"planets with leaves of their own",60);
    const auto tall=[](double g) { for (const auto& p:flat::invented({5,g,5000,{.05,.085,.03}})) if (p.role==flat::Role::stand) return p.standM; return 0.; }; need(tall(.3)>tall(1) && tall(1)>tall(2.5),"what stands over the water is lower where things are heavy",tall(2.5)/tall(.3));
    if (count>2) places(arg[1],arg[2],count>3 ? std::atoi(arg[3]) : 1024);
    return bad ? 1 : 0;
}
