{
    Replicators lineage{}, replayCopies{}, barren{}, spontaneous{}, inaccurate{}, noWorkRep{}, resetRep{};
    bool transferReady=false;
    for (int step=1;step<=512;++step) {
        const auto opening=lineage;
        const int assembly=opening.firstAssembly<0 || step<opening.firstAssembly+8 ? 600 : 0;
        advanceReplicators(lineage,step,42,4,2000,750,assembly,900,950,100);
        advanceReplicators(replayCopies,step,42,4,2000,750,assembly,900,950,100,1000);
        CHECK(lineage==replayCopies);
        CHECK(lineage.boundMmol+lineage.releasedMmol==opening.boundMmol+4);
        CHECK(lineage.boundMmol==opening.boundMmol-lineage.decayed+lineage.assembled+lineage.copied);
        CHECK(lineage.workSpentJ==400*lineage.assembled+300*lineage.copied && lineage.workSpentJ<=2000);
        CHECK(lineage.copied==lineage.exact+lineage.errors);
        CHECK(lineage.copied<=opening.boundMmol-lineage.decayed);
        CHECK(lineage.depth<=opening.depth+1 && lineage.maxDepth>=lineage.depth);
        CHECK(lineage.noAssemblyStreak==(!assembly && lineage.exact?opening.noAssemblyStreak+1:0));
        CHECK(lineage.assembled==0 || assembly>0);
        std::array<int,3> census{}, depths{};
        for (int i=0;i<lineage.boundMmol;++i) {
            const auto v=lineage.traces[i];
            ++census[v.type];
            depths[v.type]=std::max(depths[v.type],v.depth);
        }
        CHECK(census==lineage.counts && depths==lineage.classDepth);
        CHECK(lineage.copied==lineage.copiesByClass[0]+lineage.copiesByClass[1]+lineage.copiesByClass[2]);
        if (!transferReady && lineage.depth>=3 && lineage.noAssemblyStreak>=4 && lineage.boundMmol>=4) {
            transferReady=true;
            CHECK(step==12);
            const int transferred=lineage.boundMmol;
            auto retired=lineage;
            retireReplicators(retired);
            CHECK(!retired.boundMmol && !retired.depth && retired.maxDepth==lineage.maxDepth);
            CHECK(retired.workSpentJ==lineage.workSpentJ && retired.releasedMmol==lineage.releasedMmol);
            CHECK(retired.copied==lineage.copied && retired.noAssemblyStreak==lineage.noAssemblyStreak);
            CHECK(retired.releasedMmol+transferred==opening.boundMmol+4);
            advanceReplicators(retired,step+1,42,0,2000,750,0,900,950,100);
            CHECK(!retired.copied && !retired.noAssemblyStreak && !retired.releasedMmol);
        }
        advanceReplicators(barren,step,42,4,2000,1000,0,1000,1000,0);
        CHECK(barren.boundMmol==0 && barren.releasedMmol==4 && !barren.workSpentJ);
        advanceReplicators(spontaneous,step,42,4,2000,1000,1000,0,1000,0);
        CHECK(spontaneous.depth==0 && spontaneous.firstCopy<0 && !spontaneous.noAssemblyStreak);
        advanceReplicators(inaccurate,step,42,4,2000,1000,step==1?1000:0,1000,0,0);
        CHECK(inaccurate.maxDepth==0 && inaccurate.firstExact<0 && !inaccurate.noAssemblyStreak);
        advanceReplicators(noWorkRep,step,42,4,299,1000,1000,1000,1000,0);
        CHECK(!noWorkRep.boundMmol && !noWorkRep.workSpentJ);
        advanceReplicators(resetRep,step,42,4,2000,1000,1000,1000,1000,1000);
        CHECK(resetRep.boundMmol==4 && !resetRep.copied && !resetRep.depth);
    }
    CHECK(transferReady && spontaneous.boundMmol==Replicators::limit && inaccurate.firstCopy>1);
    // Exact copies acquire their own parent's depth, not the class maximum.
    Replicators distinct{};
    distinct.tick=8;
    distinct.boundMmol=distinct.counts[0]=2;
    distinct.traces[0]={0,5};
    distinct.traces[1]={0,0};
    distinct.depth=distinct.maxDepth=distinct.classDepth[0]=5;
    advanceReplicators(distinct,9,7,10,2000,1000,0,1000,1000,0);
    CHECK(distinct.copied==2 && distinct.depth==6 && distinct.traces[2].depth+distinct.traces[3].depth==7);
    CHECK(distinct.noAssemblyStreak==1 && distinct.releasedMmol==8);
    advanceReplicators(distinct,10,7,10,2000,0,0,1000,1000,0);
    CHECK(!distinct.noAssemblyStreak && !distinct.copied && distinct.depth==6);
    advanceReplicators(distinct,11,7,0,2000,1000,0,1000,1000,1000);
    CHECK(!distinct.depth && distinct.maxDepth==6 && distinct.releasedMmol==4);
    // In a neutral environment a relabelled population faces identical odds.
    for (int selection:{0,1000}) {
        Replicators fastLabels{}, durableLabels{};
        fastLabels.tick=durableLabels.tick=1;
        fastLabels.boundMmol=fastLabels.counts[0]=64;
        durableLabels.boundMmol=durableLabels.counts[2]=64;
        for (int i=0;i<64;++i) durableLabels.traces[i].type=2;
        for (auto v:{&fastLabels,&durableLabels})
            advanceReplicators(*v,2,42,128,100000,1000,0,1000,1000,100,selection);
        if (!selection) {
            CHECK(fastLabels.copied==durableLabels.copied && fastLabels.decayed==durableLabels.decayed);
        } else {
            CHECK(fastLabels.copied>durableLabels.copied && fastLabels.decayed>durableLabels.decayed);
        }
    }
    const auto priorRep=distinct;
    bool badRep=false;
    try { advanceReplicators(distinct,12,7,10,1000,1000,0,1001,1000,0); }
    catch (const std::invalid_argument&) { badRep=true; }
    CHECK(badRep && priorRep==distinct);
}
