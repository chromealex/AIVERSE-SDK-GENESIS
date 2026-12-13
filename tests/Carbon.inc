{
    // A fresh fixation must not become an opening substrate for burial.
    auto box=startRedox(1000,1000,0,500);
    auto geo=startGeochemistry(100);
    advanceRedox(box,1000,1000,1000,1,100,0,5);
    CHECK(box.fixed==100 && box.oxidized==5 && box.carbon==595);
    advanceGeochemistry(geo,box,1000,0,1000,0,1000,0,1000,0);
    CHECK(geo.buriedCMmol==0 && box.carbon==595);
    advanceRedox(box,0,0,0,2,0,0,500);
    advanceGeochemistry(geo,box,1000,0,1000,0,1000,0,1000,500);
    CHECK(geo.buriedCMmol==5 && box.carbon==590);
    const auto data=plugins::json::parseOr(invoke("earthCarbon",R"({"interval":512})").data);
    CHECK(data["schema"].i64()==17 && data["experiment"].str()=="earthCarbon");
    const auto& end=data["history"].arr.back();
    const auto& biomass=end["biomass"];
    CHECK(biomass["livingMmol"].arr.size()==6);
    int total=biomass["detritusMmol"].i64();
    for (const auto& group:biomass["livingMmol"].arr) total+=group.i64();
    CHECK(total==end["cMmol"].i64() && total>0);
    CHECK(end["respiration"]["firstAerobicWork"].i64()>data["events"]["firstOxygen"].i64());
    CHECK(end["volcanicFlux"]["totalH2Mmol"].i64()>0);
    invoke("earthCarbon",R"({"assimilationPermille":1001})",false);
    invoke("earthCarbon",R"({"biomass":0})",false);
    invoke("earthComplexity",R"({"biomass":1})",false);
}
