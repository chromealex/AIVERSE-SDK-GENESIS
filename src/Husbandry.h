#pragma once
// GENESIS husbandry: what a player's hunting, breeding and domestication do to a species.
//
// Natural selection in the ecosystem (Genome.h, Evolution.h) keeps what pays on the planet.
// A player selects by other rules: a hunter takes the largest animals, a breeder keeps the
// calmest or the biggest. This header is that artificial selection, integer and seeded, so the
// same choices give the same animals in both numeric modes.
//
//   Animal     one kept animal: the ecosystem's eight genes, a heritable temper (how calm it is
//              near people), sex, generation and both parents.
//   Stock      the player's animals of all species. breed() makes a child of two parents:
//              each gene is the parents' mid value plus a Mendelian segregation draw and the
//              ecosystem's mutation; temper is inherited the same way.
//   Domestication syndrome: a line bred for calmness changes in genes nobody selected
//              (Belyaev's foxes): coats turn patterned (piebald), sense organs shrink, litters
//              grow. Here it is a pleiotropic push on the child's pattern, sensors and
//              fecundity genes from the parents' temper above the wild level.
//   Program    a breeding goal: weights per gene and for temper. One generation scores every
//              adult, keeps the best share, pairs best female with best male and replaces the
//              generation by their young. The report gives the selection differential S and the
//              response R, so R/S is the realised heritability (breeder's equation R = h² S):
//              the breeder sees genes plus a seeded environment draw, so h² stays below 1.
//   Upkeep     a breed bred away from its planet's plan costs more to feed: the ecosystem's
//              planned-population upkeep (quadratic in the distance from gene 128).
//   Harvest    hunting in the wild: kills per species and gene line. Hunted lines lose share
//              in new herds and the species grows warier (flight distance up to twice as long),
//              which is what heavily hunted populations show.
//
// Model limitations, explicit on purpose:
// - Genes are the ecosystem's additive genes (0..255); there are no dominance or linkage, and
//   the segregation draw stands for the many loci behind each gene (infinitesimal model).
// - Body size from the size gene is 2^((g-128)/48) of the plan's mass (1/6 .. 6x); wild herds
//   in Living.h keep their narrower visual scale.
// - Ages, pregnancy and food are not modelled: a generation is one breeding season.
#include "Valid.h"
#include "Genome.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

