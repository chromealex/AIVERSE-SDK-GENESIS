#include "Gait.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <stdexcept>

namespace aiverse::genesis::gait {
namespace {
constexpr double pi=3.14159265358979323846;

struct V {
    double x=0, y=0, z=0;
    V operator+(V o) const {return {x+o.x,y+o.y,z+o.z};}
    V operator-(V o) const {return {x-o.x,y-o.y,z-o.z};}
    V operator*(double s) const {return {x*s,y*s,z*s};}
};
double dot(V a,V b) {return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b) {return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
double norm(V a) {return std::sqrt(dot(a,a));}
V unit(V a) {return a*(1/norm(a));}
V vec(double3 p) {return {p.x,p.y,p.z};}

struct Q {
    double x=0, y=0, z=0, w=1;
};
Q operator*(Q a,Q b) {
    return {a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,
            a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,
            a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,
            a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};
}
Q conj(Q q) {return {-q.x,-q.y,-q.z,q.w};}
V rotate(Q q,V v) {
    // v + 2w(q x v) + 2 q x (q x v); exact only for unit quaternions.
    const V u{q.x,q.y,q.z};
    const V t=cross(u,v)*2;
    return v+t*q.w+cross(u,t);
}
Q axisAngle(V axis,double angle) {
    const double s=std::sin(angle/2);
    return {axis.x*s,axis.y*s,axis.z*s,std::cos(angle/2)};
}
// Minimal rotation taking unit a to unit b.
Q fromTo(V a,V b) {
    const double c=dot(a,b);
    if (c<-1+1e-12) {
        V axis=cross(a,V{1,0,0});
        if (norm(axis)<1e-6) axis=cross(a,V{0,1,0});
        return axisAngle(unit(axis),pi);
    }
    const V v=cross(a,b);
    Q q{v.x,v.y,v.z,1+c};
    const double n=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);
    return {q.x/n,q.y/n,q.z/n,q.w/n};
}
double smooth(double t) {return t*t*(3-2*t);}
double frac(double v) {return v-std::floor(v);}

// One leg prepared from its rest chain.
struct Chain {
    std::vector<int> bones;
    std::vector<V> rest;        // absolute rest points
    std::vector<V> seg;         // rest segment vectors
    V normal, u, v;             // rest bend plane: normal, in-plane basis
    std::vector<double> alpha;  // in-plane rest angles
    std::vector<double> len;    // in-plane lengths
    double offPlane=0;          // sum of segment components along the normal
    double reach=0;             // in-plane chain length
    double yawWeight=0;
    double upright=0;           // normal . z: sagittal legs carry distal tilts
    V reachRest;                // horizontal hip -> tip at rest
    std::vector<double> weight; // regulariser weights
    bool plantigrade=false;     // sagittal leg ending in a flat foot: heel rises before toe-off
    double heelSign=0;          // in-plane rotation sign of the foot that lifts the heel
};

Chain prepare(const Rig& rig,const std::vector<int>& bones) {
    Chain c;
    c.bones=bones;
    for (int b : bones) c.rest.push_back(vec(rig.bones[b].rest));
    const int n=int(bones.size())-1;
    double total=0;
    for (int j=0;j<n;++j) {
        c.seg.push_back(c.rest[j+1]-c.rest[j]);
        total+=norm(c.seg.back());
    }
    const V span=c.rest[n]-c.rest[0];
    V normal{};
    for (int j=1;j<=n && norm(normal)<1e-6*total*total;++j) normal=cross(c.rest[j]-c.rest[0],span);
    if (norm(normal)<1e-6*total*total) {
        normal=cross(V{span.x,0,span.z},V{0,1,0});
        if (norm(normal)<1e-6*total) normal={0,0,1};
    }
    c.normal=unit(normal);
    V along=span-c.normal*dot(span,c.normal);
    if (norm(along)<1e-9*total) along=cross(c.normal,V{1,0,0});
    c.u=unit(along);
    c.v=cross(c.normal,c.u);
    for (const V& s : c.seg) {
        const double a=dot(s,c.u), b=dot(s,c.v);
        c.alpha.push_back(std::atan2(b,a));
        c.len.push_back(std::hypot(a,b));
        c.offPlane+=dot(s,c.normal);
        c.reach+=c.len.back();
    }
    c.reachRest={span.x,0,span.z};
    const double eps=.05*total;
    c.yawWeight=span.z*span.z/(span.x*span.x+span.z*span.z+eps*eps);
    c.upright=c.normal.z;
    for (int j=0;j<n;++j) c.weight.push_back(j<2 ? 1. : j==n-1 ? 12. : 6.);
    // A foot segment closer to horizontal than 45 degrees on a sagittal chain of
    // three or more segments walks heel-toe; hooves and insect tarsi do not.
    const V foot=c.seg.back();
    c.plantigrade=n>=3 && c.yawWeight<.25 && std::abs(foot.y)<std::sqrt(.5)*norm(foot);
    if (c.plantigrade) {
        // d(ankle height above the toe)/d(foot angle): the sign that lifts the heel.
        const double a=c.alpha.back();
        const double rise=c.u.y*std::sin(a)-c.v.y*std::cos(a);
        c.heelSign=rise>0 ? 1. : -1.;
    }
    return c;
}

// Solve a 2x2 system in place.
bool solve2(double a[2][2],double b[2],double x[2]) {
    const double det=a[0][0]*a[1][1]-a[0][1]*a[1][0];
    if (!(std::abs(det)>1e-300)) return false;
    x[0]=(b[0]*a[1][1]-b[1]*a[0][1])/det;
    x[1]=(a[0][0]*b[1]-a[1][0]*b[0])/det;
    return true;
}

// Invert a small symmetric positive definite matrix by Gauss-Jordan.
std::vector<double> invert(std::vector<double> m,int n) {
    std::vector<double> r(n*n,0.);
    for (int i=0;i<n;++i) r[i*n+i]=1;
    for (int i=0;i<n;++i) {
        int p=i;
        for (int k=i+1;k<n;++k) if (std::abs(m[k*n+i])>std::abs(m[p*n+i])) p=k;
        for (int k=0;k<n;++k) {std::swap(m[i*n+k],m[p*n+k]);std::swap(r[i*n+k],r[p*n+k]);}
        const double d=m[i*n+i];
        for (int k=0;k<n;++k) {m[i*n+k]/=d;r[i*n+k]/=d;}
        for (int row=0;row<n;++row) if (row!=i) {
            const double f=m[row*n+i];
            for (int k=0;k<n;++k) {m[row*n+k]-=f*m[i*n+k];r[row*n+k]-=f*r[i*n+k];}
        }
    }
    return r;
}

// Inverse metric of the regulariser: hip absolute, knee relative, distal absolute.
std::vector<double> metricInverse(const Chain& c) {
    const int n=int(c.len.size());
    std::vector<double> q(n*n,0.);
    // Rows of B: e0, e1-e0, e2, e3... ; Q = B^T W B.
    std::vector<double> b(n*n,0.);
    b[0]=1;
    if (n>1) {b[n]=-1;b[n+1]=1;}
    for (int j=2;j<n;++j) b[j*n+j]=1;
    for (int i=0;i<n;++i) for (int k=0;k<n;++k) {
        double s=0;
        for (int r=0;r<n;++r) s+=b[r*n+i]*c.weight[r]*b[r*n+k];
        q[i*n+k]=s;
    }
    return invert(q,n);
}

struct LegPose {
    std::vector<Q> world;  // world rotation of every chain bone, tip last
    bool reached=true;
};

// Whole-chain IK: yaw about vertical at the hip, swivel the bend plane to contain
// the target, then a weighted least-change planar solve seeded from the rest pose.
LegPose solveLeg(const Chain& c,const std::vector<double>& minv,V hip,V target,double dx,double lift,double heel=0) {
    const int n=int(c.len.size());
    LegPose pose;
    const V d=target-hip;
    const V r1{d.x,0,d.z};
    double yaw=0;
    if (norm(r1)>1e-9 && norm(c.reachRest)>1e-9)
        yaw=c.yawWeight*std::atan2(dot(cross(c.reachRest,r1),V{0,1,0}),dot(c.reachRest,r1));
    const Q qyaw=axisAngle(V{0,1,0},yaw);
    const V ny=rotate(qyaw,c.normal);
    Q plane=qyaw;
    const double dn=norm(d);
    if (dn>1e-9) {
        const V dh=d*(1/dn);
        V perp=ny-dh*dot(ny,dh);
        if (norm(perp)>1e-9) {
            perp=unit(perp);
            const double s=std::clamp(c.offPlane/dn,-1.,1.);
            const V target_normal=perp*std::sqrt(1-s*s)+dh*s;
            plane=fromTo(ny,unit(target_normal))*qyaw;
        }
    }
    const V local=rotate(conj(plane),d);
    double tx=dot(local,c.u), ty=dot(local,c.v);
    const double dist=std::hypot(tx,ty);
    if (dist>c.reach*(1-1e-6)) {
        const double s=c.reach*(1-1e-6)/dist;
        tx*=s;ty*=s;
        pose.reached=false;
    }
    // Preferred absolute in-plane angles.
    double restx=0, resty=0;
    for (int j=0;j<n;++j) {restx+=c.len[j]*std::cos(c.alpha[j]);resty+=c.len[j]*std::sin(c.alpha[j]);}
    const double aim=std::atan2(ty,tx)-std::atan2(resty,restx);
    const double legLength=c.rest[0].y-c.rest[n].y;
    const double tilt=std::atan2(dx,.85*std::max(legLength,1e-6))*c.upright;
    std::vector<double> pref(n), theta(n);
    for (int j=0;j<n;++j) {
        if (j<2) pref[j]=c.alpha[j]+aim;
        else if (j<n-1) pref[j]=c.alpha[j]+tilt-.25*lift;
        else pref[j]=c.alpha[j]+c.heelSign*heel;
    }
    theta=pref;
    std::vector<double> jx(n), jy(n), step(n);
    const double damp=1e-10*c.reach*c.reach;
    double error=0;
    for (int it=0;it<120;++it) {
        const bool polish=it>=100;
        double px=0, py=0;
        for (int j=0;j<n;++j) {px+=c.len[j]*std::cos(theta[j]);py+=c.len[j]*std::sin(theta[j]);}
        const double ex=tx-px, ey=ty-py;
        error=std::hypot(ex,ey);
        for (int j=0;j<n;++j) {jx[j]=-c.len[j]*std::sin(theta[j]);jy[j]=c.len[j]*std::cos(theta[j]);}
        // r = pref-theta; rhs = e - J r (task only when polishing: r = 0).
        std::vector<double> r(n,0.);
        if (!polish) for (int j=0;j<n;++j) r[j]=pref[j]-theta[j];
        double rhs[2]={ex,ey};
        for (int j=0;j<n;++j) {rhs[0]-=jx[j]*r[j];rhs[1]-=jy[j]*r[j];}
        // M^-1 J^T columns.
        std::vector<double> mx(n,0.), my(n,0.);
        for (int i=0;i<n;++i) for (int k=0;k<n;++k) {mx[i]+=minv[i*n+k]*jx[k];my[i]+=minv[i*n+k]*jy[k];}
        double a[2][2]={{damp,0},{0,damp}};
        for (int j=0;j<n;++j) {
            a[0][0]+=jx[j]*mx[j];a[0][1]+=jx[j]*my[j];
            a[1][0]+=jy[j]*mx[j];a[1][1]+=jy[j]*my[j];
        }
        double lam[2];
        if (!solve2(a,rhs,lam)) break;
        double largest=0;
        for (int j=0;j<n;++j) {
            step[j]=r[j]+mx[j]*lam[0]+my[j]*lam[1];
            largest=std::max(largest,std::abs(step[j]));
        }
        const double scale=largest>.25 ? .25/largest : 1.;
        for (int j=0;j<n;++j) theta[j]+=step[j]*scale;
        if (polish && error<1e-13*c.reach) break;
    }
    {
        double px=0, py=0;
        for (int j=0;j<n;++j) {px+=c.len[j]*std::cos(theta[j]);py+=c.len[j]*std::sin(theta[j]);}
        error=std::hypot(tx-px,ty-py);
    }
    if (!(error<1e-7)) pose.reached=false;
    for (int j=0;j<n;++j) pose.world.push_back(plane*axisAngle(c.normal,theta[j]-c.alpha[j]));
    // Pitch the tip bone (hoof, tarsus) only in swing.
    pose.world.push_back(pose.world.back()*axisAngle(c.normal,-.12*lift*c.upright));
    return pose;
}

Rotation quantize(Q q) {
    if (q.w<0) q={-q.x,-q.y,-q.z,-q.w};
    auto r=[](double v){return int64_t(std::llround(v*1e6));};
    return {r(q.x),r(q.y),r(q.z),r(q.w)};
}
Q dequantize(const Rotation& r) {return {r[0]*1e-6,r[1]*1e-6,r[2]*1e-6,r[3]*1e-6};}
Translation quantize(V v) {
    auto r=[](double x){return int64_t(std::llround(x*1e6));};
    return {r(v.x),r(v.y),r(v.z)};
}

void validate(const Rig& rig,const Options& o) {
    const int count=int(rig.bones.size());
    if (count<2) throw std::invalid_argument("Expected at least two bones");
    if (rig.bones[0].parent!=-1) throw std::invalid_argument("First bone must be the root");
    for (int b=0;b<count;++b) {
        const auto& bone=rig.bones[b];
        if (b>0 && (bone.parent<0 || bone.parent>=b)) throw std::invalid_argument("Bones must be listed parent-first with one root");
        if (!std::isfinite(bone.rest.x) || !std::isfinite(bone.rest.y) || !std::isfinite(bone.rest.z))
            throw std::invalid_argument("Non-finite bone position");
    }
    if (rig.legs.size()<2 || rig.legs.size()>16) throw std::invalid_argument("Expected 2..16 legs");
    if (!(o.maxCrouch>=0 && o.maxCrouch<=.25)) throw std::invalid_argument("Expected maxCrouch 0..0.25");
    std::vector<int> owner(count,-1);
    for (size_t l=0;l<rig.legs.size();++l) {
        const auto& chain=rig.legs[l];
        if (chain.size()<3 || chain.size()>7) throw std::invalid_argument("Each leg needs 3..7 bones (2..6 segments)");
        for (size_t j=0;j<chain.size();++j) {
            const int b=chain[j];
            if (b<0 || b>=count) throw std::invalid_argument("Leg bone out of range");
            if (owner[b]>=0) throw std::invalid_argument("Bone used by two legs");
            owner[b]=int(l);
            if (j>0 && rig.bones[b].parent!=chain[j-1]) throw std::invalid_argument("Leg bones must form a parent chain");
            if (j>0 && norm(vec(rig.bones[b].rest)-vec(rig.bones[chain[j-1]].rest))<1e-6)
                throw std::invalid_argument("Leg segment shorter than 1 um");
        }
        if (chain[0]==0) throw std::invalid_argument("Leg cannot start at the root");
    }
    for (const auto& chain : rig.legs)
        for (int a=rig.bones[chain[0]].parent;a>=0;a=rig.bones[a].parent)
            if (owner[a]>=0) throw std::invalid_argument("Leg attached to another leg");
    for (int b : {rig.body,rig.head,rig.tail}) {
        if (b<-1 || b>=count) throw std::invalid_argument("Body, head or tail bone out of range");
        if (b>=0 && owner[b]>=0) throw std::invalid_argument("Body, head or tail bone inside a leg");
    }
    if ((rig.head>=0 && rig.head==rig.body) || (rig.tail>=0 && (rig.tail==rig.body || rig.tail==rig.head)))
        throw std::invalid_argument("Body, head and tail must be distinct");
    if (!(o.gravity>=.05 && o.gravity<=20)) throw std::invalid_argument("Gravity must be 0.05..20 g");
    if (o.frames<16 || o.frames>240) throw std::invalid_argument("Frames must be 16..240");
    if (!(o.froude>=.05 && o.froude<=1)) throw std::invalid_argument("Froude number must be 0.05..1");
}

struct Motion {
    std::vector<V> bodyOffset;              // per key, body bone displacement
    std::vector<double> headPitch, tailYaw; // per key, radians
    std::vector<std::vector<V>> targets;    // per key, per leg
    std::vector<std::vector<double>> lift;
    std::vector<std::vector<double>> heel;  // per key, per leg: foot roll about the toe (rad)
    std::vector<double> pitch;              // per key, body pitch about the hips (rad); empty = none
};

// A gait of the ladder before it is fitted to the rig: footfall phases, stance
// fraction, Froude number, swing height and how the body rides over the feet.
struct Spec {
    std::string name, pattern;
    double duty=.75, froude=.25;
    double lift=.14;    // swing height, fraction of hip height
    double bob=0;       // vertical body travel, fraction of hip height
    int bounces=2;      // body dips per cycle
    bool vault=true;    // walk: body highest at mid-stance; run: lowest (spring)
    double pitch=0;     // body pitch amplitude (rad), gallops and bounds
    double tail=.10;    // tail swing (rad)
    double sway=0;      // lateral body sway, fraction of hip height
    std::vector<double> phase;  // per leg
};

// A spec fitted to the rig: speed, stride and the reach-limited cadence.
struct Steady {
    Spec spec;
    double speed=0, stride=0, cycle=0, travel=0, crouch=0, bob=0, sway=0, mid=0;
    int lead=0;
    bool reachLimited=false;
};

// Integral of the smoothstep from 0 to x.
double smoothArea(double x) {return x*x*x-x*x*x*x/2;}
// Cubic Hermite from (a, da) to (b, db) over a unit interval.
double hermite(double a,double da,double b,double db,double s) {
    const double s2=s*s, s3=s2*s;
    return (2*s3-3*s2+1)*a+(s3-2*s2+s)*da+(-2*s3+3*s2)*b+(s3-s2)*db;
}

} // namespace

Result solve(const Rig& rig,const Options& o) {
    validate(rig,o);
    const int count=int(rig.bones.size());
    const int legs=int(rig.legs.size());
    const int body=rig.body>=0 ? rig.body : 0;
    std::vector<Chain> chains;
    std::vector<std::vector<double>> minv;
    for (const auto& bones : rig.legs) {
        chains.push_back(prepare(rig,bones));
        minv.push_back(metricInverse(chains.back()));
    }

    Result res;
    // Sides and front-to-back order.
    res.legs.resize(legs);
    int perSide[2]={0,0};
    for (int l=0;l<legs;++l) {
        res.legs[l].chain=l;
        res.legs[l].side=chains[l].rest.back().z<0 ? -1 : 1;
        ++perSide[res.legs[l].side>0];
    }
    for (int l=0;l<legs;++l) {
        int rank=0;
        for (int m=0;m<legs;++m) {
            if (m==l || res.legs[m].side!=res.legs[l].side) continue;
            const double a=chains[m].rest[0].x, b=chains[l].rest[0].x;
            if (a>b || (a==b && m<l)) ++rank;
        }
        res.legs[l].order=rank;
    }
    const int left=perSide[0], right=perSide[1];
    const bool paired=left==right;
    if (legs==2 && paired) {
        res.pattern="biped-walk";res.duty=.60;
        for (auto& g : res.legs) g.phase=g.side>0 ? 0 : .5;
    } else if (legs==4 && paired) {
        res.pattern="lateral-walk";res.duty=.75;
        // RH, RF, LH, LF at 0, .25, .5, .75
        for (auto& g : res.legs) g.phase=(g.side>0 ? 0 : .5)+(g.order==0 ? .25 : 0);
    } else if ((legs==6 || legs==8) && paired) {
        res.pattern=legs==6 ? "tripod" : "tetrapod";res.duty=legs==6 ? .55 : .60;
        // L1 R2 L3 (R4) at 0, the complementary set at .5
        for (auto& g : res.legs) g.phase=((g.order%2==0)==(g.side<0)) ? 0 : .5;
    } else {
        res.pattern="metachronal-wave";
        const int k=std::max(left,right);
        res.duty=1-1./k;
        for (auto& g : res.legs) {
            const int n=g.side>0 ? right : left;
            g.phase=frac(double(n-1-g.order)/k+(g.side<0 ? .5 : 0));
        }
    }

    // Size, speed and stride.
    double hips=0, ground=1e300;
    for (const auto& c : chains) {hips+=c.rest[0].y;ground=std::min(ground,c.rest.back().y);}
    const double L=hips/legs-ground;
    if (!(L>1e-4)) throw std::invalid_argument("Hips must stand at least 0.1 mm above the lowest leg tip");
    const double fr=o.froude, g=9.81*o.gravity;
    res.froude=fr;
    res.hipHeight=L;
    const double speed=std::sqrt(fr*g*L);
    res.stride=2.3*L*std::pow(fr,.3);
    res.cycle=res.stride/speed;
    const double duty=res.duty;

    // Stance tracks: centred on the rest tip, mirrored pairs share a centre.
    std::vector<double> centre(legs);
    for (int l=0;l<legs;++l) {
        centre[l]=chains[l].rest.back().x;
        for (int m=0;m<legs;++m)
            if (res.legs[m].side!=res.legs[l].side && res.legs[m].order==res.legs[l].order)
                centre[l]=(chains[l].rest.back().x+chains[m].rest.back().x)/2;
    }
    const int frames=o.frames;
    // Body bob twice per cycle, highest at mid-stance of the first phase group.
    const double bob=.015*L*2/legs;
    const double sway=legs==2 ? .02*L : 0;
    // Keep every stance target within 97 % of the chain length from the hip,
    // with the hip raised by the bob and shifted by the sway. Long-legged walkers
    // first lower the body (up to Options::maxCrouch, 8 % of hip height) to lengthen the reach; if the
    // stride is still too long it is capped and the cadence rises, so the walking
    // speed stays the Froude speed of the creature's size and gravity.
    const double wanted=res.stride;
    // A wide, nearly straight leg can exhaust its reach sideways before
    // it takes a step. Keep its track on the same side of the hip, but
    // draw it in just enough to reserve a fore-aft stance at full crouch.
    // The width stays fixed through all gaits and links so a planted foot
    // never slides sideways when the animal changes speed.
    std::vector<double> track(legs);
    for (int l=0;l<legs;++l) {
        const auto& c=chains[l];
        const V hip=c.rest.front(), tip=c.rest.back();
        track[l]=tip.z;
        const double lateral=std::abs(tip.z-hip.z);
        if (lateral<.5*L || (tip.z-hip.z)*tip.z<=0) continue;
        const double dx=std::abs(centre[l]-hip.x)+.5*wanted*duty;
        const double dy=hip.y-tip.y+std::max(bob,.03*L)-o.maxCrouch*L;
        const double budget=.97*.97*(c.reach*c.reach+c.offPlane*c.offPlane)-dx*dx-dy*dy;
        const double width=std::max(.8*lateral,std::sqrt(std::max(0.,budget))-sway);
        if (width<lateral) track[l]=hip.z+std::copysign(width,tip.z-hip.z);
    }
    auto halfTravel=[&](double crouch,double bob,double sway) {
        double half=1e300;
        for (int l=0;l<legs;++l) {
            const auto& c=chains[l];
            // Farthest target the planar IK reaches: the in-plane chain length with
            // the fixed off-plane offset (equals the chain length for planar legs).
            const double total=std::sqrt(c.reach*c.reach+c.offPlane*c.offPlane);
            const V tip=c.rest.back(), hip=c.rest[0];
            const double dy=hip.y-tip.y+bob-crouch, dz=std::abs(hip.z-track[l])+sway;
            const double room=.97*.97*total*total-dy*dy-dz*dz;
            half=std::min(half,(room>0 ? std::sqrt(room) : 0)-std::abs(centre[l]-hip.x));
        }
        return half;
    };
    double crouch=0;
    for (int it=0;it<40 && 2*halfTravel(crouch,bob,sway)<wanted*duty && crouch<o.maxCrouch*L;++it)
        crouch=std::min(crouch+.002*L,o.maxCrouch*L);
    res.crouch=crouch;
    const double limit=std::max(2*halfTravel(crouch,bob,sway),.02*L)/duty;
    if (res.stride>limit) {
        res.stride=limit;
        res.reachLimited=true;
    }
    res.speed=speed;
    res.cycle=res.stride/speed;
    const double travel=res.stride*duty;
    int lead=0;
    while (lead<legs-1 && res.legs[lead].phase!=0) ++lead;
    const double mid=duty/2;

    auto build=[&](bool walk) {
        Motion m;
        for (int k=0;k<frames;++k) {
            const double u=double(k)/frames;
            V offset{};
            double nod=0, swing=0;
            std::vector<V> t(legs);
            std::vector<double> lifts(legs,0.), heels(legs,0.);
            if (walk) {
                const double c2=std::cos(4*pi*(u-mid));
                offset.y=bob*c2-crouch;
                offset.z=sway*res.legs[lead].side*std::cos(2*pi*(u-mid));
                nod=-.03*c2;
                swing=.10*std::sin(2*pi*(u-mid));
                for (int l=0;l<legs;++l) {
                    const double p=frac(u-res.legs[l].phase);
                    double x, h=0;
                    // Plantigrade feet: the heel peels off over the last 45 % of
                    // stance (toe planted) and the foot flattens again mid-swing.
                    const double roll=.60;
                    if (p<=duty) {
                        x=travel*(.5-p/duty);
                        heels[l]=roll*smooth(std::clamp((p/duty-.55)/.45,0.,1.));
                    } else {
                        const double s=(p-duty)/(1-duty);
                        heels[l]=roll*(1-smooth(std::clamp(s/.6,0.,1.)));
                        x=travel*(-.5+smooth(s)-(1-duty)/duty*s*(1-s)*(1-2*s));
                        h=std::sin(pi*s);
                        h*=h;
                    }
                    const V tip=chains[l].rest.back();
                    t[l]={centre[l]+x,tip.y+.14*L*h,track[l]};
                    lifts[l]=h;
                }
            } else {
                const double s=std::sin(pi*u);
                offset.y=-.004*L*s*s;
                nod=.015*std::sin(2*pi*u);
                swing=.05*std::sin(2*pi*u);
                for (int l=0;l<legs;++l) t[l]=chains[l].rest.back();
            }
            m.bodyOffset.push_back(offset);
            m.headPitch.push_back(nod);
            m.tailYaw.push_back(swing);
            m.targets.push_back(t);
            m.lift.push_back(lifts);
            m.heel.push_back(heels);
        }
        return m;
    };

    std::vector<V> rest(count), localRest(count);
    for (int b=0;b<count;++b) {
        rest[b]=vec(rig.bones[b].rest);
        localRest[b]=rig.bones[b].parent<0 ? rest[b] : rest[b]-rest[rig.bones[b].parent];
    }
    std::vector<int> legOf(count,-1), hipOf(count,-1);
    for (int l=0;l<legs;++l) {
        hipOf[rig.legs[l][0]]=l;
        for (int b : rig.legs[l]) legOf[b]=l;
    }
    std::vector<int> rotated;
    for (int l=0;l<legs;++l) for (int b : rig.legs[l]) rotated.push_back(b);
    if (rig.head>=0) rotated.push_back(rig.head);
    if (rig.tail>=0) rotated.push_back(rig.tail);
    std::sort(rotated.begin(),rotated.end());
    const std::vector<int> rotatedRest=rotated;

    int unreachable=0;
    // Bake one clip, return its keys (frames+1, the last repeats the first).
    auto bake=[&](const Motion& m,const std::string& name,double period,bool loop=true) {
        Clip clip;
        clip.name=name;
        clip.loop=loop;
        const int keys=int(m.targets.size());
        const bool pitched=!m.pitch.empty();
        std::vector<int> rotated=rotatedRest;
        if (pitched && std::find(rotated.begin(),rotated.end(),body)==rotated.end()) {
            rotated.push_back(body);
            std::sort(rotated.begin(),rotated.end());
        }
        std::vector<std::vector<Rotation>> rot(rotated.size());
        std::vector<Translation> trans;
        for (int k=0;k<keys;++k) {
            std::vector<Q> world(count), local(count);
            std::vector<V> pos(count);
            std::vector<bool> solved(count,false);
            for (int b=0;b<count;++b) {
                const int p=rig.bones[b].parent;
                const Q pw=p<0 ? Q{} : world[p];
                const V pp=p<0 ? V{} : pos[p];
                V offset=localRest[b];
                if (b==body) offset=offset+m.bodyOffset[k];
                pos[b]=pp+rotate(pw,offset);
                if (hipOf[b]>=0) {
                    const int l=hipOf[b];
                    const V target=m.targets[k][l];
                    const double dx=(target.x-pos[b].x)-(chains[l].rest.back().x-chains[l].rest[0].x);
                    LegPose pose=solveLeg(chains[l],minv[l],pos[b],target,dx,m.lift[k][l],
                                       chains[l].plantigrade ? m.heel[k][l] : 0.);
                    if (!pose.reached) ++unreachable;
                    for (size_t j=0;j<rig.legs[l].size();++j) {
                        world[rig.legs[l][j]]=pose.world[j];
                        solved[rig.legs[l][j]]=true;
                    }
                }
                if (solved[b]) local[b]=conj(pw)*world[b];
                else {
                    Q q{};
                    if (b==rig.head) q=axisAngle(V{0,0,1},m.headPitch[k]);
                    if (b==rig.tail) q=axisAngle(V{0,1,0},m.tailYaw[k]);
                    if (pitched && b==body) q=axisAngle(V{0,0,1},m.pitch[k]);
                    local[b]=q;
                    world[b]=pw*q;
                }
            }
            for (size_t i=0;i<rotated.size();++i) rot[i].push_back(quantize(local[rotated[i]]));
            trans.push_back(quantize(localRest[body]+m.bodyOffset[k]));
        }
        if (loop) {
            for (auto& v : rot) v.push_back(v.front());
            trans.push_back(trans.front());
            for (int k=0;k<=keys;++k) clip.timesUs.push_back(std::llround(period*1e6*k/keys));
        } else {
            for (int k=0;k<keys;++k) clip.timesUs.push_back(std::llround(period*1e6*k/(keys-1)));
        }
        for (size_t i=0;i<rotated.size();++i) clip.rotations.emplace_back(rotated[i],std::move(rot[i]));
        clip.translations.emplace_back(body,std::move(trans));
        return clip;
    };

    const Motion walk=build(true), idle=build(false);
    Clip walkClip=bake(walk,"Walk",res.cycle);
    Clip rootClip=walkClip;
    rootClip.name="WalkRootMotion";
    for (int k=0;k<=frames;++k) {
        auto& key=rootClip.translations[0].second[k];
        key[0]=quantize(localRest[body]+walk.bodyOffset[k%frames]+V{res.stride*k/frames,0,0})[0];
    }
    Clip idleClip=bake(idle,"Idle",3.);

    // ---- Gait ladder (Options::gaits) ----
    // Faster gaits follow dynamic similarity like the walk (v = sqrt(Fr g L),
    // stride = 2.3 L Fr^0.3) at the Froude numbers where animals switch gait.
    // How far up the ladder a creature goes depends on its load: peak bone
    // stress grows about as g * M^(1/3), so heavy bodies and heavy planets lose
    // the gallop first (amble instead, like elephants), then every fast gait.
    struct Extra {Steady st; Clip clip;};
    std::vector<Extra> extras;
    std::vector<Clip> transitions;
    struct StanceCheck {const Clip* clip; std::function<int(int,double)> step; std::function<double(double)> travel;};
    std::vector<StanceCheck> moving;
    Steady walkSt;
    walkSt.spec.name="Walk";walkSt.spec.pattern=res.pattern;walkSt.spec.duty=duty;walkSt.spec.froude=fr;
    walkSt.spec.lift=.14;walkSt.spec.bounces=2;walkSt.spec.vault=true;walkSt.spec.tail=.10;
    for (const auto& g2 : res.legs) walkSt.spec.phase.push_back(g2.phase);
    walkSt.speed=res.speed;walkSt.stride=res.stride;walkSt.cycle=res.cycle;walkSt.travel=travel;
    walkSt.crouch=crouch;walkSt.bob=bob;walkSt.sway=sway;walkSt.mid=mid;walkSt.lead=lead;
    walkSt.reachLimited=res.reachLimited;
    V pivot{};
    for (const auto& c : chains) pivot=pivot+c.rest[0]*(1./legs);

    // One key of a steady gait at cycle fraction u.
    struct Key {V offset; double nod=0, swing=0, pitch=0; std::vector<V> t; std::vector<double> lift, heel;};
    auto steadyKey=[&](const Steady& st,double u) {
        Key key;
        key.t.resize(legs);key.lift.assign(legs,0.);key.heel.assign(legs,0.);
        const auto& sp=st.spec;
        const double c=std::cos(2*pi*sp.bounces*(u-st.mid));
        key.offset.y=(sp.vault ? st.bob*c : -st.bob*c)-st.crouch;
        key.offset.z=st.sway*res.legs[st.lead].side*std::cos(2*pi*(u-st.mid));
        key.nod=-.03*c;
        key.swing=sp.tail*std::sin(2*pi*(u-st.mid));
        key.pitch=sp.pitch*std::sin(2*pi*(u-st.mid));
        for (int l=0;l<legs;++l) {
            const double p=frac(u-sp.phase[l]);
            const double d=sp.duty;
            double x, h=0;
            const double roll=.60;
            if (p<=d) {
                x=st.travel*(.5-p/d);
                key.heel[l]=roll*smooth(std::clamp((p/d-.55)/.45,0.,1.));
            } else {
                const double s=(p-d)/(1-d);
                key.heel[l]=roll*(1-smooth(std::clamp(s/.6,0.,1.)));
                x=st.travel*(-.5+smooth(s)-(1-d)/d*s*(1-s)*(1-2*s));
                // A reach-limited stride has no room behind the lift-off point: no overshoot.
                if (st.reachLimited) x=std::max(x,-.5*st.travel);
                h=std::sin(pi*s);
                h*=h;
            }
            const V tip=chains[l].rest.back();
            key.t[l]={centre[l]+x,tip.y+sp.lift*L*h,track[l]};
            key.lift[l]=h;
        }
        return key;
    };
    // Pitch about the hips' centroid: the body bone's translation carries (I-R)(c-rest).
    auto push=[&](Motion& m,const Key& key,bool pitched) {
        V offset=key.offset;
        if (pitched) {
            const V arm=pivot-rest[body];
            offset=offset+arm-rotate(axisAngle(V{0,0,1},key.pitch),arm);
            m.pitch.push_back(key.pitch);
        }
        m.bodyOffset.push_back(offset);
        m.headPitch.push_back(key.nod);
        m.tailYaw.push_back(key.swing);
        m.targets.push_back(key.t);
        m.lift.push_back(key.lift);
        m.heel.push_back(key.heel);
    };
    auto fitAt=[&](const Spec& sp) {
        Steady st;
        st.spec=sp;
        st.speed=std::sqrt(sp.froude*g*L);
        st.stride=2.3*L*std::pow(sp.froude,.3);
        st.bob=sp.bob*L;
        st.sway=sp.sway*L;
        // Pitch raises and lowers the hips away from the pivot: reach budget for it.
        double arm=0;
        for (const auto& c : chains) arm=std::max(arm,std::abs(c.rest[0].x-pivot.x));
        const double rise=st.bob+arm*std::sin(sp.pitch);
        double cr=0;
        for (int it=0;it<40 && 2*halfTravel(cr,rise,st.sway)<st.stride*sp.duty && cr<o.maxCrouch*L;++it)
            cr=std::min(cr+.002*L,o.maxCrouch*L);
        st.crouch=cr;
        const double lim=std::max(2*halfTravel(cr,rise,st.sway),.02*L)/sp.duty;
        if (st.stride>lim) {st.stride=lim;st.reachLimited=true;}
        st.cycle=st.stride/st.speed;
        st.travel=st.stride*sp.duty;
        st.mid=sp.duty/2;
        st.lead=0;
        while (st.lead<legs-1 && sp.phase[st.lead]!=0) ++st.lead;
        return st;
    };
    // A pitching gait whose hips lose their reach to the pitch pitches less (down to level)
    // before it gives up stride: a nearly straight leg (rigid coxa above the knee) has little room.
    auto fit=[&](const Spec& sp) {
        Steady st=fitAt(sp);
        for (int k=9;k>=0 && st.reachLimited && sp.pitch!=0;--k) {
            Spec less=sp;
            less.pitch=sp.pitch*k/10.;
            st=fitAt(less);
        }
        return st;
    };
    auto steadyStep=[](const Steady& st) {
        return [st](int l,double t) {
            const double p=t/st.cycle-st.spec.phase[l];
            const double n=std::floor(p);
            return p-n<=st.spec.duty+1e-9 ? int(n)+1000000 : -1;
        };
    };

    if (o.gaits) {
        res.mass=o.massKg>0 ? o.massKg : 500*L*L*L;
        res.load=o.gravity*std::cbrt(res.mass/500);
        auto byLeg=[&](auto fn) {std::vector<double> v;for (const auto& lg : res.legs) v.push_back(fn(lg));return v;};
        std::vector<Spec> ladder;
        const bool fast=res.load<=2.6, gallop=res.load<=1.6;
        if (legs==2 && paired && fast) {
            Spec sp;
            if (res.mass<=1 || o.gravity<.4) {
                // Small bipeds and low gravity: both feet together (birds hop, astronauts lope).
                sp.name="Hop";sp.pattern="biped-hop";sp.duty=.40;sp.froude=1.0;sp.lift=.18;sp.bob=.05;
                sp.bounces=1;sp.vault=false;sp.pitch=.05;
                sp.phase=byLeg([](const Leg&){return 0.;});
            } else {
                sp.name="Run";sp.pattern="biped-run";sp.duty=.35;sp.froude=1.0;sp.lift=.22;sp.bob=.03;
                sp.bounces=2;sp.vault=false;sp.sway=.005;
                sp.phase=byLeg([](const Leg& lg){return lg.side>0 ? 0. : .5;});
            }
            ladder.push_back(sp);
        } else if (legs==4 && paired && fast) {
            if (gallop) {
                Spec trot;
                trot.name="Trot";trot.pattern="trot";trot.duty=.45;trot.froude=.9;trot.lift=.16;trot.bob=.02;
                trot.bounces=2;trot.vault=false;
                // Diagonal pairs: RH with LF, LH with RF.
                trot.phase=byLeg([](const Leg& lg){return (lg.side>0)==(lg.order==1) ? 0. : .5;});
                ladder.push_back(trot);
                Spec run;
                if (res.mass<=2) {
                    // Small quadrupeds bound: hind feet together, fore feet staggered.
                    run.name="Bound";run.pattern="half-bound";run.duty=.40;run.froude=2.5;
                    run.phase=byLeg([](const Leg& lg){return lg.order==1 ? 0. : lg.side>0 ? .40 : .50;});
                } else {
                    // Transverse gallop: LH, RH, LF, RF.
                    run.name="Gallop";run.pattern="transverse-gallop";run.duty=.35;run.froude=3.0;
                    run.phase=byLeg([](const Leg& lg){return lg.order==1 ? (lg.side<0 ? 0. : .10) : lg.side<0 ? .40 : .50;});
                }
                run.lift=.22;run.bob=.03;run.bounces=1;run.vault=false;run.pitch=.06;run.tail=.05;
                ladder.push_back(run);
            } else {
                // Amble: the walk's footfall order at half duty, no flight.
                Spec amble;
                amble.name="Amble";amble.pattern="amble";amble.duty=.50;amble.froude=.6;amble.lift=.12;
                amble.bob=.008;amble.bounces=2;amble.vault=false;amble.phase=walkSt.spec.phase;
                ladder.push_back(amble);
            }
        } else if (legs>=6 && paired && fast) {
            Spec run;
            run.name="Run";run.pattern=res.pattern+"-run";run.froude=.9;run.lift=.18;run.bob=.01;
            run.duty=legs==6 ? .40 : legs==8 ? .45 : std::max(.5,duty-.15);
            run.bounces=2;run.vault=false;run.phase=walkSt.spec.phase;
            ladder.push_back(run);
        }
        res.gaits.push_back({"Walk",res.pattern,fr,res.speed,res.stride,res.cycle,duty,res.reachLimited});
        std::vector<Steady> rungs{walkSt};
        for (const auto& sp : ladder) {
            Extra e;
            e.st=fit(sp);
            Motion m;
            for (int k=0;k<frames;++k) push(m,steadyKey(e.st,double(k)/frames),e.st.spec.pitch!=0);
            e.clip=bake(m,sp.name,e.st.cycle);
            res.gaits.push_back({sp.name,sp.pattern,sp.froude,e.st.speed,e.st.stride,e.st.cycle,sp.duty,e.st.reachLimited});
            rungs.push_back(e.st);
            extras.push_back(std::move(e));
        }

        // Transitions between neighbouring rungs, both ways. One pure cycle of the
        // old gait, a blend over N cycles (phases slide the short way round, duty,
        // speed and body motion follow a smoothstep), one pure cycle of the new
        // gait: the clip starts on the old gait's first key and ends on the new
        // gait's, so it plays between them without a pop. Feet are planned step
        // by step: a stance foot stays where it landed while the body moves on,
        // a swing foot follows the Hermite curve that leaves and meets the
        // ground at ground speed, so no foot slides even while the speed changes.
        auto transition=[&](const Steady& A,const Steady& B) {
            const double fA=1/A.cycle, fB=1/B.cycle;
            std::vector<double> phA=A.spec.phase, phB=B.spec.phase;
            for (int l=0;l<legs;++l) {
                double dlt=frac(phB[l]-phA[l]+.5)-.5;
                phB[l]=phA[l]+dlt;
            }
            double maxShift=0;
            for (int l=0;l<legs;++l) maxShift=std::max(maxShift,std::abs(phB[l]-phA[l]));
            int N=2;
            double Db=2*N/(fA+fB);
            while (1.5/Db*maxShift>.5*std::min(fA,fB) && N<8) {++N;Db=2*N/(fA+fB);}
            const double t1=A.cycle, t2=t1+Db, D=t2+B.cycle;
            auto blend=[&](double t) {return t<=t1 ? 0. : t>=t2 ? 1. : smooth((t-t1)/Db);};
            // Integral of a quantity that blends from a to b along the timeline.
            auto integral=[&](double a,double b,double t) {
                if (t<=t1) return a*t;
                if (t<=t2) {const double x=(t-t1)/Db;return a*t1+Db*(a*x+(b-a)*smoothArea(x));}
                return a*t1+Db*(a+b)/2+b*(t-t2);
            };
            auto Phi=[&](double t) {return integral(fA,fB,t);};
            auto travelAt=[&](double t) {return integral(A.speed,B.speed,t);};
            auto lerp=[&](double a,double b,double t) {const double s=blend(t);return a+(b-a)*s;};
            auto psi=[&](int l,double t) {return Phi(t)-lerp(phA[l],phB[l],t);};
            auto dutyAt=[&](double t) {return lerp(A.spec.duty,B.spec.duty,t);};
            auto speedAt=[&](double t) {return lerp(A.speed,B.speed,t);};
            auto stepTravel=[&](double t) {return speedAt(t)*dutyAt(t)/lerp(fA,fB,t);};
            // Root of a monotone function on [a,b] (f(a) < 0 <= f(b)).
            auto root=[](auto f,double a,double b) {
                for (int it=0;it<80;++it) {const double m=(a+b)/2;(f(m)<0 ? a : b)=m;}
                return b;
            };
            struct Phase {bool stance; double t0, t1, x0, x1, v0, v1; int step;};
            std::vector<std::vector<Phase>> plan(legs);
            // A reach-limited gait (nearly straight legs) lets no foot trail past its own lift-off
            // point, and no swing swings back behind where it left the ground.
            const bool tight=A.reachLimited || B.reachLimited;
            const double dt=D/4000, wide=std::max(A.travel,B.travel)/2;
            auto back=[&](double tt) {return tight ? lerp(A.travel,B.travel,tt)/2 : wide;};
            auto tightSwing=[&](double t0) {return B.reachLimited || (A.reachLimited && t0<t2);};
            for (int l=0;l<legs;++l) {
                auto& P=plan[l];
                const double p0=frac(-phA[l]);
                double n=std::floor(-phA[l]);
                double t=0;
                bool stance=p0<A.spec.duty;
                double tStart=stance ? -p0*A.cycle : -(p0-A.spec.duty)*A.cycle;
                double xStart=stance ? A.travel/2 : -A.travel/2;
                int step=0;
                while (tStart<D) {
                    if (stance) {
                        // Lift off when the step's phase reaches the (blending) duty, or
                        // earlier if the foot would trail beyond either gait's reach.
                        auto g2=[&](double tt){
                            const double x=xStart-(travelAt(tt)-travelAt(tStart));
                            return std::max(psi(l,tt)-n-dutyAt(tt),-(x+back(tt)));};
                        double a=std::max(t,tStart), b=a;
                        while (b<D+A.cycle+B.cycle && g2(b)<0) b+=dt;
                        const double tl=g2(a)>=0 ? a : root(g2,b-dt>a ? b-dt : a,b);
                        const double xl=xStart-(travelAt(tl)-travelAt(tStart));
                        P.push_back({true,tStart,tl,xStart,xl,speedAt(tStart),speedAt(tl),step});
                        stance=false;tStart=tl;xStart=xl;t=tl;
                    } else {
                        auto g2=[&](double tt){return psi(l,tt)-(n+1);};
                        double a=std::max(t,tStart), b=a;
                        while (b<D+A.cycle+B.cycle && g2(b)<0) b+=dt;
                        const double tt=g2(a)>=0 ? a : root(g2,b-dt>a ? b-dt : a,b);
                        const double xt=stepTravel(tt)/2;
                        P.push_back({false,tStart,tt,xStart,xt,speedAt(tStart),speedAt(tt),step});
                        stance=true;tStart=tt;xStart=xt;t=tt;n+=1;++step;
                    }
                }
            }
            const int keys=2*frames;
            Motion m;
            const bool pitched=A.spec.pitch!=0 || B.spec.pitch!=0;
            std::vector<double> times;
            for (int k=0;k<=keys;++k) {
                const double t=D*k/keys;
                times.push_back(t);
                const double s=blend(t), u=frac(Phi(t));
                const Key a=steadyKey(A,u), b=steadyKey(B,u);
                Key key;
                key.offset=a.offset*(1-s)+b.offset*s;
                key.nod=a.nod+(b.nod-a.nod)*s;
                key.swing=a.swing+(b.swing-a.swing)*s;
                key.pitch=a.pitch+(b.pitch-a.pitch)*s;
                key.t.resize(legs);key.lift.assign(legs,0.);key.heel.assign(legs,0.);
                const double liftH=lerp(A.spec.lift,B.spec.lift,t)*L;
                for (int l=0;l<legs;++l) {
                    const Phase* ph=&plan[l].back();
                    for (const auto& q : plan[l]) if (t>=q.t0 && t<q.t1) {ph=&q;break;}
                    const double span=ph->t1-ph->t0;
                    const double sp2=span>0 ? std::clamp((t-ph->t0)/span,0.,1.) : 1.;
                    double x, h=0;
                    if (ph->stance) {
                        x=ph->x0-(travelAt(t)-travelAt(ph->t0));
                        const double p=psi(l,t)-std::floor(psi(l,ph->t0)+1e-9);
                        key.heel[l]=.60*smooth(std::clamp((p/dutyAt(t)-.55)/.45,0.,1.));
                    } else {
                        x=hermite(ph->x0,-ph->v0*span,ph->x1,-ph->v1*span,sp2);
                        if (tightSwing(ph->t0)) x=std::max(x,std::min(ph->x0,ph->x1));
                        h=std::sin(pi*sp2);
                        h*=h;
                        key.heel[l]=.60*(1-smooth(std::clamp(sp2/.6,0.,1.)));
                    }
                    const V tip=chains[l].rest.back();
                    key.t[l]={centre[l]+x,tip.y+liftH*h,track[l]};
                    key.lift[l]=h;
                }
                push(m,key,pitched);
            }
            Clip clip=bake(m,A.spec.name+"To"+B.spec.name,D,false);
            // Stance steps for the slip check: (leg, time) -> step id, -1 in swing.
            auto shared=std::make_shared<std::vector<std::vector<Phase>>>(plan);
            StanceCheck sc{nullptr,
                [shared](int l,double t){
                    for (const auto& q : (*shared)[l]) if (q.stance && t>=q.t0+1e-9 && t<=q.t1-1e-9) return q.step;
                    return -1;},
                [a=A.speed,b=B.speed,t1,t2,Db](double t){
                    if (t<=t1) return a*t;
                    if (t<=t2) {const double x=(t-t1)/Db;return a*t1+Db*(a*x+(b-a)*smoothArea(x));}
                    return a*t1+Db*(a+b)/2+b*(t-t2);}};
            return std::make_pair(std::move(clip),sc);
        };
        for (size_t i=0;i+1<rungs.size();++i) {
            auto up=transition(rungs[i],rungs[i+1]);
            auto down=transition(rungs[i+1],rungs[i]);
            transitions.push_back(std::move(up.first));
            moving.push_back(up.second);
            transitions.push_back(std::move(down.first));
            moving.push_back(down.second);
        }
    }

    // ---- Actions (Options::actions) ----
    std::vector<Clip> actions;
    std::vector<StanceCheck> actionChecks;
    std::vector<int> actionChecked;  // index into actions per check
    if (o.actions) {
        // Highest the hips can rise with every foot planted where it stands.
        double rise=1e300;
        for (int l=0;l<legs;++l) {
            const auto& c=chains[l];
            double total=0;
            for (const V& sg : c.seg) total+=norm(sg);
            const V tip=c.rest.back(), hip=c.rest[0];
            const double dx=hip.x-tip.x, dz=hip.z-tip.z;
            const double room=.97*.97*total*total-dx*dx-dz*dz;
            rise=std::min(rise,(room>0 ? std::sqrt(room) : 0)-(hip.y-tip.y));
        }
        double arm=0;
        for (const auto& c : chains) arm=std::max(arm,std::abs(c.rest[0].x-pivot.x));
        // Pitching the body nose-up raises the front hips by arm*sin(pitch): the
        // pitch takes what the planted legs allow, the rest of the room is rise.
        const double room=std::max(rise,0.);
        rise=std::clamp(rise,0.,.08*L+arm*std::sin(.12));
        const double jumpPitch=arm>0 ? std::asin(std::min(std::sin(.12),.5*rise/arm)) : .12;
        rise=std::clamp(rise-arm*std::sin(jumpPitch),0.,.08*L);
        auto planted=[&](Key& key) {
            key.t.resize(legs);key.lift.assign(legs,0.);key.heel.assign(legs,0.);
            for (int l=0;l<legs;++l) key.t[l]=chains[l].rest.back();
        };

        // Jump: crouch, push off, ballistic flight with the feet tucked, land,
        // absorb, stand. Height: about the same absolute height for every animal
        // (muscle work scales with mass), 0.5 m on Earth, scaled by 1/g, at most
        // 1.5 hip heights; forward distance twice the height (the host moves the
        // creature by it while airborne). Feet stay planted on the ground phases.
        {
            const double H=std::min(.5/o.gravity,1.5*L);
            const double v0=std::sqrt(2*g*H), air=2*v0/g;
            const double crouchJ=.22*L;
            const double tPush=2*(crouchJ+rise)/v0;
            const double tC=std::max(3*tPush,.15), tP=tPush, tA=air, tL=std::max(2*tPush,.1), tR=std::max(3*tPush,.15);
            const double D=tC+tP+tA+tL+tR;
            res.jumpHeight=H;res.jumpDistance=2*H;res.jumpAir=air;
            const int keys=2*frames;
            Motion m;
            for (int k=0;k<=keys;++k) {
                const double t=D*k/keys;
                Key key;
                planted(key);
                double y=0, pitch=0, nod=0;
                if (t<tC) {
                    const double s=smooth(t/tC);
                    y=-crouchJ*s;pitch=jumpPitch/2*s;nod=-.10*s;
                } else if (t<tC+tP) {
                    // Constant acceleration from rest to v0 over the push.
                    const double s=(t-tC)/tP;
                    y=-crouchJ+(crouchJ+rise)*s*s;pitch=jumpPitch/2*(1+s);nod=-.10+.15*s;
                } else if (t<tC+tP+tA) {
                    const double ta=t-tC-tP, s=ta/tA;
                    y=rise+v0*ta-g*ta*ta/2;
                    pitch=jumpPitch*(1-2*s);
                    nod=.05-.12*s;
                    const double tuck=std::sin(pi*s);
                    for (int l=0;l<legs;++l) {
                        const V tip=chains[l].rest.back();
                        key.t[l]={tip.x,tip.y+(y-rise)+.30*L*tuck,tip.z};
                        key.lift[l]=tuck;
                    }
                } else if (t<tC+tP+tA+tL) {
                    const double s=(t-tC-tP-tA)/tL;
                    // Land at v0 downward, stop over the absorb distance.
                    y=rise-(rise+crouchJ)*(2*s-s*s);
                    pitch=-jumpPitch*(1-smooth(s));nod=-.07-.03*s;
                } else {
                    const double s=smooth((t-tC-tP-tA-tL)/tR);
                    y=-crouchJ*(1-s);nod=-.10*(1-s);
                }
                key.offset={0,y,0};
                key.pitch=pitch;
                key.nod=nod;
                key.swing=.15*std::sin(2*pi*t/D);
                push(m,key,true);
            }
            actions.push_back(bake(m,"Jump",D,false));
            const double up=tC+tP, down=tC+tP+tA;
            actionChecks.push_back({nullptr,[up,down](int,double t){return t<up-1e-9 ? 0 : t>down+1e-9 ? 1 : -1;},
                                    [](double){return 0.;}});
            actionChecked.push_back(int(actions.size())-1);
        }
        // Climb: the walk's footfall order on a surface the host aligns the
        // creature's up with (a wall's normal). The body hugs the surface, at
        // least 80 % duty keeps most feet attached, Froude 0.05/g^2.
        {
            Spec sp=walkSt.spec;
            sp.name="Climb";sp.pattern=res.pattern+"-climb";sp.duty=std::max(duty,.80);
            // Climbing lifts the body against gravity: power-limited, v ~ 1/sqrt(g).
            sp.froude=std::clamp(.05/(o.gravity*o.gravity),.005,.25);
            sp.lift=.10;sp.bob=0;sp.tail=.03;sp.sway=0;
            Steady st=fit(sp);
            const double hug=.15*L;
            st.crouch=std::max(st.crouch,hug);
            Motion m;
            for (int k=0;k<frames;++k) {
                Key key=steadyKey(st,double(k)/frames);
                key.nod+=.08;  // head up the wall
                push(m,key,false);
            }
            actions.push_back(bake(m,"Climb",st.cycle));
            res.climbSpeed=st.speed;
            actionChecks.push_back({nullptr,steadyStep(st),[v=st.speed](double t){return v*t;}});
            actionChecked.push_back(int(actions.size())-1);
        }
        // Dig: the front pair scrapes alternately (a biped one foot at a time,
        // as birds scratch): reach forward, rake back through the soil 5 % of the
        // hip height deep, lift and return; every other foot stays planted. The
        // body pitches nose down about the hips.
        {
            const double cycle=1.2*std::sqrt(L/g);
            // Nose down raises the hind hips by arm*sin(pitch); the body drop pays for some.
            const double digPitch=arm>0 ? std::asin(std::min(std::sin(.10),.8*(room+.08*L)/arm)) : .10;
            std::vector<int> diggers;
            for (int l=0;l<legs;++l) if (res.legs[l].order==0) diggers.push_back(l);
            Motion m;
            for (int k=0;k<frames;++k) {
                const double u=double(k)/frames;
                Key key;
                planted(key);
                key.offset={0,-.08*L,0};
                key.pitch=-digPitch;
                key.nod=-.12+.03*std::sin(4*pi*u);
                key.swing=.08*std::sin(4*pi*u);
                for (int l : diggers) {
                    // Biped: one foot per half cycle; more legs: both front feet alternately, twice as fast.
                    const double ph=res.legs[l].side>0 ? 0. : .5;
                    double p=legs==2 ? frac(u-ph)*2 : frac(2*(u-ph/2));
                    if (legs==2 && p>=1) continue;
                    if (p>=1) p-=1;
                    const V tip=chains[l].rest.back();
                    double x, y;
                    if (p<.3) {
                        const double s=p/.3;          // lift and reach forward
                        x=.30*L*smooth(s);y=.18*L*std::sin(pi*s);
                    } else if (p<.75) {
                        const double s=(p-.3)/.45;    // rake back through the soil
                        x=.30*L*(1-2*smooth(s));y=-.05*L*std::sin(pi*s);
                    } else {
                        const double s=(p-.75)/.25;   // lift and set the foot down where it stood
                        x=-.30*L*(1-smooth(s));y=.10*L*std::sin(pi*s);
                    }
                    key.t[l]={tip.x+x,tip.y+y,tip.z};
                    key.lift[l]=std::max(0.,y)/(.18*L);
                }
                push(m,key,true);
            }
            actions.push_back(bake(m,"Dig",cycle));
            // Planted feet: every non-digging leg all clip long; a biped's foot
            // while the other one digs (one step per cycle).
            std::vector<int> role(legs,0);
            for (int l : diggers) role[l]=legs==2 ? (res.legs[l].side>0 ? 1 : 2) : -1;
            actionChecks.push_back({nullptr,[role,cycle](int l,double t){
                    if (role[l]==0) return 0;
                    if (role[l]<0) return -1;
                    const double v=t/cycle-(role[l]==1 ? 0. : .5);
                    const double f=v-std::floor(v);
                    return f>.5+1e-6 && f<1-1e-6 ? int(std::floor(v))+1000 : -1;},
                [](double){return 0.;}});
            actionChecked.push_back(int(actions.size())-1);
        }
        // Paddle: legs row in the water, no ground. Each foot traces an oval below
        // the body (power stroke back and low, recovery forward and tucked) in the
        // trot's diagonal coordination for four legs, the walk's otherwise. Head
        // up, tail sculls. Stroke period 1.3 walk cycles; speed 0.4 of the walk.
        {
            const double cycle=1.3*res.cycle;
            std::vector<double> phase;
            for (const auto& lg : res.legs)
                phase.push_back(legs==4 && paired ? ((lg.side>0)==(lg.order==1) ? 0. : .5) : lg.phase);
            Motion m;
            for (int k=0;k<frames;++k) {
                const double u=double(k)/frames;
                Key key;
                planted(key);
                key.offset={0,0,0};
                key.nod=.15;
                key.swing=.20*std::sin(2*pi*u);
                for (int l=0;l<legs;++l) {
                    const double a=2*pi*frac(u-phase[l]);
                    const V tip=chains[l].rest.back();
                    // cos: forward-back, sin: up-down; power stroke (a in 0..pi) low and back.
                    const double x=.25*L*std::cos(a), y=.22*L+.10*L*(std::sin(a) > 0 ? -std::sin(a)*.6 : -std::sin(a));
                    key.t[l]={centre[l]+x,tip.y+y,tip.z};
                    key.lift[l]=.6;
                }
                push(m,key,false);
            }
            actions.push_back(bake(m,"Paddle",cycle));
            res.paddleSpeed=.4*res.speed;
        }
    }

    // ---- Poses (Options::poses): the body held low, high or pitched over planted feet ----
    std::vector<Clip> poses;
    {
        double room=1e300, arm=0;
        for (const auto& c : chains) arm=std::max(arm,std::abs(c.rest[0].x-pivot.x));
        for (int l=0;l<legs;++l) {
            const auto& c=chains[l];
            double total=0;
            for (const V& sg : c.seg) total+=norm(sg);
            const V tip=c.rest.back(), hip=c.rest[0];
            const double dx=hip.x-tip.x, dz=hip.z-tip.z;
            const double r=.97*.97*total*total-dx*dx-dz*dz;
            room=std::min(room,(r>0 ? std::sqrt(r) : 0)-(hip.y-tip.y));
        }
        room=std::max(room,0.);
        for (const auto& pose : o.poses) {
            if (pose.frames<16 || pose.frames>480 || !(pose.period>0)) throw std::invalid_argument("Pose needs 16..480 frames and a positive period");
            // A rise (negative drop) and the pitch's hip travel share the legs' spare reach.
            double rise=std::max(0.,-pose.drop*L), pitch=pose.pitch;
            const double need=rise+arm*std::sin(std::abs(pitch))+(pose.tremble+pose.sway)*L;
            if (need>room && need>0) {
                const double k=room/need;
                rise*=k;pitch*=k;
            }
            const double drop=pose.drop>0 ? pose.drop*L : -rise;
            Motion m;
            for (int k=0;k<pose.frames;++k) {
                const double u=double(k)/pose.frames, t=u*pose.period;
                Key key;
                key.t.resize(legs);key.lift.assign(legs,0.);key.heel.assign(legs,0.);
                for (int l=0;l<legs;++l) key.t[l]=chains[l].rest.back();
                // Settle into the pose and breathe: a slow 2 % swell of the drop.
                const double breathe=1+.02*std::sin(2*pi*u*2);
                key.offset={0,-drop*breathe,pose.sway*L*std::sin(2*pi*u)};
                key.offset.y+=pose.tremble*L*std::sin(2*pi*pose.trembleHz*t);
                key.pitch=-pitch;
                push(m,key,true);
            }
            Clip clip=bake(m,pose.name,pose.period);
            poses.push_back(std::move(clip));
            actionChecks.push_back({nullptr,[](int,double){return 0;},[](double){return 0.;}});
            actionChecked.push_back(-1-int(poses.size()-1));
        }
    }

    // Checks from forward kinematics of the integer keys.
    auto fk=[&](const Clip& clip,int k,std::vector<V>& pos) {
        std::vector<Q> world(count);
        std::vector<Q> local(count);
        for (const auto& [b,keys] : clip.rotations) local[b]=dequantize(keys[k]);
        std::vector<V> offset=localRest;
        for (const auto& [b,keys] : clip.translations)
            offset[b]={keys[k][0]*1e-6,keys[k][1]*1e-6,keys[k][2]*1e-6};
        pos.assign(count,V{});
        for (int b=0;b<count;++b) {
            const int p=rig.bones[b].parent;
            const Q pw=p<0 ? Q{} : world[p];
            pos[b]=(p<0 ? V{} : pos[p])+rotate(pw,offset[b]);
            world[b]=pw*local[b];
        }
    };
    Checks& ck=res.checks;
    ck.minContacts=legs;
    std::vector<V> pos;
    for (const Clip* clip : {&walkClip,&idleClip}) {
        const bool walking=clip==&walkClip;
        for (int k=0;k<=frames;++k) {
            fk(*clip,k,pos);
            for (int b=0;b<count;++b) {
                const int p=rig.bones[b].parent;
                if (p<0 || b==body) continue;
                ck.maxLengthError=std::max(ck.maxLengthError,std::abs(norm(pos[b]-pos[p])-norm(localRest[b])));
            }
            int contacts=0;
            const double u=double(k%frames)/frames;
            for (int l=0;l<legs;++l) {
                const V tip=pos[rig.legs[l].back()];
                const V r=chains[l].rest.back();
                V expected=r, floor=tip;
                if (walking) {
                    const double p=frac(u-res.legs[l].phase);
                    if (p>duty+1e-9) continue;
                    ++contacts;
                    floor.x+=travel*p/duty;
                    expected.x=centre[l]+travel/2;
                    expected.z=track[l];
                }
                ck.maxStanceSlip=std::max(ck.maxStanceSlip,norm(floor-expected));
            }
            if (walking) ck.minContacts=std::min(ck.minContacts,contacts);
        }
    }
    // Faster gaits and transitions: a stance foot keeps its floor point
    // (keyed tip plus the distance the body has travelled) for the whole step.
    auto stanceSlip=[&](const Clip& clip,const StanceCheck& sc) {
        std::map<std::pair<int,int>,V> first;
        for (size_t k=0;k<clip.timesUs.size();++k) {
            fk(clip,int(k),pos);
            const double t=clip.timesUs[k]*1e-6;
            for (int b=0;b<count;++b) {
                const int p=rig.bones[b].parent;
                if (p<0 || b==body) continue;
                ck.maxLengthError=std::max(ck.maxLengthError,std::abs(norm(pos[b]-pos[p])-norm(localRest[b])));
            }
            for (int l=0;l<legs;++l) {
                const int step=sc.step(l,t);
                if (step<0) continue;
                const V floor=pos[rig.legs[l].back()]+V{sc.travel(t),0,0};
                auto it=first.find({l,step});
                if (it==first.end()) first[{l,step}]=floor;
                else ck.maxStanceSlip=std::max(ck.maxStanceSlip,norm(floor-it->second));
            }
        }
    };
    for (const auto& e : extras) {
        const double v=e.st.speed;
        stanceSlip(e.clip,{nullptr,steadyStep(e.st),[v](double t){return v*t;}});
    }
    for (size_t i=0;i<transitions.size();++i) stanceSlip(transitions[i],moving[i]);
    for (size_t i=0;i<actionChecks.size();++i) {
        const int at=actionChecked[i];
        stanceSlip(at>=0 ? actions[at] : poses[-1-at],actionChecks[i]);
    }
    ck.unreachable=unreachable;
    res.clips={std::move(walkClip),std::move(rootClip),std::move(idleClip)};
    for (auto& e : extras) res.clips.push_back(std::move(e.clip));
    for (auto& c : transitions) res.clips.push_back(std::move(c));
    for (auto& c : actions) res.clips.push_back(std::move(c));
    for (auto& c : poses) res.clips.push_back(std::move(c));
    return res;
}

} // namespace aiverse::genesis::gait
