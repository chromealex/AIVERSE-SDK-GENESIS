// The rockets, orbits and ships of an invented people without a card: what the weight and the air of a planet let up, whole forms, ways without a jump.
#include "Orbits.h"
#include "RocketForm.h"
#include <cstdio>
using namespace genesis::world; namespace fl=aiverse::genesis::rocketry;
static int bad=0; static void want(bool ok, const char* what, double got=0) { if (!ok) { ++bad; std::printf("FAILED %s (%g)\n",what,got); } }

int main() {
    // The Earth: rockets that fly from it weigh 20 to 40 times what they bring up and need 9 to 9.6 km/s, 8 to 12 minutes.
    const auto earth=fl::launch({},7); want(earth.can() && earth.perTonne>14 && earth.perTonne<40,"tonnes for a tonne",earth.perTonne); want(earth.need+earth.spin>8900 && earth.need+earth.spin<9900,"metres a second",earth.need+earth.spin); want(earth.way.back().t>400 && earth.way.back().t<800,"seconds to orbit",earth.way.back().t);
    want(!fl::launch({8.87,6.05e6,9.2e6,737,.0434,0},7).can(),"nothing leaves the ground of Venus"); const auto moon=fl::launch({1.62,1.737e6,0,250,.029,0},7); want(moon.can() && moon.perTonne<3,"a moon",moon.perTonne);
    double was=0; for (double g:{.4,.7,1.,1.3,1.6,2.}) { const auto l=fl::launch({9.81*g,6.371e6*std::sqrt(g),1e5,288,.029,86400},7); want(l.can() && l.perTonne>was,"more weight, a larger rocket",g); was=l.perTonne; } want(!fl::launch({9.81*6,1.6e7,1e5,288,.029,86400},7).can(),"six times our weight holds everybody down");
    // A climb without a jump that ends round and level.
    for (const auto& l:{earth,moon}) { double high=0; for (double t=0;t<l.way.back().t+600;t+=1) { const auto m=l.at(t); want(std::isfinite(m.high) && std::fabs(m.high-high)<9000 && m.high>=0,"a climb without a jump",t); high=m.high; } want(std::fabs(high-l.orbit)<50,"ends in its orbit",high); }
    // Forms: whole, right way up, none too heavy.
    for (unsigned p=1;p<=24;++p) { const auto t=rocket::Taste::of(p); const auto l=fl::launch({},20,t.low,t.high); want(l.can(),"every people finds a rocket",p); const auto r=rocket::build(t,l); const auto pad=rocket::pad(t,r,true); std::size_t n=0; const auto whole=[&](const hamlet::Mesh& m) { n+=m.triangles(); for (auto i:m.index) if (i>=m.points.size()) return false; for (const auto& q:m.points) if (!std::isfinite(q.x+q.y+q.z)) return false; return !m.index.empty(); };
        for (const auto& s:r.stages) want(whole(s.mesh) && s.mesh.low.z>-.6*l.width && s.bell>0,"a stage",p); want(whole(r.top.mesh) && whole(pad.mesh) && whole(pad.arm),"a pad",p); for (int k:{0,1,2}) want(whole(rocket::satellite(t,k,2)),"a satellite",p); for (bool f:{false,true}) want(whole(rocket::ship(t,60,f)),"a ship",p); want(whole(rocket::station(t,40)),"a station",p); want(n<900000,"triangles",double(n)); }
    { const auto t=fl::toMoon(3.986e14,6.571e6,3.844e8,4.9e12,1.757e6); const double k=fl::carried(100,t); want(k>25 && k<45,"of a hundred tonnes at the moon",k); }
    // Ways: a planet with a moon, another planet, all on circles.
    const double sun=1.327e20, mu=3.986e14; const auto on=[](double r, double m, double t, double p) { const double a=std::sqrt(m/(r*r*r))*std::fmod(t*86400,2*kPi*std::sqrt(r*r*r/m))+p; return Vec{std::cos(a),std::sin(a),0}*r; }; const auto place=[&](int i, double t) { return i==0 ? Vec{} : i==1 ? on(1.496e11,sun,t,0) : i==2 ? on(1.496e11,sun,t,0)+on(3.844e8,mu,t,1) : on(2.279e11,sun,t,2); };
    orbits::Sky s; s.star=0; s.from=[&](int a, int b, double t) { return a==1 && b==2 ? on(3.844e8,mu,t,1) : a==2 && b==1 ? on(3.844e8,mu,t,1)*-1. : place(b,t)-place(a,t); }; s.mu=[&](int i) { return i==0 ? sun : i==1 ? mu : i==2 ? 4.9e12 : 4.28e13; }; s.low=[](int i) { return i==0 ? 7e8 : i==1 ? 6.571e6 : i==2 ? 1.757e6 : 3.59e6; };
    for (int target:{2,3}) { const auto v=orbits::voyage(s,1,target,target==3,5,{0,0,1}); const double days=v.trip.time/86400; std::printf("to %d: %.1f days, %.0f m/s\n",target,days,v.trip.all()); want(target==2 ? days>4 && days<6 : days>240 && days<280,"days on the way",days); const auto r=v.round(s,2461400); want(r.back>=r.start+days-1e-6 && r.end>=r.back+days-1e-6,"home before the next start",r.back-r.start);
        // Each step is no longer than a flight at the speed there allows.
        const double step=target==2 ? 20./86400 : 600./86400; Vec old; double worst=0, at=0; int parts=0; const int N=20000; const double span=(r.end-r.start+2)/N; for (int i=0;i<=N;++i) { const double t=r.start-1+span*i; const auto a=v.when(s,t), b=v.when(s,t+step); parts|=1<<a.part; const Vec d=(place(b.about,t+step)+b.at)-(place(a.about,t)+a.at), host=place(1,t+step)-place(1,t); const double speed=length(target==2 ? d-host : d)/(step*86400); if (speed>worst) { worst=speed; at=(t-r.start)/days; } want(length(a.at)>s.low(a.about)*.98,"over the ground",length(a.at)); if (bad>8) return 1; }
        want(worst<(target==2 ? 1.4e4 : 6e4),"no jump, m/s",worst); if (worst>1.1e4) std::printf("fastest %.0f m/s at %.3f of the way\n",worst,at); want(parts==15,"it waits, goes, stays and comes home",parts); }
    std::printf(bad ? "%d failed\n" : "spaceport: all is well\n",bad); return bad ? 1 : 0;
}
