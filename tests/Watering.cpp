// Water that is led to fields (src/Watering.h): it only runs down, it is brought through a rise, out of the ground, up from a lake with force enough and off the slopes when it rains, and not at all where it does not pay.
#include "../src/Watering.h"
#include <cstdio>
using namespace aiverse::genesis; using namespace aiverse::genesis::watering;
static int bad=0; static void sure(bool is, const char* what) { if (!is) { std::printf("NOT: %s\n",what); ++bad; } }
template<class High> static Land ground(int n, double cell, dig::Kind kind, High&& high) { Land l; l.make(n,cell); for (int k=0;k<n*n;++k) { l.z[std::size_t(k)]=float(high(l.x(k),l.y(k))); l.kind[std::size_t(k)]=std::uint8_t(kind); } return l; }
static Sky year(double rain, double thirst) { Sky s; for (std::size_t m=0;m<12;++m) { s.rainMm[m]=rain/12; s.thirstMm[m]=thirst/12; } return s; }
static std::vector<Field> fields(int across, int along, double x, double y) { std::vector<Field> f; for (int j=0;j<along;++j) for (int i=0;i<across;++i) f.push_back({x+i*40.,y+j*40.,1300}); return f; }
static double mean(const Plan& p) { double s=0; for (const double v:p.share) s+=v; return s/double(p.share.size()); }
static void holds(const Land& l, const Plan& p, const Purse& purse) {
    for (const auto& w:p.works) { sure(w.pays(purse),"it pays"); double use=0; for (const auto& s:w.served) { use+=s.m3s; sure(s.after>s.before,"who gets water gains by it"); } sure(w.m3s>=use-1e-9,"what is taken is what arrives and what is lost");
        for (const auto& q:w.way) { sure(q.level1<=q.level0+1e-4,"water never runs up"); sure(l.apart(q.from,q.to)<l.cell*1.5 && q.from!=q.to,"a way goes from neighbour to neighbour"); sure(!l.shut[std::size_t(q.to)],"nobody digs through a house"); sure(q.deep>0 && q.wide>0 && q.hours>0 && q.m3>0,"a way has a size and costs work"); if (q.way==Way::Hollow) sure(q.bed>1.5,"a hollow lies deep enough to stand"); }
        for (const auto& q:w.lifts) sure(q.to>q.from && q.hoursYear>0,"lifting goes up and costs work each year"); } }
int main() {
    const dig::Folk folk; const dig::Means bare, iron{1.6e9}, force{1.6e9,2e4,3e3,3,2e4,.08,.6}; Purse purse; purse.spare=1e5;
    // Rain and no rain.
    const auto loam=dig::soil(dig::Kind::Loam); sure(harvest(year(1500,900),0,loam).share>.95,"where it rains enough a field wants nothing"); sure(harvest(year(60,1500),0,loam).share<.3 && harvest(year(60,1500),1e9,loam).share>.99,"a dry one gives all with water"); { Sky s=year(0,1500); s.rainMm[2]=120; s.rainMm[3]=140; s.rainMm[4]=60; sure(harvest(s,1e9,loam,When::Rain).share>harvest(s,0,loam).share+.1,"what runs off the slopes helps"); }
    // A lake to the west behind a rise.
    const auto sky=year(96,1560); const auto plots=fields(8,15,60,-270); double before=0; for (const double rise:{0.,3.,8.}) { auto l=ground(64,14,dig::Kind::Soft,[&](double x, double) { return x<-250 ? 33. : 30-.01*x+rise*dmath::exp(-(x+80)*(x+80)/3200); }); for (int k=0;k<l.n*l.n;++k) if (l.x(k)<-250) { l.open[std::size_t(k)]=33; l.gives[std::size_t(k)]=.3f; l.pool[std::size_t(k)]=0; } for (int k=0;k<l.n*l.n;++k) if (std::fabs(l.x(k)+20)<20 && std::fabs(l.y(k)-40)<60) l.shut[std::size_t(k)]=1; l.drain();
        const auto p=lead(l,sky,folk,iron,plots,purse); holds(l,p,purse); sure(mean(p)>.95,"all fields get water from the lake"); double hours=0, deep=0; for (const auto& w:p.works) { hours+=w.hours; for (const auto& q:w.way) deep=std::max(deep,q.bed); } sure(hours>before*.98,"a rise in the way costs work"); before=hours; if (rise>5) sure(deep>4,"they go through it"); std::printf("rise %.0f m: %.0f h, bed to %.1f m, harvest %.2f\n",rise,hours,deep,mean(p));
        const auto q=lead(l,sky,folk,iron,plots,purse); sure(q.works.size()==p.works.size() && q.share==p.share && (p.works.empty() || q.works[0].hours==p.works[0].hours),"the same land gives the same ways"); const auto total=sum(p,plots,purse); sure(total.m2>1.5e5 && total.hoursM2>0 && total.hoursM2<purse.worth,"the sum of it");
        const auto price=offer(l,sky,folk,iron,purse,20000); const auto near=price.at(-200,0), far=price.at(300,0); sure(near.hoursM2<far.hoursM2 && near.pays && near.more>.5,"water is dearer far from the lake"); }
    // A lake six metres below: worth it only with force that is not their own.
    { auto l=ground(64,14,dig::Kind::Loam,[](double, double y) { return y<-330 ? 22. : 34.; }); for (int k=0;k<l.n*l.n;++k) if (l.y(k)<-330) { l.open[std::size_t(k)]=22; l.gives[std::size_t(k)]=5; l.pool[std::size_t(k)]=0; } l.drain(); Purse poor=purse; poor.spare=4e3; const auto a=lead(l,sky,folk,bare,fields(6,4,-100,-80),poor), b=lead(l,sky,folk,force,fields(6,4,-100,-80),poor); holds(l,b,poor); sure(mean(b)>mean(a)+.3,"with force from outside water climbs"); std::printf("twelve metres up: %.2f by hand, %.2f with force\n",mean(a),mean(b)); }
    // Water in sand under a slope, and wet land where nobody does anything.
    { auto l=ground(64,14,dig::Kind::Sand,[](double, double y) { return 40+.015*y; }); for (std::size_t k=0;k<l.z.size();++k) l.table[k]=l.z[k]-3; l.drain(); const auto p=lead(l,sky,folk,iron,fields(4,3,-60,-150),purse); holds(l,p,purse); sure(!p.works.empty() && p.works[0].digs>3 && mean(p)>.3,"out of the ground"); std::printf("out of the ground: %zu works, the first %.1f m down, harvest %.2f\n",p.works.size(),p.works.empty() ? 0. : p.works[0].digs,mean(p)); sure(lead(l,year(1500,900),folk,iron,fields(4,3,-60,-150),purse).works.empty(),"where it rains nobody digs for water"); }
    std::printf(bad ? "%d bad\n" : "ok\n",bad); return bad!=0;
}
