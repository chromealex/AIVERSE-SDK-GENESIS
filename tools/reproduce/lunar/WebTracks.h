// GPU-TWIN: exempt — static presentation geometry for the terrain asset.
// Routes describe traverses. Individual footprints and tread are illustrative.
#pragma once
#include "WebBudget.h"
#include "engine/render/Model.h"
#include "engine/game/gen/GenNoise.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <numbers>
#include <vector>

namespace lunar::flight {
class WebTracks {
    // Route polylines may run straight through landing hardware. Leave
    // the regolith under its feet undisturbed, even for coarse samples.
    struct Contact { float x,z,r; };
    std::vector<Contact> contacts;
    bool supported(double x,double z) const {
        for(const auto& c:contacts) {
            const double a=x-c.x,b=z-c.z;
            if(a*a+b*b<c.r*c.r) return true;
        }
        return false;
    }
    struct Mark {
        double x,z,dx,dz,length,phase;
        unsigned kind;
        float width() const { return kind==4?.075f:kind==3?.15f:.115f; }
    };
    struct Link { uint32_t mark,prev; };
    struct Cell { uint32_t head=0,start=0; int div=1; };
    struct Print { float lift=0,shade=1; };
    std::vector<Cell> cells;
    std::vector<uint32_t> ids;
    std::vector<Mark> marks;
    std::vector<Link> links;
    size_t extra=0;
    std::vector<Print> corners;
    // At low resolution an entire boot can fit between two samples.
    // Keep an area-weighted impression instead of dropping those tracks.
    Print coarse(int k,double x,double z,float span) const {
        if(supported(x,z)) return {};
        auto result=sample(k,x,z,span);
        if(result.lift<0)return result;
        for(auto j=cells[k].head;j;j=links[j-1].prev) {
            const auto& m=marks[links[j-1].mark];
            const double u=(x-m.x)*m.dx+(z-m.z)*m.dz,v=(z-m.z)*m.dx-(x-m.x)*m.dz;
            const double along=m.kind==1?std::abs(u)-.16:std::max(-u,u-m.length);
            const double outer=std::max(along,std::abs(v)-(m.kind==1?.075:m.width()));
            const float cover=ease(1.f-float(outer)/span)*std::min(1.f,.155f/span);
            if(result.shade>1-.35f*cover)result={-.004f*cover,1-.35f*cover};
        }
        return result;
    }
    static float ease(float x) {
        x=std::clamp(x,0.f,1.f);
        return x*x*(3-2*x);
    }
    static float soleEdge(float u,float v) {
        const float across=std::abs(v+.0028f*std::sin(19*u));
        const float width=.075f+.032f*u-.005f*ease(1-std::abs(u+.045f)/.065f);
        const float r=u>0?.073f:.054f;
        const float a=std::abs(u)-(.165f-r),b=across-(width-r);
        return r-std::hypot(std::max(a,0.f),std::max(b,0.f))-std::min(0.f,std::max(a,b));
    }
    static Print imprint(const Mark& m,double x,double z,float spacing) {
        x-=m.x; z-=m.z;
        const float u=float(m.dx*x+m.dz*z),v=float(m.dx*z-m.dz*x);
        float edge,bar;
        if (m.kind==1) {
            // The tread displaces a 33 cm sole. Its flat bars carry a
            // finer dust film than the irregular displaced material outside.
            edge=soleEdge(u,v);
            if(edge<-.042f)return {};
            // Local, deterministic clumps and chips at three scales.
            // Keep the tread periodic only inside the sole. Independent
            // noise bands break up the soil thrown beyond the heel and toe.
            const uint32_t seed=uint32_t(int64_t(m.x*1000)) * 7919u ^ uint32_t(int64_t(m.z*1000));
            auto soil=[&](float pitch,uint32_t salt) {
                const double k=65536./pitch;
                return std::clamp(float(aiverse::gen::gradNoise2(int64_t(u*k)+17317,
                    int64_t(v*k)-27135,seed^salt))/32768.f,-1.f,1.f);
            };
            const float clod=soil(.011f,179u);
            const float chip=soil(.0065f,337u);
            const float lump=soil(.022f,641u);
            const float broken=edge+.0011f*clod+.0004f*chip+.0015f*lump;
            const float wall=ease((broken+.001f)/.006f);
            const float channel=ease((broken-.008f)/.004f);
            const float lip=wall*(1-channel);
            const float berm=ease((broken+.031f+.009f*lump)/.020f)*(1-wall);
            const float crust=berm*std::max(.001f,.0032f+.0022f*lump+.0024f*clod+.0014f*chip);
            const float groove=std::abs(std::remainder(u,.035f));
            // Give each flank enough support for the oblique sampling grid.
            // Separate the compacted pigment boundary from the wider ramp.
            const float tread=ease((.137f-std::abs(u))/.008f)*channel;
            // A 35 mm repeat sampled every 20–50 mm aliases into broad
            // stripes. Retain the mean compression below two samples per rib.
            const float resolved=ease((.0175f-spacing)/.0105f);
            const float flat=std::lerp(3.f/7,ease((.012f-groove)/.009f),resolved)*tread;
            const float pigment=std::lerp(3.f/7,ease((.010f-groove)/.005f),resolved)*tread;
            const float depth=.016f+.003f*ease((-u+.08f)/.2f);
            const float lift=crust-depth*wall+.004f*lip+.0048f*flat;
            return {lift,1.f+.09f*chip*wall+berm*(.06f+.23f*chip+.14f*lump)-.56f*wall+
                         .60f*pigment+.39f*lip};
        } else {
            // Twin ruts. LRV chevrons meet on the wheel centreline;
            // mesh wheels and Yutu cleats leave transverse impressions.
            edge=std::min({m.width()-std::abs(v),u,float(m.length)-u});
            if (edge<-.016f) return {};
            const float pitch=m.kind==2?.098f:m.kind==3?.070f:.047f;
            const float q=float(m.phase)+u-(m.kind==2?.49f*std::abs(v):0.f);
            bar=std::lerp(.32f,ease((.23f-std::abs(std::remainder(q,pitch))/pitch)/.14f),
                          ease((.62f-spacing/pitch)/.28f));
        }
        const float pressed=ease((edge+.003f)/.012f);
        const float ridge=ease((edge+.016f)/.012f)*(1-pressed);
        const float depth=m.kind==4?.009f:.018f;
        return {.0028f*ridge-pressed*(depth+.0075f*bar),
                1.f+.10f*ridge-pressed*(.23f+.45f*bar)};
    }
    Print sample(int cell,double x,double z,float spacing=0) const {
        if(supported(x,z)) return {};
        Print result;
        for(auto j=cells[cell].head;j;j=links[j-1].prev) {
            auto p=imprint(marks[links[j-1].mark],x,z,spacing);
            if (p.lift<0 ? p.lift<result.lift : result.lift>=0 && p.lift>result.lift)
                result=p;
        }
        return result;
    }
    void add(const std::vector<float>& axis,Mark m) {
        const int n=int(axis.size());
        const auto half=m.kind==1?.203:m.length*.5;
        const double cx=m.x+(m.kind==1?0:m.dx*half),cz=m.z+(m.kind==1?0:m.dz*half);
        const double w=m.width()+.022;
        const double rx=std::abs(m.dx)*(half+.022)+std::abs(m.dz)*w;
        const double rz=std::abs(m.dz)*(half+.022)+std::abs(m.dx)*w;
        if(std::abs(cx)>axis.back()+rx || std::abs(cz)>axis.back()+rz)return;
        auto at=[&](double v){return std::clamp(int(std::upper_bound(axis.begin(),axis.end(),v)-axis.begin())-1,1,n-3);};
        const int left=at(cx-rx),right=at(cx+rx),top=at(cz-rz),bottom=at(cz+rz);
        if(cells.empty()) cells.resize(n*n);
        const auto id=uint32_t(marks.size());
        marks.push_back(m);
        for(int j=top;j<=bottom;++j) for(int i=left;i<=right;++i) {
            const double x=.5*(axis[i]+axis[i+1])-cx,z=.5*(axis[j]+axis[j+1])-cz;
            const double span=.5*(std::abs(m.dx)*(axis[j+1]-axis[j])+std::abs(m.dz)*(axis[i+1]-axis[i]));
            if (std::abs(m.dx*z-m.dz*x)>w+span) continue;
            auto& cell=cells[j*n+i];
            links.push_back({id,cell.head});
            cell.head=uint32_t(links.size());
        }
    }
public:
    bool nearBoot(double x,double z) const {
        for(const auto& m:marks)if(m.kind==1 && std::hypot(x-m.x,z-m.z)<=4.)return true;
        return false;
    }
    bool nearTrack(double x,double z) const {
        for(const auto& m:marks) {
            if(m.kind==1) {
                if(std::hypot(x-m.x,z-m.z)<=4.)return true;
                continue;
            }
            const double a=x-m.x,b=z-m.z;
            const double u=std::clamp(a*m.dx+b*m.dz,0.,m.length);
            if(std::hypot(a-u*m.dx,b-u*m.dz)<=8.)return true;
        }
        return false;
    }
    static Print boot(double u,double v) {
        return imprint({0,0,1,0,0,0,1},u,v,.00825f);
    }
    float wheelYaw(double x,double z,bool landing) const {
        for(const auto& m:marks)if(m.kind==3 || m.kind==4) {
            const double d=landing?-(m.kind==3?3.:3.4):m.length-(m.kind==3?1.18:.62);
            if(std::hypot(m.x+d*m.dx-x,m.z+d*m.dz-z)<1.)
                return float(std::atan2(m.dx,m.dz));
        }
        return 0;
    }
    void clearContacts() { contacts.clear(); }
    void protect(float x,float z,float r) { contacts.push_back({x,z,r}); }
    bool prepare(const std::vector<float>& axis,double lat,double lon,double focusX=0) {
        cells.clear();ids.clear();marks.clear();links.clear();extra=0;
        // Tiny little-endian route packet from sites.json, staged with the
        // landing assets. Decode once per geographic rebase, never per frame.
        std::ifstream in("tracks.bin",std::ios::binary);
        auto read=[&](auto& value){return bool(in.read(reinterpret_cast<char*>(&value),sizeof(value)));};
        uint32_t count;
        if (!read(count)||count>10000) return false;
        constexpr double R=1737400.,rad=std::numbers::pi/180.;
        const double cp=std::cos(lat),sp=std::sin(lat);
        for(uint32_t s=0;s<count;++s) {
            uint32_t kind,source,points;
            if(!read(kind)||!read(source)||!read(points)||kind<1||kind>4||
               source<1||source>3||points<2||points>65535)return false;
            double x=0,z=0,along=0,prevX=0,prevZ=0;
            bool local=false;
            for(uint32_t i=0;i<points;++i) {
                double p,l;
                if(!read(p)||!read(l)||!(std::abs(p)<=90&&std::abs(l)<=180))return false;
                p*=rad;l=l*rad-lon;
                const auto t=std::cos(p)*std::cos(l);
                const auto X=R*std::cos(p)*std::sin(l),Z=R*(sp*t-cp*std::sin(p));
                const bool nearSide=cp*t+sp*std::sin(p)>.99;
                if(i && local && nearSide) {
                    const double len=std::hypot(X-x,Z-z);
                    if(len>1.e-6) {
                        const double dx=(X-x)/len,dz=(Z-z)/len;
                        if(kind==1) {
                            const double start=std::max(0.,-x*dx-z*dz-90.);
                            for(int k=std::max(0,int(std::ceil((along+start-.31)/.62)));; ++k) {
                                const double d=.31+.62*k-along;
                                if(d>=len||d>start+180.)break;
                                const double side=k%2?-.084:.084;
                                add(axis,{x+dx*d-dz*side,z+dz*d+dx*side,dx,dz,0,0,kind});
                            }
                        } else {
                            const double offset=kind==2?.915:kind==3?.80:.62;
                            for(double side:{-offset,offset})
                            {
                                // Join offset wheel paths around the outside of each bend.
                                // Centreline segments meet, but their parallel offsets do not.
                                if(along>0 && kind!=2) {
                                    const double gapX=(prevZ-dz)*side,gapZ=(dx-prevX)*side;
                                    const double gap=std::hypot(gapX,gapZ);
                                    if(gap>.001)add(axis,{x-prevZ*side,z+prevX*side,gapX/gap,gapZ/gap,gap,along,kind});
                                }
                                // Leave the ramp clear up to the first ground contact.
                                const double start=i==1?(kind==3?3.:kind==4?3.4:0.):0.;
                                const double reach=i+1==points?(kind==3?1.18:kind==4?.62:0.):0.;
                                if(len>start)add(axis,{x+dx*start-dz*side,z+dz*start+dx*side,dx,dz,len-start+reach,along+start,kind});
                            }
                        }
                        prevX=dx;prevZ=dz;along+=len;
                    }
                }
                x=X;z=Z;local=nearSide;
            }
        }
        if(in.peek()!=std::char_traits<char>::eof()) return false;
        return allocate(axis,focusX,0,false);
    }
    struct Boot { double x,z,yaw; };
    void press(const WebTracks& base,const std::vector<float>& axis,const std::vector<Boot>& trail,double focusX,double focusZ) {
        contacts=base.contacts;
        cells=base.cells;links=base.links;marks=base.marks;
        for(auto& c:cells){c.div=1;c.start=0;}
        ids.clear();extra=0;
        for(auto b:trail)add(axis,{b.x,b.z,-std::sin(b.yaw),-std::cos(b.yaw),0,0,1});
        allocate(axis,focusX,focusZ,!trail.empty(),true);
    }
    bool allocate(const std::vector<float>& axis,double focusX,double focusZ,bool walking,bool inspection=false) {
        if(cells.empty())return true;
        const int n=int(axis.size());
        std::vector<std::pair<float,int>> order;
        for(int i=0;i<n*n;++i) if(cells[i].head) {
            // The default descent is offset from the landing gear.
            // Rank cell centres about that aim point, not the vehicle.
            const float x=.5f*(axis[i%n]+axis[i%n+1])-float(focusX);
            const float z=.5f*(axis[i/n]+axis[i/n+1])-float(focusZ);
            order.emplace_back(x*x+z*z,i);
        }
        std::sort(order.begin(),order.end());
        const bool wheels=std::any_of(marks.begin(),marks.end(),[](auto& m){return m.kind!=1;});
        int budget=walking?130000:wheels?115000:110000;
        // Phones shade triangles near the pixel size slowly. This still
        // resolves the ribs of the print under the camera.
        if(inspection && !wheels && WebBudget::phone())budget=60000;
        // Reserve a continuous bed on both wheel paths before spending
        // remaining vertices on close-up tread. Prefer a uniform pitch
        // for the short Yutu traverse, including its wider outer bends.
        int reserve=0;
        if(wheels)for(auto [r,k]:order) {
            const auto kind=marks[links[cells[k].head-1].mark].kind;
            if(kind==1 || r>3600)continue;
            cells[k].div=kind==4?6:3;
            reserve+=(cells[k].div+1)*(cells[k].div+1);
        }
        if(reserve>budget) {
            for(auto& c:cells)c.div=1;
            reserve=0;
        }
        budget-=reserve;
        for (auto [r,k]:order) {
            const int floor=cells[k].div;
            if(floor>1)budget+=(floor+1)*(floor+1);
            cells[k].div=1;
            const int i=k%n,j=k/n;
            const auto kind=marks[links[cells[k].head-1].mark].kind;
            const float size=std::max(axis[i+1]-axis[i],axis[j+1]-axis[j]);
            // A fully protected cell cannot carry tread. Preserve detail
            // for the walking route beyond the instrument instead.
            if(supported(axis[i],axis[j]) && supported(axis[i+1],axis[j]) &&
               supported(axis[i],axis[j+1]) && supported(axis[i+1],axis[j+1]))continue;
            // r is squared distance. Resolve both wheel paths down to
            // individual cleats before reducing to the compacted rut.
            int div=1;
            if(kind!=1) {
                const float pitch=kind==4?.047f:kind==3?.070f:.098f;
                const float target=size/pitch*(kind==4?(r<400?3.5f:1.75f):
                    r<144?5.f:r<324?3.f:r<625?1.5f:0.f);
                div=target>13?24:target>6?12:target>3?6:target>0?3:1;
            } else if(inspection && r<1.6f) {
                // A 35 mm rib needs roughly four samples even where the
                // tangent grid widens. Keep adjacent factors nested.
                div=size<=.0085f*24 ? 24 : size<=.0085f*48 ? 48 : 96;
                if(r<.03f)div=96;
            } else if(walking) {
                div=r<3?24:r<25?12:r<100?6:r<225?3:1;
            } else {
                const float cx=.5f*(axis[i]+axis[i+1])-float(focusX);
                const float cz=.5f*(axis[j]+axis[j+1])-float(focusZ);
                div=std::max(std::abs(cx),std::abs(cz))<.12f ? 72 : r<.70f ? 24 : r<3.f ? 12 : r<64.f ? 6 : r<196.f ? 3 : 1;
            }
            // Wide cells near the patch edge need 24 divisions for visible cleats.
            if((kind==4 || (kind==3 && r<144)) && (r>=16 || size<=12*.34f*(kind==4?.047f:.070f)))
                div=std::min(div,12);
            while(div>floor && (div+1)*(div+1)>budget)div/=2;
            div=std::max(floor,div);
            if(div<=1)continue;
            cells[k].div=div;
            budget-=(div+1)*(div+1);
            extra+=(div+1)*(div+1);
        }
        corners.assign(n*n,{});
        for(int k=n+1;k<n*n;++k) if(cells[k].head) {
            const int i=k%n,j=k/n;
            const bool coarseEdge=cells[k].div==1||cells[k-1].div==1||
                                  cells[k-n].div==1||cells[k-n-1].div==1;
            corners[k]=coarseEdge?coarse(k,axis[i],axis[j],
                .7f*std::max(axis[i+1]-axis[i],axis[j+1]-axis[j])):sample(k,axis[i],axis[j],
                std::max(axis[i+1]-axis[i],axis[j+1]-axis[j])/cells[k].div);
        }
        return true;
    }
    // The full sole compacts loose fragments, including the raised ribs.
    // Search all cells touched by the rock, so a centre outside the print
    // cannot leave an overhang inside it. Allow 3 mm for the broken edge.
    bool touchesSole(const std::vector<float>& axis,double x,double z,float radius) const {
        if(cells.empty())return false;
        const int n=int(axis.size());
        const float reach=radius+.003f;
        auto at=[&](double v){return std::clamp(int(std::upper_bound(axis.begin(),axis.end(),v)-axis.begin())-1,0,n-2);};
        const int left=at(x-reach),right=at(x+reach),top=at(z-reach),bottom=at(z+reach);
        for(int j=top;j<=bottom;++j)for(int i=left;i<=right;++i)
            for(auto q=cells[j*n+i].head;q;q=links[q-1].prev) {
                const auto& m=marks[links[q-1].mark];
                if(m.kind!=1)continue;
                const double dx=x-m.x,dz=z-m.z;
                if(soleEdge(float(m.dx*dx+m.dz*dz),float(m.dx*dz-m.dz*dx))>=-reach)return true;
            }
        return false;
    }
    float macroShade(int k,double x,double z) const {
        return cells.empty()||!cells[k].head ? 1.f:sample(k,x,z).shade;
    }
    size_t additional() const { return extra; }
    // Adaptive subgrids are shared by rendering, camera collision and the
    // powder bed. Every edge follows the coarser of its incident traces.
    template<class Emit>
    bool refine(aiverse::render::Model& model,int k,int n,Emit emit) {
        if(cells.empty()||cells[k].div==1)return false;
        auto& cell=cells[k];
        cell.start=uint32_t(ids.size());
        const int div=cell.div;
        auto& vertices=model.vertices;
        const auto A=vertices[k].pos,B=vertices[k+1].pos,C=vertices[k+n].pos,D=vertices[k+n+1].pos;
        const float tint=float(vertices[k].color&255);
        // A border has exactly min(n0,n1) segments. Reuse indices
        // from the west/north cells and collapse repeats in the outer
        // strip. STRATA requires shared edges, not merely collinear ones.
        auto tri=[&](uint32_t a,uint32_t b,uint32_t c) {
            if(a!=b&&b!=c&&a!=c) emit(a,b,c);
        };
        for(int j=0;j<=div;++j)for(int i=0;i<=div;++i) {
            float u=float(i)/div,v=float(j)/div;
            uint32_t id=UINT32_MAX;
            const bool edgeX=i==0||i==div,edgeZ=j==0||j==div;
            if(edgeX&&edgeZ) id=k+(i?1:0)+(j?n:0);
            else if(edgeX||edgeZ) {
                const int other=edgeX?k+(i?1:-1):k+(j?n:-n);
                const auto& adjacent=cells[other];
                const int d=std::min(adjacent.div,div),step=div/d,t=edgeX?j:i;
                const int q=(t+step/2)/step;
                if(q==0 || q==d)
                    id=k+(edgeX?(i?1:0)+(q?n:0):(j?n:0)+(q?1:0));
                else if (other<k) {
                    const int stride=adjacent.div+1;
                    const int index=q*(adjacent.div/d);
                    id=ids[adjacent.start+(edgeX?index*stride+stride-1:(stride-1)*stride+index)];
                } else if((t-1+step/2)/step==q)
                    id=ids[ids.size()-(edgeX?div+1:1)];
                else if(edgeX) v=float(q)/d;
                else u=float(q)/d;
            }
            if(id==UINT32_MAX) {
                const float x=std::lerp(A.x,B.x,u),z=std::lerp(A.z,C.z,v);
                const float h=std::lerp(std::lerp(A.y,B.y,u),std::lerp(C.y,D.y,u),v);
                const auto ink=sample(k,x,z,std::max(B.x-A.x,C.z-A.z)/div);
                id=uint32_t(vertices.size());
                auto& node=vertices.emplace_back();
                node.pos={x,h+ink.lift,z};
                node.nrm={};
                node.color=0xff000000u|0x010101u*uint32_t(std::clamp(tint*ink.shade,0.f,255.f));
            }
            ids.push_back(id);
            if(i&&j) {
                const auto p=ids.size()-1;
                const auto a=ids[p-div-2],b=ids[p-div-1],c=ids[p-1],d=ids[p];
                if(i==j&&(i==1||i==div)) { tri(a,c,d);tri(a,d,b); }
                else { tri(a,c,b);tri(b,c,d); }
            }
        }
        return true;
    }
    void finish(aiverse::render::Model& model,int n) {
        if(cells.empty())return;
        // Filter the tread slope across one sample on either side.
        // Triangle averages otherwise show the grid as teeth on oblique ribs.
        for(int k=0;k<n*n;++k) {
            const auto& cell=cells[k];
            const int d=cell.div;
            if(d<3) continue;
            const bool sole=marks[links[cell.head-1].mark].kind==1;
            if(sole && d<24) continue;
            const auto A=model.vertices[k].pos,B=model.vertices[k+1].pos;
            const auto C=model.vertices[k+n].pos,D=model.vertices[k+n+1].pos;
            const float dx=B.x-A.x,dz=C.z-A.z;
            const float step=std::min(sole?.004f:.009f,std::max(dx,dz)/d);
            for(int j=0;j<=d;++j)for(int i=0;i<=d;++i) {
                auto& node=model.vertices[ids[cell.start+j*(d+1)+i]];
                const float x=node.pos.x,z=node.pos.z;
                if(sample(k,x,z).lift>=-.005f)continue;
                const float gx=std::lerp(B.y-A.y,D.y-C.y,(z-A.z)/dz)/dx;
                const float gz=std::lerp(C.y-A.y,D.y-B.y,(x-A.x)/dx)/dz;
                node.nrm={ (sample(k,x-step,z).lift-sample(k,x+step,z).lift)/(2*step)-gx,
                           1.f,(sample(k,x,z-step).lift-sample(k,x,z+step).lift)/(2*step)-gz };
            }
        }
        // Move each shared support corner just once, after all subgrids
        // sampled the unmodified triangle field.
        for(int k=n+1;k<n*n;++k) if(cells[k].head) {
            auto& v=model.vertices[k];
            const auto ink=corners[k];
            v.pos.y+=ink.lift;
            v.color=0xff000000u|0x010101u*uint32_t(std::clamp((v.color&255)*ink.shade,0.f,255.f));
        }
        std::vector<Print>().swap(corners);
    }
    struct Hit { uint32_t a,b,c; float x,y,z; };
    template<class P>
    bool hit(int k,double u,double v,Hit& out,const P& positions) const {
        if(cells.empty()||cells[k].div==1)return false;
        const auto& cell=cells[k];
        const int d=cell.div;
        const int i=std::min(int(u*d),d-1),j=std::min(int(v*d),d-1);
        const float s=float(u*d-i),t=float(v*d-j);
        const auto a=cell.start+j*(d+1)+i;
        if(i==0||j==0||i==d-1||j==d-1) {
            const auto& origin=positions[ids[cell.start]];
            const auto& end=positions[ids[cell.start+d*(d+2)]];
            const double x=std::lerp(double(origin.x),double(end.x),u);
            const double z=std::lerp(double(origin.z),double(end.z),v);
            auto tri=[&](uint32_t a,uint32_t b,uint32_t c) {
                if(a==b||b==c||a==c)return false;
                const auto& A=positions[a];const auto& B=positions[b];const auto& C=positions[c];
                auto area=[&](const auto& p,const auto& q){
                    return (p.z-z)*(q.x-x)-(p.x-x)*(q.z-z);
                };
                const auto f=area(B,C),g=area(C,A),h=area(A,B);
                if(std::min({f,g,h}) < -1e-6*(f+g+h))return false;
                const auto r=1./(f+g+h);
                out={a,b,c,float(f*r),float(g*r),float(h*r)};
                return true;
            };
            // A corner belongs to both collapsed strips. The covering
            // triangle can be in either one, including on the diagonal.
            for(int side=0;side<2;++side) {
                if(side ? i!=0&&i!=d-1 : j!=0&&j!=d-1)continue;
                for(int q=0;q<d;++q) {
                    const int I=side?i:q,J=side?q:j;
                    const auto p=cell.start+J*(d+1)+I;
                    const auto a=ids[p],b=ids[p+1],c=ids[p+d+1],e=ids[p+d+2];
                    if(I==J&&(I==0||I==d-1)) {
                        if(tri(a,c,e)||tri(a,e,b))return true;
                    } else if(tri(a,c,b)||tri(b,c,e))return true;
                }
            }
        }
        if(s+t<=1)out={ids[a],ids[a+1],ids[a+d+1],1-s-t,s,t};
        else out={ids[a+d+2],ids[a+1],ids[a+d+1],s+t-1,1-t,1-s};
        return true;
    }
};
}
