// The small parts, src/Fittings.h: seams hold what pulls at them, springs give as far as they are asked to, drives stay cool, seats fit whoever sits on them.
#include "../src/Fittings.h"
#include "Peoples.h"

#include <cstdio>
#include <string>

using namespace aiverse::genesis;
int main() {
    int bad=0; const auto need=[&](bool ok, const std::string& who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who.c_str(),what); } }; using goods::Make;
    for (const auto& q:peoples::all()) { const auto home=phenomena::with(q.home,q.seed); const auto story=choice::live(home,-10000,9000); const goods::Years years(home,story,q.seed); goods::Frame f; f.massKg=q.home.ground.bodyKg; f.gravityG=q.home.ground.gravityG; const double g=f.gravityG*9.80665; const auto b=trim::bodyOf(f);
        for (const double year:{-4000.,1000.,7000.}) { const auto t=years.at(year); const auto who=std::string(q.name)+" "+std::to_string(int(year));
            for (int i=0;i<goods::kMakes;++i) { const auto& m=t.stuff[std::size_t(i)]; if (m.price<=0 || m.pa<1e7) continue; const double thick=.002, pulls=.05*m.pa/trim::kSafe*thick; const auto j=trim::joint(t,Make(i),thick,pulls), k=trim::joint(t,Make(i),thick,pulls*3); need(j.how==trim::Join::Grown || j.lapM>0,who,"a seam without a lap");
                if (j.how==trim::Join::Rivet) { const double shear=trim::kPi/4*j.acrossM*j.acrossM*.6*m.pa*j.rows/j.pitchM; need(shear>pulls,who,"rivets shear"); need(j.pitchM>=3*j.acrossM*.999,who,"holes run into each other"); need(k.pitchM/k.rows<=j.pitchM/j.rows*1.001,who,"three times the pull and no more rivets"); } }
            const int frame=std::max(cabin::stiffest(t,0),0); const auto light=trim::seat(t,b,g,frame), heavy=trim::seat(t,{b.tallM,b.kg*2,b.reachM,b.gripM},g,frame); need(b.kg*g*.75/(light.wide*light.deep)<4100,who,"a seat that hurts"); need(heavy.tubeM>=light.tubeM && heavy.wide*heavy.deep>=light.wide*light.deep-1e-9,who,"the heavier sits on the smaller seat");
            const auto small=trim::drive(t,500,10,1.2,2), big=trim::drive(t,20000,10,1.2,2), still=trim::drive(t,20000,10,.02,2); need(big.acrossM>small.acrossM,who,"a drive forty times as strong is no larger"); need(still.coolM2>big.coolM2,who,"thin air cools no worse"); need(big.fins==0 || big.finM>0,who,"fins of no depth");
            need(trim::lamp(t,20,5,1).reachM>trim::lamp(t,5,5,1).reachM,who,"the faster sees no farther"); const auto s=trim::spring(t,1500,10,.02,g,true,.3); need(s.travelM>0 && s.wireM>0 && s.turns>0,who,"a spring that is none");
            // Bare bodies of a works: every part sits on a piece that is there, a shaft has two bearings, a hot box fins, and what turns fast a guard.
            using P=trim::Piece; using W=trim::Fitted::What; const std::vector<P> bare{{P::Kind::Box,{},{1,0,0},{2,1,1.2},frame,3000,9000,0,.003},{P::Kind::Shaft,{},{1,0,0},{1.5,.05,.05},frame,4000,0,10,.0},{P::Kind::Wheel,{},{1,0,0},{.1,.8,.8},frame,2000,0,10,0},{P::Kind::Rod,{},{0,0,1},{2,.08,.08},frame,5000,0,0,0}}; std::array<std::array<int,7>,4> have{}; for (const auto& o:trim::fitted(t,b,bare,1.2)) { need(o.on>=0 && o.on<4,who,"a part on nothing"); ++have[std::size_t(o.on)][std::size_t(o.what)]; need(std::fabs(o.at[0])<=bare[std::size_t(o.on)].size[0]/2+1e-9,who,"a part beside its piece"); need(o.size[0]>0,who,"a part of no size"); }
            need(have[1][int(W::Bearing)]==2 && have[1][int(W::Guard)]==1 && have[2][int(W::Guard)]==1 && have[3][int(W::Bolt)]==2 && have[0][int(W::Fin)]==1 && have[0][int(W::Hatch)]==1,who,"a works that cannot run"); } }
    std::puts(bad ? "fittings: FAILED" : "fittings: ok"); return bad ? 1 : 0;
}
