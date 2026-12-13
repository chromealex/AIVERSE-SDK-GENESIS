{
    auto interiorAir=startInterior(600,1000,1000);
    auto airMap=startContinents(interiorAir);
    RegionalClimate inputAir{};
    advanceRegional(inputAir,airMap,0,288150,101325,1000,600);
    const auto sampleAir=[](const RegionalClimate& r,const Continents& map,int power,int rotation) {
        AirCirculation result{};
        advanceAtmosphere(result,r,map,power,rotation);
        return result;
    };
    const auto off=sampleAir(inputAir,airMap,0,1000);
    const auto slow=sampleAir(inputAir,airMap,1000,0);
    const auto fast=sampleAir(inputAir,airMap,1000,5000);
    auto air=sampleAir(inputAir,airMap,1000,1000);
    CHECK(air.evaporationTotal==12943 && air.precipitationTotal==7501 && air.vapourTotal==5442);
    CHECK(slow.deltaMilliK[0]>air.deltaMilliK[0] && air.deltaMilliK[0]>fast.deltaMilliK[0]);
    CHECK(air.windPermille[15]<0 && air.windPermille[5]>0 && air.windPermille[0]<0);
    CHECK(air.precipitationTotal!=fast.precipitationTotal);
    CHECK(off.evaporationTotal==0 && off.precipitationTotal==0 && off.vapourTotal==0);
    for (int i=0;i<32;++i) {
        CHECK(off.moisturePermille[i]==1000 && off.windPermille[i]==0 && off.deltaMilliK[i]==0);
        CHECK(slow.windPermille[i]==0);
    }

    Continents allLand{};
    allLand.rows.fill(~std::uint64_t{0});
    RegionalClimate uniform{};
    advanceRegional(uniform,allLand,0,300000,101325,1000,1000);
    const auto inland=sampleAir(uniform,allLand,1000,1000);
    CHECK(inland.evaporationTotal==0 && inland.precipitationTotal==0);
    for (int i=0;i<32;++i)
        CHECK(inland.deltaMilliK[i]==0 && inland.windPermille[i]==0 && inland.moisturePermille[i]==0);
    // A single liquid ocean strip supplies land beyond its own latitude.
    allLand.rows[15]=0;
    RegionalClimate coastAir{};
    advanceRegional(coastAir,allLand,0,300000,101325,1000,1000);
    const auto adjacent=sampleAir(coastAir,allLand,1000,1000);
    CHECK(adjacent.evaporationPermille[14]==0 && adjacent.precipitationPermille[14]>0);
    CHECK(adjacent.moisturePermille[14]>0 && adjacent.moisturePermille[11]==0);
    RegionalClimate frozenAir{};
    advanceRegional(frozenAir,allLand,0,240000,101325,1000,1000);
    CHECK(sampleAir(frozenAir,allLand,1000,1000).evaporationTotal==0);

    auto airRepeat=air;
    for (int step=1;step<=512;++step) {
        advanceInterior(interiorAir,step);
        advanceContinents(airMap,interiorAir,step);
        const int base=step%7==0?1:step%7==1?1200000:220000+(step*1999)%190000;
        const int pressure=step%3==0?1:step%3==1?101325:10000000;
        const int power=step%4==0?1000:step*97%1001;
        const int rotation=step*137%5001;
        advanceRegional(inputAir,airMap,step,base,pressure,step%5==0?0:1000,step*173%1001);
        advanceAtmosphere(air,inputAir,airMap,power,rotation);
        advanceAtmosphere(airRepeat,inputAir,airMap,power,rotation);
        CHECK(air==airRepeat && air.tick==step);
        int delta=0, evaporated=0, rained=0;
        for (int i=0;i<32;++i) {
            const int d=air.deltaMilliK[i];
            delta+=d;
            for (int t:{inputAir.landMilliK[i],inputAir.oceanMilliK[i]})
                CHECK(t+2*d>=1 && t+2*d<=1200000);
            CHECK(std::abs(air.windPermille[i])<=1000);
            CHECK(air.moisturePermille[i]>=0 && air.moisturePermille[i]<=1000);
            CHECK(air.precipitationPermille[i]>=0 && air.precipitationPermille[i]<=1000);
            CHECK(air.evaporationPermille[i]>=0 && air.evaporationPermille[i]<=inputAir.oceanLiquidPermille[i]);
            evaporated+=air.evaporationPermille[i];
            rained+=air.precipitationPermille[i];
        }
        CHECK(delta==0 && evaporated==air.evaporationTotal && rained==air.precipitationTotal);
        CHECK(air.vapourTotal>=0 && evaporated==rained+air.vapourTotal);
    }
    bool invalidAir=false;
    try { advanceAtmosphere(air,inputAir,airMap,500,500); }
    catch (const std::invalid_argument&) { invalidAir=true; }
    CHECK(invalidAir && air==airRepeat);
    invalidAir=false;
    try { (void)sampleAir(uniform,allLand,1000,5001); }
    catch (const std::invalid_argument&) { invalidAir=true; }
    CHECK(invalidAir);
}
