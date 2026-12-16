#pragma once
// Optional close-detail treatment for a bilateral, furred, four-legged grazer.
// Preserve the plan's limb axes and parent graph. All measurements below are
// fractions of the individual's head, neck, trunk or distal limb dimensions.
#include "MorphFace.h"
#include "MorphFur.h"
#include <optional>

namespace aiverse::genesis::morph::grazer {
using face::add3;
using face::scale3;
using face::norm3;
using face::unit3;
using face::smooth;

struct Profile {
    int head=-1, neck=-1;
    std::vector<int> eyes, legs, horns;
    double length=0, neckLength=0, trunk=0;
    Vec3 origin{};
    Vec3 axis{0,-.394,.9191}, up{0,.9191,.394};
    Vec3 at(double x,double y,double z) const {
        return {origin[0]+x*length,origin[1]+length*(y*up[1]+z*axis[1]),
                origin[2]+length*(y*up[2]+z*axis[2])};
    }
};

inline std::optional<Profile> refine(Plan& plan) {
    Profile f;
    if (plan.parts.empty() || plan.parts[0].cover!="fur" || plan.parts[0].role!="body") return {};
    for (int i=0;i<int(plan.parts.size());++i) {
        const auto& p=plan.parts[i];
        if (p.role=="head") f.head=i;
        else if (p.role=="neck") f.neck=i;
        else if (p.role=="sensor") f.eyes.push_back(i);
        else if (p.role=="limb") f.legs.push_back(i);
        else if (p.role=="antenna") f.horns.push_back(i);
        else if (p.role!="tail" && p.role!="body") return {};
    }
    if (f.head<0 || f.neck<0 || f.eyes.size()!=2 || f.legs.size()!=4 ||
        !(f.horns.empty() || f.horns.size()==2)) return {};
    auto& head=plan.parts[f.head];
    auto& neck=plan.parts[f.neck];
    auto& body=plan.parts[0];
    f.trunk=norm3(sub(body.points.back(),body.points.front()));
    f.length=norm3(sub(head.points.back(),head.points.front()));
    for (int i=1;i<int(neck.points.size());++i) f.neckLength+=norm3(sub(neck.points[i],neck.points[i-1]));
    if (head.points.size()!=5 || neck.points.size()!=5 || head.parent!=f.neck ||
        f.length<.14*f.trunk || f.length>.42*f.trunk || f.neckLength<.20*f.trunk ||
        std::abs(body.points.back()[1]-body.points.front()[1])>.1*f.trunk) return {};
    for (int i:f.eyes) if (plan.parts[i].parent!=f.head) return {};
    for (int i:f.horns) if (plan.parts[i].parent!=f.head) return {};

    // Deep brisket, a narrow flank and rounded upper legs tapering into the cannon.
    for (std::size_t i=0;i<body.points.size();++i) {
        const double t=double(i)/(body.points.size()-1);
        const double shoulder=std::exp(-80*(t-.78)*(t-.78));
        const double haunch=std::exp(-65*(t-.16)*(t-.16));
        body.radii[i][0]*=.81+.12*haunch+.08*shoulder;
        body.radii[i][1]*=.83+.10*haunch+.09*shoulder;
    }
    for (int i:f.legs) {
        auto& leg=plan.parts[i];
        const bool hind=leg.points.front()[2]<0;
        for (std::size_t j=0;j<leg.radii.size();++j) {
            const double t=double(j)/(leg.radii.size()-1);
            const double mass=1-smooth(.025,.43,t);
            leg.radii[j][0]*=.9+mass*(hind ? 1.14 : .80);
            leg.radii[j][1]*=.95+mass*(hind ? 1.60 : 1.12);
        }
    }
    for (auto& p:plan.parts) if (p.role=="tail") {
        const double len=norm3(sub(p.points.back(),p.points.front()));
        for (std::size_t j=0;j<p.points.size();++j) {
            const double t=double(j)/(p.points.size()-1);
            p.points[j][2]=p.points.front()[2]-len*(.59*t-.21*t*t);
            p.points[j][1]=p.points.front()[1]-len*.94*t;
            p.radii[j][0]*=.67; p.radii[j][1]*=.58;
        }
    }

    // One uninterrupted poll-to-withers slope. Keep the inherited length.
    const double pitch[]={.61,.78,1.05,.71};
    const double throat[]={.412,.350,.281,.239,.226};
    for (int i=0;i<5;++i) {
        if (i) neck.points[i]=add3(neck.points[i-1],scale3({0,std::sin(pitch[i-1]),std::cos(pitch[i-1])},.25*f.neckLength));
        neck.radii[i]={throat[i]*f.length,throat[i]*1.21*f.length};
    }
    f.origin=neck.points.back();
    const double breadth[]={.235,.274,.225,.161,.132};
    const double depth[]={.256,.336,.293,.187,.134};
    for (int i=0;i<5;++i) {
        head.points[i]=f.at(0,0,i*.25);
        head.radii[i]={breadth[i]*f.length,depth[i]*f.length};
    }
    // Move the existing eye joints off the snout and into the orbital arches.
    for (int i:f.eyes) {
        auto& p=plan.parts[i];
        const double side=p.points.front()[0]<0 ? -1 : 1;
        p.points={f.at(side*.198,.09,.38), f.at(side*.220,.09,.39)};
        p.radii.assign(2,{.045*f.length,.042*f.length});
    }
    for (int i:f.horns) {
        auto& p=plan.parts[i];
        const double side=p.points.front()[0]<0 ? -1 : 1;
        const double ratio=std::clamp(norm3(sub(p.points.back(),p.points.front()))/f.length,.4,1.8);
        const double width=p.radii.front()[0];
        for (std::size_t j=0;j<p.points.size();++j) {
            const double t=double(j)/(p.points.size()-1);
            p.points[j]=f.at(side*(.127+.18*ratio*t),.186+ratio*.70*t,
                             .185-ratio*(.64*t-.35*t*t*t));
            const double r=width*(1.21-1.05*t);
            p.radii[j]={r,r};
        }
        p.color={.168,.098,.047,1};
    }
    return f;
}

// Keep the animal's inherited colour but grade the warm flanks into a dark
// dorsal stripe, pale rump, throat bib, orbital blaze and darker lower legs.
inline void paint(const Profile& f,const Plan& plan,Surface& s,Materials& pbr,std::uint32_t seed) {
    constexpr Vec3 ivory{.81,.68,.49}, dark{.047,.024,.014};
    for (auto& m:pbr.materials) if (m.token=="fur" || m.token=="coat-fur") {
        CoatLook coat;
        coat.cover="fur"; coat.lengthM=.006*f.trunk; coat.featureM=.00055*f.trunk; coat.relief=.10;
        m.maps=coatTiles(coat,uvTileMetres(s),seed);
    }
    const auto bare=mouthMask(plan,s);
    std::vector<int> owners(s.positions.size(),-1);
    for (std::size_t j=0;j<s.indices.size();++j) owners[s.indices[j]]=s.faceParts[j/3];
    for (std::size_t i=0;i<s.positions.size();++i) {
        if (owners[i]<0 || (i<bare.size() && bare[i])) continue;
        const Part& part=plan.parts[owners[i]];
        const auto v=s.positions[i];
        const double fine=coatd::noise(scale3(v,62./f.trunk),seed);
        const double coarse=coatd::noise(scale3(v,8./f.trunk),seed);
        const double fibre=.52+.40*fine+.38*coarse;
        const auto& base=s.colors[i];
        Vec3 c{base[0]*.91,base[1]*.87,base[2]*.86};
        const auto mix=[&](const Vec3& b,double t) {c=coatd::lerp(c,b,std::clamp(t,0.,1.));};
        if (part.role=="body") {
            const double level=v[1]/f.trunk;
            mix(dark,.58*smooth(.05,.20,level));
            mix(ivory,.80*smooth(.13,.21,-level));
            mix(ivory,.85*face::bump(v,{0,-.045*f.trunk,-.505*f.trunk},.083*f.trunk));
        } else if (part.role=="leg" || part.role=="limb") {
            mix(dark,.65*smooth(.30,.73,-v[1]/f.trunk));
        } else if (part.role=="tail") {
            mix(ivory,.85*smooth(.0,.5,-s.normals[i][1]));
        } else if (part.role=="neck") {
            mix(dark,.50*smooth(.12,.82,s.normals[i][1]));
            mix(ivory,.99*smooth(.04,.58,-s.normals[i][1]));
        } else if (part.role=="head") {
            const Vec3 local=scale3(sub(v,f.origin),1./f.length);
            const double y=dot(local,f.up), z=dot(local,f.axis);
            const double orbit=std::hypot((z-.37)*.86,y-.085);
            mix(dark,.30*smooth(.48,.90,z));
            mix(ivory,.80*smooth(.02,.14,-y)*smooth(.40,.81,z));
            mix(ivory,.42*smooth(.19,.105,orbit));
            mix(dark,.70*smooth(.12,.03,std::abs(y-.07+.36*(z-.44)))*smooth(.40,.48,z)*smooth(.88,.54,z));
            mix(ivory,.66*smooth(.13,.035,std::abs(y-.21+.22*(z-.40)))*smooth(.09,.32,z)*smooth(.95,.50,z));
            mix(dark,.92*smooth(.11,.065,orbit));
            mix(ivory,.86*smooth(.68,.96,z));
        } else continue;
        for (int j=0;j<3;++j) s.colors[i][j]=std::clamp(c[j]*fibre,0.,1.);
    }
}

// Small features on the existing skin. Eyes use the sensor bones (including
// their blinks), ears follow the poll and cloven hoof capsules follow the toes.
struct Details {
    Surface& s;
    Skin& skin;
    Materials& pbr;
    std::vector<MorphTarget>& targets;

