#pragma once
// GENESIS, the eye and the tooth of any creature: meshes of unit size and the shader that paints them. No engine, no pictures, no uniforms.
//
//   eye::Mesh b=eye::ball(24), l=eye::lids(28,{}), t=eye::tooth(8,5,.35);      // place, turn and scale them yourself
//   std::string fragment=std::string(eye::kGlsl)+"... EyeDot e=eyeAt(p,v,l,iris,kind,px); ...";
//
// The eye looks along +z, +x is its side, +y up, radius 1. Behind the clear cornea lies a shallow bowl, the iris, and the look is bent on its way in: so the pupil
// has depth and moves under the glint as one walks round, on one flat layer of triangles, with nothing to blend or to sort.
// The shape of the pupil follows from the way of life (Banks et al. 2015, doi:10.1126/sciadv.1500391): upright slits for those who lie in wait, a level bar for
// those who graze and watch the horizon, a disc for those who chase or fly.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace aiverse::genesis::creature::eye {

enum class Pupil { disc, slit, bar, facets, bead, man, wide, stare };      // stare: the slit of a hunter with a rugged iris, bloodshot; facets: of one in a shell; bead: nearly all pupil; man: small, in a white; wide: a large disc, the look of who is calm and curious

struct Point { float p[3]{}, n[3]{}, x=0, y=0, u=0; };      // x, y: the place on the unit eye for eyeAt(); u: along a lid from the hide to its edge, along a tooth from root to tip
struct Mesh { std::vector<Point> points; std::vector<std::uint32_t> faces; };

/// Angles from the line of sight, radians, at which the rings of a ball stand; the back that no lid leaves open is not made.
inline constexpr double kRings[]{0,.22,.44,.66,.88,1.12,1.42,1.80};
/// The clear bulge before the iris: how far from the middle the surface is at an angle.
inline double bulge(double a) { const double t=std::clamp((.96-a)/.80,0.,1.); return 1+.075*t*t*(3-2*t); }

inline Mesh ball(int around=20, int skip=1) {
    Mesh m; std::vector<double> at; const int n=int(std::size(kRings)); for (int i=0;i<n;i+=skip) at.push_back(kRings[i]); if (at.back()<kRings[n-1]) at.push_back(kRings[n-1]);
    for (const double a:at) for (int j=0;j<=around;++j) { const double c=2*3.14159265358979323846*j/around, x=std::sin(a)*std::cos(c), y=std::sin(a)*std::sin(c), z=std::cos(a), r=bulge(a); m.points.push_back({{float(x*r),float(y*r),float(z*r)},{float(x),float(y),float(z)},float(x),float(y),0}); }
    const auto w=std::uint32_t(around+1); for (std::uint32_t i=0;i+1<at.size();++i) for (std::uint32_t j=0;j+1<w;++j) { const auto q=i*w+j; if (i) for (auto k:{q,q+w,q+1}) m.faces.push_back(k); for (auto k:{q+1,q+w,q+w+1}) m.faces.push_back(k); } return m;
}

/// How far the lids are open: angles from the line of sight to the corners and up and down. stern: the upper lid comes down towards the nose, as over the eye of a hunter; front: +1 or -1, on which side of x the nose is.
struct Opening { double wide=.98, up=.74, down=.66, stern=0, front=1; };
inline double opens(const Opening& o, double c) {
    const double x=std::cos(c), y=std::sin(c), high=y>0 ? o.up*(1-o.stern*(.30+.38*x*o.front)) : o.down, p=1.75; return std::pow(std::pow(std::fabs(x)/o.wide,p)+std::pow(std::fabs(y)/high,p),-1/p);
}
/// The section of a lid from the swelling round the eye over the crease to the edge that lies on the ball: share of the way from the edge outwards, distance from the middle of the eye.
inline constexpr double kLid[][2]{{1,1.20},{.80,1.265},{.62,1.255},{.48,1.185},{.40,1.150},{.30,1.185},{.17,1.200},{.07,1.175},{.015,1.125},{0,1.065},{.02,.985}};
inline constexpr int kLidRows=int(std::size(kLid));
/// A place of a lid: row of kLid, angle about the line of sight; reach: the angle at which it goes under the hide.
inline std::array<double,3> lid(int row, double c, const Opening& o, double reach=1.42) {
    const double e=opens(o,c), a=e+(std::max(reach,e+.25)-e)*kLid[row][0], r=kLid[row][1]; return {std::sin(a)*std::cos(c)*r,std::sin(a)*std::sin(c)*r,std::cos(a)*r};
}
inline Mesh lids(int around=24, const Opening& o={}, double reach=1.42) {
    Mesh m; const auto w=std::uint32_t(around+1); for (int i=0;i<kLidRows;++i) for (int j=0;j<=around;++j) { const auto p=lid(i,2*3.14159265358979323846*(j%around)/around,o,reach); m.points.push_back({{float(p[0]),float(p[1]),float(p[2])},{},0,0,float(i)/float(kLidRows-1)}); }
    for (std::uint32_t i=0;i+1<std::uint32_t(kLidRows);++i) for (std::uint32_t j=0;j+1<w;++j) { const auto q=i*w+j; for (auto k:{q,q+1,q+w,q+1,q+w+1,q+w}) m.faces.push_back(k); }
    for (std::size_t i=0;i+2<m.faces.size();i+=3) { auto& a=m.points[m.faces[i]]; auto& b=m.points[m.faces[i+1]]; auto& c=m.points[m.faces[i+2]]; float u[3], v[3]; for (int k=0;k<3;++k) { u[k]=b.p[k]-a.p[k]; v[k]=c.p[k]-a.p[k]; } const float n[3]{u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]}; for (auto* q:{&a,&b,&c}) for (int k=0;k<3;++k) q->n[k]+=n[k]; }
    for (int i=0;i<kLidRows;++i) { auto& a=m.points[std::size_t(i)*w]; auto& b=m.points[std::size_t(i)*w+w-1]; for (int k=0;k<3;++k) a.n[k]=b.n[k]=a.n[k]+b.n[k]; }
    for (auto& q:m.points) { const float l=std::sqrt(q.n[0]*q.n[0]+q.n[1]*q.n[1]+q.n[2]*q.n[2]); for (float& k:q.n) k/=std::max(l,1e-9f); } return m;
}

