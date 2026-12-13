{
    // Same finite carbon and hydrogen stocks. Each request uses only the
    // preceding mixture, then actual Redox work drives the next support.
    auto series=[](int oxygen,int pressure,int variation) {
        Respiration s;
        auto box=startRedox(oxygen,400000,60000,100000);
        for (int tick=1;tick<=512;++tick) {
            const int request=300*s.demandPermille/1000;
            const auto prior=box;
            advanceRedox(box,0,0,request,tick);
            const auto closed=box;
            advanceRespiration(s,tick,1000,box.oxygenPpm,pressure,box.carbon,
                               box.anaerobicJ,box.aerobicJ,variation);
            CHECK(box==closed && redoxElements(box)==box.initialElements);
            CHECK(redoxPotentialJ(box)+box.workTotalJ+box.dissipatedTotalJ==box.initialPotentialJ);
            CHECK(box.oxidized==prior.carbon-box.carbon && box.oxidized==prior.oxygenPpm-box.oxygenPpm);
            CHECK(box.oxidized<=250*request/1000 && box.aerobicJ==394*box.oxidized);
            CHECK(s.oxygenPa==1LL*pressure*box.oxygenPpm/1000000);
            CHECK(s.supportPermille>=0 && s.supportPermille<=1000);
            CHECK(s.demandPermille>=0 && s.demandPermille<=s.availabilityPermille);
            CHECK(s.demandPermille<=s.carbonPermille);
            CHECK(s.sharesPpm[0]+s.sharesPpm[1]+s.sharesPpm[2]==1000000);
            for (int i=0;i<3;++i) CHECK(s.sharesPpm[i]>=0 && s.fitnessPermille[i]>0);
            if (tick==1) CHECK(s.sharesPpm[0]==1000000 && !s.demandPermille && !s.supportPermille);
            if (tick==2) CHECK(s.sharesPpm[1]==10*variation && !s.sharesPpm[2]);
            if (!oxygen || !variation) CHECK(!s.demandPermille && !box.aerobicJ);
        }
        return s;
    };
    const auto anoxic=series(0,100000,500);
    const auto thin=series(200000,1000,500);
    const auto dense=series(200000,100000,500);
    const auto fixed=series(200000,100000,0);
    CHECK(series(200000,100000,500)==dense);
    CHECK(anoxic.firstAerobicWork==-1 && !anoxic.toxicityPermille && anoxic.supportPermille==247);
    CHECK(anoxic.sharesPpm[0]==948364 && anoxic.fitnessPermille[0]>anoxic.fitnessPermille[1]);
    CHECK(thin.firstAerobicWork==36 && thin.sharesPpm[1]==693416);
    CHECK(dense.firstAerobicWork==6 && dense.sharesPpm[2]==957971);
    CHECK(thin.demandPermille==73 && dense.demandPermille==926);
    CHECK(thin.supportPermille==210 && dense.supportPermille==993);
    CHECK(dense.toxicityPermille>thin.toxicityPermille && dense.fitnessPermille[0]<thin.fitnessPermille[0]);
    CHECK(fixed.sharesPpm[0]==1000000 && fixed.firstAerobicWork==-1);

    Respiration limited;
    advanceRespiration(limited,1,1,1000000,10000000,3000000,1310000,98500,1000);
    CHECK(limited.oxygenPa==10000000 && limited.chemicalPermille==1000 && limited.aerobicPermille==1000);
    advanceRespiration(limited,2,1,200000,100000,100000,0,0);
    CHECK(limited.demandPermille>0 && !limited.supportPermille);
    advanceRespiration(limited,3,1,200000,100000,0,0,0);
    CHECK(!limited.carbonPermille && !limited.demandPermille && !limited.supportPermille);
    advanceRespiration(limited,4,0,0,0,0,0,0);
    for (int share:limited.sharesPpm) CHECK(!share);
    CHECK(!limited.demandPermille && !limited.supportPermille);
    advanceRespiration(limited,5,1,0,100000,100000,2620,0);
    CHECK(limited.sharesPpm[0]==1000000);
    auto invalid=[&](int t,int n,int o,int p,int c,int a,int b,int v) {
        const auto prior=limited;
        try { advanceRespiration(limited,t,n,o,p,c,a,b,v); }
        catch (const std::invalid_argument&) { return prior==limited; }
        return false;
    };
    CHECK(invalid(5,1,0,1,1,1,1,0));
    CHECK(invalid(6,-1,0,1,1,1,1,0));
    CHECK(invalid(6,1,1000001,1,1,1,1,0));
    CHECK(invalid(6,1,0,10000001,1,1,1,0));
    CHECK(invalid(6,1,0,1,3000001,1,1,0));
    CHECK(invalid(6,1,0,1,1,-1,1,0));
    CHECK(invalid(6,1,0,1,1,1,-1,0));
    CHECK(invalid(6,1,0,1,1,1,1,1001));
}
