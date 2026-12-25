#pragma once
// GENESIS creature, how a limb grows out of the trunk: one closed skin instead of a tube stuck into another.
//
// The trunk and every limb are laid out as sheets of their own (Creature.h), each with its own place in the pictures. Two sheets that only lie
// on one another come apart as soon as the limb swings: a slit opens on one side, and on the other they cut through each other. So the trunk
// loses the squares a limb comes out of, and the first rows of the limb are drawn anew from the rim of that hole down to the first ring that is
// clear of the trunk. The points of the rim belong to both, with one place, one normal and one set of weights: nothing can open there,
// whatever the bones do. Then the weights near the rim are spread along the skin, so that it bends over a hand's breadth and not in a crease.
//
// Included by Creature.h.

namespace aiverse::genesis::creature::detail {

/// Share of a sheet where a piece of its picture covers over four times the skin it was drawn for.
inline double drawn(const Sheet& s) { double all=0, bad=0; for (const auto& f:s.faces) { const Point &p=s.points[std::size_t(f[0])], &q=s.points[std::size_t(f[1])], &r=s.points[std::size_t(f[2])]; const double area=len(cross(q.p-p.p,r.p-p.p)), flat=std::fabs((double(q.v)-p.v)*(double(r.u)-p.u)-(double(r.v)-p.v)*(double(q.u)-p.u))*s.round*s.long_; all+=area; if (area>4*flat) bad+=area; } return bad/std::max(all,1e-12); }

/// The trunk of one copy while limbs are let into it.
class Weld {
public:
    using Face=std::array<int,3>;
    /// inner: how far each point of the trunk's own surface is from the limb, by limb; below 0 it is covered by it.
    explicit Weld(Sheet& trunk) : t_(trunk), rows_(trunk.rows-1), cols_(trunk.cols-1), taken_(std::size_t(rows_*cols_),-1) {}

