{
    auto rejected=[](auto operation) {
        try { operation(); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    auto earth=scenario("earth");
    const auto one=Real::fromInt(1);
    auto bounded=[&](const PlanetCycle& c,const Scenario& s) {
        const auto& h=c.conditions;
        for (auto v:{h.water,h.internal,h.light,h.nutrients,h.stress,h.clouds})
            CHECK(v>=Real{} && v<=one);
        CHECK(h.oxygenPpm>=0 && h.carbonDioxidePpm>=0);
        CHECK(h.oxygenPpm+h.carbonDioxidePpm+s.planet.argonPpm<=1000000);
        CHECK(c.oxygenLossCarry>=0 && c.oxygenLossCarry<1000);
        CHECK(c.carbonLossCarry>=0 && c.carbonLossCarry<1000);
    };
    auto ledger=[&](PlanetCycle& c,const Scenario& s,const LifeFlux& flux,int tick) {
        const auto before=c.conditions;
        const auto heat=c.heatExcess;
        advancePlanet(c,s,flux,tick);
        const auto& h=c.conditions;
        CHECK(c.tick==tick && c.heatExcess<=heat && c.heatExcess>=Real{});
        CHECK(c.fixedPpm<=before.carbonDioxidePpm && c.fixedPpm<=flux.fixationPpm);
        CHECK(c.respiredPpm<=before.oxygenPpm && c.respiredPpm<=flux.respirationPpm);
        CHECK(h.oxygenPpm==before.oxygenPpm+c.fixedPpm-c.respiredPpm-c.lostOxygenPpm);
        CHECK(h.carbonDioxidePpm==before.carbonDioxidePpm-c.fixedPpm+c.respiredPpm+
                                  c.releasedCarbonPpm-c.lostCarbonPpm);
        CHECK(c.consumed<=before.nutrients && c.consumed<=flux.consumed && c.recycled<=flux.recycled);
        bounded(c,s);
    };

    // An externally prescribed flux isolates the ledger from emergence rules.
    // The modern reference O2 in Planet must not seed the lifeless experiment.
    auto sterile=startCycle(earth,false,600,0);
    auto active=sterile, replay=sterile, trace=startCycle(earth,false,600,1);
    CHECK(sterile.conditions.oxygenPpm==0 && sterile.conditions.carbonDioxidePpm==420);
    CHECK(sterile.conditions.water==Real{} && sterile.conditions.temperature>Real::fromInt(100));
    int fixed=0, respired=0, escaped=0, released=0, weathered=0;
    for (int tick=1;tick<=maxGenerations;++tick) {
        const LifeFlux flux=tick<=48 ? LifeFlux{} : LifeFlux{Real::fromRatio(6,100),
                             Real::fromRatio(27,1000),15,7};
        ledger(active,earth,flux,tick);
        ledger(replay,earth,flux,tick);
        ledger(sterile,earth,{},tick);
        ledger(trace,earth,{},tick);
        CHECK(active.conditions==replay.conditions);
        CHECK(!sterile.conditions.oxygenPpm && !sterile.fixedPpm && !sterile.respiredPpm);
        if (tick<=48) CHECK(active.conditions==sterile.conditions);
        if (tick==49) {
            CHECK(active.fixedPpm==15 && !active.respiredPpm);
            CHECK(active.conditions.oxygenPpm==15);
            CHECK(active.conditions.nutrients<sterile.conditions.nutrients);
            CHECK(active.conditions.temperature<sterile.conditions.temperature);
        }
        fixed+=active.fixedPpm;
        respired+=active.respiredPpm;
        escaped+=active.lostOxygenPpm;
        released+=active.releasedCarbonPpm;
        weathered+=active.lostCarbonPpm;
    }
    CHECK(fixed>0 && respired>0 && escaped>0 && released>0 && weathered>0);
    CHECK(active.conditions.oxygenPpm==fixed-respired-escaped);
    CHECK(active.conditions.carbonDioxidePpm==420-fixed+respired+released-weathered);
    CHECK(!trace.conditions.oxygenPpm && sterile.conditions.water>Real{});
    CHECK(rejected([&]{advancePlanet(active,earth,{},maxGenerations+1);}));

    // The two independently selected pressure levels have no water reservoir,
    // free oxygen, or release of CO2 from an assumed solid surface.
    auto giant=earth;
    auto& p=giant.planet;
    p.wide=true;
    p.gravityMilliG=2528;
    p.temperatureC=-108;
    p.pressurePa=100000;
    p.fluxMicroEarth=37000;
    p.oxygenPpm=p.waterVaporPpm=p.carbonDioxidePpm=p.argonPpm=0;
    giant.climate.rainMm=giant.climate.oceanPermille=0;
    auto deep=giant;
    deep.planet.pressurePa=1000000;
    deep.planet.temperatureC=65;
    auto vacuum=giant;
    vacuum.planet.pressurePa=0;
    auto cold=startCycle(giant,true,600,0), warm=startCycle(deep,true,600,0);
    auto empty=startCycle(vacuum,false,600,0);
    for (int tick=1;tick<=maxGenerations;++tick) {
        ledger(cold,giant,{},tick);
        ledger(warm,deep,{},tick);
        ledger(empty,vacuum,{},tick);
        for (const auto* c:{&cold,&warm,&empty}) {
            CHECK(!c->conditions.oxygenPpm && !c->conditions.carbonDioxidePpm);
            CHECK(!c->releasedCarbonPpm && c->conditions.water==Real{});
        }
        CHECK(empty.conditions.clouds==Real{} && empty.conditions.nutrients==Real{});
        CHECK(cold.conditions.temperature<Real{} && warm.conditions.temperature>Real{});
        CHECK(warm.conditions.clouds>Real{} && warm.conditions.light<cold.conditions.light);
    }

    // A full dry mixture cannot receive more CO2 than losses have freed.
    auto full=earth;
    full.planet.wide=true;
    full.planet.argonPpm=999999;
    full.planet.oxygenPpm=0;
    full.planet.carbonDioxidePpm=1;
    auto edge=startCycle(full,false,1000,0);
    ledger(edge,full,{},1);
    CHECK(edge.releasedCarbonPpm==0 && edge.conditions.carbonDioxidePpm==1);
    auto dark=startCycle(giant,true,600,0);
    ledger(dark,giant,{Real::fromRatio(1,100),Real{},0,12},1);
    CHECK(!dark.respiredPpm && !dark.conditions.oxygenPpm && !dark.conditions.carbonDioxidePpm);

    // Opposite requests cannot spend newly formed gas on the same step.
    auto limited=startCycle(earth,false,0,3);
    const LifeFlux demand{one,Real{},1000,1000};
    ledger(limited,earth,demand,1);
    CHECK(limited.fixedPpm==420 && limited.respiredPpm==3 && !limited.releasedCarbonPpm);
    CHECK(limited.consumed==Real::fromRatio(350,1000));
    const auto before=limited.conditions;
    CHECK(rejected([&]{advancePlanet(limited,earth,{},1);}));
    CHECK(rejected([&]{advancePlanet(limited,earth,{},3);}));
    CHECK(rejected([&]{advancePlanet(limited,earth,{one,one,-1,0},2);}));
    CHECK(rejected([&]{advancePlanet(limited,earth,{one*2,one,0,0},2);}));
    CHECK(limited.tick==1 && limited.conditions==before);
    CHECK(rejected([&]{startCycle(earth,false,1001,0);}));
    CHECK(rejected([&]{startCycle(earth,false,600,1000000);}));
    CHECK(rejected([&]{startCycle(earth,false,600,-1);}));
}
