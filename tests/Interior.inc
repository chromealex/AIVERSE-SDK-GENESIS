{
    auto earth=startInterior(600,1000,1000);
    auto replay=startInterior(600,1000,1000,1000,1000);
    CHECK(earth==replay);
    auto fit=startInterior(600,1000,1000,1500,3000);
    CHECK(fit.radiogenicGW==79200 && fit.surfaceHeatGW==73455);
    auto insulated=startInterior(1000,0,1000,250,3000);
    auto conductive=startInterior(1000,1000,1000,3000,250);
    auto stalled=startInterior(600,0,1000);
    auto unmagnetized=startInterior(600,1000,0);
    auto hot=startInterior(1000,1000,1000);
    auto cold=startInterior(0,1000,1000);
    CHECK(earth.tick==0 && earth.separationMilliDeg==80000);
    CHECK(hot.magneticPermille>0 && cold.magneticPermille>0);
    bool met=false, split=false, wrapped=false, uplift=false;
    auto thermal=[](const Interior& s) {
        return s.coreK*6000+s.coreCarry+s.mantleK*18000+s.mantleCarry;
    };
    for (int tick=1;tick<=512;++tick) {
        const auto previous=earth;
        for (auto s:{&earth,&replay,&stalled,&unmagnetized,&hot,&cold,&fit,&insulated,&conductive}) {
            const auto prior=*s;
            advanceInterior(*s,tick);
            CHECK(thermal(*s)-thermal(prior)==prior.radiogenicGW-prior.surfaceHeatGW);
            CHECK(s->coreK<=prior.coreK && s->coreK>s->mantleK);
            CHECK(s->radiogenicGW<=prior.radiogenicGW);
            CHECK(s->radiogenicGW>=0 && s->surfaceHeatGW>=0);
            CHECK(s->longitudeA>=0 && s->longitudeA<360000);
            CHECK(s->longitudeB>=0 && s->longitudeB<360000);
            CHECK((360000+s->longitudeB-s->longitudeA)%360000==s->separationMilliDeg);
            CHECK(s->separationMilliDeg>=30000 && s->separationMilliDeg<=160000);
            CHECK(s->separationMilliDeg-prior.separationMilliDeg==
                  4*(s->divergencePermille-s->convergencePermille));
            CHECK(!s->divergencePermille || !s->convergencePermille);
            for (int value:{s->tectonicPermille,s->magneticPermille,s->weatheringPermille,
                            s->volcanismPermille,s->convergencePermille,s->divergencePermille,s->upliftPermille})
                CHECK(value>=0 && value<=1000);
            if (s->coreHeatGW<=s->adiabaticGW) CHECK(!s->magneticPermille);
        }
        CHECK(earth==replay);
        if (tick==174) CHECK(fit.mantleK==2069 && fit.surfaceHeatGW==73157);
        if (tick==230) CHECK(fit.mantleK==2011 && fit.surfaceHeatGW==71286);
        CHECK(!unmagnetized.magneticPermille && unmagnetized.mantleK==earth.mantleK);
        CHECK(stalled.longitudeA==330000 && stalled.longitudeB==50000);
        CHECK(!stalled.tectonicPermille && !stalled.upliftPermille);
        CHECK(stalled.weatheringPermille<earth.weatheringPermille);
        met|=earth.convergencePermille>0;
        split|=earth.divergencePermille>0;
        wrapped|=earth.longitudeA+180000<previous.longitudeA;
        uplift|=earth.weatheringPermille>180+earth.tectonicPermille/4;
        if (tick==128) CHECK(!hot.magneticPermille && hot.coreHeatGW<hot.adiabaticGW);
    }
    CHECK(earth.surfaceHeatGW==29016 && earth.radiogenicGW==5669);
    CHECK(fit.coreK==3775 && fit.mantleK==1647 && fit.coreHeatGW==10764);
    CHECK(fit.surfaceHeatGW==46449 && fit.radiogenicGW==17008);
    CHECK(met && split && wrapped && uplift);
    CHECK(earth.coreK==3693 && earth.mantleK==1622 && earth.magneticPermille==527);
    CHECK(earth.longitudeA==51015 && earth.longitudeB==182623);
    CHECK(stalled.mantleK>earth.mantleK && stalled.coreK>earth.coreK);
    CHECK(hot.magneticPermille>0 && !cold.magneticPermille);
    // Independent opening-flow checks for all three reservoirs, including
    // both thermal extremes and reverse transfer in the hot-crust limit.
    auto layered=startInterior(600,1000,1000,1500,3000,1);
    auto adjusted=startInterior(600,1000,1000,1400,2100,1);
    auto cap=startInterior(1000,0,1000,250,3000,1,1000,250);
    auto sink=startInterior(1000,1000,1000,3000,250,1,0,3000);
    auto passive=startInterior(0,1000,1000,3000,3000,1,1000,3000);
    auto legacy=startInterior(600,1000,1000,1500,3000,0,1000,250);
    CHECK(layered.crustK==885 && layered.crustHeatGW==47116 && layered.surfaceHeatGW==61814);
    bool reverse=false;
    for (int tick=1;tick<=512;++tick) {
        advanceInterior(legacy,tick);
        for (auto s:{&layered,&adjusted,&cap,&sink,&passive}) {
            const auto prior=*s;
            CHECK(prior.mantleCapacity==17900 && prior.crustCapacity==100);
            CHECK(prior.crustRadiogenicGW==prior.crustSharePermille*prior.radiogenicGW/1000);
            CHECK(prior.mantleRadiogenicGW+prior.crustRadiogenicGW==prior.radiogenicGW);
            CHECK(prior.surfaceHeatGW>=0);
            reverse|=prior.crustHeatGW<0;
            advanceInterior(*s,tick);
            const int dc=6000*(s->coreK-prior.coreK)+s->coreCarry-prior.coreCarry;
            const int dm=17900*(s->mantleK-prior.mantleK)+s->mantleCarry-prior.mantleCarry;
            const int dr=100*(s->crustK-prior.crustK)+s->crustCarry-prior.crustCarry;
            CHECK(dc==-prior.coreHeatGW);
            CHECK(dm==prior.coreHeatGW+prior.mantleRadiogenicGW-prior.crustHeatGW);
            CHECK(dr==prior.crustHeatGW+prior.crustRadiogenicGW-prior.surfaceHeatGW);
            CHECK(dc+dm+dr==prior.radiogenicGW-prior.surfaceHeatGW);
            CHECK(s->crustK>=288 && s->crustK<10000 && s->mantleK>=288 && s->mantleK<10000);
            CHECK(s->crustCarry>-100 && s->crustCarry<100);
            CHECK(s->mantleCarry>-17900 && s->mantleCarry<17900);
        }
        CHECK(layered.radiogenicGW==legacy.radiogenicGW);
        CHECK(!cap.mantleRadiogenicGW && !sink.crustRadiogenicGW && !passive.radiogenicGW);
        if (tick==174) CHECK(adjusted.mantleK==2030);
        if (tick==230) CHECK(adjusted.mantleK==1981);
    }
    CHECK(reverse);
    CHECK(legacy.mantleK==fit.mantleK && legacy.surfaceHeatGW==fit.surfaceHeatGW);
    CHECK(!legacy.crustK && !legacy.crustHeatGW && !legacy.crustRadiogenicGW);
    CHECK(layered.crustK==919 && layered.mantleK==1767 && layered.surfaceHeatGW==53536);
    CHECK(adjusted.coreK==3756 && adjusted.crustK==842 && adjusted.mantleK==1625);
    CHECK(adjusted.crustHeatGW==42796 && adjusted.surfaceHeatGW==47021);
    CHECK(adjusted.crustRadiogenicGW==4167 && adjusted.radiogenicGW==11906);
    auto invalid=[](auto operation) {
        try { operation(); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    CHECK(invalid([]{startInterior(-1,500,500);}));
    CHECK(invalid([]{startInterior(600,1001,500);}));
    CHECK(invalid([]{startInterior(600,500,-1);}));
    for (int outside:{249,3001}) {
        CHECK(invalid([&]{startInterior(600,1000,1000,outside,1000);}));
        CHECK(invalid([&]{startInterior(600,1000,1000,1000,outside);}));
    }
    for (int outside:{-1,2}) CHECK(invalid([&]{startInterior(600,1000,1000,1000,1000,outside);}));
    for (int outside:{-1,1001}) CHECK(invalid([&]{startInterior(600,1000,1000,1000,1000,1,outside);}));
    for (int outside:{249,3001}) CHECK(invalid([&]{startInterior(600,1000,1000,1000,1000,1,350,outside);}));
    auto prefix=startInterior(600,1000,1000);
    CHECK(invalid([&]{advanceInterior(prefix,2);}));
    CHECK(prefix.tick==0);
    CHECK(invalid([&]{advanceInterior(earth,513);}));
    CHECK(earth==replay);
}
