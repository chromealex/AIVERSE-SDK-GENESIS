{
    Continents map{};
    map.rows.fill(~std::uint64_t{0});
    map.rows[0]=~std::uint64_t{15};  // four ocean cells
    map.rows[1]=~std::uint64_t{126}; // six cells, three shared
    RegionalClimate r{};
    r.tick=0;
    r.oceanMilliK.fill(288000);
    r.oceanMilliK[0]=300000;
    r.oceanLiquidPermille.fill(1000);
    std::array<int,32> wind{};
    const auto sample=[&](int strength) {
        Ocean state{};
        advanceOcean(state,r,map,wind,strength);
        return state;
    };
    const auto off=sample(0), calm=sample(1000);
    CHECK(off.heatMoved==0 && off.nutrientMoved==0 && off.passages[0]==3);
    CHECK(calm.passages[0]==3 && calm.heatFlux[0]==4500 && calm.heatMoved==4500);
    CHECK(calm.deltaMilliK[0]==-1125 && calm.deltaMilliK[1]==750);
    CHECK(calm.nutrientPermille[0]==797 && calm.nutrientPermille[1]==762 && calm.nutrientMoved==12);
    CHECK(calm.nutrientPermille[2]==0 && calm.deltaMilliK[2]==0);
    wind.fill(1000);
    CHECK(sample(1000).heatFlux[0]==9000);
    CHECK(sample(500)==calm);
    wind.fill(-1000);
    CHECK(sample(1000).heatFlux[0]==9000);
    wind[0]=1000;
    CHECK(sample(1000)==calm);
    std::swap(r.oceanMilliK[0],r.oceanMilliK[1]);
    CHECK(sample(1000).heatFlux[0]==-4500);
    r.oceanLiquidPermille[1]=500;
    CHECK(sample(1000).heatFlux[0]==-2244);
    r.oceanLiquidPermille[1]=0;
    CHECK(sample(1000).heatMoved==0 && sample(1000).nutrientMoved==0);
    r.oceanLiquidPermille[1]=1000;
    map.rows[1]=~std::uint64_t{1008}; // same area, disjoint longitudes
    CHECK(sample(1000).passages[0]==0 && sample(1000).heatMoved==0 && sample(1000).nutrientMoved==0);

    // Arithmetic stress test of the exchange operator at both table limits.
    map.rows.fill(0);
    wind.fill(1000);
    for (int i=0;i<32;++i) r.oceanMilliK[i]=i%2 ? 1 : 1200000;
    const auto extreme=sample(1000);
    CHECK(extreme.heatMoved==31*64*299999);
    CHECK(extreme.deltaMilliK[0]==-299999 && extreme.deltaMilliK[1]==599998);
    r.oceanMilliK.fill(300000);
    CHECK(sample(1000).heatMoved==0 && sample(1000).nutrientMoved>0);

    auto invalid=[&](Ocean state,int strength) {
        const auto initial=state;
        try { advanceOcean(state,r,map,wind,strength); }
        catch (const std::invalid_argument&) { return state==initial; }
        return false;
    };
    CHECK(invalid(calm,1000) && invalid({},-1) && invalid({},1001));
    wind[31]=-1001;
    CHECK(invalid({},500));
    wind[31]=1001;
    CHECK(invalid({},500));
    wind[31]=0;
    map.tick=1;
    CHECK(invalid({},500));
    map.tick=0;
    r.oceanMilliK[31]=0;
    CHECK(invalid({},500));
    r.oceanMilliK[31]=300000;
    r.oceanLiquidPermille[31]=1001;
    CHECK(invalid({},500));

    auto interior=startInterior(600,1000,1000);
    auto terrain=startContinents(interior);
    RegionalClimate climate{};
    Ocean currents{},replay{};
    int active=0,transported=0;
    for (int tick=0;tick<=512;++tick) {
        if (tick) {
            advanceInterior(interior,tick);
            advanceContinents(terrain,interior,tick);
        }
        advanceRegional(climate,terrain,tick,288150+tick%13*1000,101325,tick%9 ? 1000 : 0);
        for (int i=0;i<32;++i) wind[i]=(i*73+tick*29)%2001-1000;
        const int strength=tick%7 ? 600 : 0;
        advanceOcean(currents,climate,terrain,wind,strength);
        advanceOcean(replay,climate,terrain,wind,strength);
        CHECK(currents==replay && currents.tick==tick);
        if (!strength || !climate.waterPermille) CHECK(!currents.heatMoved && !currents.nutrientMoved);
        active+=currents.heatMoved>0;
        transported+=currents.nutrientMoved>0;
        std::int64_t heat=0;
        int budget=0,amount=0;
        for (int i=0;i<32;++i) {
            const int sea=64-std::popcount(terrain.rows[i]);
            const int t=climate.oceanMilliK[i], delta=currents.deltaMilliK[i];
            const int in=i ? currents.heatFlux[i-1] : 0;
            const int out=i<31 ? currents.heatFlux[i] : 0;
            CHECK(sea*delta==in-out);
            CHECK(t+2*delta>=1 && t+2*delta<=1200000);
            heat+=sea*delta;
            const int tracer=currents.nutrientPermille[i];
            CHECK(tracer>=0 && tracer<=1000);
            if (!sea || !climate.oceanLiquidPermille[i]) CHECK(!delta && !tracer);
            else budget+=sea*(tracer-200-20*(std::abs(31-2*i)-1));
            if (i<31) {
                CHECK(currents.passages[i]==std::popcount(~(terrain.rows[i]|terrain.rows[i+1])));
                CHECK(std::int64_t(out)*(t-climate.oceanMilliK[i+1])>=0);
                amount+=std::abs(out);
            }
        }
        CHECK(heat==0 && budget==0 && amount==currents.heatMoved);
    }
    CHECK(active>0 && transported>0);
}
