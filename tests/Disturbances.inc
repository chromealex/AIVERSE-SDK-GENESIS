{
    auto baseline=startDisturbances();
    auto replay=startDisturbances(42,500,500);
    auto impacts=startDisturbances(42,500,0);
    auto volcanoes=startDisturbances(42,0,500);
    auto quiet=startDisturbances(42,0,0);
    auto extreme=startDisturbances(2147483647,1000,1000);
    auto limited=startDisturbances();
    limited.phosphorusLimitMmol=0;
    limited.co2LimitMmol=3;
    limited.h2LimitMmol=2;
    auto other=startDisturbances(0);
    bool different=false;
    int residual=0, p=0, c=0, h=0;
    for (int tick=1;tick<=512;++tick) {
        const int activity=tick<=128 ? 1000 : tick<=256 ? 0 : 500;
        const int previous=baseline.impactorsPermille;
        for (auto* d:{&baseline,&replay,&impacts,&volcanoes,&quiet,&limited,&other})
            advanceDisturbances(*d,tick,activity);
        advanceDisturbances(extreme,tick,1000);
        CHECK(baseline.impactorsPermille<=previous && baseline.impactorsPermille>=0);
        CHECK(baseline.impactChancePpm==previous*100);
        CHECK(baseline.eruptionChancePpm==activity*60);
        if (!activity) CHECK(!baseline.eruptions);
        CHECK(limited.heatMilliK==baseline.heatMilliK && limited.dimmingPermille==baseline.dimmingPermille);
        CHECK(!limited.phosphorusMmol && limited.co2TotalMmol<=3 && limited.h2TotalMmol<=2);
        CHECK(!quiet.impactCount && !quiet.eruptionCount && !quiet.heatMilliK && !quiet.phosphorusMmol);
        CHECK(!impacts.eruptions && !impacts.co2Mmol && !impacts.h2Mmol && !volcanoes.impacts);
        CHECK(impacts.impacts==baseline.impacts && volcanoes.eruptions==baseline.eruptions);
        CHECK(impacts.heatMilliK+volcanoes.heatMilliK==baseline.heatMilliK);
        CHECK(impacts.phosphorusMmol+volcanoes.phosphorusMmol==baseline.phosphorusMmol);
        CHECK(baseline.heatMilliK==replay.heatMilliK && baseline.dimmingPermille==replay.dimmingPermille);
        CHECK(baseline.co2Mmol==replay.co2Mmol && baseline.h2Mmol==replay.h2Mmol);
        different|=other.heatMilliK!=baseline.heatMilliK;
        residual=residual/2+extreme.heatMilliK;
        CHECK(extreme.heatMilliK>=0 && extreme.heatMilliK<=25000 && residual<=50000);
        CHECK(extreme.dimmingPermille>=0 && extreme.dimmingPermille<=900);
        p+=extreme.phosphorusMmol;
        c+=extreme.co2Mmol;
        h+=extreme.h2Mmol;
        CHECK(p==extreme.phosphorusTotalMmol && c==extreme.co2TotalMmol && h==extreme.h2TotalMmol);
        CHECK(p<=100000 && c<=100000 && h<=100000);
    }
    CHECK(limited.co2TotalMmol==3 && limited.h2TotalMmol==2);
    CHECK(different && baseline.impactCount>0 && baseline.eruptionCount>0);
    auto rejected=[](auto operation) {
        try { operation(); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    CHECK(rejected([]{ startDisturbances(-1); }));
    CHECK(rejected([]{ startDisturbances(0,1001,500); }));
    CHECK(rejected([]{ startDisturbances(0,500,-1); }));
    CHECK(rejected([&]{ advanceDisturbances(baseline,513,1000); }));
    auto untouched=startDisturbances();
    CHECK(rejected([&]{ advanceDisturbances(untouched,2,1000); }));
    CHECK(rejected([&]{ advanceDisturbances(untouched,1,-1); }));
    for (auto limit:{&Disturbances::phosphorusLimitMmol,&Disturbances::co2LimitMmol,&Disturbances::h2LimitMmol}) {
        for (int bad:{-1,100001}) {
            untouched.*limit=bad;
            CHECK(rejected([&]{ advanceDisturbances(untouched,1,1000); }));
            untouched.*limit=100000;
        }
    }
    CHECK(untouched.tick==0 && untouched.impactStream.state()==startDisturbances().impactStream.state());
}
