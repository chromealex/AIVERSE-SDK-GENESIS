#pragma once
// How often the viewer draws on a computer and with how many pixels, so that the picture moves evenly on a card that is busy with
// other things too. Pure arithmetic: tempo_check.cpp drives it with made up cards.
//
//   each tick of the screen:  early(now) -> leave; the card is behind -> wait(now), leave; else draw(now,idle) and draw
//
// What counts is the time the scene stood waiting for the card. Chrome goes on ticking then and the scene sees it by itself;
// Safari sends no tick until the card has caught up, and there it is told by the time the page had nothing to do (idle). A frame that is late because the page worked (tiles, models,
// shaders) says nothing about pixels: fewer of them would not help.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace genesis::world {

class Tempo {
public:
    static constexpr double kApart=10, kGoal=16.7, kLate=19;       // ms: least time between pictures, what is wanted, what is slow
    static constexpr std::array<double,5> kSteps{1,.875,.75,.625,.5};

    /// For a phone: what is wanted there, ms a picture, and the last of kSteps it may come to.
    void aim(double goal, int least) { goal_=goal; late_ms_=goal*1.12; slow_=true; least_=std::clamp(least,1,int(kSteps.size())-1); }
    bool early(double now) const { return drew_>0 && now>=drew_ && now-drew_<(paced_ ? kEven : kApart)-.5; }
    /// A phone that cannot draw at every tick of its screen draws at every second one, if it has room to spare for that: pictures after one, two and three ticks in turn
    /// look like jerks, however many of them there are. Once it has gone well for a while in full size, a second shows whether it can do more.
    bool paced() const { return paced_; }
    /// Since when the scene has waited for the card, ms.
    double stood(double now) const { return since_<0 ? 0 : now-since_; }
    /// The card has not finished the frames before.
    void wait(double now) { if (since_<0) since_=now; }
    /// A frame is drawn now; idle: ms since the last one in which the page did nothing at all. True when the size of the picture has just changed.
    bool draw(double now, double idle=0) {
        const double gap=now-drew_, stood=since_<0 ? 0 : now-since_; drew_=now; since_=-1;
        if (gap<=0 || gap>1500 || rest_) { count_=late_=row_=ticks_=0; sum_=long_=all_=0; return false; }       // the scene slept, the page was hidden or something was built
        if (slow_) {
            if (!paced_) { all_+=gap; if (++ticks_>=30) { const double m=all_/ticks_; paced_=m>kGoal*1.25 && m<kRoom && age2_<=0; age2_=std::max(0.0,age2_-all_); ticks_=0; all_=0; eased_=0; } }
            else if (all_+=gap; ++ticks_>=30) {      // it only loses pictures here: let go, and do not try again soon
                if (all_/ticks_>kEven*1.18) { paced_=false; age2_=60000; } ticks_=0; all_=0; }
            if (paced_ && (eased_=step_>0 || gap>kEven*1.4 ? 0 : eased_+gap)>trust_) { paced_=false; ticks_=0; all_=0; trust_=std::min(trust_*2,120000.0); }
        }
        // Most of a late frame must have been spent on waiting, or the page alone would have been in time.
        const bool late=gap>(paced_ ? kEven*1.3 : late_ms_) && (stood>gap*(paced_ ? .15 : .4) || idle>gap*.6 || (idle>0 && gap-idle<goal_*.85+kBlind));
        ++count_; if (late) { ++late_; sum_+=gap; ++row_; long_+=gap; } else { row_=0; long_=0; }
        calm_=late ? std::max(0.0,calm_-gap*3) : calm_+gap; age_+=gap;
        // Three frames of a tenth of a second in a row say enough, nobody should look at fourteen of them.
        const bool plain=row_>=3 && long_>250;
        if (count_<kWindow && !plain) return false;
        const int n=late_; const double mean=plain ? long_/row_ : n ? sum_/n : 0; count_=late_=row_=0; sum_=long_=0;
        if (plain || n*4>=kWindow) {
            if (step_>=least_) { spare_=std::max(.4,spare_*std::clamp(goal_/mean,.6,.95)); calm_=0; return false; }
            // Time goes with the number of pixels: straight to the step that should do.
            const double want=kSteps[std::size_t(step_)]*std::sqrt(goal_*.85/mean); int to=step_+1;
            while (to<least_ && kSteps[std::size_t(to)]>want) ++to;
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
    /// Nothing moves: the few frames before the scene falls asleep are drawn in full, however long they take.
    void rest(bool on) { if (on || rest_) { count_=late_=row_=0; sum_=long_=0; } rest_=on; }
    /// For measurements: this scale and no other; 0 lets go.
    void hold(double scale) { held_=scale>0 ? std::clamp(scale,.5,1.0) : 0; }
    /// How much of the finest detail a moving picture may leave out: 0 nothing, 1 some, 2 all that is not missed in motion.
    int thrift() const { const double s=scale(); return s<.7 ? 2 : s<.95 ? 1 : 0; }
    /// Share of the work of marches through clouds, once fewer pixels are not enough.
    double effort() const { return spare_; }

private:
    static constexpr double kBlind=3;                                         // ms of a picture the page's clock of idle time misses: it looks every four
    static constexpr double kRoom=25, kEven=30;                               // ms: two ticks of a screen of 60 Hz, three of 90, four of 120
    static constexpr int kWindow=14; double goal_=kGoal, late_ms_=kLate; int least_=int(kSteps.size())-1;
    bool set(int to) { if (to==step_) return false; step_=to; calm_=age_=0; return true; }
    double drew_=0, since_=-1, sum_=0, long_=0, calm_=0, age_=1e9, hold_=4000, spare_=1, held_=0; int count_=0, late_=0, row_=0, step_=0; bool rose_=false, rest_=false;
    double all_=0, eased_=0, trust_=8000, age2_=0; int ticks_=0; bool slow_=false, paced_=false;
};

} // namespace genesis::world
