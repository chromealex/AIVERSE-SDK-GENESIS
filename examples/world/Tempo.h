#pragma once
// How often the viewer draws, and with how many pixels. Pure arithmetic: tempo_check.cpp drives it with made up cards.
//
//   each tick of the screen:  early(now) -> leave; the card is behind -> wait(now), leave; else draw(now) and draw
//
// A computer draws every pixel for as long as it makes thirty pictures a second; under that, for some seconds on end, it draws fewer (owner, Dec 25 2026; before
// that never: Dec 23). On a phone, after aim(), it goes by single late pictures. On both what counts is the time the scene stood waiting for the card. A frame that is
// late because the page worked (tiles, models, shaders) says nothing about pixels: fewer of them would not help.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <utility>

namespace genesis::world {

class Tempo {
public:
    static constexpr double kApart=10, kGoal=16.7, kLate=19;       // ms: least time between pictures, what is wanted, what is slow
    static constexpr std::array<double,5> kSteps{1,.875,.75,.625,.5};

    /// For a phone, and only there the picture may shrink: what is wanted there, ms a picture, and the last of kSteps it may come to.
    void aim(double goal, int least) { goal_=goal; late_ms_=goal*1.12; slow_=true; least_=std::clamp(least,1,int(kSteps.size())-1); }
    bool early(double now) const { return drew_>0 && now>=drew_ && now-drew_<(paced_ || even_ ? kEven : kApart)-.5; }
    /// Every second tick whatever the card can do: at every one Safari keeps hundreds of megabytes for pictures on their way to the screen, at every second next to none.
    void even(bool k) { even_=k; }
    /// A phone that cannot draw at every tick of its screen draws at every second one, if it has room to spare for that: pictures after one, two and three ticks in turn
    /// look like jerks, however many of them there are. Once it has gone well for a while in full size, a second shows whether it can do more.
    bool paced() const { return paced_; }
    /// Since when the scene has waited for the card, ms.
    double stood(double now) const { return since_<0 ? 0 : now-since_; }
    /// The card has not finished the frames before.
    void wait(double now) { if (since_<0) since_=now; }
    /// Something is on its way: programs being built, pieces of the place coming. The card has that to do as well, so pictures late meanwhile say little about how fast it is. Told before every draw().
    void loading(bool on) { loads_=on; }
    /// A frame is drawn now. True when the size of the picture has just changed. own: ms of the page the scene spent on the frame before.
    /// Safari calls no frame while the card is behind, and a browser that hands a picture on slowly holds the page itself: the scene never stands there, and no timer finds the page free.
    /// So all of a late frame that the scene has not worked itself counts as waiting. For a phone too: Safari on an iPhone is the same, and there the picture never got smaller.
    /// Something else was drawn beside this picture, for later: the card is late for that, and fewer pixels of the picture that is seen would not help. The next two are not counted (a phone in the film: it grew coarse whenever the next place was made ready).
    void excuse() { excused_=2; }
    bool draw(double now, double own=1e9) {
        const double gap=now-drew_, stood=std::max(since_<0 ? 0 : now-since_,gap-own); drew_=now; since_=-1;
        if (!slow_) return floor(gap,stood);
        if (excused_>0) { --excused_; return false; }
        if (gap<=0 || gap>1500 || rest_) { count_=late_=row_=ticks_=0; sum_=long_=all_=0; return false; }       // the scene slept, the page was hidden or something was built
        {
            if (!paced_) { all_+=gap; if (++ticks_>=30) { const double m=all_/ticks_; paced_=m>kGoal*1.25 && m<kRoom && age2_<=0; age2_=std::max(0.0,age2_-all_); ticks_=0; all_=0; eased_=0; } }
            else if (all_+=gap; ++ticks_>=30) {      // it only loses pictures here: let go, and do not try again soon
                if (all_/ticks_>kEven*1.18) { paced_=false; age2_=60000; } ticks_=0; all_=0; }
            if (paced_ && (eased_=step_>0 || gap>kEven*1.4 ? 0 : eased_+gap)>trust_) { paced_=false; ticks_=0; all_=0; trust_=std::min(trust_*2,120000.0); }
        }
        // Most of a late frame must have been spent on waiting, or the page alone would have been in time.
        const bool late=gap>(paced_ ? kEven*1.3 : even_ ? std::min(late_ms_,37.0) : late_ms_) && stood>gap*(paced_ ? .15 : .4);
        ++count_; if (late) { ++late_; sum_+=gap; ++row_; long_+=gap; } else { row_=0; long_=0; }
        calm_=late ? std::max(0.0,calm_-gap*3) : calm_+gap; age_+=gap;
        // Three frames of a tenth of a second in a row say enough, nobody should look at fourteen of them.
        const bool plain=row_>=3 && long_>250;
        if (count_<kWindow && !plain) return false;
        const int least=even_ ? int(kSteps.size())-1 : least_;      // the film may go one step lower: its time runs on, the teller does not wait
        const int n=late_; ample_=plain || n*4>=kWindow ? std::max(1.,ample_*.5) : n==0 ? std::min(ample_*1.3,std::max(most_,ample_)) : ample_; const double mean=plain ? long_/row_ : n ? sum_/n : 0; count_=late_=row_=0; sum_=long_=0;
        if (plain || n*4>=kWindow) {
            if (step_>=least) { spare_=std::max(.4,spare_*std::clamp(goal_/mean,.6,.95)); calm_=0; return false; }
            // Time goes with the number of pixels: straight to the step that should do.
            const double want=kSteps[std::size_t(step_)]*std::sqrt(goal_*.85/mean); int to=step_+1;
            while (to<least && kSteps[std::size_t(to)]>want) ++to;
            // It was tried a moment ago and did not hold: the next try comes later.
            hold_=rose_ && age_<6000 ? std::min(hold_*2,60000.0) : 4000; rose_=false; return set(to);
        }
        if (calm_>hold_) {
            if (spare_<1) { spare_=std::min(1.0,spare_+.2); calm_=0; return false; }
            if (step_>0) { rose_=true; return set(step_-1); }
        }
        return false;
    }
    double scale() const { return held_>0 ? held_ : rest_ ? 1 : kSteps[std::size_t(step_)]; }
    /// The same as long as the card stays behind, also while nothing moves: for what should not come and go with every rest of the eye.
    double share() const { return held_>0 ? held_ : kSteps[std::size_t(step_)]; }
    /// How much more than the weakest phone this one gets done in a picture, 1..8: how large the pieces may be into which long work is cut there. It is found while nothing is late, and halved when something is.
    double ample() const { return ample_; }
    /// Up to where it is looked for: far only while such work is being done, for what is easy says little about it.
    void ample(double most) { most_=std::clamp(most,1.,8.); }
    /// How much cheaper the ground of a computer is drawn (Macro::thrift, 0..2). It goes down together with the pixels, not in steps of its own: every change is seen a little, and the first of these saves next to nothing alone. There is no
    /// third without the materials: rock turned into plain ground and snow into brown earth before one's eyes.
    int thrift() const { return slow_ || held_>0 || rest_ ? 0 : std::min(step_,2); }
    /// Nothing moves: the few frames before the scene falls asleep are drawn in full, however long they take.
    void rest(bool on) { if (on || rest_) { count_=late_=row_=0; sum_=long_=0; } rest_=on; }
    /// For measurements: this scale and no other; 0 lets go.
    void hold(double scale) { held_=scale>0 ? std::clamp(scale,.5,1.0) : 0; }
    /// Share of the work of marches through clouds, once fewer pixels are not enough.
    double effort() const { return spare_; }

private:
    static constexpr double kRoom=25, kEven=30;                               // ms: two ticks of a screen of 60 Hz, three of 90, four of 120
    static constexpr int kWindow=14; double goal_=kGoal, late_ms_=kLate; int least_=int(kSteps.size())-1;
    // ---- a computer. A window of a second and a half; its longest pictures (one in ten) are left out, so a hitch while something loads is not counted. Two slow windows in a row
    // make the picture smaller, at once by as much as is needed: every change is seen a little, so there should be few. Back up only after eight good seconds and where the
    // sum says that it will hold; a step that did not hold is tried again later and later.
    static constexpr double kFloor=34.5, kAim=27, kLook=1500, kCalm=8000;      // ms; the floor: 30 a second and what a clock trembles, so a screen of 30 Hz is not slow
    static constexpr double kProbe=180000; static constexpr int kLoading=5;      // ms; slow windows in a row it takes while something loads
    bool loads_=false, loaded_=false, gave_=false; int lent_=-1; double sure_=0, even2_=0, probe_=kProbe;      // lent_: the step before the loading took from it
    static constexpr int kMost=160; std::array<double,kMost> gaps_{}; int seen_=0, bad_=0; double long2_=0, waited_=0, good_=0, since2_=1e9, wait2_=kCalm;
    bool floor(double gap, double waited) {
        if (gap>3000) return false;      // the page was hidden, or something was built
        if (gap<=0 || rest_) { seen_=0; long2_=waited_=0; bad_=0; loaded_=false; return false; }      // good_ stays: whoever looks in short turns also gets the pixels back
        since2_+=gap; long2_+=gap; loaded_|=loads_; waited_+=std::min(gap,std::max(waited,0.0)); if (seen_<kMost) gaps_[std::size_t(seen_++)]=gap;
        if (long2_<kLook || seen_<4) return false;
        std::sort(gaps_.begin(),gaps_.begin()+seen_); const int n=seen_-std::max(1,seen_/10); double mean=0; for (int i=0;i<n;++i) mean+=gaps_[std::size_t(i)]; mean/=n;
        const double all=long2_; const bool card=waited_>all*.3, loaded=std::exchange(loaded_,loads_); seen_=0; long2_=waited_=0;
        // What was taken while things came is given back as soon as they are here, and the card is judged alone. Once it has failed that, not again soon.
        if (!loaded && lent_>=0) { const int to=std::exchange(lent_,-1); if (to<step_ && sure_<=0) { gave_=true; since2_=0; bad_=0; good_=0; return set(to); } } sure_=std::max(0.,sure_-all);
        if (mean>kFloor) {
            good_=0; if (!card) { bad_=0; return false; } if (++bad_<(loaded ? kLoading : 2)) return false; bad_=0;
            if (loaded) { if (lent_<0) lent_=step_; } else { lent_=-1; if (gave_ && since2_<20000) sure_=600000; gave_=false; }
            const int last=int(kSteps.size())-1; if (step_>=last) { spare_=std::max(.4,spare_*std::clamp(kAim/mean,.6,.95)); return false; }
            const double want=kSteps[std::size_t(step_)]*std::sqrt(kAim/mean); int to=step_+1; while (to<last && kSteps[std::size_t(to)]>want) ++to;
            wait2_=rose_ && since2_<20000 ? std::min(wait2_*2,120000.0) : since2_>120000 ? kCalm : wait2_; rose_=false; since2_=0; return set(to);
        }
        bad_=0; if (step_==0 && spare_>=1) return false;
        const double k=step_>0 && spare_>=1 ? kSteps[std::size_t(step_-1)]/kSteps[std::size_t(step_)] : 1.1; good_=mean*k*k<29 ? good_+all : 0;
        // On a screen of 30 Hz, or in a browser that saves the battery, every picture takes a tick, whatever room the card has: there it is tried, seldom.
        even2_=good_>0 ? 0 : even2_+all; if (good_<wait2_ && even2_<probe_) return false; if (even2_>=probe_) probe_=std::min(probe_*2,kProbe*4); good_=even2_=0;
        if (spare_<1) { spare_=std::min(1.0,spare_+.2); return false; }
        rose_=true; since2_=0; return set(step_-1);
    }
    bool set(int to) { if (to==step_) return false; step_=to; calm_=age_=0; return true; }
    double drew_=0, since_=-1, sum_=0, long_=0, calm_=0, age_=1e9, hold_=4000, spare_=1, held_=0; int count_=0, late_=0, row_=0, step_=0; bool rose_=false, rest_=false;
    double all_=0, eased_=0, trust_=8000, age2_=0, ample_=1, most_=4; int ticks_=0, excused_=0; bool slow_=false, paced_=false, even_=false;
};

} // namespace genesis::world
