{
    auto run=[](const std::string& args) {
        return plugins::json::parseOr(invoke("biosphere",args).data);
    };
    for (auto preset : {"earth","superEarth","ocean","redStar","locked","alteredAir"}) {
        const auto args=std::string("{\"preset\":\"")+preset+"\"}";
        auto result=run(args);
        CHECK(result["schema"].i64()==4 && result["generation"].i64()==192);
        CHECK(result["biosphere"]["preset"].str()==preset && result["history"].arr.size()==17);
        const auto& last=result["history"].arr.back();
        CHECK(last["generation"].i64()==192 && last["alive"].i64()>0);
        CHECK(last["alive"].i64()+last["extinct"].i64()==int(result["lines"].arr.size()));
        CHECK(result["growth"]["branchCount"].i64()>0);
        CHECK(plugins::json::dump(result)==plugins::json::dump(run(args)));
        auto zero=run(std::string("{\"generations\":0,\"preset\":\"")+preset+"\"}");
        CHECK(zero["history"].arr.size()==1 && zero["lines"].arr.size()==1);
        CHECK(zero["lines"].arr[0]["count"].i64()==3500);
    }
    auto base=run("{}");
    auto heavy=run(R"({"preset":"superEarth"})");
    CHECK(base["growth"]["leaderMm"].i64()>heavy["growth"]["leaderMm"].i64());
    CHECK(base["biosphere"]["producersMilli"].i64()!=heavy["biosphere"]["producersMilli"].i64());
    CHECK(base["biosphere"]["photoShareMilli"].i64()>500);
    CHECK(run(R"({"preset":"redStar"})")["biosphere"]["photoShareMilli"].i64()<500);
    auto dryRun=run(R"({"rainMm":0})");
    CHECK(dryRun["growth"].isNull() && dryRun["biosphere"]["alive"].i64()==0);
    CHECK(dryRun["biosphere"]["supplyMilli"].i64()==0);
    auto custom=run(R"({"rainMm":1800,"preset":"ocean","generations":13})");
    CHECK(custom["biosphere"]["rainMm"].i64()==1800 && custom["history"].arr.size()==3);
    CHECK(custom["history"].arr.back()["generation"].i64()==13);
    for (auto bad : {R"({"preset":"other"})",R"({"preset":null})",R"({"locked":-1})",
                     R"({"redPermille":1001})",R"({"rainMm":6001})",R"({"oceanPermille":1001})",
                     R"({"radiationPermille":5001})",R"({"magneticPermille":-1})",
                     R"({"generations":513})",R"({"lineage":"human"})",R"({"diet":"grazer"})"})
        invoke("biosphere",bad,false);
    invoke("grow",R"({"preset":"earth"})",false);
    World w;
    auto input=scenario("earth");
    auto id=foundBiosphere(w,input);
    CHECK(step(w,id,input.planet));
    auto& bio=w.get<Biosphere>(id);
    auto water=bio.habitat.water;
    bio.climate.rainMm=-1;
    CHECK(!step(w,id,input.planet));
    CHECK(w.get<Population>(id).generation==1 && bio.habitat.water==water);
    bio.climate.rainMm=0;
    for (int tick=1;tick<maxGenerations;++tick) CHECK(step(w,id,input.planet));
    CHECK(!step(w,id,input.planet) && bio.community.alive==0);
    w.destroy(id);
    CHECK(!step(w,id,input.planet));
}
