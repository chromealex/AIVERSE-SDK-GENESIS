{
    Multicellularity sparse{}, noWater{}, noEnergy{}, noChallenge{}, noGain{};
    Multicellularity simple{}, rich{}, strict{}, reversible{}, repeated{}, highBasal{};
    auto sharesClose=[](const Multicellularity& s) {
        const auto& p=s.sharesPpm;
        return p[0]>=0 && p[1]>=0 && p[2]>=0 && p[0]+p[1]+p[2]==1000000 &&
               s.supportPermille==p[2]/1000;
    };
    for (int step=1;step<=512;++step) {
        advanceMulticellularity(sparse,step,80,1000,1000,1000,900);
        advanceMulticellularity(noWater,step,1000,0,1000,1000,900);
        advanceMulticellularity(noEnergy,step,1000,1000,0,0,900);
        advanceMulticellularity(noChallenge,step,1000,1000,1000,1000,0);
        advanceMulticellularity(noGain,step,1000,1000,1000,1000,900,0);
        advanceMulticellularity(simple,step,1000,1000,700,0,900);
        advanceMulticellularity(highBasal,step,1000,1000,1000,0,900);
        advanceMulticellularity(rich,step,1000,1000,700,400,900);
        advanceMulticellularity(repeated,step,1000,1000,700,400,900,1000);
        advanceMulticellularity(strict,step,step<=100?0:1000,1000,700,400,900);
        advanceMulticellularity(reversible,step,1000,1000,700,400,900,step<=200?1000:0);
        CHECK(rich==repeated);
        for (auto s:{&sparse,&noWater,&noEnergy,&noChallenge,&noGain,&simple,&highBasal,&rich,&reversible})
            CHECK(sharesClose(*s));
        if (step<=100) {
            CHECK(strict.sharesPpm[0]+strict.sharesPpm[1]+strict.sharesPpm[2]==0);
            CHECK(strict.supportPermille==0 && strict.firstColony==-1);
        } else CHECK(sharesClose(strict));
        if (step==1) CHECK(rich.sharesPpm[0]==1000000);
        if (step==2) CHECK(rich.sharesPpm[1]>0 && rich.sharesPpm[2]==0);
        if (step==3) CHECK(rich.sharesPpm[2]>0);
        if (step==200) CHECK(reversible.supportPermille>800);
    }
    for (auto s:{&sparse,&noWater,&noEnergy,&noChallenge,&noGain}) {
        CHECK(s->firstColony==-1 && s->firstDifferentiation==-1);
        CHECK(s->sharesPpm[0]>900000);
    }
    CHECK(noEnergy.sharesPpm[0]==1000000 && noWater.sharesPpm[0]==1000000);
    CHECK(simple.firstColony==27 && simple.firstDifferentiation==-1 && simple.supportPermille==75);
    CHECK(highBasal.firstDifferentiation==75 && highBasal.sharesPpm[1]>highBasal.sharesPpm[2]);
    CHECK(rich.firstColony==27 && rich.firstDifferentiation==59 && rich.supportPermille==917);
    CHECK(strict.firstColony==rich.firstColony+100 && strict.firstDifferentiation==rich.firstDifferentiation+100);
    CHECK(reversible.firstDifferentiation==rich.firstDifferentiation);
    CHECK(reversible.sharesPpm[0]>900000 && reversible.supportPermille<10);

    Multicellularity resetTraits{};
    for (int step=1;step<=100;++step) advanceMulticellularity(resetTraits,step,1000,1000,700,400,900);
    advanceMulticellularity(resetTraits,101,0,1000,700,400,900);
    CHECK(resetTraits.firstColony==27 && resetTraits.firstDifferentiation==59);
    CHECK(resetTraits.supportPermille==0 && resetTraits.sharesPpm[2]==0);
    CHECK(resetTraits.sharesPpm[0]==0 && resetTraits.sharesPpm[1]==0);
    advanceMulticellularity(resetTraits,102,1000,1000,700,400,900);
    CHECK(resetTraits.sharesPpm[0]==1000000 && resetTraits.supportPermille==0);
    const auto beforeTraits=resetTraits;
    bool badTrait=false;
    try { advanceMulticellularity(resetTraits,103,1000,1000,700,400,900,1001); }
    catch (const std::invalid_argument&) { badTrait=true; }
    CHECK(badTrait && beforeTraits==resetTraits);
    badTrait=false;
    try { advanceMulticellularity(resetTraits,102,1000,1000,700,400,900); }
    catch (const std::invalid_argument&) { badTrait=true; }
    CHECK(badTrait && beforeTraits==resetTraits);
}
