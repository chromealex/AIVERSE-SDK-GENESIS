#pragma once
// GENESIS coats: what an animal's surface looks like, from its body plan, its
// genes, the biome it lives in, its sex and its age.
//
//   texture    the cover of the plan (fur, feathers, scales, chitin, plates,
//              skin, shell) with sizes from the body and the climate: fur grows
//              long in a cold month, scales scale with the square root of the
//              body length, plates follow the plan's bands
//   strategy   camouflage (the biome's own ground and foliage colours, with
//              countershading in the light of its sun), warning (a defended,
//              slow animal that predators share the biome with signals with the
//              colour that stands out most against that backdrop), display (an
//              adult male of a species with mate choice in its breeding months)
//   pattern    plain, stripes, spots, rosettes, bands, mottle, eyespots: from
//              the structure of the habitat (dappled canopy, tall grass, open
//              ground, reef) and the pattern gene
//   phenotype  sexual dimorphism by mating system (grazers and hunters:
//              larger males with horns; flyers: colourful males; crawlers and
//              swimmers: larger females) and growth with age (size, head and
//              leg allometry, juvenile spots and down, horns after puberty)
//
// Nothing is keyed by a preset name: the backdrop is the biome's plant plans
// and soil, so a red-star world's dark foliage gives dark camouflage and a
// snowy month turns a tundra coat white. Integer arithmetic only, identical in
// both numeric modes.
#include "Biome.h"
#include "BodyPlan.h"
#include "Genome.h"
#include "PlantLife.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace aiverse::genesis::coat {
using I=std::int64_t;
using RGB=std::array<I,3>;               // linear RGB, thousandths
using bodyplan::Niche;
using bodyplan::Cover;
using bodyplan::mul;

enum class Strategy { camouflage, warning, display };
enum class Pattern { plain, stripes, spots, rosettes, bands, mottle, eyespots };
enum class Sex { female, male };
enum class Stage { juvenile, subadult, adult };

inline const char* name(Strategy s) {
    switch (s) {
        case Strategy::camouflage: return "camouflage";
        case Strategy::warning: return "warning";
        case Strategy::display: return "display";
    }
    return "camouflage";
}
inline const char* name(Pattern p) {
    switch (p) {
        case Pattern::plain: return "plain";
        case Pattern::stripes: return "stripes";
        case Pattern::spots: return "spots";
        case Pattern::rosettes: return "rosettes";
        case Pattern::bands: return "bands";
        case Pattern::mottle: return "mottle";
        case Pattern::eyespots: return "eyespots";
    }
    return "plain";
}
inline const char* name(Sex s) { return s==Sex::male ? "male" : "female"; }
inline const char* name(Stage s) { return s==Stage::juvenile ? "juvenile" : s==Stage::subadult ? "subadult" : "adult"; }

// ---- the backdrop --------------------------------------------------------------
// What a predator sees behind the animal: the biome's soil and plants this month.
struct Backdrop {
    RGB ground{}, foliage{}, water{};
    I canopyPermille=0, shrubPermille=0, groundPermille=0;
    bool snow=false, marine=false, reef=false;
    I lightPermille=1000;     // sunlight, Earth 1000 (sets the countershading)
    bool predators=false;     // hunters share the biome
};

inline RGB mix(const RGB& a,const RGB& b,I t) {   // t permille of b
    RGB c{};
    for (int k=0;k<3;++k) c[std::size_t(k)]=std::clamp<I>(a[std::size_t(k)]+(b[std::size_t(k)]-a[std::size_t(k)])*t/1000,0,1000);
    return c;
}
inline RGB scale(const RGB& a,I p,I add=0) {
    RGB c{};
    for (int k=0;k<3;++k) c[std::size_t(k)]=std::clamp<I>(mul(a[std::size_t(k)],p)+add,5,1000);
    return c;
}
inline I luma(const RGB& c) { return (c[0]*213+c[1]*715+c[2]*72)/1000; }
inline I distance(const RGB& a,const RGB& b) {
    I d=0;
    for (int k=0;k<3;++k) d+=std::llabs(a[std::size_t(k)]-b[std::size_t(k)]);
    return d+std::llabs(luma(a)-luma(b))*2;
}
// Colour contrast as a predator's eye weighs a signal: hue (chromaticity) twice, lightness once.
inline I contrast(const RGB& a,const RGB& b) {
    const I sa=std::max<I>(a[0]+a[1]+a[2],1), sb=std::max<I>(b[0]+b[1]+b[2],1);
    I d=0;
    for (int k=0;k<3;++k) d+=std::llabs(a[std::size_t(k)]*1000/sa-b[std::size_t(k)]*1000/sb);
    return d*2+std::llabs(luma(a)-luma(b));
}

