{
    auto solve=[](double t,double s=35.) {
        return marineAlkalinity(2300,2100,s,t,true,{true});
    };
    for (double s:{33.,35.,40.}) {
        for (double edge:{0.,25.}) {
            const auto v=solve(edge,s);
            CHECK(v.valid && v.coldWeight==(edge==0));
            for (double dt:{-.001,.001}) {
                const auto near=solve(edge+dt,s);
                CHECK(near.valid && std::abs(near.phTotal-v.phTotal)<.0001);
                CHECK(std::abs(near.phSws-v.phSws)<.0001);
            }
        }
        auto prev=solve(-1,s);
        for (int i=-9;i<=300;++i) {
            const auto v=solve(i/10.,s);
            CHECK(v.valid && std::abs(v.residualUmolKg)<1.e-8);
            CHECK(v.coldWeight<=prev.coldWeight && v.phTotal<prev.phTotal);
            CHECK(std::abs(v.co2UmolKg+v.bicarbonateUmolKg+v.carbonateUmolKg-2100)<1.e-8);
            prev=v;
        }
    }
    CHECK(solve(12.5).coldWeight==.5 && !solve(-2).valid && !solve(12,32.999).valid);
    CHECK(solve(-1).phTotal==marineAlkalinity(2300,2100,35,-1,true).phTotal);
    CHECK(solve(25).phTotal==marineAlkalinity(2300,2100,35,25).phTotal);
    // PyCO2SYS 1.8.3.4, Lee total boron, options 18 and 15 respectively.
    auto low=marineAlkalinity(2300,2100,35,-1,true,{true,2,10});
    auto high=marineAlkalinity(2300,2100,35,25,true,{true,2,10});
    CHECK(low.valid && std::abs(low.phTotal-8.2587710881)<1.e-7);
    CHECK(high.valid && std::abs(high.phTotal-7.8542735253)<1.e-7);
    CHECK(std::abs(low.phosphateAlk-2.1107931301)<1.e-7 && std::abs(high.silicateAlk-.2849497118)<1.e-7);
    CHECK(!marineAlkalinity(2300,2100,35,2,true,{true,-1,0}).valid);
    CHECK(!marineAlkalinity(2300,2100,35,2,true,{true,1,-1}).valid);
    invoke("coldAlkalinity",R"({"salinity":35,"taUmolKg":2300,"dicUmolKg":2100,"temperatureC":12,"phosphateUmolKg":1})",false);
    invoke("oceanAlkalinity",R"({"salinity":35,"taUmolKg":2300,"dicUmolKg":2100,"temperatureC":12,"silicateUmolKg":1})",false);
    invoke("earthColdOcean",R"({"continuousCarbonate":1})",false);
    invoke("earthOceanBalance",R"({"continuousCarbonate":2})",false);
    invoke("earthOceanBalance",R"({"coldChemistry":0,"coldExchange":0,"coldWork":0})",false);
    auto sample=plugins::json::parseOr(invoke("oceanAlkalinity",
        R"({"salinity":35,"taUmolKg":2300,"dicUmolKg":2100,"temperatureC":-1,"phosphateUmolKg":2,"silicateUmolKg":10})").data);
    CHECK(sample["schema"].i64()==25 && sample["nutrientsSupplied"].boolean());
    CHECK(std::abs(sample["phTotal"].num()-low.phTotal)<1.e-10);
    auto run=plugins::json::parseOr(invoke("earthOceanBalance",R"({"generations":4})").data);
    CHECK(run["schema"].i64()==25 && run["settings"]["continuousCarbonate"].i64()==1);
}
