{
    int oxidation=0,negativity=0,melting=0,boiling=0,phases=0;
    for (std::size_t i=0;i<elementProperties.size();++i) {
        const auto& p=elementProperties[i];
        CHECK(periodicTable[i].number==int(i)+1);
        CHECK(!p.phase.empty() && !p.configuration.empty());
        oxidation+=!p.oxidationStates.empty();
        negativity+=!p.electronegativity.empty();
        melting+=!p.meltingK.empty();
        boiling+=!p.boilingK.empty();
        auto phase=elementPhase(int(i)+1,298150,101325);
        if (phase!="Unknown") {
            ++phases;
            CHECK(phase==p.phase);
        }
    }
    CHECK(oxidation==117 && negativity==95 && melting==103 && boiling==93 && phases==7);
    CHECK(elementProperties[7].oxidationStates=="-2" && elementProperties[7].electronegativity=="3.44");
    CHECK(elementProperties[7].meltingK=="54.36" && elementProperties[7].boilingK=="90.2");
    CHECK(elementProperties[112].oxidationStates.empty());
    const auto& og=elementProperties.back();
    CHECK(og.phase=="Expected to be a Gas" && og.configuration.ends_with("(predicted)"));
    CHECK(og.meltingK.empty() && og.boilingK.empty() && og.electronegativity.empty());
    CHECK(elementPhase(8,50000,101325)=="Solid");
    CHECK(elementPhase(8,80000,101325)=="Liquid");
    CHECK(elementPhase(8,90000,101325)=="Unknown");
    CHECK(elementPhase(8,90200,101325)=="Unknown");
    CHECK(elementPhase(8,91000,101325)=="Gas");
    CHECK(elementPhase(7,80000,101325)=="Gas");
    CHECK(elementPhase(35,298150,101325)=="Liquid");
    CHECK(elementPhase(80,298150,101325)=="Liquid");
    CHECK(elementPhase(26,1000000,101325)=="Solid");
    for (int z:{0,2,6,33,118,119}) CHECK(elementPhase(z,298150,101325)=="Unknown");
    CHECK(elementPhase(8,80000,101400)=="Unknown");
    CHECK(elementPhase(8,0,101325)=="Unknown" && elementPhase(8,1200001,101325)=="Unknown");
}
