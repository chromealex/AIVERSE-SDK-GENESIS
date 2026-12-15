#pragma once
// GENESIS symbiosis: who lives on, in and with whom in every biome.
//
// Three kinds of ties between the species of a biome (Biome.h), each from the
// planet's own numbers and the biome's climate, plants and animals:
//
//   pollination  every plant layer is pollinated by wind, by animals or by
//                itself. Wind wins where the air carries pollen far (wind
//                speed and air density against gravity, which settles the
//                grains), in open stands and with needles and grass blades;
//                animals win where pollinators are many and about for long:
//                crawlers that fly (insects), flyers in a year-round bloom
//                (nectar birds). Flowers contrast with the leaves for the
//                pollinator's eye; they open in the growing months when the
//                pollinators fly. The share of the biome's production that
//                needs animal pollinators is what a game loses if they go.
//   mutualisms   roots and fungi (more where the soil is poor in nitrogen,
//                ectomycorrhiza under needle trees), root nodules that fix
//                nitrogen (warm, poor soils), gut fermenters of grazers and
//                wood-eating crawlers, algae inside reef builders (with the
//                bleaching temperature and the carbonate that the planet's
//                CO2 leaves them), cleaners of reef swimmers, birds that pick
//                the ticks off grazers, lichens on cold and dry ground, and
//                crawlers that guard their plants in warm forests.
//   parasites    on every animal niche: ectoparasites (more in fur and
//                feathers, fewer on shells), gut worms (passed up the food
//                chain to hunters), blood parasites carried by flying crawlers
//                (only where the warm, wet months let the vector breed and
//                the parasite develop), and parasitoids of crawlers. Spread
//                rises with warmth (development doubles every 10 C), contact
//                (host density), and humidity; hosts that migrate escape part
//                of it. Each parasite costs its host energy, which thins the
//                host's density: the game hook for disease.
//
// Integer arithmetic only: the same reply in both numeric modes.
#include "Biome.h"
#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace aiverse::genesis::symbiosis {
using I=std::int64_t;
using bodyplan::Niche;
using plantplan::Layer;

struct Pollination {
    Layer layer=Layer::canopy;
    bool viable=false;
    I windPermille=0, animalPermille=0, selfPermille=0, waterPermille=0;
    I byFlyerPermille=0;            // share of the animal pollination done by flyers (the rest: crawlers)
    std::array<I,3> flowerColor{};  // linear RGB, thousandths
    I flowerMm=0;
    int bloomFrom=0, bloomMonths=0;  // first month (0 = northern spring) and length
};

struct Mutualism {
    const char* kind="";
    std::string a, b;               // partners: food web nodes or a named microbe/fungus
    I strengthPermille=0;           // how much the partners depend on it
    const char* why="";
    I bleachTenthsC=0;              // photosymbiosis: water temperature that breaks it
    I calcificationPermille=0;      // photosymbiosis: reef growth the carbonate allows (Earth tropics ~1000)
};

struct Parasite {
    Niche host=Niche::grazer;
    const char* kind="ecto";        // ecto, gut, blood, parasitoid
    I prevalencePermille=0;         // hosts carrying it
    I energyCostPermille=0;         // of an infected host's budget
    I densityCostPermille=0;        // host density lost to it
    I sizeUm=0;                     // body length of the parasite
    const char* vector="";          // carrier for blood parasites
};

struct Relations {
    int biome=0;
    std::vector<Pollination> pollination;
    I pollinatorDependencePermille=0;   // of the biome's production that needs animal pollinators
    std::vector<Mutualism> mutualisms;
    std::vector<Parasite> parasites;
    I diseaseDensityCostPermille=0;     // all parasites, all niches, weighted by density share
};

