{
    auto fixed=startInterior(600,1000,1000,1500,3000,1);
    auto disabled=startInterior(600,1000,1000,1500,3000,1,350,1000,0);
    auto evolving=startInterior(600,1000,1000,1500,3000,1,350,1000,600);
    auto replay=evolving;
    auto enriched=startInterior(1000,1000,1000,250,3000,1,1000,250,1000);
    auto depleted=startInterior(600,1000,1000,3000,250,1,0,3000,1000);
    auto stagnant=startInterior(1000,0,1000,250,3000,1,350,1000,1000);
    CHECK(evolving.crustMassZg==27300 && evolving.crustThicknessM==18000);
    CHECK(evolving.mantleMassZg==4000000 && evolving.crustSourcePpm==350000);
    int formed=0, recycled=0;
    bool thinning=false, simultaneous=false, backflow=false;
    for (int tick=1;tick<=512;++tick) {
        formed+=evolving.growthZg;
        recycled+=evolving.recyclingZg;
        thinning|=evolving.recyclingZg>evolving.growthZg;
        simultaneous|=evolving.recyclingZg>0 && evolving.growthZg>0;
        backflow|=evolving.advectedGW<0;
        for (auto s:{&evolving,&replay,&enriched,&depleted,&stagnant,&fixed,&disabled}) {
            const auto prior=*s;
            CHECK(prior.advectedGW*273==prior.growthZg*prior.mantleK-prior.recyclingZg*prior.crustK);
            CHECK(prior.extractedSourcePpm>=0 && prior.extractedSourcePpm<=prior.mantleSourcePpm);
            CHECK(prior.recycledSourcePpm>=0 && prior.recycledSourcePpm<=prior.crustSourcePpm);
            CHECK(prior.growthCarry>=0 && prior.growthCarry<1000000);
            CHECK(prior.recyclingCarry>=0 && prior.recyclingCarry<1000000);
            advanceInterior(*s,tick);
            CHECK(s->crustCapacity>=35 && s->crustCapacity<=160);
            CHECK(s->mantleCapacity+s->crustCapacity==18000);
            CHECK(s->crustMassZg==273*s->crustCapacity && s->crustThicknessM==180*s->crustCapacity);
            CHECK(s->crustMassZg+s->mantleMassZg==4027300);
            CHECK(s->crustMassZg-prior.crustMassZg==prior.growthZg-prior.recyclingZg);
            CHECK(s->crustSourcePpm+s->mantleSourcePpm==1000000);
            CHECK(s->crustSourcePpm-prior.crustSourcePpm==prior.extractedSourcePpm-prior.recycledSourcePpm);
            CHECK(s->crustRadiogenicGW==1LL*s->radiogenicGW*s->crustSourcePpm/1000000);
            CHECK(s->crustRadiogenicGW+s->mantleRadiogenicGW==s->radiogenicGW);
            const int dc=6000*(s->coreK-prior.coreK)+s->coreCarry-prior.coreCarry;
            const int dm=s->mantleK*s->mantleCapacity-prior.mantleK*prior.mantleCapacity
                         +s->mantleCarry-prior.mantleCarry;
            const int dr=s->crustK*s->crustCapacity-prior.crustK*prior.crustCapacity
                         +s->crustCarry-prior.crustCarry;
            CHECK(dc==-prior.coreHeatGW);
            CHECK(dm==prior.coreHeatGW+prior.mantleRadiogenicGW-prior.crustHeatGW-prior.advectedGW);
            CHECK(dr==prior.crustHeatGW+prior.crustRadiogenicGW+prior.advectedGW-prior.surfaceHeatGW);
            CHECK(dc+dm+dr==prior.radiogenicGW-prior.surfaceHeatGW);
            CHECK(s->surfaceHeatGW>=0 && s->crustK>=288 && s->mantleK>=288);
        }
        CHECK(fixed==disabled && evolving==replay);
        CHECK(evolving.radiogenicGW==fixed.radiogenicGW);
        CHECK(!fixed.growthZg && !fixed.recyclingZg && !fixed.advectedGW);
        CHECK(!stagnant.recyclingZg);
        if (tick==128) CHECK(evolving.crustMassZg==32214 && evolving.crustSourcePpm==391501);
    }
    CHECK(formed==143052 && recycled==137592 && thinning && simultaneous && backflow);
    CHECK(evolving.crustMassZg==32760 && evolving.crustSourcePpm==381297);
    CHECK(evolving.mantleK==1851 && evolving.crustK==1023 && evolving.crustRadiogenicGW==6485);
    CHECK(evolving.surfaceHeatGW==51755 && fixed.surfaceHeatGW==53536);
    CHECK(stagnant.crustCapacity==160 && !stagnant.growthZg);
    // Isolate the lower bound with one pending recycling packet.
    auto edge=startInterior(0,1000,1000,1000,1000,1,350,1000,500);
    edge.crustCapacity=35;
    edge.mantleCapacity=17965;
    edge.growthCarry=0;
    edge.recyclingCarry=999999;
    interior_detail::crustExchange(edge);
    CHECK(!edge.growthZg && !edge.recyclingZg);
    for (int value:{-1,1001,600}) {
        bool rejected=false;
        try { startInterior(600,1000,1000,1500,3000,value==600 ? 0 : 1,350,1000,value); }
        catch (const std::invalid_argument&) { rejected=true; }
        CHECK(rejected);
    }
}
