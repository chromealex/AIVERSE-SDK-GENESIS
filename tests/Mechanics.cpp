// Mechanics of finished bodies (src/Mechanics.h, src/MorphMeasure.h): the meter reads known solids
// right; living animals pass and animals that cannot be are refused; the planet's own baked bodies
// pass on Earth, and the same bodies fail when they are blown up, put on sticks or lose their wings.
//   mechanics <output.txt>
#include "Bake.h"
#include <cstdio>
#include <fstream>
#include <set>
#include <stdexcept>
#include <string>

namespace mo=aiverse::genesis::morph;
namespace mc=aiverse::genesis::mechanics;
namespace bp=aiverse::genesis::bodyplan;
namespace bake=aiverse::genesis::scene::bake;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": " #test); } while(false)

namespace {
std::string out;
template <class... A> void say(const char* format,A... a) {
    char s[512];
    std::snprintf(s,sizeof s,format,a...);
    out+=s; out+='\n';
    std::printf("mechanics: %s\n",s);
}
bool near(double x,double want,double share) { return std::fabs(x-want)<=share*want; }

void box(mo::Surface& s,mo::Vec3 lo,mo::Vec3 hi,int part=0) {
    const int base=int(s.positions.size());
    for (int k=0;k<8;++k) s.positions.push_back({k&1 ? hi[0] : lo[0],k&2 ? hi[1] : lo[1],k&4 ? hi[2] : lo[2]});
    for (int i:{0,2,3, 0,3,1, 4,5,7, 4,7,6, 0,1,5, 0,5,4, 2,6,7, 2,7,3, 0,4,6, 0,6,2, 1,3,7, 1,7,5}) s.indices.push_back(base+i);
    for (int k=0;k<12;++k) s.faceParts.push_back(part);
}

void meter() {
    // Two boxes that overlap in a quarter of each: the union counts once, the section is exact.
    mo::Surface s;
    box(s,{0,0,0},{1,1,2});
    box(s,{.5,.5,0},{1.5,1.5,2});
    const auto m=mo::measure::weld(s);
    const auto c=mo::measure::columns(m,1,.01,[](int) { return true; });
    double v=0;
    for (const auto& h:c.hits) {
        int w=0;
        for (std::size_t k=0;k<h.size();++k) { w+=h[k].sign; if (w>0) v+=(h[k+1].at-h[k].at)*c.cellArea(); }
        CHECK(w==0);
    }
    say("two overlapping boxes: %.3f m3 (3.5)",v);
    CHECK(near(v,3.5,.02));
    CHECK(near(mo::measure::section(m,{.25,.25,1},{0,0,1}),1,1e-6));
    CHECK(near(mo::measure::section(m,{.25,.25,1},{1,0,0}),2,1e-6));   // across the first box: 1 x 2
    // A thin piece ends inside a wide one: each part is measured by its own loop.
    mo::Surface nested;
    box(nested,{-1,-1,0},{1,1,2},1);
    box(nested,{-.2,-.2,-1},{.2,.2,1.5},0);
    const auto inner=mo::measure::weld(nested);
    CHECK(near(mo::measure::section(inner,{0,0,1},{0,0,1}),.16,1e-6));
    CHECK(near(mo::measure::section(inner,{0,0,1},{0,0,1},1),4,1e-6));
    CHECK(near(mo::measure::section(inner,{0,0,1},{0,0,1},0),.16,1e-6));
    CHECK(near(mo::measure::shadow(m,2,.01,[](int) { return true; }),1.75,.02));
    CHECK(near(mo::measure::hullMargin({{-1,-1},{1,-1},{1,1},{-1,1},{0,0}}),1,1e-9));
    CHECK(near(-mo::measure::hullMargin({{1,-1},{3,-1},{3,1},{1,1}}),1,1e-9));
}

void flyers() {
    // Mass, span and wing area: Pennycuick et al. 2013 (J. R. Soc. Interface 10, 20130419), the condor and
    // Argentavis from Chatterjee et al. 2007 (PNAS 104, 12398; condor span 2.8 m: ours). Body width: Pennycuick's 0.00813 m^0.666.
    struct Bird { const char* name; double m,b,s; };
    const mc::World w;
    const auto margin=[&](const Bird& x) {
        const auto f=mc::flight(x.m,x.b,x.s,.00813*std::pow(x.m,.666),w);
        say("%s: %.3g W to fly, margin %.2f",x.name,f.power,mc::flightPower(x.m,f.beat)/f.power);
        return mc::flightPower(x.m,f.beat)/f.power;
    };
    for (const Bird& x:{Bird{"pied wagtail",.0195,.261,.0127},{"dunlin",.0477,.346,.0147},{"starling",.085,.384,.0251},
                        {"red knot",.118,.516,.0293},{"common tern",.131,.781,.0507},{"teal",.231,.597,.0448},{"kestrel",.229,.771,.0791},
                        {"grey heron",1.21,1.6,.358},{"red-throated diver",2.31,1.15,.128},{"greylag goose",3.65,1.6,.333},
                        {"white-tailed eagle",4,2.19,.713},{"mute swan",8.94,2.3,.683},{"California condor",9.5,2.8,1.32}})
        CHECK(margin(x)>2.5);
    // The largest flying bird: on the edge. Published least power 600 W.
    const Bird giant{"Argentavis",70,7,8.11};
    const double g=margin(giant);
    CHECK(g>1 && g<2.5);
    CHECK(near(mc::flight(70,7,8.11,.00813*std::pow(70,.666),w).power,600,.4));
    CHECK(margin({"an ostrich on its own wings",100,2,.6})<1);
}

void bones() {
    // A chipmunk at a gallop: 31 to 86 MPa measured in its leg bones (Biewener 1983, in Biewener 2005).
    // Bone girth from Campione & Evans 2012; crouched posture (tilt 50 degrees, muscle lever 0.15 of the arm) assumed.
    const auto girth=[](double kg) { return std::pow(10,(std::log10(kg*1000)+1.104)/2.749)/2*1e-3; };
    const auto stress=[&](double kg,double share,double duty,double length,double tilt,double ema) {
        const double r=girth(kg)/(2*mc::kPi), outer=mc::kPi*r*r/(mc::kBoneRadius*mc::kBoneRadius);
        const mc::Leg leg{share,duty,{{length,outer,mc::lever(outer)/ema,0,tilt,outer}}};
        return mc::load(leg,kg*9.81,1,false).stress/1e6;
    };
    const double chipmunk=stress(.1,.5,.3,.027,.87,.15), elephant=stress(3000,.3,.7,.9,.17,.68);
    say("bone stress: galloping chipmunk %.0f MPa (31-86 measured), walking elephant %.0f MPa",chipmunk,elephant);
    CHECK(chipmunk>25 && chipmunk<90);
    CHECK(elephant<mc::kBoneStrength/1e6/4);
    CHECK(stress(3e6,.3,.7,9,.17,.68)>mc::kBoneStrength/1e6*.2);   // stress climbs with size
    CHECK(stress(3e6,.3,.7,9,.17,.68)>stress(3000,.3,.7,.9,.17,.68));
}

mc::Body ball(double kg,double fur) {   // an egg-shaped body
    mc::Body b;
    b.mass=kg; b.volume=kg/1000; b.skinArea=.1*std::pow(kg,2./3); b.insulation=fur;   // Meeh's constant 0.1
    return b;
}
void warmth() {
    mc::World w;
    const auto verdict=[&](double kg,double fur,double airC) {
        w.meanC=w.winterC=airC;
        const auto r=mc::check(ball(kg,fur),w);
        return r.find("cold")->margin();
    };
    say("cold: arctic fox at -40 C %.2f, naked human at +27 C %.2f, naked shrew at -40 C %.2f",verdict(4.5,.05,-40),verdict(70,0,27),verdict(.005,0,-40));
    CHECK(verdict(4.5,.05,-40)>2);
    CHECK(verdict(70,0,27)>3);
    CHECK(verdict(.005,0,-40)<1);
    w.meanC=w.winterC=60;
    CHECK(mc::check(ball(70,.02),w).find("heat")->verdict==mc::Verdict::fail);
}

// The heat balance the plans are chosen by (bodyplan::warmthReserve) on living animals in their winters.
void balance() {
    using N=bp::Niche; using F=bp::Form; using C=bp::Cover;
    const auto reserve=[](N n,F f,C c,double kg,int winterC) {
        bp::Environment e;
        e.temperature_C=winterC; e.swing_C=0;
        auto s=bp::setting(n,e);
        s.massMg=bp::I(kg*1e6);
        bp::Option o;
        o.form=f; o.cover=c;
        return double(bp::warmthReserve(s,o))/1000;
    };
    const double chickadee=reserve(N::flyer,F::legged,C::feathers,.011,-15), fox=reserve(N::predator,F::legged,C::fur,3.5,-30),
        penguin=reserve(N::swimmer,F::flippered,C::feathers,1.1,12), porpoise=reserve(N::swimmer,F::flippered,C::skin,50,5),
        elephant=reserve(N::grazer,F::legged,C::skin,3000,10);
    say("heat made over heat lost: chickadee at -15 C %.2f, arctic fox at -30 C %.2f, little penguin %.2f, porpoise %.2f, elephant %.2f",chickadee,fox,penguin,porpoise,elephant);
    for (double x:{chickadee,fox,penguin,porpoise,elephant}) CHECK(x>1.2);
    // What nobody has seen: a warm scaled or shelled fish of 2 kg, a small seal without fur, a furred beetle.
    CHECK(reserve(N::swimmer,F::legged,C::scales,2,7)<1);
    CHECK(reserve(N::swimmer,F::legged,C::shell,2,7)<1);
    CHECK(reserve(N::swimmer,F::flippered,C::skin,2,7)<1);
    CHECK(reserve(N::crawler,F::legged,C::fur,8e-5,7)<1);
    // The table a planet offers holds only bodies that stay warm there, and never runs dry.
    for (int T:{-40,-15,15,40}) for (int g:{400,1000,2300}) for (auto n:bp::niches) {
        bp::Environment e;
        e.temperature_C=T; e.gravity_mg=g; e.swing_C=10;
        const auto s=bp::setting(n,e);
        const auto all=bp::options(s);
        CHECK(!all.empty());
        for (const auto& o:all) CHECK(bp::staysWarm(s,o));
    }
}

// Bakes a plan after `change` has worked on its parts.
template <class Change>
bake::Result body(bp::Niche n,const bp::Environment& e,Change change) {
    const auto p=bp::design(n,e);
    auto plan=mo::buildPlan(mo::parseTraits(bp::vector(p)),7);
    change(plan);
    bake::Options o;
    o.blend=true;
    o.gravity=double(e.gravity_mg)/1000;
    o.judge=bake::judge(p,e);
    return bake::bakeAt(plan,o,1);
}
void grow(mo::Plan& p,double k) {
    for (auto& q:p.parts) {
        for (auto& x:q.points) x=mo::scale(x,k);
        for (auto& r:q.radii) r={r[0]*k,r[1]*k};
    }
}
void bodies() {
    using V=mc::Verdict;
    const bp::Environment earth;
    for (auto n:bp::niches) {
        const auto r=body(n,earth,[](mo::Plan&) {});
        std::string bad;
        for (const auto& c:r.mechanics->checks) if (c.verdict!=V::ok) bad+=std::string(" ")+c.id+" "+mc::name(c.verdict);
        say("Earth %s: %.3g kg of mesh for %.3g kg of plan, %s%s",bp::name(n),r.body->mass,r.body->plannedMass,mc::name(r.mechanics->verdict),bad.c_str());
        CHECK(r.mechanics->verdict!=V::fail);
        CHECK(r.body->openShare<.01);
        CHECK((n==bp::Niche::swimmer)==(r.mechanics->find("stand")==nullptr));
        CHECK((n==bp::Niche::flyer || n==bp::Niche::crawler)==(r.mechanics->find("flight")!=nullptr));
    }
    // Every body plan a niche weighs up, the losing ones too: the mesh weighs what the plan says.
    // Walkers and swimmers within 18 %, flyers within 20 %; insects are drawn to whole millimetres.
    for (auto n:bp::niches) {
        std::string all;
        std::set<std::string> seen;
        bool good=true;
        for (const auto& o:bp::design(n,earth).options) {
            if (!seen.insert(std::string(bp::name(o.form))+bp::name(o.skeleton)+bp::name(o.cover)+std::to_string(o.wingPairs)).second) continue;
            const auto p=bp::develop(n,earth,o);
            if (o.form==bp::Form::burrowing && o.wingPairs) continue;   // a 70 kg winged mole cricket: never chosen, all wing
            bake::Options b;
            b.blend=true;
            b.judge=bake::judge(p,earth);
            const auto r=bake::bakeAt(mo::buildPlan(mo::parseTraits(bp::vector(p)),7),b,1);
            const double ratio=r.body->mass/r.body->plannedMass, off=n==bp::Niche::crawler ? .45 : n==bp::Niche::flyer ? .2 : .18;
            char s[48];
            std::snprintf(s,sizeof s," %s %.2f",bp::name(o.form),ratio);
            all+=s;
            if (!(ratio>1-off && ratio<1+off)) say("%s %s %s, %d legs, %d wings: %.2f",bp::name(n),bp::name(o.form),bp::name(o.cover),2*o.legPairs,2*o.wingPairs,ratio);
            good=good && ratio>1-off && ratio<1+off;
        }
        say("Earth %s, mesh over plan:%s",bp::name(n),all.substr(0,400).c_str());
        CHECK(good);
    }
    // Those the coldest seas and air leave: the finished bodies stay warm too. Chitin flyers stand on any number of legs.
    bp::Environment cold, light;
    cold.temperature_C=-10; cold.swing_C=10;
    light.gravity_mg=600; light.oxygen_permille=300;
    for (const auto& e:{earth,cold,light}) for (auto n:{bp::Niche::flyer,bp::Niche::swimmer}) {
        std::set<std::string> seen;
        for (const auto& o:bp::design(n,e).options) {
            const bool chitin=n==bp::Niche::flyer && o.cover==bp::Cover::chitin;
            if (!chitin && o.thermo!=bp::Thermo::endotherm) continue;
            if (!seen.insert(std::string(bp::name(o.form))+bp::name(o.cover)+(chitin ? std::to_string(o.legPairs) : "")).second) continue;
            const auto p=bp::develop(n,e,o);
            bake::Options b;
            b.blend=true;
            b.gravity=double(e.gravity_mg)/1000;
            b.judge=bake::judge(p,e);
            const auto r=bake::bakeAt(mo::buildPlan(mo::parseTraits(bp::vector(p)),7),b,1);
            for (const char* id:{"cold","cuticle","buckling"}) if (const auto* c=r.mechanics->find(id)) {
                if (c->verdict==V::fail) say("%s %s %s, %d legs: %s %.2f",bp::name(n),bp::name(o.form),bp::name(o.cover),2*o.legPairs,id,c->margin());
                CHECK(c->verdict!=V::fail);
            }
        }
    }
    const auto refused=[&](const char* what,const bake::Result& r,const char* id) {
        const auto* c=r.mechanics->find(id);
        CHECK(c);
        say("%s: %s, %s margin %.2f",what,mc::name(r.mechanics->verdict),id,c->margin());
        CHECK(c->verdict==V::fail && r.mechanics->verdict==V::fail);
    };
    refused("grazer ten times as long",body(bp::Niche::grazer,earth,[](mo::Plan& p) { grow(p,10); }),"muscle");
    refused("beetle 300 times as long",body(bp::Niche::crawler,earth,[](mo::Plan& p) { grow(p,300); }),"cuticle");
    refused("bird 15 times as long",body(bp::Niche::flyer,earth,[](mo::Plan& p) { grow(p,15); }),"flight");
    refused("grazer on sticks",body(bp::Niche::grazer,earth,[](mo::Plan& p) {
        for (auto& q:p.parts) if (q.role=="limb") for (auto& r:q.radii) r={r[0]*.3,r[1]*.3};
    }),"bone");
    refused("grazer with all feet under its rump",body(bp::Niche::grazer,earth,[](mo::Plan& p) {
        for (auto& q:p.parts) if (q.role=="limb") {
            const double back=p.parts[0].points.front()[2]-.4-q.points.back()[2];
            for (std::size_t k=0;k<q.points.size();++k) q.points[k][2]+=back*double(k)/double(q.points.size()-1);
        }
    }),"stand");
    // Alike predators get alike necks, whichever mesher drew them.
    bp::Environment dim,dry;
    dim.temperature_C=26; dim.light_permille=300;
    dry.temperature_C=36; dry.rain_mm=200;
    for (const auto& e:{dim,dry}) {
        const auto p=bp::design(bp::Niche::predator,e);
        const auto plan=mo::buildPlan(mo::parseTraits(bp::vector(p)),7);
        double limit[3]={};
        for (int k=0;k<3;++k) {
            bake::Options o;
            o.blend=k==0; o.tubes=k==1;
            o.judge=bake::judge(p,e);
            const auto r=bake::bakeAt(plan,o,1);
            const auto* c=r.mechanics->find("neck");
            CHECK(c && c->verdict!=V::fail);
            limit[k]=c->limit;
            say("predator neck, %s: %.0f N for %.0f N, thinnest section %.2f of the plan",k==0 ? "blend" : k==1 ? "tubes" : "contoured",c->limit,c->value,r.body->thinnest);
        }
        CHECK(near(limit[1]/limit[0],1,.3));
        CHECK(near(limit[2]/limit[0],1,.3));
    }
    // The same meshes on another planet: gravity alone turns the verdict.
    const auto deer=body(bp::Niche::grazer,earth,[](mo::Plan&) {});
    auto heavy=mc::world(earth);
    heavy.g*=10;
    CHECK(mc::check(*deer.body,heavy).verdict==V::fail);
    // Reports are reproducible, and measuring does not touch the model.
    const auto again=body(bp::Niche::grazer,earth,[](mo::Plan&) {});
    CHECK(mc::json(*deer.mechanics,*deer.body)==mc::json(*again.mechanics,*again.body));
    bake::Options plain;
    plain.blend=true;
    CHECK(bake::bakeAt(mo::buildPlan(mo::parseTraits(bp::vector(bp::design(bp::Niche::grazer,earth))),7),plain,1).glb==deer.glb);
}
}  // namespace

int main(int argc,char** argv) try {
    meter();
    flyers();
    bones();
    warmth();
    balance();
    bodies();
    if (argc>1) std::ofstream(argv[1],std::ios::binary)<<out;
    std::puts("mechanics: ok");
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr,"mechanics: %s\n",e.what());
    return 1;
}
