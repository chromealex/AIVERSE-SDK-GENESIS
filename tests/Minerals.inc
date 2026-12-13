{
    constexpr int o=8-1,mg=12-1,al=13-1,si=14-1,ca=20-1,fe=26-1;
    auto audit=[&](const ElementAmounts& available,int fraction) {
        const auto result=mineralBound(available,fraction);
        CHECK(result[al]%2==0);
        CHECK(result[o]==result[mg]+3*(result[al]/2)+2*result[si]+result[ca]+result[fe]);
        for (std::size_t z=0;z<result.size();++z) {
            CHECK(result[z]>=0 && result[z]<=available[z]);
            if (z!=o) CHECK(1000LL*result[z]<=1LL*available[z]*fraction);
            if (z!=o && z!=mg && z!=al && z!=si && z!=ca && z!=fe) CHECK(!result[z]);
        }
        return result;
    };
    ElementAmounts values{};
    CHECK(audit(values,1000)==ElementAmounts{});
    values[mg]=values[si]=values[ca]=values[fe]=100;
    values[al]=200;
    values[1-1]=values[6-1]=values[118-1]=1000;
    CHECK(audit(values,1000)==ElementAmounts{});
    values[o]=1000;
    CHECK(audit(values,0)==ElementAmounts{});
    auto half=audit(values,500);
    CHECK(half[o]==400 && half[mg]==50 && half[al]==100 && half[si]==50 && half[ca]==50 && half[fe]==50);
    CHECK(audit(values,1000)[o]==800);
    values[o]=400;
    CHECK(audit(values,1000)==half);
    values[o]=1;
    CHECK(audit(values,1000)[mg]==1);
    ElementAmounts odd{};
    odd[al]=5;
    odd[o]=100;
    CHECK(audit(odd,1000)[al]==4);
    odd[o]=2;
    CHECK(audit(odd,1000)==ElementAmounts{});
    values.fill(10000000);
    for (int fraction:{0,1,100,500,999,1000}) {
        const auto result=audit(values,fraction);
        CHECK(result==mineralBound(values,fraction));
    }
    const auto saturated=audit(values,1000);
    CHECK(saturated[o]==10000000);
    CHECK(saturated[mg]>=1538461 && saturated[mg]<=1538462);
    auto invalid=[](const ElementAmounts& v,int fraction) {
        try { mineralBound(v,fraction); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    CHECK(invalid(values,-1) && invalid(values,1001));
    values[0]=-1;
    CHECK(invalid(values,0));
    values[0]=10000001;
    CHECK(invalid(values,1000));
}
