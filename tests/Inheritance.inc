{
    Inheritance exposed, sheltered, low, unchanged, replay;
    for (int tick=1;tick<=512;++tick) {
        const int pressure=tick<=256 ? 300 : 0;
        advanceInheritance(exposed,tick,1000,1000,300,pressure);
        advanceInheritance(replay,tick,1000,1000,300,pressure,500);
        advanceInheritance(sheltered,tick,1000,1000,300,0);
        advanceInheritance(low,tick,1000,0,1000,0);
        advanceInheritance(unchanged,tick,1000,1000,1000,1000,0);
        CHECK(exposed==replay);
        CHECK(unchanged.sharesPpm[0]==1000000);
        for (auto s:{&exposed,&sheltered,&low,&unchanged}) {
            int sum=0,c=0,spec=0,d=0;
            for (int i=0;i<8;++i) {
                const int share=s->sharesPpm[i];
                CHECK(share>=0 && s->fitnessPermille[i]>0);
                sum+=share;
                if (i&1) c+=share;
                if (i&2) spec+=share;
                if (i&4) d+=share;
            }
            CHECK(sum==1000000 && c/1000==s->cooperationPermille);
            CHECK(spec/1000==s->specializationPermille && d/1000==s->defensePermille);
        }
        if (tick==2) {
            CHECK(exposed.sharesPpm[0]==985000);
            for (int i:{1,2,4}) CHECK(exposed.sharesPpm[i]==5000);
            CHECK(!exposed.sharesPpm[3] && !exposed.sharesPpm[7]);
            CHECK(exposed.fitnessPermille[2]<1000 && exposed.fitnessPermille[3]>exposed.fitnessPermille[1]);
        }
        if (tick==3) CHECK(!exposed.sharesPpm[7]);
        if (tick==256) {
            CHECK(exposed.defensePermille==915 && sheltered.defensePermille==92);
            CHECK(exposed.cooperationPermille==873 && exposed.specializationPermille==603);
            CHECK(exposed.sharesPpm[7]==515269);
            CHECK(low.cooperationPermille<200 && low.specializationPermille<100);
        }
    }
    CHECK(exposed.defensePermille==92);
    Inheritance restart;
    advanceInheritance(restart,1,1,1000,1000,1000,1000);
    advanceInheritance(restart,2,1,1000,1000,1000,1000);
    CHECK(restart.sharesPpm[0]==970000);
    advanceInheritance(restart,3,0,1000,1000,1000);
    CHECK(!restart.defensePermille && !restart.specializationPermille && !restart.cooperationPermille);
    for (int share:restart.sharesPpm) CHECK(!share);
    advanceInheritance(restart,4,1,1000,1000,1000);
    CHECK(restart.sharesPpm[0]==1000000);
    for (int bad:{-1,1001}) {
        auto prior=restart;
        bool rejected=false;
        try { advanceInheritance(restart,5,1,1000,1000,1000,bad); }
        catch (const std::invalid_argument&) { rejected=true; }
        CHECK(rejected && prior==restart);
    }
}
