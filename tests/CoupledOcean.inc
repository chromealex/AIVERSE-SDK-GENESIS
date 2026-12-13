{
    auto o=coupledOceanEarth().history.process.ocean;
    const int tf=surfaceFreezingMilliK(o);
    CHECK(tf==271229);
    o.salinityMilli=5000;
    CHECK(surfaceFreezingMilliK(o)>tf && surfaceFreezingMilliK(o)<273150);
    o.salinityMilli=40000;
    CHECK(surfaceFreezingMilliK(o)<tf);
    CHECK(localCarbonate(2000,1000,2300,273150,35000,true,true).valid);
    CHECK(!localCarbonate(2000,1000,2300,273149,35000,true,true).valid);
    Continents m{};
    m.tick=0;
    m.rows.fill(0xffffffffu);
    RegionalClimate r{};
    advanceRegional(r,m,0,tf,101325,900,1000,tf);
    CHECK(r.landIcePermille[0]==900 && r.oceanIcePermille[0]==0);
    CHECK(r.oceanLiquidPermille[0]==900 && regionalLiquid(r,m)==450);
    r.oceanMilliK.fill(tf-1);
    measureRegional(r,m);
    CHECK(r.oceanIcePermille[0]==900 && regionalLiquid(r,m)==0 && regionalLiquid(r,m,1)==450);
    r.pressurePa=500;
    CHECK(regionalLiquid(r,m,1)==0);
    CHECK(!localCarbonate(2000,1000,2300,tf,35000,true,true).valid);
    for (int c:{0,1,2000,10000}) {
        auto a=localCarbonate(c,1000,2300,298150,35000,true,true);
        CHECK(a.valid && a.co2Mmol+a.bicarbonateMmol+a.carbonateMmol==c);
        CHECK(!a.residualNano && std::min({a.co2Mmol,a.bicarbonateMmol,a.carbonateMmol})>=0);
    }
    invoke("earthOcean",R"({"salineFreezing":1})",false);
    invoke("earthCoupled",R"({"salinityMilli":4999})",false);
    invoke("earthCoupled",R"({"salinityMilli":3999,"extendedAlkalinity":0})",false);
    invoke("earthCoupled",R"({"marine":0})",false);
    invoke("earthCoupled",R"({"carbonateEnabled":0})",false);
    invoke("earthCoupled",R"({"extendedAlkalinity":2})",false);
    invoke("earthCoupled",R"({"salineFreezing":-1})",false);
    auto result=plugins::json::parseOr(invoke("earthCoupled",R"({"generations":4})").data);
    CHECK(result["schema"].i64()==23 && result["experiment"].str()=="earthCoupled");
    CHECK(result["history"].arr.back()["coupling"]["seaFreezingMilliK"].i64()==tf);
}