// Soil: wet humus, dry mineral sand, rock; snow in a month below freezing.
inline Backdrop backdrop(const biome::Biome& b,int month,const bodyplan::Environment& env) {
    using biome::Kind;
    using plantplan::Layer;
    Backdrop d;
    const auto m=std::size_t(std::clamp(month,0,biome::months-1));
    const I rain=b.rainYearMm, temp=b.tempMilliC[m];
    d.marine=biome::marine(b.kind);
    d.reef=b.kind==Kind::reef;
    const I dry=std::clamp<I>(1000-rain*1000/1200,0,1000);          // 0 humid .. 1000 desert
    d.ground=mix(RGB{170,120,80},RGB{600,480,320},dry);              // humus .. sand
    if (b.kind==Kind::barren || b.kind==Kind::ice) d.ground={380,360,340};
    d.snow=!d.marine && (temp<-1000 || b.kind==Kind::ice || b.kind==Kind::seaIce);
    if (d.snow) d.ground={880,900,920};
    I weight=0;
    RGB sum{};
    // The foliage of this month (PlantLife.h): the pigment of this star's light,
    // autumn colours, bare branches over the ground in winter.
    const auto cal=plantlife::calendar(b);
    const I year=I(m)*1000/biome::months+500/biome::months;
    for (const auto& p:b.plants) {
        if (!p.viable || p.layer==Layer::aquatic) continue;
        const I w=std::max<I>(p.coverPermille,1);
        const auto ph=plantlife::phase(p,cal,year);
        const RGB leaf=mix(d.ground,RGB{ph.color[0],ph.color[1],ph.color[2]},ph.deciduous ? ph.leafPermille : 1000);
        for (int k=0;k<3;++k) sum[std::size_t(k)]+=leaf[std::size_t(k)]*w;
        weight+=w;
        if (p.layer==Layer::canopy) d.canopyPermille=p.coverPermille;
        if (p.layer==Layer::shrub) d.shrubPermille=p.coverPermille;
        if (p.layer==Layer::ground) d.groundPermille=p.coverPermille;
    }
    d.foliage=weight ? RGB{sum[0]/weight,sum[1]/weight,sum[2]/weight} : d.ground;
    // Dry season: ground cover turns to straw.
    if (b.growth[m]*2<1000 && !d.snow) d.foliage=mix(d.foliage,RGB{560,450,250},500);
    if (d.snow) d.foliage=mix(d.foliage,d.ground,700);
    // Water by depth: shallow reefs turquoise, open sea blue, the star tints both.
    d.water=d.reef ? RGB{90,330,380} : b.kind==Kind::coast ? RGB{60,180,200} : RGB{20,80,150};
    d.lightPermille=std::clamp<I>(env.light_permille,50,5000);
    d.predators=b.animals[std::size_t(Niche::predator)].present;
    return d;
}

// The colour behind an animal of this niche, as its hunters see it.
inline RGB background(const Backdrop& d,Niche n) {
    if (n==Niche::swimmer || d.marine) return d.reef ? mix(d.water,RGB{600,450,300},350) : d.water;
    const I veg=std::clamp<I>(n==Niche::flyer ? d.canopyPermille+d.shrubPermille/2
                                              : d.groundPermille/2+d.shrubPermille/2+d.canopyPermille/4,0,850);
    return mix(d.ground,d.foliage,veg);
}

