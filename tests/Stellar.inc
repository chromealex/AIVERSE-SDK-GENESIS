{
    auto earth=startStellar(101400,1000,1000,500,500);
    auto calm=startStellar(101400,1000,1000,0,500);
    auto field=startStellar(101400,1000,1000,500,1000);
    auto dense=startStellar(101400,1000,5000,500,500);
    auto far=startStellar(101400,2000,1000,500,500);
    auto edge=startStellar(10000000,500,100,1000,0);
    auto thin=startStellar(1,3000,5000,1000,0);
    CHECK(earth.tick==0 && earth.ageMilliMa==0 && earth.lossPa==0);
    CHECK(earth.xuvPermille==109189 && earth.luminosityPermille==714 && earth.fluxPermille==714);
    CHECK(earth.backgroundPa==50700 && edge.xuvPermille==436756);
    for (int tick=1;tick<=512;++tick) {
        const auto old=earth;
        for (auto s:{&earth,&calm,&field,&dense,&far,&edge,&thin}) {
            const int pressure=s->pressurePa;
            advanceStellar(*s,tick,s==&field ? 1000 : s==&edge ? 0 : 500);
            CHECK(s->tick==tick && s->pressurePa>0 && s->lossPa>=0);
            CHECK(s->pressurePa==pressure-s->lossPa);
            CHECK(s->pressurePa+s->lostPa==s->initialPressurePa);
            CHECK(s->backgroundPa+s->lostPa==s->initialPressurePa/2);
            CHECK(s->backgroundPa>=0 && s->stressPermille>=0 && s->stressPermille<=1000);
        }
        CHECK(earth.luminosityPermille>=old.luminosityPermille && earth.xuvPermille<=old.xuvPermille);
        CHECK(calm.lostPa==0 && calm.pressurePa==101400 && thin.pressurePa==1);
        CHECK(field.pressurePa==earth.pressurePa && field.xuvPermille==earth.xuvPermille);
        CHECK(field.stressPermille<earth.stressPermille && field.stressPermille>0);
        CHECK(far.xuvPermille<earth.xuvPermille && far.fluxPermille<earth.fluxPermille);
        if (tick==1) CHECK(earth.lossPa==276);
        if (tick==256) CHECK(earth.ageMilliMa==2270000 && earth.xuvPermille==2346 &&
                            earth.luminosityPermille==833 && earth.pressurePa==92350);
    }
    CHECK(earth.ageMilliMa==4540000 && earth.fluxPermille==1000 && earth.xuvPermille==1000);
    CHECK(earth.lostPa==9844 && earth.pressurePa==91556 && earth.stressPermille==67);
    CHECK(dense.lostPa<earth.lostPa && far.lostPa<earth.lostPa && far.fluxPermille==250);
    CHECK(edge.pressurePa==5000000 && edge.backgroundPa==0 && edge.carry==0);
    auto invalid=[](auto operation) {
        try { operation(); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    CHECK(invalid([]{startStellar(0,1000,1000,500,0);}));
    CHECK(invalid([]{startStellar(10000001,1000,1000,500,0);}));
    CHECK(invalid([]{startStellar(1,499,1000,500,0);}));
    CHECK(invalid([]{startStellar(1,3001,1000,500,0);}));
    CHECK(invalid([]{startStellar(1,1000,99,500,0);}));
    CHECK(invalid([]{startStellar(1,1000,5001,500,0);}));
    CHECK(invalid([]{startStellar(1,1000,1000,1001,0);}));
    CHECK(invalid([]{startStellar(1,1000,1000,-1,0);}));
    CHECK(invalid([]{startStellar(1,1000,1000,500,-1);}));
    CHECK(invalid([&]{advanceStellar(earth,513,10);}));
    auto test=startStellar(1000,1000,1000,500,0);
    const auto initial=test;
    CHECK(invalid([&]{advanceStellar(test,1,1001);}));
    CHECK(invalid([&]{advanceStellar(test,2,500);}));
    CHECK(test==initial);
}
{
    auto baseline=startStellar(101400,1000,1000,134,500);
    auto off=baseline, quiet=baseline, empty=baseline;
    auto disabled=startOutgassing(4000,5000,1000,0);
    auto idle=startOutgassing(4000,5000,1000,500);
    auto exhausted=startOutgassing(0,0,0,1000);
    auto active=startStellar(1,500,100,1000,0);
    auto gas=startOutgassing(1000000,100000,50000,1000);
    auto retained=startStellar(9000000,1000,1000,0,500);
    auto column=startOutgassing(1000000,0,0,1000);
    auto small=startStellar(100,1000,1000,0,500);
    auto tiny=startOutgassing(1,2,1,1000);
    int supplied=0,carbon=0,hydrogen=0,lost=0;
    for (int tick=1;tick<=512;++tick) {
        advanceStellar(baseline,tick,500);
        advanceStellar(off,tick,500,disabled,1000);
        advanceStellar(quiet,tick,500,idle,0);
        advanceStellar(empty,tick,500,exhausted,1000);
        CHECK(off==baseline && quiet==baseline && empty==baseline);
        CHECK(!disabled.totalPa && !disabled.totalCO2Mmol && !disabled.totalH2Mmol);
        CHECK(!idle.totalPa && !idle.totalCO2Mmol && !idle.totalH2Mmol);
        advanceStellar(retained,tick,500,column,1000);
        CHECK(retained.pressurePa+column.nitrogenPa==10000000 && !retained.lostPa);
        advanceStellar(small,tick,500,tiny,1000);
        CHECK(tiny.releasedPa==(tick==128) && tiny.releasedH2Mmol==(tick==128));
        CHECK(tiny.releasedCO2Mmol==(tick==64 || tick==192));
        CHECK(small.pressurePa==(tick<128 ? 100 : 101));

        const auto old=active;
        const auto before=gas;
        const int rate=tick==2 ? 0 : 1000;
        advanceStellar(active,tick,0,gas,rate);
        if (tick==1) {
            CHECK(gas.releasedPa==7812 && gas.releasedCO2Mmol==781 && gas.releasedH2Mmol==390);
            CHECK(active.lostPa>active.initialPressurePa/2);
        }
        if (tick==2) {
            CHECK(!gas.releasedPa && !gas.releasedCO2Mmol && !gas.releasedH2Mmol);
            CHECK(gas.carryPa==before.carryPa && gas.carryCO2Mmol==before.carryCO2Mmol &&
                  gas.carryH2Mmol==before.carryH2Mmol);
        }
        const auto request=std::int64_t(old.backgroundPa+gas.releasedPa)*1000*active.xuvPermille+old.carry;
        CHECK(active.lossPa==request/1000000000);
        supplied+=gas.releasedPa;
        carbon+=gas.releasedCO2Mmol;
        hydrogen+=gas.releasedH2Mmol;
        lost+=active.lossPa;
        CHECK(gas.tick==tick && gas.totalPa==supplied && gas.totalCO2Mmol==carbon && gas.totalH2Mmol==hydrogen);
        CHECK(gas.nitrogenPa==1000000-supplied && gas.co2Mmol==100000-carbon && gas.h2Mmol==50000-hydrogen);
        CHECK(active.lostPa==lost && active.pressurePa==1+supplied-lost && active.backgroundPa==supplied-lost);
        CHECK(active.pressurePa>0 && gas.nitrogenPa>=0 && gas.co2Mmol>=0 && gas.h2Mmol>=0);
    }
    CHECK(!tiny.nitrogenPa && !tiny.co2Mmol && !tiny.h2Mmol);
    CHECK(!tiny.carryPa && !tiny.carryCO2Mmol && !tiny.carryH2Mmol);

    auto invalid=[](auto operation) {
        try { operation(); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    for (int value:{-1,1000001}) CHECK(invalid([&]{startOutgassing(value,0,0,1);}));
    for (int value:{-1,100001}) {
        CHECK(invalid([&]{startOutgassing(0,value,0,1);}));
        CHECK(invalid([&]{startOutgassing(0,0,value,1);}));
    }
    for (int value:{-1,1001}) CHECK(invalid([&]{startOutgassing(0,0,0,value);}));
    auto reject=[&](Stellar s,Outgassing d,int tick,int magnetic,int volcanism) {
        const auto previous=s;
        const auto stock=d;
        return invalid([&]{advanceStellar(s,tick,magnetic,d,volcanism);}) && s==previous && d==stock;
    };
    auto initial=startStellar(100,1000,1000,1000,0);
    auto supply=startOutgassing(100,200,300,1000);
    CHECK(reject(startStellar(9999901,1000,1000,1000,0),supply,1,500,500));
    CHECK(reject(initial,supply,2,500,500));
    CHECK(reject(initial,supply,1,1001,500));
    CHECK(reject(initial,supply,1,500,1001));
    CHECK(reject(initial,supply,1,500,-1));
    CHECK(reject(initial,gas,1,500,500));
    auto broken=supply;
    broken.co2Mmol++;
    CHECK(reject(initial,broken,1,500,500));
    broken=supply;
    broken.carryH2Mmol=128000000;
    CHECK(reject(initial,broken,1,500,500));
    advanceStellar(initial,1,500,supply,1000);
    ++initial.pressurePa;
    CHECK(reject(initial,supply,2,500,500));
}