/// A tooth: its root in the gum at y=0, the crown up to y=1, thick: half its width at the gum; hook: how far the tip leans back, to -z; flat: 1 round, less: a blade, thin across x.
/// The first ring lies below the gum. blunt: 0 a point, 1 a grinder with a flat crown.
inline Mesh tooth(int sides=8, int rows=5, double thick=.17, double hook=.30, double flat=.75, double blunt=0) {
    Mesh m; const auto w=std::uint32_t(sides+1); const double kPi=3.14159265358979323846;
    const auto at=[&](double t, double c) { const double k=t<0 ? .92 : (blunt>0 ? (1-blunt)*std::pow(1-t,.7)+blunt*std::pow(std::max(0.,1-std::pow(t,7.)),.5) : std::pow(1-t,.72)*(1+.10*std::sin(kPi*std::min(1.,t*2.2)))), y=t; return std::array<double,3>{std::cos(c)*thick*flat*k,y,std::sin(c)*thick*k-hook*std::max(0.,t)*std::max(0.,t)}; };
    for (int i=0;i<=rows;++i) for (int j=0;j<=sides;++j) { const double t=i ? std::pow(double(i-1)/(rows-1),.85) : -.25, c=2*kPi*j/sides, e=.02; const auto p=at(t,c), a=at(t,c+e), b=at(std::min(t+e,1.),c), d=at(t-e,c); const double u[3]{a[0]-p[0],a[1]-p[1],a[2]-p[2]}, v[3]{b[0]-d[0],b[1]-d[1],b[2]-d[2]}; double n[3]{v[1]*u[2]-v[2]*u[1],v[2]*u[0]-v[0]*u[2],v[0]*u[1]-v[1]*u[0]}; double l=std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]); if (l<1e-9) { n[0]=n[2]=0; n[1]=l=1; }
        m.points.push_back({{float(p[0]),float(p[1]),float(p[2])},{float(n[0]/l),float(n[1]/l),float(n[2]/l)},0,0,float(std::max(0.,t))}); }
    for (std::uint32_t i=0;i<std::uint32_t(rows);++i) for (std::uint32_t j=0;j+1<w;++j) { const auto q=i*w+j; for (auto k:{q,q+w,q+1}) m.faces.push_back(k); if (i+1<std::uint32_t(rows)) for (auto k:{q+1,q+w,q+w+1}) m.faces.push_back(k); } return m;
}

