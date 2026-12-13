{
    // One region per latitude and medium. All 32 land/ocean pairs cover
    // disjoint halves of a 64-column grid, except where explicitly changed.
    constexpr std::uint64_t left=0xffffffffULL;
    Habitats map{};
    map.tick=1;
    for (int i=0;i<32;++i) {
        map.cells[i].mask=left;
        map.cells[i+32].mask=~left;
        map.cells[i].area=map.cells[i+32].area=32;
    }
    for (int k:{10,11,12}) map.cells[k].liquid[0]=1000;
    BioInputs env{};
    env.carbon=env.nitrogen=env.phosphorus=env.light=1000;
    auto seed=[](int k,int line=0) {
        Biochemistry b{};
        b.regional=true;
        b.lines[line].bornAt=0;
        b.lines[line].tolerance=100;
        b.local.progress[k][line]=1000;
        b.ecology.populations[{k+1,line+1}]={100,0};
        return b;
    };
    auto count=[](const Biochemistry& b,int k,int line=0) {
        return int(lib::mechanics::ecologyCount(b.ecology,k+1,line+1));
    };
    auto run=[&](Biochemistry& b,const Habitats& sites,int migration=600) {
        advanceRegionalLife(b,env,sites.tick,sites,migration);
    };
    auto closed=seed(10), connected=closed, separated=closed, dry=closed;
    run(closed,map,0);
    run(connected,map);
    CHECK(connected.local.founded==0 && connected.local.arrivals==1 && connected.local.occupied==2);
    CHECK(count(connected,11)==connected.local.moved && connected.local.moved>0);
    CHECK(!count(connected,12)); // no two-hop migration within a single step
    CHECK(count(closed,10)==58 && count(connected,10)==14 && count(connected,11)==44);
    CHECK(count(closed,10)-count(connected,10)==count(connected,11));
    CHECK(bioCount(closed,0)==bioCount(connected,0));
    CHECK(!closed.local.moved && !closed.local.arrivals && closed.local.occupied==1);
    auto gap=map;
    gap.cells[11].mask=~left;
    gap.cells[43].mask=left;
    run(separated,gap);
    CHECK(separated.ecology.populations==closed.ecology.populations);
    CHECK(!separated.local.arrivals && !separated.local.moved);
    auto desert=map;
    desert.cells[11].liquid[0]=0;
    run(dry,desert);
    CHECK(!dry.local.moved && !count(dry,11) && !count(dry,12));

    // Remove the receiving patch while leaving a viable source. Restoration
    // with an overcrowded source permits recolonization with no new founders.
    auto lost=map;
    lost.tick=2;
    lost.cells[11]={};
    lost.cells[11].liquid[0]=1000; // zero-area habitat cannot accept migrants
    lost.cells[43].area=64;
    lost.cells[43].mask=~std::uint64_t{0};
    run(connected,lost);
    CHECK(connected.local.lost==1 && !count(connected,11));
    CHECK(count(connected,10)>0 && connected.lines[0].extinctAt<0);
    auto restored=map;
    restored.tick=3;
    restored.cells[10].sunPermille=0;
    auto stillClosed=connected;
    run(stillClosed,restored,0);
    run(connected,restored);
    CHECK(!count(stillClosed,11) && count(connected,11)>0);
    CHECK(connected.local.arrivals==1 && !connected.local.founded);
    CHECK(bioCount(connected,0)==bioCount(stillClosed,0));

    // The integer boundary 31/32 is not an edge between land and ocean.
    auto coast=map;
    coast.cells[0].mask=~left;
    coast.cells[32].mask=left;
    coast.cells[31].liquid[0]=coast.cells[32].liquid[0]=1000;
    auto polar=seed(31);
    run(polar,coast);
    CHECK(!polar.local.moved && !count(polar,32));
    auto ocean=seed(32,1);
    coast.cells[33].liquid[0]=1000;
    coast.cells[33].mask=left;
    coast.cells[1].mask=~left;
    run(ocean,coast);
    CHECK(count(ocean,33,1)>0 && !count(ocean,31,1));
    auto alternative=seed(10,2);
    run(alternative,map);
    CHECK(!alternative.local.moved && !count(alternative,11,2));

    // Equal isolated patches have the same dynamics despite different global
    // coverage. A one-pixel refuge can lose its one founder in that same tick.
    auto broad=gap;
    for (int k:{0,2,4,6,8,16,18}) broad.cells[k].liquid[0]=1000;
    auto tiny=map;
    tiny.cells[10].area=1;
    tiny.cells[10].mask=1;
    tiny.cells[42].area=63;
    tiny.cells[42].mask=~std::uint64_t{1};
    tiny.cells[11].liquid[0]=tiny.cells[12].liquid[0]=0;
    Biochemistry limited{},independent{},empty{},singleton{};
    auto noArea=lost;
    empty.local.progress[11][0]=999;
    int founders=0;
    for (int tick=1;tick<=48;++tick) {
        gap.tick=broad.tick=noArea.tick=tiny.tick=tick;
        run(singleton,tiny);
        run(independent,broad);
        run(limited,gap);
        run(empty,noArea);
        founders+=independent.local.founded;
        CHECK(!independent.local.arrivals && !independent.local.moved);
        CHECK(!limited.local.arrivals && !limited.local.moved);
        CHECK(!count(empty,11) && empty.local.progress[11][0]<1000);
        CHECK(count(limited,11)==count(independent,11));
        if (tick==42) {
            CHECK(limited.local.founded==3 && !limited.local.lost);
            CHECK(singleton.local.founded==1 && singleton.local.lost==1);
            CHECK(singleton.lines[0].bornAt==tick && singleton.lines[0].extinctAt==tick);
        }
    }
    CHECK(limited.local.occupied==3 && !bioCount(singleton,0));
    CHECK(limited.lines[0].opportunity<independent.lines[0].opportunity);
    CHECK(founders==10 && independent.local.occupied==10 && count(independent,11)>0);
    auto malformed=map;
    malformed.cells[0].mask=~left;
    bool invalidMask=false;
    try { auto b=seed(10); run(b,malformed); }
    catch (const std::invalid_argument&) { invalidMask=true; }
    CHECK(invalidMask);
    for (int bad:{-1,1001}) {
        auto b=seed(10);
        bool failed=false;
        try { run(b,map,bad); }
        catch (const std::invalid_argument&) { failed=true; }
        CHECK(failed && !b.ecology.initialized);
    }
}
