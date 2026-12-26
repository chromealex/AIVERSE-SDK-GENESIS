// The ground of a planet from the files genesis_globe wrote, unpacked by the page, and of a small body from its mesh.
#include "Basin.h"
#include "Blades.h"
#include "Canyons.h"
#include "Drifts.h"
#include "Glacier.h"
#include "Icefall.h"
#include "Graded.h"
#include "EarthPatches.h"
#include "Ground.h"
#include "Heat.h"
#include "Herbs.h"
#include "Json.h"
#include "Marsh.h"
#include "Melt.h"
#include "Moonlet.h"
#include "Plumes.h"
#include "Razors.h"
#include "Rock.h"
#include "Scars.h"
#include "Seabed.h"
#include "Shoals.h"
#include "Sinkhole.h"
#include "Sites.h"
#include "Vale.h"
#include "Verdure.h"
#include "Vistas.h"
#include "Volcanoes.h"
#include <algorithm>
#include <charconv>
#include <string>

namespace genesis::planet {
namespace {
std::vector<std::uint8_t> three(Picture& p) {
    if (!p.rgb.empty()) return p.rgb.size()==std::size_t(p.width)*std::size_t(p.height)*3 ? std::move(p.rgb) : std::vector<std::uint8_t>();
    std::vector<std::uint8_t> o;
    if (!p.rgba) return o;
    const auto n=std::size_t(p.width)*std::size_t(p.height);
    o.resize(n*3);
    for (std::size_t i=0;i<n;++i) for (std::size_t c=0;c<3;++c) o[i*3+c]=p.rgba[i*4+c];
    return o;
}
/// The crusts of the icy moons and of Pluto. Large lines are measured, the rest is a judgement from spectra and heat:
///   Europa      ridges and chaos stained by salts that the electrons of Jupiter turned brown; frost sintered, no dust to speak of
///   Enceladus   snow of its own plumes over everything, blocks as large as houses on it, clear ice only where it broke
///   Ganymede    half old dark ground, half bright; frost has parted from the dust in patches
///   Callisto    a dark mantle of dust, bright frost left on what stands above it
///   Triton      nitrogen ice, annealed until one sees into it, eaten into bowls, pink from methane
///   Pluto       nitrogen and methane going to vapour: pits with sharp rims, brown tholins between them
/// Others: as old as their craters say.
CrustKind crustOf(std::string_view name, double craters) {
    CrustKind c; const double t=std::clamp((.55-craters)/.30,0.0,1.0), fresh=t*t*(3-2*t);
    c.ridges=c.chaos=fresh; c.salt=0;
    if (name=="Europa") c={1,1,.7,.85,.16,.03,0,1,1,{.76,.56,.43},{.73,.67,.62}};
    else if (name=="Enceladus") c={.8,.35,.95,.45,.07,0,0,.9,.5,{.80,.93,1.02},{.8,.8,.8},.55};
    else if (name=="Ganymede") c={.12,0,.5,.8,.10,.48,0,.7,0,{1,1,1},{.50,.45,.39},.3,1};
    else if (name=="Callisto") c={0,0,.55,1,.05,.90,.25,.7,0,{1,1,1},{.42,.37,.32},0,0,1};
    else if (name=="Triton") c={.4,.3,.25,.45,.42,.06,.75,.45,.6,{1.02,.90,.85},{.50,.42,.38}};
    else if (name=="Pluto") c={.1,0,.35,.6,.26,.30,1,.65,.4,{.94,.80,.69},{.66,.54,.45}};
    return c;
}
/// A sea frozen for good: clean ice, blue where it is clear and where slabs broke apart, open cracks beside the ridges.
constexpr CrustKind frozenSea{1,.8,.6,.7,.34,.30,0,.3,1,{.10,.30,.52},{.42,.60,.78},.5,0,0,2.2};
/// A planet nobody has seen gets places of its own (Vistas.h).
/// Where people have a camp, life spreads from it (Verdure.h).
std::unique_ptr<Surface> composed(std::unique_ptr<Ground> g, const Json& of) {
    const Ground& own=*g; std::unique_ptr<Surface> land=std::move(g); if (Melt::suits(own.planet())) land=std::make_unique<Melt>(std::move(land),own.planet(),LevelRock{of.number("camp.lat"),of.number("camp.lon"),of.number("camp.yard")});
    if (Vistas::suits(own.planet())) land=std::make_unique<Vistas>(std::move(land),own);
    if (Canyons::suits(own.planet())) land=std::make_unique<Canyons>(std::move(land),own);
    if (of.has("basin.3")) land=std::make_unique<Basin>(std::move(land),own,of.number("basin.0"),of.number("basin.1"),of.number("basin.2"),std::uint32_t(of.number("basin.3")));
    if (of.has("sites.lat")) land=Sites::over(std::move(land),of.number("sites.lat"),of.number("sites.lon"));
    return of.has("camp.lat") && !of.has("camp.yard") ? Verdure::over(std::move(land),of.number("camp.lat"),of.number("camp.lon"),own.planet().rainMm) : std::move(land);
}
} // namespace

std::unique_ptr<Surface> open(Maps m) {
    const Json g(m.globe);
    if (!m.relief || m.width<8 || m.height*2!=m.width || !g.has("radiusKm")) return nullptr;
    Look l;
    l.radiusM=g.number("radiusKm")*1000; l.gravityG=g.number("gravityG",1); l.rainMm=g.number("rainMm");
    l.pressurePa=g.number("pressurePa"); l.coldC=g.number("warmC.0"); l.hotC=g.number("warmC.1");
    if (g.has("make.env.13") && g.word("name")!="Earth") { double e[Bands::kNumbers]; for (int i=0;i<Bands::kNumbers;++i) e[i]=g.number("make.env."+std::to_string(i)); l.bands=Bands::of(e); }
    l.craterShare=g.number("craters",1); l.sandSea=g.number("sandSea",0);
    l.heat=innerHeat(l.gravityG,l.radiusM,g.number("make.ageGyr",4.57),g.yes("locked") ? g.number("dayHours") : 0,g.number("make.env.13")/1000);
    if (g.has("heatMw")) l.heat=g.number("heatMw");
    const auto seed=g.word("seed");
    std::from_chars(seed.data(),seed.data()+seed.size(),l.seed); l.vistas=g.word("vistas"); l.meltSea=g.number("meltSea",2);
    const auto keep=[&](const std::string& at) { if (!g.has(at+".place.3")) return false; const auto n=[&](const char* k) { return g.number(at+".place."+k); }; l.kept.push_back({std::string(g.word(at+".kind")),n("0"),n("1"),n("2"),std::uint32_t(n("3"))}); return true; };
    keep("camp"); for (int i=0;i<16 && keep("kept."+std::to_string(i));++i) {}
    l.sea=g.has("sea") && g.word("sea")!="none" && g.number("shares.ocean")>0;
    l.starK=g.number("star.temperatureK",5772); if (g.word("relief")!="measured") l.starRad=g.number("star.radiusRad");
    l.flows=g.word("ground.kind")=="lava"; l.shell=g.yes("shell"); l.cratered=g.yes("cratered") && !l.shell; l.locked=g.yes("locked"); l.overcast=g.yes("overcast"); l.icy=g.word("ground.kind")=="ice" || g.word("name")=="Callisto"; l.crust=l.shell ? frozenSea : crustOf(g.word("name"),l.cratered ? l.craterShare : 0); l.earth=g.word("name")=="Earth";
    l.measuredRelief=g.word("relief")=="measured"; l.measuredColor=g.word("color")=="measured";
    l.soil=g.color("ground.soil",l.soil); l.rock=g.color("ground.rock",l.rock); l.sand=g.color("ground.sand",l.sand);
    if (l.shell) { l.soil=l.sand={.55,.59,.63}; l.rock={.24,.36,.48}; }      // old snow on it, and bare blue sea ice where the wind took the snow: wide patches from orbit
    l.canopy=g.has("plants.canopy.habit") && !waits(g); l.herbs=l.canopy || g.has("plants.ground.habit"); l.mat=g.word("plants.ground.habit")=="mat"; l.ferns=g.number("plants.ground.agoMa",0)>30;
    if (l.canopy) { l.crownM=g.number("plants.canopy.crownM",8); l.leaf=g.color("plants.canopy.leafColor",{});
        const auto stem=g.word("plants.canopy.stem"), flora=g.word("plants.canopy.flora");
        l.wood=Wood::of(g.number("plants.canopy.heightM",20),l.crownM,g.word("plants.canopy.habit"),g.word("plants.canopy.leaf"),l.earth,g.number("plants.canopy.agoMa",0),{l.gravityG,g.number("surfaceC",15),l.rainMm,l.pressurePa,stem,flora}); l.wood.glade=g.number("glade",0);
        if (flourishes(g)) { settle(l.wood,g,{}); if (l.wood.own && !beneath(g)) l.leaf={l.wood.leaf[0],l.wood.leaf[1],l.wood.leaf[2]}; } }
    l.herb=g.color("plants.ground.leafColor",l.leaf);
    Fields f;
    f.width=m.width;
    f.packed=Fields::heights({m.relief,std::size_t(m.width)*std::size_t(m.height)*2},m.width);
    f.life=three(m.life); f.ground=three(m.ground);
    // The packing of the pictures puts blue, which means ice, along coasts. No ice outlives a warm month above 13 C.
    if (f.life.size()==f.ground.size()) for (std::size_t i=0;i<f.life.size();i+=3) {
        const double warm=l.coldC+(l.hotC-l.coldC)*f.ground[i+1]/255.0, t=std::clamp((warm-8)/5,0.0,1.0);
        f.life[i+2]=std::uint8_t(std::max(f.life[i+2]-8,0)*(255/247.0)*(1-t*t*(3-2*t)));
    }
    const bool titan=g.word("climate")=="titan";
    if (m.color.height*2==m.color.width && !m.color.tones.tone.empty()) {
        f.seenWidth=m.color.width; const auto& k=m.color.tones;
        if (titan) { f.seen.reserve(k.tone.size()*3); for (int y=0;y<k.height;++y) for (int x=0;x<k.width;++x) { const Vec c=k.at(x,y); for (double v:{c.x,c.y,c.z}) f.seen.push_back(std::uint8_t(v+.5)); } }      // worked over below
        else f.tones=std::move(m.color.tones);
    } else if (m.color.height*2==m.color.width) { f.seen=three(m.color); f.seenWidth=m.color.width; }
    // Titan: the dark plains near the equator are seas of organic sand (Lorenz et al. 2006, Cassini radar), and what lies on paler ground is known
    // from one place, Huygens' (Tomasko et al. 2005): cobbles of water ice, rounded, up to 15 cm across, on finer dark matter.
    if (titan) {
        l.cobbles=.075;
        const int w=f.width/2, k=w>0 ? f.seenWidth/w : 0;
        if (k>0 && f.ground.size()==std::size_t(w)*std::size_t(w/2)*3) for (int y=0;y<w/2;++y) for (int x=0;x<w;++x) {
            double sum=0;
            for (int b=0;b<k;++b) for (int a=0;a<k;++a) { const auto* c=&f.seen[(std::size_t(y*k+b)*std::size_t(f.seenWidth)+std::size_t(x*k+a))*3]; sum+=c[0]*.3+c[1]*.59+c[2]*.11; }
            const double dark=std::clamp((78-sum/(k*k))/34,0.,1.), near=std::clamp((36-std::fabs(90-(y+.5)*360/w))/8,0.,1.);
            f.ground[(std::size_t(y)*std::size_t(w)+std::size_t(x))*3]=std::uint8_t(20+225*dark*dark*(3-2*dark)*near);
        }
        // The mosaic is stretched to show faint marks; the ground itself differs far less.
        for (auto& c : f.seen) c=std::uint8_t(40+c*.62);
    }
    if (!f.whole()) return nullptr;
    if (!l.sea) {
        auto dry=std::make_unique<Ground>(l,std::move(f)); const bool plain=l.icy || dry->slabby();
        auto land=Vented::over(composed(std::move(dry),g),g.word("name"));
        if (const double apart=g.number("blades.0"); apart>0) land=std::make_unique<Blades>(std::move(land),apart,g.number("blades.1",apart*.24),std::uint32_t(l.seed%100003));
        if (g.has("icefall.3")) land=std::make_unique<Icefall>(std::move(land),g.number("icefall.0"),g.number("icefall.1"),g.number("icefall.2"),g.number("icefall.3"),std::uint32_t(l.seed%100003));
        if (g.yes("glacier")) return std::make_unique<Glacier>(std::move(land),std::uint32_t(l.seed%100003));
        if (const double tall=g.number("razors.tallM"); tall>0) {
            auto own=std::make_unique<Razors>(std::move(land),tall,std::uint32_t(l.seed%100003)); if (g.has("razors.lat")) own->level(direction(g.number("razors.lat"),g.number("razors.lon")),g.number("razors.flatM",200),g.number("razors.wideM",300));
            return own;
        }
        if (plain) return land;
        return std::make_unique<Drifts>(std::move(land),l.pressurePa>100);
    }
    if (const double knee=g.number("shallowM"); knee>0) return std::make_unique<Shoals>(std::make_unique<Ground>(l,std::move(f)),knee,g.number("deepM"),std::array<double,3>{l.sand.r,l.sand.g,l.sand.b});
    Seabed::Model s;
    s.seed=std::uint32_t(std::uint64_t(double(l.seed))%100003); s.coldC=l.coldC; s.hotC=l.hotC; s.rock={l.rock.r,l.rock.g,l.rock.b}; s.width=f.width/2;
    if (l.earth) s.reefY=.5;
    for (std::size_t i=0;i<f.life.size();i+=3) { s.warmth.push_back(f.ground[i+1]); s.ice.push_back(f.life[i+2]); }
    auto first=std::make_unique<Ground>(l,std::move(f)); const Ground& own_=*first; std::unique_ptr<Surface> ground=composed(std::move(first),g); if (g.has("vale.0")) ground=Vale::over(std::move(ground),g.number("vale.0"),g.number("vale.1"));
    std::vector<Vec> spared; for (const char* at:{"camp","sites","vale"}) { const std::string k(at); if (g.has(k+".lat")) spared.push_back(direction(g.number(k+".lat"),g.number(k+".lon"))); else if (g.has(k+".0")) spared.push_back(direction(g.number(k+".0"),g.number(k+".1"))); }
    if (!l.earth) ground=Marsh::over(std::move(ground),own_,std::move(spared));
    else ground=std::make_unique<Patches>(std::make_unique<Graded>(Marsh::over(std::make_unique<Scars>(std::move(ground)),own_,std::move(spared))),earthPatches());
    // Flooded halls and forests of weed among the places of an own planet: what one swims to stands in the bed, whoever comes and however.
    std::vector<Seabed::Still> holes;
    if (!l.earth) for (int i=0;i<32 && g.has("grottos."+std::to_string(i)+".lat");++i) {
        const auto at="grottos."+std::to_string(i)+"."; const bool hall=g.word(at+"kind")=="deep"; if (!hall && g.word(at+"kind")!="kelp") continue; const double lat=g.number(at+"lat"), lon=g.number(at+"lon");
        const auto seed_=std::uint32_t(g.number(at+"seed",1)); const Surface* was=ground.get();
        if (!hall) { ground=WeedBank::over(std::move(ground),lat,lon,seed_); holes.push_back({direction(lat,lon),WeedBank::kFlat,WeedBank::kFlat*2,WeedBank::dress(lat,lon,ground->radius(),seed_)}); continue; }
        ground=Sinkhole::over(std::move(ground),lat,lon,seed_); if (ground.get()!=was) holes.push_back({direction(lat,lon),Sinkhole::kFlat,Sinkhole::kFlat*2,Sinkhole::dress(lat,lon,ground->radius(),seed_)});
    }
    const auto own=l.earth ? std::vector<Volcano>() : Volcanoes::imagine(*ground,s.seed,90);
    const bool earth=l.earth;
    auto bed=std::make_unique<Seabed>(std::make_unique<Volcanoes>(std::move(ground),earth ? std::span<const Volcano>(kEarthVolcanoes) : own),std::move(s));
    if (earth) bed->stills({{BlueHolePatch().at(),125,BlueHolePatch::kRadius}}); else if (!holes.empty()) bed->stills(std::move(holes));
    return bed;
}

std::unique_ptr<Surface> openRock(Shape m) {
    const Json g(m.body);
    const double km=g.number("facts.radiusKm");
    if (!(km>0)) return nullptr;
    RockLook l;
    l.radiusM=km*1000;
    l.craters=g.number("view.craters",.8); l.grit=g.number("view.grit",.5); l.start=g.number("view.start",.06); l.spots=g.number("view.spots",.10);
    const auto id=g.word("id");
    l.seed=std::uint32_t(id.size()*131+(id.empty() ? 0u : unsigned(static_cast<unsigned char>(id[0]))));
    const Color c=g.color("view.color",{l.color[0],l.color[1],l.color[2]});
    l.color[0]=c.r; l.color[1]=c.g; l.color[2]=c.b;
    RockSkin skin;
    if (m.color.tones.whole()) skin={m.color.width,m.color.height,{},std::move(m.color.tones)};
    else if ((m.color.rgba || !m.color.rgb.empty()) && m.color.width>1 && m.color.height>1) skin={m.color.width,m.color.height,three(m.color)};
    std::span<const std::uint8_t> mesh(m.mesh,m.size);
    std::vector<std::uint8_t> made;
    if (!m.mesh) {      // nobody has measured its shape: Moonlet.h
        if (!g.has("view.axes.2")) return nullptr;
        MoonletLook q;
        for (int k=0;k<3;++k) q.axes[k]=g.number("view.axes."+std::to_string(k),1);
        q.smooth=g.number("view.smooth"); q.lobe=g.number("view.lobe"); q.craters=l.craters; q.seed=2166136261u;
        for (const char c:id) q.seed=(q.seed^std::uint8_t(c))*16777619u;
        l.seed=q.seed%100003;
        made=Moonlet(q).shape(); mesh=made;
    }
    auto rock=std::make_unique<Rock>(l,mesh,std::move(skin));
    if (!rock->whole()) return nullptr;
    return rock;
}
} // namespace genesis::planet