namespace detail {
using biome::months;
inline I clampI(I v,I lo,I hi) { return std::clamp<I>(v,lo,hi); }
inline I divpSafe(I a,I b) { return a*1000/std::max<I>(b,1); }
// Bits of an integer: a cheap log2 for contact rates over many decades of density.
inline I bits(I x) { I b=0; while (x>0) { ++b; x>>=1; } return b; }
inline const biome::Animal& animal(const biome::Biome& b,Niche n) { return b.animals[std::size_t(n)]; }
inline bool present(const biome::Biome& b,Niche n) { return animal(b,n).present; }
// Months warm enough for cold-blooded pollinators and vectors to fly.
inline int monthsAbove(const biome::Biome& b,I milliC) {
    int n=0;
    for (auto t:b.tempMilliC) n+=t>=milliC;
    return n;
}
// Abundance of a niche, permille: refPerKm2 individuals per km2 make 1000.
inline I abundance(const biome::Biome& b,Niche n,I refPerKm2) {
    const auto& a=animal(b,n);
    if (!a.present) return 0;
    return clampI(a.densityMilli/std::max<I>(refPerKm2,1),0,1000);
}
// The longest cyclic run of months that pass the test.
template<class F> std::pair<int,int> run(F ok) {
    int best=0, len=0, all=0;
    for (int m=0;m<months;++m) all+=ok(m);
    if (all==months) return {0,months};
    for (int s=0;s<months;++s) {
        if (!ok(s) || ok((s+months-1)%months)) continue;
        int n=0;
        while (n<months && ok((s+n)%months)) ++n;
        if (n>len) { len=n; best=s; }
    }
    return {best,len};
}
// Development of parasites and vectors: doubles every 10 C, Earth's 15 C is 1000.
inline I warmth(I milliC) { return plantplan::exp2Twelfths(clampI(milliC,-20000,35000)/1000*12/10-18); }
} // namespace detail

// Pollination of every plant layer of a land biome.
inline std::vector<Pollination> pollination(const biome::Atlas& at,const biome::Biome& b) {
    using namespace detail;
    std::vector<Pollination> out;
    const auto env=biome::detail::local(at.planet,b.meanMilliC,b.rainYearMm,b.fluxMean,(b.warmMilliC-b.coldMilliC)/2);
    const auto bf=bodyplan::factors(env);
    const auto pf=plantplan::factors(env);
    // How far wind carries a grain: wind speed times the time it stays aloft
    // (drag of the air against gravity). Earth is 1000.
    const I speed=bodyplan::sqrtP(divpSafe(pf.wind,bf.density));
    const I reach=clampI(speed*std::max<I>(bf.density,1)/std::max<I>(bf.gravity,1),50,4000);
    const auto& crawler=animal(b,Niche::crawler);
    const auto& flyer=animal(b,Niche::flyer);
    const bool insectsFly=crawler.present && crawler.plan.wingPairs>0;
    const int warmMonths=monthsAbove(b,8000);
    // Pollinators: crawlers per m2 (50 is plenty), flyers per km2 (500 is plenty).
    I insects=abundance(b,Niche::crawler,50000000)*warmMonths/months;
    if (!insectsFly) insects=insects*4/10;          // walking pollinators visit few flowers
    const auto bloom=run([&](int m){ return b.growth[std::size_t(m)]>=700; });
    const I birds=flyer.present ? abundance(b,Niche::flyer,500)*std::max(bloom.second-6,0)/6 : 0;
    const I canopy=biome::detail::cover(b.plants,Layer::canopy);
    for (const auto& pl:b.plants) {
        Pollination p;
        p.layer=pl.layer;
        p.viable=pl.viable && pl.coverPermille>0;
        if (!p.viable) { out.push_back(p); continue; }
        if (pl.layer==Layer::aquatic) { p.waterPermille=1000; out.push_back(p); continue; }
        // The plant's own leaning: needles and blades shed pollen to the wind,
        // succulents, traps and broad crowns offer it to animals.
        I lean=150;
        switch (pl.leaf) {
            case plantplan::Leaf::needle: case plantplan::Leaf::scale: lean=900; break;
            case plantplan::Leaf::blade: lean=850; break;
            case plantplan::Leaf::spine: case plantplan::Leaf::fleshy: lean=120; break;
            case plantplan::Leaf::trap: case plantplan::Leaf::pitcher: lean=80; break;
            case plantplan::Leaf::frond: lean=600; break;
            default: lean=pl.layer==Layer::canopy ? 150 : 300; break;
        }
        // Under a closed canopy the wind drops.
        const I shelter=pl.layer==Layer::canopy ? 1000 : 1000-std::min<I>(canopy,1000)*7/10;
        const I wind=lean*reach/1000*shelter/1000;
        const I pollinators=std::min<I>(insects+birds,1000);
        const I animal=(1000-lean)*pollinators/1000;
        const I self=60;
        const I sum=std::max<I>(wind+animal+self,1);
        p.windPermille=wind*1000/sum;
        p.animalPermille=animal*1000/sum;
        p.selfPermille=1000-p.windPermille-p.animalPermille;
        p.byFlyerPermille=pollinators>0 ? birds*1000/std::max<I>(insects+birds,1) : 0;
        // Flowers stand out from the leaves: the complement of the leaf colour,
        // reddened for birds (whose eyes see red best), bright enough to be seen.
        std::array<I,3> c{};
        for (int k=0;k<3;++k) c[std::size_t(k)]=1000-pl.leafColor[std::size_t(k)];
        c[0]=c[0]+(1000-c[0])*p.byFlyerPermille/1000;
        I top=std::max({c[0],c[1],c[2],I(1)});
        for (auto& x:c) x=clampI(x*850/top,20,1000);
        p.flowerColor=c;
        // Flower size follows its visitor: a few body lengths of the crawler, a bill for flyers.
        const I bug=crawler.present ? crawler.plan.lengthMm : 5;
        p.flowerMm=p.animalPermille>p.windPermille ?
            clampI(bug*2+(flyer.present ? flyer.plan.headMm*p.byFlyerPermille/1000 : 0),2,300) :
            clampI(bug/2,1,20);
        // Bloom in the growing months when pollinators fly.
        const auto open=run([&](int m){
            return b.growth[std::size_t(m)]>=700 && (p.animalPermille<300 || b.tempMilliC[std::size_t(m)]>=8000); });
        p.bloomFrom=open.first; p.bloomMonths=open.second;
        out.push_back(p);
    }
    return out;
}

