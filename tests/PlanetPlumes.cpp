// Mouths of eruptions on moons (examples/planet/Plumes.h): tiles meet, both ways to ask give one ground, geysers stand on their cracks,
// nothing is changed far from them, and the plumes of Europa are never called more than suspected.
#include "../examples/planet/Plumes.h"
#include <cstdio>
#include <string>

using namespace genesis::planet;
namespace {
int failures=0;
void check(bool ok, const std::string& what, double value=0) { if (ok) return; ++failures; std::fprintf(stderr,"FAILED %s: %g\n",what.c_str(),value); }
/// A slow swell, the same however fine it is asked.
struct Swell final : Surface {
    double R; explicit Swell(double r) : R(r) {}
    static double of(Vec d) { return 300*std::sin(d.x*9)*std::cos(d.z*7); }
    double radius() const override { return R; }
    double sea() const override { return -1e30; }
    double warmth(Vec) const override { return -180; }
    double height(Vec d, double) const override { return of(normalize(d)); }
    void fill(const Tile& t, int n, double* h, Cover* c) const override { for (int j=0;j<n+3;++j) for (int i=0;i<n+3;++i) { h[j*(n+3)+i]=of(normalize(t.at(double(i-1)/n,double(j-1)/n))); c[j*(n+3)+i]={}; } }
};
constexpr int n=32, row=n+3;
struct Baked { std::vector<double> h=std::vector<double>(row*row); std::vector<Cover> c=std::vector<Cover>(row*row); double at(int i, int j) const { return h[std::size_t((j+1)*row+i+1)]; } };
Baked bake(const Surface& s, Tile t) { Baked b; s.fill(t,n,b.h.data(),b.c.data()); return b; }
Tile tileAt(Vec d, int level) { double a=0, b=0; const int face=faceOf(d,a,b); const double q=std::ldexp(1.,level-1); return {face,level,std::int32_t(std::floor((a+1)*q)),std::int32_t(std::floor((b+1)*q))}; }

void ground(const char* name, double R, const std::vector<Vec>& places) {
    const auto s=Vented::over(std::make_unique<Swell>(R),name); const std::string who=name;
    check(dynamic_cast<const Vented*>(s.get())!=nullptr,who+": has its mouths");
    double most=0;
    for (const Vec& p:places) for (const int level:{6,10,13,17}) {
        const Tile t=tileAt(p,level); const Baked one=bake(*s,t); const double step=t.side(R)/n;
        if (t.x+1<(1<<level)) { const Baked next=bake(*s,{t.face,level,t.x+1,t.y}); double off=0; for (int j=0;j<=n;++j) off=std::max(off,std::fabs(one.at(n,j)-next.at(0,j))); check(off<1e-3,who+": neighbours meet at level "+std::to_string(level),off); }
        for (int j=0;j<=n;j+=5) for (int i=0;i<=n;i+=5) {
            const Vec d=normalize(t.at(double(i)/n,double(j)/n)); const double a=one.at(i,j), b=s->height(d,step);
            check(std::isfinite(a) && std::fabs(a-b)<1e-3,who+": fill and height agree at level "+std::to_string(level),a-b); most=std::max(most,std::fabs(a-Swell::of(d))); }
    }
    check(most>20 && most<900,who+": mouths are deep, and not too deep",most);
    const Vec far=direction(60,170); check(s->height(far,1)==Swell::of(far),who+": elsewhere the ground is as it was");
}
}

