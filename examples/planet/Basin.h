// A bowl among torn rocks on a dry invented planet, with a town's floor in it: a ring of crags that is nowhere a circle, one way out, sand blown against the
// outside until the last rocks stand alone in it. Asked for by `basin` among the numbers of a planet: [latitude, longitude, turn, seed].
// The plan of the town that stands there is in the same metres: x and y from the middle, turned by `turn`. docs/film-planets.md
#pragma once

#include "Ground.h"

namespace genesis::planet {

class Basin final : public Surface {
public:
    static constexpr double kFloor=1750, kReach=7200, kGate=-.52, kStreet=95;      // metres: mean radius of the floor, beyond which nothing changes; the way out: its direction, half its width
    struct Form { double h=0, rock=0, floor=0, dust=0; };                         // height; share of bare rock, of the floor, of loose fall at the foot
    Basin(std::unique_ptr<Surface> land, const Ground& ground, double lat, double lon, double turn, std::uint32_t seed) : land_(std::move(land)), ground_(ground), R_(land_->radius()), seed_(seed%100003u), at_(direction(lat,lon)) {
        const Vec e=normalize(cross({0,1,0},at_)), n=cross(at_,e); east_=e*std::cos(turn)+n*std::sin(turn); north_=n*std::cos(turn)-e*std::sin(turn);
        double sum=0; for (int i=0;i<24;++i) sum+=land_->height(place(1500*std::cos(i*kPi/12),1500*std::sin(i*kPi/12)),200); base_=std::floor(sum/24);
    }
    const Surface* under() const override { return land_.get(); }
    double radius() const override { return R_; }
    double warmth(Vec d) const override { return land_->warmth(d); }
    double sea() const override { return land_->sea(); }
    double height(Vec direction, double step) const override { const Vec d=normalize(direction); return form(d,step,land_->height(d,step)).h; }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override { land_->heights(d,step,h); for (std::size_t i=0;i<8;++i) h[i]=form(d[i],step,h[i]).h; }
    /// No sea of sand under the rocks and the floor.
    bool drowned(const Vec* d, int n, double* share) const override {
        const bool any=land_->drowned(d,n,share); if (any) for (int i=0;i<n;++i) { const auto p=plan(d[i]); share[i]*=ramp(3300,5200,std::hypot(p[0],p[1])); } return any;
    }
    void fill(const Tile& tile, int n, double* height, Cover* cover) const override {
        land_->fill(tile,n,height,cover); const double step=tile.side(R_)/n; if (step>kCoarse) return;
        const Vec mid=tile.at(.5,.5); if (length(at_-mid)>length(tile.at(0,0)-mid)*1.2+kReach/R_) return;
        const int w=n+3; std::vector<Form> all(std::size_t(w*w)); for (int j=0;j<w;++j) for (int i=0;i<w;++i) { double& h=height[j*w+i]; h=(all[std::size_t(j*w+i)]=form(tile.at(double(i-1)/n,double(j-1)/n),step,h)).h; }
        if (cover) for (int j=0;j<w;++j) for (int i=0;i<w;++i) { const int a=std::clamp(i,1,w-2), b=std::clamp(j,1,w-2); const double* q=height+b*w+a;
            paint(all[std::size_t(j*w+i)],plan(tile.at(double(i-1)/n,double(j-1)/n)),std::hypot(q[1]-q[-1],q[w]-q[-w])/(2*step),step,cover[j*w+i]); }
    }
    Vec place(double x, double y) const { return normalize(at_+east_*(x/R_)+north_*(y/R_)); }
    std::array<double,2> plan(Vec d) const { if (dot(d,at_)<.9) return {1e9,1e9}; const Vec q=d*(1/dot(d,at_))-at_; return {dot(q,east_)*R_,dot(q,north_)*R_}; }
    /// Height of the floor over the radius: what is built there stands on it.
    double base() const { return base_; }
    /// The floor over that height, metres at a place of the plan: a hill under the stronghold, long slopes down to the way out. The town counts its houses' feet from it (world/ShellTown.h).
    static constexpr double kHillX=-560, kHillY=330;
    /// A yard cut into the foot of the rocks, before the way in to the settlement under them (world/Cistern.h): its direction, where its floor ends, half its width.
    static constexpr double kYard=1.18, kYardEnd=1428, kYardHalf=9;
    static std::array<double,2> yard() { return {kYardEnd*std::cos(kYard),kYardEnd*std::sin(kYard)}; }
    static double lie(double x, double y) { const double q=std::hypot(x-kHillX,y-kHillY)/470; return 24*std::exp(-q*q)+2.2*std::sin(x/310+.4)*std::cos(y/270); }

private:
    static constexpr double kCoarse=1500;
    std::unique_ptr<Surface> land_; const Ground& ground_; double R_, base_=0; std::uint32_t seed_; Vec at_, east_, north_;

