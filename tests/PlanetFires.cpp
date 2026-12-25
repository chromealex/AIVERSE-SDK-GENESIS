// Volcanoes at work on land (examples/planet/Heat.h, Fires.h): planet_fires worlds.json films.json. Who erupts follows from the heat of the planet; the
// lists of a planet and of a part of it agree; the lava starts at the vent, stays in one piece and runs downhill; those of the Earth tell their tiles apart.
#include "../examples/planet/Fires.h"
#include "../examples/planet/Imagine.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <queue>
#include <set>

using namespace genesis::planet;
namespace {
int bad=0;
void check(bool ok, const std::string& what, double got=0) { if (!ok) { ++bad; std::cout<<"FAILED "<<what<<": "<<got<<"\n"; } }
std::string record(const std::string& all, const std::string& id) {
    auto a=all.find("\""+id+"\":{"); if (a==std::string::npos) a=all.find("\"numbers\":{\"schema\":1,\"name\":\""+id+"\"");      // of the catalogue; of the films
    if (a==std::string::npos) return {}; a=all.find('{',a); auto e=a; int deep=0; do { deep+=all[e]=='{'; deep-=all[e]=='}'; ++e; } while (deep && e<all.size()); return all.substr(a,e-a);
}
std::vector<Fire> fires(const Surface& s, const Tile& t) { std::vector<std::uint8_t> b; growFires(s,t,b); std::vector<Fire> out(b.size()/sizeof(Fire)); if (!b.empty()) std::memcpy(out.data(),b.data(),out.size()*sizeof(Fire)); return out; }

void planet(const std::string& all, const std::string& id, bool hot) {
    const auto text=record(all,id); check(!text.empty(),id+" is in the list"); if (text.empty()) return;
    const auto o=imagine(text,512); const auto rgba=[](const std::vector<std::uint8_t>& v) { std::vector<std::uint8_t> q; for (std::size_t i=0;i+2<v.size();i+=3) q.insert(q.end(),{v[i],v[i+1],v[i+2],255}); return q; };
    const auto life=rgba(o.life), soil=rgba(o.ground); const auto s=open({o.globe,512,256,o.relief.data(),{256,128,life.data()},{256,128,soil.data()},{},{}}); const auto* v=vistasOf(s.get()); check(v,id+" has places"); if (!v) return;
    const auto list=fires(*s,fires::list()); std::cout<<id<<": heat "<<v->heat()<<" mW/m2, "<<list.size()<<" listed\n";
    check((awakeShare(v->heat())>0)==hot,id+": hot enough",v->heat()); check(list.empty()!=hot,id+": volcanoes at work",double(list.size())); if (!hot || list.empty()) return;
    std::set<std::uint32_t> seen; for (const auto& f:list) check(seen.insert(f.square).second,id+": each once",f.square);
    const Fire& f=list.front(); const Vec up=direction(f.lat,f.lon);
    for (const double off:{0.,40000.}) { const auto near=fires(*s,fires::near(normalize(up+fires::seat(f).east*(off/s->radius())))); check(std::any_of(near.begin(),near.end(),[&](const Fire& q) { return q.square==f.square && q.lake==f.lake && q.runs==f.runs; }),id+": found from close by",off); }
    // The melt fills its pit: under it the ground is lower, at the wall it is higher.
    const auto seat=fires::seat(f); const auto at=[&](double x, double y) { return normalize(seat.up+seat.east*(x/s->radius())+seat.north*(y/s->radius())); };
    check(s->height(at(0,0),2)<f.level,id+": a pit under the lake",s->height(at(0,0),2)-f.level); int over=0; for (int k=0;k<16;++k) over+=s->height(at(f.lake*1.5*std::cos(k*kPi/8),f.lake*1.5*std::sin(k*kPi/8)),2)>f.level+3; check(over==16,id+": walls all round it",over);
    // One stands on the melt and not on its bed, on the land beside it as before; no stone lies in it.
    const double R=s->radius(), bed=f.level-3; check(std::fabs(fires::skin(f,seat.up,R,f.level,bed)-f.level)<.3,id+": the lake carries",fires::skin(f,seat.up,R,f.level,bed)-f.level);
    check(fires::skin(f,at(f.lake*1.6,0),R,f.level,bed)==bed && fires::skin(f,seat.up*-1,R,f.level,bed)==bed && fires::skin(f,seat.up,R,f.level,f.level+5)==f.level+5,id+": the land is left alone");
    { double a, c; const int face=faceOf(seat.up,a,c), l=15, n=1<<l; const Tile t{face,l,std::clamp(int((a+1)*.5*n),0,n-1),std::clamp(int((c+1)*.5*n),0,n-1)}; constexpr int N=120, W=N+3; std::vector<double> h(W*W); std::vector<Cover> cover(W*W); s->fill(t,N,h.data(),cover.data());
      int wet=0, stony=0; for (int k=0;k<W*W;++k) if (h[std::size_t(k)]<f.level-2.9) { ++wet; stony+=cover[std::size_t(k)].clear<250 && fires::skin(f,t.at(double(k%W-1)/N,double(k/W-1)/N),R,f.level,h[std::size_t(k)])>f.level; } check(wet>100,id+": the bed is found",wet); check(stony<=wet/20,id+": no stones in the lake",stony); }
    std::vector<std::uint8_t> b, twin; growFires(*s,fires::map(f),b); growFires(*s,fires::map(f),twin); check(b==twin,id+": the same twice"); check(b.size()==sizeof(Fire)+sizeof(FireMap)+FireMap::kBytes,id+": size",double(b.size())); if (b.size()<sizeof(Fire)+sizeof(FireMap)+FireMap::kBytes) return;
    FireMap m; std::memcpy(&m,b.data()+sizeof(Fire),sizeof m); const auto* p=b.data()+sizeof(Fire)+sizeof m; constexpr int S=FireMap::kSide; const double cell=2*m.half/S; check(m.top>f.level,id+": the rim stands over the lake",m.top-f.level);
    int whole=0, edge=0; for (int k=0;k<S*S;++k) if (p[4*k]>127) { ++whole; edge+=k%S<2 || k%S>S-3 || k/S<2 || k/S>S-3; }
    // From the vent over lava alone: how much of it is reached, how far, how deep down.
    const int vent=std::clamp(int((f.north-m.y+m.half)/cell),0,S-1)*S+std::clamp(int((f.east-m.x+m.half)/cell),0,S-1); check(p[4*vent]>127,id+": lava at the vent",p[4*vent]);
    std::vector<char> on(S*S,0); std::queue<int> q; q.push(vent); on[std::size_t(vent)]=1; int got=0; double far=0, last=0; const auto high=[&](int k) { return s->height(at(m.x-m.half+(k%S+.5)*cell,m.y-m.half+(k/S+.5)*cell),cell); };
    while (!q.empty()) { const int k=q.front(); q.pop(); ++got; const double r=std::hypot(k%S-vent%S,k/S-vent/S)*cell; if (r>far) { far=r; last=high(k); } for (const int d:{1,-1,S,-S}) { const int n=k+d; if (n<0 || n>=S*S || std::abs(n%S-k%S)>1 || on[std::size_t(n)] || p[4*n]<=127) continue; on[std::size_t(n)]=1; q.push(n); } }
    check(got>whole*.9,id+": the flow is one piece",double(got)/std::max(whole,1)); check(far>f.runs*.35,id+": it runs",far/f.runs); check(last<high(vent)-far*.05,id+": downhill",last-high(vent)); check(edge<whole*.02,id+": inside its map",edge);
}
}