/// The same eye as a picture, RGBA in sRGB, for engines that draw it with a plain material: x of Point goes from 0 to side, y from side to 0. iris: linear.
inline std::vector<std::uint8_t> picture(int side, const std::array<double,3>& iris, Pupil kind) {
    std::vector<std::uint8_t> o; o.reserve(std::size_t(side)*std::size_t(side)*4); const auto step=[](double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }; const double R=kind==Pupil::man ? .52 : .80, w=2./side+.012;
    const auto luck=[](int a, int b) { std::uint32_t h=std::uint32_t(a)*374761393u+std::uint32_t(b)*668265263u; h=(h^(h>>13))*1274126177u; return double((h^(h>>16))&1023u)/1023; };
    const auto noise=[&](double x, double y, int around) { const int i=int(std::floor(x)), j=int(std::floor(y)); const double f=x-i, g=y-j, a=f*f*(3-2*f), b=g*g*(3-2*g); const auto at=[&](int p, int q) { return luck(((i+p)%around+around)%around,j+q); }; return (at(0,0)*(1-a)+at(1,0)*a)*(1-b)+(at(0,1)*(1-a)+at(1,1)*a)*b; };
    for (int j=0;j<side;++j) for (int i=0;i<side;++i) {
        const double x=(i+.5)*2/side-1, y=1-(j+.5)*2/side, across=std::hypot(x,y), a=x/R, b=y/R, r=std::hypot(a,b), turn=std::atan2(b,a)/6.283185307179586+.5; double hole=r-(kind==Pupil::man ? .36 : kind==Pupil::bead ? .74 : .40);
        if (kind==Pupil::slit || kind==Pupil::stare) hole=std::fabs(a)-.20*(1-b*b/.80); else if (kind==Pupil::bar) hole=std::hypot(std::max(std::fabs(a)-.42,0.),std::max(std::fabs(b)-.03,0.))-.22;
        const double fibre=.6*noise(turn*64,r*3,64)+.4*noise(turn*160,r*5+9,160), tone=(.42+1.15*fibre*fibre+.25*fibre)*(1-.78*step(.70,1.,r))*(1-.45*(1-step(0,.10,hole)))*(1.45-.45*step(.02,.42,hole)), dark=step(-w,w,hole), white=step(.93-w*.5,1.05+w*.5,r);
        for (int c=0;c<3;++c) { const double pale=kind==Pupil::man ? (c==0 ? .56 : c==1 ? .50 : .46)*(1-.35*step(.75,1.05,across)) : ((c==0 ? .15 : c==1 ? .10 : .07)*.6+iris[std::size_t(c)]*.14)*(1-.5*step(.85,1.05,across)); double v=(.0025+(iris[std::size_t(c)]*tone-.0025)*dark)*(1-white)+pale*white; if (kind==Pupil::facets) v=iris[std::size_t(c)]*(.10+.12*luck(int((x+2)*24),int((y+2)*24)));
            v=std::clamp(v,0.,1.); o.push_back(std::uint8_t(std::lround(255*(v<=.0031308 ? v*12.92 : 1.055*std::pow(v,1/2.4)-.055)))); } o.push_back(255); }
    return o;
}

