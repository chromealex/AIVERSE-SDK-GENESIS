{
    // Procedural gait: deer (examples/fauna.py earth traits) and synthetic 2/6/8-leg rigs.
    using namespace genesis::gait;
    struct Row {const char* name; const char* parent; int64_t x, y, z;};
    const std::vector<Row> deerRows{
        {"root","",0,0,0},{"pelvis","root",-460000,811000,0},{"spine","pelvis",0,811000,0},
        {"chest","spine",460000,811000,0},{"neck","chest",460000,894200,0},
        {"head","neck",790174,1269849,0},{"tail","pelvis",-610800,957120,0},
        {"rearR_hip","pelvis",-460000,811000,111600},{"rearR_stifle","rearR_hip",-341594,549858,111600},
        {"rearR_hock","rearR_stifle",-603547,342242,111600},{"rearR_fetlock","rearR_hock",-605169,120028,111600},
        {"rearR_hoof","rearR_fetlock",-566241,51093,111600},
        {"frontR_shoulder","chest",460000,811000,111600},{"frontR_elbow","frontR_shoulder",359436,563645,111600},
        {"frontR_carpus","frontR_elbow",443780,322778,111600},{"frontR_fetlock","frontR_carpus",387010,120028,111600},
        {"frontR_hoof","frontR_fetlock",425938,51093,111600},
        {"rearL_hip","pelvis",-460000,811000,-111600},{"rearL_stifle","rearL_hip",-335106,549858,-111600},
        {"rearL_hock","rearL_stifle",-558131,342242,-111600},{"rearL_fetlock","rearL_hock",-490007,120028,-111600},
        {"rearL_hoof","rearL_fetlock",-451079,51093,-111600},
        {"frontL_shoulder","chest",460000,811000,-111600},{"frontL_elbow","frontL_shoulder",365924,563645,-111600},
        {"frontL_carpus","frontL_elbow",489196,322778,-111600},{"frontL_fetlock","frontL_carpus",502172,120028,-111600},
        {"frontL_hoof","frontL_fetlock",541100,51093,-111600}};
    auto makeRig=[](const std::vector<Row>& rows,const std::vector<std::string>& prefixes,
                    const char* body,const char* head,const char* tail) {
        Rig rig;
        auto find=[&](const std::string& n) {
            for (size_t i=0;i<rig.bones.size();++i) if (rig.bones[i].name==n) return int(i);
            return -1;
        };
        for (const auto& r : rows)
            rig.bones.push_back({r.name,*r.parent ? find(r.parent) : -1,{r.x*1e-6,r.y*1e-6,r.z*1e-6}});
        for (const auto& p : prefixes) {
            std::vector<int> chain;
            for (size_t i=0;i<rig.bones.size();++i)
                if (rig.bones[i].name.rfind(p+"_",0)==0) chain.push_back(int(i));
            rig.legs.push_back(chain);
        }
        rig.body=find(body);
        rig.head=head ? find(head) : -1;
        rig.tail=tail ? find(tail) : -1;
        return rig;
    };
    std::vector<std::string> names;  // keeps synthetic names alive for Row pointers
    names.reserve(256);
    auto keep=[&](std::string s) {names.push_back(std::move(s));return names.back().c_str();};
    std::vector<Row> bipedRows{{"root","",0,0,0},{"pelvis","root",0,1000000,0},
                               {"chest","pelvis",60000,1350000,0},{"head","chest",120000,1600000,0}};
    for (int side : {1,-1}) {
        const std::string s=side>0 ? "R" : "L";
        const int64_t z=side*120000;
        bipedRows.push_back({keep(s+"_hip"),"pelvis",0,1000000,z});
        bipedRows.push_back({keep(s+"_knee"),keep(s+"_hip"),200000,520000,z});
        bipedRows.push_back({keep(s+"_ankle"),keep(s+"_knee"),-100000,200000,z});
        bipedRows.push_back({keep(s+"_toe"),keep(s+"_ankle"),50000,0,z});
    }
    std::vector<Row> hexRows{{"root","",0,0,0},{"thorax","root",0,100000,0},
                             {"head","thorax",160000,110000,0},{"abdomen","thorax",-150000,100000,0}};
    std::vector<std::string> hexLegs, octLegs;
    for (int i=0;i<3;++i) for (int side : {1,-1}) {
        const int64_t x=90000-90000*i;
        const std::string n=(side>0 ? "R" : "L")+std::to_string(i+1);
        hexLegs.push_back(n);
        hexRows.push_back({keep(n+"_coxa"),"thorax",x,100000,side*60000});
        hexRows.push_back({keep(n+"_femur"),keep(n+"_coxa"),x,100000,side*100000});
        hexRows.push_back({keep(n+"_tibia"),keep(n+"_femur"),x,170000,side*200000});
        hexRows.push_back({keep(n+"_tip"),keep(n+"_tibia"),x,0,side*300000});
    }
    std::vector<Row> octRows{{"root","",0,0,0},{"cephalothorax","root",0,120000,0},
                             {"abdomen","cephalothorax",-200000,130000,0}};
    for (int i=0;i<4;++i) for (int side : {1,-1}) {
        const int64_t x=75000-50000*i, f=x*5/2;
        const std::string n=(side>0 ? "R" : "L")+std::to_string(i+1);
        octLegs.push_back(n);
        auto at=[&](double t){return int64_t(std::llround(x+t*(f-x)));};
        octRows.push_back({keep(n+"_coxa"),"cephalothorax",x,120000,side*60000});
        octRows.push_back({keep(n+"_femur"),keep(n+"_coxa"),at(.15),120000,side*100000});
        octRows.push_back({keep(n+"_patella"),keep(n+"_femur"),at(.5),220000,side*200000});
        octRows.push_back({keep(n+"_tarsus"),keep(n+"_patella"),at(.85),140000,side*320000});
        octRows.push_back({keep(n+"_tip"),keep(n+"_tarsus"),f,0,side*380000});
    }
    const Rig deer=makeRig(deerRows,{"rearR","frontR","rearL","frontL"},"root","head","tail");
    const Rig biped=makeRig(bipedRows,{"R","L"},"pelvis","head",nullptr);
    const Rig hexapod=makeRig(hexRows,hexLegs,"thorax","head","abdomen");
    const Rig octopod=makeRig(octRows,octLegs,"cephalothorax",nullptr,"abdomen");

    auto request=[](const Rig& rig,int gravity) {
        std::string s="{\"gravityMilliG\":"+std::to_string(gravity)+",\"bones\":[";
        for (size_t i=0;i<rig.bones.size();++i) {
            const auto& b=rig.bones[i];
            auto um=[](double v){return std::to_string(std::llround(v*1e6));};
            s+=std::string(i ? "," : "")+"{\"name\":\""+b.name+"\",\"parent\":\""+
               (b.parent<0 ? "" : rig.bones[b.parent].name)+"\",\"positionUm\":["+
               um(b.rest.x)+","+um(b.rest.y)+","+um(b.rest.z)+"]}";
        }
        s+="],\"legs\":[";
        for (size_t l=0;l<rig.legs.size();++l) {
            s+=l ? ",[" : "[";
            for (size_t j=0;j<rig.legs[l].size();++j)
                s+=std::string(j ? "," : "")+"\""+rig.bones[rig.legs[l][j]].name+"\"";
            s+="]";
        }
        s+="],\"body\":\""+rig.bones[rig.body].name+"\"";
        if (rig.head>=0) s+=",\"head\":\""+rig.bones[rig.head].name+"\"";
        if (rig.tail>=0) s+=",\"tail\":\""+rig.bones[rig.tail].name+"\"";
        return s+"}";
    };

    struct Expect {const Rig* rig; const char* pattern; double duty;};
    for (const auto& e : {Expect{&deer,"lateral-walk",.75},Expect{&biped,"biped-walk",.60},
                          Expect{&hexapod,"tripod",.55},Expect{&octopod,"tetrapod",.60}}) {
        const auto r=solve(*e.rig,{});
        CHECK(r.pattern==e.pattern && r.duty==e.duty && r.legs.size()==e.rig->legs.size());
        CHECK(r.checks.maxStanceSlip<1e-3 && r.checks.maxLengthError<1e-5 && r.checks.unreachable==0);
        CHECK(r.checks.minContacts>=(r.legs.size()==2 ? 1 : int(r.legs.size())/2));
        CHECK(r.clips.size()==3 && r.clips[0].name=="Walk" && r.clips[1].name=="WalkRootMotion" && r.clips[2].name=="Idle");
        CHECK(std::isfinite(r.cycle) && r.cycle>0 && r.speed>0 && r.stride>0);
        CHECK(std::abs(r.speed*r.cycle-r.stride)<1e-9);
        // Reach never slows the walk: the Froude speed holds, crouch stays within 8 % of hip height.
        CHECK(std::abs(r.speed-std::sqrt(.25*9.81*r.hipHeight))<1e-9);
        CHECK(r.crouch>=0 && r.crouch<=.08*r.hipHeight+1e-12);
        // Phases: alternate groups at half a cycle, every footfall at a table value.
        int early=0;
        for (const auto& g : r.legs) {
            CHECK(g.phase>=0 && g.phase<1);
            early+=g.phase<.5;
        }
        CHECK(early==int(r.legs.size())/2);
        for (const auto& clip : r.clips) {
            CHECK(clip.timesUs.size()==49 && clip.timesUs.front()==0);
            for (size_t k=1;k<clip.timesUs.size();++k) CHECK(clip.timesUs[k]>clip.timesUs[k-1]);
            for (const auto& [bone,keys] : clip.rotations) {
                CHECK(keys.size()==49 && keys.front()==keys.back());
                for (const auto& q : keys) {
                    const double n=std::sqrt(double(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]))*1e-6;
                    CHECK(std::abs(n-1)<1e-5 && q[3]>=0);
                }
            }
            if (clip.name!="WalkRootMotion")
                for (const auto& [bone,keys] : clip.translations) CHECK(keys.front()==keys.back());
        }
        CHECK(std::abs(r.clips[2].timesUs.back()-3000000)<=1);
        const auto& root=r.clips[1].translations[0].second;
        CHECK(std::abs(root.back()[0]-root.front()[0]-std::llround(r.stride*1e6))<=1);
    }
    // Footfall order of the lateral-sequence walk: RH, RF, LH, LF.
    {
        const auto r=solve(deer,{});
        CHECK(r.legs[0].side==1 && r.legs[0].order==1 && r.legs[0].phase==0);
        CHECK(r.legs[1].side==1 && r.legs[1].order==0 && r.legs[1].phase==.25);
        CHECK(r.legs[2].side==-1 && r.legs[2].phase==.5 && r.legs[3].phase==.75);
        const auto h=solve(hexapod,{});
        // L1 R2 L3 lift together.
        CHECK(h.legs[1].phase==h.legs[2].phase && h.legs[2].phase==h.legs[5].phase && h.legs[0].phase!=h.legs[1].phase);
    }
    // Gravity: lower g walks slower with a longer cycle; stride is size-limited, not g-limited.
    {
        const auto earth=solve(deer,{1.,48,.25}), mars=solve(deer,{.38,48,.25});
        CHECK(mars.speed<earth.speed && mars.cycle>earth.cycle && mars.stride==earth.stride);
        CHECK(std::abs(mars.cycle/earth.cycle-std::sqrt(1/.38))<1e-9);
        const auto slow=solve(biped,{1.,48,.25}), light=solve(biped,{.38,48,.25});
        CHECK(!slow.reachLimited && light.speed<slow.speed && light.cycle>slow.cycle);
        CHECK(std::abs(slow.speed-std::sqrt(.25*9.81*1.))<1e-9);
    }
    // Gait ladder: faster gaits and transitions, from size, mass and gravity.
    {
        auto names=[](const Result& r) {std::string s;for (const auto& g : r.gaits) s+=g.name+" ";return s;};
        auto with=[](double gravity,double mass) {Options o;o.gravity=gravity;o.gaits=true;o.massKg=mass;return o;};
        const auto plain=solve(deer,{}), r=solve(deer,with(1,0));
        CHECK(names(r)=="Walk Trot Gallop " && r.load>0 && r.load<1.6);
        // The walk does not change when the ladder is asked for.
        for (int c=0;c<3;++c) CHECK(r.clips[c].rotations==plain.clips[c].rotations && r.clips[c].translations==plain.clips[c].translations);
        CHECK(r.clips.size()==9 && r.clips[5].name=="WalkToTrot" && r.clips[8].name=="GallopToTrot");
        CHECK(r.checks.maxStanceSlip<1e-4 && r.checks.unreachable==0 && r.checks.maxLengthError<1e-5);
        for (size_t i=1;i<r.gaits.size();++i) CHECK(r.gaits[i].speed>r.gaits[i-1].speed && r.gaits[i].duty<r.gaits[i-1].duty);
        // Transitions start on the old gait's first key and end on the new gait's.
        auto clip=[&](const std::string& n)->const Clip& {for (const auto& c : r.clips) if (c.name==n) return c;CHECK(false);return r.clips[0];};
        auto near=[](const auto& a,const auto& b) {
            for (size_t i=0;i<a.size();++i) if (std::llabs(a[i]-b[i])>3) return false;
            return true;
        };
        for (const auto& [from,to] : {std::pair<std::string,std::string>{"Walk","Trot"},{"Trot","Walk"},{"Trot","Gallop"},{"Gallop","Trot"}}) {
            const Clip& t=clip(from+"To"+to);
            const Clip& a=clip(from);
            const Clip& b=clip(to);
            CHECK(!t.loop && t.timesUs.size()==97);
            for (const auto& [bone,keys] : t.rotations) {
                for (const auto& [ab,ak] : a.rotations) if (ab==bone) CHECK(near(keys.front(),ak.front()));
                for (const auto& [bb,bk] : b.rotations) if (bb==bone) CHECK(near(keys.back(),bk.front()));
            }
            CHECK(near(t.translations[0].second.front(),a.translations[0].second.front()));
            CHECK(near(t.translations[0].second.back(),b.translations[0].second.front()));
        }
        const auto again=solve(deer,with(1,0));
        for (size_t c=0;c<r.clips.size();++c) CHECK(again.clips[c].rotations==r.clips[c].rotations);
        // Heavy bodies amble, heavier planets leave only the walk, small ones bound.
        CHECK(names(solve(deer,with(1,3000)))=="Walk Amble ");
        CHECK(names(solve(deer,with(3,0)))=="Walk Amble " && names(solve(deer,with(4,0)))=="Walk ");
        CHECK(names(solve(deer,with(1,1)))=="Walk Trot Bound ");
        CHECK(names(solve(biped,with(1,70)))=="Walk Run " && names(solve(biped,with(.3,70)))=="Walk Hop ");
        CHECK(names(solve(hexapod,with(1,0)))=="Walk Run " && names(solve(octopod,with(1,0)))=="Walk Run ");
        for (const auto* rig : {&biped,&hexapod,&octopod}) {
            for (double gr : {.3,1.,2.}) {
                const auto x=solve(*rig,with(gr,0));
                CHECK(x.checks.maxStanceSlip<1e-4 && x.checks.unreachable==0);
            }
        }
        // Lower gravity: every gait slower, same strides.
        const auto moon=solve(deer,with(.38,0));
        CHECK(moon.gaits[1].speed<r.gaits[1].speed && moon.gaits[1].stride==r.gaits[1].stride);
    }
    // Actions: Jump, Climb, Dig, Paddle.
    {
        for (const auto* rig : {&deer,&biped,&hexapod,&octopod}) {
            for (double gr : {.3,1.,2.5}) {
                Options o;o.gravity=gr;o.actions=true;
                const auto r=solve(*rig,o);
                CHECK(r.clips.size()==7 && r.clips[3].name=="Jump" && r.clips[4].name=="Climb" &&
                      r.clips[5].name=="Dig" && r.clips[6].name=="Paddle");
                CHECK(r.checks.maxStanceSlip<1e-4 && r.checks.unreachable==0 && r.checks.maxLengthError<1e-5);
                const Clip& jump=r.clips[3];
                CHECK(!jump.loop && r.clips[4].loop && r.clips[5].loop && r.clips[6].loop);
                // The jump starts and ends standing: same keys as the first Idle key's legs at rest.
                for (const auto& [bone,keys] : jump.rotations)
                    for (int i=0;i<4;++i) CHECK(std::llabs(keys.front()[i]-keys.back()[i])<=3);
                // Height ~ 0.5 m / g, capped at 1.5 hip heights; air time 2 sqrt(2H/g).
                CHECK(std::abs(r.jumpHeight-std::min(.5/gr,1.5*r.hipHeight))<1e-12);
                CHECK(std::abs(r.jumpAir-2*std::sqrt(2*r.jumpHeight/(9.81*gr)))<1e-9);
                double apex=-1e9;
                for (const auto& k : jump.translations[0].second) apex=std::max(apex,k[1]*1e-6);
                CHECK(apex>r.jumpHeight);
            }
        }
        Options earth;earth.actions=true;
        Options heavy=earth;heavy.gravity=2;
        CHECK(solve(deer,heavy).climbSpeed<solve(deer,earth).climbSpeed);
        // Both ladders together: Walk, Root, Idle, gaits, transitions, actions.
        Options both=earth;both.gaits=true;
        const auto r=solve(deer,both);
        CHECK(r.clips.size()==13 && r.clips.back().name=="Paddle" && r.checks.unreachable==0);
    }
    // Poses: held over planted feet, rise and pitch limited by the legs' reach.
    {
        Options o;
        Pose low;low.name="Low";low.drop=.14;low.pitch=.04;low.tremble=.004;
        Pose high;high.name="High";high.drop=-.5;high.pitch=-.3;high.sway=.01;high.frames=48;high.period=1.5;
        o.poses={low,high};
        for (const auto* rig : {&deer,&biped,&hexapod,&octopod}) {
            const auto r=solve(*rig,o);
            CHECK(r.clips.size()==5 && r.clips[3].name=="Low" && r.clips[4].name=="High");
            CHECK(r.checks.maxStanceSlip<1e-4 && r.checks.unreachable==0);
            CHECK(r.clips[3].timesUs.size()==97 && r.clips[4].timesUs.size()==49 && r.clips[4].timesUs.back()==1500000);
            // The low pose lowers the body bone below its rest height.
            const auto& body=r.clips[3].translations[0].second;
            CHECK(body[24][1]<std::llround(rig->bones[rig->body].rest.y*1e6));
        }
        Options bad;
        Pose p;p.frames=8;
        bad.poses={p};
        bool threw=false;
        try {solve(deer,bad);} catch (const std::invalid_argument&) {threw=true;}
        CHECK(threw);
    }
    // Plugin method: deterministic replies, integer fields, strict rejection.
    {
        const auto deerArgs=request(deer,1000);
        auto replace0=[](std::string s,const std::string& from,const std::string& to) {
            const auto at=s.find(from);
            CHECK(at!=std::string::npos);
            return s.replace(at,from.size(),to);
        };
        CHECK(deerArgs.size()>1024);
        const auto a=invoke("gait",deerArgs).data, b=invoke("gait",deerArgs).data;
        CHECK(a==b);
        const auto reply=plugins::json::parseOr(a);
        CHECK(reply["method"].str()=="gait" && reply["pattern"].str()=="lateral-walk");
        CHECK(reply["legCount"].i64()==4 && reply["dutyPermille"].i64()==750 && reply["froudePermille"].i64()==250);
        CHECK(reply["checks"]["maxStanceSlipUm"].i64()<1000 && reply["checks"]["unreachable"].i64()==0);
        CHECK(reply["clips"].arr.size()==3 && reply["clips"].arr[0]["rotations"].find("rearR_hip"));
        CHECK(reply["clips"].arr[0]["translations"].find("root"));
        {
            const auto ladder=plugins::json::parseOr(invoke("gait",replace0(deerArgs,"\"gravityMilliG\":1000","\"gravityMilliG\":1000,\"gaits\":true,\"massGrams\":300000")).data);
            CHECK(ladder["gaits"].arr.size()==3 && ladder["gaits"].arr[2]["name"].str()=="Gallop");
            CHECK(ladder["clips"].arr.size()==9 && ladder["massGrams"].i64()==300000 && ladder["loadPermille"].i64()>0);
            CHECK(!reply.find("gaits"));
            const auto acts=plugins::json::parseOr(invoke("gait",replace0(deerArgs,"\"gravityMilliG\":1000","\"gravityMilliG\":1000,\"actions\":true")).data);
            CHECK(acts["clips"].arr.size()==7 && acts["actions"]["jumpHeightUm"].i64()==500000 && !reply.find("actions"));
        }
        const auto mars=plugins::json::parseOr(invoke("gait",request(deer,380)).data);
        CHECK(mars["cycleUs"].i64()>reply["cycleUs"].i64() && mars["speedUmPerSecond"].i64()<reply["speedUmPerSecond"].i64());
        for (const auto* rig : {&biped,&hexapod,&octopod}) {
            const auto r=plugins::json::parseOr(invoke("gait",request(*rig,1000)).data);
            CHECK(r["checks"]["maxStanceSlipUm"].i64()<1000 && r["checks"]["maxLengthErrorUm"].i64()<10);
        }
        auto replace=[](std::string s,const std::string& from,const std::string& to) {
            const auto at=s.find(from);
            CHECK(at!=std::string::npos);
            return s.replace(at,from.size(),to);
        };
        const std::string big(256*1024+1,' ');
        for (const auto& bad : {std::string("[]"),std::string("{"),big+"{}",
                                replace(deerArgs,"\"gravityMilliG\":1000","\"gravityMilliG\":1.5"),
                                replace(deerArgs,"\"gravityMilliG\":1000","\"gravityMilliG\":0"),
                                replace(deerArgs,"\"gravityMilliG\":1000","\"gravityMilliG\":1000,\"gravityMilliG\":1000"),
                                replace(deerArgs,"\"gravityMilliG\":1000","\"gravityMilliG\":1000,\"speed\":1"),
                                replace(deerArgs,"\"gravityMilliG\":1000","\"gravityMilliG\":1000,\"frames\":8"),
                                replace(deerArgs,"\"gravityMilliG\":1000","\"gravityMilliG\":1000,\"froudePermille\":2000"),
                                replace(deerArgs,"\"gravityMilliG\":1000","\"gravityMilliG\":1000,\"gaits\":1"),
                                replace(deerArgs,"\"gravityMilliG\":1000","\"gravityMilliG\":1000,\"massGrams\":0"),
                                replace(deerArgs,"\"parent\":\"root\"","\"parent\":\"nowhere\""),
                                replace(deerArgs,"\"body\":\"root\"","\"body\":\"rearR_hip\""),
                                replace(deerArgs,"\"rearR_hip\",\"rearR_stifle\"","\"rearR_hip\",\"rearR_hock\""),
                                replace(deerArgs,"\"frontL_hoof\"]]","\"frontL_hoof\"],[\"tail\",\"head\",\"neck\"]]"),
                                replace(deerArgs,"[0,0,0]","[0,0]")})
            invoke("gait",bad,false);
        bool threw=false;
        try {
            Rig one=deer;
            one.legs.resize(1);
            solve(one,{});
        } catch (const std::invalid_argument&) {threw=true;}
        CHECK(threw);
    }
}
