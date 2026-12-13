{
    Biomass labels{}, labelsReplay{}, unfed{};
    FoodWeb feeding{};
    const std::array<int,6> groups{80,20,0,0,10,5};
    int carbon=0;
    for (int step=1;step<=512;++step) {
        feeding.tick=step;
        feeding.eatenBasalMilli=step<=4?5000:step*743%13000;
        feeding.eatenHerbivoreMilli=step<=4?1000:step*517%7000;
        auto sizes=groups;
        if (step>4) {
            sizes[2]=step%21;
            sizes[3]=step%11;
            if (step%13==0) sizes[4]=0;
            if (step%19==0) sizes[5]=0;
            if (step%71==0) sizes={};
        }
        const int fixation=step<=4?100:step*3%70;
        const int oxidation=step<=4?0:std::min(labels.detritusMmol,step%37);
        const int burial=step<=4?0:std::min(labels.detritusMmol-oxidation,step%11);
        const int returned=step<=4?0:step%9;
        carbon+=fixation+returned-oxidation-burial;
        const auto old=labels;
        for (auto v:{&labels,&labelsReplay})
            advanceBiomass(*v,step,carbon,fixation,oxidation,burial,returned,sizes,feeding,700);
        CHECK(labels==labelsReplay);
        const auto& live=labels.livingMmol;
        const int supply=old.detritusMmol+fixation+returned-oxidation-burial;
        CHECK(labels.uptakeMmol<=supply && labels.turnoverMmol>=0);
        CHECK(labels.grazedMmol<=old.livingMmol[0]+old.livingMmol[1]);
        CHECK(labels.huntedMmol<=old.livingMmol[4]);
        CHECK(labels.herbivoreGainMmol<=labels.grazedMmol && labels.predatorGainMmol<=labels.huntedMmol);
        CHECK(labels.detritusMmol==supply-labels.uptakeMmol+labels.turnoverMmol+
              labels.grazedMmol+labels.huntedMmol-labels.herbivoreGainMmol-labels.predatorGainMmol);
        CHECK(labels.detritusMmol>=0 && labels.detritusMmol+std::accumulate(live.begin(),live.end(),0)==carbon);
        for (int i=0;i<6;++i) CHECK(live[i]>=0 && live[i]<=4*sizes[i]);
        const int demand=4*(sizes[0]+sizes[1]);
        CHECK(labels.supportPermille==(demand?1000*(live[0]+live[1])/demand:0));
        if (step==1) CHECK(labels.uptakeMmol==70 && !labels.grazedMmol && !labels.huntedMmol);
        if (step==2) CHECK(labels.grazedMmol==20 && live[4]==14 && !live[5]);
        if (step==3) CHECK(labels.huntedMmol==4 && live[5]==2);
        if (step==4) CHECK(labels.detritusMmol==65 && labels.supportPermille==742);
        advanceBiomass(unfed,step,0,0,0,0,0,sizes,feeding,1000);
        CHECK(!unfed.detritusMmol && !unfed.supportPermille);
        for (int n:unfed.livingMmol) CHECK(n==0);
    }
    Biomass initial{};
    initial.detritusMmol=100;
    advanceBiomass(initial,1,100,0,0,0,0,groups,FoodWeb{},1000);
    CHECK(initial.detritusMmol==0 && initial.livingMmol[0]==80 && initial.livingMmol[1]==20);
    const auto committed=initial;
    // Neither living C nor a fresh fixation can cover an opening withdrawal.
    for (int burn:{0,1}) {
        bool rejected=false;
        try { advanceBiomass(initial,2,100,1,burn,1-burn,0,groups,FoodWeb{}); }
        catch (const std::logic_error&) { rejected=true; }
        CHECK(rejected && initial==committed);
    }
    bool mismatch=false;
    try { advanceBiomass(initial,2,99,0,0,0,0,groups,FoodWeb{}); }
    catch (const std::logic_error&) { mismatch=true; }
    CHECK(mismatch && initial==committed);
    advanceBiomass(initial,2,100,0,0,0,0,{},FoodWeb{});
    CHECK(initial.turnoverMmol==100 && initial.detritusMmol==100);
    advanceBiomass(initial,3,100,0,0,0,0,groups,FoodWeb{},0);
    CHECK(initial.detritusMmol==100 && initial.supportPermille==0);
    Biomass large{};
    large.detritusMmol=3000000;
    std::array<int,6> dense{};
    dense.fill(1000000);
    advanceBiomass(large,1,3000000,0,0,0,0,dense,FoodWeb{},1000);
    CHECK(large.livingMmol[0]==750000 && large.livingMmol[3]==750000 && !large.detritusMmol);
    FoodWeb rareFeed{};
    rareFeed.eatenBasalMilli=125;
    for (int t:{2,3}) {
        rareFeed.tick=t;
        advanceBiomass(large,t,3000000,0,0,0,0,dense,rareFeed,1000);
        CHECK(large.grazedMmol==t-2 && large.livingMmol[4]==t-2);
    }
}