// ---- inputs ---------------------------------------------------------------------
struct Individual {
    Sex sex=Sex::female;
    I agePermille=1000;      // of the age at maturity (0 = newborn, 1000 = adult)
    bool breeding=false;     // the breeding months of its biome
    ecosystem::Genome genes{128,128,128,128,128,128,128,128};
    I defencePermille=-1;    // spines, toxins, bite; -1: from the plan
};

// ---- the coat -------------------------------------------------------------------
struct Texture {
    Cover cover=Cover::fur;
    I featureMm=0;           // hair spacing, scale, feather vane, chitin cell, plate width
    I lengthMm=0;            // hair or feather length
    I glossPermille=0;       // 0 matte .. 1000 lacquer
    I reliefPermille=500;    // normal-map depth
    bool down=false;         // a chick's or pup's fluff instead of the adult cover
};
struct Palette { RGB base{}, belly{}, marking{}, display{}; };
struct Markings {
    Pattern pattern=Pattern::plain;
    I periodMm=0;            // stripe or spot spacing on the body
    I contrastPermille=0;    // marking vs base
    I countershadePermille=0;// belly lighter than back
    bool juvenileSpots=false;
};
struct Phenotype {
    Sex sex=Sex::female;
    Stage stage=Stage::adult;
    I sizePermille=1000;     // body length vs the adult of its sex
    I sexPermille=1000;      // adult of this sex vs the species' plan
    I headPermille=1000, legPermille=1000, tailPermille=1000, hornPermille=1000, antennaPermille=1000;
    I maturityDays=0;        // age at maturity
};
struct Coat {
    Niche niche=Niche::grazer;
    Strategy strategy=Strategy::camouflage;
    Texture texture;
    Palette palette;
    Markings markings;
    Phenotype phenotype;
    std::vector<std::string> displayParts;   // morph roles that carry the display colour
    I defencePermille=0, conspicuityPermille=0;
};

// Mating system by niche: the share of the larger sex, horns and ornament.
struct Dimorphism { I male=1000, female=1000; bool maleHorns=false, maleColour=false; I maleAntenna=1000; };
inline Dimorphism dimorphism(const bodyplan::Plan& p) {
    switch (p.niche) {
        case Niche::grazer: return {1180,920,p.hornMm>0,false,1000};      // harems: big males with antlers
        case Niche::predator: return {1100,940,p.hornMm>0,false,1000};
        case Niche::flyer: return {1030,980,p.hornMm>0,true,1000};        // mate choice: bright males
        case Niche::crawler: return {880,1100,p.hornMm>0,p.skeleton==bodyplan::Skeleton::exo,1350};   // egg-laden females
        case Niche::swimmer: return {940,1080,p.hornMm>0,true,1000};
    }
    return {};
}

// Kleiber time scales: maturity grows with mass^(1/4); a 70 kg deer ~ 500 days.
inline I maturityDays(const bodyplan::Plan& p) {
    const I grams=std::clamp<I>(p.massMg/1000,1,1000000000);
    const I q=bodyplan::isqrt(bodyplan::isqrt(grams*1000000));   // g^(1/4) * 31.6; 70 kg: 514
    return std::clamp<I>(q*500/514,10,4000);
}

