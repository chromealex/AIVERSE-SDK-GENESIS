{
    auto sample=plugins::json::parseOr(invoke("marineAlkalinity",
        R"({"taUmolKg":2300,"dicUmolKg":2000,"salinity":35,"temperatureC":25})").data);
    CHECK(sample["valid"].boolean() && std::abs(sample["phTotal"].num()-8.04699774)<1e-6);
    auto gas=plugins::json::parseOr(invoke("atmosphericColumn",
        R"({"areaM2":1,"gravityMS2":9.80665,"co2Mmol":142800,"otherDryMmol":356857200,"otherDryMolarG":28.96})").data);
    CHECK(gas["forcingWm2"].isNull() && std::abs(gas["co2Ppm"].num()-400)<1e-8);
    auto seasonData=plugins::json::parseOr(invoke("earthSeason",
        R"({"column":{"areaM2":1,"gravityMS2":9.80665,"co2Mmol":199920,"otherDryMmol":356800080,"otherDryMolarG":28.96,"modernEarth":true,"referencePpm":280,"meanN2OPpb":320}})").data);
    CHECK(seasonData["schema"].i64()==22 && seasonData["liquidDays"].arr.size()==32);
    CHECK(std::abs(seasonData["forcingWm2"].num()-3.79538561152)<1e-8);
    CHECK(seasonData["maxResidualWm2"].num()<1e-7);
    invoke("earthSeason",R"({"days":31})",false);
    invoke("earthSeason",R"({"column":{},"forcingWm2":0})",false);
    invoke("earthSeason",R"({"years":1.5})",false);
    invoke("earthSeason",R"({"years":1,"years":2})",false);
    invoke("earthSeason",R"({"landMap":".."})",false);
    invoke("marineAlkalinity",R"({"salinity":35})",false);
    invoke("atmosphericColumn",R"({"co2Ppm":400})",false);
}
