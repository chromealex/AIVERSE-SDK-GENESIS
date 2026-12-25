// Plants grown at run time on their way into the scene: the bytes of src/FloraFile.h, the list of examples/planet/Herbs.h, the storeys of Wood.h.
#include "../examples/world/Etc.h"
#include "../examples/world/GrownPack.h"
#include <cstdio>
#include <limits>

using namespace genesis::planet;
namespace flora=aiverse::genesis::flora;
static int bad=0;
static void check(bool ok, const char* what, double value=0) { if (!ok) { std::printf("FAIL %s (%g)\n",what,value); ++bad; } }

/// The file read back as Forest.h reads it.
struct Back {
    struct Part { std::uint32_t variant, level, vertices, indices, high, wide; }; std::vector<Part> parts; bool sound=true; double worst=0;
    explicit Back(const std::string& s, const flora::Model& m) {
        const auto* b=reinterpret_cast<const std::uint8_t*>(s.data()); std::uint32_t n=0; std::memcpy(&n,b,4); parts.resize(n); std::memcpy(parts.data(),b+4,n*sizeof(Part)); std::size_t at=4+n*sizeof(Part);
        const auto planes=[&](std::size_t count, std::size_t width) { std::vector<std::uint8_t> o(count*width); for (std::size_t p=0;p<width;++p) { std::uint8_t last=0; for (std::size_t i=0;i<count;++i) o[i*width+p]=last=std::uint8_t(last+b[at++]); } return o; };
        for (const auto& p:parts) {
            if (at+p.vertices*28ull+p.indices*2ull>s.size()) { sound=false; return; }
            const auto v=planes(p.vertices,28), x=planes(p.indices,2); std::uint16_t last=0; sound&=p.vertices<65536 && p.indices>0 && p.indices%3==0;
            for (std::size_t i=0;i<p.indices;++i) { std::uint16_t d; std::memcpy(&d,&x[i*2],2); last=std::uint16_t(last+d); sound&=last<p.vertices; }
            // Every place comes back to a fraction of a millimetre: compared by the box around all of them.
            double lo[3]={1e9,1e9,1e9}, hi[3]={-1e9,-1e9,-1e9}, a[3]={1e9,1e9,1e9}, c[3]={-1e9,-1e9,-1e9}; const double part[3]={p.wide/1000.,p.high/1000.,p.wide/1000.};
            for (std::size_t i=0;i<p.vertices;++i) for (int k=0;k<3;++k) { std::int16_t q, o; std::memcpy(&q,&v[i*28+std::size_t(k)*2],2); std::memcpy(&o,&v[i*28+8+std::size_t(k)*2],2); const double at_=q/32767.*2*part[k]+o/8192.; lo[k]=std::min(lo[k],at_); hi[k]=std::max(hi[k],at_); }
            const auto& l=m.variants[p.variant].level[p.level]; std::size_t some=0; for (const auto* q:{&l.rind,&l.leaf}) for (const auto t:q->index) { const auto& e=q->vertices[t].p; ++some; const double w[3]={e.x,e.y,e.z}; for (int k=0;k<3;++k) { a[k]=std::min(a[k],w[k]); c[k]=std::max(c[k],w[k]); } }
            if (some) for (int k=0;k<3;++k) worst=std::max({worst,std::fabs(lo[k]-a[k]),std::fabs(hi[k]-c[k])});
        }
        sound&=at+44<=s.size() && !s.compare(at,4,"OWN2") && !s.compare(at+44,4,"WOO2");
    }
};

struct Ball : Surface {
    Wood own; const Wood* wood() const override { return &own; }
    Climate climate(Vec) const override { return {25,.9}; }
    double radius() const override { return 6.371e6; }
    double height(Vec d, double) const override { return 40*std::sin(d.x*9000)*std::cos(d.z*7000); }
    double sea() const override { return -std::numeric_limits<double>::infinity(); }
    void fill(const Tile& t, int n, double* h, Cover* c) const override { for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) { *h++=height(t.at(double(i)/n,double(j)/n),1); if (c) { *c={}; c->trees=230; ++c; } } }
};