// Parasites of every animal niche present in a biome.
inline std::vector<Parasite> parasites(const biome::Atlas& at,const biome::Biome& b) {
    using namespace detail;
    std::vector<Parasite> out;
    const bool sea=biome::marine(b.kind);
    const I warm=clampI(warmth(b.meanMilliC),60,6000);
    const I wet=sea ? 1200 : clampI(bodyplan::sqrtP(b.rainYearMm*1000/900),300,1500);
    const auto& crawler=animal(b,Niche::crawler);
    const bool vectors=!sea && crawler.present && crawler.plan.wingPairs>0;
    const int vectorMonths=vectors && b.rainYearMm>=400 ? monthsAbove(b,16000) : 0;
    auto migrates=[&](Niche n){
        for (const auto& m:at.migrations) if (m.niche==n && m.from==b.id) return true;
        return false;
    };
    auto saturate=[](I x,I k){ return x*1000/(x+k); };
    for (auto n:bodyplan::niches) {
        const auto& a=animal(b,n);
        if (!a.present) continue;
        const auto& p=a.plan;
        // Contacts: bits of the density per km2 (Earth deer about 6, beetles about 27).
        const I contact=clampI(bits(a.densityMilli/1000+1)*1000/16,100,2000);
        const I escape=migrates(n) ? 700 : 1000;
        const bool endo=p.thermo==bodyplan::Thermo::endotherm;
        const I bodyMm=std::max<I>(p.lengthMm,1);
        auto add=[&](const char* kind,I x,I k,I virulence,I sizeUm,const char* vec){
            Parasite q;
            q.host=n; q.kind=kind; q.vector=vec;
            q.prevalencePermille=saturate(x,k)*escape/1000;
            q.energyCostPermille=virulence;
            q.densityCostPermille=q.prevalencePermille*virulence/1000;
            q.sizeUm=sizeUm;
            if (q.prevalencePermille>=5) out.push_back(q);
        };
        // Ectoparasites hide in fur and feathers.
        I hide=800;
        switch (p.cover) {
            case bodyplan::Cover::fur: hide=1300; break;
            case bodyplan::Cover::feathers: hide=1150; break;
            case bodyplan::Cover::scales: hide=600; break;
            case bodyplan::Cover::chitin: hide=450; break;
            case bodyplan::Cover::shell: hide=350; break;
            case bodyplan::Cover::plates: hide=700; break;
            default: break;
        }
        const I ecto=warm*contact/1000*wet/1000*hide/1000;
        add("ecto",ecto,300,endo ? 40 : 25,clampI(bodyplan::isqrt(bodyMm)*200,150,20000),"");
        // Gut worms: hunters swallow the stages carried by their prey.
        const I chain=n==Niche::predator ? 1600 : n==Niche::flyer ? 1200 : n==Niche::crawler ? 500 : 1000;
        const I big=clampI(bodyplan::cbrtP(std::max<I>(p.massMg/1000,1))*1000/45,300,2500);   // larger guts hold more
        const I gut=warm*contact/1000*chain/1000*big/1000;
        add("gut",gut,450,60,clampI(bodyMm*25,500,2000000),"");
        // Blood parasites need flying crawlers to carry them and warm months to develop.
        if (vectorMonths>=3 && n!=Niche::crawler) {
            const I vector=abundance(b,Niche::crawler,50000000)*vectorMonths/months;
            const I blood=warm*vector/1000*wet/1000*(endo ? 1200 : 700)/1000;
            add("blood",blood,500,endo ? 160 : 90,10,"crawler");
        }
        // Parasitoids lay their eggs in crawlers; they need to fly to find them.
        if (n==Niche::crawler && p.wingPairs>0) {
            const I wasp=warm*contact/1000*monthsAbove(b,10000)/months;
            add("parasitoid",wasp,600,300,clampI(bodyMm*600,200,20000),"");
        }
    }
    return out;
}

