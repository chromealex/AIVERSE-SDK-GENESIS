{
    auto history=[](const char* args) {
        return plugins::json::parseOr(invoke("planetHistory",args).data);
    };
    const auto full=history("{}");
    CHECK(full["schema"].i64()==11 && full["experiment"].str()=="planetHistory");
    const auto& start=full["history"].arr.front()["planet"];
    const auto& end=full["history"].arr.back()["planet"];
    CHECK(start["ageMilliMa"].i64()==0 && end["ageMilliMa"].i64()==4540000);
    CHECK(end["coreK"].i64()<start["coreK"].i64());
    CHECK(end["longitudeA"].i64()!=start["longitudeA"].i64());
    CHECK(end["pressurePa"].i64()+end["lostPa"].i64()==101400);
    CHECK(end["luminosityPermille"].i64()==1000);
    CHECK(full["energyResidualJ"].i64()==0 && full["sinkResidualMilliJ"].i64()==0);
    const auto fixed=history(R"({"mobilityPermille":0,"dynamoPermille":0,"escapePermille":0,"bombardmentPermille":0,"eruptionPermille":0})");
    const auto& last=fixed["history"].arr.back()["planet"];
    CHECK(last["longitudeA"].i64()==start["longitudeA"].i64() && !last["magneticPermille"].i64());
    CHECK(!last["lostPa"].i64() && !last["impactCount"].i64() && !last["eruptionCount"].i64());
    for (auto bad:{R"({"seed":-1})",R"({"escapePermille":1001})",R"({"gravityMilliG":0})",
                   R"({"orbitMilliAu":499})",R"({"iceFeedbackPermille":-1})",R"({"pressurePa":0})"})
        invoke("planetHistory",bad,false);
    invoke("geochemistry",R"({"mobilityPermille":0})",false);
}
