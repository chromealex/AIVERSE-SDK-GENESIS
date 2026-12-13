{
    auto input=processesEarth();
    CHECK(input.history.process.processes && input.history.prebiotic);
    const auto data=plugins::json::parseOr(invoke("earthProcesses",R"({"generations":40,"mapInterval":40})").data);
    CHECK(data["schema"].i64()==20 && data["experiment"].str()=="earthProcesses");
    const auto& p=data["history"].arr.back()["processes"];
    CHECK(p["chemicalTicks"].i64()==160 && p["copyTicks"].i64()==80);
    CHECK(p["openingC"].arr.size()==64 && p["remainingH2"].arr.size()==64);
    CHECK(p["usableJ"].i64()>0 && p["unavailableJ"].i64()>0);
    invoke("earthProcesses",R"({"chemistrySteps":0})",false);
    invoke("earthProcesses",R"({"sourceRegion":65})",false);
    invoke("earthProcesses",R"({"prebiotic":0})",false);
    invoke("earthPrebiotic",R"({"processes":1})",false);

    auto box=startRedox(0,20,20);
    const auto old=box;
    DarkAllocation amounts{5,3,200};
    bool rejected=false;
    try { advanceRedox(box,0,0,0,1,0,8,0,0,100,false,&amounts); }
    catch (const std::invalid_argument&) { rejected=true; }
    CHECK(rejected && box==old);
    amounts.reduced=2;
    advanceRedox(box,0,0,0,1,0,8,0,0,100,false,&amounts);
    CHECK(box.carbonDioxide==13 && box.hydrogen==2 && box.methane==2 && box.carbon==5);
    CHECK(redoxElements(box)==old.initialElements && box.anaerobicJ==662);
}
