// Houses out of long poles and flat sheets (src/Poles.h, src/Frames.h, src/Raised.h, docs/frames.md): against the handbook where there is one, and that shapes answer to rain, snow, water and wood. Nobody tells it a roof.
//   c++ -std=c++20 -O2 -ffp-contract=off -Isrc tests/Frames.cpp -o frames && ./frames
#include "Frames.h"
#include <cstdio>
#include <map>

using namespace aiverse::genesis; using namespace aiverse::genesis::frames; using fabric::Kind;
namespace {
int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g, %g\n",what,a,b); } }
bool near(double a, double b, double by) { return std::fabs(a-b)<=by*std::fabs(b); } constexpr double kTurn=3.14159265358979/180;
cells::Hands axe() { cells::Hands h; h.fire=h.trees=h.plants=h.stone=true; return h; }
/// Settled people of the forest with stone axes; rain mm, C over the year.
cells::Site wood(double rain, double warm, double season) {
    cells::Site s; auto& p=s.place; p.warmC=p.groundC=warm; p.seasonC=season; p.rainMm=rain; p.stormMps=26; p.trees=.6; p.grow=1; auto& t=s.time; t.hand=1; t.patience=23; t.stay=30; t.spare=.3; t.indoor=.2; t.people=120; t.foodHours=.9*shelter::kHours/(s.body.watts*shelter::kYear/1e6); t.fuelHours=.05; t.haulKm=.8; s.people=8; s.have=cells::stuffs(axe(),s.body.heightM/4.5,t.fuelHours,s.soil,rain); return s;
}
std::vector<Sheet> round_(int n, double tilt, double high, int skin, bool cup=false) { std::vector<Sheet> o; for (int i=0;i<n;++i) { Sheet q; q.az=16/n*i; q.tilt=tilt; q.far=high*dmath::cos(tilt*kTurn); q.skin=skin; q.cup=cup; o.push_back(q); } return o; }
Shape house(std::vector<Sheet> roof, int walls, double half, int skin) { Shape s; s.sheets=std::move(roof); for (int i=0;i<walls;++i) s.sheets.push_back({16/walls*i,90,half,skin}); return s; }
int of(const Yard& y, Kind k, bool alone) { for (int i=0;i<int(y.skins.size());++i) if (y.skins[std::size_t(i)].kind==k && y.skins[std::size_t(i)].alone==alone) return i+1; return 0; }
/// Every edge of the skin of a part is there twice, once each way: nothing gapes.
bool closed(const std::vector<::genesis::world::mass::Vertex>& m) {
    using Key=std::array<long,3>; std::map<int,std::map<std::pair<Key,Key>,int>> edges; const auto key=[](const auto& p) { return Key{std::lround(p[0]*2e4),std::lround(p[1]*2e4),std::lround(p[2]*2e4)}; };
    for (std::size_t i=0;i+2<m.size();i+=3) for (int k=0;k<3;++k) { const Key a=key(m[i+std::size_t(k)].at), b=key(m[i+std::size_t((k+1)%3)].at); if (a!=b) { auto& e=edges[m[i].part]; ++e[{a,b}]; --e[{b,a}]; } } for (const auto& [part,e]:edges) for (const auto& [k,n]:e) if (n) return false; return true;
}
}
int main() {
    auto s=wood(780,10,8); const Yard y(s,axe()); const poles::Rod* tree=nullptr; for (const auto& r:y.rods) if (r.kind==Kind::Timber) tree=&r; if (!tree) { std::puts("FAIL no timber"); return 1; }
    // A pole between two walls with a load in its middle: P L^3 / 48 E I. A post standing in the ground, pulled at its head, and one that is only pressed.
    { Net w; Chain c; for (int i=0;i<=8;++i) c.at.push_back(w.node({i*.5,0,1})); w.held.assign(w.at.size(),0); w.held.front()=w.held.back()=1; c.d=.12; c.parts.assign(9,0); w.chains.push_back(c); w.force.assign(w.at.size(),{}); w.force[4][0].z=-1000; Solver S; check(S.solve(w,*tree),"solver"); const double is=-S.shift(4,0).z, want=1000*64/(48*tree->stiff*tree->bends(.12)); check(near(is,want,.03),"beam",is,want); }
    { Net w; Chain c; for (int i=0;i<=4;++i) c.at.push_back(w.node({0,0,double(i)*.5})); c.d=.15; c.parts.assign(5,0); w.chains.push_back(c); w.force.assign(w.at.size(),{}); w.force[4][0].z=-20000; Solver S; S.solve(w,*tree); const double is=-S.shift(4,0).z, want=20000*2/(tree->area(.15)*tree->stiff); check(near(is,want,.02),"post pressed",is,want); }
    // Twice as long and pressed: the bar has to be thicker, as Euler has it, by the root of two; pulled it does not.
    { const double a=poles::thick(*tree,0,-60000,4), b=poles::thick(*tree,0,-60000,8), P=kPi*kPi*tree->stiff*tree->bends(b)/64/1.5/poles::kMargin; check(b>a*1.25 && b<a*1.55,"buckling",a,b); check(P>60000 && P<60000*1.4,"Euler",P,60000); }
    // Wood out of the shape of trees: ours is about as stiff as wood is; in a light world trees that are as slim need less.
    { auto p=s.place; const double E=poles::trunk(p).stiff; check(E>7e9 && E<14e9,"stiffness of wood",E); p.treeM=26; p.footM=.43; const double a=poles::trunk(p).stiff; p.gravity/=2; check(poles::trunk(p).stiff<a*.7,"light world",poles::trunk(p).stiff,a); p.treeM=0; for (const auto& r:poles::rods(axe(),p,s.time,y.tools)) check(r.kind!=Kind::Timber || r.most<=2,"long poles without trees",r.most);
      // One source for the rods of a wattle and for poles; wood that stands farther off costs more to bring.
      for (double tall:{-1.,0.,3.,40.}) { p.treeM=tall; p.footM=0; for (const auto& r:poles::rods(axe(),p,s.time,y.tools)) if (r.kind==Kind::Timber) check(near(r.most,woods::stem(p),1e-9),"two lengths of the same stem",r.most,woods::stem(p)); } auto t=s.time; t.woodKm=5; check(poles::fetch(t,s.body,Kind::Timber)>3*poles::fetch(s.time,s.body,Kind::Timber) && poles::fetch(t,s.body)==poles::fetch(s.time,s.body),"far wood"); }
    // Weather: steep stalks shed what flat ones let through, snow slides, boards may lie flatter than stalks.
    { const auto wet=poles::sky(wood(2300,27,1).place); const auto& straw=y.skins[std::size_t(of(y,Kind::Thatch,false)-1)]; check(poles::shed(straw,.2,20,3,wet).leaks>poles::shed(straw,.2,50,3,wet).leaks+.2,"rain on straw",poles::shed(straw,.2,20,3,wet).leaks,poles::shed(straw,.2,50,3,wet).leaks); check(poles::lies(20)==1 && poles::lies(60)==0,"snow"); const auto& board=y.skins[std::size_t(of(y,Kind::Timber,false)-1)]; check(poles::shed(board,board.thick,25,3,wet).leaks<.1,"rain on boards",poles::shed(board,board.thick,25,3,wet).leaks); }
    // Sheets meet in an edge, a point or a hollow by nothing but where they lean.
    const int straw=of(y,Kind::Thatch,false), board=of(y,Kind::Timber,false), cob=of(y,Kind::Cob,true); check(straw && board && cob,"stuffs"); const double t20=dmath::sin(20*kTurn)/dmath::cos(20*kTurn);
    { const auto r=outlines(y,house(round_(8,60,5.2,straw),8,2.4,cob)); int tips=0; for (int i=0;i<8;++i) for (const V& v:r[std::size_t(i)]) if (std::fabs(v.z-5.2)<.03 && std::hypot(v.x,v.y)<.03) { ++tips; break; } check(tips==8,"eight sheets to a point",tips);
      const auto v=house(round_(2,20,2.2,board,true),4,2.2,cob); const auto q=outlines(y,v); const double side=area(q[3]), want=4.4*(2.2+1.1*t20); check(near(side,want,.01),"wall under a hollow roof",side,want); check(near(area(q[0]),4.4*2.2/dmath::cos(20*kTurn),.01),"half of a hollow roof",area(q[0])); check(near(area(q[2]),4.4*(2.2+2.2*t20),.01),"its high wall",area(q[2])); const auto o=sheets(y,v); check(near(o.valley,4.4,.02),"the line where water runs together",o.valley); check(o.leaks[0]>sheets(y,house(round_(2,20,3,board),4,2.2,cob)).leaks[0],"it leaks no more than another"); }
    // What it is made of: closed all round, and the same after a file.
    for (const auto& form:{house(round_(8,60,5.2,straw),8,2.4,cob),house(round_(2,20,2.2,board,true),4,2.2,cob),house(round_(2,45,4.2,straw),4,2.2,cob)}) { Kept k; k.shape=form; k.told=told(y,form); check(k.told.over<=0,"it does not stand",k.told.over); auto r=raised(y,k); check(!r.empty() && r.good(),"nothing raised"); check(closed(r.mesh(6)) && closed(r.mesh(3)),"a gap in the mesh"); std::vector<std::uint8_t> file{1,2,3}, again; r.write(file); ::genesis::world::mass::Raised b; std::size_t at=3; check(b.read(file.data(),file.size(),at) && at==file.size(),"file"); b.write(again); check(std::vector<std::uint8_t>(file.begin()+3,file.end())==again,"file changed it"); at=3; check(!b.read(file.data(),file.size()-5,at) && at==3,"half a file"); }
    // More snow, more wood. A trunk that stands there takes load off the poles.
    { const auto form=house(round_(2,35,3.6,board),4,2.2,board); auto cold=wood(900,-6,16); cold.place.stormMps=s.place.stormMps; const double a=told(y,form).kg, b=told(Yard(cold,axe()),form).kg; check(b>a*1.05,"snow weighs nothing",a,b); auto z=y; z.trees.push_back({0,0,.4,20}); const auto o=told(z,form); int tied=0; for (char h:o.net.held) tied+=h==3; check(tied>0 && o.over<=0,"nothing leans on the trunk",tied,o.over); double mine=0, bare=0; for (const auto& c:o.net.chains) mine+=c.d>0 && !c.must; for (const auto& c:told(y,form).net.chains) bare+=c.d>0 && !c.must; check(mine<=bare,"the trunk bears nothing",mine,bare); }
    // Rain that is kept is worth the way to the stream, and more where no well reaches water. Who moves on keeps none.
    { auto p=s.place; p.waterKm=.2; const auto a=poles::caught(20,8,20,2,p,s.time,s.body); p.waterKm=3; p.waterM=150; const auto b=poles::caught(20,8,20,2,p,s.time,s.body); check(b.saves>5*a.saves && b.litres>0,"far water",a.saves,b.saves); auto t=s.time; t.stay=.2; check(poles::caught(20,8,20,2,p,t,s.body).litres==0,"nomads with a tank"); }
    // A roof over walls that somebody else has thought out.
    { const auto a=cover(y,4,6,3,8); check(a.can && a.leaks<.05 && a.tilt>20 && a.kg>200,"roof over a room",a.tilt,a.leaks); const auto b=cover(y,{{0,3},{2,3},{4,3},{6,3},{8,3},{10,3},{12,3},{14,3}},3,8); check(b.can && b.high>.5,"roof over eight walls",b.sides,b.high); check(a.pushes>0,"a lean that pushes nothing",a.pushes); }
    // The search: a house in the wood stands on the ground and keeps the rain off; the same seed gives the same; what it says stands.
    // 5000: who sleeps by a fire in the open is the measure now (Cells.h), and beside that a house is worth less than the 8000 that stood here.
    { const auto find=[&] { Life l(s,axe(),1,1200); while (!l.step(300)) {} return l.kept(); }; const auto a=find(), b=find(); check(a.verdict.net>5000 && a.told.over<=0,"no house",a.verdict.net,a.told.over); check(a.verdict.sleepers>6,"nobody sleeps there",a.verdict.sleepers); check(a.shape==b.shape && a.verdict.net==b.verdict.net,"another house of the same seed",a.verdict.net,b.verdict.net); check(a.shape.sunk==0,"a pit in the wood",a.shape.sunk); check(closed(raised(y,a).mesh()),"a gap in the house"); std::printf("in the wood: net %.0f h a year, %.0f h of work, %.0f kg, %zu sheets, %zu poles\n",a.verdict.net,a.verdict.build,a.told.kg,a.shape.sheets.size(),raised(y,a).poles.size()); }
    std::puts(bad ? "FAILED" : "ok"); return bad!=0;
}
