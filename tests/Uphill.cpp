// What it costs to get to a place on uneven ground (src/Uphill.h, docs/uphill.md).
#include "Uphill.h"
#include <chrono>
#include <cstdio>

using namespace aiverse::genesis;
int main() {
    int bad=0; const auto check=[&](bool ok, const char* what) { if (!ok) { std::printf("BAD: %s\n",what); ++bad; } };
    later::Folk us; us.hand=1; const auto w=uphill::way(us);
    // Laden people on a hill path of one in four gain some 300 to 500 metres in an hour.
    const double gain=.25/w.pace(.25,0)*3600; std::printf("a slope of .25: %.0f m of height an hour, with a load %.0f\n",gain,.25/w.pace(.25,w.loadKg)*3600); check(gain>300 && gain<700,"as fast uphill as hikers"); check(w.pace(.2,w.loadKg)>w.pace(.2,0) && w.pace(.3,0)>w.pace(.1,0) && w.pace(.1,0)>=w.pace(0,0),"steeper and heavier is slower");
    // A table hill 80 m high, its walls one in 1, 2 and 6; from a street 300 m away.
    constexpr int n=120; const double cell=8; const auto hill=[&](double wall) { std::vector<float> h(n*n); for (int y=0;y<n;++y) for (int x=0;x<n;++x) { const double r=std::hypot(x-70,y-60)*cell; h[std::size_t(y*n+x)]=float(std::clamp((200-r)*wall,0.,80.)); } return h; }; const std::vector<int> from{60*n+10}; const int top=60*n+70, flat=119*n+30;
    const auto t0=std::chrono::steady_clock::now(); const auto h1=hill(.3), h2=hill(1.4), h6=hill(6); const uphill::Field a(w,n,cell,h1,from), b(w,n,cell,h2,from), c(w,n,cell,h6,from); const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count()/3; std::printf("%.0f ms a field of %d cells\n",ms,n*n);
    const auto told=[&](const char* what, const uphill::Way& q, const uphill::Field& f) { std::printf("%s: %.0f s there and back, %.0f h to build, %.0f h a year for each of 50; as far on the flat %.0f s\n",what,f.seconds[top],f.built[top],uphill::hours(q,f.seconds[top],f.built[top],50),f.seconds[flat]); }; told("gentle hill",w,a); told("steep hill",w,b);
    check(a.built[top]==0 && a.seconds[top]>a.seconds[flat],"a gentle hill needs no path but costs breath"); check(b.built[top]>0 && b.seconds[top]<uphill::kNever,"a steep one is climbed by steps or a winding path, and that is work"); check(uphill::hours(w,b.seconds[top],b.built[top],5)>uphill::hours(w,b.seconds[top],b.built[top],500),"many share it");
    check(!(c.seconds[top]<uphill::kNever),"nobody on foot gets up a wall"); check(c.seconds[flat]<uphill::kNever,"round it they do"); { int i=top, k=0; while (b.before[std::size_t(i)]>=0 && ++k<n*n) i=b.before[std::size_t(i)]; check(i==from[0],"the path leads back to the street"); }
    auto late=us; late.liftM=50; late.hand=25; const auto lift=uphill::way(late); const uphill::Field d(lift,n,cell,h6,from); told("wall, with engines",lift,d); check(d.seconds[top]<uphill::kNever && d.built[top]>0,"engines raise them, and that has its price");
    auto bird=us; bird.kg=12; bird.watts=22; bird.flyMps=13; bird.walkMps=.6; bird.who.moves=hollows::Moves::Flies; const auto wing=uphill::way(bird); const uphill::Field e(wing,n,cell,h6,from); std::printf("a flier of 12 kg: %.2f m/s up, %.0f flights for a load\n",wing.riseMps,wing.flights); told("wall, on wings",wing,e); check(e.seconds[top]<uphill::kNever && e.air[top] && e.built[top]==0,"wings need no path"); check(e.seconds[top]>1.5*e.seconds[flat],"but height is dear to them too");
    auto wet=h1; for (int y=0;y<n;++y) wet[std::size_t(y*n+30)]=std::nanf(""); check(!(uphill::Field(w,n,cell,wet,from).seconds[top]<uphill::kNever),"nobody walks through water"); check(uphill::Field(wing,n,cell,wet,from).seconds[top]<uphill::kNever,"but some fly over it"); check(ms<400,"quick enough for a page");
    std::printf(bad ? "%d BAD\n" : "ok\n",bad); return bad;
}
