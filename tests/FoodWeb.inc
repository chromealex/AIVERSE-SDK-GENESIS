{
    namespace eco=lib::mechanics;
    auto step=[](FoodWeb& w,eco::EcologyState& e,int defense=0,int herb=300,int pred=300,int water=1000) {
        eco::EcologyDefs defs;
        defs.periodTicks=1;
        for (int i=1;i<=4;++i) defs.species[i].id=i;
        for (int i=1;i<=64;++i) defs.regions[i].id=i;
        std::array<int,64> wet{};
        wet[0]=water;
        const int before=1000*(w.herbivores+w.predators)+w.consumerCarryMilli;
        prepareFoodWeb(w,defs,e,wet,w.tick+1,herb,pred,defense,1000);
        for (int id:{5,6}) CHECK(!defs.species[id].growthMilli && !defs.species[id].migrateMilli);
        Random unused;
        const auto report=eco::stepEcology(defs,e,w.tick-1,{},unused);
        CHECK(report);
        finishFoodWeb(w,*report,e);
        CHECK(w.herbivores==eco::ecologyCount(e,1,5) && w.predators==eco::ecologyCount(e,1,6));
        CHECK(w.herbivoresByRegion[0]==w.herbivores && w.predatorsByRegion[0]==w.predators);
        const int after=1000*(w.herbivores+w.predators)+w.consumerCarryMilli;
        CHECK(after-before==1000*(w.foundedHerbivores-w.lostHerbivores-w.lostPredators)
              -w.droppedCarryMilli+w.birthsMilli-w.deathsMilli-w.eatenHerbivoreMilli+w.clampedMilli);
        CHECK(w.birthsMilli<=(w.eatenBasalMilli+w.eatenHerbivoreMilli)*350/1000);
        CHECK(w.clampedMilli>=0 && w.pressurePermille>=0 && w.pressurePermille<=1000);
    };
    FoodWeb web, defended, none, insufficient;
    eco::EcologyState e,empty,small;
    small.populations[{1,1}]={7,0};
    step(insufficient,small);
    CHECK(!insufficient.herbivores && !insufficient.foundedHerbivores);
    step(none,empty);
    CHECK(!none.herbivores && !none.predators && !none.birthsMilli);
    e.populations[{1,1}]={40,0};
    e.populations[{1,2}]={30,0};
    auto protectedState=e;
    step(web,e);
    step(defended,protectedState,1000);
    CHECK(web.foundedHerbivores==1 && web.firstHerbivore==1 && web.firstPredator<0);
    CHECK(web.eatenBasalMilli>defended.eatenBasalMilli && web.pressurePermille>defended.pressurePermille);
    CHECK(web.pressurePermille==web.eatenBasalMilli/69);
    for (int i=0;i<20 && !web.predators;++i) step(web,e);
    CHECK(web.predators>0 && web.firstPredator==web.tick && web.foundedPredators==1);
    CHECK(web.eatenHerbivoreMilli>0 && web.birthsMilli>0);
    // If starvation coincides with complete predation, Ecology floors the
    // consumer count at zero, without losing the fractional part of its delta.
    FoodWeb crowded;
    eco::EcologyState excess;
    crowded.herbivores=1;
    crowded.predators=20;
    excess.populations[{1,5}]={1,0};
    excess.populations[{1,6}]={20,0};
    step(crowded,excess);
    CHECK(!crowded.herbivores && crowded.eatenHerbivoreMilli==1000);
    CHECK(crowded.clampedMilli==1000);
    auto starving=web;
    auto starved=e;
    step(starving,starved,0,0,0);
    CHECK(!starving.birthsMilli && !starving.eatenBasalMilli && !starving.eatenHerbivoreMilli);
    CHECK(starving.deathsMilli==300*(web.herbivores+web.predators));
    const auto prior=web;
    step(web,e,0,300,300,0);
    CHECK(web.lostHerbivores==prior.herbivores && web.lostPredators==prior.predators);
    CHECK(web.droppedCarryMilli==prior.consumerCarryMilli && !web.herbivores && !web.predators);
    step(web,e);
    CHECK(!web.foundedHerbivores && !web.foundedPredators && !web.birthsMilli);
}