int main() {
    const auto& jets=jetsOfEnceladus(); check(jets.size()==100,"geysers of Enceladus",double(jets.size()));
    const auto& s=Stripes::get(); std::vector<Vec> some; std::size_t on=0;
    for (std::size_t i=0;i<jets.size();++i) {
        const auto& j=jets[i]; check(latitude(j.at)<-65,"a geyser is near the south pole",latitude(j.at)); check(j.strength>.1f && j.strength<1.6f,"its strength",j.strength);
        const double tilt=std::acos(std::clamp(dot(j.axis,j.at),-1.,1.))*180/kPi; check(tilt<30.01,"its tilt",tilt);
        if (j.crack>=0) { ++on; const auto q=s.nearest(j.at,2000); check(q.crack>=0 && std::fabs(q.away-Stripes::sway(q.along,q.crack))<60,"a geyser stands on its open crack, off by, m",q.away-Stripes::sway(q.along,q.crack)); }
        if (i%23==0) some.push_back(j.at);
    }
    check(on>80,"most stand on the great cracks",double(on));
    for (int c=0;c<s.size();++c) check(s.length_(c)>30e3 && s.length_(c)<250e3,"length of a stripe",s.length_(c));
    ground("Enceladus",252100,some);
    std::vector<Vec> io, triton; int suspected=0;
    for (const auto& p:kPlumes) {
        const std::string body=p.body, id=body+" "+p.id; check(std::fabs(p.lat)<=90 && p.lon>=-180 && p.lon<=360 && p.tall>0 && p.wide>0,id+": a place and a size");
        check((body=="europa")==(p.proof==Plume::Suspected),id+": only those of Europa are suspected, and all of them"); suspected+=p.proof==Plume::Suspected;
        if (body=="io" && p.lava<30e3 && p.lava>0) io.push_back(direction(p.lat,p.lon));
        if (body=="triton") triton.push_back(direction(p.lat,p.lon));
    }
    // Loki Patera: a level floor under its shores, the island stands over it, and the shore is where the picture has it.
    {
        const auto io1=Vented::over(std::make_unique<Swell>(1821600),"Io"); const Plume* loki=nullptr; for (const auto& p:kPlumes) if (std::string(p.id)=="loki") loki=&p;
        const auto a=lakeOf(*loki,1821600); const auto at=[&](double x, double y) { return io1->height(normalize(a.up+a.east*(x/1821600)+a.north*(y/1821600)),30); };
        check(std::fabs(latitude(a.up)-13.02)<.1 && std::fabs(longitude(a.up)-51.17)<.1,"middle of Loki Patera",latitude(a.up));
        const double floor=at(20e3,-75e3); check(std::fabs(at(-35e3,-72e3)-floor)<2 && std::fabs(at(72e3,10e3)-floor)<2,"the floor of Loki is level, m",at(72e3,10e3)-floor);
        check(at(-10e3,10e3)-floor>100 && at(0,-125e3)-floor>100,"its island and its shore stand over it, m",at(-10e3,10e3)-floor);
        check(shoreOfLake(0,-80e3,1e5,true)>0 && shoreOfLake(0,-110e3,1e5,true)<0 && shoreOfLake(-9e3,6e3,1e5,true)<0,"the shore of Loki");
    }
    check(suspected==3,"candidates on Europa",suspected);
    for (const auto& p:kPlumes) if (std::string(p.id)=="loki") { const auto a=lakeOf(p,1821600); for (const double y:{-98e3,-75e3,-45e3,20e3}) io.push_back(normalize(a.up+a.north*(y/1821600))); }      // over shore, melt and island of Loki
    ground("Io",1821600,io); ground("Triton",1353400,triton);
    // Europa: its cracks are drawn. Every jet stands on the floor of the crack, and beside it the ground is as it was.
    { const auto e=Vented::over(std::make_unique<Swell>(1560800),"Europa"); check(dynamic_cast<const Vented*>(e.get())!=nullptr,"Europa has its cracks"); const Swell bare(1560800); int n=0;
      for (std::size_t i=0;i<std::size(kPlumes);++i) if (kPlumes[i].kind==Plume::Vapour) { const auto& c=Cleft::of(i); check(c.jets.size()==14,"jets of a crack",double(c.jets.size()));
        for (const auto& j:c.jets) { const double low=e->height(j.at,1), rim=e->height(normalize(j.at+c.over*(330/1560800.)),1); check(rim-low>60 && rim-low<220,"a jet of Europa stands in its crack",rim-low); ++n; }
        const Vec far=normalize(c.axes.up+c.over*(3000/1560800.)); check(std::fabs(e->height(far,1)-bare.height(far,1))<1,"3 km aside the ground is untouched"); }
      check(n==42,"jets of Europa",n); }
    // Enceladus: a jet stands on the line where the crack is dug, not beside it.
    for (const auto& j:jetsOfEnceladus()) if (j.crack>=0) { const auto q=Stripes::get().nearest(j.at,2000); check(q.crack==j.crack && std::fabs(q.away-Stripes::sway(q.along,q.crack))<4,"a geyser stands in its crack",q.away-Stripes::sway(q.along,q.crack)); }
    if (!failures) std::printf("plumes: %zu geysers, %zu on the stripes\n",jets.size(),on);
    return failures ? 1 : 0;
}