    /// Takes the squares that limb `own` covers. inside[i]: distance of point i of the trunk to the limb.
    void cut(int own, const std::vector<double>& inside) {
        std::vector<char> in(taken_.size(),0); const auto free=[&](int q) { return taken_[std::size_t(q)]<0 && row(q)>0 && row(q)+1<rows_; }; double best=1e18; int nearest=-1;
        for (int q=0;q<int(in.size());++q) { if (!free(q)) continue; double sum=0; bool any=false; for (int c:corners(q)) { sum+=inside[std::size_t(c)]; any|=inside[std::size_t(c)]<0; } in[std::size_t(q)]=any; if (sum<best) { best=sum; nearest=q; } }
        if (nearest<0) { holes_.push_back({own,{}}); return; }
        // One piece, the largest, without islands in it and without squares that only touch at a corner.
        const auto spread=[&](int from, char kind, std::vector<int>& mark, int id) { std::vector<int> way{from}; mark[std::size_t(from)]=id; for (std::size_t i=0;i<way.size();++i) for (int n:beside(way[i])) if (n>=0 && mark[std::size_t(n)]<0 && in[std::size_t(n)]==kind) { mark[std::size_t(n)]=id; way.push_back(n); } return int(way.size()); };
        const auto largest=[&](char kind) { std::vector<int> mark(in.size(),-1); int ids=0, most=0, best_=-1; for (int q=0;q<int(in.size());++q) if (mark[std::size_t(q)]<0 && in[std::size_t(q)]==kind) { const int n=spread(q,kind,mark,ids); if (n>most) { most=n; best_=ids; } ++ids; } return std::pair{mark,best_}; };
        if (std::find(in.begin(),in.end(),1)==in.end()) in[std::size_t(nearest)]=1;
        { const auto [mark,keep]=largest(1); for (std::size_t q=0;q<in.size();++q) if (in[q] && mark[q]!=keep) in[q]=0; }
        for (int round=0;round<8;++round) { bool changed=false;
            { const auto [mark,keep]=largest(0); for (std::size_t q=0;q<in.size();++q) if (!in[q] && mark[q]!=keep && free(int(q))) { in[q]=1; changed=true; } }
            for (int i=1;i<rows_;++i) for (int j=0;j<cols_;++j) { const int a=at(i-1,j-1), b=at(i-1,j), c=at(i,j-1), d=at(i,j); const bool A=in[std::size_t(a)], B=in[std::size_t(b)], C=in[std::size_t(c)], D=in[std::size_t(d)]; if (A==D && B==C && A!=B) for (int q:{a,b,c,d}) if (!in[std::size_t(q)] && free(q)) { in[std::size_t(q)]=1; changed=true; break; } }
            if (!changed) break; }
        std::vector<int> all; for (std::size_t q=0;q<in.size();++q) if (in[q]) { taken_[q]=own; all.push_back(int(q)); } holes_.push_back({own,rim(in)});
    }
    /// The rim of the hole of a limb: points of the trunk, round once, the first not repeated.
    const std::vector<int>& rim(int own) const { for (const auto& h:holes_) if (h.own==own) return h.rim; static const std::vector<int> none; return none; }
    /// Steps of the squares are smoothed away: each point of a rim goes half way to between its neighbours. put(point, place, number) lays it on the skin again.
    template<class Put> void round(int times, Put put) {
        std::vector<int> seen(t_.points.size(),0); for (const auto& h:holes_) for (int i:h.rim) ++seen[std::size_t(i)];
        for (int k=0;k<times;++k) for (const auto& h:holes_) { const int n=int(h.rim.size()); if (n<6) continue; std::vector<V> to; for (int i=0;i<n;++i) { const V a=t_.points[std::size_t(h.rim[std::size_t((i+n-1)%n)])].p, b=t_.points[std::size_t(h.rim[std::size_t(i)])].p, c=t_.points[std::size_t(h.rim[std::size_t((i+1)%n)])].p; to.push_back(mix(b,(a+c)*.5,.5)); }
            for (int i=0;i<n;++i) { const int p=h.rim[std::size_t(i)]; if (seen[std::size_t(p)]==1) t_.points[std::size_t(p)].p=to[std::size_t(i)]; } }
        for (const auto& h:holes_) for (int p:h.rim) if (seen[std::size_t(p)]) { seen[std::size_t(p)]=0; put(t_.points[std::size_t(p)],t_.points[std::size_t(p)].p,p); if (p%t_.cols==0) { Point& twin=t_.points[std::size_t(p+cols_)]; const float v=twin.v; twin=t_.points[std::size_t(p)]; twin.v=v; } }
    }
    /// Draws the first rows of a limb anew from the rim to row `clear`. leaves: where each of its columns comes out of the trunk; lay(place): the nearest
    /// place on the skin; put(point, place, u) finishes a point. even: rows at equal steps, for a hide with a pattern of its own.
    template<class Lay, class Put> void join(Sheet& s, int own, int clear, const std::vector<V>& leaves, bool even, Lay lay, Put put) const {
        const auto& r=rim(own); const int n=int(r.size()), C=s.cols-1; if (n<3) return; const auto ring=[&](int i, int j) -> Point& { return s.points[std::size_t(i*s.cols+j)]; };
        // Which way round: so that the triangles go on over the rim, outside after outside.
        const auto winds=[](const Sheet& q, int from) { double all=0; for (int i=from;i+1<q.rows;++i) for (int j=0;j+1<q.cols;++j) { const Point &a=q.points[std::size_t(i*q.cols+j)], &b=q.points[std::size_t((i+1)*q.cols+j)], &c=q.points[std::size_t(i*q.cols+j+1)]; all+=dot(cross(b.p-a.p,c.p-a.p),a.n+b.n+c.n); } return all<0; };
        const int step=winds(t_,0)==winds(s,clear) ? 1 : -1;
        // The rim and the ends of the columns are two closed lines side by side; of all bands of triangles between them the one with the shortest struts is taken.
        const auto there=[&](int start, int i) -> const V& { return t_.points[std::size_t(r[std::size_t(((start+step*i)%n+n)%n)])].p; }; std::vector<std::pair<double,int>> tries; for (int i=0;i<n;++i) tries.push_back({len(there(i,0)-leaves[0]),i}); std::sort(tries.begin(),tries.end()); tries.resize(std::min<std::size_t>(tries.size(),6));
        double least=1e300; int first=0; std::vector<std::array<int,2>> band; for (const auto& [far,start]:tries) { std::vector<double> cost(std::size_t((n+1)*(C+1)),1e300); const auto at=[&](int i, int j) -> double& { return cost[std::size_t(i*(C+1)+j)]; }; at(0,0)=0; for (int i=0;i<=n;++i) for (int j=0;j<=C;++j) if (i || j) { const V d=there(start,i)-leaves[std::size_t(j%C)]; at(i,j)=dot(d,d)+std::min(i ? at(i-1,j) : 1e300,j ? at(i,j-1) : 1e300); }
            if (at(n,C)>=least) continue; least=at(n,C); first=start; band.assign(1,{n,C}); for (int i=n,j=C;i || j;) { if (!j || (i && at(i-1,j)<=at(i,j-1))) --i; else --j; band.push_back({i,j}); } std::reverse(band.begin(),band.end()); }
        std::vector<int> loop; for (int i=0;i<=n;++i) loop.push_back(((first+step*i)%n+n)%n);
        std::vector<double> v(std::size_t(n+1),0); { std::vector<int> met(v.size(),0); for (const auto& [i,j]:band) { v[std::size_t(i)]+=double(j)/C; ++met[std::size_t(i)]; } for (int i=0;i<=n;++i) v[std::size_t(i)]=mix(v[std::size_t(i)]/met[std::size_t(i)],double(i)/n,.05); v.front()=0; v.back()=1; for (int k=0;k<4;++k) { const auto was=v; for (int i=1;i<n;++i) v[std::size_t(i)]=.5*was[std::size_t(i)]+.25*(was[std::size_t(i-1)]+was[std::size_t(i+1)]); } }
        for (int j=0;j<s.cols;++j) { const double x=double(j)/C; int k=0; while (k+2<int(v.size()) && v[std::size_t(k+1)]<x) ++k; const double f=std::clamp((x-v[std::size_t(k)])/std::max(v[std::size_t(k+1)]-v[std::size_t(k)],1e-9),0.,1.); const Point& a=point(r,loop[std::size_t(k)]); const Point& b=point(r,loop[std::size_t(k+1)]); Point o=f<.5 ? a : b; o.p=mix(a.p,b.p,f); o.n=unit(mix(a.n,b.n,f)); o.open=float(mix(a.open,b.open,f)); o.u=0; o.v=float(x); ring(0,j)=o; }
        relax(s,1,clear,4,lay); if (even) spread(s,clear,lay);
        for (int i=1;i<clear;++i) { for (int j=0;j<C;++j) { const float u=float(i)/float(s.rows-1); put(ring(i,j),ring(i,j).p,u); ring(i,j).u=u; ring(i,j).v=float(j)/float(C); } ring(i,C)=ring(i,0); ring(i,C).v=1; }
        // The first row has moved since: the band goes from each point of the rim to what now lies under it, in space and in the picture alike.
        { double round=0; for (int j=0;j<C;++j) round+=len(ring(0,j+1).p-ring(0,j).p); std::vector<double> cost(std::size_t((n+1)*(C+1)),1e300); const auto at=[&](int i, int j) -> double& { return cost[std::size_t(i*(C+1)+j)]; }; at(0,0)=0; for (int i=0;i<=n;++i) for (int j=0;j<=C;++j) if (i || j) { const V d=point(r,loop[std::size_t(i)]).p-ring(1,j).p; const double off=(v[std::size_t(i)]-double(j)/C)*round; at(i,j)=dot(d,d)+off*off+std::min(i ? at(i-1,j) : 1e300,j ? at(i,j-1) : 1e300); }
            band.assign(1,{n,C}); for (int i=n,j=C;i || j;) { if (!j || (i && at(i-1,j)<=at(i,j-1))) --i; else --j; band.push_back({i,j}); } std::reverse(band.begin(),band.end()); }
        // The squares below, and a band of triangles between the rim, with as many points as the hole has, and the first row.
        s.faces.clear(); s.rim.clear(); const int base=int(s.points.size()); for (int i=0;i<=n;++i) { Point o=point(r,loop[std::size_t(i)]); o.u=0; o.v=float(v[std::size_t(i)]); s.points.push_back(o); s.rim.push_back(r[std::size_t(loop[std::size_t(i)])]); }
        for (std::size_t k=1;k<band.size();++k) { const auto [i,j]=band[k-1]; if (band[k][0]>i) s.faces.push_back({base+i,s.cols+j,base+i+1}); else s.faces.push_back({base+i,s.cols+j,s.cols+j+1}); }
        for (int i=1;i+1<s.rows;++i) for (int j=0;j<C;++j) square(s,i,j); close(s,s.rows-1); s.root=float(clear)/float(s.rows-1);
    }
    /// Lays the first rows at equal steps from the rim to row `clear`, column by column: a long square there would smear the pictures over itself.
    template<class Lay> static void spread(Sheet& s, int clear, Lay lay) {
        std::vector<V> way(std::size_t(clear+1)); std::vector<double> far(way.size(),0); for (int j=0;j+1<s.cols;++j) {
            for (int i=0;i<=clear;++i) { way[std::size_t(i)]=s.points[std::size_t(i*s.cols+j)].p; if (i) far[std::size_t(i)]=far[std::size_t(i-1)]+len(way[std::size_t(i)]-way[std::size_t(i-1)]); }
            int q=0; for (int i=1;i<clear;++i) { const double want=far.back()*i/clear; while (q+1<clear && far[std::size_t(q+1)]<want) ++q; s.points[std::size_t(i*s.cols+j)].p=lay(mix(way[std::size_t(q)],way[std::size_t(q+1)],std::clamp((want-far[std::size_t(q)])/std::max(far[std::size_t(q+1)]-far[std::size_t(q)],1e-9),0.,1.))); } }
        for (int i=1;i<clear;++i) s.points[std::size_t(i*s.cols+s.cols-1)]=s.points[std::size_t(i*s.cols)]; }
    /// Evens out rows [from, to) of a sheet along the skin.
    template<class Lay> static void relax(Sheet& s, int from, int to, int times, Lay lay) {
        const int C=s.cols-1; const auto ring=[&](int i, int j) -> V& { return s.points[std::size_t(i*s.cols+j)].p; };
        for (int k=0;k<times;++k) for (int i=from;i<to;++i) { for (int j=0;j<C;++j) { const V even=(ring(i-1,j)+ring(i+1,j))*.35+(ring(i,(j+C-1)%C)+ring(i,(j+1)%C))*.15; ring(i,j)=lay(mix(ring(i,j),even,.7)); } ring(i,C)=ring(i,0); } }
    /// What is left of the trunk, closed at both ends.
    void finish() { t_.faces.clear(); for (int i=0;i<rows_;++i) for (int j=0;j<cols_;++j) if (taken_[std::size_t(i*cols_+j)]<0) square(t_,i,j); close(t_,0); close(t_,rows_); }
    static void whole(Sheet& s) { Weld w(s); w.finish(); }

