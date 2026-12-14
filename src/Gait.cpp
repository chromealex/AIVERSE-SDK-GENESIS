#include "Gait.h"
#include <algorithm>
#include <cmath>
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

struct Pose {
    std::vector<Q> world;  // world rotation of every chain bone, tip last
    bool reached=true;
};

// Whole-chain IK: yaw about vertical at the hip, swivel the bend plane to contain
// the target, then a weighted least-change planar solve seeded from the rest pose.
Pose solveLeg(const Chain& c,const std::vector<double>& minv,V hip,V target,double dx,double lift,double heel=0) {
    const int n=int(c.len.size());
    Pose pose;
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
};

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
    // first lower the body (up to 8 % of hip height) to lengthen the reach; if the
    // stride is still too long it is capped and the cadence rises, so the walking
    // speed stays the Froude speed of the creature's size and gravity.
    const double wanted=res.stride;
    auto halfTravel=[&](double crouch) {
        double half=1e300;
        for (int l=0;l<legs;++l) {
            const auto& c=chains[l];
            double total=0;
            for (const V& sg : c.seg) total+=norm(sg);
            const V tip=c.rest.back(), hip=c.rest[0];
            const double dy=hip.y-tip.y+bob-crouch, dz=std::abs(hip.z-tip.z)+sway;
            const double room=.97*.97*total*total-dy*dy-dz*dz;
            half=std::min(half,(room>0 ? std::sqrt(room) : 0)-std::abs(centre[l]-hip.x));
        }
        return half;
    };
    double crouch=0;
    for (int it=0;it<40 && 2*halfTravel(crouch)<wanted*duty && crouch<.08*L;++it)
        crouch=std::min(crouch+.002*L,.08*L);
    res.crouch=crouch;
    const double limit=std::max(2*halfTravel(crouch),.02*L)/duty;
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
                    t[l]={centre[l]+x,tip.y+.14*L*h,tip.z};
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

    int unreachable=0;
    // Bake one clip, return its keys (frames+1, the last repeats the first).
    auto bake=[&](const Motion& m,const std::string& name,double period) {
        Clip clip;
        clip.name=name;
        clip.loop=true;
        std::vector<std::vector<Rotation>> rot(rotated.size());
        std::vector<Translation> trans;
        for (int k=0;k<frames;++k) {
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
                    Pose pose=solveLeg(chains[l],minv[l],pos[b],target,dx,m.lift[k][l],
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
                    local[b]=q;
                    world[b]=pw*q;
                }
            }
            for (size_t i=0;i<rotated.size();++i) rot[i].push_back(quantize(local[rotated[i]]));
            trans.push_back(quantize(localRest[body]+m.bodyOffset[k]));
        }
        for (auto& keys : rot) keys.push_back(keys.front());
        trans.push_back(trans.front());
        for (int k=0;k<=frames;++k) clip.timesUs.push_back(std::llround(period*1e6*k/frames));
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
                }
                ck.maxStanceSlip=std::max(ck.maxStanceSlip,norm(floor-expected));
            }
            if (walking) ck.minContacts=std::min(ck.minContacts,contacts);
        }
    }
    ck.unreachable=unreachable;
    res.clips={std::move(walkClip),std::move(rootClip),std::move(idleClip)};
    return res;
}

} // namespace aiverse::genesis::gait
