{
    // At fixed pressure the two initial states approach the same finite
    // equilibrium from opposite sides, without crossing it by one mmol.
    const auto uptake=airSeaCarbon(298150,101325,35000,100000,400,0,1000);
    const auto escape=airSeaCarbon(298150,101325,35000,100000,0,400,1000);
    CHECK(uptake.valid && uptake.targetMmol==297 && uptake.fluxMmol==297 && uptake.pCO2Pa==41);
    CHECK(escape.valid && escape.targetMmol==298 && escape.fluxMmol==-102 && !escape.pCO2Pa);
    CHECK(airSeaCarbon(298150,101325,35000,100000,400,0,500).fluxMmol==148);
    CHECK(airSeaCarbon(298150,101325,35000,100000,0,400,500).fluxMmol==-51);
    CHECK(!airSeaCarbon(298150,101325,35000,100000,400,0,0).fluxMmol);
    CHECK(airSeaCarbon(298150,101325,35000,100000,400,0,1000,500000).targetMmol>297);
    CHECK(airSeaCarbon(298150,50000,35000,100000,400,0,1000).targetMmol<297);
    CHECK(airSeaCarbon(298150,101325,0,100000,400,0,1000).targetMmol>297);
    CHECK(airSeaCarbon(273150,101325,35000,100000,400,0,1000).targetMmol>297);
    CHECK(!airSeaCarbon(298150,101325,35000,100000,0,0,1000).fluxMmol);

    for (int t:{273150,280000,298150,312999,313150}) for (int s:{0,15750,35000,40000})
        for (int p:{1,101325,10000000}) for (int volume:{1000,100000000})
            for (int inert:{1,1000000}) for (int air:{0,400,3000000}) for (int freeC:{0,400,3000000}) {
                const auto a=airSeaCarbon(t,p,s,volume,air,freeC,1000,inert);
                const double x=t/100000.;
                const double k=std::exp(-58.0931+90.5069/x+22.294*std::log(x)+
                                        s/1000.*(.027766-.025888*x+.0050578*x*x));
                CHECK(a.valid && std::abs(a.solubilityNano/(1e9*k)-1)<3e-7);
                const int nextAir=air-a.fluxMmol, nextFree=freeC+a.fluxMmol;
                CHECK(nextAir>=0 && nextAir<=3000000 && nextFree>=0 && nextFree<=3000000);
                CHECK(nextFree==a.targetMmol && air+freeC==nextAir+nextFree);
                // Independent real-valued residual at the reported K0.
                auto gap=[&](int w) {
                    const double gas=air+freeC-w;
                    return w-a.solubilityNano*1e-6*volume*(p/101325.)*gas/(gas+inert);
                };
                if (gap(freeC)<0) {
                    CHECK(a.fluxMmol>=0 && gap(nextFree)<1e-7);
                    if (nextFree<3000000 && nextAir) CHECK(gap(nextFree+1)>-1e-7);
                } else {
                    CHECK(a.fluxMmol<=0 && gap(nextFree)>-1e-7);
                    if (nextAir<3000000 && nextFree) CHECK(gap(nextFree-1)<1e-7);
                }
                CHECK(!airSeaCarbon(t,p,s,volume,nextAir,nextFree,1000,inert).fluxMmol);
            }
    for (auto v:{airSeaCarbon(273149,101325,0,1000,10,20,500),
                 airSeaCarbon(313151,101325,0,1000,10,20,500),
                 airSeaCarbon(298150,0,0,1000,10,20,500)})
        CHECK(v==AirSeaCarbon{});
    for (int bad=0;bad<8;++bad) {
        bool rejected=false;
        try {
            (void)airSeaCarbon(bad==0?0:298150,bad==1?10000001:101325,bad==2?40001:0,
                               bad==3?999:1000,bad==4?3000001:10,bad==5?-1:10,bad==6?1001:500,bad==7?0:1);
        } catch (const std::invalid_argument&) { rejected=true; }
        CHECK(rejected);
    }
}