    int material(const char* label,double rough) {
        Material m;
        m.token=label; m.roughness=rough;
        m.maps.baseColor=coatd::png(std::vector<std::uint8_t>(16*16*3,255),16);
        m.maps.normal=fur::flatNormal(16);
        m.maps.metallicRoughness=fur::roughness(16,1);
        m.normalMap=!s.tangents.empty();
        pbr.materials.push_back(std::move(m));
        return int(pbr.materials.size())-1;
    }

    // Parametric closed rings along a centreline. A point function supplies
    // both sides of the ear with one continuous surface, including its rim.
    template<class P,class C>
    void rings(int part,int joint,int mat,int around,int along,P pos,C pigment) {
        constexpr double tau=6.283185307179586;
        const int base=int(s.positions.size());
        const double orientation=dot(cross(sub(pos(.001,.5),pos(-.001,.5)),sub(pos(0,.501),pos(0,.499))),
                                     sub(pos(0,.5),pos(tau*.5,.5)))<0 ? -1. : 1.;
        for (int k=0;k<=along;++k) for (int i=0;i<=around;++i) {
            const double u=double(i)/around, a=tau*u, t=double(k)/along;
            const auto v=pos(a,t);
            const auto tangent=unit3(sub(pos(a+.001,t),pos(a-.001,t)));
            const auto up=sub(pos(a,std::min(t+.001,1.)),pos(a,std::max(t-.001,0.)));
            const auto n=scale3(unit3(cross(tangent,up)),orientation);
            const auto colour=pigment(a,t);
            s.positions.push_back(f32(v)); s.normals.push_back(n);
            s.colors.push_back({colour[0],colour[1],colour[2],1});
            s.uvs.push_back({u,t});
            if (!s.tangents.empty()) s.tangents.push_back({tangent[0],tangent[1],tangent[2],1});
            if (!s.sources.empty()) s.sources.push_back((1<<27)+int(s.positions.size()));
            skin.joints.push_back({joint,0,0,0}); skin.weights.push_back({1,0,0,0});
            for (auto& mt:targets) {
                mt.positions.push_back({});
                if (!mt.normals.empty()) mt.normals.push_back({});
            }
        }
        auto triangle=[&](int a,int b,int c) {
            if (orientation<0) std::swap(b,c);
            s.indices.insert(s.indices.end(),{a,b,c});
            s.faceParts.push_back(part);
            pbr.faceMaterials.push_back(mat);
        };
        for (int k=0;k<along;++k) for (int j=0;j<around;++j) {
            const int a=base+k*(around+1)+j,b=a+around+1;
            triangle(a,a+1,b); triangle(a+1,b+1,b);
        }
        const int tip=base+along*(around+1);
        for (int j=1;j<around-1;++j) {
            triangle(base,base+j+1,base+j);
            triangle(tip,tip+j,tip+j+1);
        }
    }

