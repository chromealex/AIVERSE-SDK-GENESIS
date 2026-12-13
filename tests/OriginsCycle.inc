{
    // One mmol of CO2 can fix one mmol C in a sealed, initially anoxic box.
    auto box=startRedox(0,1,7);
    advanceRedox(box,0,0,0,1,0,1,0,5,1000,true);
    CHECK(box.carbon==1 && box.hydrogen==5 && box.water==2 && box.methane==0);
    CHECK(box.oxygenPpm==0 && box.fixed==0 && box.chemoFixed==1 && box.anaerobicJ==80);
    CHECK(redoxElements(box)==box.initialElements && redoxPotentialJ(box)+box.workTotalJ==box.initialPotentialJ);
    auto split=startRedox(0,5,10);
    advanceRedox(split,0,0,0,1,0,5,0,0,500);
    CHECK(split.reduced==2 && split.chemoFixed==1 && split.hydrogen==0 && split.fixationCarry==500);
    auto ocean=startRedox(10,0,0,10);
    ocean.dissolvedOxygenMmol=3;
    ocean.oxygenPpm-=3;
    advanceRedox(ocean,0,0,1000,1,0,0,10,0,0,true);
    CHECK(ocean.oxidized==3 && ocean.oxygenPpm==7 && ocean.dissolvedOxygenMmol==0);
    const auto data=plugins::json::parseOr(invoke("earthOrigins",R"({"lightPermille":0})").data);
    CHECK(data["schema"].i64()==18 && data["experiment"].str()=="earthOrigins");
    const auto& end=data["history"].arr.back();
    CHECK(end["hydrothermal"]["firstFixation"].i64()>0 && end["oxygenPpm"].i64()==0);
    CHECK(end["biomass"]["livingMmol"].arr.at(1).i64()>0);
    CHECK(end["nutrients"]["nitrogen"]["boundMmol"].i64()>0);
    CHECK(end["oceanOxygen"]["totalMmol"].i64()==0);
    CHECK(end["membranes"]["sharesPpm"].arr.size()==3);
    invoke("earthOrigins",R"({"ventReservePermille":1001})",false);
    invoke("earthCarbon",R"({"membranes":1})",false);
}
