{
    auto run=[](const char* args) {
        return plugins::json::parseOr(invoke("earthComplexity",args).data);
    };
    const auto d=run(R"({"mapInterval":256})");
    const auto& end=d["history"].arr.back();
    CHECK(d["schema"].i64()==16 && d["experiment"].str()=="earthComplexity");
    CHECK(end["inheritance"]["sharesPpm"].arr.size()==8);
    CHECK(end["development"]["rolesPpm"].arr.size()==5);
    const auto& web=end["foodWeb"];
    CHECK(web["predatorsByRegion"].arr.size()==64);
    CHECK(web["firstHerbivore"].i64()>0 && web["firstPredator"].i64()>web["firstHerbivore"].i64());
    int total=web["herbivores"].i64()+web["predators"].i64();
    for (const auto& line : end["lines"].arr) total+=line["count"].i64();
    CHECK(total==end["planet"]["population"].i64());
    const auto isolated=run(R"({"variationPermille":0})");
    CHECK(isolated["history"].arr.back()["foodWeb"]["firstHerbivore"].i64()==-1);
    const auto basal=run(R"({"feedingPermille":0})");
    CHECK(!basal["history"].arr.back().find("foodWeb"));
    invoke("earthComplexity",R"({"variationPermille":1001})",false);
    invoke("earthComplexity",R"({"development":0})",false);
}
