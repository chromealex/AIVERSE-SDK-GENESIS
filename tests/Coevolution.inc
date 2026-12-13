{
    auto run=[](const char* args) {
        return plugins::json::parseOr(invoke("coevolution",args).data);
    };
    auto start=run(R"({"generations":0})");
    CHECK(start["schema"].i64()==8 && start["firstLife"].i64()==-1);
    CHECK(start["history"].arr.size()==1 && start["count"].i64()==0);
    CHECK(start["history"].arr.front()["oxygenPpm"].i64()==0);
    CHECK(run(R"({"generations":0,"oxygenPermille":209})")["history"].arr.front()["oxygenPpm"].i64()==209000);
    auto vacuum=run(R"({"pressurePa":0,"oxygenPpm":210000})");
    for (const auto& h:vacuum["history"].arr)
        CHECK(h["oxygenPpm"].i64()==0 && h["carbonDioxidePpm"].i64()==0);
    auto dark=run(R"({"nicheMask":2,"lightPermille":0,"interval":1})");
    CHECK(dark["history"].arr.size()==193 && dark["status"].str()=="living");
    for (const auto& h:dark["history"].arr) {
        CHECK(h["oxygenPpm"].i64()==0 && h["fixedPpm"].i64()==0);
        CHECK(h["lines"].arr[0]["count"].i64()==0 && h["lines"].arr[2]["count"].i64()==0);
    }
    auto bare=run(R"({"gasLayer":1,"pressurePa":1000000,"temperatureC":65})");
    CHECK(bare["status"].str()=="never-emerged");
    CHECK(run(R"({"nicheMask":0})")["status"].str()=="never-emerged");
    auto earth=run("{}");
    CHECK(earth["history"].arr.back()["oxygenPpm"].i64()>0);
    CHECK(run(R"({"feedback":0})")["history"].arr.back()["oxygenPpm"].i64()==0);
    for (auto bad:{R"({"nicheMask":8})",R"({"interiorPermille":1001})",R"({"feedback":2})",
                   R"({"gasLayer":-1})",R"({"interval":0})",R"({"thresholdPermille":449})",
                   R"({"generations":513})",R"({"organs":1})",R"({"diet":"producer"})",
                   R"({"oxygenPermille":210,"oxygenPpm":0})",R"({"oxygenPermille":2147483647})"})
        invoke("coevolution",bad,false);
    invoke("physiology",R"({"nicheMask":7})",false);
}
