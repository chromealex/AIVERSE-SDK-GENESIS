{
    const BioInputs ref{{1000,0,0},950,750,0,0,1000,1000,1000,100};
    auto trial=[](const BioInputs& x,int ticks=512) {
        Biochemistry state{};
        for (int tick=1;tick<=ticks;++tick) {
            advanceBiochemistry(state,x,tick);
            CHECK(state.photoActivity>=0 && state.photoActivity<=1000);
            CHECK(state.photoActivity<=bioCount(state,0));
            for (int i=0;i<4;++i) {
                const auto& l=state.lines[i];
                CHECK(l.progress>=0 && l.progress<=1000);
                CHECK(l.tolerance>=0 && l.tolerance<=1000);
                CHECK(l.toxicity>=0 && l.toxicity<=1000);
                CHECK(l.opportunity>=0 && l.opportunity<=1000);
                CHECK((bioCount(state,i)>0)==(l.bornAt>=0 && l.extinctAt<0));
            }
        }
        return state;
    };
    auto sterile=[&](const BioInputs& x) {
        const auto state=trial(x);
        CHECK(!state.photoActivity);
        for (int i=0;i<4;++i) CHECK(state.lines[i].bornAt<0 && !bioCount(state,i));
    };
    const auto both=trial(ref), replay=trial(ref);
    CHECK(both.lines==replay.lines && both.ecology.populations==replay.ecology.populations);
    CHECK(both.lines[1].bornAt>0 && both.lines[1].bornAt<both.lines[0].bornAt);
    CHECK(both.lines[1].bornAt==38 && both.lines[0].bornAt==51);
    CHECK(bioCount(both,0)==1327 && bioCount(both,1)==950 && both.photoActivity==700);
    CHECK(!bioCount(both,2) && !bioCount(both,3));
    auto dark=ref;
    dark.light=0;
    const auto noLight=trial(dark);
    CHECK(!noLight.photoActivity && !bioCount(noLight,0) && bioCount(noLight,1)>bioCount(both,1));
    CHECK(bioCount(noLight,1)==1126);
    auto noMg=ref;
    noMg.photoFactor=0;
    const auto deficientPhoto=trial(noMg);
    CHECK(!deficientPhoto.photoActivity && deficientPhoto.lines[0].bornAt<0);
    CHECK(bioCount(deficientPhoto,1)==bioCount(noLight,1));
    auto partialMg=ref;
    partialMg.photoFactor=500;
    const auto partialPhoto=trial(partialMg);
    CHECK(partialPhoto.photoActivity>0 && partialPhoto.photoActivity<both.photoActivity);
    auto blackout=trial(ref,120);
    advanceBiochemistry(blackout,dark,121);
    CHECK(bioCount(blackout,0)>0 && !blackout.photoActivity);
    auto photo=ref;
    photo.chemical=0;
    CHECK(bioCount(trial(photo),0)==1481);
    auto powerless=dark;
    powerless.chemical=0;
    powerless.oxygenPpm=210000;
    powerless.aerobic=1000;
    sterile(powerless);
    auto noOxygen=ref;
    noOxygen.aerobic=1000;
    CHECK(trial(noOxygen).lines==both.lines);
    auto exposed=ref;
    exposed.oxygenPpm=210000;
    auto aerobic=exposed;
    aerobic.aerobic=1000;
    CHECK(bioCount(trial(aerobic),0)>bioCount(trial(exposed),0));
    auto oxygenShift=trial(ref,120);
    const auto oldTolerance=oxygenShift.lines[1].tolerance;
    for (int tick=121;tick<=512;++tick) {
        advanceBiochemistry(oxygenShift,exposed,tick);
        CHECK(oxygenShift.lines[1].toxicity>oxygenShift.lines[0].toxicity);
    }
    CHECK(oxygenShift.lines[1].tolerance>oldTolerance);
    CHECK(oxygenShift.lines[1].extinctAt>121 && !bioCount(oxygenShift,1));
    CHECK(oxygenShift.lines[1].extinctAt==159 && bioCount(oxygenShift,0)==1136);

    auto dry=ref;
    dry.liquid={};
    sterile(dry);
    auto collapse=trial(ref,100);
    for (int tick=101;tick<=512;++tick) advanceBiochemistry(collapse,tick<300 ? dry : ref,tick);
    for (int i:{0,1}) CHECK(collapse.lines[i].extinctAt>100 && !bioCount(collapse,i));
    for (int i:{2,3}) {
        auto alternate=dry;
        alternate.liquid[i-1]=1000;
        sterile(alternate);
        alternate.alternatives=true;
        const auto enabled=trial(alternate);
        CHECK(!enabled.photoActivity);
        alternate.photoFactor=0;
        const auto unaltered=trial(alternate);
        CHECK(unaltered.lines==enabled.lines && unaltered.ecology.populations==enabled.ecology.populations);
        for (int j=0;j<4;++j) CHECK((bioCount(enabled,j)>0)==(i==j));
    }
    auto scarce=ref;
    scarce.phosphorus=500;
    CHECK(bioCount(trial(scarce),0)<bioCount(both,0));
    for (auto field:{&BioInputs::carbon,&BioInputs::nitrogen,&BioInputs::phosphorus}) {
        auto deficient=ref;
        deficient.liquid={1000,1000,1000};
        deficient.alternatives=true;
        deficient.*field=0;
        sterile(deficient);
    }
    for (int i=0;i<5;++i) {
        auto invalid=ref;
        if (i==0) invalid.liquid[2]=-1;
        if (i==1) invalid.oxygenPpm=1000001;
        if (i==2) invalid.stress=1001;
        if (i==4) invalid.photoFactor=-1;
        Biochemistry state{};
        bool caught=false;
        try { advanceBiochemistry(state,invalid,i==3 ? 2 : 1); }
        catch (const std::invalid_argument&) { caught=true; }
        CHECK(caught && !state.ecology.initialized && state.lines==Biochemistry{}.lines);
    }
}