    void apply(const Profile& f,const Plan& plan) {
        const int glass=material("cornea",.14), leather=material("rhinarium",.38);
        const int keratin=material("hoof",.5), pinna=material("pinna",.88);
        const auto& head=skin.partBones[f.head];
        const Vec3 ink{.003,.002,.001};
        const auto& pigment=plan.parts[0].color;
        for (int i:f.eyes) {
            const double side=plan.parts[i].points.front()[0]<0 ? -1 : 1;
            const int eye=skin.partBones[i].front();
            // The dark palpebral rim tapers at both canthi, with a warmer iris
            // surrounding a transverse pupil. Specular highlights come from the scene.
            rings(i,eye,glass,32,28,[&](double a,double t) {
                const double r=.001+std::pow(std::sin(t*3.14159265),.74);
                return f.at(side*(.228+.062*r*std::cos(a)-.046*(t-.5)),
                            .093+.066*r*std::sin(a)-.019*(t-.5),.293+.19*t);
            },[&](double a,double t) {
                const double h=std::sin(a);
                const double aperture=std::hypot(2.3*(t-.5),1.85*h);
                const auto iris=coatd::lerp(Vec3{.124,.049,.016},ink,smooth(.48,.08,1-std::abs(h)));
                const auto eyeColor=coatd::lerp(ink,iris,smooth(.58,.93,aperture));
                return coatd::lerp(eyeColor,Vec3{.046,.048,.052},smooth(.22,.57,h)*smooth(.97,.54,h));
            });
            for (int lid:{-1,1}) {
                rings(f.head,head.front(),leather,10,20,[&](double a,double t) {
                    const double arch=std::pow(std::sin(3.14159265*t),.78);
                    const double r=.003+.008*arch;
                    return f.at(side*(.226+.025*arch-.046*(t-.5)+r*std::cos(a)),
                                .093+lid*.072*arch-.021*(t-.5)+r*std::sin(a),.28+.22*t);
                },[&](double,double){ return Vec3{.042,.019,.012}; });
            }
            // Hollow pinna with a folded rim. The outer face carries the coat.
            rings(f.head,head.front(),pinna,48,32,[&](double a,double t) {
                const double rim=.012+.166*std::pow(std::sin(3.14159265*t),.83);
                const double w=rim*std::cos(a);
                const double fold=.045*std::cos(10*a)*smooth(.08,.27,t)*smooth(.65,.39,t);
                const double z=rim*(.69*std::cos(a)*std::cos(a)+(.25+fold)*std::sin(a));
                return f.at(side*(.124+.47*t+.56*w+.16*z),.119+.435*t-.69*w,-.042-.411*t+.39*w+z);
            },[&](double a,double t) {
                const double edge=smooth(.52,.98,std::abs(std::cos(a)));
                const Vec3 outer{pigment[0]*.45,pigment[1]*.37,pigment[2]*.32};
                const double grain=coatd::noise({std::cos(a)*24,std::sin(a)*24,t*13},35);
                const auto russet=coatd::lerp(Vec3{.096,.037,.026},Vec3{.41,.205,.152},smooth(.20,.69,t));
                const auto tone=scale3(coatd::lerp(outer,russet,smooth(-.1,.4,std::sin(a))),.69+.6*grain);
                const auto inner=coatd::lerp(tone,Vec3{.79,.622,.474},edge*smooth(.83,.56,t)*(.65+.45*grain));
                return coatd::lerp(inner,Vec3{.083,.04,.019},smooth(.71,.97,t));
            });
        }
        // A broad, soft-cornered nose pad. The nostril darkens into a recess.
        rings(f.head,head.back(),leather,48,32,[&](double a,double t) {
            const double arc=.001+std::pow(std::sin(3.14159265*t),.62);
            const double hollow=std::exp(-130*(t-.61)*(t-.61)-13*std::pow(std::sin(a)-.24,2));
            return f.at(.147*std::cos(a)*arc*(1-.18*hollow),
                        .038+.081*std::sin(a)*arc-.025*t,.967+.16*t-.014*hollow);
        },[&](double a,double t) {
            const double q=std::hypot((t-.61)*8,(std::sin(a)-.24)*2.65);
            return coatd::lerp(ink,Vec3{.028,.019,.013},smooth(.5,1.4,q));
        });
        // Brow tine and posterior point branch directly from the inherited antler axis.
        for (int i:f.horns) {
            const auto& horn=plan.parts[i];
            const double side=horn.points.front()[0]<0 ? -1 : 1;
            const double length=norm3(sub(horn.points.back(),horn.points.front()));
            for (int j:{1,3}) {
                const auto start=horn.points[std::min<int>(j,int(horn.points.size())-1)];
                const double sign=j==1 ? 1. : -1.;
                rings(i,skin.partBones[i].front(),keratin,12,10,[&](double a,double t) {
                    const double r=horn.radii.front()[0]*(.75-.67*t);
                    return add3(start,{side*length*.04*t+r*std::cos(a),
                        length*(.115*t+.155*t*t),sign*length*(.31*t-.081*t*t)+r*std::sin(a)});
                },[&](double,double t){ return coatd::lerp(Vec3{.133,.075,.033},Vec3{.422,.303,.19},smooth(.29,1.,t)); });
            }
        }
        for (int i:f.legs) {
            const auto& leg=plan.parts[i];
            const double r=std::max(leg.radii.back()[0],leg.radii.back()[1]);
            for (int side:{-1,1}) {
                rings(i,skin.partBones[i].back(),keratin,16,8,[&](double a,double t) {
                    const double taper=.58+.41*smooth(.0,.17,t)-.43*smooth(.37,1.,t);
                    const double x=side*(.66-.32*t)+.64*taper*std::cos(a);
                    const double z=.85*(1.-t)+1.78*taper*std::sin(a);
                    return add3(leg.points.back(),scale3({x,-.97+2.55*t,z},r));
                },[&](double,double t){ return coatd::lerp(Vec3{.024,.016,.009},Vec3{.102,.074,.042},t); });
            }
        }
    }
};
} // namespace aiverse::genesis::morph::grazer
