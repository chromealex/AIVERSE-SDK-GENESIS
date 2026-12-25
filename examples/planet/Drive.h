#pragma once
// How the streets of a cell are driven: what a carriageway is shared out into, where streets meet, and the lanes that lead through. Part of
// Street.h. One plan serves everybody: the sheet draws its lines, zebras and rounded corners (Town.h, flat()), the parked cars keep clear of
// them (Street.h), and cars drive along its tracks (Drivers.h). So no line ends where nobody stops and nobody drives where nothing is drawn.
#include <functional>
#include <numeric>
namespace genesis::town {
namespace detail {
inline bool traffic(const Road& r) { return r.way>=Motorway && r.way<=Living && !r.earth && !r.tunnel && !r.strip && !r.crossing && !r.closed; }

using Bars=std::function<void(std::array<double,2>, std::array<double,2>, double, double, double, double)>;
/// The parapets of a cell on level ground, see Decks::fences(), and the height of a road so many metres along it.
inline std::function<double(int, double)> fencesOf(const Cell& c, const Bars& f);
/// Lays out Cell::plan and Cell::tracks. Everything here is in metres from the corner of the cell, y southwards.
class Drive {
public:
    struct P { double x=0, y=0; };
    /// Whether a house stands at a place of the cell: a point of the Floor of Street.h with its first bit set.
    struct Walls { const std::uint8_t* what; int n; double q; bool operator()(double x, double y) const { const int i=int(std::floor(x*q)), j=int(std::floor(y*q)); return i>=0 && j>=0 && i<n && j<n && (what[std::size_t(j)*std::size_t(n)+std::size_t(i)]&1); }
        /// True wherever a house stands closer than so much and in some places a little farther off: squares of four points and those around them.
        struct Close { std::vector<std::uint8_t> what; int n; double q; bool operator()(double x, double y) const { const int i=int(std::floor(x*q)), j=int(std::floor(y*q)); return i>=0 && j>=0 && i<n && j<n && what[std::size_t(j)*std::size_t(n)+std::size_t(i)]; } };
        Close within(double far) const {
            const int m=n/4, e=int(std::ceil(far*q/4)); Close o{std::vector<std::uint8_t>(std::size_t(m)*std::size_t(m)),m,q/4};
            for (int j=0;j<m;++j) for (int i=0;i<m;++i) { std::uint32_t any=0; for (int k=0;k<4;++k) { std::uint32_t row; std::memcpy(&row,what+std::size_t(j*4+k)*std::size_t(n)+std::size_t(i*4),4); any|=row; }
                if (any&0x01010101u) for (int v=std::max(j-e,0);v<=std::min(j+e,m-1);++v) for (int u=std::max(i-e,0);u<=std::min(i+e,m-1);++u) o.what[std::size_t(v)*std::size_t(m)+std::size_t(u)]=1; }
            return o; } };
    Drive(Cell& c, bool leftHand, std::uint8_t kit, Walls walled) : c_(c), unit_(c.metres/kUnit), left_(leftHand), kit_(kit), walled_(walled) {}
    void lay() {
        c_.plan={}; c_.tracks.clear(); single(); corners(); sections(); if (sects_.empty()) return; clusters(); zebras(); apart(); const auto paint=c_.plan.bands; const auto was=sects_;
        // Whoever waits must not stand where others turn: such a line moves back, and all is laid once more.
        for (int again=0;;++again) { stops(); lanes(); turns(); if (again==8 || !clash(false)) break; for (std::size_t i=0;i<sects_.size();++i) { auto& s=sects_[i]; const std::array<double,2> stop{s.back[0],s.back[1]}, out{s.on[0],s.on[1]}; s=was[i]; for (int e=0;e<2;++e) s.back[e]=stop[std::size_t(e)], s.on[e]=out[std::size_t(e)]; } ways_.clear(); c_.plan.bands=paint; }
        walls(); clash(true); aprons(); send();
    }
private:
    struct Leg { int road; float along; std::int8_t sign; };                 // of a section, one for every part of its line
    struct Sect { std::vector<P> l; std::vector<Leg> legs; std::vector<double> s; int node[2]{-1,-1}, road=0; float half=3; bool inner=false, one=false, dead=false; double trim[2]{}, stop[2]{}, back[2]{}, on[2]{}; std::vector<double> zebra; std::vector<int> lane[2]; };       // lane: numbers of tracks along it and against it, from the kerb inwards
    struct Arm { int sect, end; P way; float half; };
    struct Node { P at; std::vector<Arm> arms; int group=-1; bool open=false; };
    struct Way { std::vector<P> l; std::vector<Leg> legs; int sect=-1, group=-1, from=-1, to=-1; std::uint32_t id=0; float length=0, speed=0; std::uint8_t flags=0, phase=0; std::int8_t rank=0; bool dead=false; std::vector<int> next, cross; std::vector<float> keep; };
    Cell& c_; double unit_; bool left_; std::uint8_t kit_; Walls walled_; std::vector<Sect> sects_; std::vector<Node> nodes_; std::vector<Way> ways_; struct Group { P mid; float wide=0; P main{1,0}; int arms=0; bool lit=false; }; std::vector<Group> groups_;

    static double len(P a) { return std::sqrt(a.x*a.x+a.y*a.y); }       // not hypot(): it took a quarter of the time a cell needs, to guard against numbers that do not occur here
    static P sub(P a, P b) { return {a.x-b.x,a.y-b.y}; }
    static P unitOf(P a) { const double l=std::max(len(a),1e-9); return {a.x/l,a.y/l}; }
    static double dot(P a, P b) { return a.x*b.x+a.y*b.y; }
    static double cross(P a, P b) { return a.x*b.y-a.y*b.x; }               // y goes south: positive turns right
    P at(Point p) const { return {p.x*unit_,p.y*unit_}; }
    static std::uint64_t key(Point p) { return std::uint64_t(std::uint32_t(p.x))<<32|std::uint32_t(p.y); }
    static std::vector<double> measure(const std::vector<P>& l) { std::vector<double> s{0}; for (std::size_t i=1;i<l.size();++i) s.push_back(s.back()+len(sub(l[i],l[i-1]))); return s; }
    static P along(const std::vector<P>& l, const std::vector<double>& s, double d, P* way=nullptr) {
        std::size_t i=std::size_t(std::upper_bound(s.begin(),s.end(),d)-s.begin()); i=std::clamp<std::size_t>(i,1,l.size()-1); const double n=std::max(s[i]-s[i-1],1e-9), t=(d-s[i-1])/n; if (way) *way=unitOf(sub(l[i],l[i-1])); return {l[i-1].x+(l[i].x-l[i-1].x)*t,l[i-1].y+(l[i].y-l[i-1].y)*t}; }
    static double toLine(const std::vector<P>& l, P p) { double best=1e18; for (std::size_t i=1;i<l.size();++i) { const P d=sub(l[i],l[i-1]), e=sub(p,l[i-1]); const double t=std::clamp(dot(d,e)/std::max(dot(d,d),1e-9),0.,1.); best=std::min(best,len(sub(e,{d.x*t,d.y*t}))); } return best; }

    /// One of two carriageways, a ring, a slip road, or too narrow for two: driven one way, as the map draws it.
    void single() {
        struct Bit { P a, b; int road; }; std::unordered_map<std::uint32_t,std::vector<Bit>> near; const auto box=[](double x, double y) { return std::uint32_t(int(std::floor(y/40))+500)<<16|std::uint32_t((int(std::floor(x/40))+500)&0xffff); };
        for (std::size_t k=0;k<c_.roads.size();++k) if (const auto& r=c_.roads[k]; r.way<=Secondary && r.way>=Motorway && !r.crossing) for (std::size_t i=1;i<r.line.size();++i) { const P a=at(r.line[i-1]), b=at(r.line[i]); const int n=1+int(len(sub(b,a))/20); std::uint32_t was=0; for (int j=0;j<=n;++j) { const auto q=box(a.x+(b.x-a.x)*j/n,a.y+(b.y-a.y)*j/n); if (!j || q!=was) near[q].push_back({a,b,int(k)}); was=q; } }
        for (std::size_t k=0;k<c_.roads.size();++k) { auto& r=c_.roads[k]; r.single=false; if (r.way>Living || r.line.size()<2) continue; const auto& l=r.line;
            if (r.way==Motorway || (r.link && r.way<=Tertiary) || r.wide<(r.way>=Residential ? 7.6f : 5.9f)) { r.single=true; continue; }
            if (key(l.front())==key(l.back())) { double all=0; for (std::size_t i=1;i<l.size();++i) all+=len(sub(at(l[i]),at(l[i-1]))); r.single=all<330; continue; }
            if (r.way>Secondary) continue; int beside=0, tried=0;
            for (const double t:{.25,.5,.75}) { std::vector<P> m; for (const auto& p:l) m.push_back(at(p)); const auto s=measure(m); P w; const P p=along(m,s,s.back()*t,&w); ++tried; bool got=false;
                for (int j=-1;j<=1 && !got;++j) for (int i=-1;i<=1 && !got;++i) if (const auto q=near.find(box(p.x+i*40,p.y+j*40)); q!=near.end()) for (const auto& e:q->second) { if (e.road==int(k) || c_.roads[std::size_t(e.road)].way!=r.way) continue; const P d=unitOf(sub(e.b,e.a)); if (dot(d,w)>-.9) continue; const P o=sub(p,e.a); const double u=dot(o,d), side=cross(w,sub(e.a,p)); if (u<-2 || u>len(sub(e.b,e.a))+2 || std::fabs(cross(d,o))>34 || (side>0)!=left_) continue; got=true; break; }
                beside+=got; }
            r.single=beside*2>tried; }
    }

