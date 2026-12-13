{
    const Triplet all={310,520,730};
    const Triplet waterOnly={310,0,0}, ammoniaOnly={0,520,0}, methaneOnly={0,0,730};
    CHECK(liquidInventory(288150,101325,all)==waterOnly);
    CHECK(liquidInventory(220000,101325,all)==ammoniaOnly);
    CHECK(liquidInventory(95000,101325,all)==methaneOnly);
    CHECK(liquidInventory(288150,101325,ammoniaOnly)==Triplet{});
    CHECK(liquidInventory(220000,101325,methaneOnly)==Triplet{});
    CHECK(liquidInventory(95000,101325,waterOnly)==Triplet{});
    CHECK(liquidInventory(300000,2000000,all)==(Triplet{310,520,0}));
    // Approximate normal boiling points at one standard atmosphere.
    CHECK(liquidInventory(373000,101325,all)==waterOnly);
    CHECK(liquidInventory(373150,101325,all)==Triplet{});
    CHECK(liquidInventory(239000,101325,all)==ammoniaOnly);
    CHECK(liquidInventory(240000,101325,all)==Triplet{});
    CHECK(liquidInventory(111000,101325,all)==methaneOnly);
    CHECK(liquidInventory(112000,101325,all)==Triplet{});
    // Pressure is checked against every segment, including exact endpoints.
    CHECK(liquidInventory(273160,611,all)==Triplet{});
    CHECK(liquidInventory(273160,612,all)==waterOnly);
    CHECK(liquidInventory(195500,6058,all)==ammoniaOnly);
    CHECK(liquidInventory(90700,11705,all)==methaneOnly);
    CHECK(liquidInventory(190200,4546926,all)==methaneOnly);
    CHECK(liquidInventory(190201,10000000,all)==Triplet{});
    CHECK(liquidInventory(195499,10000000,all)==Triplet{});
    CHECK(liquidInventory(273159,10000000,waterOnly)==Triplet{});
    CHECK(liquidInventory(400000,246752,all)==Triplet{});
    CHECK(liquidInventory(400000,246753,all)==waterOnly);
    CHECK(liquidInventory(580000,10000000,all)==waterOnly);
    CHECK(liquidInventory(590000,10000000,all)==Triplet{});
    CHECK(liquidInventory(1,10000000,all)==Triplet{});
    CHECK(liquidInventory(1200000,10000000,all)==Triplet{});
    for (int t:{95000,220000,288150}) CHECK(liquidInventory(t,0,all)==Triplet{});
    auto invalid=[](int t,int p,Triplet stock) {
        try { liquidInventory(t,p,stock); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    CHECK(invalid(0,0,all) && invalid(1200001,0,all));
    CHECK(invalid(300000,-1,all) && invalid(300000,10000001,all));
    CHECK(invalid(95000,101325,{-1,0,0}) && invalid(220000,0,{0,0,1001}));
}
