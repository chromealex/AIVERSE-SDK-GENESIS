{
    auto ratio=[](int n){ return Real::fromRatio(n,1000); };
    const Conditions bright{Real::fromInt(15),ratio(900),ratio(900),ratio(1000),{},
                            ratio(700),ratio(200),0,420};
    auto trial=[&](Conditions c,NicheEvents start) {
        Alternatives life{};
        CHECK(advanceAlternatives(life,c,{},1)==LifeFlux{});
        CHECK(alternativeCount(life,0)==0);
        for (int tick=2;tick<=193;++tick) {
            const auto flux=advanceAlternatives(life,c,tick==2 ? start : NicheEvents{},tick);
            CHECK(flux.consumed<=c.nutrients && flux.recycled<=flux.consumed);
            CHECK(flux.recycled>=Real{} && flux.respirationPpm==0);
            if (!start[0] || !c.carbonDioxidePpm || c.water==Real{} || c.light==Real{})
                CHECK(!flux.fixationPpm);
            for (int i=0;i<nicheCount;++i) {
                const auto& line=life.lines[i];
                CHECK(line.investment>=Real{} && line.investment<=Real::fromInt(1));
                if (!start[i]) {
                    CHECK(line.extinctAt==-1 && !alternativeCount(life,i));
                    continue;
                }
                Real sum{};
                for (auto share:line.shares) {
                    CHECK(share>=Real{} && share<=Real::fromInt(1));
                    sum+=share;
                }
                CHECK(sum>=Real::fromRatio(999999,1000000) && sum<=Real::fromRatio(1000001,1000000));
            }
        }
        return life;
    };
    constexpr NicheEvents photo{true,false,false}, chemo{false,true,false}, all{true,true,true};
    const auto lit=trial(bright,photo), repeated=trial(bright,photo), together=trial(bright,all);
    CHECK(lit.lines==repeated.lines && lit.ecology.populations==repeated.ecology.populations);
    CHECK(alternativeCount(together,1)>0 && alternativeCount(together,0)<alternativeCount(lit,0));
    auto dim=bright;
    dim.light=ratio(300);
    const auto shaded=trial(dim,photo);
    CHECK(alternativeCount(shaded,0)>0 && alternativeCount(shaded,0)<alternativeCount(lit,0));
    CHECK(shaded.lines[0].investment<lit.lines[0].investment);
    auto dark=bright;
    dark.light={};
    const auto thermal=trial(dark,all);
    CHECK(alternativeCount(thermal,1)>0 && !alternativeCount(thermal,0));
    dark.internal={};
    CHECK(!alternativeCount(trial(dark,chemo),1));
    auto exhausted=bright;
    exhausted.nutrients={};
    const auto depleted=trial(exhausted,all);
    for (int i=0;i<nicheCount;++i) CHECK(!alternativeCount(depleted,i));
    auto noCarbon=bright;
    noCarbon.carbonDioxidePpm=0;
    CHECK(nicheEnergy(noCarbon,0)==Real{});
    CHECK(!alternativeCount(trial(noCarbon,photo),0));
    auto littleCarbon=bright;
    littleCarbon.carbonDioxidePpm=50;
    CHECK(nicheEnergy(littleCarbon,0)>Real{} && nicheEnergy(littleCarbon,0)<nicheEnergy(bright,0));

    // Neither alternative changes either gas even with ample free oxygen.
    auto oxygenated=bright;
    oxygenated.clouds=ratio(950);
    oxygenated.water=ratio(500);
    oxygenated.oxygenPpm=210000;
    auto anoxic=oxygenated;
    anoxic.oxygenPpm=0;
    for (auto isolated:{chemo,NicheEvents{false,false,true}}) {
        Alternatives oxygenState{}, bareState{};
        for (int tick=1;tick<=192;++tick) {
            const auto start=tick==1 ? isolated : NicheEvents{};
            auto flux=advanceAlternatives(oxygenState,oxygenated,start,tick);
            CHECK(flux==advanceAlternatives(bareState,anoxic,start,tick));
            CHECK(!flux.fixationPpm && !flux.respirationPpm);
        }
        CHECK(alternativeCount(oxygenState,isolated[1] ? 1 : 2)>0);
        CHECK(oxygenState.lines==bareState.lines &&
              oxygenState.ecology.populations==bareState.ecology.populations);
    }
    auto cloud=bright;
    cloud.water={};
    cloud.clouds=ratio(800);
    cloud.light=ratio(40);
    cloud.internal=ratio(180);
    cloud.temperature=Real::fromInt(-108);
    CHECK(nicheEnergy(cloud,1)==Real{});
    const auto airborne=trial(cloud,all);
    CHECK(alternativeCount(airborne,2)>0 && !alternativeCount(airborne,0));
    auto vacuum=bright;
    vacuum.water={};
    Alternatives lost{};
    for (int tick=1;tick<=192;++tick) {
        CHECK(advanceAlternatives(lost,vacuum,tick==1 ? all : NicheEvents{},tick)==LifeFlux{});
    }
    const auto frozen=lost.lines;
    for (int tick=193;tick<=maxGenerations;++tick)
        CHECK(advanceAlternatives(lost,bright,all,tick)==LifeFlux{});
    for (int i=0;i<nicheCount;++i) {
        CHECK(frozen[i].extinctAt>0 && frozen[i].extinctAt<=192);
        CHECK(!alternativeCount(lost,i) && lost.lines[i]==frozen[i]);
    }

    // The planet only receives the preceding tick's exchange. With no initial
    // oxygen, neither niche without phototrophs can raise the oxygen stock.
    auto oxygenTrial=[&](bool layer,NicheEvents start,int surviving) {
        auto scenarioInput=scenario("earth");
        if (layer) {
            scenarioInput.planet.wide=true;
            scenarioInput.planet.temperatureC=-108;
            scenarioInput.planet.fluxMicroEarth=40000;
        }
        auto cycle=startCycle(scenarioInput,layer,600,0);
        Alternatives life{};
        LifeFlux previous{};
        bool respired=false;
        for (int tick=1;tick<=192;++tick) {
            advancePlanet(cycle,scenarioInput,previous,tick);
            const auto& c=cycle.conditions;
            CHECK(cycle.fixedPpm==previous.fixationPpm && cycle.respiredPpm==previous.respirationPpm);
            CHECK(cycle.consumed==previous.consumed && cycle.recycled==previous.recycled);
            previous=advanceAlternatives(life,c,tick==48 ? start : NicheEvents{},tick);
            if (!start[0]) CHECK(!c.oxygenPpm && !previous.fixationPpm);
            if (tick<=48) CHECK(!c.oxygenPpm);
            if (previous.respirationPpm>0) respired=true;
        }
        CHECK(alternativeCount(life,surviving)>0);
        CHECK(respired==start[0]);
        return cycle.conditions.oxygenPpm;
    };
    CHECK(!oxygenTrial(false,chemo,1));
    CHECK(!oxygenTrial(true,{false,false,true},2));
    CHECK(oxygenTrial(false,photo,0)>0);

    auto rejects=[](auto operation) {
        try { operation(); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    Alternatives fresh{};
    CHECK(rejects([&]{advanceAlternatives(fresh,bright,all,2);}));
    CHECK(rejects([&]{nicheEnergy(bright,nicheCount);}));
    CHECK(rejects([&]{alternativeCount(fresh,-1);}));
    auto invalid=bright;
    invalid.nutrients=Real::fromInt(2);
    CHECK(rejects([&]{advanceAlternatives(fresh,invalid,all,1);}));
    CHECK(!fresh.ecology.initialized && fresh.ecology.populations.empty());
    advanceAlternatives(fresh,bright,all,1);
    CHECK(rejects([&]{advanceAlternatives(fresh,bright,all,1);}));
}
