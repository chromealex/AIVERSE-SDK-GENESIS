{
    auto expectOriginError=[](auto operation) {
        try { operation(); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    auto normalized=[](const auto& frequencies) {
        Real sum{};
        for (auto f:frequencies) {
            CHECK(f>=Real{} && f<=Real::fromInt(1));
            sum+=f;
        }
        CHECK(sum>=Real::fromRatio(999999,1000000) && sum<=Real::fromRatio(1000001,1000000));
    };
    auto evolve=[&](const char* key,int temperatureC=15) {
        World w;
        auto env=scenario(key);
        env.planet.temperatureC=temperatureC;
        auto vegetation=foundBiosphere(w,env);
        auto id=foundOrigins(w);
        const auto& habitat=w.get<Biosphere>(vegetation);
        const auto& p=w.get<Origins>(id);
        CHECK(p==Origins{});
        auto founder=originForm(p);
        CHECK(!founder.bilateral && founder.segments==1 && !founder.appendages && !founder.sensors);
        CHECK(founder.feeding==OriginFeeding::Absorb);
        CHECK(expectOriginError([&]{advanceOrigins(w,id,habitat,env.planet);}));
        for (int tick=0;tick<192;++tick) {
            CHECK(step(w,vegetation,env.planet));
            const auto background=habitat.community.grazers;
            advanceOrigins(w,id,habitat,env.planet);
            CHECK(habitat.community.grazers==background);
            CHECK(p.generation==tick+1 && p.count>0);
            normalized(p.symmetry);
            normalized(p.feeding);
            normalized(p.limb);
            normalized(p.pairs);
            normalized(p.segments);
            normalized(p.sensors);
            normalized(p.size);
            auto body=originForm(p);
            CHECK(body.segments>=1 && body.segments<=8 && body.appendages<=12 && body.sensors<=8);
            CHECK((body.limb==OriginLimb::None)==(body.appendages==0));
            CHECK((body.reachMm==0)==(body.appendages==0));
            CHECK(body.bilateral==(body.lengthMm>body.widthMm));
            if (!tick) {
                CHECK(body==founder);
                CHECK(p.pairs[1]>Real{} && p.pairs[2]==Real{});
            }
        }
        CHECK(expectOriginError([&]{advanceOrigins(w,id,habitat,env.planet);}));
        CHECK(expectOriginError([&]{advanceOrigins(w,vegetation,habitat,env.planet);}));
        return p;
    };
    const auto normal=evolve("earth");
    CHECK(normal==evolve("earth"));
    const auto a=originForm(normal), heavy=originForm(evolve("superEarth"));
    const auto sea=originForm(evolve("ocean")), dim=originForm(evolve("redStar"));
    const auto dry=originForm(evolve("locked")), rich=originForm(evolve("alteredAir"));
    const auto cold=originForm(evolve("locked",-5));
    CHECK(a.bilateral && !heavy.bilateral && heavy.appendages>a.appendages);
    CHECK(sea.feeding==OriginFeeding::Filter && sea.limb==OriginLimb::Paddle);
    CHECK(dim.feeding==OriginFeeding::Hunt && dim.sensors>a.sensors);
    // The dry locked world's temperate ring grows smaller bodies; a frozen one
    // keeps only absorbers even under its star.
    CHECK(dry.lengthMm<a.lengthMm && dry.appendages<a.appendages);
    CHECK(!cold.appendages && cold.feeding==OriginFeeding::Absorb);
    CHECK(rich.segments>a.segments && rich.reachMm>a.reachMm);

    // Loss of the experimental population is absorbing even after rain returns.
    World w;
    auto env=scenario("earth");
    env.climate.rainMm=0;
    auto vegetation=foundBiosphere(w,env);
    auto id=foundOrigins(w);
    auto& habitat=w.get<Biosphere>(vegetation);
    for (int tick=0;tick<256;++tick) {
        if (tick==192) habitat.climate.rainMm=900;
        CHECK(step(w,vegetation,env.planet));
        advanceOrigins(w,id,habitat,env.planet);
        if (tick>=191) CHECK(!w.get<Origins>(id).count);
    }
    CHECK(w.get<Origins>(id).generation==256);
    CHECK(expectOriginError([&]{originForm(w.get<Origins>(id));}));
    w.destroy(id);
    CHECK(expectOriginError([&]{advanceOrigins(w,id,habitat,env.planet);}));
}
