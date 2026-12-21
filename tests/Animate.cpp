// Clip choice from behaviour (src/Animate.h): gait ladder with hysteresis and transition clips,
// moods while standing, water and air manoeuvres. Deterministic.
#include "Animate.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace aiverse::genesis::animate;

static int failures=0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %s:%d %s\n",__FILE__,__LINE__,#c); ++failures; } } while (0)

int main() {
    const std::vector<std::string> names{"Walk","WalkRootMotion","Idle","Trot","Gallop","WalkToTrot","TrotToWalk","TrotToGallop",
                                         "GallopToTrot","Jump","Climb","Dig","Paddle","Fear","Threat","Curious"};
    const std::vector<float> dur{.6f,.6f,3.f,.5f,.35f,2.3f,2.3f,1.7f,1.7f,1.5f,1.f,.3f,.8f,2.f,2.f,2.f};
    const Library L=Library::from(names,dur,{{"Walk",1.f},{"Trot",2.5f},{"Gallop",5.f}},1.f);
    CHECK(L.gaits.size()==3 && L.links.size()==4 && L.idle==2 && L.fear==13 && L.paddle==12);
    auto name=[&](int c) { return c>=0 ? names[std::size_t(c)] : std::string("-"); };

    // Broken ground: the jump follows the leap's phases, climbing plays at the climbing speed.
    {
        Library J=L;
        // The clip of an 0.8 m hip on Earth: crouch .4 + push .133, .6386 in the air, land .266, recover .4.
        J.durations[9]=.4f+.133f+.6386f+.266f+.4f;
        J.setActions(1,.8f,1.4f);
        CHECK(std::abs(J.takeOff-.533f)<.01f && std::abs(J.touchDown-1.171f)<.01f);
        CHECK(std::abs(J.climbSpeed-1.4f*std::sqrt(.2f))<1e-4f);
        State s;
        Input in; in.dt=1.f/60; in.speed=2; in.action=Action::jump;
        float last=-1;
        for (int k=0;k<=30;++k) {
            in.actionT=k*.1f;
            const Sample a=update(J,s,in);
            CHECK(name(a.clipA)=="Jump" && !a.loopA && a.timeA>last && a.timeA<J.durations[9]);
            if (k==10) CHECK(std::abs(a.timeA-J.takeOff)<1e-4f);
            if (k==20) CHECK(std::abs(a.timeA-J.touchDown)<1e-4f);
            last=a.timeA;
        }
        in.action=Action::none;
        const Sample after=update(J,s,in);
        CHECK(name(after.clipA)=="Trot" && name(after.clipB)=="Jump" && after.loopA);
        in.action=Action::climb; in.speed=J.climbSpeed;
        update(J,s,in);
        const float t0=s.time;
        update(J,s,in);
        CHECK(name(s.clip)=="Climb" && std::abs(s.time-t0-in.dt)<1e-5f);
        in.action=Action::dig; in.speed=0; in.mood=Mood::fear;
        CHECK(name(update(J,s,in).clipA)=="Dig");
        // A body without the clip keeps to its gaits.
        Library bare=L; bare.jump=bare.climb=bare.dig=-1;
        State q; in.action=Action::jump; in.speed=1; in.mood=Mood::calm;
        CHECK(name(update(bare,q,in).clipA)=="Walk");
    }
    // Standing: idle, or the mood.
    {
        State s;
        Input in; in.dt=.1f;
        CHECK(name(update(L,s,in).clipA)=="Idle");
        in.mood=Mood::fear;
        const Sample a=update(L,s,in);
        CHECK(name(a.clipA)=="Fear" && name(a.clipB)=="Idle" && a.mix>0 && a.mix<1);
        for (int i=0;i<5;++i) update(L,s,in);
        CHECK(update(L,s,in).clipB<0);
        CHECK(moodOf(2)==Mood::fear && moodOf(1)==Mood::curious && moodOf(12)==Mood::threat && moodOf(5)==Mood::calm);
    }
    // Speed ramp: Walk -> WalkToTrot -> Trot -> TrotToGallop -> Gallop, each transition starting
    // on a cycle boundary of the gait it leaves and played whole.
    {
        State s;
        std::vector<std::string> seen;
        float prevTime=0;
        int prevClip=-1;
        for (int k=0;k<2000;++k) {
            Input in; in.dt=1.f/60;
            in.speed=std::min(6.f,.5f+k*.01f);
            const Sample a=update(L,s,in);
            if (seen.empty() || seen.back()!=name(a.clipA)) {
                const std::string n=name(a.clipA);
                if (n=="WalkToTrot" || n=="TrotToGallop") CHECK(a.timeA<in.dt*2.1f && !a.loopA);
                if (!seen.empty() && (seen.back()=="WalkToTrot" || seen.back()=="TrotToGallop")) CHECK(prevTime>dur[std::size_t(prevClip)]-in.dt*1.01f);
                seen.push_back(n);
            }
            prevTime=a.timeA; prevClip=a.clipA;
        }
        std::string path;
        for (const auto& n : seen) path+=n+" ";
        CHECK(path=="Walk WalkToTrot Trot TrotToGallop Gallop ");
        if (path!="Walk WalkToTrot Trot TrotToGallop Gallop ") std::printf("path %s\n",path.c_str());
        // And back down.
        seen.clear();
        for (int k=0;k<2000;++k) {
            Input in; in.dt=1.f/60;
            in.speed=std::max(.6f,6.f-k*.01f);
            const Sample a=update(L,s,in);
            if (seen.empty() || seen.back()!=name(a.clipA)) seen.push_back(name(a.clipA));
        }
        path.clear();
        for (const auto& n : seen) path+=n+" ";
        CHECK(path=="Gallop GallopToTrot Trot TrotToWalk Walk ");
        if (path!="Gallop GallopToTrot Trot TrotToWalk Walk ") std::printf("path %s\n",path.c_str());
    }
    // Default playback retains the original half-rate floor.
    {
        State traditional, scaled;
        Input in; in.dt=.1f; in.speed=.25f;
        CHECK(std::abs(update(L,traditional,in).timeA-.05f)<1e-6f);
        in.trackSpeed=.25f;
        CHECK(std::abs(update(L,scaled,in).timeA-.025f)<1e-6f);
    }

    // A wide-striding native walker can stroll slower than half the clip speed.
    // Model scale changes the foot travel but not which rung was selected.
    for (float scale:{.8f,1.f,1.2f}) {
        State s;
        Input in;
        in.dt=1.f/30; in.speed=.35f/std::sqrt(scale); in.trackSpeed=.35f/scale;
        for (int i=1;i<=12;++i) {
            const auto pose=update(L,s,in);
            CHECK(pose.clipA==0 && std::abs(pose.timeA*scale-.35f*i*in.dt)<1.e-6f);
        }
    }

    // Hysteresis: speed wobbling 5 % around the Walk/Trot midpoint does not switch.
    {
        State s;
        Input in; in.dt=1.f/30; in.speed=1.6f;
        update(L,s,in);
        int switches=0, last=s.clip;
        for (int k=0;k<600;++k) {
            in.speed=1.75f*(1+.05f*std::sin(k*.3f));
            update(L,s,in);
            if (s.clip!=last) ++switches, last=s.clip;
        }
        CHECK(switches==0);
    }
    // The gait plays at speed / gait speed: twice the walk speed is clamped at 2x.
    {
        State s;
        Input in; in.dt=.1f; in.speed=1.f;
        update(L,s,in);
        const float t0=s.time;
        in.speed=.75f;
        update(L,s,in);
        CHECK(std::abs((s.time-t0)-.075f)<1e-5f);
    }
    // Water and air.
    {
        const std::vector<std::string> fish{"Swim","SwimFast","SwimLeft","SwimRight","Fear"};
        const Library F=Library::from(fish,{1.2f,.67f,1.2f,1.2f,2.f},{},1.f);
        State s;
        Input in; in.dt=.1f; in.medium=Medium::water; in.speed=1.f;
        CHECK(update(F,s,in).clipA==0);
        in.speed=2.f; CHECK(update(F,s,in).clipA==1);
        in.speed=1.f; in.turn=1.f; CHECK(update(F,s,in).clipA==2);
        in.turn=-1.f; CHECK(update(F,s,in).clipA==3);
        // A walker in water paddles.
        State w;
        CHECK(name(update(L,w,in).clipA)=="Paddle");
        const std::vector<std::string> bird{"Flap","Soar","Hover","Dive","BankLeft","BankRight"};
        const Library B=Library::from(bird,{.4f,1.2f,.24f,1.2f,.4f,.4f},{},4.f);
        State b;
        Input a; a.dt=.1f; a.medium=Medium::air; a.speed=3.f; a.climb=1.f;
        CHECK(update(B,b,a).clipA==0);
        a.speed=5.f; a.climb=0; CHECK(update(B,b,a).clipA==1);
        a.climb=-3.f; CHECK(update(B,b,a).clipA==3);
        a.climb=0; a.turn=1.f; CHECK(update(B,b,a).clipA==4);
        a.turn=-1.f; CHECK(update(B,b,a).clipA==5);
        a.turn=0; a.speed=.5f; CHECK(update(B,b,a).clipA==2);
    }
    // Same inputs, same samples.
    {
        State a, b;
        for (int k=0;k<500;++k) {
            Input in; in.dt=.016f; in.speed=3.f+2.f*std::sin(k*.05f); in.mood=Mood(k/100%4);
            const Sample x=update(L,a,in), y=update(L,b,in);
            CHECK(x.clipA==y.clipA && x.timeA==y.timeA && x.clipB==y.clipB && x.mix==y.mix);
        }
    }
    std::printf(failures ? "animate FAILED\n" : "animate OK\n");
    return failures ? 1 : 0;
}
