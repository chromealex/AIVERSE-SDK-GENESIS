// The puddles after a rain (Puddles.h): they stay where they are when the eye goes round, lie in hollows and not on slopes, and never deeper than they may.
#include "Puddles.h"
#include <cstdio>
#include <map>

using genesis::world::Puddles; using Vec=Puddles::Vec; namespace gp=genesis::planet;
static int bad=0;
static void check(bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAILED: %s\n",what); } }

int main() {
    const double R=6.2e6;
    // Metres east and north of the place that slid worst: beside the far meridian, half way to the pole.
    const Vec up=gp::direction(33.99897,179.983033), east=gp::normalize(gp::cross(Vec{0,1,0},up)), north=gp::cross(up,east); const auto spot=[&](double e, double n) { return up*R+east*e+north*n; };
    const auto settle=[&](Puddles& p, Vec eye, const Puddles::Land& land) { for (int i=0;i<400;++i) p.step(0,eye,R,land,.1); };
    const auto deep=[&](const Puddles& p, Vec at) {      // as the shader finds it
        const Vec e=gp::normalize(at); double best=1e30; float d=0; for (int j=0;j<Puddles::kSide;++j) for (int i=0;i<Puddles::kSide;++i) if (const double far=gp::length(p.at(i,j)-e);far<best) { best=far; d=p.deep(i,j); } return d; };

    // Level ground: puddles, but not a lake. The eye goes round a point ten metres off, as when the camera is turned, and then far enough for the square to follow it.
    { Puddles p; const Puddles::Land flat=[](int, Vec, double& h, int& fine) { h=12; fine=20; return true; }; settle(p,spot(0,0),flat); check(p.ready(),"level ground is read");
      int wet=0; float most=0; for (int j=0;j<Puddles::kSide;++j) for (int i=0;i<Puddles::kSide;++i) { const float d=p.deep(i,j); wet+=d>.05f; most=std::max(most,d); } const double share=double(wet)/(Puddles::kSide*Puddles::kSide);
      std::printf("level ground: %.0f %% under puddles, the deepest %.0f mm\n",share*100,most*1e3); check(share>.05 && share<.5,"level ground has puddles and dry places"); check(most<=Puddles::kDeep+1e-4,"no puddle is deeper than it may be");
      std::vector<std::pair<Vec,float>> marks; for (int k=0;k<60;++k) { const Vec at=spot(-90+37*k%180,-80+53*k%160); marks.push_back({at,deep(p,at)}); }
      double off=0; for (const auto& [e,n]:{std::pair{0.,10.},{10.,0.},{0.,-10.},{-10.,0.},{60.,70.},{-55.,40.},{0.,0.}}) { settle(p,spot(e,n),flat); for (const auto& [at,d]:marks) off=std::max(off,double(std::fabs(deep(p,at)-d))); }
      std::printf("the eye went round: a puddle changes by %.2f mm at most\n",off*1e3); check(off<1e-3,"puddles stay when the eye moves"); }

    // A slope of one in five has next to none, a bowl in it has: only its bottom, not the whole bowl. A steeper one has none at all.
    { const Vec o=spot(60,20); const auto shape=[&](Vec d) { const Vec q=gp::normalize(d)*R-spot(0,0); const double e=gp::dot(q,east), n=gp::dot(q,north), r=std::hypot(e-60,n-20); return .2*e-(r<30 ? 9*(1-r*r/900)*(1-r*r/900) : 0); };
      Puddles p; settle(p,spot(0,0),[&](int, Vec d, double& h, int& fine) { h=shape(d); fine=20; return true; }); int slope=0, bowl=0, all=0;
      for (int j=0;j<Puddles::kSide;++j) for (int i=0;i<Puddles::kSide;++i) { const bool in=gp::length(p.at(i,j)*R-gp::normalize(o)*R)<30; all+=in; if (p.deep(i,j)>.05f) ++(in ? bowl : slope); }
      std::printf("slope: %d wet cells; bowl: %d of %d\n",slope,bowl,all); check(slope<Puddles::kSide*Puddles::kSide/200,"hardly a puddle on a slope"); check(bowl>0 && bowl<all/3,"water at the bottom of a bowl");
      Puddles q; settle(q,spot(0,0),[&](int, Vec d, double& h, int& fine) { h=.4*gp::dot(d*R,east); fine=20; return true; }); int steep=0; for (int j=0;j<Puddles::kSide;++j) for (int i=0;i<Puddles::kSide;++i) steep+=q.deep(i,j)>.05f;
      std::printf("steep slope: %d wet cells\n",steep); check(steep==0,"none on a steep slope"); }

    // Coarser ground later, as when a tile was put away: nothing changes. The sea and what is not known have no puddles.
    { Puddles p; bool far=false; const Puddles::Land land=[&](int, Vec d, double& h, int& fine) { const double e=gp::dot(d*R-spot(0,0),east); if (e>200) return false; h=e<-150 ? NAN : far ? 40*std::sin(e) : 0; fine=far ? 3 : 18; return true; };
      settle(p,spot(0,0),land); std::vector<float> was; int sea=0; for (int j=0;j<Puddles::kSide;++j) for (int i=0;i<Puddles::kSide;++i) { was.push_back(p.deep(i,j)); const double e=gp::dot(p.at(i,j)*R-spot(0,0),east); sea+=(e<-150 || e>200) && p.deep(i,j)>0; }
      far=true; settle(p,spot(0,0),land); bool same=true; for (int j=0;j<Puddles::kSide;++j) for (int i=0;i<Puddles::kSide;++i) same&=was[std::size_t(j*Puddles::kSide+i)]==p.deep(i,j);
      check(same,"coarser ground does not move them"); check(sea==0,"none in the sea or where nothing is known"); }
    if (!bad) std::printf("ok\n");
    return bad ? 1 : 0;
}