inline Phenotype phenotype(const bodyplan::Plan& p,const Individual& who) {
    Phenotype ph;
    const auto dm=dimorphism(p);
    ph.sex=who.sex;
    ph.sexPermille=who.sex==Sex::male ? dm.male : dm.female;
    const I a=std::clamp<I>(who.agePermille,0,2000);
    ph.stage=a<300 ? Stage::juvenile : a<1000 ? Stage::subadult : Stage::adult;
    // Length at birth vs adult: precocial grazers run with the herd, fish hatch tiny.
    I birth=300;
    switch (p.niche) {
        case Niche::grazer: birth=450; break;
        case Niche::predator: birth=280; break;
        case Niche::flyer: birth=320; break;
        case Niche::crawler: birth=350; break;
        case Niche::swimmer: birth=120; break;
    }
    const I left=1000-std::min<I>(a,1000);              // von Bertalanffy-like: fast early growth
    ph.sizePermille=1000-(1000-birth)*left/1000*left/1000;
    const I young=1000-ph.sizePermille;                  // 0 adult .. 1000-birth newborn
    ph.headPermille=1000+young*7/10;                      // big heads and eyes
    ph.legPermille=p.niche==Niche::grazer ? 1000+young*4/10 : 1000-young*2/10;
    ph.tailPermille=1000-young*3/10;
    const bool horns=p.hornMm>0;
    const bool grows=who.sex==Sex::male ? dm.maleHorns : false;
    ph.hornPermille=!horns ? 1000 : !grows && who.sex==Sex::female ? 0 : std::clamp<I>((a-350)*1000/650,0,1000);
    ph.antennaPermille=who.sex==Sex::male ? dm.maleAntenna : 1000;
    ph.maturityDays=maturityDays(p);
    return ph;
}

// Spines, toxins and hard cuticle: the cover's protection and the armour gene.
inline I defence(const bodyplan::Plan& p,const ecosystem::Genome& g) {
    I d=bodyplan::detail::info(p.cover).protection*6/10+(I(g[ecosystem::armor])-128)*2;
    if (p.niche==Niche::crawler) d+=100;                   // small: stings and bad taste pay
    if (p.niche==Niche::predator) d=0;                     // nobody hunts it
    if (p.massMg>50000000) d=d/3;                          // big animals rely on size
    return std::clamp<I>(d,0,1000);
}

// What the cover can show. Hair is coloured by melanins only: eumelanin (black,
// brown) and phaeomelanin (rufous, cream), so a furred coat takes the target's
// lightness on a warm ramp and never turns green or blue. Feathers, scales,
// skin and cuticle add carotenoids and structural colour: any hue.
inline RGB pigment(const RGB& want,Cover cover) {
    if (cover!=Cover::fur) return want;
    // Measured-like linear albedos: black, dark brown, brown, rufous, tan, cream white.
    static const RGB ramp[6]={{12,10,8},{45,25,12},{120,62,26},{250,120,42},{400,280,150},{780,750,690}};
    static const I l[6]={10,27,73,140,296,750};
    // Hair is darker than the leaves and soil it hides against (fur scatters little).
    const I y=std::clamp<I>(luma(want)*7/10,10,750);
    int k=0;
    while (k<4 && y>l[k+1]) ++k;
    RGB c=mix(ramp[k],ramp[k+1],(y-l[k])*1000/std::max<I>(l[k+1]-l[k],1));
    // Grey where the target is cold (blue-green backdrops: grey wolves, grey seals).
    const I warm=std::clamp<I>((want[0]-want[2])*1000/std::max<I>(y,1),0,1000);
    return mix(RGB{y,y,y},c,std::max<I>(warm,750));
}

// Signal colours: long-wavelength pigments first, white and blue when those
// would not stand out; the one that differs most from the backdrop wins.
inline RGB signal(const RGB& behind,int hue) {
    static const RGB options[5]={{850,90,40},{880,720,60},{870,360,40},{900,900,880},{80,220,880}};
    int best=0;
    I score=-1;
    for (int k=0;k<5;++k) {
        const I s=contrast(options[k],behind)*(k<3 ? 1000 : 750)*(1000+(k==(hue%5) ? 150 : 0))/1000000;
        if (s>score) { score=s; best=k; }
    }
    return options[best];
}

