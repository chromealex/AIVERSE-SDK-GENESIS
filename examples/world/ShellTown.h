#pragma once
// The forms of our town in the bowl of Arrakis (docs/film-planets.md), counted from numbers: houses shaped by the wind like barchans, a steep front in their lee,
// a stronghold of three such shells one inside the other, gardens in trenches under cloth, stands for flying craft. The shapes, the plan and the names are our own.
#include "CampForm.h"

namespace genesis::world::shelltown {
using camp::Colour; using camp::Mesh; using camp::V;
inline constexpr Colour kPlaster{.50,.36,.215,.12}, kPale{.60,.46,.30,.12}, kRust{.38,.21,.115,.12}, kDark{.035,.028,.022,.2}, kShade{.42,.20,.09,.1}, kIndigo{.075,.10,.16,.1}, kLeaf{.075,.13,.040,.15}, kStone{.29,.26,.23,.2}, kWarm{1,.74,.42,.8};

/// One shell: wide across x, its back to the wind along -y, horns forward. Metres. thick: how far its back runs out behind the crest.
/// skew: how far to one side its crest is highest, as a barchan has one longer horn.
struct Shell { double half=12, high=9, thick=14, horn=9, skew=.22; };
struct Front { V at, across, out; };      // a place on its front, which way the front runs there and which way it looks
inline double crest(const Shell& s, double u) { const double w=u-s.skew*(1-u*u); return s.high*std::pow(std::max(1-w*w,0.),.62); }
inline Front front(const Shell& s, double u, double z) {      // u -1..1 from horn to horn; it leans a little over the yard
    const V a{u*s.half,s.horn*u*u+.06*z,z}, d=camp::unit({s.half,2*s.horn*u,0}); return {a,d,{-d.y,d.x,0}};
}
inline void shell(Mesh& m, const Shell& s, Colour back, Colour face, V at={}, int nu=36) {
    constexpr int nv=9; const auto P=[&](int i, int j) {      // over the back from the toe to the crest
        const double u=-1+2.*i/nu, h=crest(s,u), t=double(j)/nv, y0=s.horn*u*u-s.thick*std::pow(std::max(1-u*u,0.),.5), y1=s.horn*u*u+.06*h; return at+V{u*s.half,y0+(y1-y0)*t,h*(t<1 ? std::sin(t*1.5708)*(.55+.45*t) : 1)-.0}; };
    std::vector<std::uint32_t> id(std::size_t((nu+1)*(nv+1)));
    for (int i=0;i<=nu;++i) for (int j=0;j<=nv;++j) { const auto q=[&](int a, int b) { return P(std::clamp(a,0,nu),std::clamp(b,0,nv)); }; V n=camp::cross(q(i+1,j)-q(i-1,j),q(i,j+1)-q(i,j-1)); n=camp::dot(n,n)>1e-9 ? camp::unit(n) : V{0,0,1}; if (n.z<0) n=n*-1.;
        id[std::size_t(i*(nv+1)+j)]=m.point(P(i,j),n,back,camp::kPlaster,i*2*s.half/nu,j*s.thick/nv); }
    for (int i=0;i<nu;++i) for (int j=0;j<nv;++j) { const auto a=std::size_t(i*(nv+1)+j); m.face(id[a],id[a+nv+1],id[a+nv+2],id[a+1]); }
    for (int i=0;i<nu;++i) { const double u0=-1+2.*i/nu, u1=-1+2.*(i+1)/nu, h0=crest(s,u0), h1=crest(s,u1); m.quad(at+front(s,u1,0).at,at+front(s,u0,0).at,at+front(s,u0,h0).at,at+front(s,u1,h1).at,face,camp::kPlaster); }
}
/// An opening with a pointed head, a lit or a dark pane set back behind a raised frame.
inline void arch(Mesh& m, const Front& f, V at, double half, double high, Colour frame, bool lit) {
    const V up{0,0,1}, o=at+f.at, side=f.across*-1.; constexpr int n=10; std::vector<V> line; for (int i=0;i<=n;++i) { const double t=double(i)/n*2-1, z=high*(.62+.38*(1-std::pow(std::fabs(t),1.6))); line.push_back(side*(t*half)+up*z); } const auto in=[&](V p, double k, double out) { return o+p*k+f.out*out; };
    const auto pane=[&](V a, V b, V c, V d) { m.quad(a,b,c,d,lit ? kWarm : kDark,lit ? camp::kGlass : camp::kPlaster); };
    for (int i=0;i<n;++i) { const V a=line[std::size_t(i)], b=line[std::size_t(i+1)], a0{a.x,a.y,0}, b0{b.x,b.y,0}; pane(in(a0,1,.05),in(b0,1,.05),in(b,1,.05),in(a,1,.05)); m.quad(in(a,1,.32),in(b,1,.32),in(b,1.16,.32),in(a,1.16,.32),frame,camp::kPlaster); m.quad(in(a,1,.05),in(b,1,.05),in(b,1,.32),in(a,1,.32),frame,camp::kPlaster); m.quad(in(a,1.16,.32),in(b,1.16,.32),in(b,1.16,0),in(a,1.16,0),frame,camp::kPlaster); }
    for (int g=-1;g<=1;g+=2) m.block(o+side*(g*half*1.08)+f.out*.12+up*(high*.31),{std::max(half*.08,.06),.2,high*.31},frame,camp::kPlaster,f.across,f.out);
}
/// Cloth on two poles before a front.
inline void awning(Mesh& m, const Front& f, V at, double half, double reach, double high, Colour cloth) {
    const V o=at+f.at, s=f.across, up{0,0,1}; constexpr int n=8; const auto P=[&](int i, int j) { const double t=double(i)/n*2-1, d=double(j)/4; return o+s*(t*half)+f.out*(.1+reach*d)+up*(high-1.0*d-.35*std::sin(d*3.1416)*(1-.5*t*t)); };
    for (int i=0;i<n;++i) for (int j=0;j<4;++j) m.quad(P(i+1,j),P(i,j),P(i,j+1),P(i+1,j+1),cloth,camp::kCloth);
    for (int g=-1;g<=1;g+=2) m.turned(P(g>0 ? n : 0,4)*1.+V{0,0,-(high-1.0)-.02},{0,0,1},{{.05,0},{.05,high-1.0}},6,kStone,camp::kPaint);
}
/// Steps that climb the back of a house to its crest.
inline void stairs(Mesh& m, const Shell& s, double u) {
    const double h=crest(s,u), y0=s.horn*u*u-s.thick*std::sqrt(std::max(1-u*u,0.)), y1=s.horn*u*u; const int n=std::max(4,int(h/.45));
    for (int i=0;i<n;++i) { const double t=(i+.5)/n, z=h*std::sin(t*1.5708)*(.55+.45*t); m.block({u*s.half,y0+(y1-y0)*t,z*.5+.08},{.8,(y1-y0)/n*.5,z*.5+.12},kPale,camp::kPlaster); }
}

enum Kind { kSmall, kLong, kTall, kPair, kFort, kGarden, kPad, kCanvas, kPost, kKinds };
inline Mesh house(Shell s, Colour back, Colour face, int doors, int rows, Colour cloth, double stair) {
    Mesh m; shell(m,s,back,face); for (int d=0;d<doors;++d) { const double u=(d+.5)/doors*1.1-.55; arch(m,front(s,u,0),{},1.05,2.9,kPale,false); }
    for (int r=0;r<rows;++r) { const double z=4.1+r*3.1; const int n=std::max(2,int(s.half/2.6)-r); for (int i=0;i<n;++i) { const double u=((i+.5)/n-.5)*1.5; if (z+2>crest(s,u)) continue; auto f=front(s,u,z); arch(m,f,{},.42,1.25,kPale,(i+r)%3==1); } }
    awning(m,front(s,.12,0),{},s.half*.42,3.4,3.7,cloth); stairs(m,s,stair); return m;
}
inline Mesh fort() {
    Mesh m; const Shell s[3]{{55,55,62,58,.30},{41,35,34,40,-.26},{25,19,20,24,.24}}; const V at[3]{{0,0,0},{7,30,0},{-3,58,0}}; const Colour back[3]{kPlaster,kPale,kRust};
    for (int k=0;k<3;++k) { shell(m,s[k],back[k],k==1 ? kPlaster : kPale,at[k],72);
        for (int r=0;r<(k==0 ? 9 : k==1 ? 6 : 3);++r) { const double z=(k==0 ? 14 : k==1 ? 9 : 7.5)+r*4.3; const int n=int(s[k].half/2.7); for (int i=0;i<n;++i) { const double u=((i+.5)/n-.5)*1.72; if (z+3.2>crest(s[k],u) || (r+i)%4==3) continue; arch(m,front(s[k],u,z),at[k],.55,2.1,kPlaster,(i*5+r*3+k)%7<2); } } }
    // Ribs on the great back, for the wind to break on; the gate of the yard.
    for (int i=-4;i<=4;++i) { const double u=i*.19, h=crest(s[0],u); for (int j=0;j<12;++j) { const double t=(j+.5)/12, y0=s[0].horn*u*u-s[0].thick*std::sqrt(1-u*u), y=y0+(s[0].horn*u*u-y0)*t; m.block({u*s[0].half,y,h*std::sin(t*1.5708)*(.55+.45*t)+.2},{.7,2.1,1.1},kPale,camp::kPlaster); } }
    arch(m,front(s[2],0,0),at[2],3.6,9.5,kPale,false); for (double u:{-.62,.62}) arch(m,front(s[1],u,0),at[1],1.8,5,kPale,false); return m;
}
inline Mesh garden() {
    Mesh m; for (int g=-1;g<=1;g+=2) { m.block({0,g*3.2,.35},{30,.35,.5},kPale,camp::kPlaster); } m.block({0,0,.05},{29.6,2.8,.12},{.10,.065,.04,.1},camp::kPlaster);
    for (int i=0;i<44;++i) for (int r=-1;r<=1;++r) { const double x=-28.7+i*1.33+.3*std::sin(i*7.1+r), q=.38+.16*std::sin(i*3.7+r*5); m.turned({x,r*1.55,.1},{.1*std::sin(i),.1*std::cos(i*2.),1},{{.02,0},{q,q*.8},{q*.8,q*1.7},{.03,q*2.5}},6,kLeaf,camp::kPlaster); }
    for (int i=0;i<6;++i) { const double x=-25+i*10; for (int g=-1;g<=1;g+=2) m.turned({x,g*3.2,.5},{0,0,1},{{.06,0},{.06,2.6}},6,kStone,camp::kPaint); if (i<5 && i!=2) { for (int j=0;j<6;++j) { const auto P=[&](double a, double b) { return V{x+a*10,-3.2+b*6.4,3.1-.7*std::sin(a*3.1416)*std::sin(b*3.1416)}; }; for (int k=0;k<6;++k) m.quad(P(j/6.,k/6.),P((j+1)/6.,k/6.),P((j+1)/6.,(k+1)/6.),P(j/6.,(k+1)/6.),i%2 ? kPale : kShade,camp::kCloth); } } }
    return m;
}
inline Mesh pad() {
    Mesh m; const double r=.7071; m.block({0,0,.7},{19,19,.75},kStone,camp::kPlaster,{r,r,0},{-r,r,0},.25); m.block({0,0,1.5},{15.5,15.5,.08},{.36,.31,.26,.2},camp::kPlaster,{r,r,0},{-r,r,0}); m.block({0,0,1.6},{5,5,.04},kIndigo,camp::kPaint,{r,r,0},{-r,r,0});
    for (int i=0;i<4;++i) { const double a=i*1.5708; m.turned({25.*std::cos(a),25.*std::sin(a),1.45},{0,0,1},{{.18,0},{.12,1.1}},8,kStone,camp::kPaint); m.block({25.*std::cos(a),25.*std::sin(a),2.65},{.16,.16,.14},kWarm,camp::kLamp); } return m;
}
/// A sail over a street, and a post with a lamp.
inline Mesh canvas() { Mesh m; const auto P=[](double a, double b) { return V{-5+a*10,-4+b*8,5.2-1.1*std::sin(a*3.1416)*std::sin(b*3.1416)+.8*(a-.5)*(b-.5)*4}; }; for (int i=0;i<8;++i) for (int j=0;j<8;++j) m.quad(P(i/8.,j/8.),P((i+1)/8.,j/8.),P((i+1)/8.,(j+1)/8.),P(i/8.,(j+1)/8.),kShade,camp::kCloth); for (int i=0;i<4;++i) { const V p=P(i&1,i>>1); m.turned({p.x,p.y,-.02},{0,0,1},{{.09,0},{.07,p.z+.1}},7,kStone,camp::kPaint); } return m; }
inline Mesh post() { Mesh m; m.turned({0,0,-.02},{0,0,1},{{.16,0},{.09,.5},{.07,4.2}},8,kStone,camp::kPaint); m.block({0,0,4.4},{.2,.2,.24},kWarm,camp::kLamp); return m; }
inline Mesh form(int k) {
    switch (k) {
        case kSmall: return house({8,6.5,9,6,.28},kPlaster,kPale,1,1,kShade,-.3);
        case kLong: return house({17,9,12,9,-.25},kPale,kPlaster,3,1,kIndigo,.45);
        case kTall: return house({12,14.5,14,9,.20},kPlaster,kPale,2,3,kShade,-.5);
        case kPair: { Mesh a=house({11,8.5,11,8},kRust,kPlaster,2,1,kIndigo,.4), b=house({7,11,8,5,-.2},kPlaster,kPale,1,2,kShade,-.35); const auto n=std::uint32_t(a.points.size()); for (auto p:b.points) { p.x+=13; p.y-=4; a.points.push_back(p); } for (auto i:b.index) a.index.push_back(i+n); a.high.x=std::max(a.high.x,b.high.x+13); a.low.y=std::min(a.low.y,b.low.y-4); a.high.z=std::max(a.high.z,b.high.z); return a; }
        case kFort: return fort(); case kGarden: return garden(); case kPad: return pad(); case kCanvas: return canvas(); default: return post(); }
}

inline constexpr double kFortX=-560, kFortY=330;
/// Metres and degrees from the middle of the bowl, in the axes of planet/Basin.h: houses in arcs round the stronghold with their backs to it and to the wind,
/// one street from its yard to the way out, gardens to the north, stands to the east.
inline std::vector<camp::Stand> plan(double turn) {
    std::vector<camp::Stand> o; const double t=turn*planet::kPi/180, c=std::cos(t), s=std::sin(t); const auto put=[&](int k, double x, double y, double a, bool lies=false) { o.push_back({camp::Kind(k),x*c-y*s,x*s+y*c,a+turn,lies}); };
    const auto part=[](int a, int b) { std::uint32_t h=std::uint32_t(a)*0x9E3779B1u^std::uint32_t(b)*0x85EBCA77u; h^=h>>15; h*=0xC2B2AE3Du; h^=h>>13; h*=0x27D4EB2Fu; h^=h>>16; return (h&0xffffff)/16777216.; };
    const double way=-.55, face=way*180/planet::kPi-90; put(kFort,kFortX,kFortY,face);
    int row=0; for (double r=205;r<930;r+=31,++row) { double a=way-1.02+.06*part(row,1); int i=0; while (a<way+.94) { const double pick=part(row,i+7); const int k=pick<.42 ? kSmall : pick<.64 ? kLong : pick<.82 ? kPair : kTall; const double wide=k==kSmall ? 17 : k==kLong ? 35 : k==kPair ? 33 : 25, at=a+wide*.5/r, R=r+7*(part(row,i+90)-.5);
        const double off=(at-way)*R, x=kFortX+R*std::cos(at), y=kFortY+R*std::sin(at); const bool street=std::fabs(off)<13+wide*.5, open=part(row/3,int(at*7+50))<.07 || r>620+330*part(7,int(at*5+50)); if (!street && !open) put(k,x-(k==kPair ? 5*std::sin(-at) : 0),y-(k==kPair ? 5*std::cos(at) : 0),at*180/planet::kPi-90+11*(part(row,i+40)-.5)); a+=(wide+1.5+4*part(row,i+60))/r; ++i; } }
    for (double r=150;r<1500;r+=46) for (int g=-1;g<=1;g+=2) put(kPost,kFortX+r*std::cos(way)-g*11*std::sin(way),kFortY+r*std::sin(way)+g*11*std::cos(way),0);
    for (int i=0;i<7;++i) put(kCanvas,kFortX+(215+i*115)*std::cos(way),kFortY+(215+i*115)*std::sin(way),way*180/planet::kPi);
    for (int j=0;j<5;++j) for (int i=0;i<3;++i) put(kGarden,-40+i*66+j*17,640+j*22+6*std::sin(i*1.3),-7+4*i,false);
    put(kPad,760,170,20); put(kPad,835,95,20); put(kPad,735,60,20); return o;
}
} // namespace genesis::world::shelltown