/// p: a place on the unit eye; v, l: unit, from there to who looks and to the light, along the eye's own axes; iris: linear; kind: Pupil; px: how large a pixel is there, in radii of the eye.
/// color: to be lit as any surface with this normal; rough: of the wet film over it; open: how much of the sky the lids leave.
inline constexpr const char* kGlsl=R"(
struct EyeDot{ vec3 color; vec3 normal; float rough; float open; };
float eyeLuck(vec2 p){ p=fract(p*vec2(.1031,.1130)); p+=dot(p,p.yx+33.33); return fract((p.x+p.y)*p.x*7.13); }
float eyeNoise(vec2 p){ vec2 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(eyeLuck(i),eyeLuck(i+vec2(1.,0.)),f.x),mix(eyeLuck(i+vec2(0.,1.)),eyeLuck(i+vec2(1.,1.)),f.x),f.y); }
EyeDot eyeAt(vec3 p,vec3 v,vec3 l,vec3 iris,float kind,float px){
  EyeDot o; float across=length(p.xy); o.open=1.-.72*smoothstep(.62,1.02,length(p.xy/vec2(.88,.74)))-.22*smoothstep(-.15,.62,p.y); o.rough=clamp(.13+px*.9,.13,.6);
  if(kind>2.5&&kind<3.5){      // a shell-clad one: hundreds of small lenses, dark, with a sheen that moves with the look
    vec2 g=p.xy*11., s=vec2(1.,1.7320508), a=mod(g,s)-s*.5, b=mod(g+s*.5,s)-s*.5, c=dot(a,a)<dot(b,b)?a:b; float k=1.-smoothstep(.2,.9,px*11.), rim=smoothstep(.34,.50,max(abs(c.x),dot(abs(c),vec2(.5,.8660254))))*k;
    float sheen=pow(max(dot(normalize(p+vec3(c*.05*k,0.)),v),0.),3.); o.color=mix(iris*.05+.006,iris*.42,sheen*(1.-.5*rim))*(1.-.6*rim); o.normal=normalize(p+vec3(c*.55*k,0.)); o.rough=max(o.rough,.24); return o; }
  bool stare=kind>6.5; if(stare) kind=1.;
  bool man=kind>4.5&&kind<5.5; float R=man?.52:.80, dome=1.-smoothstep(R*.62,R*1.15,across); o.normal=normalize(vec3(p.xy*(1.+.30*dome),p.z+.02));
  vec3 d=refract(-v,o.normal,.747); d.z=min(d.z,-.22); vec3 s=p*(1.+.07*dome), q=s; for(int i=0;i<2;i++){ float rr=dot(q.xy,q.xy)/(R*R); q=s+d*max((.57+.13*(1.-min(rr,1.))-s.z)/d.z,0.); }
  vec2 e=q.xy/R; float r=length(e), w=px*1.4+.012; vec2 way=e/max(r,1e-3); float hole;
  if(kind>.5&&kind<1.5) hole=abs(e.x)-.20*(1.-e.y*e.y/.80)*(.94+.06*cos(e.y*17.)); else if(kind>1.5&&kind<2.5) hole=length(max(abs(e)-vec2(.42,.03),0.))-.22-.02*sin(e.x*13.); else hole=r-(man?.36:kind>5.5?.60:kind>3.5?.74:.40);
  float near=1.-smoothstep(.02,.16,px), ray=eyeNoise(way*15.+r*vec2(1.3,.9)), fine=eyeNoise(way*41.+r*vec2(2.1,-1.7)), knot=eyeNoise(e*9.+7.), scaly=kind>.5&&kind<1.5?1.:0.;
  float fibre=mix(.5,mix(ray*.6+fine*.4,knot*.45+ray*.35+fine*.2,scaly*.6),near);
  vec3 warm=mix(iris,vec3(dot(iris,vec3(.5,.45,.1)))*vec3(1.5,1.05,.42),.35), c=mix(warm*1.45,iris,smoothstep(.02,.42,hole+.16*(ray-.5)*near)); c*=.42+1.15*fibre*fibre+.25*fibre; c*=1.-.35*smoothstep(.55,.75,knot)*near;
  c*=1.-.78*smoothstep(.70,1.0,r); c*=1.-.45*(1.-smoothstep(0.,.10,hole));      // a dark ring at the rim, a fine one round the pupil
  if(stare){      // cords and pits of the iris, a pale collar round the pupil, dusk towards the rim
    float cord=eyeNoise(way*23.+r*vec2(3.1,-2.3)), pit=smoothstep(.60,.78,eyeNoise(vec2(atan(e.y,e.x)*5.1+17.,r*6.5)))*smoothstep(.30,.50,r)*smoothstep(1.,.8,r), collar=exp(-pow((hole-.16-.05*(ray-.5))/.045,2.));
    c*=mix(1.,.45+1.1*cord*cord,near*.9)*(1.-.62*pit*near)*(1.+.55*collar)*mix(1.10,.30,smoothstep(.30,.98,r)); c=mix(c,c*vec3(1.25,.62,.30),smoothstep(.42,.95,r)*.75); hole+=(fine-.5)*.035*near; }
  c*=clamp(1.-1.1*dot(e,l.xy)*max(l.z,.0)+.15,.45,2.1);      // the cornea gathers light on the far side of the bowl
  c=mix(vec3(.0025),c,smoothstep(-w,w,hole));
  float vein=smoothstep(.62,.80,eyeNoise(p.xy*vec2(9.,21.)+eyeNoise(p.xy*13.)*1.5))*near; vec3 white=mix(vec3(.15,.10,.070),iris*.35,.4)*(1.-.5*smoothstep(.85,1.05,across)); if(man) white=vec3(.56,.50,.46)*(1.-.35*smoothstep(.75,1.05,across)); white=mix(white,vec3(.16,.030,.022),vein*(man?.16:.5)*(man?smoothstep(.55,.95,across):1.));
  if(stare){ vec2 g=p.xy*7.; float t=abs(eyeNoise(g+eyeNoise(g*1.7)*1.3)-.5), u=abs(eyeNoise(g*2.3+9.)-.5); o.open=max(o.open,.45); white=mix(vec3(.46,.27,.19),vec3(.34,.030,.022),clamp(smoothstep(.050,.012,t)+.6*smoothstep(.045,.010,u),0.,1.)*near)*(1.-.45*smoothstep(.85,1.05,across)); }
  o.color=mix(c,white,smoothstep(.93-w*.5,1.05+w*.5,r)); return o; }
// The flesh of a mouth: q: the place in lumps (a jaw is some 22 long); tongue: 0 or 1. x: to multiply the colour by, y: height of the skin in lumps, for the normal, z: rough, under spittle.
vec3 fleshAt(vec3 q,float tongue){ float knot=eyeNoise(q.xz*.55+q.y*.37)+.5*eyeNoise(q.zy*1.7+q.x); return vec3(.72+.38*knot,(tongue>.5?eyeNoise(q.xz*2.6)*.7:knot*.5)*.28,.30+.15*knot); }
)";

} // namespace aiverse::genesis::creature::eye