int main() {
    for (const double tall:{.05,1.,14.,90.}) {
        flora::Genome g; g.seed=77; g.wood.height=tall; const auto m=flora::grow(g,128,2); const auto s=flora::file(m); const Back b(s,m);
        check(b.sound,"the bytes are those Forest.h reads, a plant of so many metres",tall); check(b.parts.size()==6,"three levels for each of two",double(b.parts.size())); check(b.worst<std::max(.0006,tall*2e-4),"places come back, metres off",b.worst);
        check(s==flora::file(flora::grow(g,128,2)),"the same plant twice",tall);
    }
    // No sprig hangs in the air: from where each begins, wood that is drawn near by, a bough or a thin shoot, is within reach of a hand.
    for (const double tall:{3.,14.,40.}) {
        flora::Genome g; g.seed=9; g.wood.height=tall; const auto m=flora::grow(g,64,1); const auto& a=m.variants[0]; const auto& rind=a.level[0].rind; double worst=0; std::size_t n=0; const auto sticks=flora::growWood(g,0);
        const auto off=[](flora::V p, flora::V x, flora::V y) { const auto e=y-x; const double t=std::clamp(dot(p-x,e)/std::max(dot(e,e),1e-12),0.,1.); return len(p-x-e*t); };
        for (std::size_t i=0;i<sticks.anchors.size();i+=1+sticks.anchors.size()/120) if (const auto& q=sticks.anchors[i]; q.what==flora::Anchor::sprig) {
            double d=1e9; for (const auto& w:a.shoots) for (std::size_t k=0;k+1<w.nodes.size();++k) d=std::min(d,off(q.at,w.nodes[k].at,w.nodes[k+1].at)-w.nodes[k].r);
            for (std::size_t k=0;k+2<rind.index.size();k+=3) { const auto x=rind.vertices[rind.index[k]].p, y=rind.vertices[rind.index[k+1]].p, z=rind.vertices[rind.index[k+2]].p; d=std::min({d,off(q.at,x,y),off(q.at,y,z)}); }
            worst=std::max(worst,d); ++n;
        }
        check(n>20,"a tree has sprigs",double(n)); check(worst<.06+tall*.004,"sprigs sit on wood, metres off",worst);
    }
    // An invented planet: its list, and the same without the word for it, for the Earth and for another age.
    const std::string body=R"("seed":"41","make":{"env":[980,120000,230,24,900,400,600,1900,900,0,180,26,900,20],"is":[1,1,1,1,0]},"star":{"temperatureK":5200},"ground":{"soil":[0.2,0.12,0.07]},)", canopy=R"("canopy":{"heightM":24,"crownM":9,"habit":"branched","leaf":"broad","leafColor":[0.03,0.08,0.02])";
    const auto of=[&](const std::string& name, const std::string& more, const std::string& age) { return "{\"name\":\""+name+"\","+body+"\"plants\":{"+more+canopy+age+"}}}"; };
    const std::string yes=of("Nona","\"generated\":true,",""), no=of("Nona","",""), earth=of("Earth","\"generated\":true,",""), old=of("Nona","\"generated\":true,",",\"agoMa\":80");
    check(flourishes(Json(yes)),"an invented planet that says so has plants of its own"); check(!flourishes(Json(no)) && !flourishes(Json(earth)) && !flourishes(Json(old)),"nobody else has");
    const Json j(yes); const auto all=herbs(j); check(!all.empty() && int(all.size())<=kHerbs,"so many species",double(all.size()));
    Wood w=Wood::of(24,9,"branched","broad"); settle(w,all,"nona~1"); Wood again=Wood::of(24,9,"branched","broad"); settle(again,herbs(j),"nona~1");
    check(w.own && w.kinds.size()==all.size() && w.kinds[0].model=="gen:nona~1:plant:0" && w.kinds[0].storey==0,"the main tree comes first");
    for (std::size_t i=0;i<w.kinds.size();++i) check(w.kinds[i].model.data()==again.kinds[i].model.data() && w.kinds[i].share==again.kinds[i].share,"the same list for the worker and for the page",double(i));
    for (std::size_t i=1;i<w.kinds.size();++i) check(w.kinds[i].storey>=w.kinds[i-1].storey,"trees, then what stands between them, then the floor",double(i));
    // Each storey in its round; the floor has tiles of its own, its plants do not fill the tiles of trees.
    Ball ball; Wood three; three.own=true; three.crownM=9; three.kinds={{.model="a",.metres=20},{.model="b",.metres=3,.storey=1},{.model="c",.metres=.4,.storey=2}}; ball.own=three;
    const int level=woodLevel(ball.radius(),three), low=floorLevel(ball.radius(),three); const auto count=[&](int l) { std::array<int,3> n{}; const int k=(1<<l)/2; for (const auto& t:plant(ball,{4,l,k+3,k+5},three,true).trees) { ++n[std::size_t(kindOf(t))]; check(storeyOf(t.age)==kindOf(t),"the storey is written in the age",t.age); } return n; };
    const auto trees=count(level), floor=count(low); check(low>level && trees[0]>100 && trees[1]>100 && !trees[2],"trees and shrubs on a tile of trees",trees[2]); check(!floor[0] && !floor[1] && floor[2]>200 && floor[2]<2400,"a floor on its own, a bounded number",floor[2]);
    for (int s=1;s<3;++s) for (const double g:{0.,.3,.999}) check(storeyOf(float(aged(s,g)))==s,"storeys come back",s);
    check(storeyOf(.7f)==0 && storeyOf(0)==0 && storeyOf(-.42f)==0,"trees and their young have none");
    // A wood is as dark as the planet's numbers say, whatever its species are.
    { const std::string dark=std::string(yes); const auto at=dark.find("\"leafColor\":")+12; const auto wood=[&](const char* leaf) { std::string s=dark; s.replace(at,s.find(']',at)+1-at,leaf); const auto l=herbs(Json(s)); Wood o=Wood::of(24,9,"branched","broad"); settle(o,l,"nona~2"); return double(o.leaf[1]); };
      const double deep=wood("[0.015,0.06,0.008]"), pale=wood("[0.03,0.12,0.016]"); check(deep>.02 && deep<.11,"a dark wood is dark",deep); check(pale>deep*1.5,"a lighter one is lighter",pale/deep); }
    // Beside the trees of a file: those stay first, undergrowth and flowers join them; a flowering floor covers open grass too.
    const Json by(of("Nona","\"undergrowth\":true,\"blooming\":5,","")); check(flourishes(by) && beneath(by) && !beneath(j) && !flourishes(Json(of("Earth","\"undergrowth\":true,",""))),"undergrowth beside the trees of a file");
    const auto low_=herbs(by); Wood mixed=Wood::of(24,9,"branched","broad"); const auto files=mixed.kinds.size(); settle(mixed,low_,"nona~1",true); int showy=0; for (const auto& s:low_) showy+=s.name=="Шароцвет" || s.name=="Огнесвечник";
    check(showy==2 && low_.size()>5 && int(low_.size())<=kUnder+5,"showy flowers and a few plants round them",double(low_.size())); check(files>0 && mixed.kinds.size()==files+low_.size() && mixed.own && mixed.lush>=.3 && mixed.leaf[1]==0,"all of them in one wood");
    for (std::size_t i=0;i<mixed.kinds.size();++i) check((mixed.kinds[i].model.substr(0,4)=="gen:")==(i>=files) && (i<files || mixed.kinds[i].storey>0),"trees of files first, no grown tree among them",double(i));
    struct Lawn : Ball { void fill(const Tile& t, int n, double* h, Cover* c) const override { Ball::fill(t,n,h,c); if (c) for (int i=0;i<(n+3)*(n+3);++i) { c[i].trees=0; c[i].grass=220; } } } lawn; const Tile here{4,low,(1<<low)/2+3,(1<<low)/2+5};
    lawn.own=three; check(plant(lawn,here,three,true).trees.empty(),"a plain floor keeps to the wood"); three.lush=.3; lawn.own=three; const auto bed=plant(lawn,here,three,true).trees.size(); check(bed>120 && bed<2400,"a flowering one covers the grass",double(bed));
    {   // packed for the card where they grew (GrownPack.h): every level of each picture, a quarter of the memory; the model stays as it was
        const auto all=herbs(Json(yes)); const auto plain=genesis::world::grown(all[0].genome,256,1);
        for (const int how:{0,1,2}) { auto g=genesis::world::grown(all[0].genome,256,1); genesis::world::pack(*g,how); check(g->bin==plain->bin,"packing leaves the model alone");
            for (int k=1;k<genesis::world::Grown::kParts;++k) { const int side=g->side(k); check(side==plain->side(k) && g->size(k)==(how ? int(genesis::world::etcSize(side)) : side*side*4),"a packed picture has all its levels",g->size(k)); } }
    }
    if (!bad) std::puts("plant_grown: ok"); return bad!=0;
}
