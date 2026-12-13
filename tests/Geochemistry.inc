{
    auto audit=[](Geochemistry& g,Redox& r,int water,int heat,int activity,
                  int weather=600,int burial=300,int recycling=800) {
        const auto old=g;
        const auto before=r;
        advanceGeochemistry(g,r,water,heat,activity,weather,burial,recycling);
        CHECK(g.tick==old.tick+1 && g.tick==r.tick);
        CHECK(phosphorusConserved(g) && g.totalPMmol==old.totalPMmol);
        CHECK(g.phosphorusPermille==std::min(1000,g.dissolvedPMmol));
        CHECK(g.weatheredPMmol<=old.rockPMmol && g.uptakePMmol<=old.dissolvedPMmol);
        CHECK(g.recycledPMmol+g.buriedPMmol<=old.organicPMmol && g.upliftPMmol<=old.sedimentPMmol);
        CHECK(g.rockPMmol-old.rockPMmol==g.upliftPMmol-g.weatheredPMmol);
        CHECK(g.dissolvedPMmol-old.dissolvedPMmol==g.weatheredPMmol+g.recycledPMmol-g.uptakePMmol);
        CHECK(g.organicPMmol-old.organicPMmol==g.uptakePMmol-g.recycledPMmol-g.buriedPMmol);
        CHECK(g.sedimentPMmol-old.sedimentPMmol==g.buriedPMmol-g.upliftPMmol);
        CHECK(g.weatheredCO2Mmol<=before.carbonDioxide && g.returnedCO2Mmol<=before.rockCO2Mmol);
        CHECK(g.buriedCMmol<=before.fixed && g.returnedCMmol<=before.buriedCMmol);
        CHECK(r.carbonDioxide-before.carbonDioxide==g.returnedCO2Mmol-g.weatheredCO2Mmol);
        CHECK(r.rockCO2Mmol-before.rockCO2Mmol==g.weatheredCO2Mmol-g.returnedCO2Mmol);
        CHECK(r.carbon-before.carbon==g.returnedCMmol-g.buriedCMmol);
        CHECK(r.buriedCMmol-before.buriedCMmol==g.buriedCMmol-g.returnedCMmol);
        CHECK(before.oxygenPpm==r.oxygenPpm && before.geologicalOxygenMmol==r.geologicalOxygenMmol);
        CHECK(redoxElements(r)==r.initialElements && redoxPotentialJ(r)==redoxPotentialJ(before));
        CHECK(redoxPotentialJ(r)+r.dissipatedTotalJ+r.workTotalJ==r.lightTotalJ+r.initialPotentialJ);
        for (auto v:g.carry) CHECK(v>=0 && v<1000000000);
    };

    auto g=startGeochemistry(1000);
    CHECK(g.rockPMmol==250 && g.dissolvedPMmol==750 && phosphorusConserved(g));
    auto r=startRedox();
    auto noReturn=g;
    auto trapped=r;
    auto noLife=g;
    auto lifeless=r;
    auto noRecycling=g;
    auto closed=r;
    int carbonateReturn=0, organicReturn=0, recycled=0, uplift=0;
    for (int tick=1;tick<=512;++tick) {
        for (auto* box:{&r,&trapped,&closed}) advanceRedox(*box,1000,650,500,tick);
        advanceRedox(lifeless,1000,0,0,tick);
        audit(g,r,1000,600,1000);
        audit(noReturn,trapped,1000,0,1000);
        audit(noLife,lifeless,1000,600,0);
        audit(noRecycling,closed,1000,600,1000,600,300,0);
        CHECK(!noLife.organicPMmol && !noLife.sedimentPMmol && !lifeless.buriedCMmol);
        CHECK(!noReturn.returnedCMmol && !noReturn.returnedCO2Mmol && !noReturn.upliftPMmol);
        CHECK(!noRecycling.recycledPMmol);
        if (tick==1) {
            CHECK(g.weatheredPMmol==4 && g.uptakePMmol==11 && !g.recycledPMmol && !g.buriedPMmol);
            CHECK(g.weatheredCO2Mmol==239 && g.buriedCMmol==195 && !g.returnedCO2Mmol);
        }
        carbonateReturn+=g.returnedCO2Mmol;
        organicReturn+=g.returnedCMmol;
        recycled+=g.recycledPMmol;
        uplift+=g.upliftPMmol;
    }
    CHECK(carbonateReturn>0 && organicReturn>0 && recycled>0 && uplift>0);
    CHECK(g.phosphorusPermille>noRecycling.phosphorusPermille);
    CHECK(g.phosphorusPermille<noLife.phosphorusPermille && r.buriedCMmol<trapped.buriedCMmol);

    CHECK(g.dissolvedPMmol==839 && noReturn.dissolvedPMmol==760);
    CHECK(noRecycling.dissolvedPMmol==110 && noLife.dissolvedPMmol==1000);
    CHECK(r.rockCO2Mmol==30798 && trapped.rockCO2Mmol==66922);
    CHECK(r.buriedCMmol==74626 && trapped.buriedCMmol==99840);

    for (int stock:{0,1,10000000}) {
        auto p=startGeochemistry(stock);
        auto b=startRedox(0,1000000,0);
        for (int tick=1;tick<=512;++tick) {
            advanceRedox(b,1000,1000,1000,tick,10000);
            audit(p,b,tick<=50 ? 0 : 1000,1000,1000,1000,1000,1000);
            if (tick<=50) CHECK(p.dissolvedPMmol==stock-stock/4 && !b.rockCO2Mmol && !b.buriedCMmol);
        }
    }
    auto rejected=[](auto operation) {
        try { operation(); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    CHECK(rejected([]{ startGeochemistry(-1); }));
    CHECK(rejected([]{ startGeochemistry(10000001); }));
    auto p=startGeochemistry(1);
    auto b=startRedox();
    CHECK(rejected([&]{ advanceGeochemistry(p,b,1000,1000,1000); }));
    advanceRedox(b,1000,1000,0,1);
    const auto original=b;
    CHECK(rejected([&]{ advanceGeochemistry(p,b,1000,1000,1000,0,1001,0); }));
    CHECK(p==startGeochemistry(1) && b==original);
    ++p.rockPMmol;
    CHECK(!phosphorusConserved(p));
    CHECK(rejected([&]{ advanceGeochemistry(p,b,1000,1000,1000); }));
}
