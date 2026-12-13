{
    auto experiment=[](const char* args) {
        return plugins::json::parseOr(invoke("geochemistry",args).data);
    };
    auto initial=experiment(R"({"generations":0})");
    CHECK(initial["schema"].i64()==10 && initial["elements"].arr.size()==118);
    CHECK(initial["history"].arr.front()["geology"]["ferrousMmol"].i64()==600000);
    auto pulse=experiment(R"({"oxygenPpm":1,"generations":1})");
    CHECK(pulse["events"]["firstOxygen"].i64()==0 && pulse["history"].arr.back()["oxygenPpm"].i64()==0);
    auto base=experiment(R"({"ironRate":0,"hydrogenRate":0,"cycles":0})");
    const auto legacy=plugins::json::parseOr(invoke("intelligence","{}").data);
    CHECK(base["events"]["firstOxygen"].i64()==legacy["events"]["firstOxygen"].i64());
    CHECK(base["history"].arr.back()["oxygenPpm"].i64()==legacy["history"].arr.back()["oxygenPpm"].i64());
    auto active=experiment("{}");
    CHECK(active["events"]["firstOxygen"].i64()>base["events"]["firstOxygen"].i64());
    CHECK(active["energyResidualJ"].i64()==0 && active["sinkResidualMilliJ"].i64()==0);
    const auto& last=active["history"].arr.back()["geology"];
    CHECK(last["geologicalOxygenMmol"].i64()==150000);
    CHECK(last["rockCO2Mmol"].i64()>0 && last["buriedCMmol"].i64()>0);
    const auto joint=experiment(R"({"generations":4,"pulses":[{"kind":"impact","tick":2,"dimmingPermille":750,"phosphorusMmol":150},{"kind":"eruption","tick":2,"h2Mmol":200,"co2Mmol":400}]})");
    const auto& at=joint["history"].arr.at(1);
    CHECK(at["tick"].i64()==2 && at["geology"]["effectiveLightPermille"].i64()==250);
    CHECK(at["geology"]["totalPMmol"].i64()==1150 && at["geology"]["externalH2Mmol"].i64()==200);
    CHECK(joint["energyResidualJ"].i64()==0 && joint["sinkResidualMilliJ"].i64()==0);
    invoke("geochemistry",R"({"pulses":[{"kind":"impact","tick":1,"h2Mmol":1}]})",false);
    invoke("geochemistry",R"({"pulses":[{"kind":"eruption","tick":1,"tick":2}]})",false);
    auto salt=experiment(R"({"generations":1,"interiorPermille":0,"elements":{"Na":500000,"Cl":500000},"settlingPermille":{"Na":0,"Cl":0},"solutePermille":{"Na":1000,"Cl":1000}})");
    CHECK(salt["history"].arr.back()["geology"]["waterActivityPermille"].i64()==500);
    for (auto bad:{R"({"elements":{"Fe":1}})",R"({"elements":{"O":100}})",
                   R"({"settlingPermille":{"P":1}})",R"({"releasePermille":{"Na":-1}})",
                   R"({"solutePermille":{"Qq":1}})",R"({"hydrogenRate":10001})",
                   R"({"ferrousMmol":1000001})",R"({"cycles":2})",R"({"recyclingPermille":1001})"})
        invoke("geochemistry",bad,false);
    invoke("intelligence",R"({"ironRate":1})",false);
}
