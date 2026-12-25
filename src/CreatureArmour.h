#pragma once
// What a body grows against those who hunt it: a house of bone over the whole back (Genome::shell) and stiff hairs (Genome::quills).
// Creature.h calls armour() once, among the other ornaments, and hidden() to keep folds of the skin under a shell from coming through it;
// CreatureSkin.h asks plate() for the horn plates, so that the shape and the picture have the same ones.
// Far away it costs nothing of its own: quills are locks to the coarser copies (fewer and broader), shrubs are gone, moss is in the picture.
#include <vector>

namespace aiverse::genesis::creature {

/// The shell in its own measure: an oval seen from above, a vault over it. x to the side, z forward, metres.
struct Shell {
    double L=1, W=1, high=.4, rim=0, mid=0; int form=1, plates=4;
    explicit Shell(const Genome& g) : L(g.trunk*.66), W(g.wide*.66), high(g.wide*1.28*g.shellHigh), rim(g.hip+g.deep*.05), mid(g.trunk*.06), form(g.shell), plates(std::max(3,g.scutes)) {}
    static constexpr double kRound=2.35;
    static double round(double u, double v) { return std::pow(std::pow(std::fabs(u),kRound)+std::pow(std::fabs(v),kRound),1/kRound); }      // 1 on the edge
    static double half(double v) { return std::pow(std::max(0.,1-std::pow(std::fabs(v),kRound)),1/kRound); }      // how wide it is there, share of W
    struct Plate { double edge=0, u=0, v=0; int id=0; };      // edge: 0 in the groove, 1 in the middle; u, v: where that middle is
    /// Those down the middle, those of the sides half a plate on, and small ones round the edge.
    Plate plate(double u, double v) const {
        Plate p; const double r=round(u,v), kEdge=.87; if (r>kEdge) { const int n=plates*4+6; const double t=(std::atan2(u,v)/(2*kPi)+.5)*n, f=t-std::floor(t); p.id=200+int(t)%n; const double a=(std::floor(t)+.5)/n*2*kPi-kPi, k=.94/std::max(round(std::sin(a),std::cos(a)),1e-6); p.u=std::sin(a)*k; p.v=std::cos(a)*k; p.edge=std::min({2*f,2*(1-f),(r-kEdge)/.05}); return p; }
        const double s=u/std::max(half(v),.05), side=std::fabs(s), mid=.31, y=(v/kEdge+1)/2; const bool middle=side<mid; const int n=middle ? plates : plates-1; const double t=std::clamp(middle ? y*n : (y-.08)/.84*n,0.,n-1e-6), f=t-std::floor(t); const int i=int(t);
        p.id=i+(middle ? 0 : u>0 ? 50 : 100); p.v=((middle ? (i+.5)/n : .08+.84*(i+.5)/n)*2-1)*kEdge; p.u=middle ? 0 : (u>0 ? 1 : -1)*half(p.v)*.58;
        p.edge=std::min({2*f,2*(1-f),middle ? (mid-side)/mid : (side-mid)/.24,(kEdge-r)/.13,1.}); if (!middle && i==0) p.edge=std::min({2*(1-f),(side-mid)/.24,(kEdge-r)/.13,1.}); if (!middle && i==n-1) p.edge=std::min({2*f,(side-mid)/.24,(kEdge-r)/.13,1.}); p.edge=std::max(p.edge,0.); return p; }
    /// How high it stands over its rim; with the hump of every plate, or the keels.
    double top(double u, double v) const {
        const double r=std::min(round(u,v),1.), vault=std::pow(std::max(0.,1-std::pow(r,2.7)),form==2 ? .40 : .56); double y=high*vault; const Plate p=plate(u,v); const double in=smooth(1.,.80,r);
        y+=W*(form==1 ? .055 : form==2 ? .030 : form==3 ? .035 : .070)*smooth(0,.8,p.edge)*(.35+.65*in);
        if (form==3) for (double k:{0.,.50,-.50}) y+=W*.13*std::max(0.,1-std::fabs(u/std::max(half(v),.2)-k)/.13)*in*(.75+.25*std::cos(v*kPi*plates));
        if (r>.90) y+=W*.05*smooth(.90,1.,r)*(form==2 ? 1.5 : 1.); return y; }
};

namespace detail {
/// How far a place of the skin lies under the shell, 0..1.
inline double sheltered(const Genome& g, V x) { const Shell h(g); const double r=Shell::round(x.x/h.W,(x.z-h.mid)/h.L); return r<1 && x.y>h.rim-g.deep*.02 ? smooth(1.,.93,r) : 0; }

template<class M> void house(M& m) {
    const Genome& g=m.g; const Shell h(g); const int n=44, k=30; Thin t; t.what=3; const int on=m.spine.size()>1 ? m.spine[1] : m.spine[0], own=m.bone("shell",m.body.bones[std::size_t(on)].at,on); const auto& trunk=m.part(0);
    // Over the neck and the tail it is arched, as far as they need; nowhere does the back come through.
    const auto lifted=[&](double u, double v) { double y=h.rim+h.top(u,v); const double was=y, r=Shell::round(u,v), most=y+g.deep*(r>.9 ? .45 : .9), step=g.deep*.03; for (;y<most;y+=step) if (trunk.at({u*h.W,y,h.mid+v*h.L})>g.deep*.035) break; return y-was; };
    std::vector<double> lift(std::size_t((n+1)*(k+1))); const auto cell=[&](int i, int j) -> double& { return lift[std::size_t(std::clamp(i,0,n)*(k+1)+std::clamp(j,0,k))]; }; const auto place=[&](int i, int j, double& u, double& v) { v=std::sin(kPi*(double(i)/n-.5)*.985); u=std::sin(kPi*(double(j)/k-.5))*Shell::half(v); };
    for (int i=0;i<=n;++i) for (int j=0;j<=k;++j) { double u, v; place(i,j,u,v); cell(i,j)=lifted(u,v); }
    for (int pass=0;pass<5;++pass) { const auto was=lift; const auto at=[&](int i, int j) { return was[std::size_t(std::clamp(i,0,n)*(k+1)+std::clamp(j,0,k))]; }; for (int i=0;i<=n;++i) for (int j=0;j<=k;++j) { const double soft=(at(i-1,j)+at(i+1,j)+at(i,j-1)+at(i,j+1)+2*at(i,j))/6; cell(i,j)=mix(std::max(soft,at(i,j)*.96),soft,smooth(.80,.95,std::fabs(double(i)/n*2-1))); } }      // no steps in the arch
    const auto over=[&](double u, double v) { const double i=(std::asin(std::clamp(v,-1.,1.))/kPi/.985+.5)*n, j=(std::asin(std::clamp(u/std::max(Shell::half(v),1e-6),-1.,1.))/kPi+.5)*k; const int a=int(std::floor(i)), b=int(std::floor(j)); const double f=i-a, q=j-b; return h.rim+h.top(u,v)+mix(mix(cell(a,b),cell(a,b+1),q),mix(cell(a+1,b),cell(a+1,b+1),q),f); };
    for (int i=0;i<=n;++i) { const double v=std::sin(kPi*(double(i)/n-.5)*.985), w=Shell::half(v); std::vector<V> outer, inner; for (int j=0;j<=k;++j) { const double s=std::sin(kPi*(double(j)/k-.5)), u=s*w, r=Shell::round(u,v), y=over(u,v), thick=h.W*mix(.10,.05,smooth(.8,1.,r)); outer.push_back({u*h.W,y,h.mid+v*h.L}); inner.push_back({u*h.W*.985,y-thick,h.mid+v*h.L*.985}); }
        std::vector<V> o=outer; for (int j=k;j>=0;--j) if (j%3==0) o.push_back(inner[std::size_t(j)]); o.push_back(outer[0]); t.rows.push_back(std::move(o)); t.weights.push_back({{own,1.}}); }
    m.thin.push_back(std::move(t));
    if (h.form==4) for (int row:{0,1,-1}) for (int i=0;i<h.plates-(row ? 1 : 0);++i) { const int n1=h.plates-(row ? 1 : 0); const double v=((row ? .08+.84*(i+.5)/n1 : (i+.5)/n1)*2-1)*.87, u=row*Shell::half(v)*.58, L=h.W*mix(.20,.34,1-std::fabs(v)); m.horn({u*h.W,over(u,v)-L*.06,h.mid+v*h.L},{row*.75,1,-.35},{0,.1,-.35},L,L*.26,own); }
    if (g.moss>.4) {      // low shrubs in the hollows between the plates of an old one
        const int many=int(4+7*g.moss); for (int i=0;i<many;++i) { const double r=.80*std::sqrt((i+.5)/many), a=i*2.399963+m.dice.in(-.3,.3), u=std::cos(a)*r, v=std::sin(a)*r, S=h.W*m.dice.in(.13,.30); const V at{u*h.W,over(u,v)-S*.10,h.mid+v*h.L};
            for (int b=0;b<13;++b) { const double q=b*2.399963+i, lean=b<4 ? .30 : b<8 ? .75 : 1.5; const V way=unit(V{std::cos(q)*lean,1,std::sin(q)*lean}), side=unit(cross(way,V{std::cos(q),.2,std::sin(q)})); Thin l; l.what=0; l.kind=230; const double len_=S*m.dice.in(.7,1.15); for (int j=0;j<=4;++j) { const double f=j/4., w=S*.15*std::sin(kPi*std::min(.97,.10+f*.90)); const V p=at+way*(len_*f)+V{std::cos(q),0,std::sin(q)}*(len_*.25*f*f)-V{0,len_*.18*f*f,0}; l.rows.push_back(M::lens(p+side*w,p-side*w,unit(cross(side,way)),S*.02,S*.03,3)); l.weights.push_back({{own,1.}}); } m.thin.push_back(std::move(l)); } } }
}

/// Along the back and down the flanks, longest over the hips, all laid back; the belly, the face and the legs stay bare of them.
template<class M> void bristle(M& m) {
    const Genome& g=m.g; const auto& trunk=m.part(0); const double T=g.trunk; const int many=int(std::clamp(430/std::sqrt(g.quillThick),320.,520.)); int put=0;
    // Every patch of them has a bone in the skin, about which it stands up; "curl": of one that rolls up, too.
    const bool rolls=g.quills<T*.28; int patch[3][3]; for (int i=0;i<3;++i) for (int j=0;j<3;++j) { const double f=(i+.5)/3, a=(j-1)*1.15; const V c{0,g.hip+g.deep*.22+g.slope*g.hip*f,-T*.55+T*1.08*f}, out{std::sin(a),std::cos(a),0}; double r=0; for (int q=0;q<28;++q) { const double e=trunk.at(c+out*r); if (e>-1e-4) break; r+=std::max(-e*.9,2e-4); } patch[i][j]=m.bone(std::string(rolls ? "curl" : "quill")+char('0'+i)+char('0'+j),c+out*(r*.96),m.boneOf(f)); }
    for (int i=0;i<many;++i) { const double f=std::fmod(i*.5698402910,1.), a=mix(-1.75,1.75,std::fmod(i*.7548776662,1.))+m.dice.in(-.05,.05), z=-T*.55+T*1.08*f; const V c{0,g.hip+g.deep*.22+g.slope*g.hip*f,z}, out{std::sin(a),std::cos(a),0};
        double r=0; for (int q=0;q<28;++q) { const double e=trunk.at(c+out*r); if (e>-1e-4) break; r+=std::max(-e*.9,2e-4); } if (r<g.wide*.10) continue;
        const V p=c+out*r, up=trunk.slope(p,g.deep*.02), way=unit(up*.80+V{0,.12,-.75}), side=unit(cross(way,up)); const double L=g.quills*(.55+.45*smooth(.95,.35,f))*(1-.35*std::fabs(a)/1.75)*m.dice.in(.82,1.12), R=std::max(g.quills*.022,T*.0055)*g.quillThick;
        Thin t; t.what=6; t.kind=put++%2; V x=p-way*(R*2), d=way; for (int j=0;j<=4;++j) { const double s=j/4., k=R*(s<.2 ? .75 : 1-std::pow((s-.2)/.8,1.6)*.96); const V u=cross(side,d); std::vector<V> o; for (int b=0;b<=4;++b) { const double e=-2*kPi*b/4; o.push_back(x+side*(std::cos(e)*k)+u*(std::sin(e)*k)); } t.rows.push_back(std::move(o)); t.weights.push_back({{patch[std::min(2,int(f*3))][std::clamp(int(std::lround(a/1.15))+1,0,2)],1.}}); x=x+d*(L/4); d=unit(d+V{0,-.02,-.05}); }
        m.thin.push_back(std::move(t)); }
}

template<class M> void armour(M& m) { if (m.g.shell>0) house(m); if (m.g.quills>0) bristle(m); }
} // namespace detail

/// The picture of a shell at a place of it: horn plates with a ring for every good season, pale seams, moss where rain stays. H: height in pixels.
inline void horn_(const Genome& g, V P, V N, double big, double mid, V& C, float& H, float& fine, float& rough, float& ao) {
    const Shell h(g); const double u=std::clamp(P.x/h.W,-1.,1.), v=std::clamp((P.z-h.mid)/h.L,-1.,1.); const auto p=h.plate(u,v); const double own=.5+.5*std::sin(p.id*12.9898+double(g.seed%97)), seam=smooth(.10,.03,p.edge), rings=.5+.5*std::sin((1-p.edge)*(10+4*own)*kPi+.6*mid);
    const V dark=mix(g.base*.55,g.mark,.45), light=mix(g.belly*.75,g.accent,.35); const double ray=std::pow(.5+.5*std::sin(std::atan2(u-p.u,v-p.v)*9+own*6),3.); C=mix(dark,light,std::clamp(.14+.22*own+(g.marks==Marks::plain ? .10 : .55)*ray*(1-.5*p.edge)+.16*smooth(.6,1.,p.edge),0.,.85)); C=C*(1+.16*big+.12*mid-.16*rings*(1-p.edge*.6)); C=mix(C,g.mark*.35,.75*seam);
    H+=float(rings*1.6*(1-p.edge)+smooth(.02,.16,p.edge)*7); fine=float(-.35*seam+.05*mid); rough=float(.46+.12*mid); ao*=float(1-.45*seam); if (N.y<-.2) { C=mix(g.belly*.5,g.base*.4,.5); rough=.7f; }
    if (g.moss>0 && N.y>.1) { const double wet=smooth(1.05-g.moss,1.45-g.moss,.62*N.y+.30*big+.22*mid+.25*seam); const V green=mix(g.lit,V{.10,.15,.035},.22)*(.85+.35*mid+.25*big); C=mix(C,green,.92*wet); rough=float(mix(rough,.92,wet)); H+=float(wet*(3+4*mid)); fine*=float(1-.6*wet); }
}
} // namespace aiverse::genesis::creature