inline Coat derive(const bodyplan::Plan& p,const Backdrop& d,const Individual& who,I coldMilliC=10000) {
    Coat c;
    c.niche=p.niche;
    c.phenotype=phenotype(p,who);
    const auto& g=who.genes;
    const auto dm=dimorphism(p);
    const bool adult=c.phenotype.stage==Stage::adult;
    const RGB behind=background(d,p.niche);
    // Texture from the cover, sized from the body.
    auto& t=c.texture;
    t.cover=p.cover;
    const I L=std::max<I>(mul(p.lengthMm,c.phenotype.sizePermille),10);
    const I rootL=bodyplan::isqrt(L*1000);       // sqrt(mm) * 31.6
    switch (p.cover) {
        case Cover::fur:
            t.featureMm=std::max<I>(rootL/400,1);
            t.lengthMm=std::clamp<I>(rootL/60+std::max<I>(5000-coldMilliC,0)/400,2,120);   // winter coat
            t.glossPermille=80; t.reliefPermille=700; break;
        case Cover::feathers:
            t.featureMm=std::clamp<I>(rootL/40,3,90); t.lengthMm=t.featureMm*3;
            t.glossPermille=c.phenotype.sex==Sex::male && dm.maleColour ? 450 : 250; t.reliefPermille=550; break;
        case Cover::scales:
            t.featureMm=std::clamp<I>(rootL*(600+I(g[ecosystem::armor])*3)/1000/60,1,80);
            t.glossPermille=p.niche==Niche::swimmer ? 700 : 400; t.reliefPermille=600; break;
        case Cover::chitin:
            t.featureMm=std::clamp<I>(L/12,1,60); t.glossPermille=750; t.reliefPermille=450; break;
        case Cover::plates:
            t.featureMm=std::clamp<I>(L/std::max(p.plates*2+2,4),5,600); t.glossPermille=200; t.reliefPermille=900; break;
        case Cover::shell:
            t.featureMm=std::clamp<I>(L/6,5,800); t.glossPermille=300; t.reliefPermille=650; break;
        case Cover::skin:
            t.featureMm=std::clamp<I>(rootL/200,1,30); t.glossPermille=p.niche==Niche::swimmer ? 600 : 250; t.reliefPermille=300; break;
    }
    // Chicks and pups wear down (precocial fawns are born in their coat).
    if (c.phenotype.stage==Stage::juvenile && p.thermo==bodyplan::Thermo::endotherm &&
        (p.cover==Cover::feathers || (p.cover==Cover::fur && p.niche!=Niche::grazer))) {
        t.down=true; t.lengthMm=std::max<I>(t.lengthMm/2,2); t.glossPermille=40;
    }
    // Strategy.
    c.defencePermille=who.defencePermille>=0 ? std::clamp<I>(who.defencePermille,0,1000) : defence(p,g);
    const bool slow=p.niche==Niche::crawler || p.massMg<200000;   // under 200 g
    const bool displays=adult && who.breeding && who.sex==Sex::male && dm.maleColour;
    if (c.defencePermille>=700 && slow && d.predators && !d.snow) c.strategy=Strategy::warning;
    else if (displays) c.strategy=Strategy::display;
    // Palette: the plan's pigment pulled toward the backdrop; hunters' pressure pulls harder.
    auto& pal=c.palette;
    const I match=p.niche==Niche::predator ? 650 : d.predators ? 720 : 420;
    const I drift=(I(g[ecosystem::hue])-128)/3;
    pal.base=mix(p.color,behind,match);
    pal.base[0]=std::clamp<I>(pal.base[0]+drift,5,1000);
    pal.base[2]=std::clamp<I>(pal.base[2]-drift,5,1000);
    pal.base=pigment(pal.base,p.cover);
    if (d.snow && (p.cover==Cover::fur || p.cover==Cover::feathers) && p.thermo==bodyplan::Thermo::endotherm)
        pal.base=mix(pal.base,RGB{860,860,850},800);       // winter moult
    // Countershading undoes the sun's self-shadow: stronger in bright light.
    auto& mk=c.markings;
    mk.countershadePermille=std::clamp<I>(300+bodyplan::sqrtP(d.lightPermille)*400/1000,0,900);
    if (p.niche==Niche::swimmer) mk.countershadePermille=std::min<I>(mk.countershadePermille+200,950);
    pal.belly=scale(pal.base,1000+mk.countershadePermille*8/10,mk.countershadePermille/6);
    pal.marking=scale(pal.base,300);
    pal.display=pal.base;
    // Pattern from the habitat's structure, picked by the pattern gene.
    const int pg=g[ecosystem::pattern];
    const I dapple=d.canopyPermille, tall=d.shrubPermille+d.groundPermille/2;
    if (p.niche==Niche::swimmer) mk.pattern=d.reef ? (pg<128 ? Pattern::stripes : Pattern::spots) : Pattern::plain;
    else if (dapple>=400) mk.pattern=p.niche==Niche::predator ? (pg<128 ? Pattern::rosettes : Pattern::spots)
                                                              : (pg<170 ? Pattern::mottle : Pattern::spots);
    else if (tall>=350) mk.pattern=pg<140 ? Pattern::stripes : Pattern::mottle;
    else mk.pattern=pg<100 ? Pattern::mottle : Pattern::plain;
    if (d.snow) mk.pattern=Pattern::plain;
    // Spacing by kind: leopard rosettes ~1/25 of the body, tiger stripes ~1/15, mottle blotches ~1/8.
    const I share=mk.pattern==Pattern::spots || mk.pattern==Pattern::rosettes ? 35+pg/8
                 : mk.pattern==Pattern::stripes ? 55+pg/8 : 90+pg/4;
    mk.periodMm=std::clamp<I>(L*share/1000,4,2000);
    mk.contrastPermille=mk.pattern==Pattern::plain ? 0 : std::clamp<I>(450+pg*2,400,900);
    c.conspicuityPermille=contrast(pal.base,behind);
    if (c.strategy==Strategy::warning) {
        pal.base=signal(behind,g[ecosystem::hue]);
        pal.marking={30,25,22};
        pal.belly=scale(pal.base,900);
        mk.pattern=pg<128 ? Pattern::bands : Pattern::spots;
        mk.periodMm=std::clamp<I>(L/5,3,600);
        mk.contrastPermille=1000;
        mk.countershadePermille=0;
        t.glossPermille=std::max<I>(t.glossPermille,600);
        c.conspicuityPermille=contrast(pal.base,behind);
    }
    if (c.strategy==Strategy::display) {
        // Saturated hue from the gene, opposite the backdrop where it can be.
        const std::string text=ecosystem::plan::rgb(g[ecosystem::hue]+128,255);
        RGB hue{};
        int k=0;
        for (std::size_t i=1;i<text.size() && k<3;) {
            const std::size_t j=text.find_first_of(",]",i);
            const auto s=text.substr(i,j-i);
            const auto dot=s.find('.');
            hue[std::size_t(k++)]=std::stoll(s.substr(0,dot))*1000+std::stoll(s.substr(dot+1));
            i=j+1;
        }
        pal.display=contrast(hue,behind)*2>contrast(signal(behind,g[ecosystem::hue]),behind) ? hue : signal(behind,g[ecosystem::hue]);
        c.displayParts={"head","tail"};
        if (p.wingPairs) c.displayParts.push_back("wing");
        if (p.niche==Niche::flyer || p.niche==Niche::swimmer) c.displayParts.push_back("fin");
        if (p.niche==Niche::crawler && p.wingPairs) mk.pattern=Pattern::eyespots;
        c.conspicuityPermille=contrast(pal.display,behind);
    }
    // Juveniles: hidden and plain; fawns and cubs dappled with white spots.
    if (!adult) {
        if (c.phenotype.stage==Stage::juvenile && (p.niche==Niche::grazer || p.niche==Niche::predator) && !d.snow &&
            p.cover==Cover::fur) {
            mk.juvenileSpots=true;
            pal.marking=scale(pal.base,1600,160);
            mk.pattern=Pattern::spots;
            mk.periodMm=std::clamp<I>(L/16,4,400);
            mk.contrastPermille=700;
        }
        if (t.down) { pal.base=mix(pal.base,RGB{560,540,500},400); pal.belly=scale(pal.base,1300,80); }
    }
    return c;
}

