{
    Continents terrain{};
    terrain.rows.fill(0xffffffffULL);
    RegionalClimate climate{};
    climate.tick=0;
    climate.landMilliK.fill(300000);
    climate.landLiquidPermille.fill(1000);
    climate.oceanLiquidPermille.fill(1000);
    std::array<int,32> moisture{};
    moisture.fill(1000);
    Geochemistry constant{};
    constant.totalPMmol=constant.dissolvedPMmol=6400;
    auto initial=startSpatialChemistry(constant,climate,terrain);
    CHECK(initial.totalMmol==6400 && initial.dissolvedPMmol[0]==100);
    auto closed=initial, flow=initial;
    terrain.tick=climate.tick=1;
    advanceSpatialChemistry(closed,constant,climate,terrain,moisture,0);
    CHECK(closed.dissolvedPMmol==initial.dissolvedPMmol && !closed.runoffMmol && !closed.exchangedMmol);
    advanceSpatialChemistry(flow,constant,climate,terrain,moisture,1000);
    CHECK(flow.runoffMmol==800 && flow.dissolvedPMmol[0]==75 && flow.dissolvedPMmol[32]==125);
    CHECK(flow.exchangedMmol==0);
    terrain.tick=climate.tick=2;
    terrain.rows[0]=0;
    advanceSpatialChemistry(flow,constant,climate,terrain,moisture,0);
    CHECK(flow.relocatedMmol==75 && !flow.dissolvedPMmol[0] && flow.dissolvedPMmol[32]==200);
    CHECK(!flow.phosphorusPermille[0]);

    auto gradient=initial;
    gradient.dissolvedPMmol[32]+=80;
    gradient.dissolvedPMmol[33]-=80;
    terrain.tick=climate.tick=1;
    terrain.rows[0]=terrain.rows[1];
    moisture.fill(0);
    auto open=gradient;
    advanceSpatialChemistry(open,constant,climate,terrain,moisture,1000);
    CHECK(open.exchangeByFaceMmol[0]==40 && open.exchangeByFaceMmol[1]==-20);
    CHECK(open.dissolvedPMmol[33]==80 && open.exchangedMmol==60);
    terrain.rows[0]=~terrain.rows[0];
    advanceSpatialChemistry(gradient,constant,climate,terrain,moisture,1000);
    CHECK(!gradient.exchangeByFaceMmol[0] && gradient.dissolvedPMmol[32]==180);

    auto invalid=[&](Geochemistry g,RegionalClimate r,Continents m,int mixing) {
        auto check=initial;
        try { advanceSpatialChemistry(check,g,r,m,moisture,mixing); }
        catch (const std::invalid_argument&) { return check==initial; }
        return false;
    };
    CHECK(invalid(constant,climate,terrain,-1) && invalid(constant,climate,terrain,1001));
    auto mismatch=constant;
    mismatch.totalPMmol++;
    mismatch.dissolvedPMmol++;
    CHECK(invalid(mismatch,climate,terrain,500));
    terrain.tick=2;
    CHECK(invalid(constant,climate,terrain,500));
    terrain.tick=1;
    moisture[31]=1001;
    CHECK(invalid(constant,climate,terrain,500));

    auto interior=startInterior(600,1000,1000);
    auto map=startContinents(interior);
    RegionalClimate r{};
    advanceRegional(r,map,0,288150,101400,1000);
    auto g=startGeochemistry(9900000);
    auto box=startRedox();
    auto s=startSpatialChemistry(g,r,map);
    auto replay=s;
    int activity=0;
    for (int tick=1;tick<=512;++tick) {
        advanceInterior(interior,tick);
        advanceContinents(map,interior,tick);
        advanceRegional(r,map,tick,tick%8 ? 291150 : 250000,101400,1000);
        const auto old=s;
        for (int i=0;i<32;++i) moisture[i]=(tick*73+i*19)%1001;
        if (tick==17) {
            g.rockPMmol+=100000;
            g.totalPMmol+=100000;
        }
        advanceRedox(box,500,500,100,tick);
        advanceGeochemistry(g,box,r.liquidPermille,500,800,600,300,800,r.weatheringPermille);
        advanceSpatialChemistry(s,g,r,map,moisture,600);
        advanceSpatialChemistry(replay,g,r,map,moisture,600);
        CHECK(s==replay && s.tick==tick && s.totalMmol==g.dissolvedPMmol);
        const auto sum=[](const auto& a) { return std::accumulate(a.begin(),a.end(),0); };
        CHECK(sum(s.dissolvedPMmol)==g.dissolvedPMmol && sum(s.uptakePMmol)==g.uptakePMmol);
        CHECK(sum(s.weatheredPMmol)==g.weatheredPMmol && sum(s.recycledPMmol)==g.recycledPMmol);
        CHECK(sum(s.runoffByBandMmol)==s.runoffMmol);
        activity+=s.runoffMmol && s.exchangedMmol && g.uptakePMmol && g.recycledPMmol && g.weatheredPMmol;
        for (int k=0;k<64;++k) {
            const int i=k%32, land=std::popcount(map.rows[i]), area=k<32 ? land : 64-land;
            const int coast=s.runoffByBandMmol[i]+s.relocationByBandMmol[i];
            const int face=(i ? s.exchangeByFaceMmol[i-1] : 0)-(i<31 ? s.exchangeByFaceMmol[i] : 0);
            const int change=s.weatheredPMmol[k]+s.recycledPMmol[k]-s.uptakePMmol[k];
            const int stock=s.dissolvedPMmol[k];
            CHECK(stock==old.dissolvedPMmol[k]+change+(k<32 ? -coast : coast+face));
            CHECK(stock>=0 && (!stock || area));
            CHECK(k<32 || !s.weatheredPMmol[k]);
            const int liquid=k<32 ? r.landLiquidPermille[i] : r.oceanLiquidPermille[i];
            CHECK(s.phosphorusPermille[k]==(area && liquid ? std::min(1000LL,2048LL*stock/area) : 0));
        }
    }
    CHECK(activity>0);
}
