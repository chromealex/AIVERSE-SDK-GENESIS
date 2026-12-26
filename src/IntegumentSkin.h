#pragma once
// GENESIS: the pictures of a skin grown over any body (Integument.h). The hide itself, its marks, scutes, wrinkles and hair, is that of the beasts
// (CreatureSkin.h), a function of place; here it is laid on a free mesh, face by face, with what a mesh of any shape needs: the pictures go on a few pixels
// past every edge, so that no seam shows, and over each joint lie the folds it bends in.
#include "CreatureSkin.h"
#include "Integument.h"

namespace aiverse::genesis::integument {
using creature::Skin;

namespace detail {
/// Folds over the joints of the limbs: how strong at a place of the skin and which of them, counted in turns.
struct Folds {
    struct Joint { V at, along; double r; }; std::vector<Joint> joints;
    explicit Folds(const Made& m, const Form& f) { const auto& b=f.bones; for (std::size_t i=0;i<b.size();++i) { const int up=b[i].parent; if (up<0 || len(b[std::size_t(up)].b-b[i].a)>b[i].ra*.8) continue; (void)m; joints.push_back({b[i].a,unit(unit(b[i].b-b[i].a)+unit(b[std::size_t(up)].b-b[std::size_t(up)].a)),std::max(b[i].ra,1e-9)}); } }
    void at(V p, V n, float& much, float& turn) const { much=0; turn=0; double best=1.9; for (const auto& j:joints) { const V d=p-j.at; const double q=len(d)/j.r; if (q>=best) continue; best=q; turn=float(dot(d,j.along)/j.r*2.4); much=float(smooth(1.9,1.1,q)*std::sqrt(std::max(0.,1-std::pow(dot(n,j.along),2.)))); } }
};
} // namespace detail

/// Paints a grown body (make() above) and gives every piece of it its place in the pictures. size: their side, 1024 for a desktop, 512 for a phone. tall: takes the height of the skin, metres, 0 where there is none.
inline Skin paint(Made& m, const Form& f, int size=1024, std::vector<float>* tall=nullptr) {
    using namespace detail; using creature::Sheet; using creature::Point; Body& b=m.body; const auto& G=b.genome; const Cut& near=m.cuts[0]; const auto& mesh=b.copies[0][0]; const std::size_t n=near.corners.size();
    // A place for every chart, among the horns, lids and plates.
    Body t; t.genome=b.genome; t.size=b.size; t.eyes=b.eyes; t.nostrils=b.nostrils; t.mouth=b.mouth; t.headAt=b.headAt; t.eye=b.eye; std::vector<int> of; t.copies.resize(1); auto& all=t.copies[0]; for (std::size_t c=0;c<m.charts.size();++c) { const auto& q=m.charts[c]; if (q.like>=0 || q.long_<=0) continue; Sheet s; s.limb=creature::detail::kMesh; s.rows=s.cols=2; s.points.resize(4); for (auto& p:s.points) p.p={1e6*double(c+1),0,0}; s.long_=q.long_; s.round=q.round; of.push_back(int(c)); all.push_back(std::move(s)); }
    for (std::size_t i=1;i<b.copies[0].size();++i) all.push_back(b.copies[0][i]);
    std::vector<std::vector<int>> faces(m.charts.size()); for (std::size_t i=0;i<near.faces.size();++i) faces[std::size_t(near.corners[std::size_t(near.faces[i][0])].chart)].push_back(int(i));
    for (std::size_t c=0;c<m.charts.size();++c) if (const int q=m.charts[c].like;q>=0) faces[std::size_t(q)].insert(faces[std::size_t(q)].end(),faces[c].begin(),faces[c].end());      // the other of a pair is cut into other triangles and fills what the first leaves open
    const Folds folds(m,f); std::vector<float> much(n), turn(n); std::vector<double> X(n), Y(n); for (std::size_t i=0;i<n;++i) folds.at(mesh.points[i].p,m.broad[std::size_t(near.corners[i].point)],much[i],turn[i]);
    struct Metres { float x=0, y=0, lean=0, area=0; }; std::vector<Metres> pixel(n); std::vector<int> face; std::vector<float> k1, k2;
    const auto draw=[&](const Sheet& s, const creature::detail::Hide& hide, Skin& o, std::vector<float>& high, std::vector<std::uint8_t>& used) {
        const int c=of[std::size_t(&s-all.data())]; const auto& chart=m.charts[std::size_t(c)]; const int x0=int(s.x)-3, y0=int(s.y)-3, w=int(s.w)+6, h=int(s.h)+6; const auto& own=faces[std::size_t(c)]; face.assign(std::size_t(w)*h,-1); k1.assign(face.size(),0); k2.assign(face.size(),0);
        for (int i:own) for (int v:near.faces[std::size_t(i)]) { const auto& p=mesh.points[std::size_t(v)]; X[std::size_t(v)]=s.x+p.v*s.w-x0; Y[std::size_t(v)]=s.y+p.u*s.h-y0; pixel[std::size_t(v)]={}; }
        struct Flat { double a11,a12,a21,a22,x,y; bool ok; }; std::vector<Flat> flat(own.size()); const auto P=[&](int v) { return mesh.points[std::size_t(v)].p; };
        for (std::size_t i=0;i<own.size();++i) { const auto& t3=near.faces[std::size_t(own[i])]; const double ax=X[std::size_t(t3[0])], ay=Y[std::size_t(t3[0])], bx=X[std::size_t(t3[1])]-ax, by=Y[std::size_t(t3[1])]-ay, cx=X[std::size_t(t3[2])]-ax, cy=Y[std::size_t(t3[2])]-ay, D=bx*cy-by*cx; Flat& q=flat[i]; q.x=ax; q.y=ay; q.ok=std::fabs(D)>1e-7; if (!q.ok) continue; q.a11=cy/D; q.a12=-cx/D; q.a21=-by/D; q.a22=bx/D;
            const V e=P(t3[1])-P(t3[0]), g=P(t3[2])-P(t3[0]), dx=e*q.a11+g*q.a21, dy=e*q.a12+g*q.a22; const float a=float(std::fabs(D)); const Metres me{float(std::min(len(dx),b.size*.05))*a,float(std::min(len(dy),b.size*.05))*a,float(dot(dx,dy)/std::max(len(dx)*len(dy),1e-15))*a,a}; for (int v:t3) { auto& r=pixel[std::size_t(v)]; r.x+=me.x; r.y+=me.y; r.lean+=me.lean; r.area+=me.area; }
            const double lx=std::min({0.,bx,cx})+ax, hx=std::max({0.,bx,cx})+ax, ly=std::min({0.,by,cy})+ay, hy=std::max({0.,by,cy})+ay; for (int y=std::max(0,int(std::ceil(ly-.5)));y<=std::min(h-1,int(std::floor(hy-.5)));++y) for (int x=std::max(0,int(std::ceil(lx-.5)));x<=std::min(w-1,int(std::floor(hx-.5)));++x) { const double px=x+.5-ax, py=y+.5-ay, u=px*q.a11+py*q.a12, v=px*q.a21+py*q.a22; if (u<-1e-6 || v<-1e-6 || u+v>1+1e-6) continue; const std::size_t at=std::size_t(y)*w+x; if (face[at]>=0) continue; face[at]=int(i); k1[at]=float(u); k2[at]=float(v); } }
        for (int i:own) for (int v:near.faces[std::size_t(i)]) if (auto& r=pixel[std::size_t(v)];r.area>0) { r.x/=r.area; r.y/=r.area; r.lean/=r.area; r.area=0; }
        double skin=0, dots=0; for (std::size_t i=0;i<own.size();++i) if (flat[i].ok) { const auto& t3=near.faces[std::size_t(own[i])]; skin+=len(cross(P(t3[1])-P(t3[0]),P(t3[2])-P(t3[0]))); dots+=1/std::fabs(flat[i].a11*flat[i].a22-flat[i].a12*flat[i].a21); } const float mean=float(std::sqrt(skin/std::max(dots,1e-9)));      // hairs and feathers are counted in pixels, the same all over the piece
        // Past the edges the nearest face goes on.
        for (int round=0;round<5;++round) { std::vector<std::pair<std::size_t,int>> add; for (int y=0;y<h;++y) for (int x=0;x<w;++x) { const std::size_t at=std::size_t(y)*w+x; if (face[at]>=0) continue; int q=-1; if (x && face[at-1]>=0) q=face[at-1]; else if (x+1<w && face[at+1]>=0) q=face[at+1]; else if (y && face[at-std::size_t(w)]>=0) q=face[at-std::size_t(w)]; else if (y+1<h && face[at+std::size_t(w)]>=0) q=face[at+std::size_t(w)]; if (q>=0) add.push_back({at,q}); }
            for (const auto& [at,q]:add) { const auto& l=flat[std::size_t(q)]; const double px=double(at%std::size_t(w))+.5-l.x, py=double(at/std::size_t(w))+.5-l.y; face[at]=q; k1[at]=float(std::clamp(px*l.a11+py*l.a12,-1.5,2.5)); k2[at]=float(std::clamp(px*l.a21+py*l.a22,-1.5,2.5)); } }
        Sheet lay; lay.what=0; lay.w=chart.kind ? s.w : s.w/chart.wide; lay.h=s.h; std::vector<Metres> size_(face.size()); const auto to=[&](int x, int y) { return std::size_t(std::clamp(y0+y,0,size-1))*size+std::size_t(std::clamp(x0+x,0,size-1)); };
        for (int y=0;y<h;++y) for (int x=0;x<w;++x) { const std::size_t at=std::size_t(y)*w+x; if (face[at]<0) continue; const auto& t3=near.faces[std::size_t(own[std::size_t(face[at])])]; const double u=k1[at], v=k2[at], o0=1-u-v; double w0=std::clamp(o0,0.,1.), w1=std::clamp(u,0.,1.), w2=std::clamp(v,0.,1.); const double sum=w0+w1+w2; w0/=sum; w1/=sum; w2/=sum; const std::size_t A=std::size_t(t3[0]), B=std::size_t(t3[1]), C=std::size_t(t3[2]); const Point &a=mesh.points[A], &e=mesh.points[B], &g=mesh.points[C]; const auto mix3=[&](double q, double r, double z) { return q*w0+r*w1+z*w2; }; const std::size_t ia=std::size_t(near.corners[A].point), ib=std::size_t(near.corners[B].point), ic=std::size_t(near.corners[C].point);
            const V p=a.p*o0+e.p*u+g.p*v, N=unit(a.n*w0+e.n*w1+g.n*w2), Nb=unit(m.broad[ia]*w0+m.broad[ib]*w1+m.broad[ic]*w2); Metres me; me.x=std::max(1e-7f,float(mix3(pixel[A].x,pixel[B].x,pixel[C].x))); me.y=std::max(1e-7f,float(mix3(pixel[A].y,pixel[B].y,pixel[C].y))); me.lean=float(mix3(pixel[A].lean,pixel[B].lean,pixel[C].lean)); size_[at]=me; const float texel=std::sqrt(me.x*me.y), open=float(mix3(a.open,e.open,g.open));
            const double limb=std::clamp(mix3(m.limb[ia],m.limb[ib],m.limb[ic]),0.,1.); lay.limb=limb>.004 ? 1 : -1; lay.root=2/3.f; auto dot_=hide.at(lay,p,N,Nb,open,.5-std::sin(std::asin(1-2*limb)/3),float(x-3),float(y-3),texel,mean);
            if (G.cover==Cover::feathers && dot_.rough>.50f && dot_.rough<.67f) dot_.rough=.67f;      // the scene draws feathers where it is rough, below that a bare hide
            // Joints bend in folds, shells in soft skin between two rings.
            const double deep=mix3(much[A],much[B],much[C])*mix(.35,1,limb), way=mix3(turn[A],turn[B],turn[C])+.22*creature::detail::noise(float(p.x/b.size*9),float(p.y/b.size*9),float(p.z/b.size*9),hide.s0+71); if (deep>.01) { const bool hairy=G.cover==Cover::fur || G.cover==Cover::feathers, shell=G.cover==Cover::chitin; const double groove=shell ? smooth(.34,.10,std::fabs(way))*.9 : std::pow(.5+.5*std::cos(2*kPi*way),3.)*(hairy ? .15 : .55); const double q=groove*deep; dot_.high-=float(q*(shell ? .030 : .017)*b.size*.35); dot_.colour=dot_.colour*(1-.50*q); dot_.ao*=float(1-.45*q); if (shell) dot_.rough=float(mix(dot_.rough,.75,q)); }
            if (m.mouth.ring) {      // a mouth all round: a swollen rim in folds, dark within
                const double r=len(p-m.mouth.at)/m.mouth.wide, in=smooth(.74,.55,r), rim=std::exp(-std::pow((r-.95)/.28,2.)); if (r<2) { const V d=p-m.mouth.at; const double a=std::atan2(dot(d,V{1,0,0}),dot(d,unit(cross(m.mouth.look,V{1,0,0}))))*11, f2=.5+.5*std::cos(a); dot_.colour=creature::mix(dot_.colour,creature::mix(V{.17,.035,.03},V{.03,.006,.006},smooth(.6,.2,r)),in); dot_.colour=dot_.colour*(1-.35*rim*(1-f2)); dot_.high+=float(m.mouth.wide*.05*rim*f2*(1-in)); dot_.ao*=float(1-.6*in); dot_.rough=float(mix(dot_.rough,.25,in)); } }
            const std::size_t q=to(x,y); used[q]=2; high[q]=dot_.high; auto* k=&o.colour[q*4]; const auto put=[](double z) { return std::uint8_t(creature::detail::srgb(z)*255+.5f); }; k[0]=put(dot_.colour.x); k[1]=put(dot_.colour.y); k[2]=put(dot_.colour.z); k[3]=255; auto* l=&o.orm[q*4]; l[0]=std::uint8_t(std::clamp(dot_.ao,.12f,1.f)*255); l[1]=std::uint8_t(std::clamp(dot_.rough,.05f,1.f)*255); l[2]=std::uint8_t(std::clamp(dot_.glow,0.f,1.f)*255); l[3]=255; }
        for (int y=0;y<h;++y) for (int x=0;x<w;++x) { const std::size_t at=std::size_t(y)*w+x; if (face[at]<0) continue; const auto& me=size_[at]; const float mid=high[to(x,y)]; const auto q=[&](int dx, int dy) { const int X_=x+dx, Y_=y+dy; return X_<0 || Y_<0 || X_>=w || Y_>=h || face[std::size_t(Y_)*w+X_]<0 ? mid : high[to(X_,Y_)]; };
            const float nx=std::clamp((q(1,0)-q(-1,0))*.5f/me.x,-2.2f,2.2f), lean=std::clamp(me.lean,-.85f,.85f), ny=std::clamp(((q(0,1)-q(0,-1))*.5f/me.y-lean*nx)/std::sqrt(1-lean*lean),-2.2f,2.2f), l=1/std::sqrt(nx*nx+ny*ny+1); auto* k=&o.normal[to(x,y)*4]; k[0]=std::uint8_t((-nx*l*.5f+.5f)*255+.5f); k[1]=std::uint8_t((ny*l*.5f+.5f)*255+.5f); k[2]=std::uint8_t((l*.5f+.5f)*255+.5f); k[3]=255; }
        // The coarse copies cut their corners over what no fine face covers: the rest of the place takes the colour next to it.
        const auto spread=[&](std::size_t at, std::size_t from) { if (used[at] || !used[from]) return; used[at]=2; high[at]=high[from]; for (int c4=0;c4<4;++c4) { o.colour[at*4+std::size_t(c4)]=o.colour[from*4+std::size_t(c4)]; o.orm[at*4+std::size_t(c4)]=o.orm[from*4+std::size_t(c4)]; } o.normal[at*4]=o.normal[at*4+1]=128; o.normal[at*4+2]=o.normal[at*4+3]=255; };
        for (int y=0;y<h;++y) for (int x=0;x<w;++x) { if (x) spread(to(x,y),to(x-1,y)); if (y) spread(to(x,y),to(x,y-1)); } for (int y=h-1;y>=0;--y) for (int x=w-1;x>=0;--x) { if (x+1<w) spread(to(x,y),to(x+1,y)); if (y+1<h) spread(to(x,y),to(x,y+1)); }
        if (tall) for (int y=0;y<h;++y) for (int x=0;x<w;++x) (*tall)[to(x,y)]=high[to(x,y)];
    };
    if (tall) tall->assign(std::size_t(size)*std::size_t(size),0); Skin o=creature::paint(t,size,draw); b.canvas=size;
    // Every piece of every copy looks at its place.
    for (std::size_t i=0;i<of.size();++i) { auto& q=m.charts[std::size_t(of[i])]; const auto& s=all[i]; q.x=s.x; q.y=s.y; q.w=s.w; q.h=s.h; } for (auto& q:m.charts) if (q.like>=0) { const auto& w=m.charts[std::size_t(q.like)]; q.x=w.x; q.y=w.y; q.w=w.w; q.h=w.h; }
    const auto sit=[](Sheet& s, const Sheet& from) { s.x=from.x; s.y=from.y; s.w=from.w; s.h=from.h; };
    for (std::size_t l=0;l<b.copies.size();++l) { auto& o2=b.copies[l]; Sheet& s=o2[0]; s.x=s.y=0; s.w=s.h=size; for (std::size_t i=0;i<s.points.size();++i) { const auto& q=m.charts[std::size_t(m.cuts[l].corners[i].chart)]; auto& p=s.points[i]; const double u=std::clamp(double(p.u),0.,1.), v=std::clamp(double(p.v),0.,1.); p.v=float((q.x+v*q.w)/size); p.u=float((q.y+u*q.h)/size); }
        std::size_t j=of.size(); for (std::size_t i=1;i<o2.size();++i) { Sheet& e=o2[i]; if (e.what==4) continue; if (creature::detail::shared(e)) { for (const auto& q:all) if (creature::detail::shared(q) && q.limb==e.limb) { sit(e,q); break; } continue; } while (j<all.size() && (all[j].what!=e.what || all[j].limb!=e.limb)) ++j; if (j<all.size()) sit(e,all[j++]); } }
    return o;
}

} // namespace aiverse::genesis::integument
