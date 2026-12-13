{
    // Papadimitriou et al. table 3, total scale.
    const auto pk=marine_detail::coldConstants(273.15,35);
    CHECK(std::abs(pk.first-6.1267)<.00005 && std::abs(pk.second-9.3940)<.00005);
    const auto c=marineAlkalinity(2300,2100,35,-1,true);
    CHECK(c.valid && std::abs(c.phTotal-8.2636532844)<1.e-6);
    CHECK(std::abs(c.phSws-8.2568164753)<1.e-6 && std::abs(c.residualUmolKg)<1.e-8);
    CHECK(std::abs(c.co2UmolKg+c.bicarbonateUmolKg+c.carbonateUmolKg-2100)<1.e-9);
    CHECK(!marineAlkalinity(2300,2100,35,-1).valid);
    CHECK(!marineAlkalinity(2300,2100,32.999,-1,true).valid);
    CHECK(!marineAlkalinity(2300,2100,35,-1.922,true).valid);
    CHECK(marineAlkalinity(2300,2100,35,-1.921,true).valid);
    CHECK(marineAlkalinity(2300,2100,40,-2,true).valid);
    CHECK(!marineAlkalinity(2300,2100,40,-2.001,true).valid);
    CHECK(chemicalWorkLimit(271229,101325,1000,10000,1,981,1000000,true).valid);
    CHECK(!chemicalWorkLimit(271229,101325,1000,10000,1,981).valid);
    CHECK(!chemicalWorkLimit(271149,101325,1000,10000,1,981,1000000,true).valid);
    CHECK(!chemicalWorkLimit(272150,569,1000,10000,1,1000,1000000,true).valid);
    CHECK(chemicalWorkLimit(272150,570,1000,10000,1,1000,1000000,true).valid);

    auto gas=[](int t,int mode,int air=400) {
        return airSeaCarbon(t,101325,35000,100000,air,400-air,1000,1000000,mode);
    };
    CHECK(!gas(272150,0).valid && gas(272150,1).targetMmol==348);
    CHECK(gas(272150,1,0).targetMmol==349);
    CHECK(!gas(272149,1).valid && gas(271229,2).valid && !gas(271228,2).valid);
    for (auto [s,reported]:{std::pair{34,67600},{35,67240},{36,66890},{38,66200},{40,65510}}) {
        const auto v=airSeaCarbon(272150,101325,s*1000,100000,400,0,1000,1000000,1);
        CHECK(v.valid && std::abs(v.solubilityNano/1000.-reported)<5.01);
    }
    const auto f=openWaterCO2(-1,7,100);
    CHECK(f.valid && std::abs(f.fluxMmolM2Day-10.7314684)<.00001);
    CHECK(openWaterCO2(-1,7,-100).fluxMmolM2Day==-f.fluxMmolM2Day);
    CHECK(!openWaterCO2(-1.01,7,100).valid && !openWaterCO2(-1,3.9,100).valid);
    CHECK(!planetary::ocean::seaIceBrine(35,-4.9).valid);
    for (int s:{4,10,20,30,33,35,39}) {
        double previous=0;
        for (int j=0;j<=48;++j) {
            const auto v=planetary::ocean::seaIceBrine(s,-j/10.);
            CHECK(v.valid && v.iceKg>=previous && v.liquidWaterKg>=0);
            CHECK(std::abs(v.liquidWaterKg+v.saltKg+v.iceKg-1)<1.e-12);
            CHECK(std::abs(v.brineKg*v.salinityGKg-1000*v.saltKg)<1.e-12);
            previous=v.iceKg;
        }
    }
    auto brine=plugins::json::parseOr(invoke("seaIceBrine",R"({"salinity":35,"temperatureC":-4})").data);
    CHECK(brine["schema"].i64()==24 && std::abs(brine["latentJ"].num()-156346.414)<.001);
    invoke("earthCoupled",R"({"coldExchange":1})",false);
    invoke("earthColdOcean",R"({"coldChemistry":0})",false);
    invoke("earthColdOcean",R"({"salinityMilli":32999})",false);
    invoke("earthColdOcean",R"({"workLimitEnabled":0})",false);
    invoke("earthColdOcean",R"({"coldExchange":3})",false);
    invoke("earthColdOcean",R"({"salineFreezing":0})",false);
    invoke("earthColdOcean",R"({"extendedAlkalinity":0})",false);
    invoke("seaIceBrine",R"({"temperatureC":-3})",false);
    invoke("openWaterCO2",R"({"rmsWind10MS":7,"temperatureC":-1})",false);
    auto run=plugins::json::parseOr(invoke("earthColdOcean",R"({"generations":106,"sourceRegion":47,"seed":42,"iceFeedbackPermille":0})").data);
    const auto& end=run["history"].arr.back();
    CHECK(run["schema"].i64()==24 && end["processes"]["sourceWorkJ"].i64()>0);
    CHECK(end["coldOcean"]["extrapolatedK0Cells"].i64()==0);
}
