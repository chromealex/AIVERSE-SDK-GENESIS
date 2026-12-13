{
    Glaciation cold{}, noWater{}, noFeedback{}, partial{}, mild{};
    CHECK(!cold.changed && !cold.glaciated && cold.albedoPermille==290);
    for (int t=1;t<=512;++t) {
        const int temperature=t<=20 ? 260000 : t<=40 ? 273150 : 290000;
        const int last=cold.icePermille;
        advanceIce(cold,temperature,1000,1000,t);
        advanceIce(noWater,1,0,1000,t);
        advanceIce(noFeedback,temperature,1000,0,t);
        advanceIce(partial,1,650,500,t);
        advanceIce(mild,273150,1000,1000,t);
        CHECK(cold.icePermille-last>=-130 && cold.icePermille-last<=90);
        CHECK(cold.icePermille>=0 && cold.icePermille<=1000);
        CHECK(cold.albedoPermille>=290 && cold.albedoPermille<=550);
        CHECK(cold.icePermille==noFeedback.icePermille && noFeedback.albedoPermille==290);
        CHECK(!noWater.icePermille && !noWater.changed && !noWater.glaciated);
        CHECK(partial.icePermille<=650 && !partial.glaciated);
        CHECK(!mild.glaciated && !mild.changed);
        CHECK(cold.changed==(t==8 || t==42));
        if (t==20) CHECK(cold.icePermille==1000 && cold.albedoPermille==550);
        if (t==40) CHECK(cold.icePermille==500 && mild.icePermille==500 && cold.glaciated);
    }
    CHECK(cold.glaciations==1 && cold.deglaciations==1 && !cold.icePermille);
    CHECK(partial.icePermille==650 && partial.albedoPermille==374);
    Glaciation empty{};
    for (int t=1;t<=10;++t) advanceIce(empty,1,1000,1000,t);
    advanceIce(empty,1,0,1000,11);
    CHECK(!empty.icePermille && !empty.glaciated && empty.changed);
    auto invalid=[&](int temperature,int water,int feedback,int tick) {
        const auto before=empty;
        try { advanceIce(empty,temperature,water,feedback,tick); }
        catch (const std::invalid_argument&) { return before==empty; }
        return false;
    };
    CHECK(invalid(0,1000,1000,12) && invalid(1200001,1000,1000,12));
    CHECK(invalid(1200000,-1,1000,12) && invalid(1200000,1000,1001,12));
    CHECK(invalid(1200000,1000,1000,11) && invalid(1200000,1000,1000,13));
}