// The mutualisms of a biome.
inline std::vector<Mutualism> mutualisms(const biome::Atlas& at,const biome::Biome& b,
                                          const std::vector<Parasite>& para) {
    using namespace detail;
    std::vector<Mutualism> out;
    const bool sea=biome::marine(b.kind);
    const auto env=biome::detail::local(at.planet,b.meanMilliC,b.rainYearMm,b.fluxMean,(b.warmMilliC-b.coldMilliC)/2);
    const auto pf=plantplan::factors(env);
    auto add=[&](const char* kind,std::string a,std::string c,I s,const char* why){
        Mutualism m;
        m.kind=kind; m.a=std::move(a); m.b=std::move(c); m.strengthPermille=clampI(s,0,1000); m.why=why;
        if (m.strengthPermille>=100) out.push_back(m);
        return out.empty() ? nullptr : &out.back();
    };
    auto prevalence=[&](Niche n,const char* kind){
        for (const auto& q:para) if (q.host==n && std::string(q.kind)==kind) return q.prevalencePermille;
        return I(0);
    };
    const I canopy=biome::detail::cover(b.plants,Layer::canopy);
    const I shrub=biome::detail::cover(b.plants,Layer::shrub);
    const I ground=biome::detail::cover(b.plants,Layer::ground);
    const bool plants=canopy+shrub+ground>0;
    if (!sea && plants) {
        // Fungi trade soil nutrients for sugar; poor soil and cold make them vital.
        const bool needles=b.plants[std::size_t(Layer::canopy)].viable &&
                           b.plants[std::size_t(Layer::canopy)].leaf==plantplan::Leaf::needle;
        const I poor=clampI(1000*1000/(pf.soil+1000),200,1000);   // Earth soil 1000 -> 500
        add(needles ? "ectomycorrhiza" : "arbuscular-mycorrhiza","plants:"+std::string(canopy>0 ? "canopy" : "ground"),
            "soil fungi",300+poor+(b.coldMilliC<0 ? 150 : 0),"fungi bring nitrogen and phosphorus for sugar");
        // Root nodules fix nitrogen where it is short and the soil is warm.
        const I fix=poor*clampI(b.meanMilliC+5000,0,30000)/25000;
        add("nitrogen-fixation",std::string("plants:")+(shrub>=ground ? "shrub" : "ground"),"root bacteria",fix,
            "bacteria in root nodules fix N2 from the air");
        // Lichens: algae and fungi on cold or dry ground where plants are thin.
        I lichen=0;
        if (b.kind==biome::Kind::tundra) lichen=850;
        else if (b.kind==biome::Kind::desert || b.kind==biome::Kind::barren) lichen=600;
        else if (b.kind==biome::Kind::needleForest) lichen=450;
        add("lichen","algae","fungi",lichen,"a fungus houses algae on bare rock and bark");
    }
    if (present(b,Niche::grazer)) {
        // Plant walls need microbes: grass and needles are fibre-rich.
        const I fibre=clampI(500+ground*400/std::max<I>(canopy+shrub+ground,1),500,900);
        const auto& g=animal(b,Niche::grazer);
        add(g.plan.massMg>=5000000 ? "foregut-fermentation" : "hindgut-fermentation","grazer","gut microbes",fibre,
            "microbes ferment the cellulose the grazer cannot digest");
        // Flyers pick ticks off grazers where both are common.
        if (present(b,Niche::flyer)) {
            const I ticks=prevalence(Niche::grazer,"ecto");
            add("cleaning","grazer","flyer",ticks*abundance(b,Niche::flyer,500)/1000*2,
                "flyers eat the ticks of grazers");
        }
    }
    if (present(b,Niche::crawler) && !sea) {
        // Wood eaters: crawlers digest dead wood with gut microbes in warm forests.
        const I wood=canopy*clampI(b.meanMilliC,0,25000)/25000;
        add("wood-digestion","crawler","gut microbes",wood,"gut protists and bacteria break down wood");
        // Guards: crawlers defend plants for food bodies and shelter in warm forests.
        if (b.coldMilliC>=18000)
            add("plant-defence","crawler","plants:canopy",abundance(b,Niche::crawler,50000000)*canopy/1000,
                "crawlers live in the plant and attack its grazers");
    }
    if (b.kind==biome::Kind::reef) {
        // Algae inside the reef builders: light and warm water, carbonate from the
        // planet's CO2 (more CO2, more acid, less carbonate to build with).
        const I window=clampI(1000-std::abs(b.meanMilliC-26000)*1000/12000,0,1000);
        const I light=clampI(b.fluxMean,0,1500)*2/3;
        auto* m=add("photosymbiosis","reef builders","algae",std::max<I>(window*light/1000,200),
                    "algae in the builders' tissue feed them sugar in the light");
        if (m) {
            m->bleachTenthsC=(b.warmMilliC+1000)/100;
            // Aragonite saturation: Earth's tropical reefs about 3.5, falling with sqrt(CO2), rising slowly with warmth.
            const I omega=3500*1000/std::max<I>(bodyplan::sqrtP(clampI(at.planet.env.carbon_ppm,10,200000)*1000/420),1)*
                          clampI(1000+(b.meanMilliC-25000)*40/1000,500,1500)/1000;
            m->calcificationPermille=clampI((omega-1000)*1000/3000,0,2000);
        }
    }
    if ((b.kind==biome::Kind::reef || b.kind==biome::Kind::coast) && present(b,Niche::swimmer)) {
        const I lice=prevalence(Niche::swimmer,"ecto");
        add("cleaning","swimmer","cleaner shrimp",lice*clampI(b.meanMilliC,0,28000)/28000*2,
            "small cleaners eat the parasites of larger swimmers");
    }
    return out;
}

