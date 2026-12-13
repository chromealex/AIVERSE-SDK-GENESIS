{
    auto experiment=[](const char* args) {
        return plugins::json::parseOr(invoke("earthHistory",args).data);
    };
    const auto earth=experiment(R"({"mapInterval":256})");
    CHECK(earth["schema"].i64()==12 && earth["experiment"].str()=="earthHistory");
    const auto& start=earth["history"].arr.front();
    const auto& end=earth["history"].arr.back();
    CHECK(start["continents"]["map"].str().size()==64*32+31);
    CHECK(start["continents"]["map"].str()!=end["continents"]["map"].str());
    CHECK(end["planet"]["pressurePa"].i64()==98553);
    CHECK(end["planet"]["surfaceHeatGW"].i64()==46449);
    CHECK(end["planet"]["mantleK"].i64()==1647);
    CHECK(earth["energyResidualJ"].i64()==0 && earth["sinkResidualMilliJ"].i64()==0);
    const auto pulse=experiment(R"({"generations":2,"interval":1,"bombardmentPermille":0,"eruptionPermille":0,"pulses":[{"tick":1,"kind":"eruption","h2Mmol":100,"dimmingPermille":900}]})");
    CHECK(pulse["history"].arr.at(1)["clock"]["dimmingPermilleDays"].i64()==900*365);
    CHECK(pulse["history"].arr.at(2)["clock"]["peakDimmingPermille"].i64()==0);
    CHECK(pulse["history"].arr.at(2)["geology"]["externalH2Mmol"].i64()==100);
    for (auto bad:{R"({"heatDays":0})",R"({"stepDays":31})",R"({"geography":0,"mapInterval":1})",
                   R"({"shortEvents":-1})",R"({"heatTransportPermille":0})",R"({"dustDays":3651})"})
        invoke("earthHistory",bad,false);
    invoke("planetHistory",R"({"heatDays":10})",false);
}
