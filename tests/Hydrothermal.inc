{
    auto vents=startHydrothermal(40000,500);
    auto replayVents=vents;
    auto isolatedH2=startHydrothermal(256,1000);
    auto dormantVents=startHydrothermal(40000);
    auto waterlessVents=dormantVents;
    auto emptyVents=startHydrothermal(0);
    auto maximumVents=startHydrothermal(1000000,1000);
    CHECK(vents.initialReserveMmol==20000 && vents.reserveMmol==20000);
    for (int step=1;step<=512;++step) {
        const auto oldVents=vents;
        for (auto v:{&vents,&replayVents}) advanceHydrothermal(*v,step,500,700,500,400,40,700);
        CHECK(vents==replayVents && vents.activityPermille==500 && vents.fixationPermille==200);
        CHECK(vents.releasedTotalMmol==20000*step/512);
        CHECK(oldVents.reserveMmol-vents.reserveMmol==vents.releasedMmol);
        CHECK(vents.releasedTotalMmol+vents.reserveMmol==20000);
        CHECK(vents.carry>=0 && vents.carry<128000000);
        if (step==1) CHECK(vents.releasedMmol==39 && vents.carry==8000000);
        if (step==512) CHECK(!vents.reserveMmol && !vents.carry && vents.releasedMmol==40);
        advanceHydrothermal(isolatedH2,step,step%2?1000:0,1000,1000,400,0,1000);
        CHECK(isolatedH2.releasedTotalMmol==std::min(256,2*((step+1)/2)));
        CHECK(!isolatedH2.fixationPermille);
        advanceHydrothermal(dormantVents,step,0,700,500,400,40,700);
        CHECK(dormantVents.reserveMmol==20000 && !dormantVents.releasedMmol);
        CHECK(dormantVents.fixationPermille==200);
        advanceHydrothermal(waterlessVents,step,1000,0,500,400,40,700);
        CHECK(waterlessVents.reserveMmol==20000 && !waterlessVents.fixationPermille);
        advanceHydrothermal(emptyVents,step,1000,1000,1000,1000,40,0);
        CHECK(!emptyVents.releasedTotalMmol && !emptyVents.fixationPermille);
        advanceHydrothermal(maximumVents,step,1000,1000,1000,0,1000000,1000);
        CHECK(maximumVents.releasedTotalMmol==std::min(1000000,1000000*step/128));
        CHECK(!maximumVents.fixationPermille);
    }
    auto fractionalVent=startHydrothermal(1,1000);
    for (int step=1;step<=127;++step)
        advanceHydrothermal(fractionalVent,step,1000,1000,1000,400,120,600);
    CHECK(fractionalVent.reserveMmol==1 && fractionalVent.carry==127000000);
    advanceHydrothermal(fractionalVent,128,1000,1000,0,400,120,600);
    CHECK(fractionalVent.reserveMmol==1 && fractionalVent.carry==127000000);
    CHECK(fractionalVent.fixationPermille==240);
    advanceHydrothermal(fractionalVent,129,1000,1000,1000,400,120,0);
    CHECK(!fractionalVent.reserveMmol && !fractionalVent.carry && !fractionalVent.fixationPermille);
    const auto validVent=fractionalVent;
    bool badVent=false;
    try { advanceHydrothermal(fractionalVent,130,1000,1000,1001,400,40,700); }
    catch (const std::invalid_argument&) { badVent=true; }
    CHECK(badVent && fractionalVent==validVent);
    badVent=false;
    try { advanceHydrothermal(fractionalVent,129,1000,1000,500,400,40,700); }
    catch (const std::invalid_argument&) { badVent=true; }
    CHECK(badVent && fractionalVent==validVent);
    badVent=false;
    try { (void)startHydrothermal(-1,500); }
    catch (const std::invalid_argument&) { badVent=true; }
    CHECK(badVent);
}