inline Relations relations(const biome::Atlas& at,const biome::Biome& b) {
    Relations r;
    r.biome=b.id;
    if (!biome::marine(b.kind)) {
        r.pollination=pollination(at,b);
        I sum=0, need=0;
        for (const auto& p:r.pollination) {
            if (!p.viable || p.layer==Layer::aquatic) continue;
            const I c=biome::detail::cover(b.plants,p.layer);
            sum+=c; need+=c*p.animalPermille;
        }
        r.pollinatorDependencePermille=sum>0 ? need/sum : 0;
    }
    r.parasites=parasites(at,b);
    r.mutualisms=mutualisms(at,b,r.parasites);
    I weight=0, cost=0;
    for (auto n:bodyplan::niches) {
        const auto& a=b.animals[std::size_t(n)];
        if (!a.present) continue;
        I c=0;
        for (const auto& q:r.parasites) if (q.host==n) c+=q.densityCostPermille;
        const I w=std::max<I>(detail::bits(a.densityMilli),1);
        weight+=w; cost+=std::min<I>(c,900)*w;
    }
    r.diseaseDensityCostPermille=weight>0 ? cost/weight : 0;
    return r;
}

inline std::vector<Relations> relations(const biome::Atlas& at) {
    std::vector<Relations> out;
    for (const auto& b:at.biomes) out.push_back(relations(at,b));
    return out;
}