// ---- the grown body ------------------------------------------------------------------
// The species' plan at this sex and age: what the morphospace vector is made of.
inline bodyplan::Plan grown(bodyplan::Plan p,const Coat& c) {
    const auto& ph=c.phenotype;
    const I s=mul(ph.sizePermille,ph.sexPermille);
    p.lengthMm=mul(p.lengthMm,s);
    p.widthMm=mul(p.widthMm,s);
    p.depthMm=mul(p.depthMm,s);
    p.massMg=mul(mul(mul(p.massMg,s),s),s);
    p.legMm=mul(mul(p.legMm,s),ph.legPermille);
    p.legWidthMm=mul(p.legWidthMm,s);
    p.headMm=mul(mul(p.headMm,s),ph.headPermille);
    p.neckMm=mul(p.neckMm,s);
    p.tailMm=mul(mul(p.tailMm,s),ph.tailPermille);
    p.wingMm=mul(p.wingMm,s);
    p.armMm=mul(p.armMm,s);
    p.hornMm=mul(mul(p.hornMm,s),ph.hornPermille);
    p.antennaMm=mul(mul(p.antennaMm,s),ph.antennaPermille);
    p.eyePermille=mul(p.eyePermille,1000+(ph.headPermille-1000)/2);
    p.color=c.palette.base;
    p.accent=c.strategy==Strategy::display ? c.palette.display : c.palette.belly;
    return p;
}

