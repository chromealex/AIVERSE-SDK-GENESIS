// The body of a plant that its planet has chosen (src/Shoot.h) and its way into the scene (examples/planet/Sown.h, Sowing.h). What is drawn must be what was reckoned: as high as its stem, as much leaf as it lives by,
// wood no thicker than it weighs; and the same bytes twice.
#include "../examples/planet/Sowing.h"
#include "../examples/world/Grown.h"
#include <cstdio>

using namespace genesis::planet;
namespace flora=aiverse::genesis::flora; namespace g_=aiverse::genesis;
static int bad=0;
static void check(bool ok, const char* what, double value=0) { if (!ok) { std::printf("FAIL %s (%g)\n",what,value); ++bad; } }

/// Kinds of planets with the numbers of the Earth, as the runs of docs/verdure.md left them: place, m2 of green on a m2, genes.
struct Kind { const char* name; int place; double green; const char* genes; };
static const Kind kinds[]={
    {"a tree",0,0.95605,"3a702379e6be7dd5d581090763d8b2ece37d8e81bb9b44b950101082a9e3483b4a7f554b7b85917a9407faac3d727f4319fc7ffd3eea7e74db301d14352be9461a09f607332a2effff82385a5f44baa3ac568784e1c7c5b14c7ff791cd7dd87f7fa8d48e4c7388753304be769fc7ca828582f57f9bebe769d342"},
    {"a low tree of thick green boughs",0,1.89374,"29752641ac277a9decd68f776aa286ac917aa9ef0638f17541efe07b2a81fbf10778c00f062f573383e37feaa0f2031c76f4b3854684f7dc2a0de04e27e766f77fb681cb58e1413b0edec82337f302810c7fda9c7f538f533dc48123b8da3801279381bf7f778f46de7e812c511e325ffd3d977aaad6b8d38d2f"},
    {"a palm",0,1.64661,"3d17336fe87f7faf938d86b176987f9e8f7ffec9825b859a251adcb18199e593da2af7becc083125ece5f1f3653463b5c242f39fc27fe05e88cbd40a1396a7fcbc78681868c5c61e7f46224a099e22c7002fdb100035817cbdd1eb30be680951f5e78a312462811707a67f95a93942412b4214d0576be66a2d08"},
    {"one great leaf",2,2.36903,"1e136541ea357f81e8fc0c3860967685a87f8181965b34094a0e88054d871ac217ce67faa9cf3d48e520c04167481ba2187a438da8bee481bd67d382320fd0d7f8363681e02d1e6749c691e5c3ff0000000000000000d29f0b7f6bed198181000000000000000000ebc39b44e0d111878c075dcd384c2770c259"},
    {"a green pole",0,1.79924,"4b33217483b0fd4506fc005c7144d8fbe77f9881891fc5cab17fb71c40a32dd2071161dff6c6d80c07f1df78ba181ecfdc74c344aabd7f95f754e6de7bd9ca490810d110ca32406b51978aeb81e4c20ca92f7408562dd072501477a0337f1c19fc7f9ff591b681a71e7fae83e381b1311c07d584f7814869811b"}};

/// m3 inside a closed skin, cones of stems left open at the ends counted as closed.
static double inside(const flora::Mesh& m) { double v=0; for (std::size_t i=0;i+2<m.index.size();i+=3) { const auto &a=m.vertices[m.index[i]].p, &b=m.vertices[m.index[i+1]].p, &c=m.vertices[m.index[i+2]].p; v+=dot(a,flora::cross(b,c))/6; } return std::fabs(v); }

/// m2 of green to be seen on the cards of a level: what its pictures leave open does not count.
static double green_(const flora::Mesh& m, const flora::Image& of) {
    double all=0; for (std::size_t i=0;i+2<m.index.size();i+=3) { const auto &a=m.vertices[m.index[i]], &b=m.vertices[m.index[i+1]], &c=m.vertices[m.index[i+2]]; int hit=0, n=0;
        for (int j=0;j<10;++j) for (int k=0;k<10-j;++k) { const double p=(j+.33)/10, q=(k+.33)/10, o=1-p-q; const auto at=[&](double x, int size) { return std::clamp(int(x*size),0,size-1); }; ++n; hit+=of.at(at(a.u*o+b.u*p+c.u*q,of.w),at(a.v*o+b.v*p+c.v*q,of.h))[3]>127; }
        all+=.5*len(flora::cross(b.p-a.p,c.p-a.p))*hit/n; } return all; }

