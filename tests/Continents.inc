{
    auto planet=startInterior(600,1000,1000);
    auto frozen=startInterior(600,0,1000);
    auto globe=startContinents(planet);
    auto still=startContinents(frozen);
    auto repeat=globe;
    const auto initial=globe;
    CHECK(initial.rows==still.rows && initial.landPermille==319);
    CHECK(landMap(initial).size()==2079);
    bool shifted=false, latitude=false, feedback=false;
    for (int step=1;step<=512;++step) {
        advanceInterior(planet,step);
        advanceInterior(frozen,step);
        advanceContinents(globe,planet,step);
        advanceContinents(repeat,planet,step);
        advanceContinents(still,frozen,step);
        CHECK(globe==repeat);
        CHECK(still.rows==initial.rows && still.phaseMilliDeg==0);
        CHECK(still.weatheringFactorPermille==initial.weatheringFactorPermille);
        CHECK(still.albedoOffsetPermille==initial.albedoOffsetPermille);
        CHECK(globe.landPermille>200 && globe.landPermille<400);
        CHECK(globe.weatheringFactorPermille>=0 && globe.weatheringFactorPermille<=2000);
        CHECK(globe.albedoOffsetPermille>=-40 && globe.albedoOffsetPermille<=40);
        shifted|=globe.rows!=initial.rows;
        latitude|=globe.polarLandPermille!=initial.polarLandPermille;
        feedback|=globe.weatheringFactorPermille!=initial.weatheringFactorPermille &&
                  globe.albedoOffsetPermille!=initial.albedoOffsetPermille;
        const auto map=landMap(globe);
        CHECK(map.size()==2079 && map.back()!='\n');
        int dry=0, tropical=0, polar=0, coastal=0;
        for (int y=0;y<32;++y) {
            if (y) CHECK(map[65*y-1]=='\n');
            for (int x=0;x<64;++x) {
                const int pos=y*65+x;
                CHECK(map[pos]=='#' || map[pos]=='.');
                if (map[pos]!='#') continue;
                ++dry;
                tropical+=y>=10 && y<=21;
                polar+=y==0 || y==31;
                coastal+=map[65*y+(x+63)%64]=='.' || map[65*y+(x+1)%64]=='.' ||
                         (y>0 && map[pos-65]=='.') || (y<31 && map[pos+65]=='.');
            }
        }
        CHECK(globe.landPermille==(dry*1000+1024)/2048);
        CHECK(globe.tropicalLandPermille==(1000*tropical+dry/2)/dry);
        CHECK(globe.polarLandPermille==(1000*polar+dry/2)/dry);
        CHECK(globe.coastPermille==(1000*coastal+dry/2)/dry);
    }
    CHECK(shifted && latitude && feedback);
    CHECK(globe.landPermille==318 && globe.weatheringFactorPermille==969 && globe.albedoOffsetPermille==-5);
    // Rotate both markers one column east, crossing the longitude seam.
    auto rotated=startInterior(600,1000,1000);
    rotated.longitudeA+=5625;
    rotated.longitudeB+=5625;
    const auto east=startContinents(rotated);
    for (int i=0;i<32;++i) CHECK(east.rows[i]==std::rotl(initial.rows[i],1));
    CHECK(east.coastPermille==initial.coastPermille);
    bool invalid=false;
    try { advanceContinents(globe,planet,512); }
    catch (const std::invalid_argument&) { invalid=true; }
    CHECK(invalid && globe==repeat);
}
