// The hurricanes of the giants without rendering: every one in bodies.json is whole, stands where it should and turns the right way.
#include "Storms.h"
#include "engine/data/Json.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>

using namespace genesis::world; namespace planet=genesis::planet;

int main(int argc, char** argv) {
    if (argc<2) { std::fprintf(stderr,"storms_check bodies.json\n"); return 2; }
    std::ifstream in(argv[1],std::ios::binary); const auto list=aiverse::Json::parse(std::string{std::istreambuf_iterator<char>(in),{}}); int bad=0, all=0;
    const auto check=[&](bool ok, const std::string& what) { if (!ok) { std::printf("FAIL %s\n",what.c_str()); ++bad; } };
    for (const auto& b:list["bodies"].items()) {
        const auto& v=b["view"]; if (!v.has("hurricanes")) continue;
        const double R=v["radiusKm"].toDouble()*1e3, flat=v["flattening"].toDouble(), k=1-flat; std::vector<Hurricane> storms; std::set<std::string> ids; const std::string body=b["id"].str()+" ";
        const auto ground=[&](const Vec& d) { const double y=d.y/k; return d*(1/std::sqrt(d.x*d.x+y*y+d.z*d.z)); };
        for (const auto& q:v["hurricanes"].items()) {
            Hurricane h; const std::string id=body+q["id"].str(); check(Hurricane::read(q,h),id+": no size"); storms.push_back(h); ++all;
            check(ids.insert(h.id).second,id+": twice"); check(std::fabs(h.lat)<=90 && std::fabs(h.lon)<=180,id+": place");
            check(!q["basis"].str().empty() && !q["name"]["ru"].str().empty() && !q["name"]["en"].str().empty() && q["year"].toDouble()>1900,id+": no source, name or year");
            const auto seen=q["seen"].str(); check(seen=="eye" || seen=="infrared" || seen=="radio",id+": seen how"); check(h.kind!=Hurricane::Hidden || seen=="radio",id+": hidden means radio only");
            check(h.kind!=Hurricane::Eye || (h.eye>0 && h.eye<h.high && h.inner<h.eye && h.drop()>0),id+": an eye in the storm, with walls");
            check(h.drop()<1.5e5,id+": walls higher than anybody measured"); check(h.kind!=Hurricane::Dark || h.drop()<3e4,id+": a dark spot is a clearing in the haze, not a hole");
            check(q.has("standKm")==(h.eye>0),id+": a place to stand");
            // The cyclones by the poles turn with the planet: anticlockwise in the north, clockwise in the south.
            if (h.eye>0) check(h.spin*h.lat>0,id+": turns the wrong way");
            if (h.wind>0) check(h.turned(60)*h.spin>0 && std::fabs(std::fabs(h.turned(60))*h.rim()-h.wind*60)<1,id+": not the speed of the wind");
        }
        check(storms.size()<=Storms::kMost,body+": more hurricanes than there is room for");
        for (const auto& h:storms) {
            const Vec a=Storms::place(flat,h.lat,h.lon), g=ground(a), up=planet::normalize({g.x,g.y/k/k,g.z}); const auto n=Storms::near(storms,g+up*(1e4/R),up,R,flat,0,ground);
            check(std::fabs(1/n.at.w/h.rim()-1)<1e-3,body+h.id+": another one is nearer to its middle"); if (h.kind!=Hurricane::Eye) { check(n.wall.w==float(h.kind) && std::fabs(Storms::lift(n)+(h.kind==Hurricane::Dark ? h.depth : 0))<=h.depth*.01,body+h.id+": the clouds stand elsewhere"); continue; }
            check(std::fabs(Storms::lift(n)+h.depth)<h.depth*.01,body+h.id+": the floor lies elsewhere");
            const Vec east=std::fabs(up.y)>.99999 ? Vec{0,0,1} : planet::normalize(planet::cross({0,1,0},up)), rim=ground(planet::normalize(g+east*(h.rim()*1.12/R))); const auto w=Storms::near(storms,rim,up,R,flat,0,ground);
            check(Storms::lift(w)>h.wall*.6 && Storms::lift(w)<=h.wall,body+h.id+": no wall round it");
        }
        // The hexagon: near its edge that edge, over the pole the hurricane inside it.
        if (v.has("hexagon")) {
            const double jet=std::sin(std::atan(std::tan(v["hexagon"].toDouble()*planet::kPi/180)*k*k)); const auto kind=[&](double lat) { const Vec a=Storms::place(flat,lat,10); return Storms::near(storms,ground(a)*(1+3e4/R),a,R,flat,0,ground,jet).wall.w; };
            check(kind(v["hexagon"].toDouble())==float(Hurricane::Jet) && kind(90)==float(Hurricane::Eye) && kind(20)==0,body+": the hexagon lies elsewhere");
        }
        const auto sky=Storms::sky(storms,R,flat);
        for (std::size_t i=0;i<storms.size();++i) check(sky.shape[i].x>0 && sky.more[i].z>0 && sky.wall[i].z>0 && sky.at[i].w>0,body+storms[i].id+": does not reach the ball");
        // Neighbours leave each other their eyes.
        for (std::size_t i=0;i<storms.size();++i) for (std::size_t j=0;j<i;++j) if (storms[i].eye>0 && storms[j].eye>0) {
            const double d=planet::length(ground(Storms::place(flat,storms[i].lat,storms[i].lon))-ground(Storms::place(flat,storms[j].lat,storms[j].lon)))*R; check(d>(storms[i].high+storms[j].eye)/2,body+storms[i].id+" lies on "+storms[j].id);
        }
    }
    check(all>=20,"the list is not there"); std::printf("%d hurricanes, %d wrong\n",all,bad); return bad ? 1 : 0;
}