int main(int argc, char** argv) {
    if (argc<3) return 2;
    const auto text=[](const char* p) { std::ifstream f(p); return std::string(std::istreambuf_iterator<char>(f),{}); };
    const double R=6.371e6; check(std::fabs(innerHeat(1,R,4.57,0,0)-kEarthHeat)<1e-9,"the Earth"); check(awakeShare(innerHeat(.38,3.39e6,4.57,0,0))==0,"Mars sleeps"); check(awakeShare(innerHeat(.165,1.737e6,4.5,0,0))==0,"the Moon sleeps");
    check(innerHeat(1,R,1,0,0)>innerHeat(1,R,9,0,0),"the young are hotter"); check(innerHeat(1,R,9,48,.05)>innerHeat(1,R,9,48,0),"tides heat"); check(awakeShare(1e6)<=.75,"some always sleep");
    planet(text(argv[2]),"Arrakis",true); const auto worlds=text(argv[1]); planet(worlds,"kepler-452-b",true);
    std::set<std::string_view> ids; for (const auto& e:kEarthFires) { check(ids.insert(e.id).second,"names"); const Tile t=fires::holds(e.fire,R); check(t.level<fires::kLevel && t.side(R)>=e.fire.runs*.6,"its tile is wide enough",t.level); for (const auto& q:kEarthFires) if (q.id!=e.id) check(!(fires::holds(q.fire,R)==t),std::string(e.id)+" and "+std::string(q.id)+" differ"); }
    std::cout<<(bad ? "FAILED" : "OK")<<"\n"; return bad!=0;
}
