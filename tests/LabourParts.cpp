// How a machine at work is drawn, examples/world/LabourBody.h, LabourSplit.h and LabourPost.h: every moment of its round has the same points, taken apart into what moves as a whole it is the same body
// again, and where it stands and goes is one line without a leap. No renderer.
#include "../examples/world/LabourBody.h"
#include "../examples/world/LabourSplit.h"
#include "Peoples.h"

#include <cstdio>

namespace ag=aiverse::genesis; namespace lb=ag::labour; namespace wk=genesis::world::works; namespace wain=genesis::world::wain; using V=genesis::world::camp::V;

int main() {
    int bad=0; const auto need=[&](bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAILED: %s\n",what); } }; constexpr double kTau=2*genesis::planet::kPi;
    // Two bars on hinges, one on the end of the other, and a sheet between them that nothing rigid can follow.
    const auto two=[&](double turn, double) { wain::Mesh m; const double a=.6*std::sin(turn), b=1.1*std::cos(turn); const V o{0,0,1}, e=V{std::cos(a)*2,0,1+std::sin(a)*2}, f{e.x+std::cos(a+b),0,e.z+std::sin(a+b)}; m.lead={0,1,0}; const genesis::world::hamlet::Stuff s{}; using genesis::world::camp::operator-; m.turned(o,e-o,{{0,0},{.1,0},{.08,2},{0,2}},14,{.5,.5,.5},s); m.turned(e,f-e,{{0,0},{.07,0},{.05,1},{0,1}},14,{.5,.5,.5},s); m.block({0,0,.1},{1,1,.1},{.3,.3,.3},s); return m; };
    const auto whole=wk::split(two,0); int swings=0, still=0; for (const auto& p:whole.pieces) { swings+=p.how==wk::Piece::Swings; still+=p.how==wk::Piece::Still; } need(swings==2 && still==1 && whole.film.size()==2*std::size_t(wk::Piece::kSwings),"two bars on hinges are not two pieces that swing");
    const auto worst=[&](const wk::Model& m, const auto& make) { double far=0; for (int h=0;h<wk::Piece::kSwings;h+=5) { const auto at=make(kTau*h/wk::Piece::kSwings,0.); for (const auto& p:m.pieces) if (p.how==wk::Piece::Swings) { const auto& a=m.film[std::size_t(p.axis+h)]; for (std::uint32_t i=0;i<p.count[0];i+=7) { const auto j=m.index[p.from[0]+i]; const auto& q=m.points[j].p; const auto& w=at.points[j]; const double x=a[0]*q.x+a[3]*q.y+a[6]*q.z+a[9]-w.x, y=a[1]*q.x+a[4]*q.y+a[7]*q.z+a[10]-w.y, z=a[2]*q.x+a[5]*q.y+a[8]*q.z+a[11]-w.z; far=std::max(far,std::sqrt(x*x+y*y+z*z)); } } } return far; };
    need(worst(whole,two)<.004,"what swings is not where it was made");
    {   // The same for the arm of one people, before and after they press liquids into pipes.
        const auto q=peoples::all()[0]; const auto home=ag::phenomena::with(q.home,q.seed); const auto story=ag::choice::live(home,-10000,9000); const ag::goods::Years years(home,story,q.seed); ag::goods::Frame f; const auto& g=q.home.ground; f.massKg=g.bodyKg; f.heightM=1.7*std::cbrt(f.massKg/65); f.gravityG=g.gravityG; f.loadKg=22*std::pow(f.massKg/66,.67)/f.gravityG; f.foodW=110*std::pow(f.massKg/66,.75); const auto life=ag::devise::unfold(years,f);
        for (const double year:{-2200.,-2100.}) { const auto t=years.at(year); const auto found=life.at(year); const auto a=lb::asked(t,f,lb::sharing(t))[std::size_t(lb::Job::Hole)]; const auto m=lb::machines(t,f,a,&found)[0]; const auto r=lb::form(m,a,t,f); need(r.can && m.stroke==lb::Stroke::Scoop,"no arm to draw"); if (!r.can) continue; const auto make=[&](double turn, double rolled) { return wk::body(m,r,a,t,f,turn,rolled); };
            const auto first=make(0,0); need(first.points.size()>10000,"an arm of a few faces"); for (const auto& p:first.points) if (!std::isfinite(p.x+p.y+p.z)) { need(false,"a point nowhere"); break; } for (const double turn:{.7,2.,3.3,4.6,5.9}) need(make(turn,0).points.size()==first.points.size(),"a moment of the round has other points than the first");
            const auto parts=wk::split(make,wk::strideOf(m,r)); int n=0, flips=0, shifts=0; for (const auto& p:parts.pieces) { n+=p.how==wk::Piece::Swings; flips+=p.how==wk::Piece::Flips; shifts+=p.how==wk::Piece::Shifts; } std::printf("%.0f: %d swing, %d go to and fro, %d change their shape\n",year,n,shifts,flips); need(n>=3 && n<130,"the arm is not a handful of pieces"); need(worst(parts,make)<.15,"the arm in pieces is not the arm");      // a bolt may be turned on its place } }
    {   // To and fro over a field: no leap, every lane once each way.
        wk::Post p; p.lanes=4; p.run=20; p.wide=2; p.pace=1.5; p.side=1; p.turn=.7; p.goes=1; p.front=1; p.back=-1; auto was=wk::pose(p,0); int seen=0; const int before=bad; for (double s=.1;s<400;s+=.1) { const auto now=wk::pose(p,s); need(std::hypot(now.x-was.x,now.z-was.z)<.2,"it leaps across its field"); seen|=1<<now.lane; was=now; if (bad!=before) break; } need(seen==255,"a lane is left out");
        const auto l=wk::lie(p,wk::pose(p,0),[](double x, double z) { return .1*x+.05*z; }); need(std::fabs(std::hypot(std::tan(l.climb),std::tan(l.lean))-std::hypot(.1,.05))<.004,"it does not lie as its ground does"); }
    std::puts(bad ? "labour_parts: FAILED" : "labour_parts: ok"); return bad ? 1 : 0;
}
