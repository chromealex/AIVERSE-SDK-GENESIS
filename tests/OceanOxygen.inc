{
    auto run=[](int temperature,int current) {
        OceanOxygen s{};
        int air=209500;
        for (int tick=1;tick<=512;++tick) {
            const auto prior=s;
            advanceOceanOxygen(s,tick,air,101325,temperature,1000,current,prior.totalMmol);
            air-=s.airToSeaMmol;
            CHECK(air>=0 && air+s.totalMmol==209500 && !s.consumedMmol);
            CHECK(s.surfaceMmol==prior.surfaceMmol+s.airToSeaMmol-s.surfaceToDeepMmol);
            CHECK(s.deepMmol==prior.deepMmol+s.surfaceToDeepMmol);
            CHECK(s.totalMmol==s.surfaceMmol+s.deepMmol && s.surfaceMmol>=0 && s.deepMmol>=0);
            CHECK(s.mixCarry>-1000 && s.mixCarry<1000);
        }
        return s;
    };
    const auto cold=run(273150,600), warm=run(303150,600), still=run(293150,0);
    CHECK(cold.totalMmol==3353 && warm.totalMmol==1958);
    CHECK(cold.solubilityPermille==1585 && warm.solubilityPermille==920);
    CHECK(!still.deepMmol && still.surfaceMmol>0);
    CHECK(run(293150,1).deepMmol>0); // sub-mmol transfers accumulate
    CHECK(run(273150,600)==cold);

    OceanOxygen s{};
    advanceOceanOxygen(s,1,200000,100000,298150,1000,1000,0);
    CHECK(s.oxygenPa==20000 && s.targetMmol==2028 && s.airToSeaMmol==203);
    CHECK(s.surfaceMmol==41 && s.deepMmol==162);
    advanceOceanOxygen(s,2,0,100000,298150,1000,1000,103);
    CHECK(s.consumedMmol==100 && s.airToSeaMmol==-11 && s.surfaceToDeepMmol<0);
    CHECK(s.totalMmol==92 && s.surfaceMmol==18 && s.deepMmol==74);
    advanceOceanOxygen(s,3,999975,100000,273150,0,0,92);
    CHECK(s.airToSeaMmol==-25 && s.totalMmol==67 && s.deepMmol==67);
    advanceOceanOxygen(s,4,0,100000,273150,0,0,67);
    CHECK(s.airToSeaMmol==-67 && !s.totalMmol);
    advanceOceanOxygen(s,5,1000000,10000000,0,1000,1000,0);
    CHECK(s.oxygenPa==10000000 && s.targetMmol==1000000);
    const auto old=s;
    for (int remaining:{-1,old.totalMmol+1}) {
        bool rejected=false;
        try { advanceOceanOxygen(s,6,0,100000,298150,1000,1000,remaining); }
        catch (const std::invalid_argument&) { rejected=true; }
        CHECK(rejected && s==old);
    }
}
