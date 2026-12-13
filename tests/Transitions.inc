{
    // At 3 ppm from the start, eleven updates make twelve consecutive states.
    // The following exposure consumes all oxygen. Keep the historical onset
    // but clear the current run. Later production starts a new episode.
    auto sinks=startSinks(12,0);
    auto box=startRedox(3,400000,0);
    auto ox=startOxygenation(sinks,3,0);
    for (int tick=1;tick<=24;++tick) {
        advanceRedox(box,1000,tick==13 ? 3 : 0,0,tick,1000,0);
        advanceOxygenation(ox,sinks,box,1000,0,1000,1000,tick==12 ? 1000 : 0);
        CHECK(ox.firstCrossing==0);
        CHECK(ox.firstSustained==(tick<11 ? -1 : 0));
        CHECK(ox.drops==(tick<12 ? 0 : 1));
        CHECK(ox.persistentSince()==(tick==11 ? 0 : tick==24 ? 13 : -1));
        CHECK(ox.firstProduction==(tick<13 ? -1 : 13));
        CHECK(ox.shieldedMmol==(tick<12 ? 12 : 0));
        CHECK(ox.releasedMmol==(tick==12 ? 12 : 0));
        CHECK(ox.producedMmol+3==box.oxygenPpm+ox.consumedMmol);
    }
    auto run=[](const char* args) {
        return plugins::json::parseOr(invoke("earthTransitions",args).data);
    };
    const auto earth=run(R"({"mapInterval":256})");
    CHECK(earth["schema"].i64()==15 && earth["experiment"].str()=="earthTransitions");
    const auto& end=earth["history"].arr.back();
    const auto& o=end["oxygenation"];
    CHECK(o["firstProduction"].i64()>0 && o["firstProduction"].i64()<o["firstCrossing"].i64());
    CHECK(o["producedMmol"].i64()==o["consumedMmol"].i64()+end["oxygenPpm"].i64());
    CHECK(end["spatialChemistry"]["totalMmol"].i64()==end["geology"]["dissolvedPMmol"].i64());
    CHECK(end["spatialChemistry"]["dissolvedPMmol"].arr.size()==64);
    CHECK(end["isolation"]["markerPermille"].arr.size()==64 && end["isolation"]["fstDefined"].i64());
    CHECK(end["multicellularity"]["sharesPpm"].arr.size()==3);
    const auto noCooperation=run(R"({"cooperationPermille":0})");
    CHECK(noCooperation["history"].arr.back()["multicellularity"]["firstDifferentiation"].i64()==-1);
    invoke("earthTransitions",R"({"exposedIronPermille":1001})",false);
    invoke("earthTransitions",R"({"driftPermille":-1})",false);
    invoke("earthCirculation",R"({"spatialChemistry":1})",false);
}
