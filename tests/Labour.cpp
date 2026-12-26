// The machines a people works with, src/Labour.h and src/LabourForm.h: they do no more than their force allows, stand, hold and see their edge, and on Earth they come in the order they came in.
// Run with a word to see all of them.
#include "../src/LabourForm.h"
#include "Peoples.h"

#include <cstdio>
#include <future>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace lb=aiverse::genesis::labour; namespace go=aiverse::genesis::goods;

struct Seen { int bad=0; std::string text; std::map<std::pair<int,int>,lb::Machine> best; };

static Seen look(const peoples::People& q, const std::vector<double>& when) {
    Seen o; const auto need=[&](bool ok, const std::string& who, const char* what) { if (!ok) { ++o.bad; o.text+="FAILED "+who+": "+what+"\n"; } };
    const auto home=aiverse::genesis::phenomena::with(q.home,q.seed); const auto story=aiverse::genesis::choice::live(home,-10000,9000); const go::Years years(home,story,q.seed);
    go::Frame f; f.massKg=q.home.ground.bodyKg; f.heightM=1.7*std::cbrt(f.massKg/65); f.gravityG=q.home.ground.gravityG; f.loadKg=22*std::pow(f.massKg/66,.67)/f.gravityG; f.foodW=110*std::pow(f.massKg/66,.75); const auto life=aiverse::genesis::devise::unfold(years,f); namespace ac=aiverse::genesis::actuate;
    for (const double year:when) { const auto t=years.at(year); const auto found=life.at(year); const auto able=ac::can(t,f,&found); const auto asked=lb::asked(t,f,lb::sharing(t));
        for (const auto& a:asked) { const auto all=lb::machines(t,f,a,&found); const auto& m=all.front(); const std::string who=std::string(q.name)+" "+std::to_string(int(year))+", "+lb::kJobSaid[std::size_t(a.job)].en; o.best[{int(year),int(a.job)}]=m;
            need(m.no==lb::No::None && m.year<=m.bareYear*1.0001 && std::isfinite(m.year),who,"worse than bare hands"); char line[400]; std::snprintf(line,sizeof line,"%-46s %8.0f kg %9.0f W, %.2f wide, r %.2f, %s\n",who.c_str(),m.kg(),m.watts,m.wide,m.r,lb::told(m,false).c_str()); o.text+=line; if (!m.id) continue;
            const double g=t.state.ground.gravityG*9.80665; const auto &body=t.of(m.body), &edge=t.of(m.edge); need(body.price>0 && edge.price>0,who,"of a stuff nobody has"); need(edge.hard*1.001>=.375*a.hard,who,"an edge that gives way before the matter does");
            // What leaves the machine is not more than went in: matter taken off at its own toughness, with half the chips as thick as may be.
            if (a.lies==lb::Lies::Hangs) need(m.flow*g*a.high<=m.watts*1.001,who,"raises more than its force can"); else if (a.job!=lb::Job::Reap) need(m.flow*a.tough*.8<=m.watts*1.001,who,"cuts more than its force can");
            if (a.lies==lb::Lies::Field && !m.beast && m.crew && m.fuel!=lb::Fuel::Food && m.foot!=lb::Foot::Thread) need(m.pull<=(m.kg()+m.holdKg+f.massKg*1.4)*g*1.2,who,"pulls harder than its feet can hold");
            need(m.fuel!=lb::Fuel::Town || a.lies==lb::Lies::Fed || a.lies==lb::Lies::Hangs || m.foot==lb::Foot::Thread,who,"the force of the town in the field without a thread");
            const auto r=lb::form(m,a,t,f); need(r.can,who,"no form"); if (r.can && (a.lies==lb::Lies::Fed || a.lies==lb::Lies::Hangs)) { need(r.frame.bar.size()>=3 && std::isfinite(r.frame.kg) && r.frame.kg>0,who,"stands on nothing"); need(r.drive.keeps>.3 && r.drive.links.size()<=4,who,"a drive that eats the force"); double z=0; for (const auto& n:r.frame.node) z=std::max(z,n[2]); need(z<1.6*r.tall+1,who,"a stand far above the machine"); }
            // An arm: nothing moves it that they have not come to, and through its whole round its parts keep their lengths and its teeth go down to where they have to.
            if (m.stroke==lb::Stroke::Scoop) { for (const auto& l:m.limb) { if (!l.can()) continue; need(l.kind!=ac::Kind::Liquid || (able.liquid && able.pumpWkg>0 && l.pa<=able.sealPa*1.001),who,"a liquid under more pressure than they can hold"); need(l.kind!=ac::Kind::Flesh || able.fleshPa>0,who,"a muscle nobody has grown"); need(l.kind!=ac::Kind::Rack || able.teeth,who,"teeth nobody can cut"); need(l.kind!=ac::Kind::Motor || able.current,who,"a motor without a current"); need(l.newton>0 && l.r>0 && l.way>0,who,"a limb of no size"); }
                need(m.limb[0].can() && m.limb[1].can(),who,"an arm that nothing moves"); if (r.can) { double low=0; auto was=lb::bent(m,r,a,0); for (int i=1;i<=200;++i) { const auto b=lb::bent(m,r,a,i/200.); need(std::fabs(std::hypot(b.elbow[0]-b.root[0],b.elbow[1]-b.root[1])-r.arm.l1)<1e-6 && std::fabs(std::hypot(b.wrist[0]-b.elbow[0],b.wrist[1]-b.elbow[1])-r.arm.l2)<1e-6,who,"an arm that grows and shrinks"); need(std::hypot(b.wrist[0]-was.wrist[0],b.wrist[1]-was.wrist[1])<.09*(r.arm.l1+r.arm.l2) && std::fabs(b.yaw-was.yaw)<.12,who,"an arm that leaps"); low=std::min(low,b.teeth[1]); was=b; } need(a.lies!=lb::Lies::Below || low<-.5*std::min(a.deep,.8*(r.arm.l1+r.arm.l2)-r.arm.z),who,"a bowl that does not come down"); } }
            if (!r.can || (a.lies!=lb::Lies::Field && a.lies!=lb::Lies::Face && a.lies!=lb::Lies::Below)) continue;
            double weight=0, moment=0, high=0; for (const auto& i:r.items) { weight+=i.kg; moment+=i.kg*i.x; high+=i.kg*(i.z+i.h/2); need(i.l>0 && i.w>0 && i.h>0,who,"a thing of no size"); }
            for (std::size_t i=0;i<r.items.size();++i) for (std::size_t j=i+1;j<r.items.size();++j) need(std::fabs(r.items[i].x-r.items[j].x)>(r.items[i].l+r.items[j].l)*.5-.12*std::max(1.,std::cbrt(m.kg()/400)),who,"two things in one place");
            if (m.kg()>400) { weight+=m.toolKg; moment+=m.toolKg*r.edgeX; const double at=moment/weight, reach=r.front-r.rear; need(at>r.rear-.05*reach && at<r.front+.05*reach,who,"falls on its nose"); need(high/weight*.3<r.half,who,"falls on its side"); }
            for (const auto& b:r.beam) need(std::isfinite(b[1]) && b[1]>0 && b[1]<2.5,who,"a beam of no sense"); } }
    return o;
}