namespace aiverse::genesis::husbandry {
using I=std::int64_t;
using ecosystem::Genome;
using ecosystem::geneCount;

namespace detail {
inline std::uint64_t mix(std::uint64_t x) {
    x^=x>>33; x*=0xff51afd7ed558ccdULL; x^=x>>33; x*=0xc4ceb9fe1a85ec53ULL; x^=x>>33; return x;
}
// Hashed byte stream for one birth.
struct Bytes {
    std::uint64_t key;
    int operator()(int i) const { return int(mix(key+std::uint64_t(i)*0x9e3779b97f4a7c15ULL)&255); }
};
} // namespace detail

inline constexpr int wildTemper=48;   // mean temper of a wild animal; tamed founders are above it

struct Animal {
    std::uint64_t id=0;
    int species=0;
    Genome genes{};
    int temper=wildTemper;     // 0..255: 0 bolts from people, 255 seeks them
    bool female=false;
    int generation=0;          // 0: taken from the wild
    std::uint64_t mother=0, father=0;
};

// Mass of an animal relative to its plan, permille: 2^((size-128)/48), 1/6 .. 6.3x.
inline I massPermille(int sizeGene) {
    static constexpr I pow2[48]={1000,1015,1029,1044,1059,1075,1091,1107,1122,1139,1155,1172,1189,1206,1224,1242,
                                 1260,1278,1297,1316,1335,1354,1374,1394,1414,1435,1456,1477,1498,1520,1542,1565,
                                 1587,1610,1634,1658,1682,1706,1731,1756,1782,1808,1834,1861,1888,1915,1943,1971};
    const int d=std::clamp(sizeGene,0,255)-128;
    const int q=d>=0 ? d/48 : -((-d+47)/48), r=d-q*48;   // floor division
    I m=pow2[r];
    return q>=0 ? m<<q : m>>(-q);
}
// Length relative to the plan, permille (cube root of the mass ratio).
inline I lengthPermille(int sizeGene) { return bodyplan::cbrtP(massPermille(sizeGene)); }

// Founder taken from the wild: a gene line of the species with an individual draw around it.
// A tamed animal is a calm one: its temper comes from the upper tail of the wild range.
inline Animal founder(int species,const Genome& line,std::uint64_t id,bool tamed) {
    Animal a;
    a.id=id; a.species=species;
    const detail::Bytes b{detail::mix(id^0x51ed270b2f1c0d3bULL)};
    for (int k=0;k<geneCount;++k) a.genes[k]=std::clamp(line[k]+b(k)%17-8,0,255);
    a.temper=std::clamp(wildTemper+(tamed ? 24+b(8)%40 : b(8)%33-16),0,255);
    a.female=b(9)&1;
    return a;
}

// Feed an animal needs per window beyond its plan's own: the ecosystem's planned upkeep,
// 1/256 J per window (64 at the plan, grows with the square of every body gene's distance).
inline I upkeep(const Animal& a,const ecosystem::Planet& planet) {
    auto p=planet; p.planned=true;
    return ecosystem::traits(a.genes,p).upkeep_u;
}

// Young per pair and season: 1..4 from the fecundity gene.
inline int litter(const Animal& mother) { return 1+mother.genes[ecosystem::fecundity]*4/256; }

struct Goal {
    std::array<int,geneCount> weight{};   // per gene: + selects up, - down, 0 ignores
    int temper=0;                          // weight on calmness
    int keepPermille=300;                  // share of adults kept as parents
    int cap=64;                            // most animals the stock keeps per species
};

struct Report {
    int species=0, generation=0;
    I adults=0, parents=0, young=0;
    std::array<I,geneCount+1> mean{}, chosen{}, next{};   // genes then temper, x1000
    // Selection differential S on what the breeder sees and response R in the young's
    // breeding values, x1000.
    I differential=0, response=0;
    std::string json() const;
};

class Stock {
public:
    explicit Stock(std::uint64_t seed=1) : seed_(seed) {}

    const std::vector<Animal>& animals() const { return animals_; }
    const Animal* find(std::uint64_t id) const {
        for (const auto& a:animals_) if (a.id==id) return &a;
        return nullptr;
    }
    void add(const Animal& a) { animals_.push_back(a); }
    void remove(std::uint64_t id) {
        animals_.erase(std::remove_if(animals_.begin(),animals_.end(),[&](const Animal& a){ return a.id==id; }),animals_.end());
    }
    int count(int species) const { int n=0; for (const auto& a:animals_) n+=a.species==species; return n; }

    // One child of two parents of the same species and opposite sex.
    Animal breed(const Animal& mother,const Animal& father) {
        if (mother.species!=father.species || mother.female==father.female)
            throw std::invalid_argument("husbandry: parents must be one species and opposite sexes");
        const Animal& m=mother.female ? mother : father;
        const Animal& f=mother.female ? father : mother;
        Animal c;
        c.species=m.species;
        c.mother=m.id; c.father=f.id;
        c.generation=std::max(m.generation,f.generation)+1;
        c.id=detail::mix(seed_^detail::mix(m.id*31+f.id)^std::uint64_t(++births_)*0x2545f4914f6cdd1dULL)|1;
        const detail::Bytes b{detail::mix(c.id^seed_)};
        // Mid-parent plus segregation: half the parents' difference, at least 6, either way.
        auto inherit=[&](int x,int y,int i) {
            const int mid=(x+y)/2, spread=std::max(6,std::abs(x-y)/2);
            return std::clamp(mid+b(i)%(2*spread+1)-spread,0,255);
        };
        for (int k=0;k<geneCount;++k) c.genes[k]=inherit(m.genes[k],f.genes[k],k);
        c.temper=inherit(m.temper,f.temper,geneCount);
        // Domestication syndrome: calm parents push pattern and litters up, sense organs down.
        const int calm=std::max(0,(m.temper+f.temper)/2-wildTemper);
        if (calm>0) {
            using namespace ecosystem;
            c.genes[pattern]=std::min(255,c.genes[pattern]+(calm+b(20)%32)/32);
            c.genes[fecundity]=std::min(255,c.genes[fecundity]+(calm+b(21)%64)/64);
            c.genes[sensors]=std::max(0,c.genes[sensors]-(calm+b(22)%64)/64);
        }
        // The ecosystem's mutation on top (48/256 per gene, -16..+16).
        const detail::Bytes mb{detail::mix(c.id*7+11)};
        c.genes=ecosystem::mutate(c.genes,[&](int i){ return mb(i); });
        c.female=b(23)&1;
        return c;
    }

