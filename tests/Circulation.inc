{
    auto run=[](const char* args) {
        return plugins::json::parseOr(invoke("earthCirculation",args).data);
    };
    const auto earth=run(R"({"mapInterval":256})");
    CHECK(earth["schema"].i64()==14 && earth["experiment"].str()=="earthCirculation");
    const auto& end=earth["history"].arr.back();
    const auto& air=end["air"];
    const auto& life=end["ecosystems"];
    CHECK(air["evaporationTotal"].i64()>0);
    CHECK(air["evaporationTotal"].i64()==air["precipitationTotal"].i64()+air["vapourTotal"].i64());
    CHECK(end["ocean"]["heatMoved"].i64()>0 && end["ocean"]["heatFlux"].arr.size()==31);
    CHECK(end["crust"]["crustMassZg"].i64()!=earth["history"].arr.front()["crust"]["crustMassZg"].i64());
    CHECK(life["occupied"].i64()>0 && life["occupied"].i64()<=64);
    int population=0;
    for (const auto* key:{"photo","chemical","ammonia","methane"}) {
        CHECK(life[key].arr.size()==64);
        for (const auto& value:life[key].arr) population+=int(value.i64());
    }
    CHECK(population==end["planet"]["population"].i64());
    CHECK(earth["energyResidualJ"].i64()==0 && earth["sinkResidualMilliJ"].i64()==0);
    const auto empty=run(R"({"waterPermille":0,"generations":64})");
    CHECK(empty["history"].arr.back()["ecosystems"]["occupied"].i64()==0);
    for (const auto* bad:{R"({"splitCrust":0})",R"({"regionalClimate":0})",R"({"rotationPermille":5001})",
                          R"({"currentPermille":-1})",R"({"airPermille":1001})",R"({"regionalLife":2})",
                          R"({"migrationPermille":1001})",R"({"crustEvolutionPermille":-1})"})
        invoke("earthCirculation",bad,false);
    invoke("earthSystem",R"({"airPermille":1})",false);
}
