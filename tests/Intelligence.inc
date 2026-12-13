{
    auto run=[](const char* args) {
        return plugins::json::parseOr(invoke("intelligence",args).data);
    };
    auto elements=plugins::json::parseOr(invoke("elements",R"({"elements":{"Og":17}})").data);
    CHECK(elements["elements"].arr.size()==118);
    CHECK(elements["elements"].arr.back()["availableMmol"].i64()==17);
    for (const auto& k:periodicTable) CHECK(elementIndex(k.symbol)==k.number-1);
    auto query=R"({"symbol":"C","equation":"H+ + CO3-2 = HCO3-","logActivitiesMilli":{"H+":-7000,"CO3-2":-5329,"HCO3-":-1000}})";
    auto sample=plugins::json::parseOr(invoke("chemistry",query).data);
    CHECK(sample["aqueous"].arr.front()["offsetMilli"].i64()==1000);
    auto og=plugins::json::parseOr(invoke("chemistry",R"({"symbol":"Og","atoms":10,"energyMilliEv":1000000000000})").data);
    CHECK(og["isolatedAtoms"]["thresholdMilliEv"].isNull() && og["isolatedAtoms"]["neutral"].i64()==10);
    for (auto invalid:{R"({"symbol":"Xx"})",R"({"symbol":"Ca","logActivitiesMilli":{}})",
                       R"({"symbol":"O","atoms":-1})",R"({"symbol":"H","allowEstimates":2})",
                       R"({"symbol":"C","equation":"H+ + CO3-2 = HCO3-","logActivitiesMilli":{"H+":-7000}})"})
        invoke("chemistry",invalid,false);
    auto earth=run("{}");
    const auto& events=earth["events"];
    CHECK(events["firstLife"].i64()>0 && events["firstOxygen"].i64()>events["firstLife"].i64());
    CHECK(events["planning"].i64()>events["learning"].i64());
    CHECK(events["cumulativeCulture"].i64()>events["planning"].i64());
    CHECK(earth["history"].arr.front()["oxygenPpm"].i64()==0);
    CHECK(earth["history"].arr.back()["transferPlan"].arr.size()==4);
    CHECK(earth["energyResidualJ"].i64()==0);
    CHECK(run(R"({"transmissionPermille":0})")["events"]["cumulativeCulture"].i64()==-1);
    CHECK(run(R"({"accessPermille":{"Fe":0}})")["events"]["multicellular"].i64()==-1);
    CHECK(run(R"({"elements":{"Mg":0}})")["events"]["firstOxygen"].i64()==-1);
    CHECK(run(R"({"elements":{"P":0}})")["events"]["firstLife"].i64()==-1);
    CHECK(run(R"({"rockPermille":1000})")["events"]["firstOxygen"].i64()==-1);
    CHECK(run(R"({"generations":0})")["history"].arr.size()==1);
    for (auto bad:{R"({"elements":{"Xx":1}})",R"({"accessPermille":{"Fe":-1}})",
                   R"({"elements":{"P":0,"P":1}})",R"({"elements":{"O":0},"oxygenPpm":1})",
                   R"({"elements":{"h":1}})",R"({"elements":{"H":10000001}})",
                   R"({"oxygenPpm":10,"pressurePa":0})",R"({"generations":513})",
                   R"({"alternatives":2})",R"({"elements":[]})",R"({"interval":0})",
                   R"({"rockPermille":1001})",R"({"pressurePa":1.1})"})
        invoke("intelligence",bad,false);
}
