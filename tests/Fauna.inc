{
    auto rejectGrazer=[](auto operation) {
        try { operation(); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    auto examine=[&](const char* key) {
        World local;
        auto input=scenario(key);
        auto vegetation=foundBiosphere(local,input);
        auto grazer=found(local,Lineage::Deer);
        Fauna last{};
        int lived=0;
        for (int tick=0;tick<192;++tick) {
            CHECK(step(local,vegetation,input.planet));
            const auto& habitat=local.get<Biosphere>(vegetation);
            if (!communityCount(habitat.community,101)) {
                CHECK(rejectGrazer([&]{advanceFauna(local,grazer,habitat,input.planet);}));
                CHECK(rejectGrazer([&]{fauna(local.get<Population>(grazer),habitat,input.planet);}));
                break;
            }
            advanceFauna(local,grazer,habitat,input.planet);
            ++lived;
            const auto& pop=local.get<Population>(grazer);
            CHECK(pop.generation==lived);
            last=fauna(pop,habitat,input.planet);
            CHECK(last.legMm*10>=last.depthMm*9);
            CHECK(700<=last.limbPermille && last.limbPermille<=1700);
            CHECK(650<=last.eyePermille && last.eyePermille<=1650);
            CHECK(650<=last.earPermille && last.earPermille<=1650);
            for (int v:{last.hornPermille,last.webPermille,last.coatPermille})
                CHECK(v>=0 && v<=1000);
        }
        CHECK(lived==local.get<Population>(grazer).generation);
        return std::pair{last,lived};
    };
    auto referenceGrazer=examine("earth");
    CHECK(referenceGrazer==examine("earth") && referenceGrazer.second==192);
    auto earthForm=referenceGrazer.first;
    auto heavyForm=examine("superEarth").first;
    auto shore=examine("ocean").first;
    auto red=examine("redStar").first;
    auto locked=examine("locked");
    auto high=examine("alteredAir").first;
    CHECK(earthForm.trunkMm>850 && earthForm.trunkMm<1000);
    CHECK(heavyForm.legMm<earthForm.legMm && heavyForm.limbPermille>earthForm.limbPermille);
    CHECK(shore.webPermille>earthForm.webPermille && shore.tailMm>earthForm.tailMm);
    CHECK(red.earPermille>earthForm.earPermille && red.eyePermille>earthForm.eyePermille);
    // The dry locked world's grazers live in its best-lit ring: they last,
    // with ordinary eyes and the compact legs of a dry habitat.
    CHECK(locked.second==192 && locked.first.legMm<earthForm.legMm && locked.first.eyePermille<red.eyePermille);
    CHECK(high.neckMm>earthForm.neckMm && high.hornPermille>earthForm.hornPermille);

    // Vary food or competitor density on the same planet. The contrast is
    // tested on inherited distributions, before any body-shape adjustments.
    World local;
    auto input=scenario("earth");
    auto vegetation=foundBiosphere(local,input);
    auto control=found(local,Lineage::Deer);
    auto hungry=found(local,Lineage::Deer);
    auto crowded=found(local,Lineage::Deer);
    const auto& habitat=local.get<Biosphere>(vegetation);
    CHECK(rejectGrazer([&]{advanceFauna(local,control,habitat,input.planet);}));
    for (int tick=0;tick<64;++tick) {
        CHECK(step(local,vegetation,input.planet));
        Biosphere reduced=habitat, competitors=habitat;
        reduced.supply=Real{};
        competitors.community.grazers=Real::fromInt(1);
        advanceFauna(local,control,habitat,input.planet);
        advanceFauna(local,hungry,reduced,input.planet);
        advanceFauna(local,crowded,competitors,input.planet);
    }
    const auto& independent=local.get<Population>(control);
    CHECK(independent.reach.mean()>local.get<Population>(hungry).reach.mean());
    CHECK(independent.reach.mean()>local.get<Population>(crowded).reach.mean());
    CHECK(rejectGrazer([&]{advanceFauna(local,control,habitat,input.planet);}));
    CHECK(rejectGrazer([&]{advanceFauna(local,vegetation,habitat,input.planet);}));
    CHECK(independent.generation==64);
    local.destroy(control);
    CHECK(rejectGrazer([&]{advanceFauna(local,control,habitat,input.planet);}));
}
