{
    auto mantle=startInterior(600,1000,1000);
    auto terrain=startContinents(mantle);
    RegionalClimate climate{}, replay{};
    advanceRegional(climate,terrain,0,288150,101325,1000);
    CHECK(climate.meanMilliK==288150 && climate.minMilliK==259222 && climate.maxMilliK==304400);
    CHECK(climate.icePermille==138 && climate.liquidPermille==861 && climate.weatheringPermille==710);
    CHECK(regionalLiquid(climate,terrain)==861 && regionalLiquid(climate,terrain,90000)==312);
    CHECK(regionalLiquid(climate,terrain,1200000)==0);
    advanceRegional(replay,terrain,0,288150,101325,1000,600);
    CHECK(climate==replay);
    for (int step=1;step<=512;++step) {
        advanceInterior(mantle,step);
        advanceContinents(terrain,mantle,step);
        const int base=step%7==0?1:step%7==1?1200000:220000+(step*1999)%190000;
        const int pressure=step%3==0?1:step%3==1?101325:10000000;
        const int water=step%5==0?0:1000-step;
        const int transport=step*173%1001;
        for (auto v:{&climate,&replay}) advanceRegional(*v,terrain,step,base,pressure,water,transport);
        CHECK(climate==replay);
        CHECK(climate.minMilliK>=1 && climate.minMilliK<=base);
        CHECK(climate.maxMilliK>=base && climate.maxMilliK<=1200000);
        CHECK(climate.weatheringPermille>=0 && climate.weatheringPermille<=water);
        CHECK(climate.icePermille+climate.liquidPermille<=water);
        CHECK(climate.liquidPermille==regionalLiquid(climate,terrain));
        std::int64_t total=0;
        int wet=0, frozen=0;
        for (int i=0;i<32;++i) {
            const int n=std::popcount(terrain.rows[i]);
            const int sum=n*climate.landMilliK[i]+(64-n)*climate.oceanMilliK[i];
            CHECK(sum==64*climate.zonalMilliK[i]);
            total+=sum;
            CHECK(climate.landLiquidPermille[i]+climate.landIcePermille[i]<=water);
            CHECK(climate.oceanLiquidPermille[i]+climate.oceanIcePermille[i]<=water);
            wet+=n*climate.landLiquidPermille[i]+(64-n)*climate.oceanLiquidPermille[i];
            frozen+=n*climate.landIcePermille[i]+(64-n)*climate.oceanIcePermille[i];
        }
        CHECK(total==2048LL*base && climate.meanMilliK==base);
        CHECK(wet/2048==climate.liquidPermille && frozen/2048==climate.icePermille);
    }
    Continents mixed{};
    mixed.rows.fill(0xffffffffULL);
    const auto sample=[&](int t,int p,int water=1000,int transport=1000) {
        RegionalClimate result{};
        advanceRegional(result,mixed,0,t,p,water,transport);
        return result;
    };
    CHECK(sample(230000,8).icePermille==0 && sample(230000,9).icePermille==1000);
    CHECK(sample(273160,611).liquidPermille==0 && sample(273160,612).liquidPermille==1000);
    CHECK(sample(380000,101325).liquidPermille==0 && sample(380000,250000).liquidPermille==1000);
    CHECK(sample(288150,101325,0).weatheringPermille==0);
    CHECK(sample(300000,101325,333).weatheringPermille==333);
    CHECK(sample(250000,101325,0).icePermille==0);
    auto warm=sample(288150,101325);
    CHECK(warm.minMilliK==warm.maxMilliK && warm.liquidPermille==1000);
    const auto weak=sample(288150,101325,1000,0);
    const auto strong=sample(288150,101325,1000,600);
    CHECK(weak.minMilliK<strong.minMilliK && weak.maxMilliK>strong.maxMilliK);
    mixed.rows.fill(0);
    CHECK(sample(300000,101325).weatheringPermille==0);
    mixed.rows.fill(~std::uint64_t{0});
    CHECK(sample(300000,101325).weatheringPermille==1000);
    mixed.rows.fill(0xffffffffULL);
    mixed.tick=1;
    advanceRegional(warm,mixed,1,300150,101325,1000,1000);
    CHECK(warm.landMilliK[0]>300150 && warm.oceanMilliK[0]<300150);
    const auto before=warm;
    mixed.tick=2;
    bool caught=false;
    try { advanceRegional(warm,mixed,2,288150,0,1000); }
    catch (const std::invalid_argument&) { caught=true; }
    CHECK(caught && warm==before);
    caught=false;
    try { advanceRegional(warm,mixed,3,288150,101325,1000); }
    catch (const std::invalid_argument&) { caught=true; }
    CHECK(caught && warm==before);
}
