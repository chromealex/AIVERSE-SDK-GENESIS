#pragma once
// GENESIS creature as the bytes of a .glb: four copies of the mesh (near, middle, far, mark), one skin, the clips, no pictures.
// The same shape as the files of tools/world/herd.mjs --apart, so the scene opens it by the same way (examples/world/Herd.h).
#include "Creature.h"
#include <cstring>
#include <string_view>

namespace aiverse::genesis::creature {

/// The hair of a body, metres: a lock on the back, its length and width. 0: none grows. round: it hangs down on all sides.
struct Coat { double length=0, width=0; bool round=false; double hang=0, girth=0, low=0; };      // hang: how long the hair of the flanks is where it hangs (Genome::coat), girth: half the width of the trunk it falls round, low: no hair comes nearer to the ground
inline Coat coatOf(const Body& b) {
    const Genome& g=b.genome; if (g.guise>=10 && g.face.kin==hominid::Upright && g.face.own.wild.ape>0) return {g.trunk*.0190*g.face.own.wild.hair,g.trunk*.0040,true}; if (g.guise>=10 && g.face.kin==hominid::Upright) for (const auto& p:g.face.own.wear.pieces) if (p.of.kind==Stuff::Fur) return {g.trunk*(.020+.016*std::min(1.,p.of.warm)),g.trunk*.0042,true}; if (g.guise>=10 && g.face.kin==hominid::Furred) return {g.trunk*.0165,g.trunk*.0040,true}; if (g.cover!=Cover::fur || g.guise || g.plan==Plan::upright || g.plan==Plan::home || g.plan==Plan::seed || g.plan==Plan::whirl || g.plan==Plan::floater) return {};
    const double S=std::cbrt(g.trunk*g.wide*g.deep), own=double(g.seed>>11&255)/255; if (g.coat>0) return {g.coat*.16,S*mix(.0125,.0145,own),false,g.coat,g.wide*.5,g.hip*.17};
    if (g.wool>=0) { const double w=std::clamp(g.wool*.85+own*.15,0.,1.), hang=w>.5 ? std::min(g.hip*mix(.10,.34,(w-.5)*2),g.trunk*.22) : 0; return {S*mix(.040,.130,w),S*mix(.0090,.0135,w),false,hang,g.wide*.5,g.hip*.17}; }      // by the climate: from a smooth hide to a coat that hangs
    return {g.shag>0 ? g.shag : S*mix(.050,.125,own*own),S*mix(.0095,.0130,own),g.plan==Plan::radial};
}

/// What the hide is made of, for a lens close up (examples/world/Hide.h): the cover and its size in metres, of a hair, a scale, a feather. Empty: bark and leaves.
inline std::string hideOf(const Body& b) {
    const Genome& g=b.genome; if (g.guise>=10) return "hide bare"; if (g.plan==Plan::home || g.plan==Plan::seed || g.plan==Plan::whirl) return {}; const double S=std::cbrt(g.trunk*g.wide*g.deep), m=std::pow(S,.7); const char* w="skin"; double size=std::clamp(.0045*m,.0008,.012);
    if (!g.guise) switch (g.cover) { case Cover::fur: w="fur"; size=std::clamp(.0004*S,.00010,.00020); break; case Cover::feathers: w="feathers"; size=g.plume>0 ? std::clamp(g.plume,.0015,.050) : std::clamp(.037*std::pow(S,.4),.008,.050); break; case Cover::scales: w="scales"; size=std::clamp(.0110*m,.0012,.026); break;
        case Cover::plates: w="scales"; size=std::clamp(.0150*m,.0020,.034); break; case Cover::chitin: w="shell"; size=std::clamp(.0030*std::sqrt(S),.0006,.006); break; case Cover::skin: break; }
    char t[64]; std::snprintf(t,sizeof t,"hide %s %.5f%s",w,size,b.grown ? " grown" : ""); return t;
}

/// Whether it wears anything: a people with a figure of its own, or one out of a tree of life (Fitting.h).
inline bool dressed(const Genome& g) { return g.guise>=10 || !g.face.own.wear.pieces.empty() || !g.face.own.wear.straps.empty(); }

/// What one of them can put on or leave at home, for the scene (Wardrobe.h).
inline wardrobe::Wardrobe wardrobeOf(const Body& b) {
    wardrobe::Wardrobe o; const Genome& g=b.genome; if (!dressed(g) || b.copies.empty()) return o; const Clothes& c=g.face.own.wear; o.heat=float(c.heat); o.own=float(c.own); std::array<double,wardrobe::kRoles> low, top; low.fill(1e9); top.fill(-1e9);
    for (const auto& s:b.copies[0]) if (s.worn>=0 && s.worn<wardrobe::kRoles) for (const auto& p:s.points) { low[std::size_t(s.worn)]=std::min(low[std::size_t(s.worn)],p.p.y); top[std::size_t(s.worn)]=std::max(top[std::size_t(s.worn)],p.p.y); }
    for (const auto& p:c.pieces) { const int i=tailor::Counter::role(p); if (i>=wardrobe::kRoles || low[std::size_t(i)]>1e8) continue; auto& q=o.of[std::size_t(i)]; o.any=q.on=true; q.fixed=g.guise && p.part==Piece::Blanket; q.spare=!g.guise && c.own>1.4; q.dyes=p.of.dyes; q.clo=float(p.of.keeps); q.tight=float(p.of.tight); q.hours=float(p.of.hours); q.low=float(low[std::size_t(i)]); q.high=float((p.part==Piece::Legs && p.cuff) || p.of.kind==Stuff::Fur || i==wardrobe::Boots || p.part==Piece::Blanket ? low[std::size_t(i)] : g.guise ? std::max(low[std::size_t(i)],.78*g.hip) : low[std::size_t(i)]+.35*(top[std::size_t(i)]-low[std::size_t(i)]));      // what is gathered at the ankle has no hem to take up
       
        for (const auto& [to,from]:{std::pair{&q.made,p.of.colour},std::pair{&q.other,p.of.other},std::pair{&q.plain,p.of.plain}}) *to={float(from.x),float(from.y),float(from.z)}; }
    // Sleeves, along the arm they are on. They are rolled up no farther than the elbow: skin above it has the colour of what covers it (UprightBody.h).
    int arm=-1; for (std::size_t i=0;i<b.bones.size();++i) if (const std::string_view n=b.bones[i].name;arm<0 && n.size()>4 && n.substr(0,3)=="arm" && n.back()=='0' && b.bones[i].at.x>0) arm=int(i); int elbow=-1, wrist=-1; for (std::size_t i=0;i<b.bones.size();++i) if (const std::string_view n=b.bones[i].name;n.substr(0,3)=="arm") { if (arm>=0 && b.bones[i].parent==arm && n.back()=='1') elbow=int(i); if (elbow>=0 && b.bones[i].parent==elbow && n.back()=='2') wrist=int(i); }
    if (wrist>=0) { const V up=unit(b.bones[std::size_t(arm)].at-b.bones[std::size_t(wrist)].at); double least=1e9; for (const auto& s:b.copies[0]) if (s.worn==wardrobe::Sleeve) for (const auto& p:s.points) least=std::min(least,dot(up,V{std::fabs(p.p.x),p.p.y,p.p.z})); const double most=dot(up,b.bones[std::size_t(elbow)].at)-.02*g.trunk;
        if (o.of[wardrobe::Under].on && !o.of[wardrobe::Under].fixed && least<most-.03*g.trunk) o.sleeve={true,float(least),float(most),{float(up.x),float(up.y),float(up.z)}}; }
    return o;
}

inline std::string glb(const Body& b) {
    const Coat hair=coatOf(b); std::string bin, views, access, meshes, nodes, clips; int nv=0, na=0; const auto num=[](double v) { char t[32]; std::snprintf(t,sizeof t,"%.6g",std::isfinite(v) ? v : 0.); return std::string(t); };
    const auto put=[&](const void* p, std::size_t bytes, int target) { while (bin.size()%4) bin.push_back('\0'); views+=(nv ? ",{\"buffer\":0,\"byteOffset\":" : "{\"buffer\":0,\"byteOffset\":")+std::to_string(bin.size())+",\"byteLength\":"+std::to_string(bytes)+(target ? ",\"target\":"+std::to_string(target) : "")+"}"; bin.append(static_cast<const char*>(p),bytes); return nv++; };
    const auto accessor=[&](int view, int type, std::size_t count, const char* kind, const std::string& more="") { access+=(na ? ",{" : "{")+std::string("\"bufferView\":")+std::to_string(view)+",\"componentType\":"+std::to_string(type)+",\"count\":"+std::to_string(count)+",\"type\":\""+kind+"\""+more+"}"; return na++; };
    const auto floats=[&](const std::vector<float>& v, int wide, const char* kind, int target, bool bounds=false) { std::string more; if (bounds) { std::string lo, hi; for (int c=0;c<wide;++c) { float a=1e30f, z=-1e30f; for (std::size_t i=std::size_t(c);i<v.size();i+=std::size_t(wide)) { a=std::min(a,v[i]); z=std::max(z,v[i]); } char t[32]; std::snprintf(t,sizeof t,"%.9g",double(a)); lo+=(c ? "," : "")+std::string(t); std::snprintf(t,sizeof t,"%.9g",double(z)); hi+=(c ? "," : "")+std::string(t); } more=",\"min\":["+lo+"],\"max\":["+hi+"]"; } return accessor(put(v.data(),v.size()*4,target),5126,v.size()/std::size_t(wide),kind,more); };
    const bool tinted=b.genome.plan==Plan::home || b.genome.guise>0 || dressed(b.genome);      // the vertices hold shade and moss that the pictures, used many times over, cannot
    // What light goes through is drawn after all the rest (examples/world/Herd.h): the blue of its third picture says how much it hides.
    const bool sheer=b.genome.guise>=10 && std::any_of(b.copies.begin(),b.copies.end(),[](const auto& c) { return std::any_of(c.begin(),c.end(),[](const Sheet& s) { return s.limb==hominid::kMembrane; }); }); const int wing=2+(hair.length>0)+!hideOf(b).empty()+(b.genome.dye.x>0);
    static constexpr const char* names[]{"near","middle","far","mark"};
    for (std::size_t l=0;l<b.copies.size();++l) { std::string prims; for (int part=0;part<(sheer ? 4 : hair.hang>0 ? 3 : 2);++part) { const int mat=part==3 ? 0 : part;
            std::vector<float> pos, nrm, uv, weights, sides; std::vector<std::uint8_t> joints, tints; std::vector<std::uint32_t> index;
            for (const auto& s:b.copies[l]) { if ((sheer && s.limb==hominid::kMembrane ? 3 : s.what==4 ? 1 : s.what==6 && hair.hang>0 ? 2 : 0)!=part) continue; const auto base=std::uint32_t(pos.size()/3); const float size=float(b.canvas);
                std::vector<std::uint32_t> to(s.points.size(),s.faces.empty() ? 0u : ~0u); for (const auto& f:s.faces) for (int i:f) to[std::size_t(i)]=0; std::uint32_t used=base; for (auto& i:to) if (!i) i=used++;      // points of a hole are in no triangle and stay out
                const bool boots=b.genome.guise>=10 && b.genome.face.own.wear.boots && !b.genome.face.own.wild.on() && s.worn<0 && s.what<10, toes=boots && s.limb>=200 && std::all_of(s.points.begin(),s.points.end(),[&](const Point& p) { return p.p.y<.07*b.genome.trunk; });
                const auto shod=[&](const Point& p) { int k=0; for (int i=1;i<4;++i) if (p.weight[i]>p.weight[k]) k=i; const std::string_view n=b.bones[std::size_t(p.joint[k])].name; return n.starts_with("cannon") || n.starts_with("toe") || (n.starts_with("tibia") && p.p.y<.052*b.genome.trunk); };
                for (const auto& p:s.points) { if (to[std::size_t(&p-s.points.data())]==~0u) continue; for (double v:{p.p.x,p.p.y,p.p.z}) pos.push_back(float(v)); for (double v:{p.n.x,p.n.y,p.n.z}) nrm.push_back(float(v)); if (mat) { uv.push_back(p.v); uv.push_back(p.u); for (double v:{s.side.x,s.side.y,s.side.z,1.}) sides.push_back(float(v)); } else { uv.push_back(float(s.x+p.v*s.w)/size); uv.push_back(float(s.y+p.u*s.h)/size); } for (int k=0;k<4;++k) { joints.push_back(p.joint[k]); weights.push_back(p.weight[k]); } if (tinted || mat==1) { for (double v:{p.tint.x,p.tint.y,p.tint.z}) tints.push_back(std::uint8_t(std::clamp(v,0.,1.)*255+.5)); tints.push_back(std::uint8_t(dressed(b.genome) && (s.what>=10 || s.worn>=0 || p.loose>0) ? wardrobe::alpha(s.worn<0 ? int(wardrobe::Fast) : s.worn,double(p.loose)) : toes ? wardrobe::kToes : boots && shod(p) ? wardrobe::kFoot : 255));      // which piece it is and how loose it hangs goes where an opaque body needs nothing; 255: skin
                    } }
                const auto& P=s.points; std::vector<std::array<std::uint32_t,3>> faces; double out=0; const auto face=[&](std::uint32_t x, std::uint32_t y, std::uint32_t z) { const auto& A=P[x]; const auto& B=P[y]; const auto& C=P[z]; const V n=cross(B.p-A.p,C.p-A.p); if (len(n)<1e-10*b.size) return; out+=dot(n,A.n+B.n+C.n); faces.push_back({x,y,z}); };
                for (const auto& f:s.faces) face(std::uint32_t(f[0]),std::uint32_t(f[1]),std::uint32_t(f[2]));
                if (s.faces.empty()) for (int i=0;i+1<s.rows;++i) for (int j=0;j+1<s.cols;++j) { const std::uint32_t q=std::uint32_t(i*s.cols+j), w=q+std::uint32_t(s.cols); face(q,w,q+1); face(q+1,w,w+1); }
                for (const auto& f:faces) { index.push_back(to[f[0]]); index.push_back(to[f[out<0 ? 2 : 1]]); index.push_back(to[f[out<0 ? 1 : 2]]); } }      // a sheet has one outside: where its normals bend round an edge a single triangle must not turn over
            if (index.empty()) continue;
            const int p=floats(pos,3,"VEC3",34962,true), n=floats(nrm,3,"VEC3",34962), t=floats(uv,2,"VEC2",34962), j=accessor(put(joints.data(),joints.size(),34962),5121,joints.size()/4,"VEC4"), w=floats(weights,4,"VEC4",34962), i=accessor(put(index.data(),index.size()*4,34963),5125,index.size(),"SCALAR");
            const int side=sides.empty() ? -1 : floats(sides,4,"VEC4",34962), tint=tints.empty() ? -1 : accessor(put(tints.data(),tints.size(),34962),5121,tints.size()/4,"VEC4",",\"normalized\":true");
            prims+=(prims.empty() ? "" : ",")+std::string("{\"attributes\":{\"POSITION\":")+std::to_string(p)+",\"NORMAL\":"+std::to_string(n)+",\"TEXCOORD_0\":"+std::to_string(t)+",\"JOINTS_0\":"+std::to_string(j)+",\"WEIGHTS_0\":"+std::to_string(w)+(side<0 ? "" : ",\"TANGENT\":"+std::to_string(side))+(tint<0 ? "" : ",\"COLOR_0\":"+std::to_string(tint))+"},\"indices\":"+std::to_string(i)+",\"material\":"+std::to_string(part==3 ? wing : mat)+"}"; }
        meshes+=(l ? "," : "")+std::string("{\"name\":\"")+names[l]+"\",\"primitives\":["+prims+"]}"; }
    const std::string coat=hair.length<=0 ? "" : ",{\"name\":\"coat "+num(hair.length)+" "+num(hair.width)+(hair.round ? " round" : "")+(hair.hang>0 ? " hang "+num(hair.hang)+" "+num(hair.girth)+" "+num(hair.low) : "")+"\"}";      // its name tells the scene what hair to grow; the only faces it may have are the broad locks of a hanging coat, which stand for that hair where it has not grown
    const auto& w=b.genome; const std::string dye=w.dye.x<=0 ? "" : ",{\"name\":\"dye "+num(w.dye.x)+" "+num(w.dye.y)+" "+num(w.dye.z)+" "+num(w.bleach)+" "+num(w.winter)+"\"}";      // how the beasts of the kind differ from each other (CloakKin.h)
    const std::string cover=hideOf(b), hide=cover.empty() ? "" : ",{\"name\":\""+cover+"\"}";
    const std::string worn=wardrobe::say(wardrobeOf(b)), wear=worn.empty() ? "" : ",{\"name\":\""+worn+"\"}";
    const int nb=int(b.bones.size()); std::vector<float> inverse; std::string joints;
    // Where the lips are painted (CreatureSkin.h), told by a node on the head: the scene parts the lower jaw there (examples/world/Jaw.h). Its scale says 2 across for who bites, 2 up for a beak, 2 ahead for a furry one, whose teeth are those of a beast and not of a lizard.
    const Genome& g=b.genome; const bool eats=g.head==Head::maw || g.head==Head::jaw, lips=(g.plan==Plan::walker || g.plan==Plan::flyer) && !g.guise && g.cover!=Cover::chitin && (eats || g.head==Head::snout || g.head==Head::blunt || g.head==Head::beak); const int mouth=nb+int(b.copies.size());
    for (int i=0;i<nb;++i) { const auto& q=b.bones[std::size_t(i)]; const V at=q.parent<0 ? q.at : q.at-b.bones[std::size_t(q.parent)].at; std::string kids; for (int k=0;k<nb;++k) if (b.bones[std::size_t(k)].parent==i) kids+=(kids.empty() ? "" : ",")+std::to_string(k); if (lips && std::string_view(q.name)=="head") kids+=(kids.empty() ? "" : ",")+std::to_string(mouth); nodes+=(i ? "," : "")+std::string("{\"name\":\"")+q.name+"\",\"translation\":["+num(at.x)+","+num(at.y)+","+num(at.z)+"]"+(kids.empty() ? "" : ",\"children\":["+kids+"]")+"}"; joints+=(i ? "," : "")+std::to_string(i); for (float v:{1.f,0.f,0.f,0.f,0.f,1.f,0.f,0.f,0.f,0.f,1.f,0.f,float(-q.at.x),float(-q.at.y),float(-q.at.z),1.f}) inverse.push_back(v); }
    std::string scene="0"; for (std::size_t l=0;l<b.copies.size();++l) { nodes+=",{\"name\":\"body"+std::to_string(l)+"\",\"mesh\":"+std::to_string(l)+",\"skin\":0}"; scene+=","+std::to_string(nb+int(l)); }
    if (lips) { const V at=b.mouth-b.headAt; nodes+=std::string(",{\"name\":\"mouth\",\"translation\":[")+num(at.x)+","+num(at.y)+","+num(at.z)+"],\"scale\":["+(eats ? "2" : "1")+","+(g.head==Head::beak ? "2" : "1")+","+(g.cover==Cover::fur ? "2" : "1")+"]}"; }
    const int bind=floats(inverse,16,"MAT4",0);
    for (std::size_t c=0;c<b.clips.size();++c) { const auto& q=b.clips[c]; std::vector<float> time; for (int k=0;k<=kKeys;++k) time.push_back(float(q.seconds*k/kKeys)); const int t=floats(time,1,"SCALAR",0,true); std::string samplers, channels; int n=0; const auto add=[&](int node, const char* path, int out) { samplers+=(n ? "," : "")+std::string("{\"input\":")+std::to_string(t)+",\"output\":"+std::to_string(out)+"}"; channels+=(n ? "," : "")+std::string("{\"sampler\":")+std::to_string(n)+",\"target\":{\"node\":"+std::to_string(node)+",\"path\":\""+path+"\"}}"; ++n; };
        std::vector<float> root; for (int k=0;k<=kKeys;++k) { const V v=b.bones[0].at+q.root[std::size_t(k%kKeys)]; for (double x:{v.x,v.y,v.z}) root.push_back(float(x)); } add(0,"translation",floats(root,3,"VEC3",0));
        for (int i=0;i<nb;++i) { double most=0; std::vector<float> turn; for (int k=0;k<=kKeys;++k) { const Q v=q.turns[std::size_t(i)][std::size_t(k%kKeys)]; most=std::max(most,std::fabs(v.x)+std::fabs(v.y)+std::fabs(v.z)); for (double x:{v.x,v.y,v.z,v.w}) turn.push_back(float(x)); } if (most>1e-5) add(i,"rotation",floats(turn,4,"VEC4",0)); }
        for (std::size_t i=0;i<q.size.size();++i) if (q.size[i]!=1 || std::string_view(b.bones[i].name).substr(0,5)=="tool_") { std::vector<float> size; for (int k=0;k<=kKeys;++k) for (int a=0;a<3;++a) size.push_back(float(q.size[i])); add(int(i),"scale",floats(size,3,"VEC3",0)); }
        clips+=(c ? "," : "")+std::string("{\"name\":\"")+q.name+"\",\"samplers\":["+samplers+"],\"channels\":["+channels+"]}"; }
    while (bin.size()%4) bin.push_back('\0');
    std::string text="{\"asset\":{\"version\":\"2.0\",\"generator\":\"GENESIS src/Creature.h\"},\"scene\":0,\"scenes\":[{\"nodes\":["+scene+"]}],\"nodes\":["+nodes+"],\"meshes\":["+meshes+"],\"skins\":[{\"joints\":["+joints+"],\"inverseBindMatrices\":"+std::to_string(bind)+",\"skeleton\":0}],\"animations\":["+clips+"],"
        "\"materials\":[{\"name\":\"skin\",\"pbrMetallicRoughness\":{\"metallicFactor\":0}},{\"name\":\"eye\",\"pbrMetallicRoughness\":{\"baseColorFactor\":[1,1,1,1],\"roughnessFactor\":0.08,\"metallicFactor\":0}}"+coat+hide+dye+(sheer ? ",{\"name\":\"wing\",\"pbrMetallicRoughness\":{\"metallicFactor\":0}}" : "")+wear+"],"
        "\"bufferViews\":["+views+"],\"accessors\":["+access+"],\"buffers\":[{\"byteLength\":"+std::to_string(bin.size())+"}]}"; while (text.size()%4) text.push_back(' ');
    std::string o; const auto u32=[&](std::uint32_t v) { o.append(reinterpret_cast<const char*>(&v),4); }; u32(0x46546c67u); u32(2); u32(std::uint32_t(28+text.size()+bin.size())); u32(std::uint32_t(text.size())); u32(0x4e4f534au); o+=text; u32(std::uint32_t(bin.size())); u32(0x004e4942u); o+=bin; return o;
}

} // namespace aiverse::genesis::creature