    /// Where the edges of two carriageways meet the corner is round. By vertices of the map, drives and yards too.
    void corners() {
        struct End { int road; std::size_t i; int step; }; std::unordered_map<std::uint64_t,std::vector<End>> met; const auto asphalt=[](const Road& r) { return r.way>=Motorway && r.way<=Service && !r.tunnel && !r.bridge && !r.earth && !r.crossing && r.line.size()>1; };
        for (std::size_t k=0;k<c_.roads.size();++k) if (const auto& r=c_.roads[k]; asphalt(r)) for (std::size_t i=0;i<r.line.size();++i) { auto& m=met[key(r.line[i])]; if (i) m.push_back({int(k),i,-1}); if (i+1<r.line.size()) m.push_back({int(k),i,1}); }
        for (const auto& [_,m]:met) {
            if (m.size()<3) continue; struct A { P way; double half, room, turn; int road; }; std::vector<A> a; const P mid=at(c_.roads[std::size_t(m[0].road)].line[m[0].i]); int widest=m[0].road; for (const auto& e:m) if (c_.roads[std::size_t(e.road)].wide>c_.roads[std::size_t(widest)].wide) widest=e.road;
            for (const auto& e:m) { const auto& r=c_.roads[std::size_t(e.road)]; double room=0; P q=mid, far=mid; std::size_t i=e.i; for (;;) { if (e.step<0 ? i==0 : i+1>=r.line.size()) break; i+=std::size_t(e.step); const P n=at(r.line[i]); const double d=len(sub(n,q)); if (room<9 && room+d>=9) far={q.x+(n.x-q.x)*(9-room)/d,q.y+(n.y-q.y)*(9-room)/d}; else if (room<9) far=n; room+=d; q=n; if (room>30 || met[key(r.line[i])].size()>2) break; }
                if (room<1) continue; const P w=unitOf(sub(far,mid)); a.push_back({w,r.wide*.5,room,std::atan2(w.y,w.x),e.road}); }
            if (a.size()<3) continue; std::sort(a.begin(),a.end(),[](const A& x, const A& y) { return x.turn<y.turn; }); double reach=0;
            for (std::size_t i=0;i<a.size();++i) { const A &u=a[i], &v=a[(i+1)%a.size()]; double turn=v.turn-u.turn; if (turn<=0) turn+=2*planet::kPi; if (turn<.35 || turn>2.75) continue; const double sn=std::sin(turn), cs=std::cos(turn), s=(v.half+u.half*cs)/sn, t=(u.half+v.half*cs)/sn; if (s<0 || t<0) continue;
                const int slow=std::max(c_.roads[std::size_t(u.road)].way,c_.roads[std::size_t(v.road)].way); double R=slow<=Secondary ? 8 : slow==Tertiary ? 6 : slow==Service ? 2.4 : 4.2; double L=R/std::tan(turn*.5); const double most=std::min({u.room*.55-s,v.room*.55-t,slow<=Secondary ? 14. : 8.}); if (most<.5) continue; if (L>most) R*=most/L, L=most; if (turn<.9 && R<1.2) continue;
                const P C{mid.x+u.way.x*s-u.way.y*u.half,mid.y+u.way.y*s+u.way.x*u.half}, b=unitOf({u.way.x+v.way.x,u.way.y+v.way.y}); const double far=R/std::sin(turn*.5); const P O{C.x+b.x*far,C.y+b.y*far};
                Plan::Corner k; k.road=widest; k.tip={C.x/unit_,C.y/unit_}; const P A{C.x+u.way.x*L,C.y+u.way.y*L}, B{C.x+v.way.x*L,C.y+v.way.y*L}; const double a0=std::atan2(A.y-O.y,A.x-O.x); double a1=std::atan2(B.y-O.y,B.x-O.x)-a0; a1-=2*planet::kPi*std::round(a1/(2*planet::kPi)); for (int q=0;q<Plan::Corner::N;++q) { const double w=a0+a1*q/(Plan::Corner::N-1); k.round[std::size_t(q)]={(O.x+std::cos(w)*R)/unit_,(O.y+std::sin(w)*R)/unit_}; }
                k.reach=float(L); k.quiet=slow==Service; c_.plan.corners.push_back(k); reach=std::max({reach,s,t}); }
            // The middle of a crossing is one piece of asphalt, whatever the streets are made of.
            int main=0; for (const auto& e:a) main+=c_.roads[std::size_t(e.road)].way<=Living; if (main>2 && reach>0) for (const auto& e:a) if (c_.roads[std::size_t(e.road)].way<=Living) { const double n=std::min(reach,e.room); band(Plan::Mouth,{mid.x+e.way.x*n*.5,mid.y+e.way.y*n*.5},e.way,n*.5,e.half,widest); }
        }
    }
    void band(std::uint8_t what, P p, P way, double along2, double across, int road) { Plan::Band b; b.at={p.x/unit_,p.y/unit_}; b.ux=float(way.x); b.uy=float(way.y); b.along=float(along2); b.across=float(across); b.what=what; b.road=road; c_.plan.bands.push_back(b); }

