// Towns (src/City.h): one reckoning, four bodies. What has to hold for each, and what has to differ.
#include "City.h"
#include <cstdio>

using namespace aiverse::genesis::city;
namespace {
int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g %g\n",what,a,b); } }
/// A plain that falls to a sea in the south, a river to it in the west.
double high(double x, double y) { return y<-200 ? (y+200)*.08 : 1+(y+200)*.02+2*std::sin(x/90)*std::sin(y/70+1); }
double water(double x, double y) { return y<-200 ? -(y+200)*.08+.05 : std::fabs(x+180)<9 ? 2 : 0; }
bool apart(const Block& a, const Block& b) { const double dx=b.x-a.x, dy=b.y-a.y; if (std::hypot(dx,dy)>(std::hypot(a.wide,a.deep)+std::hypot(b.wide,b.deep))/2) return true; for (const double t:{a.turn,a.turn+kPi/2,b.turn,b.turn+kPi/2}) { const double k=std::cos(t), s=std::sin(t); const auto half=[&](const Block& q) { return (std::fabs(std::cos(q.turn-t))*q.wide+std::fabs(std::sin(q.turn-t))*q.deep)/2; }; if (std::fabs(dx*k+dy*s)>half(a)+half(b)-2.9) return true; } return false; }       // cells are two metres: that much they may cut into each other
}
int main() {
    const auto g=ground(600,2,high,water,{{60,-430},{240,-470}}); Folk feet, wing, swim, one; feet.seed=wing.seed=swim.seed=one.seed=3; wing.go=Go::wing; wing.gravity=2.7; wing.kg=80; wing.speed=8; wing.span=4.5; wing.bears=5; swim.go=Go::swim; swim.kg=300; swim.speed=.9; swim.loadKg=250; swim.fire=false; swim.founders=80; one.oneMind=true; one.rival=0; one.bears=6;
    const std::vector<double> keep{0,120,300}; const auto a=live(g,feet,300,12,keep), again=live(g,feet,300,12,keep), w=live(g,wing,240,12,{240}), s=live(g,swim,300,12,{300}), o=live(g,one,240,12,{240}); const auto& p=a.plans.back();
    { bool same=p.blocks.size()==again.plans.back().blocks.size(); for (std::size_t i=0;same && i<p.blocks.size();++i) same=p.blocks[i].x==again.plans.back().blocks[i].x && p.blocks[i].storeys==again.plans.back().blocks[i].storeys; check(same,"the same people build another town"); }
    check(a.plans.size()==3 && a.plans[0].people<a.plans[1].people && a.plans[1].people<p.people,"no growth",a.plans[0].people,p.people); check(p.people>1500,"no town",p.people);
    for (const auto* q:{&p,&w.plans[0],&s.plans[0]}) { int cut=0; for (std::size_t i=0;i<q->blocks.size();++i) for (std::size_t j=i+1;j<q->blocks.size();++j) if (q->blocks[i].use!=Use::well && q->blocks[j].use!=Use::well && !apart(q->blocks[i],q->blocks[j])) ++cut; check(cut*50<int(q->blocks.size()),"houses in each other",cut,double(q->blocks.size())); }
    // Who treads has streets, and lives on them. Who does not has at most the one way for what is heavy.
    { double off=0, n=0; for (const auto& b:p.blocks) if (b.use==Use::home || b.use==Use::shop) { double d=1e9; for (const auto& e:p.streets) { const double dx=e.bx-e.ax, dy=e.by-e.ay, t=std::clamp(((b.x-e.ax)*dx+(b.y-e.ay)*dy)/std::max(1e-6,dx*dx+dy*dy),0.,1.); d=std::min(d,std::hypot(e.ax+dx*t-b.x,e.ay+dy*t-b.y)); } off+=d>25; ++n; } check(off<n*.05,"houses without a street",off,n); } check(p.streetM>3000,"no streets",p.streetM); check(w.plans[0].streetM<1500,"streets for those who fly",w.plans[0].streetM); check(s.plans[0].streets.empty(),"streets under water");
    // Ground is dear in the middle: there they build higher.
    { double in=0, ni=0, out=0, no=0; const auto& q=p.squares[0]; std::vector<std::pair<double,int>> v; for (const auto& b:p.blocks) if (b.heads) v.push_back({std::hypot(b.x-q.x,b.y-q.y),b.storeys}); std::sort(v.begin(),v.end()); for (std::size_t i=0;i<v.size();++i) if (i*4<v.size()) { in+=v[i].second; ++ni; } else if (i*4>v.size()*3) { out+=v[i].second; ++no; } check(in/ni>out/no,"no higher in the middle",in/ni,out/no); }
    // A wall is no use against who flies, nor for one mind; water folk live in the water, the others out of it.
    check(!p.walls.empty(),"no wall though they are robbed"); check(w.plans[0].walls.empty() && s.plans[0].walls.empty() && o.plans[0].walls.empty(),"a wall for nothing"); { auto calm=feet; calm.rival=0; check(live(g,calm,200,20,{200}).plans[0].walls.empty(),"a wall against nobody"); }
    for (const auto& b:p.blocks) if (b.use!=Use::quay && b.use!=Use::well) check(water(b.x,b.y)<=0,"a house in the river",b.x,b.y); for (const auto& b:s.plans[0].blocks) check(water(b.x,b.y)>3,"water folk on land",b.x,b.y);
    // One mind: one heap, more in it than houses hold on that ground, and no chamber far from the air.
    { const auto& h=o.plans[0].heap; check(h.n>0,"no heap"); int most=0, cells=0, shut=0; const int r=std::max(2,int(17/h.c+.5)); for (int y=r;y<h.n-r;++y) for (int x=r;x<h.n-r;++x) { const int L=h.levels[std::size_t(y*h.n+x)]; if (!L) continue; ++cells; most=std::max(most,L); bool air=false; for (int j=-r;j<=r;++j) for (int i=-r;i<=r;++i) if (i*i+j*j<=r*r+1) air|=!h.levels[std::size_t((y+j)*h.n+x+i)]; shut+=!air; } check(most>2 && cells>50,"a flat heap",most,cells); check(shut==0,"chambers without air",shut); }
    // From a body in numbers: who flies, who stands rooted, and what weight does.
    { Body b; Folk f, h; check(folk(b,f) && f.go==Go::feet,"a walker does not walk"); b.gravityG=2.5; folk(b,h); check(h.bears<f.bears && h.loadKg<f.loadKg,"weight changes nothing",h.bears,f.bears); b.lift=.2; folk(b,h); check(h.go==Go::wing && h.span>0,"wings and no flight"); b.still=true; check(!folk(b,h),"a town of the rooted"); }
    // Friends build round a yard, dry heat closes the gaps and opens the house inwards; neither from a body that asks for neither.
    { const auto count=[](const Plan& q) { int n=0; for (const auto& b:q.blocks) n+=b.patio; return n; }; auto dry=feet; dry.shade=1; auto kin=feet; kin.clan=8; kin.bond=.95; const auto d=live(g,dry,200,20,{200}), k=live(g,kin,200,20,{200}), f=live(g,feet,200,20,{200}); check(count(d.plans[0])>0,"no house open inwards in dry heat"); check(count(f.plans[0])==0,"a house open inwards for nothing",count(f.plans[0]));
      const auto off=[](const Plan& q) { double far=0, n=0; for (const auto& b:q.blocks) if (b.use==Use::home) { double e=1e9; for (const auto& t:q.streets) { const double dx=t.bx-t.ax, dy=t.by-t.ay, u=std::clamp(((b.x-t.ax)*dx+(b.y-t.ay)*dy)/std::max(1e-6,dx*dx+dy*dy),0.,1.); e=std::min(e,std::hypot(t.ax+dx*u-b.x,t.ay+dy*u-b.y)); } far+=e; ++n; } return far/std::max(1.,n); }; check(off(k.plans[0])>off(f.plans[0])*1.15,"no yards behind the street",off(k.plans[0]),off(f.plans[0]));
      Body b; Folk hot, cold; b.warmC=32; b.rainMm=200; folk(b,hot); b.warmC=2; folk(b,cold); check(hot.shade>.5 && hot.sun==0 && cold.sun>.3 && cold.shade==0,"heat and cold ask for the same",hot.shade,cold.sun); }
    std::printf("feet %d in %zu, wing %d in %zu, swim %d in %zu, one mind %d\n",p.people,p.blocks.size(),w.plans[0].people,w.plans[0].blocks.size(),s.plans[0].people,s.plans[0].blocks.size(),o.plans[0].people); if (bad) return 1; std::puts("ok"); return 0;
}
