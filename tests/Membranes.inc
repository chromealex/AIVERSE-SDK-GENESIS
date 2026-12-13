{
    auto run=[](int temp,int activity,int variation=500) {
        Membranes s{};
        for (int tick=1;tick<=512;++tick) {
            const auto prior=s;
            advanceMembranes(s,tick,1000,temp,activity,2620,19700,variation);
            CHECK(s.costJ>=0 && s.usefulJ>=0 && s.workJ==22320);
            CHECK(s.costJ+s.usefulJ==s.workJ && s.usefulPermille==s.usefulJ*1000/s.workJ);
            CHECK(s.transportPermille>=0 && s.transportPermille<=activity);
            CHECK(s.stabilityPermille>=0 && s.stabilityPermille<=1000);
            int total=0;
            std::int64_t cost=0;
            for (int i=0;i<3;++i) {
                CHECK(s.sharesPpm[i]>=0 && s.fitnessPermille[i]>0);
                CHECK(s.costPermille[i]>=0 && s.costPermille[i]<=1000);
                total+=s.sharesPpm[i];
                cost+=1LL*(tick==1 ? (i==1 ? 1000000 : 0) : prior.sharesPpm[i])*s.costPermille[i];
            }
            CHECK(total==1000000 && s.costJ==cost*s.workJ/1000000000);
        }
        return s;
    };
    const auto cold=run(273150,1000), mild=run(293150,1000), hot=run(338150,1000);
    const auto dry=run(293150,200);
    CHECK(cold.sharesPpm[0]==944167 && mild.sharesPpm[1]==734277 && hot.sharesPpm[2]==960332);
    CHECK(dry.sharesPpm[2]>mild.sharesPpm[2] && dry.transportPermille<mild.transportPermille);
    CHECK(run(338150,1000,0).sharesPpm[1]==1000000);
    CHECK(run(338150,1000)==hot);

    Membranes s{};
    advanceMembranes(s,1,0,293150,1000,2620,0);
    CHECK(!s.costJ && s.usefulJ==2620 && s.usefulPermille==1000);
    advanceMembranes(s,2,1,293150,1000,0,0);
    CHECK(!s.costJ && !s.usefulJ && !s.usefulPermille && s.sharesPpm[1]==1000000);
    advanceMembranes(s,3,1,1200000,0,1000000000,1000000000,1000);
    CHECK(!s.transportPermille && s.costJ+s.usefulJ==2000000000);
    CHECK(s.sharesPpm[0]==10000 && s.sharesPpm[2]==10000);
    auto prior=s;
    for (int bad:{-1,1001}) {
        bool rejected=false;
        try { advanceMembranes(s,4,1,273150,bad,0,0); }
        catch (const std::invalid_argument&) { rejected=true; }
        CHECK(rejected && s==prior);
    }
    advanceMembranes(s,4,0,273150,0,0,0);
    for (int p:s.sharesPpm) CHECK(!p);
}
