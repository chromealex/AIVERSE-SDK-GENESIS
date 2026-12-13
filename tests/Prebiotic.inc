{
    const auto data=plugins::json::parseOr(invoke("earthPrebiotic","{}").data);
    CHECK(data["schema"].i64()==19 && data["experiment"].str()=="earthPrebiotic");
    const auto& rows=data["history"].arr;
    CHECK(rows.front()["prebiotic"]["firstPopulation"].i64()==-1);
    const auto& end=rows.back()["prebiotic"];
    CHECK(end["firstAssembly"].i64()>0 && end["firstCopy"].i64()>end["firstAssembly"].i64());
    CHECK(end["firstPopulation"].i64()>=end["firstAssembly"].i64()+11 && end["foundingDepth"].i64()>=3);
    const auto off=plugins::json::parseOr(invoke("earthPrebiotic",R"({"copyingPermille":0})").data);
    CHECK(off["history"].arr.back()["prebiotic"]["firstPopulation"].i64()==-1);
    CHECK(off["history"].arr.back()["planet"]["population"].i64()==0);
    invoke("earthPrebiotic",R"({"assemblySteps":0})",false);
    invoke("earthPrebiotic",R"({"fidelityPermille":1001})",false);
    invoke("earthOrigins",R"({"prebiotic":1})",false);
}