int main(int argc, char**) {
    int bad=0; const auto need=[&](bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAILED: %s\n",what); } };
    const auto& all=peoples::all(); const std::vector<std::vector<double>> when{{-2900,-2230,-2100},{1500,2600},{-3000,6000},{-1000,1300,1850,1950,2000}}; std::vector<std::future<Seen>> going; for (std::size_t i=0;i<when.size();++i) going.push_back(std::async(std::launch::async,[&,i] { return look(all[i],when[i]); }));
    std::vector<Seen> seen; for (auto& g:going) { seen.push_back(g.get()); bad+=seen.back().bad; if (argc>1 || seen.back().bad) std::fputs(seen.back().text.c_str(),stdout); }
    const auto& earth=seen[3].best; const auto at=[&](int y, lb::Job j) { return earth.at({y,int(j)}); };
    { int bare=0; for (int j=0;j<lb::kJobs;++j) bare+=!earth.at({-1000,j}).id; need(bare>=5,"Earth, −1000: machines before their time"); }
    need(at(1300,lb::Job::Till).beast && at(1300,lb::Job::Till).stroke==lb::Stroke::Drag,"Earth, 1300: no plough behind beasts");
    need(!at(1850,lb::Job::Till).beast && at(1850,lb::Job::Till).id,"Earth, 1850: no force on the field");
    { const auto m=at(1950,lb::Job::Till); need(m.fuel==lb::Fuel::Burn && m.rides && m.kg()>2000 && (m.foot==lb::Foot::Belt || m.foot==lb::Foot::Wheel),"Earth, 1950: no tractor"); }
    need(at(1950,lb::Job::Reap).stroke==lb::Stroke::Squeeze && at(1950,lb::Job::Husk).stroke==lb::Stroke::Squeeze,"Earth, 1950: neither a comb cutter nor a roller mill");
    { std::set<int> kinds; for (int j=0;j<lb::kJobs;++j) { const auto& m=earth.at({1950,j}); kinds.insert(int(m.stroke)*8+int(m.foot)); } need(kinds.size()>=5,"different works, the same machine"); }
    { double kg=0, light=0; for (int j=0;j<lb::kJobs;++j) { kg+=seen[0].best.at({-2100,j}).kg(); light+=seen[2].best.at({6000,j}).kg(); } need(kg>4*light,"where little weighs, machines are as heavy as where much does"); }
    { int before=0, after=0; for (const auto& l:seen[0].best.at({-2230,int(lb::Job::Hole)}).limb) before+=l.can() && l.kind==aiverse::genesis::actuate::Kind::Liquid; for (const auto& l:seen[0].best.at({-2100,int(lb::Job::Hole)}).limb) after+=l.can() && l.kind==aiverse::genesis::actuate::Kind::Liquid; need(!before && after,"Vihor: a liquid does not take over from teeth between -2230 and -2100"); }
    { int wet=0, old=0; for (const auto& l:at(1950,lb::Job::Hole).limb) wet+=l.can() && l.kind==aiverse::genesis::actuate::Kind::Liquid; for (const auto& l:at(1850,lb::Job::Hole).limb) old+=l.can() && l.kind==aiverse::genesis::actuate::Kind::Liquid; need(at(1850,lb::Job::Hole).id && !old && wet,"Earth: no steam shovel in 1850 or no cylinders in 1950"); }
    { int all=0; for (const auto& l:at(2000,lb::Job::Hole).limb) all+=l.can() && l.kind==aiverse::genesis::actuate::Kind::Liquid; need(all==3,"Earth, 2000: an excavator that is not moved by a liquid throughout"); }
    {   // What is known beforehand: a weight on one post under it takes one post; pulled aside it takes a stay behind it or a prop before it. A turn that has to be ten times slower needs wheels.
        namespace st=lb::stand; std::vector<st::P> grid; for (double x:{-2.,-1.,0.,1.,2.}) for (double y:{-1.,0.,1.}) for (double z:{0.,1.5,3.,4.}) grid.push_back({x,y,z}); const st::Beams beams{1e8,2e11,7800,.5,0};
        const auto post=st::brace({{{0,0,3},{{0,0,-1e4}}}},grid,{},beams); need(post.can && post.kg<60,"a weight three metres up needs more than sixty kilograms of iron"); const auto over=st::brace({{{2,0,3},{{0,0,-1e4}}}},grid,{{{.5,-9,-1},{9,9,2.9}}},beams); need(over.can && over.kg>post.kg,"hanging over is as cheap as standing under"); for (const auto& b:over.bar) for (int i=1;i<20;++i) { const auto p=over.node[std::size_t(b.a)], q=over.node[std::size_t(b.b)]; const double u=i/20., x=p[0]+(q[0]-p[0])*u, z=p[2]+(q[2]-p[2])*u; need(!(x>.6 && z<2.8),"a bar where nothing may stand"); }
        const auto slow=st::drive({true,100,5e3,0},{true,10,5e3,0},{1e8,7800,1e-3,1e9,10,9,0}); need(slow.can && !slow.links.empty() && slow.keeps>.8,"no way from a hundred to ten"); double pace=100; for (const auto& l:slow.links) pace*=l.ratio; need(std::fabs(pace-10)<.01,"a drive that gives another pace"); need(!st::drive({false,1,100,0},{true,10,100,0},{1e7,600,1e-3,0,5,.5,0}).can,"wheels before their time"); }
    if (argc<2) std::puts(bad ? "labour: FAILED" : "labour: ok"); return bad ? 1 : 0;
}
