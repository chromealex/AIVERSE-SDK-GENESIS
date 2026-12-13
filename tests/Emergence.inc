{
    const auto full=Real::fromInt(1);
    const auto zero=Real{};
    const Conditions supply{full*20,full,full,full*3/5,full,full,zero,0,420};
    auto dark=supply;
    dark.light=dark.internal=zero;
    auto depleted=supply;
    depleted.nutrients=zero;

    auto run=[&](Conditions c,int threshold=600,int mask=7) {
        Emergence state{};
        NicheEvents seen{};
        for (int tick=1;tick<=maxGenerations;++tick) {
            const auto prior=state;
            const auto events=advanceEmergence(state,c,tick,threshold,mask);
            CHECK(state.tick==tick);
            for (int i=0;i<nicheCount;++i) {
                const auto& site=state.sites[i];
                CHECK(site.energy>=zero && site.energy<=full);
                CHECK(site.resource>=zero && site.resource<=full);
                CHECK(fxAbs(site.progress+site.resource-full)<=Real::fromRatio(1,100000));
                CHECK(site.stage>=0 && site.stage<=3);
                CHECK((site.stage==3)==(site.bornAt>=0));
                if (seen[i] || !(mask&(1<<i))) CHECK(site==prior.sites[i]);
                CHECK(events[i]==(site.bornAt==tick));
                if (events[i]) {
                    CHECK(!seen[i] && site.progress>=Real::fromRatio(threshold,1000));
                    CHECK(site.sustained==6 && prior.sites[i].sustained==5);
                    seen[i]=true;
                }
                CHECK(seen[i]==(site.bornAt>=0));
            }
        }
        return state;
    };
    const auto all=run(supply);
    CHECK(all==run(supply));
    for (int i=0;i<nicheCount;++i) {
        CHECK(all.sites[i].bornAt>6 && all.sites[i].bornAt<=192);
        const auto solo=run(supply,600,1<<i);
        for (int j=0;j<nicheCount;++j)
            CHECK(solo.sites[j]==(i==j ? all.sites[j] : EmergenceSite{}));
    }
    const auto empty=Emergence{}.sites;
    CHECK(run(supply,600,0).sites==empty);
    CHECK(run(dark,450).sites==empty);
    CHECK(run(depleted,450).sites==empty);
    auto noCarbon=supply;
    noCarbon.carbonDioxidePpm=0;
    const auto gasFree=run(noCarbon);
    CHECK(gasFree.sites[0]==EmergenceSite{});
    CHECK(gasFree.sites[1]==all.sites[1] && gasFree.sites[2]==all.sites[2]);
    auto suspended=supply;
    suspended.water=zero;
    const auto cloudsOnly=run(suspended);
    CHECK(cloudsOnly.sites[0]==EmergenceSite{} && cloudsOnly.sites[1]==EmergenceSite{});
    CHECK(cloudsOnly.sites[2].bornAt>0);
    auto sheltered=supply;
    sheltered.light=zero;
    const auto isolated=run(sheltered,600,2);
    CHECK(sheltered.oxygenPpm==0 && isolated.sites[1].bornAt>0);
    CHECK(isolated.sites[0]==EmergenceSite{} && isolated.sites[2]==EmergenceSite{});

    // Change only the required progress. The most demanding hypothesis can
    // miss onset altogether despite a positive inflow and nonzero progress.
    auto marginal=supply;
    marginal.light=full/4;
    const auto low=run(marginal,450);
    const auto mid=run(marginal);
    const auto high=run(marginal,800);
    CHECK(low.sites[0].bornAt>0 && low.sites[0].bornAt<mid.sites[0].bornAt);
    CHECK(high.sites[0].bornAt==-1 && high.sites[0].stage==2);
    CHECK(high.sites[0].progress<Real::fromRatio(8,10));
    // Keep the sensitivity example in docs/emergence.md reproducible.
    CHECK(low.sites[0].bornAt==34 && mid.sites[0].bornAt==67);
    CHECK(fxAbs(high.sites[0].progress-Real::fromRatio(679,1000))<Real::fromRatio(1,1000));

    // Interrupt the last qualifying step. Energy loss and disassembly can
    // return this site all the way to its initial state before it recovers.
    Emergence state{};
    const auto first=all.sites[0].bornAt;
    for (int t=1;t<first;++t) CHECK(!advanceEmergence(state,supply,t)[0]);
    CHECK(state.sites[0].sustained==5 && state.sites[0].stage==2);
    auto paused=state;
    CHECK(!advanceEmergence(paused,supply,first,600,0)[0] && paused.sites==state.sites);
    CHECK(!advanceEmergence(paused,supply,first+1)[0] && paused.sites[0].sustained==1);
    auto changed=state;
    CHECK(!advanceEmergence(changed,supply,first,450)[0] && changed.sites[0].sustained==1);
    for (int t=first;t<first+80;++t) CHECK(!advanceEmergence(state,dark,t)[0]);
    CHECK(state.sites[0]==EmergenceSite{});
    for (int t=first+80;t<first+80+first;++t)
        CHECK(advanceEmergence(state,supply,t)[0]==(t==first+80+first-1));

    auto reject=[&](int tick,int threshold,int mask,Conditions c) {
        const auto before=state;
        try { advanceEmergence(state,c,tick,threshold,mask); }
        catch (const std::invalid_argument&) { return state==before; }
        return false;
    };
    CHECK(reject(state.tick,600,7,supply));
    CHECK(reject(state.tick+2,600,7,supply));
    CHECK(reject(state.tick+1,449,7,supply));
    CHECK(reject(state.tick+1,801,7,supply));
    CHECK(reject(state.tick+1,600,-1,supply));
    CHECK(reject(state.tick+1,600,8,supply));
    auto invalid=supply;
    invalid.nutrients=full*2;
    CHECK(reject(state.tick+1,600,7,invalid));
}