// Density of a niche after its parasites (individuals per km2, thousandths).
inline I hostDensity(const biome::Biome& b,const Relations& r,Niche n) {
    const auto& a=b.animals[std::size_t(n)];
    if (!a.present) return 0;
    I cost=0;
    for (const auto& q:r.parasites) if (q.host==n) cost+=q.densityCostPermille;
    return a.densityMilli*(1000-std::min<I>(cost,900))/1000;
}
// Production of a biome left if its animal pollinators vanish (permille of today's).
inline I withoutPollinators(const Relations& r) { return 1000-r.pollinatorDependencePermille; }

// ---- JSON ----------------------------------------------------------------------
inline std::string json(const biome::Atlas& at,const std::vector<Relations>& rel) {
    using biome::num;
    std::string o="{\"biomes\":[";
    for (std::size_t i=0;i<rel.size();++i) {
        const auto& r=rel[i];
        const auto& b=at.biomes[std::size_t(r.biome)];
        o+=std::string(i ? "," : "")+"{\"id\":"+num(r.biome)+",\"kind\":\""+biome::name(b.kind)+"\",\"pollination\":[";
        bool first=true;
        for (const auto& p:r.pollination) {
            if (!p.viable) continue;
            o+=std::string(first ? "" : ",")+"{\"layer\":\""+plantplan::name(p.layer)+"\",\"windPermille\":"+num(p.windPermille)+
               ",\"animalPermille\":"+num(p.animalPermille)+",\"selfPermille\":"+num(p.selfPermille)+
               ",\"waterPermille\":"+num(p.waterPermille)+",\"byFlyerPermille\":"+num(p.byFlyerPermille)+
               ",\"flowerColor\":["+num(p.flowerColor[0])+","+num(p.flowerColor[1])+","+num(p.flowerColor[2])+"]"+
               ",\"flowerMm\":"+num(p.flowerMm)+",\"bloomFrom\":"+num(p.bloomFrom)+",\"bloomMonths\":"+num(p.bloomMonths)+"}";
            first=false;
        }
        o+="],\"pollinatorDependencePermille\":"+num(r.pollinatorDependencePermille)+",\"mutualisms\":[";
        for (std::size_t k=0;k<r.mutualisms.size();++k) {
            const auto& m=r.mutualisms[k];
            o+=std::string(k ? "," : "")+"{\"kind\":\""+m.kind+"\",\"a\":\""+m.a+"\",\"b\":\""+m.b+
               "\",\"strengthPermille\":"+num(m.strengthPermille)+",\"why\":\""+m.why+"\"";
            if (std::string(m.kind)=="photosymbiosis")
                o+=",\"bleachTenthsC\":"+num(m.bleachTenthsC)+",\"calcificationPermille\":"+num(m.calcificationPermille);
            o+="}";
        }
        o+="],\"parasites\":[";
        for (std::size_t k=0;k<r.parasites.size();++k) {
            const auto& q=r.parasites[k];
            o+=std::string(k ? "," : "")+"{\"host\":\""+bodyplan::name(q.host)+"\",\"kind\":\""+q.kind+
               "\",\"prevalencePermille\":"+num(q.prevalencePermille)+",\"energyCostPermille\":"+num(q.energyCostPermille)+
               ",\"densityCostPermille\":"+num(q.densityCostPermille)+",\"sizeUm\":"+num(q.sizeUm);
            if (*q.vector) o+=",\"vector\":\""+std::string(q.vector)+"\"";
            o+="}";
        }
        o+="],\"diseaseDensityCostPermille\":"+num(r.diseaseDensityCostPermille)+"}";
    }
    return o+"]}";
}
} // namespace aiverse::genesis::symbiosis
