{
    auto sample=[](int step) {
        EventClock c{};
        advanceClock(c,1,5000,800,30,365,step,1000,1);
        CHECK(c.tick==1 && c.resolvedDays==9490 && c.substeps==(9490+step-1)/step);
        CHECK(c.peakHeatMilliK==5000 && c.peakDimmingPermille==800);
        CHECK(c.meanHeatMilliK==0 && c.meanDimmingPermille==0);
        CHECK(c.heatMilliKDays==150000 && c.dimmingPermilleDays==292000);
        return c;
    };
    const auto daily=sample(1),weekly=sample(7),monthly=sample(30);
    CHECK(daily.sampledHeatMilliKDays==149993 && daily.sampledDimmingPermilleDays==292000);
    CHECK(weekly.sampledHeatMilliKDays==149660 && weekly.sampledDimmingPermilleDays==291996);
    CHECK(monthly.sampledHeatMilliKDays==143928 && monthly.sampledDimmingPermilleDays==291918);
    // Exact duration above threshold is 30*ln(5) = 48.283... days.
    CHECK(daily.dryDays==48 && weekly.dryDays==49 && monthly.dryDays==60);
    auto reset=weekly;
    advanceClock(reset,2,0,0,30,365,7,1000,1);
    EventClock empty{};
    empty.tick=2;
    CHECK(reset==empty);
    EventClock c{};
    advanceClock(c,1,5000,800,30,365,7,1000,0);
    CHECK(!c.dryDays);
    advanceClock(c,2,5000,0,30,365,7,5000,1);
    CHECK(!c.dryDays && c.resolvedDays==780 && !c.sampledDimmingPermilleDays);
    advanceClock(c,3,0,1,3650,1,30);
    CHECK(c.dimmingPermilleDays==1 && c.resolvedDays==26 && c.substeps==1 && !c.dryDays);
    advanceClock(c,4,1,1,1,1,30);
    CHECK(c.heatMilliKDays==1 && !c.meanHeatMilliK && !c.sampledHeatMilliKDays);
    advanceClock(c,5,6600000,1000,3650,3650,1,1000,1);
    CHECK(c.heatMilliKDays==24090000000LL && c.sampledHeatMilliKDays==24089999925LL);
    CHECK(c.meanHeatMilliK==7 && c.meanDimmingPermille==0);
    CHECK(c.substeps==94900 && c.dryDays==32101);
    for (int tick=6;tick<=512;++tick) advanceClock(c,tick,0,0,30,365,7);
    CHECK(c.tick==512 && c.substeps==0 && c.dryDays==0);
    auto invalid=[](auto operation) {
        try { operation(); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    CHECK(invalid([&]{advanceClock(c,513,0,0,1,1,1);}));
    auto test=weekly;
    CHECK(invalid([&]{advanceClock(test,1,0,0,1,1,1);}));
    CHECK(invalid([&]{advanceClock(test,3,0,0,1,1,1);}));
    for (int bad:{-1,6600001}) CHECK(invalid([&]{advanceClock(test,2,bad,0,1,1,1);}));
    for (int bad:{-1,1001}) CHECK(invalid([&]{advanceClock(test,2,0,bad,1,1,1);}));
    for (int bad:{0,3651}) {
        CHECK(invalid([&]{advanceClock(test,2,0,0,bad,1,1);}));
        CHECK(invalid([&]{advanceClock(test,2,0,0,1,bad,1);}));
    }
    for (int bad:{0,31}) CHECK(invalid([&]{advanceClock(test,2,0,0,1,1,bad);}));
    CHECK(invalid([&]{advanceClock(test,2,0,0,1,1,1,0,1);}));
    CHECK(invalid([&]{advanceClock(test,2,0,0,1,1,1,1,2);}));
    CHECK(test==weekly);
}
