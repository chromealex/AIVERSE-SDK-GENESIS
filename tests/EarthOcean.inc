{
    auto inputs=oceanEarth();
    CHECK(inputs.history.process.ocean.marine==1);
    const auto data=plugins::json::parseOr(invoke("earthOcean",
        R"({"sourceRegion":47,"sourceRegion2":53,"chemicalCapacity":80,"generations":64,"mapInterval":64})").data);
    CHECK(data["schema"].i64()==21 && data["experiment"].str()=="earthOcean");
    const auto& end=data["history"].arr.back();
    const auto& ocean=end["marine"];
    CHECK(ocean["airMmol"].i64()+ocean["aqueousMmol"].i64()==end["co2Mmol"].i64());
    CHECK(ocean["sources"].arr.size()==2 && ocean["flux"].arr.size()==64);
    CHECK(ocean["sources"].arr[0]["firstPopulation"].i64()>0);
    CHECK(ocean["sources"].arr[1]["firstPopulation"].i64()>0);
    invoke("earthOcean",R"({"salinityMilli":999})",false);
    invoke("earthOcean",R"({"sourceRegion":47,"sourceRegion2":47})",false);
    invoke("earthOcean",R"({"sourceRegion":47,"sourceRegion3":53})",false);
    invoke("earthOcean",R"({"sourceRegion2":47})",false);
    invoke("earthOcean",R"({"processes":0})",false);
    invoke("earthProcesses",R"({"marine":1})",false);
    auto box=startRedox(0,20,20);
    DarkAllocation airOnly{0,0,0,20};
    advanceRedox(box,1000,1000,0,1,1000,10,0,0,0,false,&airOnly);
    CHECK(!box.fixed && box.carbonDioxide==20 && !box.oxygenPpm);
}
