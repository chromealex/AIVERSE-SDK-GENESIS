{
    const auto full=cofactors(1000,1000);
    CHECK(full.photo==1000 && full.aerobic==1000);
    const auto noMagnesium=cofactors(0,1000);
    CHECK(!noMagnesium.photo && noMagnesium.aerobic==1000);
    const auto noIron=cofactors(1000,0);
    CHECK(noIron.photo==1000 && !noIron.aerobic);
    const auto partial=cofactors(250,780);
    CHECK(partial.photo==250 && partial.aerobic==780);
    const auto surplus=cofactors(10000000,10000000);
    CHECK(surplus.photo==1000 && surplus.aerobic==1000);
    for (int bad:{-1,10000001}) {
        for (bool iron:{true,false}) {
            bool caught=false;
            try { cofactors(iron ? 0 : bad,iron ? bad : 0); }
            catch (const std::invalid_argument&) { caught=true; }
            CHECK(caught);
        }
    }
}
