{
    constexpr auto na=11-1, cl=17-1;
    static_assert(periodicTable[na].symbol=="Na" && periodicTable[cl].symbol=="Cl");
    ElementAmounts stock{}, settle{}, release{}, solute{}, none{};
    stock[na]=stock[cl]=1000;
    auto c=startElementCycle(stock);
    CHECK(cycleConserved(c,stock) && c.mobileMmol==2000 && c.depositedMmol==0);
    advanceElementCycle(c,none,none,none,100000,1);
    CHECK(c.mobile==stock && !c.soluteMicromol && c.waterActivityPermille==1000);
    solute[na]=solute[cl]=1000;
    advanceElementCycle(c,none,none,solute,100000,2);
    CHECK(c.soluteMicromol==2000000 && c.waterActivityPermille==980);
    settle[na]=settle[cl]=500;
    release[na]=release[cl]=1000;
    advanceElementCycle(c,settle,release,solute,100000,3);
    CHECK(cycleConserved(c,stock) && c.settledMmol==1000 && c.releasedMmol==0);
    CHECK(c.mobileMmol==1000 && c.depositedMmol==1000 && c.waterActivityPermille==990);
    const auto wet=c;
    advanceElementCycle(c,settle,release,solute,0,4);
    CHECK(cycleConserved(c,stock) && !c.waterActivityPermille && !c.soluteMicromol);
    CHECK(c.mobile==wet.mobile && c.deposited==wet.deposited && !c.settledMmol && !c.releasedMmol);
    advanceElementCycle(c,settle,release,solute,100000,5);
    CHECK(cycleConserved(c,stock) && c.settledMmol==500 && c.releasedMmol==1000);
    CHECK(c.mobileMmol==1500 && c.depositedMmol==500 && c.waterActivityPermille==985);
    advanceElementCycle(c,none,release,solute,100000,6);
    CHECK(c.mobile==stock && c.deposited==none && cycleConserved(c,stock));
    auto mismatch=c;
    ++mismatch.mobile[na];
    --mismatch.mobile[cl];
    CHECK(!cycleConserved(mismatch,stock));
    mismatch=c;
    ++mismatch.releasedMmol;
    CHECK(!cycleConserved(mismatch,stock));

    // Deliberately artificial, identical rates for every label. This probes
    // accounting and integer bounds, not chemical similarity.
    stock.fill(10000000);
    solute.fill(1000);
    auto all=startElementCycle(stock);
    advanceElementCycle(all,none,none,solute,1000000,1);
    CHECK(all.soluteMicromol==1180000000000LL && all.mobileMmol==1180000000);
    settle.fill(1000);
    release.fill(1000);
    for (int tick=2;tick<=512;++tick) {
        advanceElementCycle(all,settle,release,solute,1000000,tick);
        CHECK(cycleConserved(all,stock));
        CHECK(all.mobile==(tick%2 ? stock : none));
        CHECK(all.deposited==(tick%2 ? none : stock));
    }
    stock.fill(1);
    auto small=startElementCycle(stock);
    settle.fill(125);
    for (int tick=1;tick<=8;++tick) {
        advanceElementCycle(small,settle,none,none,1,tick);
        CHECK(cycleConserved(small,stock) && small.mobile==(tick<8 ? stock : none));
    }
    CHECK(small.settlingCarry==none);
    auto rejected=[](auto operation) {
        try { operation(); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    const auto before=small;
    auto invalid=none;
    invalid.back()=1001;
    CHECK(rejected([&]{advanceElementCycle(small,invalid,none,none,1,9);}));
    CHECK(rejected([&]{advanceElementCycle(small,none,invalid,none,1,9);}));
    CHECK(rejected([&]{advanceElementCycle(small,none,none,invalid,1,9);}));
    CHECK(rejected([&]{advanceElementCycle(small,none,none,none,-1,9);}));
    CHECK(rejected([&]{advanceElementCycle(small,none,none,none,1,8);}));
    CHECK(rejected([&]{advanceElementCycle(all,none,none,none,1,513);}));
    CHECK(small==before);
    invalid.back()=-1;
    CHECK(rejected([&]{startElementCycle(invalid);}));
    invalid.back()=10000001;
    CHECK(rejected([&]{startElementCycle(invalid);}));
}
