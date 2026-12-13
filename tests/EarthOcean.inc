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

// Two opposing transfers cancel in the net ledger. A wet route alone
// cannot guarantee migration, nor can a positive but fractional request.
{
    auto sample=[](int n,bool reciprocal,bool wet,int rate) {
        Habitats map{};
        map.tick=1;
        for (int i=0;i<32;++i) {
            map.cells[i].mask=0xffffffffULL;
            map.cells[i+32].mask=~map.cells[i].mask;
            map.cells[i].area=map.cells[i+32].area=32;
        }
        map.cells[10].liquid[0]=1000;
        if (wet) map.cells[11].liquid[0]=1000;
        BioInputs env{};
        env.carbon=env.nitrogen=env.phosphorus=env.light=1000;
        Biochemistry b{};
        b.regional=true;
        b.lines[0].bornAt=0;
        b.ecology.populations[{11,1}]={n,0};
        if (reciprocal) b.ecology.populations[{12,1}]={n,0};
        advanceRegionalLife(b,env,1,map,rate,0,0,0,0,0);
        return b.local;
    };
    auto r=sample(36,false,true,600);
    CHECK(r.pathPairs==1 && !r.overCapacityPairs && !r.eligiblePairs);
    r=sample(37,false,true,600);
    CHECK(r.eligiblePairs==1 && !r.grossMoved && !r.moved);
    r=sample(38,false,true,600);
    CHECK(r.grossMoved==1 && r.moved==1);
    r=sample(38,true,true,600);
    CHECK(r.eligiblePairs==2 && r.grossMoved==2 && !r.moved);
    r=sample(38,false,false,600);
    CHECK(r.overCapacityPairs==1 && !r.pathPairs && !r.grossMoved);
    r=sample(38,true,true,0);
    CHECK(r.eligiblePairs==2 && !r.grossMoved);
}