    // Breeding value of an animal under a goal: its genes, what it passes on.
    static I score(const Animal& a,const Goal& g) {
        I s=I(a.temper)*g.temper;
        for (int k=0;k<geneCount;++k) s+=I(a.genes[k])*g.weight[k];
        return s;
    }
    // What the breeder sees: the breeding value plus the animal's own environment (food, luck,
    // its mother's milk), -12..+12 per trait, seeded by the animal. Selection acts on this,
    // so only part of the chosen advantage is inherited (h² below 1).
    static I phenotype(const Animal& a,const Goal& g) {
        I s=score(a,g);
        for (int k=0;k<=geneCount;++k) {
            const I w=k<geneCount ? g.weight[k] : g.temper;
            if (w) s+=w*(I(detail::mix(a.id*13+std::uint64_t(k))%25)-12);
        }
        return s;
    }

    // One breeding season of a species under a goal: the best keepPermille of the adults become
    // parents (at least one of each sex), pairs in rank order raise their litters, and the young
    // replace the generation. Animals of other species are untouched.
    Report season(int species,const Goal& goal) {
        Report r;
        r.species=species;
        std::vector<Animal> adults, rest;
        for (auto& a:animals_) (a.species==species ? adults : rest).push_back(a);
        r.adults=I(adults.size());
        if (adults.empty()) return r;
        // Stable rank: score, then id.
        std::sort(adults.begin(),adults.end(),[&](const Animal& a,const Animal& b) {
            const I sa=phenotype(a,goal), sb=phenotype(b,goal);
            return sa!=sb ? sa>sb : a.id<b.id;
        });
        auto meanOf=[&](const std::vector<Animal>& v,std::array<I,geneCount+1>& out) {
            out={};
            if (v.empty()) return;
            for (const auto& a:v) { for (int k=0;k<geneCount;++k) out[k]+=a.genes[k]; out[geneCount]+=a.temper; }
            for (auto& x:out) x=x*1000/I(v.size());
        };
        auto meanScore=[&](const std::vector<Animal>& v,bool seen) {
            I s=0; for (const auto& a:v) s+=seen ? phenotype(a,goal) : score(a,goal);
            return v.empty() ? 0 : s*1000/I(v.size());
        };
        meanOf(adults,r.mean);
        const I keep=std::max<I>(2,(r.adults*goal.keepPermille+999)/1000);
        std::vector<const Animal*> females, males;
        for (const auto& a:adults) {
            auto& v=a.female ? females : males;
            if (I(females.size()+males.size())<keep || v.empty()) v.push_back(&a);
        }
        std::vector<Animal> chosen;
        for (auto* a:females) chosen.push_back(*a);
        for (auto* a:males) chosen.push_back(*a);
        r.parents=I(chosen.size());
        meanOf(chosen,r.chosen);
        r.differential=meanScore(chosen,true)-meanScore(adults,true);
        std::vector<Animal> young;
        if (!females.empty() && !males.empty()) {
            // Each female with the male of her rank (males cycle when fewer); repeat the round
            // until the cap is reached or a round adds nobody.
            for (int round=0;round<8 && int(young.size())<goal.cap;++round) {
                const std::size_t before=young.size();
                for (std::size_t i=0;i<females.size() && int(young.size())<goal.cap;++i) {
                    const Animal& m=*females[i];
                    const Animal& f=*males[(i+std::size_t(round))%males.size()];
                    for (int c=litter(m);c>0 && int(young.size())<goal.cap;--c) young.push_back(breed(m,f));
                }
                if (young.size()==before || int(young.size())>=int(adults.size())*2) break;
            }
        }
        r.young=I(young.size());
        if (young.empty()) return r;   // no pair: the generation stays
        meanOf(young,r.next);
        r.response=meanScore(young,false)-meanScore(adults,false);
        r.generation=young.front().generation;
        animals_=std::move(rest);
        animals_.insert(animals_.end(),young.begin(),young.end());
        return r;
    }

