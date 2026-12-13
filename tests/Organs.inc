{
    const OriginForm body{5,6,2,552,236,180,90,true,OriginLimb::Pad,OriginFeeding::Graze};
    const auto food=Real::fromRatio(85,100), demand=Real::fromRatio(4,10);
    Habitat habitat{};
    habitat.heat=Real::fromInt(15);
    auto normalized=[](const Organs::Shares& shares) {
        Real sum{};
        for (auto share:shares) {
            CHECK(share>=Real{} && share<=Real::fromInt(1));
            sum+=share;
        }
        CHECK(sum>=Real::fromRatio(999999,1000000) && sum<=Real::fromRatio(1000001,1000000));
    };
    auto develop=[&](OriginForm form,Planet planet,Real available,Real movement) {
        Organs traits{};
        CHECK(organBudget(traits,form,planet,habitat,available,movement)==OrganBudget{});
        for (int tick=0;tick<192;++tick) {
            advanceOrgans(traits,form,planet,habitat,available,movement);
            normalized(traits.digestion);
            normalized(traits.exchange);
            normalized(traits.transport);
            if (!tick) {
                CHECK(traits.exchange[1]>Real{} && traits.exchange[2]==Real{});
                CHECK(traits.digestion==traits.exchange && traits.transport==traits.exchange);
            }
        }
        return traits;
    };
    auto ordinary=develop(body,{},food,demand);
    CHECK(ordinary==develop(body,{},food,demand));
    const auto result=organBudget(ordinary,body,{},habitat,food,demand);
    CHECK(result.gain>result.upkeep && result.upkeep>Real{} && result.gain<food);
    auto dissolved=body;
    dissolved.feeding=OriginFeeding::Absorb;
    const auto passive=develop(dissolved,{},food,demand);
    CHECK(passive.exchange==ordinary.exchange && passive.transport==ordinary.transport);
    CHECK(organBudget(passive,dissolved,{},habitat,food,demand).digestion<result.digestion);
    const auto resting=develop(body,{},food,{});
    const auto rest=organBudget(resting,body,{},habitat,food,{});
    CHECK(rest.exchange<result.exchange && rest.transport<result.transport);
    auto thin=Planet{};
    thin.oxygenPermille=140;
    const auto scarce=develop(body,thin,food,demand);
    CHECK(organBudget(scarce,body,thin,habitat,food,demand).exchange>result.exchange);
    auto shortBody=body;
    shortBody.lengthMm=280;
    shortBody.segments=2;
    const auto compact=develop(shortBody,{},food,demand);
    CHECK(organBudget(compact,shortBody,{},habitat,food,demand).transport<result.transport);

    // Loss of food removes benefits immediately. Inherited investments decay later.
    auto fasting=organBudget(ordinary,body,{},habitat,{},demand);
    CHECK(fasting.gain==Real{} && fasting.upkeep==result.upkeep);
    CHECK(fasting.digestion==result.digestion && fasting.exchange==result.exchange &&
          fasting.transport==result.transport);
    advanceOrgans(ordinary,body,{},habitat,{},demand);
    const auto first=organBudget(ordinary,body,{},habitat,{},demand);
    for (int i=1;i<192;++i) advanceOrgans(ordinary,body,{},habitat,{},demand);
    const auto later=organBudget(ordinary,body,{},habitat,{},demand);
    CHECK(later.digestion<first.digestion && later.exchange<first.exchange &&
          later.transport<first.transport && later.upkeep<first.upkeep);

    auto invalid=ordinary;
    invalid.transport.fill(Real{});
    const auto before=invalid;
    bool rejected=false;
    try { advanceOrgans(invalid,body,{},habitat,food,demand); }
    catch (const std::invalid_argument&) { rejected=true; }
    CHECK(rejected && invalid==before);
    rejected=false;
    try { organBudget(ordinary,body,{},habitat,food,Real::fromInt(-1)); }
    catch (const std::invalid_argument&) { rejected=true; }
    CHECK(rejected);
}
