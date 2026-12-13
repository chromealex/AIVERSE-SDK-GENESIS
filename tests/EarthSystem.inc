{
    auto systemRun=[](const char* args) {
        return plugins::json::parseOr(invoke("earthSystem",args).data);
    };
    const auto earth=systemRun(R"({"mapInterval":256})");
    CHECK(earth["schema"].i64()==13 && earth["experiment"].str()=="earthSystem");
    const auto& end=earth["history"].arr.back();
    const auto& p=end["planet"];
    CHECK(p["crustK"].i64()>0 && p["crustK"].i64()<p["mantleK"].i64());
    CHECK(p["radiogenicGW"].i64()==p["crustRadiogenicGW"].i64()+p["mantleRadiogenicGW"].i64());
    CHECK(end["regional"]["landMilliK"].arr.size()==32 && end["regional"]["oceanMilliK"].arr.size()==32);
    CHECK(end["regional"]["minMilliK"].i64()<end["regional"]["maxMilliK"].i64());
    const auto& d=end["outgassing"];
    CHECK(d["totalPa"].i64()>0 && d["nitrogenPa"].i64()+d["totalPa"].i64()==4000);
    CHECK(p["pressurePa"].i64()+p["lostPa"].i64()==101400+d["totalPa"].i64());
    CHECK(earth["energyResidualJ"].i64()==0 && earth["sinkResidualMilliJ"].i64()==0);
    auto legacy=systemRun(R"({"regionalClimate":0,"outgasPermille":0,"splitCrust":0})");
    CHECK(legacy["history"].arr.back()["planet"]["surfaceHeatGW"].i64()==46449);
    CHECK(legacy["history"].arr.back()["oxygenPpm"].i64()==18807);
    for (auto bad:{R"({"splitCrust":2})",R"({"crustSharePermille":1001})",R"({"outgasPermille":-1})",
                   R"({"geography":0})",R"({"transportPermille":1001})",R"({"mantleNitrogenPa":-1})",
                   R"({"co2Stock":999999})",R"({"pressurePa":10000000})"})
        invoke("earthSystem",bad,false);
    invoke("earthHistory",R"({"regionalClimate":1})",false);
}