    /// The streets between two meetings, whatever pieces the map has them in.
    void sections() {
        struct Use { int road; std::size_t i; }; std::unordered_map<std::uint64_t,std::vector<Use>> met; std::unordered_map<std::uint64_t,bool> hole; auto& roads=c_.roads;
        for (std::size_t k=0;k<roads.size();++k) { const auto& r=roads[k]; if (r.line.size()<2) continue; if (traffic(r)) for (std::size_t i=0;i<r.line.size();++i) met[key(r.line[i])].push_back({int(k),i}); else if (r.tunnel && r.way>=Motorway && r.way<=Living) hole[key(r.line.front())]=hole[key(r.line.back())]=true; }
        const auto arms=[&](std::uint64_t q) { int n=0; for (const auto& u:met[q]) { const auto& l=roads[std::size_t(u.road)].line; n+=(u.i>0)+(u.i+1<l.size()); } return n; };
        struct Cut { int road; std::size_t a, b; bool used=false; }; std::vector<Cut> cuts; std::unordered_map<std::uint64_t,std::vector<int>> ends;
        for (std::size_t k=0;k<roads.size();++k) if (const auto& l=roads[k].line; traffic(roads[k]) && l.size()>1) { std::size_t from=0; for (std::size_t i=1;i<l.size();++i) if (i+1==l.size() || arms(key(l[i]))>2) { double n=0; for (std::size_t j=from+1;j<=i;++j) n+=len(sub(at(l[j]),at(l[j-1]))); if (n>.05) { ends[key(l[from])].push_back(int(cuts.size())); ends[key(l[i])].push_back(int(cuts.size())); cuts.push_back({int(k),from,i}); } from=i; } }
        std::unordered_map<std::uint64_t,int> number; const auto node=[&](std::uint64_t q, Point p) { const auto [i,fresh]=number.emplace(q,int(nodes_.size())); if (fresh) { Node n; n.at=at(p); n.open=hole.count(q)>0; nodes_.push_back(n); } return i->second; };
        for (std::size_t first=0;first<cuts.size();++first) { if (cuts[first].used) continue; cuts[first].used=true; std::deque<std::pair<int,bool>> chain{{int(first),false}}; const auto& r=roads[std::size_t(cuts[first].road)];
            const auto end=[&](std::pair<int,bool> e, bool last) { const auto& k=cuts[std::size_t(e.first)]; const auto& l=roads[std::size_t(k.road)].line; return l[last!=e.second ? k.b : k.a]; };
            for (const bool last:{true,false}) for (int guard=0;guard<400;++guard) { const Point p=end(last ? chain.back() : chain.front(),last); const auto q=key(p); if (ends[q].size()!=2 || arms(q)!=2 || hole.count(q)) break; int o=-1; for (const int k:ends[q]) if (!cuts[std::size_t(k)].used) o=k; if (o<0) break;
                auto& k=cuts[std::size_t(o)]; const auto& m=roads[std::size_t(k.road)]; const bool front=key(m.line[k.a])==q, back=last ? !front : front; if (std::fabs(m.wide-r.wide)>.35f || m.single!=r.single || (m.way>=Residential)!=(r.way>=Residential) || (m.way<Secondary)!=(r.way<Secondary) || (r.single && back && m.way<Tertiary)) break;
                k.used=true; if (last) chain.push_back({o,back}); else chain.push_front({o,back}); }
            Sect s; s.road=cuts[first].road; s.half=r.wide*.5f; s.one=r.single;
            for (const auto& [i,back]:chain) { const auto& k=cuts[std::size_t(i)]; const auto& road=roads[std::size_t(k.road)]; std::vector<double> d{0}; for (std::size_t j=1;j<road.line.size();++j) d.push_back(d.back()+len(sub(at(road.line[j]),at(road.line[j-1]))));
                for (std::size_t n=0;n<=k.b-k.a;++n) { const std::size_t j=back ? k.b-n : k.a+n; const P p=at(road.line[j]); if (!s.l.empty() && len(sub(p,s.l.back()))<.02) continue; if (!s.l.empty()) s.legs.push_back({road.bridge ? k.road : -1,float(d[back ? j+1 : j-1]),std::int8_t(back ? -1 : 1)}); s.l.push_back(p); } }
            if (s.l.size()<2) continue; s.s=measure(s.l); const Point a=end(chain.front(),false), b=end(chain.back(),true); s.node[0]=node(key(a),a); s.node[1]=node(key(b),b); sects_.push_back(std::move(s)); }
        for (std::size_t k=0;k<sects_.size();++k) { auto& s=sects_[k]; for (int e=0;e<2;++e) { const P o=e ? s.l.back() : s.l.front(), q=along(s.l,s.s,e ? s.s.back()-std::min(8.,s.s.back()) : std::min(8.,s.s.back())); nodes_[std::size_t(s.node[e])].arms.push_back({int(k),e,unitOf(sub(q,o)),s.half}); } }
    }
    /// Metres from the end of a section to where its carriageway is out of all the others that meet there.
    double clear(const Sect& s, int end, const Arm& me, bool many) const {
        const auto& n=nodes_[std::size_t(s.node[end])]; std::vector<const Sect*> others;
        for (const auto& a:n.arms) if (!(a.sect==me.sect) && dot(a.way,me.way)>-.87) others.push_back(&sects_[std::size_t(a.sect)]);
        if (many) for (std::size_t k=0;k<nodes_.size();++k) if (nodes_[k].group==n.group && int(k)!=s.node[end]) for (const auto& a:nodes_[k].arms) if (a.sect!=me.sect && (dot(a.way,me.way)>-.87 || len(sub(nodes_[k].at,n.at))<1)) others.push_back(&sects_[std::size_t(a.sect)]);
        const double all=s.s.back(); double out=0; for (double d=0;d<std::min(38.,all);d+=.5) { P w; const P p=along(s.l,s.s,end ? all-d : d,&w); bool in=false; for (const double e:{-1.,-.5,0.,.5,1.}) { const P q{p.x-w.y*e*(s.half-.15),p.y+w.x*e*(s.half-.15)}; for (const auto* o:others) if (toLine(o->l,q)<o->half) { in=true; break; } if (in) break; } if (in) out=d+.5; }
        return out;
    }
    void clusters() {
        std::vector<int> up(nodes_.size()); std::iota(up.begin(),up.end(),0); const std::function<int(int)> top=[&](int i) { return up[std::size_t(i)]==i ? i : up[std::size_t(i)]=top(up[std::size_t(i)]); };
        const auto me=[&](std::size_t k, int e) { for (const auto& a:nodes_[std::size_t(sects_[k].node[e])].arms) if (a.sect==int(k) && a.end==e) return a; return Arm{}; };
        for (std::size_t k=0;k<sects_.size();++k) for (int e=0;e<2;++e) sects_[k].trim[e]=clear(sects_[k],e,me(k,e),false);
        std::vector<std::size_t> order(sects_.size()); std::iota(order.begin(),order.end(),0); std::sort(order.begin(),order.end(),[&](auto a, auto b) { return sects_[a].s.back()<sects_[b].s.back(); });
        struct Box { P lo, hi; }; std::vector<Box> box; for (const auto& n:nodes_) box.push_back({n.at,n.at});
        for (const auto k:order) { auto& s=sects_[k]; const double l=s.s.back(); if (l>46) break; if (s.node[0]==s.node[1]) continue; const auto n0=nodes_[std::size_t(s.node[0])].arms.size(), n1=nodes_[std::size_t(s.node[1])].arms.size(); if (n0<2 || n1<2) continue; const double need=s.trim[0]+s.trim[1]+(n0>2 && n1>2 ? 9 : 5); if (l>need) continue;
            const int a=top(s.node[0]), b=top(s.node[1]); if (a!=b) { Box q=box[std::size_t(a)]; const Box& o=box[std::size_t(b)]; q.lo={std::min(q.lo.x,o.lo.x),std::min(q.lo.y,o.lo.y)}; q.hi={std::max(q.hi.x,o.hi.x),std::max(q.hi.y,o.hi.y)}; if (len(sub(q.hi,q.lo))>75) continue; up[std::size_t(b)]=a; box[std::size_t(a)]=q; } s.inner=true; }
        std::vector<int> id(nodes_.size(),-1); for (std::size_t i=0;i<nodes_.size();++i) { const int t=top(int(i)); if (id[std::size_t(t)]<0) { id[std::size_t(t)]=int(groups_.size()); groups_.push_back({}); } nodes_[i].group=id[std::size_t(t)]; }
        std::vector<int> count(groups_.size(),0); for (const auto& n:nodes_) { auto& g=groups_[std::size_t(n.group)]; g.mid.x+=n.at.x; g.mid.y+=n.at.y; ++count[std::size_t(n.group)]; for (const auto& a:n.arms) if (!sects_[std::size_t(a.sect)].inner) { ++g.arms; if (a.half*2>g.wide) g.wide=a.half*2, g.main=a.way; } }
        for (std::size_t i=0;i<groups_.size();++i) { groups_[i].mid.x/=count[i]; groups_[i].mid.y/=count[i]; }
        for (std::size_t k=0;k<sects_.size();++k) if (!sects_[k].inner) for (int e=0;e<2;++e) sects_[k].trim[e]=clear(sects_[k],e,me(k,e),count[std::size_t(nodes_[std::size_t(sects_[k].node[e])].group)]>1);
        for (const auto& p:c_.signals) { const P q=at(p); double best=32; Group* g=nullptr; for (auto& o:groups_) if (o.arms>2) if (const double d=len(sub(o.mid,q)); d<best+o.wide*.5) best=d-o.wide*.5, g=&o; if (g) g->lit=true; }
    }
    /// The map knows where people cross. The zebra is painted from kerb to kerb, straight, clear of the crossing of the streets.
    void zebras() {
        struct Bit { P a, b; int sect; double s; }; std::unordered_map<std::uint32_t,std::vector<Bit>> near; const auto box=[](double x, double y) { return std::uint32_t(int(std::floor(y/24))+500)<<16|std::uint32_t((int(std::floor(x/24))+500)&0xffff); };
        for (std::size_t k=0;k<sects_.size();++k) { const auto& s=sects_[k]; if (s.inner) continue; for (std::size_t i=1;i<s.l.size();++i) { if (s.legs[i-1].road>=0) continue; const P a=s.l[i-1], b=s.l[i]; const double n=len(sub(b,a)); std::uint32_t was=0; for (double d=0;d<n+12;d+=12) { const double t=std::min(d/std::max(n,1e-9),1.); const auto q=box(a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t); if (d==0 || q!=was) near[q].push_back({a,b,int(k),s.s[i-1]}); was=q; } } }
        for (const auto& r:c_.roads) if (r.crossing && !r.bridge && !r.tunnel) for (std::size_t i=1;i<r.line.size();++i) { P a=at(r.line[i-1]), b=at(r.line[i]); const P w=unitOf(sub(b,a)); if (i==1) a={a.x-w.x,a.y-w.y}; if (i+1==r.line.size()) b={b.x+w.x,b.y+w.y};
            const int x0=int(std::floor(std::min(a.x,b.x)/24)), x1=int(std::floor(std::max(a.x,b.x)/24)), y0=int(std::floor(std::min(a.y,b.y)/24)), y1=int(std::floor(std::max(a.y,b.y)/24)); if (x1-x0>40 || y1-y0>40) continue;
            for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) if (const auto q=near.find(box((x+.5)*24,(y+.5)*24)); q!=near.end()) for (const auto& e:q->second) { const P d=sub(e.b,e.a), f=sub(b,a); const double k=cross(d,f); if (std::fabs(k)<len(d)*len(f)*.42) continue; const double t=cross(sub(e.a,a),f)/-k, u=cross(sub(e.a,a),d)/-k; if (t<0 || t>1 || u<0 || u>1) continue; sects_[std::size_t(e.sect)].zebra.push_back(e.s+t*len(d)); } }
        for (auto& s:sects_) { auto& z=s.zebra; if (z.empty()) continue; const double all=s.s.back(); for (int e=0;e<2;++e) { const auto& n=nodes_[std::size_t(s.node[e])]; if (groups_[std::size_t(n.group)].arms<3 && n.arms.size()<3) continue; const double k=s.trim[e]+2.4; for (auto& v:z) { const double d=e ? all-v : v; if (d<k+4) v=e ? all-k : k; } }
            std::sort(z.begin(),z.end()); std::vector<double> o; for (const double v:z) if (v>s.trim[0]+2 && v<all-s.trim[1]-2 && (o.empty() || v-o.back()>7)) o.push_back(v); if (all-s.trim[0]-s.trim[1]<19) o.clear(); z=std::move(o); }        // who has crossed it must not wait on it
    }
    /// Two zebras never lie over each other, nor one over another street.
    void apart() {
        struct Box { P p, w; double l, h; }; std::vector<Box> kept; std::vector<std::size_t> order(sects_.size()); std::iota(order.begin(),order.end(),0); std::stable_sort(order.begin(),order.end(),[&](auto a, auto b) { return sects_[a].half>sects_[b].half; });
        for (const auto i:order) { auto& s=sects_[i]; if (s.zebra.empty()) continue; std::vector<const Sect*> others; for (int e=0;e<2;++e) for (const auto& n:nodes_) if (n.group==nodes_[std::size_t(s.node[e])].group) for (const auto& a:n.arms) if (a.sect!=int(i)) others.push_back(&sects_[std::size_t(a.sect)]);
            std::erase_if(s.zebra,[&](double z) { P w; const P p=along(s.l,s.s,z,&w); const Box b{p,w,1.6,s.half}; for (const auto& k:kept) { const P o=sub(k.p,p); if (len(o)>40) continue; const double c=std::fabs(dot(k.w,w)), x=std::fabs(cross(k.w,w)); if (std::fabs(dot(o,w))<b.l+k.l*c+k.h*x && std::fabs(cross(w,o))<b.h+k.l*x+k.h*c && std::fabs(dot(o,k.w))<k.l+b.l*c+b.h*x && std::fabs(cross(k.w,o))<k.h+b.l*x+b.h*c) return true; }
                const double end=std::min(z,s.s.back()-z); if (end<45) for (const auto* o:others) for (const double u:{-1.4,1.4}) for (const double v:{-.95,-.5,0.,.5,.95}) if (toLine(o->l,{p.x+w.x*u-w.y*v*s.half,p.y+w.y*u+w.x*v*s.half})<o->half-.3) return true; kept.push_back(b); return false; }); }
    }
    /// Metres it takes to move over where one street goes on as a wider or a narrower one.
    double shift(const Sect& s, int e) const { const auto& n=nodes_[std::size_t(s.node[e])]; if (n.arms.size()!=2) return 3; const double other=n.arms[0].sect==n.arms[1].sect ? s.half : n.arms[0].half+n.arms[1].half-s.half; return std::min(3+std::fabs(other-s.half)*3,std::max(3.,s.s.back()*.3)); }
    void stops() {
        for (auto& s:sects_) { if (s.inner) continue; const double all=s.s.back(); for (int e=0;e<2;++e) { const auto& n=nodes_[std::size_t(s.node[e])]; const auto& g=groups_[std::size_t(n.group)]; const bool meets=g.arms>2; double d=meets ? s.trim[e]+1.4 : n.arms.size()>1 ? std::max(s.trim[e],shift(s,e)) : 0; if (meets) for (const double z:s.zebra) if (const double q=e ? all-z : z; q<s.trim[e]+9) d=std::max(d,q+3.2); s.stop[e]=d+s.back[e]; }
            const double out0=nodes_[std::size_t(s.node[0])].arms.size()>1 ? std::max(s.trim[0]+.4,shift(s,0))+s.on[0] : 0, out1=nodes_[std::size_t(s.node[1])].arms.size()>1 ? std::max(s.trim[1]+.4,shift(s,1))+s.on[1] : 0; if (s.stop[1]+out0>all-2 || s.stop[0]+out1>all-2) { s.zebra.clear(); s.stop[0]=out0+s.back[0]; s.stop[1]=out1+s.back[1]; } if (s.stop[1]+out0>all-1 || s.stop[0]+out1>all-1) s.dead=true;
            for (const double z:s.zebra) { P w; const P p=along(s.l,s.s,z,&w); band(Plan::Zebra,p,w,1.5,s.half,s.road); } }
    }
    std::vector<P> offset(const Sect& s, double from, double to, double off, std::vector<Leg>& legs) const {
        std::vector<P> l; P w; l.push_back(along(s.l,s.s,from,&w)); std::vector<P> dir; legs.clear();
        const auto leg=[&](std::size_t i, double at2) { Leg g=s.legs[i-1]; g.along+=float((at2-s.s[i-1])*g.sign); return g; }; std::size_t i=1; while (i+1<s.s.size() && s.s[i]<=from+1e-6) ++i; double was=from;
        for (;i<s.l.size();++i) { const double e=std::min(s.s[i],to); if (e-was>.02) { legs.push_back(leg(i,was)); dir.push_back(unitOf(sub(s.l[i],s.l[i-1]))); l.push_back(along(s.l,s.s,e)); was=e; } if (s.s[i]>=to) break; }
        std::vector<P> o(l.size()); for (std::size_t k=0;k<l.size();++k) { if (dir.empty()) break; const P a=dir[k ? k-1 : 0], b=dir[std::min(k,dir.size()-1)]; P n{-(a.y+b.y),a.x+b.x}; const double m=len(n); if (m<.3) n={-a.y,a.x}; else { const double g=std::min(2/m,1.5)/m; n.x*=g; n.y*=g; } o[k]={l[k].x+n.x*off,l[k].y+n.y*off}; }
        // Inside a sharp bend the line would run back on itself.
        for (std::size_t k=0;k+1<o.size() && o.size()>2 && legs.size()+1==o.size();) { if (dot(sub(o[k+1],o[k]),dir[k])>.05) { ++k; continue; } o[k]={(o[k].x+o[k+1].x)*.5,(o[k].y+o[k+1].y)*.5}; o.erase(o.begin()+std::ptrdiff_t(k+1)); legs.erase(legs.begin()+std::ptrdiff_t(k)); dir.erase(dir.begin()+std::ptrdiff_t(k)); if (k) --k; }
        // Nobody turns on the spot: corners of the line become curves.
        std::vector<P> r; std::vector<Leg> q; for (std::size_t k=0;k<o.size();++k) { if (k && k+1<o.size()) { const P a=sub(o[k],o[k-1]), b=sub(o[k+1],o[k]); const double la=len(a), lb=len(b), turn=std::fabs(std::atan2(cross(a,b),dot(a,b)));
                if (turn>.1 && la>.3 && lb>.3) { const double t=std::min({la*.45,lb*.45,1+turn*8}); const int n=turn>.5 ? 4 : 2; const P A{o[k].x-a.x/la*t,o[k].y-a.y/la*t}, B{o[k].x+b.x/lb*t,o[k].y+b.y/lb*t}; for (int j=0;j<=n;++j) { const double u=double(j)/n; r.push_back({A.x*(1-u)*(1-u)+2*u*(1-u)*o[k].x+B.x*u*u,A.y*(1-u)*(1-u)+2*u*(1-u)*o[k].y+B.y*u*u}); Leg g=legs[k]; g.along+=float(g.sign*(u*2-1)*t); q.push_back(g); } continue; } }
            r.push_back(o[k]); q.push_back(legs.empty() ? Leg{-1,0,1} : legs[std::min(k,legs.size()-1)]); if (k+1==o.size() && !legs.empty()) { q.back()=legs.back(); } }
        q.pop_back(); legs=std::move(q); return r;
    }
    void lanes() {
        for (std::size_t k=0;k<sects_.size();++k) { auto& s=sects_[k]; if (s.inner || s.dead) continue; const auto& r=c_.roads[std::size_t(s.road)]; Road as=r; as.single=s.one; const Share h=share(as,left_); const double all=s.s.back();
            for (int way=0;way<(s.one ? 1 : 2);++way) { const bool m0=nodes_[std::size_t(s.node[way])].arms.size()>1; const double out=m0 ? std::max(s.trim[way]+.4,shift(s,way))+s.on[way] : 0, halt=s.stop[1-way]; std::vector<int> mine; for (int i=0;i<h.lanes;++i) if (h.back(i,left_)==bool(way)) mine.push_back(i);
                // from the kerb inwards: the kerb one drives along is on the right, or on the left
                std::sort(mine.begin(),mine.end(),[&](int a, int b) { return (left_!=bool(way)) ? a<b : a>b; });
                for (const int i:mine) { Way w; w.sect=int(k); w.from=s.node[way]; w.to=s.node[1-way]; const double a=way ? halt : out, b=way ? all-out : all-halt; w.l=offset(s,a,b,h.middle(i),w.legs);
                    if (way) { std::reverse(w.l.begin(),w.l.end()); std::reverse(w.legs.begin(),w.legs.end()); for (std::size_t j=0;j<w.legs.size();++j) { w.legs[j].along+=float(w.legs[j].sign*len(sub(w.l[j+1],w.l[j]))); w.legs[j].sign=std::int8_t(-w.legs[j].sign); } }
                    const auto m=measure(w.l); w.length=float(m.back()); w.rank=std::int8_t(r.way+(key(r.line.front())==key(r.line.back()) ? -9 : 0)); static constexpr float kSpeed[Living+1]{0,27,21,13.5f,12.5f,11.5f,8,9,5}; w.speed=kSpeed[r.way]*(r.link ? .65f : 1);
                    // The lane inside a bend is shorter than the street: a zebra is where the lane itself meets it.
                    for (const double z:s.zebra) { P u; const P p=along(s.l,s.s,z,&u); float from=1e9f, to=-1e9f; for (std::size_t j=0;j+1<w.l.size();++j) { const P d=sub(w.l[j+1],w.l[j]); const double n=len(d); if (n<1e-6) continue; const double room=1.7+std::fabs(cross(u,d))/n*1.1; for (double t=0;t<=n;t+=.2) { const P q=sub({w.l[j].x+d.x*t/n,w.l[j].y+d.y*t/n},p); if (std::fabs(dot(q,u))<room && std::fabs(cross(u,q))<s.half+1.5) from=std::min(from,float(m[j]+t)), to=std::max(to,float(m[j]+t)); } } if (to>from) w.keep.push_back(from), w.keep.push_back(to); } if (way && w.keep.size()>2) { std::vector<float> o; for (std::size_t j=w.keep.size();j>=2;j-=2) o.push_back(w.keep[j-2]), o.push_back(w.keep[j-1]); w.keep=o; }
                    s.lane[way].push_back(int(ways_.size())); ways_.push_back(std::move(w)); } }
        }
    }
    /// The ways through a crossing: which lane leads where, along what curve, and which of them cannot be driven at one time.
    void turns() {
        std::vector<std::vector<int>> inside(groups_.size()); for (std::size_t i=0;i<nodes_.size();++i) inside[std::size_t(nodes_[i].group)].push_back(int(i));
        for (std::size_t gi=0;gi<groups_.size();++gi) { const auto& g=groups_[gi]; struct Out { int sect, way, node; P dir; }; std::vector<Out> outs, ins;
            for (const int n:inside[gi]) for (const auto& a:nodes_[std::size_t(n)].arms) { const auto& s=sects_[std::size_t(a.sect)]; if (s.inner || s.dead) continue; if (!s.lane[a.end].empty()) outs.push_back({a.sect,a.end,n,a.way}); if (!s.lane[1-a.end].empty()) ins.push_back({a.sect,1-a.end,n,{-a.way.x,-a.way.y}}); }
            std::vector<int> made;
            for (const auto& in:ins) { const auto& lanes=sects_[std::size_t(in.sect)].lane[in.way]; P w0{}; { const auto& l=ways_[std::size_t(lanes[0])].l; w0=unitOf(sub(l.back(),l[l.size()-2])); }
                // Which nodes of a wide crossing can be reached along its own short pieces, and by which.
                std::unordered_map<int,std::pair<int,int>> come; std::deque<int> q{in.node}; come[in.node]={-1,-1}; while (!q.empty()) { const int n=q.front(); q.pop_front(); for (const auto& a:nodes_[std::size_t(n)].arms) { const auto& s=sects_[std::size_t(a.sect)]; if (!s.inner || (s.one && a.end)) continue; const int o=s.node[1-a.end]; if (come.count(o)) continue; come[o]={n,a.sect}; q.push_back(o); } }
                struct Go { const Out* out; double turn; }; std::vector<Go> go; for (const auto& o:outs) { if (o.sect==in.sect || !come.count(o.node)) continue; const auto& l=ways_[std::size_t(sects_[std::size_t(o.sect)].lane[o.way][0])].l; const P w1=unitOf(sub(l[1],l[0])); const double t=std::atan2(cross(w0,w1),dot(w0,w1)); if (std::fabs(t)>2.55) continue; go.push_back({&o,t}); }
                if (go.empty()) continue; int through=-1; for (std::size_t i=0;i<go.size();++i) if (std::fabs(go[i].turn)<.62 && (through<0 || std::fabs(go[i].turn)<std::fabs(go[std::size_t(through)].turn))) through=int(i);
                for (std::size_t k=0;k<lanes.size();++k) { const auto from=std::size_t(lanes[k]); bool any=false;
                    for (int pass=0;pass<2 && !any;++pass) for (std::size_t i=0;i<go.size();++i) { const auto& to=sects_[std::size_t(go[i].out->sect)].lane[go[i].out->way]; const bool kerbside=(go[i].turn>0)!=left_; int target;
                        if (int(i)==through) target=std::min(int(k),int(to.size())-1); else if (kerbside) { if (k && !pass) continue; target=0; } else { if (k+1<lanes.size() && !pass) continue; target=int(to.size())-1; }
                        std::vector<P> via; for (int n=go[i].out->node;come[n].second>=0;n=come[n].first) { const auto& s=sects_[std::size_t(come[n].second)]; const bool back=s.node[1]!=n; P w; P m=along(s.l,s.s,s.s.back()*.5,&w); Road as=c_.roads[std::size_t(s.road)]; as.single=s.one; const Share h=share(as,left_); double off=0; if (!s.one) { int near=0; double most=-1e9; for (int j=0;j<h.lanes;++j) if (h.back(j,left_)==back) if (const double e=-std::fabs(h.middle(j)); e>most) most=e, near=j; off=h.middle(near); } via.push_back({m.x-w.y*off,m.y+w.x*off}); }
                        std::reverse(via.begin(),via.end()); any|=curve(from,std::size_t(to[std::size_t(target)]),via,g,int(gi),go[i].turn,made); } }
            }
            for (std::size_t a=0;a<made.size();++a) for (std::size_t b=a+1;b<made.size();++b) { auto &x=ways_[std::size_t(made[a])], &y=ways_[std::size_t(made[b])]; if (x.from==y.from) continue; if (x.to==y.to || close(x.l,y.l,bent(x) || bent(y) ? 2.9 : 2.5)) x.cross.push_back(made[b]), y.cross.push_back(made[a]); }
        }
    }
    static bool bent(const Way& w) { return dot(unitOf(sub(w.l[1],w.l[0])),unitOf(sub(w.l.back(),w.l[w.l.size()-2])))<.985; }
    static bool close(const std::vector<P>& a, const std::vector<P>& b, double d) { for (const auto& p:a) if (toLine(b,p)<d) return true; for (const auto& p:b) if (toLine(a,p)<d) return true; return false; }
    bool curve(std::size_t from, std::size_t to, const std::vector<P>& via, const Group& g, int group, double turn, std::vector<int>& made) {
        const auto &A=ways_[from].l, &B=ways_[to].l; const P w0=unitOf(sub(A.back(),A[A.size()-2])), w1=unitOf(sub(B[1],B[0])); std::vector<P> k{A.back()}, w{w0}; for (const auto& v:via) if (len(sub(v,k.back()))>5 && len(sub(v,B[0]))>5 && dot(sub(v,k[0]),w0)>0 && dot(sub(B[0],v),w1)>0) k.push_back(v), w.push_back({}); k.push_back(B[0]); w.push_back(w1);
        for (std::size_t i=1;i+1<k.size();++i) w[i]=unitOf(sub(k[i+1],k[i-1]));
        Way o; o.from=int(from); o.to=int(to); o.group=group; for (std::size_t i=0;i+1<k.size();++i) { const double d=len(sub(k[i+1],k[i])), h=d*.39; const P a{k[i].x+w[i].x*h,k[i].y+w[i].y*h}, b{k[i+1].x-w[i+1].x*h,k[i+1].y-w[i+1].y*h}; const bool flat=std::fabs(cross(w[i],w[i+1]))<.03 && std::fabs(cross(w[i],unitOf(sub(k[i+1],k[i]))))<.03; const int n=flat ? std::max(1,int(d/8)) : std::clamp(int(d/1.6),3,14); for (int j=i ? 1 : 0;j<=n;++j) { const double t=double(j)/n, u=1-t; o.l.push_back({k[i].x*u*u*u+3*a.x*u*u*t+3*b.x*u*t*t+k[i+1].x*t*t*t,k[i].y*u*u*u+3*a.y*u*u*t+3*b.y*u*t*t+k[i+1].y*t*t*t}); } }
        if (len(sub(o.l.back(),o.l.front()))<.05) return false; const auto m=measure(o.l); o.length=float(m.back()); double most=0; for (std::size_t i=2;i<o.l.size();++i) { const P a=sub(o.l[i-1],o.l[i-2]), b=sub(o.l[i],o.l[i-1]); most=std::max(most,std::fabs(std::atan2(cross(a,b),dot(a,b)))/std::max((len(a)+len(b))*.5,.2)); }
        if (most>.55) return false;       // tighter than any car can turn
        const auto &x=ways_[from], &y=ways_[to]; o.speed=float(std::min({double(std::max(x.speed,y.speed)),std::sqrt(2.4/std::max(most,1e-3)),g.arms>2 && !g.lit && x.rank>y.rank ? 7. : 99.})); o.speed=std::max(o.speed,3.f); o.rank=x.rank; o.flags=std::uint8_t(Run::Turn|(g.lit ? Run::Lit : 0)|(g.arms>2 && turn>.45 ? Run::Right : 0)|(g.arms>2 && turn<-.45 ? Run::Left : 0));
        if (g.lit) o.phase=std::fabs(dot(w0,g.main))>.7071 ? 0 : 1; const Leg &e=x.legs.back(), &f=y.legs.front(); o.legs.assign(o.l.size()-1,{-1,0,1}); if (e.road>=0 && f.road>=0) { double s=0; for (std::size_t i=0;i+1<o.l.size();++i) { const double d=m[i+1]-m[i]; if (s<m.back()*.5) o.legs[i]={e.road,float(e.along+e.sign*(len(sub(x.l.back(),x.l[x.l.size()-2]))+s)),e.sign}; else o.legs[i]={f.road,float(f.along-f.sign*(m.back()-s)),f.sign}; s+=d; } }
        const int me=int(ways_.size()); ways_[from].next.push_back(me); o.next={int(to)}; ways_.push_back(std::move(o)); made.push_back(me); return true;
    }
    /// The map has streets that run into each other without meeting: the smaller one is not driven. And who waits at a line, or comes out of a crossing,
    /// is clear of those who turn there: false once nothing is in the way. last: what still is, is not driven.
    bool clash(bool last) {
        struct Dot { P p, w; int way; float s, half; bool high; int next=-1; }; bool any=false; constexpr double W=1.08, L=2.3;
        // Squares of six metres, a list in each: laid out up to nine times for a cell, a map of vectors took half the time of all its streets.
        double x0=1e18, y0=1e18, x1=-1e18, y1=-1e18; for (const auto& w:ways_) for (const auto& p:w.l) x0=std::min(x0,p.x), y0=std::min(y0,p.y), x1=std::max(x1,p.x), y1=std::max(y1,p.y); if (x1<x0) return false;
        const int wide=int((x1-x0)/6)+7, tall=int((y1-y0)/6)+7; const auto box=[&](double x, double y) { return std::size_t(std::clamp(int(std::floor((y-y0)/6))+3,0,tall-1))*std::size_t(wide)+std::size_t(std::clamp(int(std::floor((x-x0)/6))+3,0,wide-1)); };
        std::vector<std::pair<int,int>> near(std::size_t(wide)*std::size_t(tall),{-1,-1}); std::vector<Dot> dots;       // before the last time only a line in the way of a turn matters, not two turns or two lines
        for (int turn=0;turn<2;++turn) for (std::size_t k=0;k<ways_.size();++k) { auto& w=ways_[k]; if ((w.group>=0)!=bool(turn) || w.dead) continue; const auto m=measure(w.l); std::vector<Dot> mine; const int n=std::max(1,int(std::ceil(m.back()/1.5))); const double piece=m.back()/n;
            for (int i=0;i<n;++i) { const double s=(i+.5)*piece; P d; const P p=along(w.l,m,s,&d); std::size_t q=std::size_t(std::upper_bound(m.begin(),m.end(),s)-m.begin()); q=std::clamp<std::size_t>(q,1,w.l.size()-1); if (turn) { const auto on=[&](double x) { const auto& a=ways_[std::size_t(w.from)].l; const auto& b=ways_[std::size_t(w.to)].l; if (x<0) { const auto ma=measure(a); return along(a,ma,std::max(0.,ma.back()+x)); } if (x>m.back()) { const auto mb=measure(b); return along(b,mb,std::min(mb.back(),x-m.back())); } return along(w.l,m,x); }; const P a=on(s-1.4), b=on(s+1.4); d=unitOf(sub(b,a)); mine.push_back({{(a.x+b.x)*.5,(a.y+b.y)*.5},d,int(k),float(s),float(L),w.legs[q-1].road>=0}); } else mine.push_back({p,d,int(k),float(s),float(piece*.5),w.legs[q-1].road>=0}); }
            std::unordered_map<int,float> hits; if (turn || last) for (const auto& d:mine) for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i) for (int q=near[box(d.p.x+i*6,d.p.y+j*6)].first;q>=0;q=dots[std::size_t(q)].next) { const auto& e=dots[std::size_t(q)]; if (e.high!=d.high || e.way==int(k)) continue; const P o=sub(e.p,d.p); if (const double far=d.half+e.half+2*W; dot(o,o)>2*far*far) continue; const double c=std::fabs(dot(d.w,e.w)), x=std::fabs(cross(d.w,e.w)); if (std::fabs(dot(o,d.w))<d.half+e.half*c+W*x && std::fabs(cross(d.w,o))<W+e.half*x+W*c && std::fabs(dot(o,e.w))<e.half+d.half*c+W*x && std::fabs(cross(e.w,o))<W+d.half*x+W*c) hits.emplace(e.way,e.s); }
            for (const auto& [o,at]:hits) { auto& v=ways_[std::size_t(o)]; if (v.dead || w.dead) continue;
                if (turn && v.group>=0) { if (last && v.from!=w.from && std::find(w.cross.begin(),w.cross.end(),o)==w.cross.end()) w.cross.push_back(o), v.cross.push_back(int(k)); continue; }
                if (turn) { if (w.from==o || w.to==o) continue; const auto &from=ways_[std::size_t(w.from)], &to=ways_[std::size_t(w.to)]; if ((v.from==from.from && v.sect==from.sect) || (v.from==to.from && v.sect==to.sect)) { if (last && from.next.size()>1) { int left=0; for (const int q:from.next) left+=!ways_[std::size_t(q)].dead; w.dead=left>1; } continue; } if (last) { w.dead=true; continue; }
                    auto& s=sects_[std::size_t(v.sect)]; const int begin=s.node[0]==v.from ? 0 : 1; if (at>v.length*.5f) { if (s.back[1-begin]<12) s.back[1-begin]+=2, any=true; } else if (s.on[begin]<12) s.on[begin]+=2, any=true; continue; }
                if (w.sect==v.sect || !last) continue; const auto worth=[&](const Way& a) { return -a.rank*1000.+a.length; }; (worth(w)>worth(v) ? v : w).dead=true; }
            if (w.dead || (turn && !last)) continue; for (const auto& d:mine) { auto& q=near[box(d.p.x,d.p.y)]; const int n=int(dots.size()); dots.push_back(d); (q.first<0 ? q.first : dots[std::size_t(q.second)].next)=n; q.second=n; } }
        if (!last) return any;
        for (auto& w:ways_) if (w.group>=0 && (ways_[std::size_t(w.from)].dead || ways_[std::size_t(w.to)].dead)) w.dead=true;
        const auto gone=[&](std::vector<int>& v) { std::erase_if(v,[&](int i) { return ways_[std::size_t(i)].dead; }); }; for (auto& w:ways_) gone(w.next), gone(w.cross); return false;
    }
    /// Where the middle of a car is `s` metres along a way, and how it stands: both axles are on the way.
    std::pair<P,P> car(const Way& w, const std::vector<double>& m, double s, double half=1.4) const {
        const auto on=[&](double x) { if (w.group>=0 && x<0) { const auto& a=ways_[std::size_t(w.from)].l; const auto q=measure(a); return along(a,q,std::max(0.,q.back()+x)); } if (w.group>=0 && x>m.back()) { const auto& b=ways_[std::size_t(w.to)].l; const auto q=measure(b); return along(b,q,std::min(q.back(),x-m.back())); } return along(w.l,m,std::clamp(x,0.,m.back())); };
        const P a=on(s-half), b=on(s+half); return {{(a.x+b.x)*.5,(a.y+b.y)*.5},unitOf(sub(b,a))}; }
    /// Between walls where no car gets through nobody tries. A house right over the street has an arch.
    void walls() {
        fenced();
        const auto house=[&](P p) { return walled_(p.x/unit_,p.y/unit_); }; const auto close=walled_.within(3.1/unit_);
        for (auto& w:ways_) { if (w.dead) continue; const auto m=measure(w.l); const int n=std::max(1,int(m.back()*2)); for (int i=0;i<=n && !w.dead;++i) { const auto [p,d]=car(w,m,m.back()*i/n); if (!close(p.x/unit_,p.y/unit_)) continue; bool hit=false; for (const double u:{-2.8,-1.8,-.9,0.,.9,1.8,2.8}) for (const double v:{-1.05,-.72,-.4,.4,.72,1.05}) hit=hit || house({p.x+d.x*u-d.y*v,p.y+d.y*u+d.x*v}); if (!hit) continue; bool arch=false; for (double e=-9;e<=9;e+=1) arch=arch || house({p.x+d.x*e,p.y+d.y*e}); w.dead=!arch; } }
    }
    /// Nobody drives through the parapet of a bridge or the wall of a ramp, whether on it or beside it.
    void fenced() {
        struct Bar { P a, b; double low0, low1, top0, top1; }; std::vector<Bar> bars; std::unordered_map<std::uint32_t,std::vector<int>> near; const auto box=[](double x, double y) { return std::uint32_t(int(std::floor(y/12))+500)<<16|std::uint32_t((int(std::floor(x/12))+500)&0xffff); };
        const auto deck=fencesOf(c_,[&](std::array<double,2> a, std::array<double,2> b, double low0, double low1, double top0, double top1) { const Bar q{{a[0]*unit_,a[1]*unit_},{b[0]*unit_,b[1]*unit_},low0,low1,top0,top1}; const int n=1+int(len(sub(q.b,q.a))/6); std::uint32_t was=0; for (int k=0;k<=n;++k) { const auto g=box(q.a.x+(q.b.x-q.a.x)*k/n,q.a.y+(q.b.y-q.a.y)*k/n); if (!k || g!=was) near[g].push_back(int(bars.size())); was=g; } bars.push_back(q); });
        if (bars.empty()) return;
        struct Push { double s, by; };
        // How far aside a car has to keep at places along a way: nothing where it passes, 9 where it does not get by.
        const auto pushes=[&](const Way& w, double most, double half, double wide) { std::vector<Push> o; const auto m=measure(w.l); const int n=std::max(1,int(m.back())); for (int i=0;i<=n;++i) { const double s=m.back()*i/n; const auto [p,d]=car(w,m,s,half>4 ? 3.6 : 1.4); double high=0; if (!w.legs.empty()) { const std::size_t k=std::clamp<std::size_t>(std::size_t(std::upper_bound(m.begin(),m.end(),s)-m.begin()),1,w.legs.size())-1; const auto& g=w.legs[k]; if (g.road>=0) high=deck(g.road,g.along+g.sign*(s-m[k])); }
            const auto hit=[&](double by) { return barred(bars,near,box,{p.x-d.y*by,p.y+d.x*by},d,high,half,wide); }; if (!hit(0)) continue; double by=9; for (double q=.1;q<=most && by>8;q+=.1) for (const double side:{-1.,1.}) if (by>8 && !hit(q*side)) by=(q+.1)*side; o.push_back({s,by}); if (by>8) break; } return o; };
        // A lane too close to a wall gives way a little, gently and never at its ends, where others join; if that does not do, nobody drives there.
        constexpr double kMost=.8, kGentle=14;
        for (auto& w:ways_) { if (w.dead) continue; for (int again=0;again<3;++again) { const auto o=pushes(w,again ? .4 : kMost,2.8,.9); if (o.empty()) break; w.dead=again==2 || std::any_of(o.begin(),o.end(),[](const Push& q) { return q.by>8; }); if (w.dead) break;
                const auto m=measure(w.l); const double all=m.back(); const auto by=[&](double s) { double left=0, right=0; for (const auto& q:o) { const double t=std::clamp(1-std::max(std::fabs(s-q.s)-3,0.)/kGentle,0.,1.), v=q.by*t*t*(3-2*t); left=std::min(left,v); right=std::max(right,v); } const double e=std::clamp(std::min(s,all-s)/6,0.,1.); return (left+right)*e*e*(3-2*e); };
                std::vector<P> l; std::vector<Leg> legs; for (std::size_t i=0;i+1<w.l.size();++i) { const double n=m[i+1]-m[i]; const P d=unitOf(sub(w.l[i+1],w.l[i])); const bool bends=std::any_of(o.begin(),o.end(),[&](const Push& q) { return q.s>m[i]-kGentle-3 && q.s<m[i+1]+kGentle+3; }); const int parts=bends ? std::max(1,int(std::ceil(n/2))) : 1;
                    for (int k=0;k<parts;++k) { const double t=n*k/parts, v=by(m[i]+t); l.push_back({w.l[i].x+d.x*t-d.y*v,w.l[i].y+d.y*t+d.x*v}); if (i<w.legs.size()) { Leg g=w.legs[i]; g.along+=float(g.sign*t); legs.push_back(g); } } }
                l.push_back(w.l.back()); w.l=std::move(l); if (!w.legs.empty()) w.legs=std::move(legs); w.length=float(measure(w.l).back()); }
            if (!w.dead && !pushes(w,0,6.1,1.22).empty()) w.flags|=Run::Narrow; }
    }
    /// Whether a body so long and so wide, both halved, on a road of that height meets one of the bars.
    template <class B, class N, class F> static bool barred(const B& bars, const N& near, const F& box, P p, P d, double high, double half, double wide) {
        for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i) if (const auto k=near.find(box(p.x+i*12,p.y+j*12)); k!=near.end()) for (const int n:k->second) { const auto& q=bars[std::size_t(n)]; const P a{dot(sub(q.a,p),d),cross(d,sub(q.a,p))}, b{dot(sub(q.b,p),d),cross(d,sub(q.b,p))}; double t0=0, t1=1; for (const auto& [u,v,e]:{std::array{a.x,b.x-a.x,half},std::array{a.y,b.y-a.y,wide}}) { if (std::fabs(v)<1e-9) { if (std::fabs(u)>e) t1=-1; continue; } double x=(-e-u)/v, y=(e-u)/v; if (x>y) std::swap(x,y); t0=std::max(t0,x); t1=std::min(t1,y); }
            if (t0>t1) continue; const auto over=[&](double low, double top) { return high+.1<top-.05 && high+1.6>low+.05; }; if (over(std::lerp(q.low0,q.low1,t0),std::lerp(q.top0,q.top1,t0)) || over(std::lerp(q.low0,q.low1,t1),std::lerp(q.top0,q.top1,t1))) return true; }
        return false;
    }
    /// A curve that leaves the asphalt gets some: the kerb gives way to those who turn.
    void aprons() {
        struct Bit { P a, b; double half; }; std::unordered_map<std::uint32_t,std::vector<Bit>> near; const auto box=[](double x, double y) { return std::uint32_t(int(std::floor(y/16))+500)<<16|std::uint32_t((int(std::floor(x/16))+500)&0xffff); };
        for (const auto& r:c_.roads) if (r.way>=Motorway && r.way<=Service && !r.crossing) for (std::size_t i=1;i<r.line.size();++i) { const P a=at(r.line[i-1]), b=at(r.line[i]); const int n=1+int(len(sub(b,a))/8); std::vector<std::uint32_t> in; for (int k=0;k<=n;++k) for (int u=-1;u<=1;++u) for (int v=-1;v<=1;++v) { const auto q=box(a.x+(b.x-a.x)*k/n+u*16,a.y+(b.y-a.y)*k/n+v*16); if (std::find(in.begin(),in.end(),q)==in.end()) in.push_back(q), near[q].push_back({a,b,r.wide*.5}); } }
        std::unordered_map<std::uint32_t,std::vector<const Plan::Corner*>> round; for (const auto& k:c_.plan.corners) for (int u=-1;u<=1;++u) for (int v=-1;v<=1;++v) round[box(k.tip.x*unit_+u*16,k.tip.y*unit_+v*16)].push_back(&k);
        const auto on=[](const Bit& b, P p) { const P d=sub(b.b,b.a), e=sub(p,b.a); const double t=std::clamp(dot(d,e)/std::max(dot(d,d),1e-9),0.,1.); return len(sub(e,{d.x*t,d.y*t}))<b.half+.05; };
        Bit last{{1e9,1e9},{1e9,1e9},0};       // a car stands on one street with nearly all its corners
        const auto paved=[&](P p) { if (on(last,p)) return true; if (const auto k=near.find(box(p.x,p.y)); k!=near.end()) for (const auto& b:k->second) if (on(b,p)) { last=b; return true; }
            if (const auto k=round.find(box(p.x,p.y)); k!=round.end()) for (const auto* c:k->second) for (int i=0;i+1<Plan::Corner::N;++i) { const auto q=[&](Plan::At a) { return P{a.x*unit_,a.y*unit_}; }; const P t=q(c->tip), a=q(c->round[i]), b=q(c->round[i+1]); const double x=cross(sub(a,t),sub(p,t)), y=cross(sub(b,a),sub(p,a)), z=cross(sub(t,b),sub(p,b)); if ((x>=0 && y>=0 && z>=0) || (x<=0 && y<=0 && z<=0)) return true; } return false; };
        std::vector<Plan::Band> more; for (const auto& w:ways_) { if (w.dead || (w.group<0 && !w.legs.empty() && w.legs[0].road>=0)) continue; const auto m=measure(w.l); const int n=std::max(1,int(m.back())); for (int i=0;i<=n;++i) { const auto [p,d]=car(w,m,m.back()*i/n); bool off=false; for (const double u:{-2.6,0.,2.6}) for (const double v:{-1.,1.}) off=off || !paved({p.x+d.x*u-d.y*v,p.y+d.y*u+d.x*v}); if (!off) continue; Plan::Band b; b.at={p.x/unit_,p.y/unit_}; b.ux=float(d.x); b.uy=float(d.y); b.along=3.2f; b.across=1.35f; b.what=Plan::Apron; b.road=sects_[std::size_t(w.group<0 ? w.sect : ways_[std::size_t(w.to)].sect)].road; more.push_back(b); } }
        c_.plan.bands.insert(c_.plan.bands.end(),more.begin(),more.end());
        // Whether twelve metres of a bus get round there.
        for (auto& w:ways_) { if (w.dead) continue; const auto m=measure(w.l); const int n=std::max(1,int(m.back())); bool tight=false; for (int i=0;i<=n && !tight;++i) { const auto [p,d]=car(w,m,m.back()*i/n,3.6); for (const double u:{-6.2,-5.4,-3.,0.,3.,5.4,6.2}) for (const double v:{-1.28,1.28}) { const P q{p.x+d.x*u-d.y*v,p.y+d.y*u+d.x*v}; tight=tight || walled_(q.x/unit_,q.y/unit_) || !paved(q); } } if (tight) w.flags|=Run::Narrow; }
    }
    void send() {
        const double all=c_.metres; const auto inside=[&](P p) { return p.x>=0 && p.y>=0 && p.x<all && p.y<all; }; const std::uint32_t seed=mix(c_.x*73856093u^c_.y*19349663u); for (std::size_t k=0;k<ways_.size();++k) ways_[k].id=mix(seed+std::uint32_t(k)*2654435761u)|1u;
        std::vector<bool> own(groups_.size()); for (std::size_t i=0;i<groups_.size();++i) own[i]=inside(groups_[i].mid);
        const auto group=[&](int node) { return nodes_[std::size_t(node)].group; };
        for (std::size_t k=0;k<ways_.size();++k) { auto& w=ways_[k]; if (w.dead) continue; Run t; t.id=w.id; t.speed=w.speed; t.flags=w.flags; t.phase=w.phase; t.rank=w.rank; t.kit=kit_; std::vector<P> l=w.l; std::vector<Leg> legs=w.legs; float skip=0;
            if (w.group>=0) { if (!own[std::size_t(w.group)]) continue; if (!inside(ways_[std::size_t(w.to)].l.front())) t.flags|=Run::OpenEnd;       // the street begins in the next cell
                t.way=std::uint8_t(c_.roads[std::size_t(sects_[std::size_t(ways_[std::size_t(w.to)].sect)].road)].way); }
            else {        // a street is cut where the cell ends; the next cell has the rest
                t.way=std::uint8_t(c_.roads[std::size_t(sects_[std::size_t(w.sect)].road)].way); std::vector<P> in; std::vector<Leg> of; bool cut=false; double s=0;
                for (std::size_t i=0;i+1<l.size();++i) { const P a=l[i], b=l[i+1]; const double n=len(sub(b,a)); double t0=0, t1=1; for (const auto [p,d]:{std::pair{a.x,b.x-a.x},std::pair{a.y,b.y-a.y}}) { if (std::fabs(d)<1e-9) { if (p<0 || p>=all) t1=-1; continue; } double u=-p/d, v=(all-p)/d; if (u>v) std::swap(u,v); t0=std::max(t0,u); t1=std::min(t1,v); }
                    if (t1-t0<1e-6) { if (!in.empty()) { cut=true; break; } s+=n; continue; } const auto q=[&](double u) { return P{a.x+(b.x-a.x)*u,a.y+(b.y-a.y)*u}; }; if (in.empty()) { in.push_back(q(t0)); skip=float(s+n*t0); if (skip>.01f) t.flags|=Run::OpenStart; } Leg g=legs[i]; g.along+=float(g.sign*n*t0); in.push_back(q(t1)); of.push_back(g); s+=n; if (t1<1-1e-6) { cut=true; break; } }
                if (in.size()<2) continue; if (cut) t.flags|=Run::OpenEnd; l=std::move(in); legs=std::move(of);
                const auto& n0=nodes_[std::size_t(w.from)]; const auto& n1=nodes_[std::size_t(w.to)]; if (!own[std::size_t(group(w.from))] || n0.open) t.flags|=Run::OpenStart; if (!own[std::size_t(group(w.to))] || n1.open) t.flags|=Run::OpenEnd; }
            const auto m=measure(l); t.length=float(m.back()); if (t.length<.3f) continue; if (!(t.flags&Run::OpenEnd)) for (const int n:w.next) t.next.push_back(ways_[std::size_t(n)].id); for (const int n:w.cross) t.cross.push_back(ways_[std::size_t(n)].id); for (const float q:w.keep) t.keep.push_back(q-skip);
            double s=0; for (std::size_t i=0;i+1<l.size();++i) { const P a=l[i], b=l[i+1]; const double n=len(sub(b,a)); if (n<.01) continue; const int parts=std::max(1,int(std::ceil(n/9))); for (int j=0;j<parts;++j) { Course q; const double u=double(j)/parts; q.at={std::int32_t(std::lround((a.x+(b.x-a.x)*u)/unit_)),std::int32_t(std::lround((a.y+(b.y-a.y)*u)/unit_))}; q.dx=float((b.x-a.x)/n); q.dy=float((b.y-a.y)/n); q.road=legs[i].road; q.along=float(legs[i].along+legs[i].sign*n*u); q.lane.s=float(s+n*u); q.lane.run=float(n/parts); q.lane.id=w.id; q.lane.way=t.way; q.lane.kit=kit_; if (!t.at.x && !t.at.y) t.at=q.at; c_.lanes.push_back(q); } s+=n; }
            c_.tracks.push_back(std::move(t)); }
        // Stop lines, and signals at the kerb by them.
        for (std::size_t k=0;k<sects_.size();++k) { const auto& s=sects_[k]; if (s.inner || s.dead) continue; const auto& r=c_.roads[std::size_t(s.road)]; Road as=r; as.single=s.one; const Share h=share(as,left_);
            for (int e=0;e<2;++e) { if (s.lane[1-e].empty()) continue; const auto& g=groups_[std::size_t(group(s.node[e]))]; if (g.arms<3) continue; bool wide=false; for (const int n:s.lane[1-e]) for (const int o:ways_[std::size_t(n)].next) wide|=!ways_[std::size_t(o)].cross.empty() && (g.lit || ways_[std::size_t(o)].rank>Secondary || g.wide>s.half*2+.4f);
                if (!wide) continue; P w; const double d=e ? s.s.back()-s.stop[e]+.35 : s.stop[e]-.35; const P p=along(s.l,s.s,d,&w); double lo=1e9, hi=-1e9; for (int i=0;i<h.lanes;++i) if (h.back(i,left_)==(e==0)) lo=std::min(lo,h.middle(i)-h.lane*.5), hi=std::max(hi,h.middle(i)+h.lane*.5); if (hi<lo) continue;
                std::size_t leg=1; while (leg+1<s.s.size() && s.s[leg]<d) ++leg; if (s.legs[leg-1].road>=0) continue; const double mid=(lo+hi)*.5; if ((g.lit || s.half>2.9f) && !r.paved) band(Plan::Stop,{p.x-w.y*mid,p.y+w.x*mid},w,.2,(hi-lo)*.5-.15,s.road);
                if (g.lit && r.way<=Living) { Plan::Light o; const P go=e ? w : P{-w.x,-w.y}; const double side=left_ ? -1 : 1, off=s.half+.55; o.at={(p.x-go.y*off*side)/unit_,(p.y+go.x*off*side)/unit_}; o.dx=float(go.x); o.dy=float(go.y); const auto q=g.main; o.phase=std::fabs(dot(go,q))>.7071 ? 0 : 1; o.across=float(s.stop[e]+s.trim[e]+1); c_.plan.lights.push_back(o); } } }
        for (const auto& g:groups_) if (g.arms>2) c_.plan.joints.push_back({{g.mid.x/unit_,g.mid.y/unit_},g.wide});
    }
};
} // namespace detail
} // namespace genesis::town
