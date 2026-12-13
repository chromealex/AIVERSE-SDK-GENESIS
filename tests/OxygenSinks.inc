{
    auto advance=[](OxygenSinks& s,Redox& b,int ironRate,int hydrogenRate,int lightCapacity=0) {
        advanceRedox(b,1000,1000,0,b.tick+1,lightCapacity,0);
        const auto before=redoxElements(b);
        const int offered=b.oxygenPpm;
        const auto previous=s.dissipatedTotalMilliJ;
        advanceSinks(s,b,ironRate,hydrogenRate);
        CHECK(s.tick==b.tick && b.oxygenPpm>=0 && b.oxygenPpm<=offered);
        CHECK(offered-b.oxygenPpm==s.ironSinkMmol+s.hydrogenSinkMmol);
        CHECK(s.ironSinkMmol>=0 && s.ironSinkMmol<=ironRate);
        CHECK(s.hydrogenSinkMmol>=0 && s.hydrogenSinkMmol<=hydrogenRate);
        CHECK(redoxElements(b)==before && before==b.initialElements);
        CHECK(s.initialFerrousMmol==s.ferrousMmol+2*s.ferricMmol);
        CHECK(s.initialReducedHydrogenMmol==s.reducedHydrogenMmol+s.waterMmol);
        CHECK(s.initialFerrousMmol+2*b.geologicalOxygenMmol==s.ferrousMmol+3*s.ferricMmol+s.waterMmol);
        CHECK(s.dissipatedMilliJ==481330LL*s.ironSinkMmol+474282LL*s.hydrogenSinkMmol);
        CHECK(s.dissipatedTotalMilliJ==previous+s.dissipatedMilliJ);
        CHECK(s.initialPotentialMilliJ==sinkPotentialMilliJ(s)+s.dissipatedTotalMilliJ);
    };

    auto minerals=startSinks(600000,0);
    auto air=startRedox(0,400000,0);
    for (int tick=1;tick<=maxGenerations;++tick) {
        advance(minerals,air,1000,0,500);
        CHECK(air.oxygenPpm==(tick>300 ? (tick-300)*500 : 0));
    }
    CHECK(air.geologicalOxygenMmol==150000 && !minerals.ferrousMmol && minerals.ferricMmol==300000);
    CHECK(air.oxygenPpm==106000);

    auto mixed=startSinks(8000,4000);
    auto limited=startRedox(500,0,0);
    advance(mixed,limited,300,700);
    CHECK(mixed.ironSinkMmol==150 && mixed.hydrogenSinkMmol==350);
    CHECK(!limited.oxygenPpm && mixed.ferricMmol==300 && mixed.waterMmol==700);
    const auto exhausted=mixed;
    advance(mixed,limited,10000,10000);
    CHECK(mixed.ferrousMmol==exhausted.ferrousMmol && mixed.waterMmol==exhausted.waterMmol);
    CHECK(!mixed.dissipatedMilliJ);

    auto odd=startSinks(7,3);
    auto rich=startRedox(1000000,0,0);
    advance(odd,rich,0,0);
    CHECK(!rich.geologicalOxygenMmol);
    advance(odd,rich,10000,10000);
    CHECK(odd.ferrousMmol==3 && odd.reducedHydrogenMmol==1 && rich.oxygenPpm==999998);
    advance(odd,rich,10000,10000);
    CHECK(!odd.dissipatedMilliJ && rich.oxygenPpm==999998);

    auto maxStock=startSinks(1000000,1000000);
    auto ox=startRedox(1000000,0,0);
    for (int i=0;i<50;++i) advance(maxStock,ox,10000,10000);
    CHECK(ox.oxygenPpm==250000 && ox.geologicalOxygenMmol==750000);
    CHECK(maxStock.dissipatedTotalMilliJ==481330LL*250000+474282LL*500000);

    auto invalid=[](auto operation) {
        try { operation(); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    CHECK(invalid([]{startSinks(-1,0);}));
    CHECK(invalid([]{startSinks(0,1000001);}));
    CHECK(invalid([&]{advanceSinks(maxStock,ox,1,1);}));
    advanceRedox(ox,0,0,0,51);
    const auto before=maxStock;
    const auto oldAir=ox;
    CHECK(invalid([&]{advanceSinks(maxStock,ox,10001,0);}));
    CHECK(invalid([&]{advanceSinks(maxStock,ox,0,-1);}));
    CHECK(ox==oldAir && before==maxStock);
    auto corrupt=before;
    ++corrupt.ferricMmol;
    bool caught=false;
    try { advanceSinks(corrupt,ox,1,1); }
    catch (const std::logic_error&) { caught=true; }
    CHECK(caught && ox==oldAir);
}
