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
