{
    Crises c;
    observeCrises(c,{},0);
    for (int tick=1;tick<=5;++tick) {
        observeCrises(c,{25,25,25,25},tick);
        CHECK(c.population==100 && c.livingLines==4 && !c.collapseNow && !c.extinctionNow);
    }
    for (int tick=6;tick<=10;++tick) {
        observeCrises(c,{25,0,0,0},tick);
        CHECK(c.declinePermille==750 && c.lostLines==3);
        CHECK(c.inCollapse && c.inExtinction);
        CHECK(c.collapseNow==(tick==6) && c.extinctionNow==(tick==6));
        CHECK(c.collapses==1 && c.extinctions==1);
    }
    observeCrises(c,{25,0,0,0},11);
    CHECK(!c.inCollapse && !c.inExtinction && c.declinePermille==0 && !c.lostLines);
    observeCrises(c,{},12);
    CHECK(c.collapseNow && !c.extinctionNow && c.lostLines==1);
    CHECK(c.collapses==2 && c.extinctions==1 && c.declinePermille==1000);
    for (int t=13;t<=17;++t) observeCrises(c,{10,10,0,0},t);
    observeCrises(c,{0,0,30,0},18);
    CHECK(!c.collapseNow && c.extinctionNow && c.extinctions==2);
    CHECK(c.population==30 && c.declinePermille==0 && c.lostLines==2 && c.livingLines==1);
    Crises isolated;
    for (int tick=0;tick<5;++tick) {
        observeCrises(isolated,{100,100,100,100},tick);
        CHECK(isolated.collapses==0 && isolated.extinctions==0);
    }
    observeCrises(isolated,{25,25,25,26},5);
    CHECK(!isolated.collapseNow && isolated.declinePermille==747);
    observeCrises(isolated,{25,25,25,25},6);
    CHECK(isolated.collapseNow && !isolated.extinctionNow && isolated.lostLines==0);
    Crises low;
    for (int tick=0;tick<=512;++tick) {
        observeCrises(low,tick==0 ? std::array<int,4>{10,10,10,0} : std::array<int,4>{0,0,30,0},tick);
        if (tick==5) CHECK(low.lostLines==2);
    }
    CHECK(low.extinctions==0 && low.collapses==0);
    auto invalid=[](auto operation) {
        try { operation(); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    CHECK(invalid([&]{observeCrises(low,{},513);}));
    const auto before=c;
    CHECK(invalid([&]{observeCrises(c,{},18);}));
    CHECK(invalid([&]{observeCrises(c,{},20);}));
    CHECK(invalid([&]{observeCrises(c,{1,2,3,-1},19);}));
    CHECK(invalid([&]{observeCrises(c,{std::numeric_limits<int>::max(),1,0,0},19);}));
    CHECK(c==before);
}