    /// Spreads the weights along the skin on both sides of the rims. reach: metres; held(point): one that keeps its own.
    template<class Held> static void soften(std::vector<Sheet>& all, const std::vector<int>& limbs, int bones, const std::vector<double>& reach, Held held) {
        struct Node { int sheet, point; }; std::vector<Node> nodes; std::vector<std::vector<int>> of(limbs.size()+1); const auto sheet=[&](std::size_t k) -> Sheet& { return all[k ? std::size_t(limbs[k-1]) : 0]; };
        for (std::size_t k=0;k<of.size();++k) { const Sheet& s=sheet(k); of[k].resize(s.points.size()); for (int i=0;i<s.rows*s.cols;++i) { if (i%s.cols==s.cols-1) { of[k][std::size_t(i)]=of[k][std::size_t(i-s.cols+1)]; continue; } of[k][std::size_t(i)]=int(nodes.size()); nodes.push_back({int(k),i}); } for (std::size_t i=0;i<s.rim.size();++i) of[k][std::size_t(s.rows*s.cols)+i]=of[0][std::size_t(s.rim[i])]; }
        const std::size_t n=nodes.size(); std::vector<std::vector<int>> near(n); for (std::size_t k=0;k<of.size();++k) for (const auto& f:sheet(k).faces) for (int e=0;e<3;++e) { const int a=of[k][std::size_t(f[std::size_t(e)])], b=of[k][std::size_t(f[std::size_t((e+1)%3)])]; if (a!=b) { near[std::size_t(a)].push_back(b); near[std::size_t(b)].push_back(a); } }
        const auto place=[&](int i) -> Point& { return sheet(std::size_t(nodes[std::size_t(i)].sheet)).points[std::size_t(nodes[std::size_t(i)].point)]; };
        // How far every point is from the nearest rim, along the skin, as a share of the reach there.
        std::vector<double> far(n,1e9), wide(n,1); std::vector<int> open; for (std::size_t k=1;k<of.size();++k) for (int i:sheet(k).rim) { const int a=of[0][std::size_t(i)]; if (far[std::size_t(a)]>0) open.push_back(a); far[std::size_t(a)]=0; wide[std::size_t(a)]=reach[k-1]; }
        for (std::size_t i=0;i<open.size();++i) { const int a=open[i]; for (int b:near[std::size_t(a)]) { const double d=far[std::size_t(a)]+len(place(a).p-place(b).p)/wide[std::size_t(a)]; if (d<1 && d<far[std::size_t(b)]-1e-9) { far[std::size_t(b)]=d; wide[std::size_t(b)]=wide[std::size_t(a)]; open.push_back(b); } } }
        std::vector<int> moved; for (std::size_t a=0;a<n;++a) if (far[a]<1 && !near[a].empty() && !held(place(int(a)))) moved.push_back(int(a)); if (moved.empty()) return;
        std::vector<float> w(n*std::size_t(bones),0), next; for (std::size_t a=0;a<n;++a) for (int k=0;k<4;++k) w[a*std::size_t(bones)+place(int(a)).joint[k]]+=place(int(a)).weight[k]; next=w; double edge=0, own=0; for (int a:moved) { double e=0; for (int b:near[std::size_t(a)]) e+=len(place(a).p-place(b).p); edge+=e/double(near[std::size_t(a)].size()); own+=wide[std::size_t(a)]; }
        const int times=std::clamp(int(std::lround(.5*(own/edge)*(own/edge))),2,40); for (int k=0;k<times;++k) { for (int a:moved) { const auto& q=near[std::size_t(a)]; const double much=.7*(1-far[std::size_t(a)]*far[std::size_t(a)]); for (int b=0;b<bones;++b) { float s=0; for (int i:q) s+=w[std::size_t(i)*std::size_t(bones)+std::size_t(b)]; float& o=next[std::size_t(a)*std::size_t(bones)+std::size_t(b)]; o=float(mix(double(w[std::size_t(a)*std::size_t(bones)+std::size_t(b)]),double(s)/double(q.size()),much)); } } std::swap(w,next); for (int a:moved) std::copy_n(&w[std::size_t(a)*std::size_t(bones)],bones,&next[std::size_t(a)*std::size_t(bones)]); }
        std::vector<char> set(n,0); for (int a:moved) { set[std::size_t(a)]=1; Point& o=place(a); std::vector<std::pair<float,int>> by; for (int b=0;b<bones;++b) if (const float x=w[std::size_t(a)*std::size_t(bones)+std::size_t(b)];x>0) by.push_back({x,b}); std::sort(by.begin(),by.end(),[](const auto& x, const auto& y) { return x.first>y.first || (x.first==y.first && x.second<y.second); }); if (by.size()>4) by.resize(4); float sum=0; for (const auto& x:by) sum+=x.first; for (std::size_t i=0;i<4;++i) { o.joint[i]=i<by.size() ? std::uint8_t(by[i].second) : 0; o.weight[i]=i<by.size() ? by[i].first/sum : 0; } }
        for (std::size_t k=0;k<of.size();++k) { Sheet& s=sheet(k); for (std::size_t i=0;i<s.points.size();++i) { const int a=of[k][i]; if (!set[std::size_t(a)] && k && i<std::size_t(s.rows*s.cols)) continue; const Point& o=place(a); std::copy_n(o.joint,4,s.points[i].joint); std::copy_n(o.weight,4,s.points[i].weight); } }
    }

private:
    struct Hole { int own; std::vector<int> rim; };
    Sheet& t_; int rows_, cols_; std::vector<int> taken_; std::vector<Hole> holes_;
    int row(int q) const { return q/cols_; }
    int at(int i, int j) const { return i*cols_+(j%cols_+cols_)%cols_; }
    std::array<int,4> beside(int q) const { const int i=q/cols_, j=q%cols_; return {i ? at(i-1,j) : -1,i+1<rows_ ? at(i+1,j) : -1,at(i,j-1),at(i,j+1)}; }
    int spot(int i, int j) const { return i*t_.cols+(j%cols_+cols_)%cols_; }
    std::array<int,4> corners(int q) const { const int i=q/cols_, j=q%cols_; return {spot(i,j),spot(i,j+1),spot(i+1,j),spot(i+1,j+1)}; }
    const Point& point(const std::vector<int>& r, int i) const { return t_.points[std::size_t(r[std::size_t(i)])]; }
    std::vector<int> rim(const std::vector<char>& in) const {
        std::vector<std::pair<int,int>> edges; for (int q=0;q<int(in.size());++q) if (in[std::size_t(q)]) { const auto b=beside(q); const auto c=corners(q); const std::pair<int,int> side[]{{c[0],c[1]},{c[3],c[2]},{c[2],c[0]},{c[1],c[3]}}; for (int k=0;k<4;++k) if (b[std::size_t(k)]<0 || !in[std::size_t(b[std::size_t(k)])]) edges.push_back(side[k]); }
        std::vector<int> best; while (!edges.empty()) { std::vector<int> o{edges.back().first}; int to=edges.back().second; edges.pop_back(); while (to!=o.front()) { o.push_back(to); const auto e=std::find_if(edges.begin(),edges.end(),[&](const auto& x) { return x.first==to; }); if (e==edges.end()) break; to=e->second; edges.erase(e); } if (o.size()>best.size()) best=o; } return best; }
    static void square(Sheet& s, int i, int j) { const int q=i*s.cols+j, w=q+s.cols; s.faces.push_back({q,w,q+1}); s.faces.push_back({q+1,w,w+1}); }
    static void close(Sheet& s, int i) { const int q=i*s.cols, C=s.cols-1; for (int j=1;j+1<C;++j) s.faces.push_back({q,i ? q+j+1 : q+j,i ? q+j : q+j+1}); }
};

} // namespace aiverse::genesis::creature::detail
