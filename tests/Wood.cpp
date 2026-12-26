// The planting rules of examples/planet/Wood.h: no rows, the same trees from every tile.
#include "../examples/planet/Seabed.h"
#include "../examples/planet/Volcanoes.h"
#include "../examples/planet/Wood.h"
#include <cstdio>
#include <limits>

using namespace genesis::planet;
static int bad=0;
static void check(bool ok, const char* what, double value=0) { if (!ok) { std::printf("FAIL %s (%g)\n",what,value); ++bad; } }

struct Ball : Surface {
    std::uint8_t trees=255; Wood own;
    const Wood* wood() const override { return &own; }
    Climate climate(Vec) const override { return {7,.5}; }
    double radius() const override { return 6.371e6; }
    double height(Vec d, double) const override { return 40*std::sin(d.x*9000)*std::cos(d.z*7000); }
    double sea() const override { return -std::numeric_limits<double>::infinity(); }
    void fill(const Tile& t, int n, double* h, Cover* c) const override {
        for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) { *h++=height(t.at(double(i)/n,double(j)/n),1); if (c) { *c={}; c->trees=trees; ++c; } }
    }
};

int main() {
    Ball ball; Wood wood; wood.crownM=14; wood.kinds={{.model="oak"},{.model="spruce",.share=.2},{.model="shrub",.share=.14,.bush=true}};
    const int level=woodLevel(ball.radius(),wood);
    const Tile big{4,level-2,(1<<(level-2))/2+7,(1<<(level-2))/3};
    const Grove far=plant(ball,big,wood,false);
    std::vector<Vec> all; std::size_t grown=0, half=0; double kinds[3]{};
    for (int k=0;k<16;++k) {
        const Grove g=plant(ball,{4,level,big.x*4+k%4,big.y*4+k/4},wood,true);
        for (const Tree& t:g.trees) {
            check(t.a<t.keep,"a tree stands only where its number is below the density");
            if (t.age<0) continue;
            ++grown; half+=woodStays(t.a); ++kinds[kindOf(t)]; all.push_back(g.middle+Vec{t.x,t.y,t.z});
        }
    }
    const double side=big.side(ball.radius()), hoped=side*side/(wood.crownM*wood.crownM*.96);
    check(std::fabs(double(grown)/hoped-1.02)<.15,"trees to a hectare",double(grown)/hoped);
    check(half==far.trees.size(),"far tiles hold the same trees as near ones",double(half)-double(far.trees.size()));
    double off=0; int lost=0;
    for (const Tree& t:far.trees) {
        const Vec p=far.middle+Vec{t.x,t.y,t.z}; double best=1e9;
        for (const Vec& q:all) best=std::min(best,length(p*(1/length(p))-q*(1/length(q)))*ball.radius());
        off=std::max(off,best); lost+=best>.05;
    }
    check(lost==0,"a far tree stands on the place of the near one, metres off",off);
    check(kinds[1]>.05*double(grown) && kinds[2]>.05*double(grown),"three kinds grow");

    // Rows would show as a peak in the spectrum of the places at the waves of the lattice.
    const Tile middle{4,level-2,big.x,big.y}; const double cells=std::round(ball.radius()*kPi/2/(wood.crownM*.98));
    for (int kx=0;kx<=2;++kx) for (int ky=-2;ky<=2;++ky) if (kx || ky) {
        double c=0, s=0;
        for (const Vec& p:all) { double a, b; faceOf(p,a,b); const double f=2*kPi*cells/2*(kx*(a+1)+ky*(b+1)); c+=std::cos(f); s+=std::sin(f); }
        const double peak=std::hypot(c,s)/double(all.size());               // 1: a planted row, 1/sqrt(n): chance
        check(peak<.05,"no rows: a wave of the lattice in the places",peak);
    }
    // Stands: farther tiles, a card for a piece of the wood. Their feet are on the ground and their fall is its slope.
    for (const int above:{kStandNear,kStandFar}) {
        const int l=level-above; check(standLevel(l,level),"a level of stands"); const Tile wide{4,l,(1<<l)/2+3,(1<<l)/3}; Ball hills; hills.own=wood;
        const Grove g=stands(hills,wide,wood,level); const double gap=wood.crownM*kStandGap*(above==kStandFar ? 2 : 1), want=std::pow(wide.side(ball.radius())/gap,2); double off=0, tilt=0; std::size_t n=0;
        for (const Tree& t:g.trees) {
            const Vec p=g.middle+Vec{t.x,t.y,t.z}, up=normalize(p), x=flat(up), z=cross(up,x); const double R=hills.radius(), step=60;
            off=std::max(off,std::fabs(length(p)-R-hills.height(up,1)));
            const auto slope=[&](Vec a) { return (hills.height(normalize(up*R+a*step),1)-hills.height(normalize(up*R-a*step),1))/(2*step); };
            const double fx=(std::fmod(t.age,4096.f)/4095-.5)*3, fz=(std::floor(t.age/4096)/4095-.5)*3; tilt=std::max(tilt,std::hypot(fx-slope(x),fz-slope(z))); n+=t.kind>=0 && t.kind<2 && t.keep>.9;
        }
        check(double(g.trees.size())>want*.7 && double(g.trees.size())<want*1.4,"a stand to every piece of the wood",double(g.trees.size())/want);
        check(off<.5,"a stand has its foot on the ground, metres off",off); check(tilt<.02,"a stand knows the slope under it",tilt); check(n==g.trees.size(),"a stand is of grown kinds",double(n));
    }
    check(coniferCoast(direction(47,-122))>=0 && coniferCoast(direction(47,-122))<.05 && coniferCoast(direction(47,2))<0,"conifers hold the Pacific side of North America only");
    double nearest=1e9;
    for (std::size_t i=0;i<all.size();++i) for (std::size_t j=0;j<i;++j) nearest=std::min(nearest,length(all[i]-all[j]));
    check(nearest>.15*wood.crownM,"two trunks keep apart",nearest);
    const Wood earth=Wood::of(24,15,"branched","broad",true);
    const auto most=[&](Climate c) { const WoodKind* o=nullptr; double top=0; for (const auto& k:earth.kinds) if (const double s=earth.share(k,c);s>top) { top=s; o=&k; } return o ? o->model : std::string_view("none"); };
    check(most({3,.8})=="spruce" && most({15,.8})=="oak" && most({-5,.1})=="shrub","the Earth's trees follow the climate");
    for (const auto& k:earth.kinds) if (k.model=="oak" || k.model=="pine" || k.model=="spruce" || k.model=="birch") check(earth.share(k,{25.9,.19})<.01,"no tree of a temperate wood in the savanna of Amboseli",earth.share(k,{25.9,.19}));
    {   // other worlds: a wood of their own, told by weight, warmth, rain and air; the Earth keeps its trees
        const auto main=[](double high, const char* habit, const char* leaf, Realm r) { const Wood w=Wood::of(high,high*.36,habit,leaf,false,0,r); return w.kinds.empty() ? std::string("none") : std::string(w.kinds[0].model); };
        const std::string jungle=main(30,"branched","broad",{1.1,27,2600,180000}), thin=main(30,"branched","broad",{.9,26,2600,101325}), light=main(60,"branched","broad",{.55,14,1300,90000}), heavy=main(6,"columnar","none",{1.9,12,700,150000,"succulent"}),
            fronds=main(6,"rosette","frond",{1.9,27,1800,150000}), needles=main(44,"columnar","needle",{.85,14,4000,101325}), named=main(38,"branched","broad",{.8,26,2600,110000,"woody","woven"});
        check(jungle=="terrace" && light=="cloudtree" && heavy=="column" && fronds=="frondtree" && needles=="redwood" && named=="woven","every world has a main tree of its own");
        check(thin!=jungle && thin!="oak","thin wet air does not grow the storeys of a thick one");
        for (const auto& r:{Realm{1.1,30.8,2600,180000},Realm{.9,30.8,2600,101325},Realm{.55,30.8,1300,90000},Realm{.85,30.8,4000,101325}}) for (const char* leaf:{"broad","needle"}) {
            const Wood w=Wood::of(35,12,"branched",leaf,false,0,r); check(w.kinds.size()>=4 && w.kinds.size()<=9,"several storeys, few enough for the pictures",double(w.kinds.size()));
            for (const auto& k:w.kinds) if (k.model=="spruce" || k.model=="birch" || k.model=="pine") check(w.share(k,{30.8,.7})<=0,"no tree of the cold at 30.8 degrees",w.share(k,{30.8,.7}));
        }
        const Wood at=Wood::of(24,15,"branched","broad",true,0,{1,15,900,101325}); for (const auto& k:at.kinds) check(!formed(k.model),"no invented tree on the Earth");
    }
    for (const double tall:{8.,31.}) { const Wood hot=Wood::of(tall,12,"branched","broad"); for (const auto& k:hot.kinds) if (k.model=="birch" || k.model=="spruce") check(hot.share(k,{30.8,.6})<.001 && hot.share(k,{8,.6})>.05,"birch and spruce keep to the cool places of another world",hot.share(k,{30.8,.6})); }
    {   // the bed of the sea and its volcanoes lie over the land; the trees must come through them
        auto land=std::make_unique<Ball>(); land->own=wood; const Seabed bed(std::make_unique<Volcanoes>(std::move(land),std::span<const Volcano>{}),Seabed::Model{});
        std::vector<std::uint8_t> out; growWood(bed,middle,out);
        check(out.size()>sizeof(double)*3+sizeof(Tree)*50 && bed.climate({0,1,0}).warmC==7,"trees grow on a ground that lies over another",double(out.size()));
    }
    {   // a shore: near and far, no tree in the sea nor in a lake over its level
        struct Coast final : Ball { double level=0; double sea() const override { return 0; } double water(Vec, double) const override { return level; } };
        Coast coast; coast.trees=255; coast.own=wood;
        for (const double level:{0.,15.}) for (const bool close:{true,false}) {
            coast.level=level; const Grove g=plant(coast,middle,wood,close); double low=1e9;
            for (const Tree& t:g.trees) low=std::min(low,length(g.middle+Vec{t.x,t.y,t.z})-coast.radius());
            check(g.trees.size()>50 && low>level+kAshore-.01,"a tree stands in the water",low-level);
        }
    }
    {   // open land of an invented world (Wood::scrub): never a wood and never bare, near and far; nothing on ice, on melt or on a cliff
        struct Plain final : Ball { Cover all{}; void fill(const Tile& t, int n, double* h, Cover* c) const override { Ball::fill(t,n,h,nullptr); if (c) std::fill(c,c+(n+3)*(n+3),all); } };
        Plain plain; Wood open=wood; open.scrub=.9; plain.own=open; std::size_t full=0; for (const Tree& t:plant(ball,middle,wood,true).trees) full+=t.age>=0;
        const Tile wide{4,level-kStandFar,(1<<(level-kStandFar))/2+3,(1<<(level-kStandFar))/3}; const double forest=double(stands(ball,wide,wood,level).trees.size());
        const auto count=[&](Cover c, const Wood& w, bool close, bool low=true) { plain.all=c; double n=0; for (const Tree& t:plant(plain,middle,w,close).trees) n+=low || t.age>=0; return n/double(full); };
        Cover soil{}, grass{}, ice{}, lava{}; soil.soil=grass.grass=ice.ice=255; lava.soil=lava.lava=255;
        for (const Cover& c:{soil,grass}) {
            const double trees=count(c,open,true,false), low=count(c,open,true)-trees; check(trees>.01 && trees<.2,"lone trees on open land, not a wood",trees); check(low>.3,"low plants on open land",low);
            plain.all=c; const double groups=double(stands(plain,wide,open,level).trees.size())/forest; check(groups>.02 && groups<.6,"groups of trees on the open land of the distance",groups);
            check(count(c,wood,true)==0,"no plants on open land without scrub");
        }
        // A wood too thin for a stand to every piece (a savanna) goes on in the distance as well, about as thick as near by; and where nothing stands any more the ground is told of lone trees.
        for (const int density:{10,25}) { Cover thin=soil; thin.trees=std::uint8_t(density); plain.all=thin; const double near=double(plant(plain,middle,wood,true).trees.size())/double(full), groups=double(stands(plain,wide,wood,level).trees.size())/forest*kSparseStand; check(near>0 && groups/(near*.4)>.4 && groups/(near*.4)<2.5,"a thin wood is as thin in the distance",groups/near); }
        { const std::vector<double> land(19*19,0.); const auto on=[&](const Cover& c, const Wood& w) { return loneTrees(w,{4,level,middle.x*4,middle.y*4},ball.radius(),16,land,std::vector<Cover>(19*19,c)); };
          double told=0; for (const auto v:on(soil,open)) told=std::max(told,double(v)); check(told>2 && told<=std::ceil(255*kLone),"the ground knows of lone trees",told); check(on(soil,wood).empty(),"a wood without scrub has no lone trees"); for (const auto v:on(ice,open)) check(v==0,"no lone trees on ice",v); }
        check(count(ice,open,true)==0,"nothing grows on ice"); check(count(lava,open,true)==0,"nothing grows on melt");
        const std::vector<double> flat(19*19,0.); std::vector<double> steep(19*19); const Tile at{4,level,middle.x*4,middle.y*4}; const double step=at.side(ball.radius())/16; for (std::size_t i=0;i<steep.size();++i) steep[i]=double(i%19)*step*2; const std::vector<Cover> earth(19*19,soil);
        double cliff=0, level0=0; for (const double v:sparse(open,at,ball.radius(),16,steep,earth)) cliff=std::max(cliff,v); for (const double v:sparse(open,at,ball.radius(),16,flat,earth)) level0=std::max(level0,v);
        check(cliff==0 && level0>.1,"nothing on a cliff of sixty degrees",cliff);
    }
    ball.trees=0; check(plant(ball,middle,wood,true).trees.empty(),"no trees where the density is nought");

    std::printf("%zu trees, %.2f of the hoped, nearest %.1f m\n",all.size(),double(grown)/hoped,nearest);
    return bad ? 1 : 0;
}