    static double ramp(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    static double mix(double a, double b, double t) { return a+(b-a)*t; }
    static std::uint32_t hash(int x, int y, std::uint32_t s) { std::uint32_t h=s*0x9E3779B1u^std::uint32_t(x)*0x85EBCA77u; h^=h>>15; h=(h^std::uint32_t(y))*0xC2B2AE3Du; h^=h>>13; h*=0x27D4EB2Fu; return h^h>>16; }
    /// Noise of one size, about -1..1.
    double wave(double x, double y, double l, std::uint32_t k) const {
        const std::uint32_t s=seed_+k*131u; const double a=double(s%89u)*.0706, c=std::cos(a), q=std::sin(a), was=x; x=(was*c-y*q)/l+.37; y=(was*q+y*c)/l+.71;
        const double fx=std::floor(x), fy=std::floor(y), u=x-fx, w=y-fy;
        const auto corner=[&](int i, int j) { const std::uint32_t h=hash(int(fx)+i,int(fy)+j,s); return ((h&0xffffu)/32767.5-1)*(u-i)+((h>>16)/32767.5-1)*(w-j); };
        const auto fade=[](double t) { return t*t*t*(t*(t*6-15)+10); };
        return mix(mix(corner(0,0),corner(1,0),fade(u)),mix(corner(0,1),corner(1,1),fade(u)),fade(w))*1.5;
    }
    static double seen(double l, double step) { return ramp(1.9,3.6,l/step); }
    /// The nearest block of a field of broken rock: its height 0..1 and how far its joint is, 0 in the joint.
    std::array<double,2> block(double x, double y, double l, std::uint32_t k) const {
        const std::uint32_t s=seed_+k*577u; x/=l; y/=l; const int a=int(std::floor(x)), b=int(std::floor(y)); double one=9, two=9, own=0;
        for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i) { const std::uint32_t h=hash(a+i,b+j,s); const double d=std::hypot(a+i+(h&0xffffu)/65536.-x,b+j+(h>>16)/65536.-y); if (d<one) { two=one; one=d; own=(hash(a+i,b+j,s+9)&0xffffu)/65535.; } else two=std::min(two,d); }
        return {own,two-one};
    }

