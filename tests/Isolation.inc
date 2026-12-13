{
    using Regions=std::array<int,64>;
    Regions n{},north{},south{},temp{};
    temp.fill(288150);
    n[3]=n[4]=100;
    Isolation split;
    for (auto v:split.markerPermille) CHECK(v==-1);
    temp[3]-=20000;
    temp[4]+=20000;
    for (int tick=1;tick<=64;++tick)
        advanceIsolation(split,tick,n,north,south,temp,42,0);
    CHECK(split.markerPermille[3]==69 && split.markerPermille[4]==931);
    CHECK(split.fstDefined && split.fstPermille==743 && split.meanPermille==500);
    CHECK(split.maxIsolationTicks==63 && !split.migrants);
    temp.fill(288150);
    auto mixed=split;
    south[3]=100;
    n[3]=100;
    n[4]=100;
    north[4]=100;
    // The later donor includes arrivals, so the two populations mix instead
    // of simply exchanging labels. Equal gross fluxes have zero net movement.
    advanceIsolation(mixed,65,n,north,south,temp,42,0);
    CHECK(mixed.migrants==200 && mixed.occupied==2 && !mixed.maxIsolationTicks);
    CHECK(mixed.fstDefined && !mixed.fstPermille && mixed.meanPermille==500);
    CHECK(mixed.markerPermille[3]==500 && mixed.markerPermille[4]==500);
    // Flow through a previously empty intermediate region in source order.
    auto relay=split;
    north={};
    south[4]=200;
    n={};
    n[5]=200;
    advanceIsolation(relay,65,n,north,south,temp,42,0);
    CHECK(relay.migrants==300 && relay.occupied==1 && !relay.fstDefined);
    CHECK(relay.markerPermille[5]==500 && relay.markerPermille[4]==-1);
    // Pure colonization copies the donor rather than adding new founders.
    auto colony=split;
    south={};
    north[3]=25;
    n={};
    n[2]=25;
    n[3]=75;
    n[4]=100;
    advanceIsolation(colony,65,n,north,south,temp,42,0);
    CHECK(colony.markerPermille[2]==69 && colony.markerPermille[3]==69);
    CHECK(colony.markerPermille[4]==931 && colony.fstPermille==743);
    CHECK(!colony.isolatedTicks[3] && !colony.isolatedTicks[2] && colony.isolatedTicks[4]==64);
    advanceIsolation(colony,66,{},{},{},temp,42,0);
    CHECK(!colony.occupied && !colony.fstDefined && !colony.maxIsolationTicks);
    CHECK(colony.markerPermille[2]==-1 && colony.markerPermille[3]==-1);

    // Independent seeded neutral controls. Sample sizes change drift strength.
    int small=0,large=0;
    for (int seed=0;seed<256;++seed) {
        Isolation a,b,c;
        n={};
        n[3]=n[4]=10;
        advanceIsolation(a,1,n,{},{},temp,seed,1000);
        advanceIsolation(b,1,n,{},{},temp,seed,1000);
        CHECK(a==b);
        n[3]=n[4]=100;
        advanceIsolation(c,1,n,{},{},temp,seed,1000);
        small+=a.fstPermille;
        large+=c.fstPermille;
    }
    CHECK(large>0 && small>5*large);
    Isolation fixed;
    fixed.markerPermille[3]=fixed.markerPermille[4]=0;
    advanceIsolation(fixed,1,n,{},{},temp,42,1000);
    CHECK(!fixed.fstDefined && !fixed.meanPermille);
    fixed.markerPermille[4]=1000;
    n[3]=1;
    n[4]=65534;
    advanceIsolation(fixed,2,n,{},{},temp,42,1000);
    CHECK(fixed.fstDefined && fixed.fstPermille==1000);

    auto invalid=[&](int tick,Regions after,Regions up,Regions down,int seed=42,int drift=0) {
        const auto old=split;
        try { advanceIsolation(split,tick,after,up,down,temp,seed,drift); }
        catch (const std::invalid_argument&) { return split==old; }
        return false;
    };
    CHECK(invalid(64,n,{},{}));
    CHECK(invalid(65,n,{},{},-1));
    CHECK(invalid(65,n,{},{},42,1001));
    CHECK(invalid(65,n,{},{},42,-1));
    n[3]=2;
    CHECK(invalid(65,n,{},{}));
    north={};
    north[32]=1;
    CHECK(invalid(65,{},north,{}));
    north={};
    north[5]=1;
    CHECK(invalid(65,{},north,{}));
    south[4]=1;
    CHECK(invalid(65,{},north,south)); // both donors empty, earlier cannot borrow from later
}
