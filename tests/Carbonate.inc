{
    // At 25 C pure water is neutral at half the catalog pKw (13.997).
    const auto pure=carbonateState(0,1000,0,298150);
    CHECK(pure.valid && pure.phMilli==6999 && pure.residualNano==0);
    CHECK(pure.co2Mmol==0 && pure.bicarbonateMmol==0 && pure.carbonateMmol==0);
    const auto acid=carbonateState(200000,100000,0,298150);
    const auto half=carbonateState(200000,100000,1000,298150);
    const auto buffer=carbonateState(200000,100000,2000,298150);
    const auto basic=carbonateState(200000,100000,3000,298150);
    CHECK(acid.phMilli==4529 && half.phMilli==6352 && buffer.phMilli==8318 && basic.phMilli==10192);
    CHECK(half.co2Mmol==99968 && half.bicarbonateMmol==100021 && half.carbonateMmol==11);
    CHECK(buffer.co2Mmol==2119 && buffer.bicarbonateMmol==195970 && buffer.carbonateMmol==1911);
    CHECK(acid.co2Mmol>half.co2Mmol && basic.carbonateMmol>buffer.carbonateMmol);
    CHECK(carbonateState(200000,100000,2000,273150).phMilli==8598);
    CHECK(carbonateState(200000,100000,2000,323150).phMilli==8156);
    CHECK(carbonateState(821547,10288951,8334,273512).phMilli==12837);
    for (int t:{273150,273650,298150,323150}) {
        for (int volume:{1000,300000,100000000}) {
            for (int c:{0,1,std::min(3000000,10*volume)}) {
                int previous=0;
                for (int alk:{0,1,1000,9999,10000}) {
                    const auto r=carbonateState(c,volume,alk,t);
                    CHECK(r.valid && r.phMilli>=previous && r.phMilli<14000);
                    CHECK(r.co2Mmol>=0 && r.bicarbonateMmol>=0 && r.carbonateMmol>=0);
                    CHECK(r.co2Mmol+r.bicarbonateMmol+r.carbonateMmol==c);
                    CHECK(r.residualNano>=-1 && r.residualNano<=1);
                    previous=r.phMilli;
                }
            }
        }
    }
    for (int t:{1,273149,323151,1200000}) CHECK(!carbonateState(1000,1000,1000,t).valid);
    CHECK(!carbonateState(-1,1000,1000,298150).valid);
    CHECK(!carbonateState(3000001,1000000,1000,298150).valid);
    CHECK(!carbonateState(10001,1000,1000,298150).valid);
    CHECK(!carbonateState(1000,999,1000,298150).valid);
    CHECK(!carbonateState(1000,100000001,1000,298150).valid);
    CHECK(!carbonateState(1000,1000,-1,298150).valid);
    CHECK(!carbonateState(1000,1000,10001,298150).valid);
}