// ---- JSON ---------------------------------------------------------------------------
inline std::string json(const Coat& c) {
    using bodyplan::rgbText;
    const auto n=[](I v){ return std::to_string(v); };
    const auto& t=c.texture;
    const auto& m=c.markings;
    const auto& ph=c.phenotype;
    std::string parts="[";
    for (std::size_t i=0;i<c.displayParts.size();++i) parts+=(i ? ",\"" : "\"")+c.displayParts[i]+"\"";
    parts+="]";
    return std::string("{\"niche\":\"")+bodyplan::name(c.niche)+"\",\"strategy\":\""+name(c.strategy)+
        "\",\"texture\":{\"cover\":\""+bodyplan::name(t.cover)+"\",\"featureMm\":"+n(t.featureMm)+
        ",\"lengthMm\":"+n(t.lengthMm)+",\"glossPermille\":"+n(t.glossPermille)+",\"reliefPermille\":"+n(t.reliefPermille)+
        ",\"down\":"+(t.down ? "true" : "false")+"}"+
        ",\"palette\":{\"base\":"+rgbText(c.palette.base)+",\"belly\":"+rgbText(c.palette.belly)+
        ",\"marking\":"+rgbText(c.palette.marking)+",\"display\":"+rgbText(c.palette.display)+"}"+
        ",\"markings\":{\"pattern\":\""+name(m.pattern)+"\",\"periodMm\":"+n(m.periodMm)+
        ",\"contrastPermille\":"+n(m.contrastPermille)+",\"countershadePermille\":"+n(m.countershadePermille)+
        ",\"juvenileSpots\":"+(m.juvenileSpots ? "true" : "false")+"}"+
        ",\"displayParts\":"+parts+
        ",\"phenotype\":{\"sex\":\""+name(ph.sex)+"\",\"stage\":\""+name(ph.stage)+"\",\"sizePermille\":"+n(ph.sizePermille)+
        ",\"sexPermille\":"+n(ph.sexPermille)+",\"headPermille\":"+n(ph.headPermille)+",\"legPermille\":"+n(ph.legPermille)+
        ",\"tailPermille\":"+n(ph.tailPermille)+",\"hornPermille\":"+n(ph.hornPermille)+
        ",\"antennaPermille\":"+n(ph.antennaPermille)+",\"maturityDays\":"+n(ph.maturityDays)+"}"+
        ",\"defencePermille\":"+n(c.defencePermille)+",\"conspicuityPermille\":"+n(c.conspicuityPermille)+"}";
}

} // namespace aiverse::genesis::coat
