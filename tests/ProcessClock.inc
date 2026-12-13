{
    // One generation preserves every field, including private ancestry and
    // all historical diagnostics from the original single-tick interface.
    Replicators direct{}, single{};
    for (int step=1;step<=512;++step) {
        const int carbon=step%7, work=step*97%2400, water=350+step%651;
        const int assembly=step%11<3?640:0;
        advanceReplicators(direct,step,91,carbon,work,water,assembly,810,930,105,830);
        advanceCopyClock(single,step,91,carbon,work,water,assembly,810,930,105,830,1);
        CHECK(single==direct);
    }
    for (int frequency:{1,2,3,4,8,16}) {
        Replicators timed{}, repeatedClock{};
        for (int step=1;step<=512;++step) {
            const auto prior=timed;
            const int assembly=prior.firstAssembly<0 || step<prior.firstAssembly+8 ? 600 : 0;
            for (auto v:{&timed,&repeatedClock})
                advanceCopyClock(*v,step,42,4,2000,750,assembly,900,950,100,1000,frequency);
            CHECK(timed==repeatedClock && timed.tick==step);
            CHECK(timed.assembled+timed.copied<=4);
            CHECK(timed.copied==timed.exact+timed.errors);
            CHECK(timed.copied==timed.copiesByClass[0]+timed.copiesByClass[1]+timed.copiesByClass[2]);
            CHECK(timed.workSpentJ==400*timed.assembled+300*timed.copied && timed.workSpentJ<=2000);
            CHECK(timed.releasedMmol==4-timed.assembled-timed.copied+timed.decayed);
            CHECK(timed.boundMmol+timed.releasedMmol==prior.boundMmol+4);
            CHECK(timed.boundMmol==timed.counts[0]+timed.counts[1]+timed.counts[2]);
            CHECK(timed.depth<=prior.depth+frequency && timed.maxDepth>=timed.depth);
            CHECK(timed.noAssemblyStreak==(!assembly && timed.exact?prior.noAssemblyStreak+1:0));
            CHECK(timed.longestNoAssemblyStreak==std::max(prior.longestNoAssemblyStreak,timed.noAssemblyStreak));
            CHECK(timed.firstAssembly==(prior.firstAssembly<0 && timed.assembled?step:prior.firstAssembly));
            CHECK(timed.firstCopy==(prior.firstCopy<0 && timed.copied?step:prior.firstCopy));
            CHECK(timed.firstExact==(prior.firstExact<0 && timed.exact?step:prior.firstExact));
        }
        if (frequency==4) CHECK(timed.firstAssembly==1 && timed.firstExact==1 && timed.maxDepth==59);
    }
    // A surviving fast label doubles three times within a single interval,
    // yet only one geological observation enters the succession criterion.
    Replicators lineageClock{};
    lineageClock.tick=1;
    lineageClock.boundMmol=lineageClock.counts[0]=1;
    lineageClock.firstAssembly=1;
    advanceCopyClock(lineageClock,2,17,12,12000,1000,0,1000,1000,0,1000,3);
    CHECK(lineageClock.boundMmol==8 && lineageClock.copied==7 && lineageClock.exact==7);
    CHECK(lineageClock.depth==3 && lineageClock.firstExact==2 && lineageClock.noAssemblyStreak==1);
    // Frequency may decrease while pre-existing depth exceeds geological age.
    advanceCopyClock(lineageClock,3,17,8,2400,1000,0,1000,1000,0,1000,1);
    CHECK(lineageClock.depth==4 && lineageClock.noAssemblyStreak==2);
    retireReplicators(lineageClock);
    advanceCopyClock(lineageClock,4,17,0,2400,1000,0,1000,1000,0,1000,16);
    CHECK(!lineageClock.boundMmol && !lineageClock.depth && !lineageClock.noAssemblyStreak);
    CHECK(lineageClock.longestNoAssemblyStreak==2 && lineageClock.maxDepth==4);
    CHECK(lineageClock.firstExact==2 && !lineageClock.workSpentJ && !lineageClock.releasedMmol);

    Replicators carryClock{};
    // First tranche of 350 J cannot pay for assembly. Carry it into the second.
    advanceCopyClock(carryClock,1,7,2,700,1000,1000,0,1000,0,1000,2);
    CHECK(carryClock.assembled==1 && carryClock.workSpentJ==400 && carryClock.releasedMmol==1);
    // Decayed C is released only once and cannot finance more labels.
    advanceCopyClock(carryClock,2,7,3,6000,1000,1000,0,1000,1000,1000,16);
    CHECK(carryClock.assembled==3 && carryClock.decayed==3 && carryClock.boundMmol==1);
    CHECK(carryClock.releasedMmol==3 && carryClock.workSpentJ==1200);
    advanceCopyClock(carryClock,3,7,0,6000,1000,1000,0,1000,1000,1000,16);
    CHECK(!carryClock.boundMmol && carryClock.releasedMmol==1 && !carryClock.assembled);
    const int maximumBudget=std::numeric_limits<int>::max();
    advanceCopyClock(carryClock,4,7,maximumBudget-128,maximumBudget,0,1000,0,1000,0,1000,16);
    CHECK(carryClock.releasedMmol==maximumBudget-128 && !carryClock.workSpentJ);
    const auto checkedClock=carryClock;
    for (int bad:{0,17}) {
        bool rejectedClock=false;
        try { advanceCopyClock(carryClock,5,7,3,1000,800,400,0,1000,0,1000,bad); }
        catch (const std::invalid_argument&) { rejectedClock=true; }
        CHECK(rejectedClock && carryClock==checkedClock);
    }
}
