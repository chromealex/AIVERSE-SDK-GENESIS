// Whether what rolls really rolls: radius times angle is the way, a slope pulls it down, flat ground stops it, nothing goes through what stands in the way, a
// beast closed to a wheel opens on its feet, the wheel is round and lies on the ground while it closes; then the three kinds of a herd by the rules of Fauna.h.
//   c++ -std=c++20 -O2 -I. examples/world/rolling_check.cpp -o rolling_check && ./rolling_check
#include "Fauna.h"
#include "../../src/Bestiary.h"
#include <cstdio>
#include <map>
#include <string>

using namespace genesis; using namespace genesis::world; namespace C=aiverse::genesis::creature; using C::V; using C::Q;
namespace {
int bad=0; void check(bool ok, const std::string& what) { if (!ok && ++bad<=40) std::printf("FAIL %s\n",what.c_str()); }
std::string num(double v) { char t[32]; std::snprintf(t,sizeof t,"%.4g",v); return t; }
constexpr double dt=1/60.;
Rolling::Ways ways(Rolling::As as, double radius, double g=9.8, double wind=0, double drag=.05) { Rolling::Ways w; w.as=as; w.radius=radius; w.gravity=g; w.wind=wind; w.drag=drag; return w; }

/// One hoop on an even slope that falls to +y: how far it came, its fastest, whether the turn fits the way and it opened on a whole turn. wall: metres to something in the way.
struct Trip { double way=0, fast=0, seconds=0, slip=0; bool opened=false, whole=true, through=false; };
Trip trip(double fall, double wall, double far, double g=9.8) {
    const auto w=ways(Rolling::As::Hoop,.15,g); Rolling::Ride r; Trip o; double x=0, y=0, yaw=0, path=0; bool began=false; for (;o.seconds<120;o.seconds+=dt) { const double x0=x, y0=y, rolled=r.rolled; const auto at=r.at; const bool goes=!began; Rolling::hoop(r,x,y,yaw,0,far-y,goes || y<far-1,1,dt,w,[&](double, double) { return Rolling::Slope{0,-fall}; },[&](double, double b) { return b<wall; });
        const double step=std::hypot(x-x0,y-y0); path+=step; o.fast=std::max(o.fast,step/dt); if (r.at!=Rolling::Ride::At::Out) o.slip=std::max(o.slip,std::fabs(std::fabs(r.rolled-rolled)-step)); if (r.curl<1 && step>0) o.slip=1; o.through|=y>=wall; began|=r.on();
        if (at==Rolling::Ride::At::Halting && r.at==Rolling::Ride::At::Opening) o.whole=std::fabs(Rolling::turn(w.radius,r.rolled))<1e-3; if (began && !r.on()) { o.opened=true; break; } }
    o.way=y; return o; }

void rides() {
    check(std::fabs(Rolling::turn(.5,.5)-1)<1e-12 && std::fabs(Rolling::turn(.5,-.25)+.5)<1e-12 && std::fabs(Rolling::turn(.2,Rolling::round(.2)*7))<1e-9 && Rolling::turn(0,3)==0,"turn() is the way over the radius");
    const auto flat=trip(0,1e9,1e9), down=trip(.15,1e9,60), up=trip(-.12,1e9,1e9), wall=trip(.10,9,1e9), moon=trip(0,1e9,1e9,1.6);
    const std::pair<const char*,const Trip*> all[]{{"flat",&flat},{"down",&down},{"up",&up},{"wall",&wall},{"moon",&moon}};
    for (const auto& [n,t]:all) { std::printf("hoop %-5s %6.1f m in %5.1f s, fastest %.1f m/s\n",n,t->way,t->seconds,t->fast); check(t->opened,std::string(n)+": it never opens again"); check(t->whole,std::string(n)+": it opens with its feet in the air"); check(t->slip<1e-9,std::string(n)+": it slips by "+num(t->slip)); check(!t->through,std::string(n)+": it went through a wall"); }
    // A push of 2.6 m/s: the ground takes the energy, (1+k) v²/2 = c g s.
    const double want=1.5*2.6*2.6/2/(.035*9.8); check(flat.way>.5*want && flat.way<1.1*want,"on the flat it rolls "+num(flat.way)+" m of "+num(want)); check(flat.fast<2.7,"on the flat it speeds up"); check(down.fast>4,"down a slope it does not speed up: "+num(down.fast)); check(up.way<flat.way*.5,"uphill it rolls as far as on the flat"); check(moon.way>flat.way*2,"on a light moon a push carries no farther"); check(wall.way<9 && wall.way>3,"before a wall it stops at "+num(wall.way));
    const auto w=ways(Rolling::As::Hoop,.2); check(std::fabs(Rolling::pull(w,0,-.1)-(9.8*.1-.035*9.8)/std::sqrt(1.01)/1.5)<1e-9,"a slope pulls by g sin a over 1+k");
}
struct Blown { double x=0, y=0, yaw=0, fast=0, slip=0; };
void winds() {
    const auto flat=[](double, double) { return Rolling::Slope{}; }; const auto open=[](double, double) { return true; };
    const auto run=[&](double wind, double drag, const auto& slope, const auto& may, double seconds) { const auto w=ways(Rolling::As::Ball,.4,9.8,wind,drag); Rolling::Ride r; Blown o; double t=0; for (;t<seconds;t+=dt) { const double x=o.x, y=o.y, rolled=r.rolled; Rolling::ball(r,o.x,o.y,o.yaw,t,dt,w,slope,may); const double step=std::hypot(o.x-x,o.y-y); o.fast=std::max(o.fast,step/dt); o.slip=std::max(o.slip,std::fabs(step-std::fabs(r.rolled-rolled))); if (step>1e-9) o.slip=std::max(o.slip,std::fabs((o.x-x)*std::cos(o.yaw)-(o.y-y)*std::sin(o.yaw))); } return o; };
    const auto calm=run(1.,.18,flat,open,60), breeze=run(4,.18,flat,open,60), storm=run(12,.18,flat,open,60), hill=run(0,.18,[](double, double) { return Rolling::Slope{0,-.3}; },open,20), wall=run(6,.18,flat,[](double x, double y) { return x+y<5; },60);
    std::printf("ball: wind 1 m/s %.1f m, 4 m/s %.1f m, 12 m/s %.1f m (fastest %.1f m/s), down a slope %.1f m\n",std::hypot(calm.x,calm.y),std::hypot(breeze.x,breeze.y),std::hypot(storm.x,storm.y),storm.fast,hill.y);
    check(std::hypot(calm.x,calm.y)<.5,"a ball moves in still air"); check(std::hypot(breeze.x,breeze.y)>10,"a breeze does not move the ball"); check(std::hypot(storm.x,storm.y)>2*std::hypot(breeze.x,breeze.y),"a storm moves it no farther"); check(storm.fast<12*1.75,"it is faster than the wind"); check(hill.y>3 && std::fabs(hill.x)<.5,"without wind it does not roll down a slope"); check(wall.x+wall.y<5,"the ball went through a wall");
    for (const auto& r:{calm,breeze,storm,hill,wall}) check(r.slip<1e-9,"the ball slips by "+num(r.slip));
    const auto w=ways(Rolling::As::Rider,.12); Rolling::Ride r; for (int i=0;i<120;++i) Rolling::ride(r,1,0,dt,w,4); check(std::fabs(r.v-1)<.02 && r.curl==0,"on the flat a rider goes as it pushes"); for (int i=0;i<240;++i) Rolling::ride(r,1,-.15,dt,w,4); check(r.v>1.5 && r.v<=4 && r.curl==1,"down a slope it lets itself run"); for (int i=0;i<240;++i) Rolling::ride(r,0,0,dt,w,4); check(r.v==0 && r.curl==0,"it does not brake");
}

V turned(Q q, V v) { const V u{q.x,q.y,q.z}; return v+C::cross(u,C::cross(u,v)+v*q.w)*2.; }
/// The points of the finest copy with the bones as in one key of Curl.
std::vector<V> closed(const C::Body& b, int key, bool plates) {
    const C::Clip* c=nullptr; for (const auto& q:b.clips) if (q.name=="Curl") c=&q; std::vector<V> o; if (!c) return o; std::vector<Q> turn; std::vector<V> at;
    for (std::size_t i=0;i<b.bones.size();++i) { const auto& n=b.bones[i]; const Q q=c->turns[i][std::size_t(key)]; if (n.parent<0) { turn.push_back(q); at.push_back(n.at+c->root[std::size_t(key)]); } else { const auto p=std::size_t(n.parent); at.push_back(at[p]+turned(turn[p],n.at-b.bones[p].at)); turn.push_back(turn[p]*q); } }
    for (const auto& s:b.copies[0]) if (!plates || s.what==3) for (const auto& p:s.points) { V v; for (int k=0;k<4;++k) if (p.weight[k]>0) { const auto j=std::size_t(p.joint[k]); v=v+(at[j]+turned(turn[j],p.p-b.bones[j].at))*double(p.weight[k]); } o.push_back(v); }
    return o; }
/// The bodies of a few planets' worth of dice.
void bodies(std::map<int,C::Genome>& of) {
    using namespace aiverse::genesis; bestiary::Input in; in.radiusKm=6371; auto& e=in.planet.env; e.ocean_permille=300; e.rain_mm=700; e.temperature_C=17; int seen[4]{}; double egg=0, deep=0;
    for (int i=0;i<5;++i) { in.seed=std::uint64_t(11+i); e.gravity_mg=i==3 ? 600 : i==4 ? 1700 : 1000; for (const auto& s:bestiary::make(in)) { const auto& g=s.genome; if (!g.roll || seen[g.roll]>=4) continue; const auto b=C::make(g); ++seen[g.roll]; of.emplace(g.roll,g); const double R=C::rolling::radius(g); const std::string name="roll "+std::to_string(g.roll)+" of "+num(s.massKg)+" kg";
        check(b.bones.size()<=64,name+": too many bones"); int wheels=0; for (const auto& n:b.bones) wheels+=n.name=="hub" || n.name.rfind("wheel",0)==0; check(wheels==(g.roll==3 ? 2 : 1),name+": no wheel to turn");
        double low=1e9; for (const auto& q:b.copies[0]) for (const auto& p:q.points) low=std::min(low,p.p.y); check(std::fabs(low)<.03*R+.002,name+" stands "+num(low)+" m over the ground");
        if (g.roll==1) { double least=1e9, most=0; const auto ring=closed(b,C::kKeys/2,true); std::map<int,double> rim; for (const auto& p:ring) if (std::fabs(p.x)<g.wide*.2) { const double r=std::hypot(p.y-R,p.z); auto& m=rim[int((std::atan2(p.z,p.y-R)/6.2831853+.5)*36)]; m=std::max(m,r); } for (const auto& [a,r]:rim) { least=std::min(least,r); most=std::max(most,r); } egg=std::max(egg,most/least-1); check(rim.size()>=36 && most/least<1.03 && std::fabs(most/R-1)<.03,name+": the wheel is not round, "+num(least/R)+" to "+num(most/R)+" of its radius");
            for (int k=0;k<C::kKeys;k+=2) { double l=1e9; for (const auto& p:closed(b,k,false)) l=std::min(l,p.y); deep=std::max(deep,std::fabs(l)/R); check(std::fabs(l)<.08*R,name+": as it closes it is "+num(l/R)+" of its radius over the ground, key "+std::to_string(k)); } } } }
    std::printf("bodies: %d hoops, %d balls, %d riders; the wheel out of round by %.1f %%, off the ground while it closes by %.1f %% of its radius\n",seen[1],seen[2],seen[3],egg*100,deep*100); for (int i=1;i<4;++i) check(seen[i]>0,"nobody of roll "+std::to_string(i));
}

/// Hills all round, the sea far below.
struct Hills final : planet::Surface { double radius() const override { return 6371000; } double sea() const override { return 0; } double height(Vec d, double) const override { return 300+5*std::sin(d.y*110000)*std::cos(d.z*90000); } double warmth(Vec) const override { return 15; }
    void fill(const planet::Tile& t, int n, double* h, planet::Cover* c) const override { for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) { *h++=height(t.at(double(i)/n,double(j)/n),1); planet::Cover q; q.grass=90; *c++=q; } } };