int main() {
    const g_::biome::Planet earth; const auto w=green::world(earth); std::string lines;
    for (const auto& k:kinds) {
        g_::sprout::Genome g; check(g_::sprout::read(k.genes,g),k.name); const auto t=green::judge(w,w.places[std::size_t(k.place)],g); const auto& P=t.plan; lines+=std::to_string(k.place)+" "+std::to_string(k.green)+" 0.5 "+k.genes+";";
        const shoot::Body body(t,shoot::Tint{},7); const auto m=body.model(256,2); const auto bytes=flora::file(m); std::printf("%s: %.2f m by the reckoning, drawn %.2f, %.2f wide;",k.name,t.tall,m.variants[0].height,m.variants[0].crown*2);
        check(m.variants.size()==2 && bytes==flora::file(shoot::Body(t,shoot::Tint{},7).model(256,2)),"the same plant twice");
        for (const auto& v:m.variants) { check(v.height>.8*t.tall && v.height<1.3*t.tall,"as high as it was reckoned, parts of it",v.height/t.tall); for (int l=0;l<flora::kLevels;++l) { const auto n=(v.level[l].rind.index.size()+v.level[l].leaf.index.size())/3; std::printf(" %d",int(n)); check(n>0 && int(n)<=flora::kMost[l]*11/10,"triangles of a level within what the forest bears",double(n)); } }
        const auto [high,wide]=body.extent(); check(std::fabs(high-m.variants[0].height)<.25*std::max(high,m.variants[0].height)+.02,"its height without a mesh",high/m.variants[0].height); (void)wide;
        // The wood of a stem alone: what is drawn holds as much as Verdure weighs, its hollow with it.
        if (P.forks==1 && P.stem.length>5) { const double R=t.foot*.5, want=g_::creature::kPi*R*R*P.stem.length*.65, is=inside(m.variants[0].level[0].rind); std::printf(", wood %.4f m3 of %.4f",is,want); check(is>.7*want && is<1.6*want,"wood of the stem, parts of it",is/want); }
        // Its leaves have the size they live by, near and far. Those that hide one another in a picture are lost to it.
        { double want=0; if (body.F>1) want=.78*body.all(body.F-1)*body.ends().length*body.ends().wide; else for (const auto& b:P.bough) if (shoot::webbed(b)) want+=.78*b.many*b.length*b.wide;
          const auto large=body.model(1024,3); for (int l=0;l<flora::kLevels && want>0;++l) { double is=0, all=want; for (int k=0;k+1<body.F;++k) if (const auto& a=P.axis[std::size_t(k)];shoot::webbed(a)) all+=.78*body.all(k)*a.length*a.wide; for (const auto& v:large.variants) is+=green_(v.level[l].leaf,large.leaves.colour)/3; std::printf("%s %.3g",l ? "" : want>0 ? ", leaves" : "",is); check(is>.2*all && is<1.3*all,"m2 of leaves, parts of what was reckoned",is/all); } std::printf(" m2 of %.3g",want); }
        std::puts("");
    }
    // Into the numbers of a planet and out again: its own kinds stand in place of the herbarium, trees first, for the worker and the page alike.
    const std::string plain=R"({"name":"Nona","seed":"41","make":{"env":[1000,101325,210,15,1000,500,710,990,420,0,235,24,1000,17]},"plants":{"generated":true,"canopy":{"heightM":24,"crownM":9,"habit":"branched","leaf":"broad","leafColor":[0.03,0.08,0.02]}}})";
    std::string with=plain; with.insert(with.find("\"generated\""),"\"sown\":\""+lines+"\","); const Json j(with), none(plain); check(sown(none).empty() && !herbs(none).empty(),"without them the herbarium"); const auto own=sown(j); const auto as=herbs(j); check(own.size()==std::size(kinds) && as.size()==own.size(),"every line is a kind",double(own.size()));
    Wood a=Wood::of(24,9,"branched","broad"), b=a; settle(a,j,"nona~1"); settle(b,j,"nona~1"); check(a.own && a.kinds.size()==own.size() && a.kinds[0].storey==0,"a wood of them, trees first"); for (std::size_t i=0;i<a.kinds.size();++i) { check(a.kinds[i].share==b.kinds[i].share && a.kinds[i].metres==b.kinds[i].metres && a.kinds[i].share>0,"the same wood twice",double(i)); if (i) check(a.kinds[i].storey>=a.kinds[i-1].storey,"storey after storey",double(i)); }
    check(a.leaf[1]>a.leaf[0] && a.leaf[1]>a.leaf[2],"green under our star",a.leaf[1]); const auto body=genesis::world::grown(own[0].model(128,2)); check(body && body->size(0)>1000 && body->side(1)==128,"a body for the scene");
    // Chosen in stretches, as a worker does it: how long they are changes nothing. Its name follows the numbers.
    const auto count=[&](int n) { Sowing s(none,3000); while (!s.step(n)) {} return sowing(s.life); }; const auto once=count(3000); check(!once.empty() && once==count(170),"short stretches or a long one"); std::string other=plain; other.replace(other.find("[1000,"),6,"[1010,"); std::string named=plain; named.replace(named.find("Nona"),4,"Nana");
    check(!Sowing::name(none).empty() && Sowing::name(none)==Sowing::name(Json(named)) && Sowing::name(none)!=Sowing::name(Json(other)),"kept under the numbers it comes from"); std::string bare=plain; bare.replace(bare.find("true"),4,"false"); check(Sowing::name(Json(bare)).empty(),"no name where nothing of its own grows");
    if (!bad) std::puts("plant_sown: ok"); return bad!=0;
}
