{
    // At 298.15 K the model reserves 3170 Pa for vapour. Four equal dry
    // fractions at 4 bar make all three gas activities exactly one.
    const auto unit=chemicalWorkLimit(298150,403170,4,4,4,1000,4);
    CHECK(unit.valid && unit.carbonDeltaMilliJ==-79893 && unit.methaneDeltaMilliJ==-130661);
    CHECK(unit.carbonJ==79 && unit.methaneJ==130);
    CHECK(unit==chemicalWorkLimit(298150,403170,40,40,40,1000,40));
    const auto hot=chemicalWorkLimit(400000,645766,4,4,4,1000,4);
    CHECK(hot.valid && hot.carbonDeltaMilliJ==-47337 && hot.methaneDeltaMilliJ==-89391);

    const auto initial=chemicalWorkLimit(298150,100000,400000,40000,0,1000);
    CHECK(initial.valid && initial.carbonJ==58 && initial.methaneJ==126);
    const auto product=chemicalWorkLimit(298150,100000,400000,40000,100,1000);
    CHECK(product.methaneJ==115 && product.carbonJ==58);
    CHECK(chemicalWorkLimit(298150,100000,400000,40000,100,500).carbonJ>product.carbonJ);
    const auto rich=chemicalWorkLimit(298150,10000000,400000,40000,100,1000);
    CHECK(rich.carbonDeltaMilliJ<-80000 && rich.methaneDeltaMilliJ<-131000);
    CHECK(rich.carbonJ==80 && rich.methaneJ==131);
    const auto lean=chemicalWorkLimit(298150,100000,1,4,3000000,1000);
    CHECK(lean.valid && lean.carbonDeltaMilliJ>0 && lean.methaneDeltaMilliJ>0);
    CHECK(!lean.carbonJ && !lean.methaneJ);
    const auto tiny=chemicalWorkLimit(298150,100000,3,2,1,1000,2);
    CHECK(tiny.valid && tiny.carbonJ>0 && !tiny.methaneJ && tiny.methaneDeltaMilliJ<0);
    for (auto v:{chemicalWorkLimit(298150,0,1,4,1,1000),chemicalWorkLimit(298150,3170,1,4,1,1000),
                 chemicalWorkLimit(298150,100000,0,4,1,1000),chemicalWorkLimit(298150,100000,1,1,1,1000),
                 chemicalWorkLimit(298150,100000,1,4,1,0),chemicalWorkLimit(1,100000,1,4,1,1000),
                 chemicalWorkLimit(1200000,10000000,1,4,1,1000),chemicalWorkLimit(400000,100000,1,4,1,1000)})
        CHECK(v==ChemicalWork{});

    // Independent floating-point evaluation at a JANAF knot. Individual
    // rounded corrections should be within 1.1 mJ/mmol even at the edges.
    for (int p:{3171,100000,10000000}) for (int c:{1,3000000}) for (int h:{4,3000000})
        for (int m:{0,1,3000000}) for (int inert:{1,1000000}) {
            const auto v=chemicalWorkLimit(298150,p,c,h,m,1000,inert);
            const double k=(p-3170)/100000.0/(c+h+m+inert);
            const double q=1/(k*c)/(k*h)/(k*h);
            const double rt=8.314462618*298.15;
            CHECK(v.valid && std::abs(v.carbonDeltaMilliJ+79893-rt*std::log(q))<1.1);
            CHECK(std::abs(v.methaneDeltaMilliJ+130661-rt*std::log(q*k*std::max(1,m)/(k*h)/(k*h)))<1.1);
        }
    for (int bad=0;bad<7;++bad) {
        bool rejected=false;
        try {
            (void)chemicalWorkLimit(bad==0?0:298150,bad==1?10000001:100000,bad==2?-1:20,
                                    bad==3?3000001:20,bad==4?-1:0,bad==5?1001:1000,bad==6?0:1);
        } catch (const std::invalid_argument&) { rejected=true; }
        CHECK(rejected);
    }
}
