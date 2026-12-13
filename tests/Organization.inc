{
    Multicellularity traits{};
    traits.sharesPpm={20000,750000,230000};
    traits.supportPermille=230;
    Organization network{}, replayNet{}, noWork{}, noSignal{}, noRoles{}, dryNet{}, dormant{};
    Organization switched{}, rareRoles{};
    for (int step=1;step<=512;++step) {
        traits.tick=step;
        advanceOrganization(network,traits,700,700,500,700,600);
        advanceOrganization(replayNet,traits,700,700,500,700,600,1000);
        advanceOrganization(noWork,traits,700,700,0,700,600);
        advanceOrganization(noSignal,traits,0,700,500,700,600);
        advanceOrganization(noRoles,traits,700,0,500,700,600);
        advanceOrganization(dryNet,traits,700,700,500,0,600);
        advanceOrganization(dormant,traits,700,700,500,700,600,0);
        advanceOrganization(switched,traits,700,700,step<=100?500:300,step<=100?700:400,600);
        auto rare=traits;
        rare.sharesPpm={220000,750000,30000};
        rare.supportPermille=30;
        advanceOrganization(rareRoles,rare,700,700,500,700,600);
        CHECK(network==replayNet);
        for (auto v:{&network,&noWork,&noSignal,&noRoles,&dryNet,&dormant,&switched,&rareRoles}) {
            int sum=0;
            for (int n:v->rolesPpm) { CHECK(n>=0); sum+=n; }
            CHECK(sum==1000000 && 1000000-v->rolesPpm[0]<=traits.sharesPpm[2]);
            int tissue=0, organ=0;
            for (int n:v->tissuesPermille) { CHECK(n>=0 && n<=1000); tissue+=n; }
            for (int n:v->organsPermille) { CHECK(n>=0 && n<=1000); organ+=n; }
            CHECK(v->spentPermille==(1000000-v->rolesPpm[0]+9999)/10000+
                  (tissue+39)/40+(organ+19)/20);
            CHECK(v->spentPermille<=v->budgetPermille);
            CHECK(v->herbivorePermille<=v->budgetPermille-v->spentPermille);
            CHECK(v->predatorPermille>=0 && v->predatorPermille<=v->herbivorePermille);
            CHECK(v->supportPermille>=0 && v->supportPermille<=v->herbivorePermille);
        }
        if (step==1) CHECK(network.tissuesPermille[0]==0 && network.rolesPpm[1]>0);
        if (step<=2) CHECK(network.organsPermille[0]==0);
        if (step==100) {
            CHECK(network.spentPermille==102 && network.supportPermille==398);
            CHECK(network.herbivorePermille==398 && network.predatorPermille==177);
            CHECK(switched==network);
        }
    }
    CHECK(network.firstSpecialization==2 && network.firstTissue==5 && network.firstOrgan==14);
    CHECK(switched.rolesPpm!=network.rolesPpm && switched.supportPermille<network.supportPermille);
    CHECK(noSignal.firstSpecialization>=0 && noSignal.firstTissue<0);
    for (auto v:{&noWork,&noSignal,&noRoles,&dryNet,&dormant,&rareRoles})
        CHECK(v->firstOrgan==-1 && !v->supportPermille && !v->predatorPermille);
    Organization collapse{};
    for (traits.tick=1;traits.tick<=50;++traits.tick)
        advanceOrganization(collapse,traits,700,700,500,700,600);
    CHECK(collapse.firstOrgan==14 && collapse.supportPermille>0);
    advanceOrganization(collapse,traits,700,700,0,700,600);
    CHECK(!collapse.spentPermille && !collapse.supportPermille && !collapse.organsPermille[0]);
    ++traits.tick;
    advanceOrganization(collapse,traits,700,700,500,700,600);
    CHECK(collapse.firstOrgan==14 && collapse.rolesPpm[1]>0 && collapse.organsPermille[0]==0);
    traits.sharesPpm={};
    ++traits.tick;
    advanceOrganization(collapse,traits,700,700,500,700,0);
    for (int n:collapse.rolesPpm) CHECK(n==0);
    auto previousNetwork=collapse;
    bool invalidNetwork=false;
    try { advanceOrganization(collapse,traits,700,700,500,700,0); }
    catch (const std::invalid_argument&) { invalidNetwork=true; }
    CHECK(invalidNetwork && collapse==previousNetwork);
    invalidNetwork=false;
    ++traits.tick;
    try { advanceOrganization(collapse,traits,700,1001,500,700,0); }
    catch (const std::invalid_argument&) { invalidNetwork=true; }
    CHECK(invalidNetwork && collapse==previousNetwork);
}
