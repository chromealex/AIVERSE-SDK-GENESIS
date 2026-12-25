{
    using Feed=OriginFeeding;
    auto rejected=[](auto operation) {
        try { operation(); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    Habitat habitat{Real::fromRatio(7,10),Real::fromRatio(66,100),Real::fromInt(15),Real::fromRatio(1,5)};
    Cell rich{Real::fromRatio(8,10),Real::fromRatio(16,100),Real::fromRatio(65,100),Real::fromRatio(3,10)};
    auto baseline=founders();
    CHECK(rejected([&]{ reserveFood(baseline,Feed::Graze,1); }));
    advanceCommunity(baseline,habitat,rich,0);
    CHECK(rejected([&]{ reserveFood(baseline,Feed::Graze,-1); }));
    CHECK(rejected([&]{ reserveFood(baseline,static_cast<Feed>(99),1); }));
    CHECK(!baseline.pending);
    auto control=baseline;
    advanceCommunity(control,habitat,rich,1);
    auto empty=baseline;
    CHECK(reserveFood(empty,Feed::Filter,0)==Feedback{});
    advanceCommunity(empty,habitat,rich,1);
    CHECK(empty.ecology.populations==control.ecology.populations && empty.detritus==control.detritus);

    // Every diet can take at most its own stock. Before settlement only the
    // uncommitted availability changes, never the counts or the fractional carry.
    for (auto feed : {Feed::Absorb,Feed::Graze,Feed::Filter,Feed::Hunt}) {
        auto c=baseline;
        const int stock=availableFood(c,feed);
        CHECK(stock>0);
        const auto meal=reserveFood(c,feed,stock+250);
        CHECK(meal.requested==stock+250 && meal.taken()==stock && meal.returned==stock/3);
        CHECK(meal.detritus==(feed==Feed::Absorb ? stock : 0));
        CHECK(meal.producers==(feed==Feed::Graze ? stock : 0));
        CHECK(meal.recyclers==(feed==Feed::Filter ? stock : 0));
        CHECK(meal.grazers==(feed==Feed::Hunt ? stock : 0));
        CHECK(!availableFood(c,feed) && c.pending==meal);
        CHECK(rejected([&]{ reserveFood(c,Feed::Hunt,1); }));
        CHECK(rejected([&]{ advanceCommunity(c,habitat,rich,0); }));
        CHECK(c.ecology.populations==baseline.ecology.populations && c.detritus==baseline.detritus);
        CHECK(c.pending==meal);
        advanceCommunity(c,habitat,rich,1);
        CHECK(!c.pending && c.detritus>=0);
        CHECK(c.ecology.populations!=control.ecology.populations);
        for (const auto& pair:c.ecology.populations) CHECK(pair.second.count>=0);
        if (feed==Feed::Absorb) {
            CHECK(c.detritus<control.detritus && c.recyclers<control.recyclers);
        } else {
            CHECK(!availableFood(c,feed));
            if (feed==Feed::Graze) CHECK(!c.alive && c.lines[0].died==2 && c.grazers<control.grazers);
            if (feed==Feed::Filter) CHECK(c.producers<control.producers);
            if (feed==Feed::Hunt) CHECK(c.predators<control.predators && c.producers>control.producers);
            const auto starved=reserveFood(c,feed,200);
            CHECK(!starved.taken() && !starved.returned);
            advanceCommunity(c,habitat,rich,2);
            CHECK(!availableFood(c,feed));
        }
    }

    // A non-divisible grazing request must be fully assigned, without resetting
    // the engine's fractional populations on either side of a lineage split.
    auto split=baseline;
    for (int tick=1;tick<24;++tick) advanceCommunity(split,habitat,rich,tick);
    CHECK(split.used==2);
    auto expected=split;
    const int first=137*communityCount(split,1)/availableFood(split,Feed::Graze);
    expected.ecology.populations.at({1,1}).count-=first;
    expected.ecology.populations.at({1,2}).count-=137-first;
    expected.detritus+=137/3;
    CHECK(reserveFood(split,Feed::Graze,137).producers==137);
    for (int tick=24;tick<28;++tick) {
        advanceCommunity(split,habitat,rich,tick);
        advanceCommunity(expected,habitat,rich,tick);
        CHECK(split.ecology.populations==expected.ecology.populations);
        CHECK(split.lines==expected.lines && split.detritus==expected.detritus);
    }
    // A control with the same climate retains the original resource supply.
    World world;
    const auto env=scenario("earth");
    auto host=foundBiosphere(world,env), unaffected=foundBiosphere(world,env);
    auto consumers=foundPhysiology(world);
    auto& population=world.get<Origins>(consumers);
    population.feeding={};
    population.feeding[int(Feed::Graze)]=Real::fromInt(1);
    auto& b=world.get<Biosphere>(host);
    const auto& ref=world.get<Biosphere>(unaffected);
    CHECK(step(world,host,env.planet) && step(world,unaffected,env.planet));
    advancePhysiology(world,consumers,b,env.planet);
    const auto meal=world.get<Physiology>(consumers).last.meal;
    CHECK(meal.producers>0 && b.community.pending==meal);
    CHECK(b.supply==ref.supply);
    CHECK(step(world,host,env.planet) && step(world,unaffected,env.planet));
    CHECK(b.community.producers<ref.community.producers && b.supply<ref.supply);
    CHECK(world.get<Population>(host).allocation.share!=world.get<Population>(unaffected).allocation.share);
    // Once consumers are extinct, the previous meal is already settled and no
    // further meal can be reserved by their descendants.
    population.abundance={};
    population.count=0;
    advancePhysiology(world,consumers,b,env.planet);
    CHECK(!b.community.pending && !world.get<Physiology>(consumers).last.meal.taken());

    // Low availability reduces the consumer's energy, not just its bookkeeping.
    auto access=[&](int limit) {
        World w;
        auto biosphere=foundBiosphere(w,env);
        auto id=foundPhysiology(w);
        CHECK(step(w,biosphere,env.planet));
        auto& state=w.get<Biosphere>(biosphere);
        state.community.detritus=limit;
        advancePhysiology(w,id,state,env.planet);
        return w.get<Physiology>(id).last;
    };
    const auto none=access(0), partial=access(1), full=access(100);
    CHECK(none.meal.taken()==0 && none.food==Real{});
    CHECK(partial.meal.detritus==1 && partial.meal.taken()<partial.meal.requested);
    CHECK(full.meal.taken()==full.meal.requested);
    CHECK(none.food<partial.food && partial.food<full.food && none.net<full.net);
}
