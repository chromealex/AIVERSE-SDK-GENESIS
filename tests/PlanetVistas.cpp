// Unique places of invented planets (examples/planet/Vistas.h): planet_vistas worlds.json. Every planet looked at has some, they are the same twice,
// tiles meet across them, coming closer only adds detail, water is level, the land round it is of its kind, shares of the cover stay whole, no wall breaks into teeth, and each has a point of view a camera can take.
#include "../examples/planet/Imagine.h"
#include "../examples/planet/Vistas.h"
#include <cstring>
#include <fstream>
#include <iostream>
#include <mutex>
#include <set>
#include <sstream>
#include <thread>

using namespace genesis::planet;
namespace {
int bad=0; std::mutex one_;
void check(bool ok, const std::string& what, double got=0) { if (ok) return; const std::lock_guard<std::mutex> hold(one_); if (++bad<60) std::cout<<"FAILED "<<what<<": "<<got<<"\n"; }
constexpr int n=128, row=n+3;
struct Baked { std::vector<double> h; std::vector<Cover> c; double at(int i, int j) const { return h[std::size_t((j+1)*row+i+1)]; } };
Baked bake(const Surface& s, Tile t) { Baked b{std::vector<double>(row*row),std::vector<Cover>(row*row)}; s.fill(t,n,b.h.data(),b.c.data()); return b; }
}

/// The land goes up and down as steep as it likes, but never breaks: a mesh that crosses a break aslant stands on it with every other point, a row of teeth
/// along the edge. Walks `far` metres to each side of a direction and halves each steep stretch down to a fiftieth of a millimetre: a pile of beds may stand two hundred to one and is whole all the same. Tells the greatest break, metres.
double breaks(const Surface& s, Vec d, double turn, double far, double clear, Vec& where) {
    const double R=s.radius(), step=3, fine=.05; const Vec east=normalize(cross({0,1,0},d)), way=east*std::cos(turn)+cross(d,east)*std::sin(turn); double worst=0;
    const auto at=[&](double x) { return normalize(d+way*(x/R)); }; double was=s.height(at(-far),fine);
    for (double x=step-far;x<far;x+=step) {
        const double h=s.height(at(x),fine); double a=x-step, b=x, ha=was, hb=h; was=h; if (std::fabs(h-ha)<step || std::fabs(x)<clear) continue;
        for (int k=0;k<17;++k) { const double m=(a+b)/2, hm=s.height(at(m),fine); if (std::fabs(hm-ha)>std::fabs(hb-hm)) b=m, hb=hm; else a=m, ha=hm; }
        if (std::fabs(hb-ha)>worst) { worst=std::fabs(hb-ha); where=at(a); }
    }
    return worst;
}
/// Teeth of a tile: points that stand over all that lie round them by more than four fifths of a step of the mesh. Broken rock has a few, a torn edge a row of them.
int teeth(const Surface& s, Vec d, int level) {
    double a, b; const int face=faceOf(d,a,b), m=1<<level; const Tile t{face,level,std::clamp(int((a+1)*.5*m),0,m-1),std::clamp(int((b+1)*.5*m),0,m-1)}; const Baked o=bake(s,t); const double least=.8*t.side(s.radius())/n; int sum=0;
    for (int j=0;j<=n;++j) for (int i=0;i<=n;++i) { double round=-1e9; for (int y=-1;y<2;++y) for (int x=-1;x<2;++x) if (x || y) round=std::max(round,o.at(i+x,j+y)); sum+=o.at(i,j)-round>least; }
    return sum;
}