    Form form(Vec d, double step, double land) const {
        Form o; o.h=land; if (step>kCoarse) return o; const auto p=plan(d); const double x=p[0], y=p[1], r=std::hypot(x,y); if (r>kReach) return o;
        // Bent before anything is measured: capes and bays, no arc of a circle anywhere.
        const double wx=x+430*wave(x,y,2600,1)+170*wave(x,y,900,2)+60*wave(x,y,310,3)*seen(310,step), wy=y+430*wave(x,y,2600,4)+170*wave(x,y,900,5)+60*wave(x,y,310,6)*seen(310,step), rr=std::hypot(wx*.93,wy*1.06);
        const double in=rr-kFloor*(1+.30*wave(x,y,2100,17)+.05*wave(x,y,520,18)), big=.5+.5*wave(x,y,1500,7), lone=wave(x,y,820,8);
        // Towers: blocks of three sizes with joints between them, higher where the ring is broad.
        const auto a=block(wx,wy,620,1), b=block(wx+40*wave(x,y,120,9)*seen(120,step),wy,230,2), c=block(wx,wy,74,3);
        const double wide=760+520*big, rib=std::fabs(wave(x,y,270,19)), wall=ramp(-10,170+520*ramp(.05,.45,rib),in+90*(.3-rib))*(1-ramp(wide*.55,wide*1.9,in)), crest=360+430*big+380*a[0]*a[0];
        double tall=crest*wall*(.50+.50*ramp(0,.32,a[1]))*mix(1,.62+.38*b[0]*ramp(0,.22,b[1])+.22*b[0],seen(230,step))+seen(74,step)*wall*46*(c[0]*ramp(0,.2,c[1])-.35);
        // Farther out single rocks stand in the sand, fewer and lower.
        const double far=ramp(wide*.7,wide*1.4,in)*(1-ramp(2300,4300,in)), stack=far*ramp(.22,.46,lone+.35*a[0]*ramp(0,.25,a[1])-.18*ramp(800,3800,in));
        tall=std::max(tall,stack*(90+330*b[0])*(.55+.45*ramp(0,.2,b[1])));
        // The way out: a winding cleft whose floor is the floor of the bowl.
        const double gx=std::cos(kGate), gy=std::sin(kGate), along=x*gx+y*gy, off=std::fabs(y*gx-x*gy+120*std::sin(along/520.)*ramp(1200,2200,along)+26*wave(x,y,340,10)), cleft=along>0 ? 1-ramp(kStreet,kStreet+110,off) : 0;
        // Beds: the rock steps back at every seam between them, wide steps and narrow ones, no two alike along a wall.
        const auto steps=[&](double t, double l, double sharp) { const double q=t/l, i=std::floor(q); return l*(i+ramp(.5-sharp,.5+sharp,q-i)); }; const double lean=26*wave(x,y,700,23)+7*wave(x,y,130,24)*seen(130,step), g=ramp(20,90,tall);
        tall=mix(tall,steps(tall+lean,58,.22)-lean,g*seen(60,step)*(.45+.35*wave(x,y,400,25))); tall=mix(tall,steps(tall+lean*.6,17,.24)-lean*.6,g*seen(18,step)*(.55+.35*wave(x,y,210,26))); tall-=g*seen(60,step)*16*std::pow(1-std::min(std::fabs(wave(x,y,95,27))*3.2,1.),3);
        const double yu=x*std::cos(kYard)+y*std::sin(kYard), yv=std::fabs(y*std::cos(kYard)-x*std::sin(kYard)+1.6*wave(x,y,37,28)), yard=(1-ramp(kYardHalf,kYardHalf+7,yv))*ramp(kYardEnd-190,kYardEnd-130,yu)*(1-ramp(kYardEnd,kYardEnd+10,yu));
        tall=std::max(0.,tall)*(1-cleft)*(1-yard);
        const double inside=1-ramp(500,2900,in), floor=base_+lie(x,y), level=mix(land,floor,std::max({inside,yard,cleft*(1-ramp(3600,5600,along))}));
        // Broken rock lies at the foot, sand is blown up against the outer side.
        const double foot=ramp(-240,30,in)*(1-ramp(30,220,in))*(1-cleft), fall=foot*(22+16*wave(x,y,190,13)*seen(190,step))*(1-yard), drift=70*ramp(wide*.7,wide*1.5,in)*(1-ramp(wide*1.5,wide*1.5+1700,in))*(1-cleft)*(1-ramp(20,120,tall));
        const double rough=ramp(15,120,tall)*(7*std::fabs(wave(x,y,38,14))*seen(38,step)+2.6*std::fabs(wave(x,y,12,15))*seen(12,step)+.8*wave(x,y,4,16)*seen(4,step));
        o.h=std::floor((level+tall+fall+drift-rough)*1048576+.5)/1048576; o.rock=ramp(4,40,tall); o.floor=std::max({inside*(1-ramp(-60,60,in)),cleft,yard})*(1-o.rock); o.dust=foot*(1-o.rock)*(1-yard); return o;
    }
    void paint(const Form& f, std::array<double,2> p, double slope, double step, Cover& o) const {
        if (f.rock+f.floor+f.dust<.01) return; const double x=p[0], y=p[1]; const Look& l=ground_.planet();
        const double bed=(f.h+14*wave(x,y,700,20)+.05*x)/19, i=std::floor(bed), t=ramp(.7,1,bed-i), tone=mix((hash(int(i),3,seed_)&255u)/255.,(hash(int(i)+1,3,seed_)&255u)/255.,t)-.5, spot=.5*wave(x,y,160,21)*seen(160,step)+.4*wave(x,y,1300,22);
        const double bare=f.rock*mix(.35,1,ramp(.3,.9,slope*(1+.5*ramp(20,300,step)))), pale=std::exp(.42*tone+.22*spot), rock[3]{.300*pale,.170*pale*(1-.12*tone),.092*pale*(1-.25*tone)}, dirt[3]{.40,.262,.142}, sand[3]{l.sand.r,l.sand.g,l.sand.b};
        for (int k=0;k<3;++k) { const double was=o.color[k]/255.; double q=mix(was*was,sand[k]*(.88+.12*spot),f.rock); q=mix(q,dirt[k]*(1+.16*spot),std::max(f.floor*.85,f.dust*.8)); q=mix(q,rock[k],bare); o.color[k]=std::uint8_t(std::sqrt(std::clamp(q,.002,1.))*255+.5); }
        const double stone=std::max(bare,.35*f.dust), soil=(1-stone)*f.floor*.6; o.rock=std::uint8_t(stone*255); o.soil=std::uint8_t(soil*255); o.sand=std::uint8_t((1-stone-soil)*255); if (f.floor>.5) o.clear=1;
    }
};
inline const Basin* basinOf(const Surface* s) { for (;s;s=s->under()) if (const auto* o=dynamic_cast<const Basin*>(s)) return o; return nullptr; }

} // namespace genesis::planet
