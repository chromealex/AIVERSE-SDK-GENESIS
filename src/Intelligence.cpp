#include "Intelligence.h"
#include "Cofactors.h"
#include <algorithm>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
constexpr int scale=1000000;
void validate(const EarthInputs& x) {
    for (int v:{x.interiorPermille,x.lightPermille,x.stressPermille,x.inventory[0],
                x.inventory[1],x.inventory[2],
                x.challengePermille,x.transmissionPermille})
        if (v<0 || v>1000) throw std::invalid_argument("Expected index 0..1000");
    if (x.pressurePa<0 || x.pressurePa>10000000 || x.temperatureC< -273 ||
        x.temperatureC>600 || (!x.pressurePa && x.oxygenPpm) ||
        x.photoCapacity<0 || x.photoCapacity>10000 ||
        x.chemicalCapacity<0 || x.chemicalCapacity>10000)
        throw std::invalid_argument("Invalid planetary or energy setting");
}

void first(int& time,bool condition,int tick) {
    if (time<0 && condition) time=tick;
}

// GPU-TWIN: exempt — five competing trait classes in a single offline guild.
void selectStrategies(Cognition& c,int challenge) {
    std::array<std::int64_t,5> weights{};
    std::int64_t sum=0;
    for (int i=0;i<5;++i) {
        // Activity helps with patchy resources. Each additional capability
        // has increasing maintenance cost. Savings benefit only planning types.
        const int advantage=challenge*c.support/5000;
        const int saved=i>=3 ? 40-c.culture.cost : 0;
        const int fitness=1000+i*advantage-12*i*i+saved;
        const auto w=std::int64_t(c.shares[i])*fitness;
        const auto moved=w/100;
        weights[i]+=w-2*moved;
        weights[std::max(0,i-1)]+=moved;
        weights[std::min(4,i+1)]+=moved;
        sum+=w;
    }
    int residue=scale;
    for (int i=0;i<5;++i) {
        c.shares[i]=int(weights[i]*scale/sum);
        residue-=c.shares[i];
    }
    *std::max_element(c.shares.begin(),c.shares.end())+=residue;
}

void consumers(Cognition& c,const EarthExperiment& e,const Redox& r,const Biochemistry& b) {
    const int tick=r.tick;
    for (int i=0;i<4;++i) first(c.firstLife,bioCount(b,i)>0,tick);
    first(c.firstOxygen,r.oxygenPpm>0,tick);
    // Only the water-based, oxygen-consuming route is under test here.
    // Utilization depends on partial pressure, not on the mixing ratio alone.
    const int pa=int(std::int64_t(e.input.pressurePa)*r.oxygenPpm/scale);
    const int food=std::min(1000,bioCount(b,0)+bioCount(b,1));
    const int capacity=std::min({food,e.liquid[0],r.aerobicJ/20,
                                 int(std::int64_t(pa)*1000/(pa+5000))});
    c.support=std::clamp(c.support+std::clamp(capacity-c.support,-70,25),0,1000);
    c.organization=std::clamp(c.organization+(c.support-350)/10,0,1000);
    if (!capacity || c.organization==0) {
        c.shares={};
        c.culture={};
        return;
    }
    if (c.shares==std::array<int,5>{}) {
        if (c.organization<1000) return;
        c.shares[0]=scale;
    }
    first(c.multicellular,true,tick);
    selectStrategies(c,e.input.challengePermille);
    const int active=scale-c.shares[0];
    const int learners=active-c.shares[1];
    const int planners=learners-c.shares[2];
    first(c.mobile,active>=200000,tick);
    first(c.learning,learners>=200000,tick);
    assessCulture(c.culture,planners,c.shares[4],e.input.transmissionPermille);
    first(c.planning,c.culture.steps>0,tick);
    first(c.cumulative,c.culture.streak>=3,tick);
}
} // namespace

Entity foundEarth(World& world,const EarthInputs& input) {
    validate(input);
    Redox box;
    const auto partition=allocate(input.elements,input.inventory,input.oxygenPpm,
                                  input.co2Stock,input.hydrogenStock,box);
    auto settings=input;
    for (int i=0;i<3;++i) settings.inventory[i]=partition.solventMmol[i]/1000;
    const int excess=270*input.interiorPermille;
    const auto id=world.create();
    const int initial=273150+input.temperatureC*1000+excess;
    world.add<EarthExperiment>(id,EarthExperiment{settings,excess,initial,
                                liquidInventory(initial,input.pressurePa,settings.inventory),partition});
    world.add<Redox>(id,box);
    world.add<Biochemistry>(id,Biochemistry{});
    world.add<Cognition>(id,Cognition{});
    return id;
}

// GPU-TWIN: exempt — one offline box and one cohort, no spatial field.
void advanceEarth(World& world,Entity id) {
    auto& e=world.get<EarthExperiment>(id);
    auto& box=world.get<Redox>(id);
    auto& bio=world.get<Biochemistry>(id);
    auto& c=world.get<Cognition>(id);
    const auto& x=e.input;
    if (box.tick>=maxGenerations) throw std::invalid_argument("Earth tick limit exceeded");
    const int tick=box.tick+1;
    e.heatMilliK-=(e.heatMilliK+23)/24;
    e.temperatureMilliK=273150+x.temperatureC*1000+e.heatMilliK;
    e.liquid=liquidInventory(e.temperatureMilliK,x.pressurePa,x.inventory);
    const int moisture=e.liquid[0];
    const auto& remaining=e.partition.residual;
    const auto metals=cofactors(remaining[elementIndex("Mg")],remaining[elementIndex("Fe")]);
    const int respiration=moisture ? std::min(1000,bio.photoActivity/3+c.support)*metals.aerobic/1000 : 0;
    const bool wet=e.liquid[0] || (x.alternatives && (e.liquid[1] || e.liquid[2]));
    advanceRedox(box,x.lightPermille,moisture ? bio.photoActivity : 0,respiration,
                 tick,x.photoCapacity,wet ? x.chemicalCapacity : 0);
    const int carbon=std::min(1000,box.carbonDioxide/10);
    const int solar=x.photoCapacity ? x.lightPermille : 0;
    BioInputs env{e.liquid,solar,std::min(1000,box.anaerobicJ*3/10),
                  std::min(1000,box.aerobicJ/99),box.oxygenPpm,carbon,
                  e.partition.nitrogen,e.partition.phosphorus,
                  1000-(1000-x.stressPermille)*e.partition.sulfur/1000,x.alternatives,metals.photo};
    advanceBiochemistry(bio,env,tick);
    consumers(c,e,box,bio);
    if (!conserved(e.partition,box)) throw std::logic_error("Element budget did not close");
}
} // namespace aiverse::genesis