int main(int argc, char** argv) {
    if (argc<2) return 2;
    std::ifstream f(argv[1]); int seen=0; std::set<int> kinds; std::vector<std::thread> hands;      // a planet a thread
    for (std::string line;std::getline(f,line);) {
        const auto colon=line.find("\":{"); if (colon==std::string::npos) continue;
        const std::string id=line.substr(1,colon-1), body=line.substr(colon+2,line.rfind('}')-colon-1);
        if (id!="kepler-452-b" && id!="gj-667-c-c" && id!="toi-700-d" && id!="cd-cet-b" && id!="au-mic-d") continue;
        ++seen; hands.emplace_back([id,body,&kinds] {
        const auto o=imagine(body,512); const auto rgba=[](const std::vector<std::uint8_t>& v) { std::vector<std::uint8_t> q; for (std::size_t i=0;i<v.size();i+=3) q.insert(q.end(),{v[i],v[i+1],v[i+2],255}); return q; };
        const auto life=rgba(o.life), soil=rgba(o.ground); const auto make=[&] { return open({o.globe,512,256,o.relief.data(),{256,128,life.data()},{256,128,soil.data()},{},{}}); };
        const auto s=make(), twin=make(); const auto* all=vistasOf(s.get()); check(all!=nullptr,id+" has a layer of places"); if (!all) return;
        // Something was built at a place: the planet keeps it there by its kind, middle, turn and seed, whatever its squares would choose.
        if (id=="kepler-452-b") for (const auto* v:all->finest(24)) if (v->kind==Vista::Valley) {
            const Vec east=normalize(cross({0,1,0},v->at)), north=cross(v->at,east); std::ostringstream w; w.precision(17);
            w<<"{\"kept\":[{\"kind\":\"valley\",\"place\":["<<latitude(v->at)<<","<<longitude(v->at)<<","<<std::atan2(dot(v->ahead,north),dot(v->ahead,east))<<","<<v->seed<<"]}],"<<o.globe.substr(1);
            const auto held=open({w.str(),512,256,o.relief.data(),{256,128,life.data()},{256,128,soil.data()},{},{}}); const auto* q=vistasOf(held.get())->near(v->at);
            check(q && q->kind==v->kind && q->seed==v->seed && length(q->at-v->at)<1e-9 && length(q->ahead-v->ahead)<1e-9 && q->tall==v->tall,id+": a place that is kept"); break;
        }
        const auto list=all->finest(24), again=vistasOf(twin.get())->finest(24); check(list.size()>=4,id+": places",double(list.size())); check(list.size()==again.size(),id+": the same places twice"); std::set<int> own;
        for (std::size_t k=0;k<std::min(list.size(),again.size());++k) check(list[k]->kind==again[k]->kind && list[k]->at.x==again[k]->at.x && list[k]->tall==again[k]->tall,id+": the same place twice",double(k));
        for (const auto* v:list) {
            if (!own.insert(v->kind).second) continue;
            { const std::lock_guard<std::mutex> hold(one_); kinds.insert(v->kind); }
            const std::string name=id+" "+Vista::kNames[v->kind]; const auto p=all->pose(*v);
            check(p.tilt>=0 && p.tilt<89.4 && p.distance>1 && p.distance<30001,name+": a camera can stand there, tilt",p.tilt);
            const Vec to=direction(p.lat,p.lon); check(length(to-v->at)*s->radius()<v->reach+30000,name+": it looks at the place");
            // The star of a sunset stands low where the picture looks, over the last of the mountains.
            if (v->kind==Vista::Gate) {
                double lat=0, lon=0; const auto e=all->seat(*v); const Vec stand=all->at(*v,e.x,e.y); const bool moves=all->dusk(*v,lat,lon); const Vec star=moves ? direction(lat,lon) : Vec{1,0,0};
                const double high=std::asin(dot(star,stand))*180/kPi; const Vec way=normalize(star-stand*dot(star,stand)); double ridge=-90; const Vec eye=stand*(s->radius()+s->height(stand,4)+e.up);
                for (double x=e.x+400;x<30000;x+=200) { const Vec d=all->at(*v,x,e.y); ridge=std::max(ridge,std::asin(dot(normalize(d*(s->radius()+std::max(s->height(d,60),s->sea()))-eye),stand))*180/kPi); }
                check(high>-.3 && high<6,name+": the star is low",high); check(dot(way,v->ahead)>.999,name+": the star is in the gap",dot(way,v->ahead)); check(ridge<high+1.5,name+": the last mountains leave the star free",ridge-high);
                check(!moves || std::fabs(lat)<7,name+": a star that goes down due west",lat);
            }
            if (v->kind==Vista::Braids) {
                double a, b; int wet=0, stones=0; const int face=faceOf(all->at(*v,-900,0),a,b), m=1<<14; const Baked o=bake(*all,{face,14,int((a+1)*.5*m),int((b+1)*.5*m)}); for (const auto& c:o.c) { wet+=c.lake>127; stones+=!c.lake && c.rock>120 && !c.trees; }
                check(wet>100,name+": water in the arms",wet); check(stones>wet/2,name+": stones between them",stones);
            }
            // No break anywhere: not at the edges of walls, not where two forms meet, not in the land round it. Under the lava of a crater its floor may have one.
            { Vec w=v->at; const double clear=v->kind==Vista::Cone ? v->fire.mouth*1.2 : 0; const auto place=[&] { return " at "+std::to_string(latitude(w))+" "+std::to_string(longitude(w)); };
              for (int k=0;k<3;++k) { const double got=breaks(*s,v->at,.4+k*kPi/3,9000,clear,w); check(got<.1,name+": the land does not break"+place(),got); }
              const double got=breaks(*s,all->at(*v,41000,29000),.7,6000,0,w); check(got<.1,name+": the land round it does not break"+place(),got);
              // And the edge of the steepest wall is even, from afar and close by.
              const Vec east=normalize(cross({0,1,0},v->at)); double steep=0, was=s->height(v->at,1); Vec edge=v->at; for (double x=8;x<8000;x+=8) { const Vec q=normalize(v->at+east*(x/s->radius())); const double h=s->height(q,1); if (std::fabs(h-was)>steep) steep=std::fabs(h-was), edge=q; was=h; }
              for (const int level:{14,16,17,18}) { const int got=teeth(*s,edge,level); check(got<20,name+": no teeth on the edge, level "+std::to_string(level)+" at "+std::to_string(latitude(edge))+" "+std::to_string(longitude(edge)),got); } }
            // From the whole place to a few steps before the eye, where it looks at and where it stands.
            // And out in the land round it, fifty kilometres away.
            const bool wide=id!="au-mic-d" /* no air, so no such lands */ && (v->kind==Vista::Canyon || v->kind==Vista::Loops || v->kind==Vista::Buttes || v->kind==Vista::Hoodoos || v->kind==Vista::Stripes || v->kind==Vista::Towers);
            if (wide) { int held=0; for (int k=0;k<12;++k) held+=all->country(all->at(*v,38000*std::cos(k*kPi/6),38000*std::sin(k*kPi/6)))>.3; check(held>=6,name+": it stands in a wide land of its kind",held); }
            for (const Vec d:{v->at,all->at(*v,v->eye.x,v->eye.y),all->at(*v,41000,29000)}) for (const int level:{8,10,12,14,17}) {
                double a, b; const int face=faceOf(d,a,b), m=1<<level; const Tile t{face,level,std::clamp(int((a+1)*.5*m),0,m-2),std::clamp(int((b+1)*.5*m),0,m-1)};
                const Baked one=bake(*s,t); const double step=t.side(s->radius())/n; check(one.h==bake(*twin,t).h,name+": the same tile twice",level);
                const auto paint=bake(*all,t).c; const Baked next=bake(*s,{face,level,t.x+1,t.y}); double off=0, wall=0, sum=0      /* of the place itself: dunes over it bring their own sand */, tilted=0;
                for (int j=0;j<=n;++j) off=std::max(off,std::fabs(one.at(n,j)-next.at(0,j)));
                for (int j=0;j<=n;j+=16) for (int i=0;i<=n;i+=16) { const double h=s->height(t.at(double(i)/n,double(j)/n),step); wall=std::max(wall,std::fabs(h-one.at(i,j))); }
                for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
                    const auto& c=paint[std::size_t((j+1)*row+i+1)]; const double q=c.sand+c.soil+c.rock+c.snow; if (!c.lake && !c.ice && !c.lava) sum=std::max(sum,q);
                    if (!std::isfinite(one.at(i,j))) check(false,name+": a height is a number",level);
                    if (const auto& e=paint[std::size_t((j+1)*row+i+2)];c.lake>127 && e.lake>127) tilted=std::max(tilted,std::fabs(one.at(i,j)-one.at(i+1,j))/step);
                }
                check(off==0,name+": neighbours meet, level "+std::to_string(level),off); check(wall<std::max(.6*step,.05),name+": one height by both ways, level "+std::to_string(level),wall/step);
                double drowned=0; for (int j=0;j<n;j+=8) for (int i=0;i<n;i+=8) if (paint[std::size_t((j+1)*row+i+1)].lake>127) drowned=std::max(drowned,std::fabs(all->water(t.at(double(i)/n,double(j)/n),step)-one.at(i,j)));
                int dry=0; double pit=0; for (const auto& c:paint) if (c.deep>-1e8f) { dry+=(c.lake>127)!=(c.deep>0); pit=std::max(pit,double(c.deep)); }
                check(!dry,name+": water has a depth and its bank has none, level "+std::to_string(level),dry); check(pit<500,name+": no lake is a shaft, level "+std::to_string(level),pit);
                check(drowned<.05+.05*step,name+": a lake tells its level, level "+std::to_string(level),drowned);
                check(sum<=258,name+": shares of the cover, level "+std::to_string(level),sum); check(tilted<.2,name+": water is level, level "+std::to_string(level),tilted);
                // Coming closer: the four children stand on the parent's ground, but for the walls that a coarse mesh cannot hold.
                if (level<17) { const Baked child=bake(*s,{face,level+1,t.x*2,t.y*2}); int far=0; for (int j=0;j<=n;j+=2) for (int i=0;i<=n;i+=2) far+=std::fabs(child.at(i,j)-one.at(i/2,j/2))>2.2*step; check(far<65*65/30,name+": a child stands on its parent, level "+std::to_string(level),far); }
            }
        } });
    }
    for (auto& t:hands) t.join();
    check(seen==5,"planets looked at",seen); check(kinds.size()>=11,"kinds of places",double(kinds.size()));
    // A planet with a relief of its own, or the Earth, gets none.
    Look l; l.radiusM=6371000; l.earth=true; check(!Vistas::suits(l),"the Earth keeps its own land"); l.earth=false; l.measuredRelief=true; check(!Vistas::suits(l),"a measured body keeps its own land");
    if (!bad) std::cout<<"planet vistas: ok, "<<kinds.size()<<" kinds of places\n";
    return bad!=0;
}
