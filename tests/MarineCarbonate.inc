{
    // Bypass the marine fit at S=0, including the fresh-only high temperature range.
    for (int t:{273149,273150,298150,313001,323150,323151}) {
        const auto plain=carbonateState(200000,100000,2000,t);
        const auto zero=marineCarbonateState(200000,100000,2000,t,0);
        CHECK(plain.valid==zero.valid && plain.phMilli==zero.phMilli);
        CHECK(plain.co2Mmol==zero.co2Mmol && plain.bicarbonateMmol==zero.bicarbonateMmol);
        CHECK(plain.carbonateMmol==zero.carbonateMmol && plain.residualNano==zero.residualNano);
    }
    const auto ocean=marineCarbonateState(200000,100000,2300,298150,35000);
    CHECK(ocean.valid && ocean.phMilli==8210 && ocean.co2Mmol==725);
    CHECK(ocean.bicarbonateMmol==169571 && ocean.carbonateMmol==29704);
    CHECK(marineCarbonateState(200000,100000,2000,298150,35000).phMilli==7397);
    CHECK(marineCarbonateState(0,1000,0,298150,35000).phMilli==6605);
    CHECK(marineCarbonateState(200000,100000,2000,273150,1000).phMilli==8345);
    CHECK(marineCarbonateState(200000,100000,2000,313000,40000).phMilli==7181);
    CHECK(marineWaterActivity(0)==1000 && marineWaterActivity(35000)==981);
    CHECK(marineWaterActivity(40000)==978);
    CHECK(marineWaterActivity(-1)==0 && marineWaterActivity(40001)==0);
    for (int s=1;s<=40000;++s) CHECK(marineWaterActivity(s)<=marineWaterActivity(s-1));
    for (int s:{1000,15839,35000,40000}) {
        for (int t:{273150,287526,298150,313000}) {
            for (int v:{1000,300000,100000000}) {
                for (int c:{0,1,std::min(3000000,10*v)}) {
                    int last=0;
                    for (int alk:{0,1,1000,9999,10000}) {
                        const auto solution=marineCarbonateState(c,v,alk,t,s);
                        CHECK(solution.valid && solution.phMilli>=last && solution.phMilli<14000);
                        CHECK(solution.co2Mmol>=0 && solution.bicarbonateMmol>=0 && solution.carbonateMmol>=0);
                        CHECK(solution.co2Mmol+solution.bicarbonateMmol+solution.carbonateMmol==c);
                        CHECK(solution.residualNano>=-1 && solution.residualNano<=1);
                        last=solution.phMilli;
                    }
                }
            }
        }
    }
    for (int s:{-1,1,999,40001}) CHECK(!marineCarbonateState(1000,1000,1000,298150,s).valid);
    for (int t:{1,273149,313001,1200000}) CHECK(!marineCarbonateState(1000,1000,1000,t,35000).valid);
    CHECK(!marineCarbonateState(-1,1000,1000,298150,35000).valid);
    CHECK(!marineCarbonateState(3000001,1000000,1000,298150,35000).valid);
    CHECK(!marineCarbonateState(10001,1000,1000,298150,35000).valid);
    CHECK(!marineCarbonateState(1000,999,1000,298150,35000).valid);
    CHECK(!marineCarbonateState(1000,100000001,1000,298150,35000).valid);
    CHECK(!marineCarbonateState(1000,1000,-1,298150,35000).valid);
    CHECK(!marineCarbonateState(1000,1000,10001,298150,35000).valid);
}
