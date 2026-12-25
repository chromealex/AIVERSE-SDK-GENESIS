// Bases on the moons of invented peoples (src/Lunar.h, planet/MoonGround.h, MoonBaseForm.h; docs/moon-bases.md): which moon a people takes, how a base grows, the ground under it, how one moves there.
//   moonbase_check                              the checks
//   moonbase_check systems.json                 and the bases of the file: do they stand where their peoples would put them, on level ground?
//   moonbase_check systems.json --tell PLANET   works a base out from the history of the people and prints its record
#include "../planet/Imagine.h"
#include "../planet/MoonGround.h"
#include "Suit.h"
#include "NationLand.h"
#include <charconv>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

namespace gp=genesis::planet; namespace gw=genesis::world; namespace ln=aiverse::genesis::lunar; using ln::Kind;
namespace {
int bad=0; void need(bool ok, const char* what, double got) { std::printf("%s  %s: %.4g\n",ok ? "ok " : "BAD",what,got); bad+=!ok; }
struct Hills final : gp::Surface {
    double radius() const override { return 1.1e6; } double sea() const override { return -1e30; }
    double height(gp::Vec d, double) const override { return 9*std::sin(d.x*9000)*std::cos(d.z*7000)+1.2*std::sin(d.y*70000+d.x*50000); }
    void fill(const gp::Tile& t, int n, double* h, gp::Cover* c) const override { for (int j=0;j<n+3;++j) for (int i=0;i<n+3;++i) { h[j*(n+3)+i]=height(gp::normalize(t.at(double(i-1)/n,double(j-1)/n)),1); if (c) { auto& q=c[j*(n+3)+i]; q={}; q.color[0]=q.color[1]=q.color[2]=90; } } }
};
ln::Moon moon(double g, double km, double far, bool icy=false) { ln::Moon m; m.gravity=g*9.80665; m.radius=km*1000; m.far=far*1000; m.day=2e6; m.icy=icy; return m; }

void choice() {
    const ln::Home home; const auto near=ln::judge(moon(.10,1100,3e5),home), far=ln::judge(moon(.10,1100,3e6),home), crumb=ln::judge(moon(.001,12,2e5),home), ice=ln::judge(moon(.10,1100,3e5,true),home);
    need(near.score>far.score,"a near moon before a far one that is otherwise alike",near.score/far.score); need(near.score>crumb.score,"a moon with some weight before a crumb that is nearer",near.score/crumb.score); need(ice.score>near.score,"ice before dry rock",ice.score/near.score); need(near.landed>.05 && near.landed<.8,"tonnes on the ground for one in orbit",near.landed);
    const std::vector<ln::Moon> all{far.moon,crumb.moon,near.moon}; need(ln::choose(all,home)[0].moon.far==near.moon.far,"the best comes first",ln::choose(all,home)[0].score);
}
void growth() {
    ln::Told t; t.lat=-83; t.lon=21; t.seed=5; const auto m=moon(.10,1189,293700); const auto b=ln::base(m,t); double last=0, people=0; bool grows=true; for (int y=0;y<=300;y+=5) { const auto q=ln::town(b,y); grows&=double(q.plots.size())>=last && q.population>=people-1; last=double(q.plots.size()); people=q.population; }
    need(ln::magnitude(ln::lamps(ln::town(b,120)),m.far)>6,"lamps are too faint for an eye on the planet",ln::magnitude(ln::lamps(ln::town(b,120)),m.far)); need(ln::glint(ln::kGlass,1,.00465,m.far)<3,"the mirror is a bright star there",ln::glint(ln::kGlass,1,.00465,m.far)); double seen=0; for (int i=0;i<240;++i) seen+=ln::sweep(i*.1,.00465,.02)>.5 ? .1 : 0; need(seen>.5 && seen<6,"seconds it is seen in every turn",seen);
    need(grows,"a base only grows while cargo comes",last); need(people>300,"people after three hundred years",people); const auto now=ln::town(b,120); double least=1e9; for (std::size_t i=0;i<now.plots.size();++i) for (std::size_t k=0;k<i;++k) { const auto &p=now.plots[i], &q=now.plots[k]; const auto r=[](Kind k) { return k==Kind::Dome ? 15. : k==Kind::Habitat || k==Kind::Greenhouse ? 5.5 : k==Kind::LandingPad ? 24. : k==Kind::OreMine ? 30. : 7.; }; least=std::min(least,std::hypot(p.x-q.x,p.z-q.z)-r(p.kind)-r(q.kind)); }
    need(least>-1,"metres free between two buildings",least); double jet=1e9; for (const auto& p:now.plots) if (p.kind==Kind::LandingPad) for (const auto& q:now.plots) if (q.beds>0 && q.kind!=Kind::Lander) jet=std::min(jet,std::hypot(p.x-q.x,p.z-q.z)); need(jet>250,"metres from a landing place to where somebody sleeps",jet);
    const auto again=ln::base(m,t); need(again.plots.size()==b.plots.size() && again.plots.back().x==b.plots.back().x,"the same numbers give the same base",double(again.plots.size()));
    const auto w=ln::gait(m.gravity); double jump=0, high=0, before=ln::leap(w,0).along; for (double s=.01;s<20;s+=.01) { const auto l=ln::leap(w,s); jump=std::max(jump,std::fabs(l.along-before)); before=l.along; high=std::max(high,l.up); } need(jump<w.speed*.03+.01,"no walker jumps ahead between two moments",jump); need(std::fabs(high-w.rise)<.01,"a leap is as high as its push",high); need(std::fabs(w.air-2*std::sqrt(2*w.rise/m.gravity))<1e-6,"and lasts as long as the weight there makes it",w.air);
    double x=0, y=0, u=0; while (ln::thrown(m.gravity,1,1,u,x,y)) u+=.001; need(std::fabs(u-2/m.gravity)<.01,"dust falls as a stone does, seconds",u);
}
void ground() {
    ln::Told t; t.lat=30; t.lon=-20; t.seed=9; const auto m=moon(.10,1100,3e5); const auto b=ln::base(m,t); const gp::MoonGround g(std::make_unique<Hills>(),b,80); const auto town=ln::town(b,80); double worst=0, wild=0; const Hills raw; for (const auto& p:town.plots) if (p.kind==Kind::Habitat) { double lo=1e9, hi=-1e9, l0=1e9, h0=-1e9; for (int a=0;a<8;++a) { const auto d=g.at(p.x+5*std::cos(a*.785),p.z+5*std::sin(a*.785)); const double h=g.height(d,.5), r=raw.height(d,.5); lo=std::min(lo,h); hi=std::max(hi,h); l0=std::min(l0,r); h0=std::max(h0,r); } worst=std::max(worst,hi-lo); wild=std::max(wild,h0-l0); }
    need(worst<.9 && worst<wild,"metres the ground rises under a dwelling",worst); double off=0; const auto mid=g.at(20,10); double tx, ty; for (int level:{12,15,17}) { gp::Tile q; q.face=gp::faceOf(mid,tx,ty); q.level=level; const double k=std::ldexp(1.,level-1); q.x=std::int32_t((tx+1)*k); q.y=std::int32_t((ty+1)*k); constexpr int n=16; double h[(n+3)*(n+3)]; gp::Cover c[(n+3)*(n+3)]; g.fill(q,n,h,c); const double step=q.side(g.radius())/n; if (step<=gp::MoonGround::kCoarse) for (int j=0;j<n+3;++j) for (int i=0;i<n+3;++i) off=std::max(off,std::fabs(h[j*(n+3)+i]-g.height(q.at(double(i-1)/n,double(j-1)/n),step))); } need(off<1e-6,"a tile and a single place agree, metres",off);
    const auto far=g.at(60000,0); need(g.height(far,1)==raw.height(far,1),"far from the base nothing is changed",0);
}
void forms() {
    const auto taste=gw::rocket::Taste::of(3); const float soil[3]{.12f,.11f,.10f}; std::size_t most=0, least=1u<<30; bool whole=true; double low=1e9, tall=0;
    for (int k=0;k<4;++k) { const auto h=gw::lunar::hue(ln::Manner(k),taste,soil); for (int d:{0,1}) for (unsigned s=0;s<3;++s) { gw::hamlet::Mesh all[]{gw::lunar::pod(ln::Manner(k),h,1,s,{d},false),gw::lunar::pod(ln::Manner(k),h,1,s,{d},true),gw::lunar::heart(ln::Manner(k),h,1,s,{d}),gw::lunar::whole({ln::Manner(k),gw::lunar::Wearer{},gw::lunar::dress(ln::Manner(k),h,taste,{},s),{d},s})}; for (auto& m:all) { for (const auto& p:m.points) whole&=std::isfinite(p.x+p.y+p.z); for (auto i:m.index) whole&=i<m.points.size(); if (&m!=&all[3]) { low=std::min(low,m.high.z); tall=std::max(tall,m.high.z); } if (d) most=std::max(most,m.triangles()); else least=std::min(least,m.triangles()); } } }
    need(whole,"every corner of every form is a number",1); need(low>3,"the lowest dwelling, metres",low); need(tall<140,"the tallest, metres",tall); need(most<160000,"triangles of the richest form",double(most)); const auto a=gw::lunar::castPod(gw::lunar::hue(ln::Manner::Cast,taste,soil),1,1,{1},false), f=gw::lunar::castPod(gw::lunar::hue(ln::Manner::Cast,taste,soil),1,1,{0},false); need(f.triangles()*5<a.triangles(),"from afar under a fifth of them",double(f.triangles())/double(a.triangles()));
}
std::string object(const std::string& s, std::size_t from) { std::size_t to=from; for (int d=0;to<s.size();++to) { d+=(s[to]=='{')-(s[to]=='}'); if (!d) break; } return s.substr(from,to-from+1); }
std::unique_ptr<gp::Surface> land(const std::string& numbers) { static std::vector<std::unique_ptr<decltype(gp::imagine(numbers,1024))>> kept; kept.push_back(std::make_unique<decltype(gp::imagine(numbers,1024))>(gp::imagine(numbers,1024))); const auto& o=*kept.back(); return gp::open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}}); }
ln::Moon read(const gp::Json& own, const gp::Json& n) { ln::Moon m; m.gravity=n.number("gravityG")*9.80665; m.radius=n.number("radiusKm")*1000; m.far=own.number("km")*1000; m.day=n.number("dayHours")*3600; m.flux=n.number("star.fluxEarth",1); m.soil=n.number("ground.soil.0",.12); m.tilt=n.number("tiltDeg"); m.icy=n.word("ground.kind")=="ice"; m.caught=own.word("from")=="caught"; m.seed=11; return m; }
/// The moons of a planet, best first, with their numbers.
struct Found { ln::Judged judged; std::string id, numbers; };
std::vector<Found> moons(const std::string& all, const std::string& planet, const gp::Json& home) {
    std::vector<Found> o; const auto at=all.find("\"id\":\""+planet+"\""); ln::Home h; h.gravity=home.number("gravityG",1)*9.80665; h.radius=home.number("radiusKm")*1000; h.orbit=aiverse::genesis::rocketry::orbitHeight({h.gravity,h.radius,std::max(home.number("pressurePa"),1.)}); const std::string mark="{\"id\":\""+planet+"-m"; for (auto i=all.find(mark,at);i!=std::string::npos;i=all.find(mark,i+1)) { const auto own=object(all,i); const gp::Json q(own); const auto n=object(own,own.find('{',own.find("\"numbers\""))); o.push_back({ln::judge(read(q,gp::Json(n)),h),std::string(q.word("id")),n}); }
    std::stable_sort(o.begin(),o.end(),[](const Found& a, const Found& b) { return a.judged.score>b.judged.score; }); return o;
}
/// How any building sits in the ground (Footing.h).
void rooting() {
    namespace ft=gw::footing; namespace hamlet=gw::hamlet; hamlet::Mesh m; m.turned({0,0,-1},{0,0,1},{{4,0},{4,3},{0,5}},40,{.3f,.2f,.1f,.2f},hamlet::Stuff(0)); m.turned({9,0,-1},{0,0,1},{{.2,0},{.2,3}},12,{.3f,.2f,.1f,.2f},hamlet::Stuff(0));
    ft::Ask a; a.feet=ft::contours(m.index,[&](std::uint32_t i) { const auto& p=m.points[i]; return ft::P{p.x,p.y,p.z}; },.12); need(a.feet.size()==2,"a wall and a post are two feet",double(a.feet.size())); if (a.feet.size()!=2) return; double off=0; for (const auto& e:a.feet) for (const auto& p:e.at) off=std::max(off,std::min(std::fabs(std::hypot(p.x,p.y)-4),std::fabs(std::hypot(p.x-9,p.y)-.2))); need(off<.05,"metres the foot is beside the wall",off);
    a.gates={{0,4,2}}; const auto s=ft::skirt(a); bool sound=true, under=true; double low=1e9, high=0, gate=0; for (const auto& g:s.points) { for (double q:{g.at.x,g.at.y,g.at.z,g.n.x,g.n.y,g.n.z}) sound&=std::isfinite(q); if (g.what!=ft::kSoil) continue; if (g.u==1) under&=g.at.z<-.02; if (g.u==0 && g.at.x<6) { low=std::min(low,g.at.z); high=std::max(high,g.at.z); if (std::hypot(g.at.x,g.at.y-4)<.8) gate=std::max(gate,g.at.z); } }
    need(sound,"every corner of it is a number",sound); need(under,"its edge lies under the floor all round",under); need(high-low>.25,"the soil is higher here than there by, metres",high-low); need(gate<.2,"metres of soil before a door",gate); need(int(s.index.size()/3)<=a.most,"triangles",double(s.index.size()/3));
    a.most=600; const auto few=ft::skirt(a); need(few.index.size()/3<=600,"triangles where few are asked for",double(few.index.size()/3)); need(ft::near(a,4,0,-.1)>.99 && ft::near(a,4,0,5)==0,"a wall knows its foot from its top",ft::near(a,4,0,.8));
}
/// Through a whole step nothing of a suit comes apart, sinks into the ground or stretches.
void striding() {
    using gw::lunar::Tailor; using gw::camp::V; const gw::lunar::Wearer w; const auto far=[](V a, V b) { return gw::lunar::Wearer::far(a,b); }; double apart=0, low=9, jump=0; std::vector<gw::lunar::Put> last; for (double g:{.16,.6,1.6}) { const auto gait=ln::gait(g); last.clear(); const double all=2*(gait.air+gait.ground);
        for (int i=0;i<=400;++i) { const double t=all*i/400; const auto o=gw::lunar::pose(w,ln::leap(gait,t),t); const auto end=[&](std::size_t k, double l) { return o[k].o+o[k].z*l; }; using W=gw::lunar::Wearer;
            for (std::size_t k=2;k<16;k+=7) { apart=std::max({apart,far(end(k,w.bone(W::Hip,W::Knee)),o[k+1].o),far(end(k+1,w.bone(W::Knee,W::Heel)),o[k+2].o),far(end(k+4,w.bone(W::Shoulder,W::Elbow)),o[k+5].o),far(end(k+5,w.bone(W::Elbow,W::Wrist)),o[k+6].o)}); low=std::min(low,o[k+3].o.z); }
            if (!last.empty()) for (std::size_t k=0;k<o.size();++k) jump=std::max(jump,far(o[k].o,last[k].o)); last=o; } }
    need(apart<.02,"metres between a bone and the next one",apart); need(low>-.09,"metres a boot is over the ground at the least",low); need(jump<.12,"metres a piece leaps in a four hundredth of two steps",jump);
}
/// The numbers as the page has them: JavaScript keeps 53 bits of a seed and prints the shortest digits that tell it, zeros after them. Another seed is another ground.
std::string asPage(const std::string& all) {
    std::string o; bool text=false; for (std::size_t i=0;i<all.size();) { if (all[i]=='"') text=!text; std::size_t k=i; while (!text && k<all.size() && all[k]>='0' && all[k]<='9') ++k; const bool whole=k-i>15 && (i==0 || (all[i-1]!='.' && all[i-1]!='e')) && (k>=all.size() || (all[k]!='.' && all[k]!='e')); if (!whole) { o.append(all,i,std::max(k-i,std::size_t(1))); i=std::max(k,i+1); continue; }
        char c[40]{}; const auto e=std::to_chars(c,c+40,std::stod(all.substr(i,k-i)),std::chars_format::scientific); std::string digits; int tens=0; for (const char* q=c;q<e.ptr;++q) { if (*q=='e') { tens=std::atoi(q+1); break; } if (*q!='.') digits+=*q; } digits.resize(std::size_t(std::max(tens+1,int(digits.size()))),'0'); o+=digits; i=k; }
    return o;
}
/// The joints of the grown body the people has (src/Bestiary.h), as its suits are cut on them.
bool measured(const std::string& numbers, gw::lunar::Wearer& w) {
    namespace P=aiverse::genesis::creature; using W=gw::lunar::Wearer; const gp::Json j(numbers); gw::made::B::Input in; gw::made::read(j,in); for (const auto& s:gw::made::kinds(in)) { const auto& g=s.genome; if (g.guise!=P::hominid::Man) continue;
        const auto b=P::make(g); const char* names[W::Joints]{"pelvis","chest","neck0","head","","femur0","tibia0","cannon0","toe0","arm0l0","arm0l1","arm0l2","grip0l0","ear_l","tail0","tail1","tail2","tail3","tail4"}; w.kin=g.face.kin; w.fingers=g.face.fingers; w.tall=g.trunk; w.skull=g.skull; w.ears=g.ears; w.girth=g.wide; w.eye=g.eye; w.coat={g.base.x,g.base.y,g.base.z}; gw::camp::V last{};
        for (int i=0;i<W::Joints;++i) { auto& at=w.at[std::size_t(i)]; if (i==W::Head) at={b.headAt.x,b.headAt.y,b.headAt.z}; else { const auto k=std::find_if(b.bones.begin(),b.bones.end(),[&](const auto& o) { return o.name==names[i]; }); at=k==b.bones.end() ? last : gw::camp::V{k->at.x,k->at.y,k->at.z}; } last=at; } return true; } return false;
}
int tell(const std::string& all, const std::string& planet) {
    const auto at=all.find("\"id\":\""+planet+"\""); if (at==std::string::npos) return 2; const auto text=object(all,all.find('{',all.find("\"numbers\"",at))); const gp::Json home(text); const auto found=moons(all,planet,home); if (found.empty()) return 3; const auto ground=land(text); const auto people=gw::peopled(*ground,text,int(found.size())); const auto now=gw::nation::at(people.history,0); const double landing=now.space.firstLanding; std::printf("first landing in %.0f, building as %s\n",landing,gw::nation::kCraftNames[std::size_t(people.history.ways.craft)]); if (!(landing<gw::nation::kNever)) return 0;
    const auto& f=found[0]; const auto& m=f.judged.moon; const auto rock=land(f.numbers); const auto s=ln::site(m,[&](ln::V d, double step) { return rock->height({d.x,d.y,d.z},step); }); const double first=gw::nation::at(people.history,landing+1).space.cargoTonnes, later=gw::nation::at(people.history,landing+100).space.cargoTonnes; const gp::Vec d{s.dir.x,s.dir.y,s.dir.z};
    std::printf("%s: %s, against it %s; lit %.2f of the time, ice %.0f m off, planet %.1f degrees up\n",f.id.c_str(),ln::kWhyNames[std::size_t(f.judged.why)],ln::kWhyNames[std::size_t(f.judged.against)],s.lit,s.iceFar,s.planet*57.2958);
    gw::lunar::Wearer suit; std::printf("{\"lat\":%.5f,\"lon\":%.5f,\"lit\":%.3f,\"iceFar\":%.0f,\"iceWay\":%.3f,\"landed\":%.3f,\"night\":%.0f,\"cargo\":%.0f,\"more\":%.2f,\"seed\":%u,\"year\":%.0f,\"manner\":%d,\"people\":%u,\"gravity\":%.4f,\"farKm\":%.0f,\"icy\":%d,\"wearer\":\"%s\"}\n",gp::latitude(d),gp::longitude(d),s.lit,s.iceFar,s.iceWay,f.judged.landed,f.judged.night,first,std::max(0.,(later-first)/99),unsigned(people.land.seed%99991),std::max(0.,-landing),int(ln::manner(m,people.history.ways.craft)),unsigned(now.seed),m.gravity,m.far/1000,int(m.icy),(measured(text,suit),suit.packed().c_str())); return 0;
}
void kept(const std::string& all) {
    int n=0; for (auto i=all.find("\"moonbase\":{");i!=std::string::npos;i=all.find("\"moonbase\":{",i+1)) { ++n; const auto own=all.rfind("{\"id\":\"",i); const auto text=object(all,own); const gp::Json q(text); const std::string id(q.word("id")), planet=id.substr(0,id.rfind("-m")); std::printf("%s\n",id.c_str()); const auto home=object(all,all.find('{',all.find("\"numbers\"",all.find("\"id\":\""+planet+"\"")))); const auto order=moons(all,planet,gp::Json(home)); need(!order.empty() && order[0].id==id,"its people would take this moon first",order.empty() ? 0 : order[0].judged.score); if (order.empty()) continue;
        const auto number=[&](const char* k) { return q.number(std::string("moonbase.")+k); }; const auto s=ln::stored(number,order[0].judged.moon.radius); need(std::fabs(s.moon.gravity-order[0].judged.moon.gravity)<.01 && std::fabs(s.moon.far-order[0].judged.moon.far)<2e3,"the record knows the weight there and the way",s.moon.gravity); const auto bare=land(order[0].numbers); const auto site=ln::site(order[0].judged.moon,[&](ln::V d, double step) { return bare->height({d.x,d.y,d.z},step); }); const auto here=ln::direction(s.told.lat,s.told.lon); const double off=std::sqrt(aiverse::genesis::nation::dot(site.dir-here,site.dir-here))*s.moon.radius; need(off<200,"metres from where they would build now",off);
        std::string globe=gp::imagine(order[0].numbers,1024).globe; const auto record=object(text,text.find('{',text.find("\"moonbase\""))); globe.insert(globe.rfind('}'),",\"moonbase\":"+record); const auto o=gp::imagine(order[0].numbers,1024); const auto made=gp::open({globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}}); const auto up=gp::direction(s.told.lat,s.told.lon); double lo=1e9, hi=-1e9; const gp::Vec east=gp::normalize(gp::cross({0,1,0},up)), north=gp::cross(up,east); const double R=made->radius(); const auto at=[&](double x, double z) { return gp::normalize(up*R+east*x+north*z); }; double moved=0; const auto town=ln::town(ln::base(s.moon,s.told),s.told.year); for (const auto& p:town.plots) if (p.kind==Kind::Habitat) { lo=hi=made->height(at(p.x,p.z),.5); moved=std::max(moved,std::fabs(hi-bare->height(at(p.x,p.z),.5))); for (int a=0;a<8;++a) { const double h=made->height(at(p.x+5*std::cos(a*.785),p.z+5*std::sin(a*.785)),.5); lo=std::min(lo,h); hi=std::max(hi,h); } if (hi-lo>1.5) break; } need(moved>.01,"the ground of the page has the base in it: metres it was moved",moved); need(hi-lo<1.5,"metres the ground rises under a dwelling",hi-lo); need(town.population>1,"people there today",town.population);
        gw::lunar::Wearer body; const auto suit=gw::lunar::Wearer::of(q.word("moonbase.wearer")); const bool known=measured(home,body); double worst=known ? 0 : 9; for (std::size_t k=0;k<suit.at.size() && known;++k) worst=std::max(worst,gw::lunar::Wearer::far(suit.at[k],body.at[k])); need(worst<.01 && suit.kin==body.kin && suit.fingers==body.fingers,"metres between a joint of the suit and that of the body",worst); }
    need(n>0,"bases in the file",n);
}
} // namespace

int main(int argc, char** argv) {      // --wearer PLANET: whom the suits of a people are cut on
    std::string all; if (argc>1) { std::ifstream in(argv[1],std::ios::binary); all.assign(std::istreambuf_iterator<char>(in),{}); if (all.empty()) { std::fprintf(stderr,"no %s\n",argv[1]); return 2; } }
    all=asPage(all); if (argc>3 && !std::strcmp(argv[2],"--tell")) return tell(all,argv[3]);
    if (argc>3 && !std::strcmp(argv[2],"--wearer")) { gw::lunar::Wearer w; if (!measured(object(all,all.find('{',all.find("\"numbers\"",all.find("\"id\":\""+std::string(argv[3])+"\"")))),w)) return 2; std::printf("%s\n",w.packed().c_str()); return 0; }
    choice(); growth(); ground(); forms(); rooting(); striding(); if (argc>1) kept(all); std::printf("%s\n",bad ? "FAILED" : "all right"); return bad!=0;
}
