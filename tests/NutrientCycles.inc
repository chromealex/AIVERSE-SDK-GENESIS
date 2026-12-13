{
    constexpr auto nIndex=6,sIndex=15;
    ElementAmounts amounts{};
    amounts[nIndex]=100000;
    amounts[sIndex]=1000;
    auto m=startElementCycle(amounts);
    auto n=startNutrientCycles(m);
    CHECK(n.limitationPermille==1000 && n.nitrogen.mineralMmol==100000 && n.sulfur.mineralMmol==1000);
    advanceElementCycle(m,{},{},{},1000000,1);
    const auto owner=m;
    advanceNutrientCycles(n,m,1000,0,6000);
    CHECK(m==owner && n.nitrogen.boundMmol==1000 && n.sulfur.boundMmol==60);
    CHECK(n.nitrogen.availablePermille==990 && n.limitationPermille==940);
    advanceElementCycle(m,{},{},{},0,2);
    advanceNutrientCycles(n,m,0,0,0);
    CHECK(n.nitrogen.detritusMmol==1000 && n.sulfur.detritusMmol==60);
    CHECK(!n.nitrogen.boundMmol && !n.sulfur.boundMmol && !n.nitrogen.recycledMmol);
    auto oxic=n,disabled=n,dry=n;
    advanceElementCycle(m,{},{},{},1000000,3);
    advanceNutrientCycles(n,m,1000,0,0,1000);
    advanceNutrientCycles(oxic,m,1000,10000,0,1000);
    advanceNutrientCycles(disabled,m,1000,10000,0,0);
    advanceNutrientCycles(dry,m,0,10000,0,1000);
    CHECK(n.nitrogen.recycledMmol==100 && oxic.nitrogen.recycledMmol==300);
    CHECK(n.sulfur.recycledMmol==6 && oxic.sulfur.recycledMmol==18);
    CHECK(!disabled.sulfur.recycledMmol && !dry.nitrogen.recycledMmol);

    auto invalid=[&](ElementCycle test,int w,int oxygen,int carbon,int rate) {
        auto check=n;
        try { advanceNutrientCycles(check,test,w,oxygen,carbon,rate); }
        catch (const std::invalid_argument&) { return n==check; }
        return false;
    };
    CHECK(invalid(m,500,0,10,500));
    ElementAmounts all{};
    all[nIndex]=all[sIndex]=1000;
    advanceElementCycle(m,all,{},{},1000000,4);
    CHECK(invalid(m,-1,0,0,500) && invalid(m,1001,0,0,500));
    CHECK(invalid(m,500,-1,0,500) && invalid(m,500,1000001,0,500));
    CHECK(invalid(m,500,0,-1,500) && invalid(m,500,0,3000001,500));
    CHECK(invalid(m,500,0,0,-1) && invalid(m,500,0,0,1001));
    auto bad=m;
    --bad.settled[sIndex];
    CHECK(invalid(bad,500,0,0,500));
    advanceNutrientCycles(n,m,1000,10000,3000000);
    CHECK(!n.limitationPermille && n.sulfur.depositedMmol==1000 && !n.nitrogen.detritusMmol);
    advanceElementCycle(m,{},all,{},1000000,5);
    advanceNutrientCycles(n,m,1000,10000,0);
    CHECK(n.limitationPermille==1000 && n.nitrogen.releasedMmol==100000);
    amounts[sIndex]=0;
    CHECK(startNutrientCycles(startElementCycle(amounts)).limitationPermille==0);
    amounts[nIndex]=0;
    amounts[sIndex]=1000;
    CHECK(startNutrientCycles(startElementCycle(amounts)).limitationPermille==0);

    amounts[nIndex]=amounts[sIndex]=10000000;
    auto cycle=startElementCycle(amounts);
    auto state=startNutrientCycles(cycle);
    auto replay=state;
    for (int tick=1;tick<=512;++tick) {
        ElementAmounts settling{},release{};
        settling[nIndex]=tick*31%1001;
        settling[sIndex]=tick*7%1001;
        release[nIndex]=tick*67%1001;
        release[sIndex]=tick*17%1001;
        const int water=tick*59%1001;
        advanceElementCycle(cycle,settling,release,{},1000*water,tick);
        for (auto v:{&state,&replay}) advanceNutrientCycles(*v,cycle,water,1000000,tick%2?3000000:0,1000);
        CHECK(state==replay && state.tick==tick);
        for (int index:{nIndex,sIndex}) {
            const auto& p=index==nIndex ? state.nitrogen : state.sulfur;
            CHECK(p.mineralMmol>=0 && p.boundMmol>=0 && p.detritusMmol>=0);
            CHECK(p.mineralMmol+p.boundMmol+p.detritusMmol==cycle.mobile[index]);
            CHECK(cycle.mobile[index]+p.depositedMmol==10000000);
            CHECK(p.settledMmol==cycle.settled[index] && p.releasedMmol==cycle.released[index]);
            CHECK(p.uptakeCarry>=0 && p.uptakeCarry<1000);
            CHECK(p.recyclingCarry>=0 && p.recyclingCarry<1000000000);
        }
    }
}