    // Snapshot fields (Snapshot.h): births and animals; the seed comes from the world.
    template<class A> void io(A& a) {
        a("births",births_);
        a.list("animals",animals_,[](A& a,Animal& k) { a("id",k.id); a("species",k.species); a("genes",k.genes); a("temper",k.temper); a("female",k.female); a("generation",k.generation); a("mother",k.mother); a("father",k.father); });
    }

    // Whether read state can be used (Valid.h); species: how many the world has.
    bool valid(std::size_t species) const {
        return valid::all(animals_,[&](const Animal& k) { return valid::index(k.species,species) && k.temper>=0 && k.temper<=255 && k.generation>=0; });
    }

private:
    std::uint64_t seed_=1;
    std::uint64_t births_=0;
    std::vector<Animal> animals_;
};

inline std::string Report::json() const {
    auto arr=[](const std::array<I,geneCount+1>& v) {
        std::string s="{";
        for (int k=0;k<=geneCount;++k) {
            if (k) s+=",";
            s+=std::string("\"")+(k<geneCount ? ecosystem::geneNames[k] : "temper")+"\":"+ecosystem::plan::milli(v[k]);
        }
        return s+"}";
    };
    char head[192];
    std::snprintf(head,sizeof head,"{\"species\":%d,\"generation\":%d,\"adults\":%lld,\"parents\":%lld,\"young\":%lld,",
                  species,generation,(long long)adults,(long long)parents,(long long)young);
    return std::string(head)+"\"mean\":"+arr(mean)+",\"chosen\":"+arr(chosen)+",\"next\":"+arr(next)+
        ",\"differential\":"+ecosystem::plan::milli(differential)+",\"response\":"+ecosystem::plan::milli(response)+"}";
}

// ---------------------------------------------------------------- hunting in the wild

// Kills per gene line of one species, by the player.
struct Harvest {
    std::vector<I> kills;   // per line
    I total=0;
    void add(int line) {
        if (line<0) return;
        if (int(kills.size())<=line) kills.resize(std::size_t(line)+1,0);
        ++kills[std::size_t(line)]; ++total;
    }
};

// Share of each line in newly met herds, of 1024: a line loses share with its kills (each
// 32 kills halve it relative to an unhunted line). Equal weights when nothing was hunted.
inline std::vector<I> lineWeights(const Harvest& h,int lines) {
    std::vector<I> w(std::size_t(std::max(lines,0)),1024);
    for (int i=0;i<lines && i<int(h.kills.size());++i) w[std::size_t(i)]=1024*32/(32+h.kills[std::size_t(i)]);
    return w;
}

// Flight distance of a hunted species, permille of the unhunted one: 1000 .. 2000, half way
// after 20 kills. A shy animal is the one that survives hunting.
inline I wariness(const Harvest& h) { return 1000+1000*h.total/(h.total+20); }

// Pick a line by weight from a hash (deterministic).
inline int pickLine(const std::vector<I>& w,std::uint64_t hash) {
    I sum=0;
    for (I x:w) sum+=x;
    if (sum<=0) return 0;
    I r=I(hash%std::uint64_t(sum));
    for (int i=0;i<int(w.size());++i) { if (r<w[std::size_t(i)]) return i; r-=w[std::size_t(i)]; }
    return int(w.size())-1;
}

} // namespace aiverse::genesis::husbandry
