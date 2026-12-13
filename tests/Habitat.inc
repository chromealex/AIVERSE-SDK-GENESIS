{
    // One reservoir, six independent climate controls, and two competing payoffs.
    const auto oneUnit=Real::fromInt(1);
    const auto halfStore=Real::fromRatio(1,2);
    const auto dryStore=Real{};
    Climate local{};
    Planet orbit{};
    CHECK(local.valid());
    for (auto [field,limit] : std::array{
            std::pair{&Climate::oceanPermille,1000},std::pair{&Climate::rainMm,6000},
            std::pair{&Climate::redPermille,1000},std::pair{&Climate::radiationPermille,5000},
            std::pair{&Climate::magneticPermille,5000},std::pair{&Climate::locked,1}}) {
        auto c=local;
        c.*field=-1;
        CHECK(!c.valid());
        c.*field=limit;
        CHECK(c.valid());
        c.*field=limit+1;
        CHECK(!c.valid());
    }

    auto cold=advanceHabitat(orbit,local,halfStore,0);
    auto warm=advanceHabitat(orbit,local,halfStore,6);
    auto repeatSeason=advanceHabitat(orbit,local,halfStore,12);
    CHECK(cold.heat<warm.heat && cold.light<warm.light && cold.water>warm.water);
    CHECK(cold.water==repeatSeason.water && cold.heat==repeatSeason.heat);
    CHECK(advanceHabitat(orbit,local,oneUnit,6).water>warm.water);
    auto lockedClimate=local;
    lockedClimate.locked=1;
    auto twilight=advanceHabitat(orbit,lockedClimate,halfStore,0);
    auto later=advanceHabitat(orbit,lockedClimate,halfStore,6);
    CHECK(twilight.light==later.light && twilight.heat==later.heat && twilight.light<cold.light);
    auto bare=local;
    bare.magneticPermille=0;
    CHECK(advanceHabitat(orbit,bare,halfStore,0).exposure>cold.exposure);
    bare.radiationPermille=0;
    CHECK(advanceHabitat(orbit,bare,halfStore,0).exposure==dryStore);
    auto thinAir=orbit;
    thinAir.carbonDioxidePpm=180;
    auto reduced=advanceHabitat(thinAir,local,halfStore,0);
    CHECK(reduced.light<cold.light && reduced.heat==cold.heat);

    auto wet=local;
    wet.rainMm=6000;
    CHECK(advanceHabitat(orbit,wet,oneUnit,0).water==oneUnit);
    auto oceanOnly=local;
    oceanOnly.oceanPermille=1000;
    oceanOnly.rainMm=0;
    CHECK(advanceHabitat(orbit,oceanOnly,dryStore,0).water==dryStore);

    auto sample=[&](Planet planet,Climate climate) {
        auto water=halfStore;
        Habitat h{};
        for (int tick=0;tick<192;++tick) {
            h=advanceHabitat(planet,climate,water,tick);
            water=h.water;
            CHECK(water>=dryStore && water<=oneUnit);
        }
        return h;
    };
    auto nominal=sample(orbit,local);
    auto normalCell=cellBudget(nominal,local,oneUnit);
    CHECK(normalCell.photo>normalCell.reserve && normalCell.reserve>dryStore);
    auto larger=cellBudget(nominal,local,Real::fromRatio(3,2));
    CHECK(larger.exchange>normalCell.exchange && larger.upkeep>normalCell.upkeep);
    auto redLight=local;
    redLight.redPermille=900;
    auto alternate=cellBudget(nominal,redLight,oneUnit);
    CHECK(alternate.photo<alternate.reserve && alternate.reserve==normalCell.reserve);
    auto dry=cellBudget(sample(orbit,oceanOnly),oceanOnly,oneUnit);
    CHECK(dry.photo==dryStore && dry.reserve==dryStore);
    auto dimPlanet=orbit;
    dimPlanet.lightPermille=400;
    auto arid=local;
    arid.rainMm=320;
    auto shaded=cellBudget(sample(dimPlanet,arid),arid,oneUnit);
    CHECK(shaded.reserve>shaded.photo && shaded.reserve<normalCell.reserve);

    auto rejects=[](auto operation) {
        try { operation(); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    CHECK(rejects([&] {advanceHabitat(orbit,local,oneUnit*2,0);}));
    CHECK(rejects([&] {advanceHabitat(orbit,local,halfStore,-1);}));
    CHECK(rejects([&] {cellBudget(nominal,local,dryStore);}));
    CHECK(rejects([&] {cellBudget({oneUnit*2,oneUnit,dryStore,dryStore},local,oneUnit);}));
}
