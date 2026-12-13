{
    auto audit=[](const Redox& b) {
        CHECK(redoxElements(b)==b.initialElements);
        CHECK(redoxPotentialJ(b)+b.dissipatedTotalJ+b.workTotalJ==b.initialPotentialJ+b.lightTotalJ);
        CHECK(b.lightJ==b.dissipatedJ+b.storedJ);
        CHECK(b.fixed>=0 && b.reduced>=0 && b.oxidized>=0);
        CHECK(b.oxygenPpm>=0 && b.oxygenPpm<=1000000);
    };
    auto dark=startRedox();
    for (int tick=1;tick<=maxGenerations;++tick) {
        advanceRedox(dark,0,1000,1000,tick);
        CHECK(dark.oxygenPpm==0 && !dark.lightJ && !dark.aerobicJ);
        CHECK(dark.anaerobicJ==(tick<=500 ? 2620 : 0));
        audit(dark);
    }
    CHECK(!dark.hydrogen && dark.methane==10000 && dark.water==20000);
    CHECK(dark.carbonDioxide==390000 && dark.workTotalJ==1310000);

    auto sunny=startRedox(0,1000,0);
    advanceRedox(sunny,1000,1000,1000,1);
    audit(sunny);
    CHECK(!sunny.carbonDioxide && sunny.oxygenPpm==1000 && sunny.carbon==1000);
    CHECK(sunny.storedJ==394000 && sunny.dissipatedJ==606000 && !sunny.aerobicJ);
    for (int tick=2;tick<=5;++tick) {
        advanceRedox(sunny,0,0,1000,tick);
        audit(sunny);
        CHECK(!sunny.lightJ && sunny.oxidized==250 && sunny.aerobicJ==98500);
    }
    CHECK(!sunny.carbon && !sunny.oxygenPpm && sunny.carbonDioxide==1000);
    CHECK(redoxPotentialJ(sunny)==sunny.initialPotentialJ);

    auto scarce=startRedox(0,5,80);
    advanceRedox(scarce,1000,1000,1000,1,20,20);
    CHECK(scarce.fixed==3 && scarce.reduced==2 && !scarce.oxidized);
    CHECK(!scarce.carbonDioxide && scarce.hydrogen==72);
    audit(scarce);
    advanceRedox(scarce,1000,1000,1000,2);
    CHECK(!scarce.fixed && !scarce.reduced && scarce.oxidized==3);
    audit(scarce);

    auto saturated=startRedox(1000000,1000000,1000000,1000000,1000000,1000000);
    advanceRedox(saturated,1000,1000,0,1,10000,10000);
    CHECK(!saturated.fixed && saturated.oxygenPpm==1000000 && saturated.reduced==10000);
    audit(saturated);
    auto replay=saturated;
    for (int tick=2;tick<=maxGenerations;++tick) {
        advanceRedox(saturated,1000,1000,1000,tick,10000,10000);
        advanceRedox(replay,1000,1000,1000,tick,10000,10000);
        CHECK(replay==saturated);
        audit(saturated);
    }
    auto blank=startRedox(0,0,0);
    advanceRedox(blank,1000,1000,1000,1);
    CHECK(!blank.oxygenPpm && !blank.lightJ && !blank.anaerobicJ && !blank.aerobicJ);
    audit(blank);
    auto intact=blank;
    auto invalid=[](auto operation) {
        try { operation(); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    CHECK(invalid([&]{advanceRedox(blank,0,0,0,1);}));
    CHECK(invalid([&]{advanceRedox(blank,1001,0,0,2);}));
    CHECK(invalid([&]{advanceRedox(blank,0,0,0,2,-1);}));
    CHECK(invalid([&]{advanceRedox(blank,0,0,0,2,1000,10001);}));
    CHECK(invalid([&]{advanceRedox(blank,0,0,0,maxGenerations+1);}));
    CHECK(blank==intact);
    CHECK(invalid([]{startRedox(1000001);}));
    CHECK(invalid([]{startRedox(0,-1);}));
    auto corrupt=startRedox();
    ++corrupt.methane;
    bool caught=false;
    try { advanceRedox(corrupt,0,0,0,1); }
    catch (const std::logic_error&) { caught=true; }
    CHECK(caught && !corrupt.tick);
}