void herds() {
    const Hills land; long asked=0; const Fauna::Height ground=[&](Vec d, double& h) { ++asked; h=land.height(d,1); return true; }; const auto answer=[&](Fauna& f) { const auto asks=f.asks(); std::vector<std::uint8_t> b; for (const auto& a:asks) { b.clear(); growFauna(land,a.tile,b); f.give(a.tile,b.data(),b.size()); } };
    for (int roll=1;roll<4;++roll) { Fauna::Kind k; k.beast=0; k.least=3; k.most=5; k.made=true; k.length=roll==2 ? .8 : .7; k.tall=.3; k.speed=k.stride=.4; k.room=Room::guess(k.length,k.tall); k.room.known=true; k.room.wheel=float(roll==2 ? .4 : .14); k.run=k.speed*3; k.runStride=k.stride; k.wheel=ways(Rolling::As(roll),k.room.wheel,9.8,4,.18);
        const Vec at=planet::direction(10,20); Fauna f; f.set(land.radius(),7,{k}); std::map<std::uint32_t,Beast> was; double path=0, slip=0, fast=0, tucked=0, seconds=0; int times=0; f.seek(0,at); Fauna::Found met; for (int i=0;i<2000 && !f.found(met);++i) { f.step(at,at,1e6,0,ground); answer(f); } check(met.kind==0,"nobody of roll "+std::to_string(roll)); if (met.kind) continue;
        for (int i=0;i<60*240;++i) { const auto& all=f.step(met.dir,met.dir,20,dt,ground); answer(f); if (i<120) asked=0; if (i<120) { was.clear(); for (const auto& b:all) was[b.id]=b; continue; }
            for (const auto& b:all) { const auto w=was.find(b.id); if (w!=was.end()) { const double step=planet::length(b.dir-w->second.dir)*land.radius(), turn=(b.rolled-w->second.rolled)*b.size; const bool rolls=roll!=1 || (b.curl>=1 && w->second.curl>=1 && b.rolled!=0); if (rolls && step<2 && planet::length(b.dir-met.dir)*land.radius()<Fauna::kNear-50) { path+=step; slip=std::max(slip,std::fabs(std::fabs(turn)-step)); fast=std::max(fast,step/dt); } if (roll==1 && b.curl>0 && b.curl<1) check(step<1e-6,"a hoop moves while it closes"); times+=b.curl>0 && w->second.curl<=0; tucked+=b.curl; seconds+=dt; } was[b.id]=b; } }
        std::printf("herd %d: %.0f m rolled in %.0f animal seconds, fastest %.1f m/s, closed or tucked %d times, %.1f %% of the time, slip %.2g mm, the ground asked %.2f times a picture for each\n",roll,path,seconds,fast,times,100*tucked*dt/std::max(seconds,1e-9),slip*1000,double(asked)*dt/std::max(seconds,1e-9)); check(double(asked)*dt<.8*seconds,"herd "+std::to_string(roll)+" asks for the ground too often"); check(path>(roll==3 ? 20 : 30),"herd "+std::to_string(roll)+" hardly rolls: "+num(path)); check(slip<1e-3,"herd "+std::to_string(roll)+" slips by "+num(slip)); check(fast<20,"herd "+std::to_string(roll)+" leaps"); }
}
}
int main() { rides(); winds(); std::map<int,C::Genome> of; bodies(of); herds(); std::printf("%d faults\n",bad); return bad!=0; }
