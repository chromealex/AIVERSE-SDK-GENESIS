#pragma once
// A layer of the world viewer: what is in the sea. The sea itself, its surface from both sides and the water between, is Sea.h; this
// layer is drawn right after it, in the same light:
//
//   eye      it opens to the light that is left and finds white again; without that all below 60 m would be one dark blue
//   lamp     a searchlight on the bed, on wrecks and on whoever comes near, from the twilight down; its shadows, bounce and glow: Lamp.h
//   life     SeaLife.h: corals, weeds, fish, whales; models of tools/blender/sea.py, moved here vertex by vertex
//   silt     sand and mud that rise from the bed after a swimmer: Silt.h, SiltPass.h
//   litter   what clouds the water: silt, algae, peat; Murk.h
//   water    shafts of light under the waves, flakes that sink, bubbles of the plunge, sparks of living light in the dark
//
// The host brings files and tiles of the bed when asked, in any order and at any time, so the way under water never waits:
//
//   undersea.askModel=[](const std::string& file) {...};      later  undersea.model(dev, file, bytes, size, w, h, rgba);
//   wants() names tiles of the bed, give() takes what growBed() of SeaKinds.h made of them
//
// Add it after the sea. Air must not be drawn under water. To light the bed by the lamp in full detail, the host draws groundSheet at the
// full size while under(), and the normal of the ground (body axes, n*.5+.5) in groundMarks; normals(true) says that it does.
#include "Hide.h"
#include "Lamp.h"
#include "Murk.h"
#include "Sea.h"
#include "SeaLife.h"
#include "SiltPass.h"
#include "../../src/CreatureEye.h"
#include <map>
#include <set>

namespace genesis::world {

class Undersea final : public Layer {
public:
    std::function<void(const std::string&)> askModel;
    /// Other layers with animals of their own at some place: the hot springs.
    std::function<void(const Frame&, const SeaLife::Put&)> guests;

    explicit Undersea(Sea& sea, bool phone=false) : sea_(sea), phone_(phone), silt_(phone ? 900 : 3000), life_([this](const std::string& f) { return shape(f); }) {}
    const char* name() const override { return "undersea"; }
    void instant(bool on) { instant_=on; }              // everything at once, for stills
    /// The cloud of bubbles of an entry through the surface, so many seconds old; the page never needs it, checks do.
    void splash(Vec at, double seconds) { entered_=at; air_=seconds; }
    void normals(bool on) { normals_=on; }
    /// What stands on the bed beside the animals: it throws shadows and light in the lamp.
    Stage stage;
    /// Beside a wreck the camera keeps the red of rust and the lamp has a wider face, as on a survey vessel.
    void survey(bool on) { survey_=on; }
    /// What the water about the eye is like; the sea itself is told by its own model.
    void murk(const Murk& m) { murk_=m.whole(); }
    /// The line of the water stands on the glass: the eye opens halfway for the dark half of the picture, white() is for that half alone.
    void split(bool on) { split_=on; }
    /// The light of the lamp from surface to surface; off for comparison.
    void bounce(bool on) { bounce_=on; }
    const Lamp& lamp() const { return lantern_; }
    /// It is dark enough for the lamp to burn.
    bool lit() const { return lamp_>4; }
    /// No day at all: whatever the sun lights in the picture is black, only the lamp's own passes show the ground.
    bool black() const { return shown_ && dark_>=1 && lit(); }
    /// And the eye has closed to what the day lit above: the lamp's pass lays its picture over all that was drawn before it, and no other full-screen pass is needed.
    bool blind() const { return black() && std::max({white_.x,white_.y,white_.z})<1e-4; }
    /// The lamp alone gives the picture its light: a camera at its highest gain, with grain. By day it needs none.
    bool night() const { return lit() && share_>.5; }
    SeaLife& life() { return life_; }
    const Silt& silt() const { return silt_; }
    /// The body with the sea: what lives there is said by life().earth(), life().computed(text) or life().none().
    void set(int body, double coldC=-19, double middleC=15) { body_=body; coldC_=coldC; middleC_=middleC; airC_=middleC; sst_.clear(); white_={}; }
    /// Measured temperature of the surface: equirectangular, row 0 at the north pole, column 0 at 180 W; C = value*scale+low.
    void temperatures(int w, int h, const std::uint8_t* t, double scale, double low) { sstWidth_=w; sst_.clear(); for (int i=0;i<w*h;++i) sst_.push_back(float(t[i]*scale+low)); }

    /// A picture of a model as RGBA.
    struct Sheet4 { int w, h; const std::uint8_t* rgba; };
    /// The files of examples/atlas/sea: the .bin after inflate, NAME.webp and NAME.r.webp (rgb the height of the skin, alpha 1 - .7 of the light
    /// that comes through); without the second the skin is smooth. Bytes may go away after the call.
    bool model(gfx::Device& dev, const std::string& file, const std::uint8_t* bytes, std::size_t size, int w, int h, const std::uint8_t* rgba, const Sheet4& relief={}) {
        Model m; std::uint32_t n=0;
        if (size>=4) std::memcpy(&n,bytes,4);
        const bool grown=n>256; if (grown) n-=256;      // moved by its joints (DescendedSea.h)
        if (n<1 || n>4 || size<4+12*std::size_t(n) || !rgba || w<1 || h<1) { models_[file].state=Model::Lost; return false; }
        std::size_t at=4+12*std::size_t(n);
        for (std::uint32_t i=0;i<n;++i) {
            float half; std::uint32_t nv, ni;
            std::memcpy(&nv,bytes+4+i*12,4); std::memcpy(&ni,bytes+8+i*12,4); std::memcpy(&half,bytes+12+i*12,4);
            const std::size_t v=std::size_t(nv)*16, k=std::size_t(ni)*2;
            if (nv>65536 || ni>4000000 || at+v+k>size) { models_[file].state=Model::Lost; return false; }
            if (!i) {
                int lo[2]={0,0}, hi[2]={0,0};
                for (std::uint32_t q=0;q<nv;++q) { std::int16_t p[2]; std::memcpy(p,bytes+at+std::size_t(q)*16,4); for (int a=0;a<2;++a) { lo[a]=std::min<int>(lo[a],p[a]); hi[a]=std::max<int>(hi[a],p[a]); } }
                m.shape={half,(hi[0]-lo[0])/32767.*half,lo[1]/32767.*half,hi[1]/32767.*half,int(n),grown};
            }
            if (!i && !grown) {      // a light that hangs before the mouth: SeaCreature.h gives its points the bend 1
                double sum[3]{}, wide=0; int many=0; for (int pass=0;pass<2;++pass) for (std::uint32_t q=0;q<nv;++q) { const auto* o=bytes+at+std::size_t(q)*16; std::int16_t p[4]; std::memcpy(p,o,8); if (o[11]!=4 || p[3]<32700) continue; if (!pass) { ++many; for (int a=0;a<3;++a) sum[a]+=p[a]/32767.*half; } else for (int a=0;a<3;++a) wide=std::max(wide,std::fabs(p[a]/32767.*half-sum[a]/many)); }
                if (many) { for (int a=0;a<3;++a) m.bait[a]=float(sum[a]/many); m.bait[3]=float(wide); } }
            gfx::BufferDesc b; b.size=v; b.data=bytes+at; b.label="sea life"; m.vertices[i]=dev.createBuffer(b); at+=v;
            b.type=gfx::BufferType::Index; b.size=k; b.data=bytes+at; m.indices[i]=dev.createBuffer(b); m.count[i]=ni; m.nodes[i]=nv; at=(at+k+3)&~std::size_t(3);
        }
        if (grown && !joints(dev,m,bytes+at,size-at)) { free(dev,m); models_[file].state=Model::Lost; return false; }
        gfx::TextureDesc t; t.width=w; t.height=h; t.mipmaps=true; t.data=rgba; t.label="sea life"; m.skin=dev.createTexture(t);
        if (float deep=0;relief.rgba && size>=at+4) {       // the last number of the file: metres from the lowest to the highest of the skin
            std::memcpy(&deep,bytes+size-4,4); t.width=relief.w; t.height=relief.h; t.data=relief.rgba; m.relief=dev.createTexture(t); if (m.relief.valid() && std::isfinite(deep)) m.deep=std::clamp(deep/float(m.shape.half),0.f,.2f);
        }
        m.state=m.skin.valid() ? Model::Ready : Model::Lost; m.used=now_; m.bytes=(double(w)*h+(m.relief.valid() ? double(relief.w)*relief.h : 0))*4*4/3+double(size);
        free(dev,models_[file]); models_[file]=m;
        return m.state==Model::Ready;
    }
    void lost(const std::string& file) { models_[file].state=Model::Lost; }
    void wants(std::vector<Want>& out) override { if (!close_) return; double w=1e3; for (const auto& t:life_.missing()) out.push_back({body_,t,w--}); }
    void give(gfx::Device&, int body, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override {
        constexpr std::size_t n=std::size_t(planet::Seabed::kPatch+1)*std::size_t(planet::Seabed::kPatch+1);
        if (body!=body_) return;
        if (size!=n*sizeof(Bed)+sizeof airC_) { life_.take(t,nullptr); return; }
        std::vector<Bed> places(n); std::memcpy(places.data(),bytes,n*sizeof(Bed)); std::memcpy(&airC_,bytes+n*sizeof(Bed),sizeof airC_);
        life_.take(t,places.data());
    }

    bool init(gfx::Device& dev) override {
        places_=sheet(dev,kRows);
        gfx::TextureDesc d; d.width=d.height=kRays; d.renderTarget=true; d.label="sea rays"; rays_=dev.createTexture(d);
        const std::uint32_t none=0; d={}; d.width=d.height=1; d.data=&none; none_=dev.createTexture(d);
        const int slots=sea_.textures(), skin=slots, rows=slots+1, map=slots+2, blocks=5;
        const std::string optics=sea_.optics()+kBlock, light=optics+"uniform sampler2D tex"+std::to_string(skin)+";\n#define SKIN tex"+std::to_string(skin)+"\n"+Lamp::glsl(map,phone_)+kLit;
        vertex_=std::string(kPlaceGlsl)+kBlock+"uniform highp sampler2D tex"+std::to_string(rows)+";\n#define ROWS tex"+std::to_string(rows)+"\n"+kLiving+kBeast;
        beast_=light+"uniform highp sampler2D tex"+std::to_string(map+1)+";\n#define LAMP_GLOW tex"+std::to_string(map+1)+"\n"+"uniform sampler2D tex"+std::to_string(map+2)+";\n#define RELIEF tex"+std::to_string(map+2)+"\n#define HIDE_WET\n"+Hide::kGlsl+aiverse::genesis::creature::eye::kGlsl+kLiving+kSkin; flakeV_=std::string(kPlaceGlsl)+kNoiseGlsl+kBlock+kFlakeVertex; flakeF_=light+kFlake;
        const auto shader=[&](const std::string& v, const std::string& f, int textures, const char* label) {
            gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.textureSlots=textures; s.uniformSlots=blocks; s.label=label;
            const auto h=dev.createShader(s); if (!h.valid()) error_=std::string(label)+": "+std::string(dev.lastError()); return h; };
        life3d_=shader(vertex_,beast_,map+3,"sea life"); castShader_=shader(vertex_,"void main(){}\n",rows+1,"sea life shadow"); flake_=shader(flakeV_,flakeF_,map+1,"sea flakes");
        const std::string bubbleV=std::string(kPlaceGlsl)+kNoiseGlsl+kBlock+kBubbleVertex; bubble_=shader(bubbleV,light+kBubble,map+1,"sea bubbles");
        litter_=shader(std::string(kPlaceGlsl)+kNoiseGlsl+kBlock+kMurkVertex,light+kMurk,map+1,"sea litter");
        halo_=shader(std::string(kPlaceGlsl)+kBlock+"uniform highp sampler2D tex"+std::to_string(rows)+";\n#define ROWS tex"+std::to_string(rows)+"\n"+kLiving+kHaloVertex,light+kLiving+kHalo,map+1,"sea halos");
        if (!life3d_.valid() || !castShader_.valid() || !flake_.valid() || !bubble_.valid() || !litter_.valid() || !halo_.valid()) return false;
        gfx::PipelineDesc p; p.shader=life3d_; p.stride=16; p.attrCount=4; p.cull=gfx::CullMode::None; p.label="sea life";
        for (std::uint32_t i=0;i<4;++i) p.attrs[i]={i,gfx::VertexFormat::UByte4,i*4};
        solid_=dev.createPipeline(p);
        auto q=p; q.blend=gfx::BlendMode::Premultiplied; clear_=dev.createPipeline(q);
        q=p; q.shader=castShader_; q.depthOnly=true; q.depthBiasConstant=2; q.depthBiasSlope=2.5f; cast_=dev.createPipeline(q);
        q={}; q.shader=flake_; q.indexType=gfx::IndexType::None; q.cull=gfx::CullMode::None; q.blend=gfx::BlendMode::Additive; q.depthWrite=false; q.label="sea flakes"; flakes_=dev.createPipeline(q);
        q.shader=halo_; q.label="sea halos"; halos_=dev.createPipeline(q);
        q.shader=bubble_; q.blend=gfx::BlendMode::Premultiplied; q.label="sea bubbles"; bubbles_=dev.createPipeline(q);
        q.shader=litter_; q.label="sea litter"; litters_=dev.createPipeline(q);
        const std::vector<gfx::PixelFormat> scene{gfx::PixelFormat::RGBA8};
        const bool ok=eyePass_.init(dev,"sea eye",{std::string(kBlock)+"layout(location=0) out vec4 o; in vec2 vUv; void main(){ vec2 c=vUv-.5; o=vec4(lGain.rgb*(1.-.45*dot(c,c)*lMisc.w),1.); }\n",0,4,scene,gfx::BlendMode::Multiply}) &&
            lantern_.init(dev,light,map+1,map,phone_) && siltPass_.init(dev,light,slots,phone_) && lampPass_.init(dev,"sea lamp",{light+"uniform highp sampler2D tex"+std::to_string(rows)+",tex"+std::to_string(map+1)+";\n#define LAMP_GI tex"+std::to_string(rows)+"\n#define LAMP_GLOW tex"+std::to_string(map+1)+(phone_ ? "\n#define FILL .05\n" : "\n#define FILL .02\n#define LOOKS 10\n")+Lamp::kGather+(phone_ ? kNoCorners : kCorners)+kLamp,map+2,blocks,scene,gfx::BlendMode::Additive,false,false,false,true}) &&
            raysPass_.init(dev,"sea rays",{optics+"in vec2 vUv; void main(){ o=vec4(vec3(seaCaustic((vUv*2.-1.)*RAYS,7.,.22)*.25),1.); }\n",slots,4,scene});
        if (!ok) error_=siltPass_.error()+eyePass_.error()+lantern_.error()+lampPass_.error()+raysPass_.error();
        return ok && solid_.valid() && clear_.valid() && cast_.valid() && flakes_.valid() && bubbles_.valid() && litters_.valid();
    }
    const std::string& error() const { return error_; }

    void prepare(gfx::Device& dev, const Frame& f) override {
        sea_.unseen(false);
        if (f.body!=body_) { if (f.body==sea_.body()) shown_=false; return; }
        const bool was=shown_; shown_=close_=false;
        const double level=f.radius+sea_.model().level, high=planet::length(f.eye)-level;
        now_=f.seconds; if (body_!=sea_.body() || high>kNearSea) { if (was) { lots_=nullptr; silt_.clear(); } if (now_-visit_>30) { shed(dev,0,30); if (visit_>0) lantern_.rest(dev); visit_=0; } return; }
        visit_=now_;
        const Lens lens=Lens::of(f);
        SeaLife::View v; v.eye=f.eye; v.radius=level; v.look=lens.z*-1; v.bed=sea_.bed(f.eye);
        if (const double own=bedHeight(planet::normalize(f.eye)); own<-1.2) v.bed=own;      // the ground that is drawn: the sheet of depths the sea keeps for its waves may still hold the coarse mountain there
        v.sst=surfaceC(planet::normalize(f.eye)); v.seconds=f.seconds; v.dt=f.dt; v.still=instant_; v.phone=phone_;
        if (sea_.model().locked) v.solarHigh=std::asin(std::clamp(planet::dot(planet::normalize(f.eye),f.turn[0]*double(f.sun.x)+f.turn[1]*double(f.sun.y)+f.turn[2]*double(f.sun.z)),-1.,1.))*180/planet::kPi;
        v.pixels=f.height/(2*double(lens.wide[1])); shed(dev,v.bed>-1.2 && high>0 ? 0 : phone_ ? 60e6 : 160e6,30);         // over dry land nobody waits for them
        if (v.bed<-1.2 && high<kNearSea*std::min(1.,-v.bed/40+.1)) { load(v,high<150); v.sst=surfaceC(planet::normalize(f.eye)); }
        // An eye that has come up gets used to the day again; at the skin of the water its lower half looks on through the same white (Waterline.h).
        if (!sea_.under() || !sea_.shown()) { if (split_ && sea_.shown()) { const Vec half=root(wants(planet::dot(planet::normalize(f.eye),toBody(f)),0)); if (planet::length(white_)<=0) white_={1,1,1}; white_=instant_ ? half : white_+(half-white_)*(1-std::exp(-f.dt/.45)); }
            else if (planet::length(white_)>0) white_=white_+(Vec{1,1,1}-white_)*(1-std::exp(-f.dt/.45));
            air_=-1; above_=true; return; }
        if (!was) { life_.enter(); if (above_ && !instant_ && high>-1.5) { air_=0; entered_=f.eye; } }
        above_=false;
        shown_=true;
        light(f,lens,v); sea_.unseen(blind());
        const auto side=[&](Vec axis, double k) { return planet::normalize(axis+lens.z*(-k)); };
        v.sides={side(lens.x,lens.wide[0]),side(lens.x*-1,lens.wide[0]),side(lens.y,lens.wide[1]),side(lens.y*-1,lens.wide[1])};
        v.sight=sight_; v.dark=dark_;
        if (guests) life_.guests=[&](const SeaLife::Put& put) { guests(f,put); }; else life_.guests=nullptr;
        lots_=&life_.draw(v); life_.guests=nullptr;
        std::vector<float>& a=rows_; a.clear(); first_.clear();
        for (const auto& lot:*lots_) { first_.push_back(int(a.size()/12)); for (const auto& r:lot.rows) { if (a.size()>=std::size_t(kRow*kRows*12)) break; const float* q=r.at; a.insert(a.end(),q,q+12); } }
        first_.push_back(int(a.size()/12));
        if (!a.empty()) {
            const int rows=(first_.back()+kRow-1)/kRow; a.resize(std::size_t(rows)*kRow*12);
            gfx::TextureUploadDesc u; u.width=kRow*3; u.height=rows; u.rowPitchBytes=kRow*48; u.slicePitchBytes=u.rowPitchBytes*rows; u.data=a.data(); dev.updateTextureRegion(places_,u);
        }
        raise(f,level,v);
        if (lamp_>0) {
            const Vec up=planet::normalize(f.eye), at{u_.lamp.x,u_.lamp.y,u_.lamp.z}, to{u_.aim.x,u_.aim.y,u_.aim.z};
            const auto beasts=[&](gfx::Device& d, const Frame& g) { Block b=u_; matrix(b.clip,g.sunClip,g); b.unit.y=0; d.setPipeline(cast_); draw(d,b,nullptr,Shadow); };
            lantern_.shadow(dev,f,at,to,up,stage,[&](const Frame& g) { beasts(dev,g); },survey_ ? .11 : .05);
            LampBounce::Lamp l; l.at=f.eye+at; l.to=to; l.half=kHalfLight; const Vec lost=sea_.lossAlong(); const double way=std::min(ahead_,12.);
            l.colour={float(lamp_*u_.tint.x*std::exp(-lost.x*way)),float(lamp_*u_.tint.y*std::exp(-lost.y*way)),float(lamp_*u_.tint.z*std::exp(-lost.z*way))};
            if (!bounce_ || phone_) lantern_.bounce.off(); else lantern_.bounce.follow(dev,f.eye+lens.z*(-std::min(ahead_,8.)),l,[&](Vec c, double reach, Solids& q) { bedAround(c,reach,q); if (stage.solids) stage.solids(c,reach,q); },f.dt,2.,instant_);
            lantern_.set(f.eye);
            lantern_.glow(dev,f.width,f.height,[&] { sea_.bind(dev,f); dev.setTexture(sea_.textures(),rays_); lantern_.bind(dev); dev.setUniforms(3,&u_,sizeof(u_)); });
        } else lantern_.bounce.off();
        if (rayShare_>0 && openTargets(dev,{rays_},false,true)) { raysPass_.use(dev); sea_.bind(dev,f); dev.setUniforms(3,&u_,sizeof(u_)); dev.draw(3); dev.endPass(); }
        siltPass_.prepare(dev,f,lens,silt_,level,[&](Vec d) { return bedHeight(d); },lamp_>0 ? lantern_.sheet() : none_,[&] { sea_.bind(dev,f); lantern_.bind(dev); dev.setUniforms(3,&u_,sizeof(u_)); },instant_);
        if (air_>=0 && (air_+=f.dt)>5) air_=-1;
    }
    void shadow(gfx::Device& dev, const Frame& f) override {
        if (!shown_ || !lots_ || dark_>.9) return;
        Block b=u_; matrix(b.clip,f.sunClip,f); b.unit.y=0;
        dev.setPipeline(cast_); draw(dev,b,nullptr,Shadow);
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (!shown_ || f.body!=body_) return;
        const auto pass=[&](const Program& p) { p.use(dev); sea_.bind(dev,f); dev.setTexture(sea_.textures(),rays_); dev.setUniforms(3,&u_,sizeof(u_)); dev.draw(3); };
        const bool alone=blind(); if (!alone) pass(eyePass_);
        lantern_.bind(dev);
        if (lamp_>0 || rayShare_>0) { lampPass_.use(dev,alone); sea_.bind(dev,f); const int n=sea_.textures(); dev.setTexture(n,rays_); dev.setTexture(n+1,lantern_.bounce.sheet()); lantern_.bind(dev); dev.setTexture(n+3,lamp_>0 ? lantern_.sheet() : none_); dev.setUniforms(3,&u_,sizeof(u_)); dev.draw(3); }
        if (lots_) { dev.setPipeline(solid_); draw(dev,u_,&f,Solid); dev.setPipeline(clear_); draw(dev,u_,&f,Clear); if (dark_>.02) { dev.setPipeline(halos_); draw(dev,u_,&f,Halo); } }
        siltPass_.draw(dev);
        dev.setPipeline(flakes_); sea_.bind(dev,f); lantern_.bind(dev); dev.setTexture(sea_.textures(),none_); dev.setUniforms(3,&u_,sizeof(u_)); dev.draw(phone_ ? 600*6 : 3200*6);
        if (u_.litter.w>0) { dev.setPipeline(litters_); dev.draw((phone_ ? 7000 : 48000)*6); }
        if (air_>=0) { dev.setPipeline(bubbles_); dev.draw(phone_ ? 1800*6 : 7000*6); }
    }
    int host() const override { return body_; }
    double ready() const override {
        if (asked_.empty() && !shown_) return 1;
        int have=0, all=0; for (const auto& f:asked_) { const auto i=models_.find(f); have+=i!=models_.end() && i->second.state!=Model::Asked; ++all; }
        return std::min(all ? .3+.7*have/all : 1.,shown_ ? .4+.6*life_.ready() : 1.);
    }
    bool under() const { return shown_; }
    /// What the eye calls white, as a gain on the picture.
    Vec white() const { return planet::length(white_)>0 ? white_ : Vec{1,1,1}; }

    // For whoever is drawn in this light after it (Vents.h): Sea::optics() with lampOn, dayAt, lit, seen and the block U3 of kBlock.
    std::string optics() const { const auto n=std::to_string(sea_.textures()); return sea_.optics()+kBlock+"uniform sampler2D tex"+n+";\n#define SKIN tex"+n+"\n"+kLit; }
    int textures() const { return sea_.textures()+1; }
    /// The block U3 for a vertex shader of whoever is drawn after it: lClip, lUnit and the rest, see kBlock.
    static const char* words() { return kBlock; }
    void bind(gfx::Device& dev, const Frame& f) const { sea_.bind(dev,f); dev.setTexture(sea_.textures(),rays_); dev.setUniforms(3,&u_,sizeof(u_)); }
    /// The lamp (metres from the eye, body axes; w its light), where it aims (w: 1 in the dark), how far one sees.
    float4 lampAt() const { return u_.lamp; }
    float4 lampAim() const { return u_.aim; }
    float4 lampTint() const { return u_.tint; }
    double sight() const { return sight_; }
    /// 0..1: how much of the light here is the lamp's, by the depth and the hour alone.
    double dim() const { return share_; }
    /// How far the lamp's shadows still show, m: some lengths of the way to what the camera is set for.
    double shade() const { return std::clamp(ahead_*6,20.,60.); }
    bool normals() const { return normals_; }

    /// For the page.
    struct Reading { double depthM=0, bedM=0, pressurePa=0, temperatureC=0, light=1; bool measured=false; };
    Reading reading() const {
        const auto& m=sea_.model(); const double z=sea_.depth(), g=m.gravity, s=surface_;
        const double cold=std::min(s,sst_.empty() ? std::clamp(coldC_*.2+1,-1.5,std::max(1.5,middleC_-12)) : 1.4), warm=z<50 ? 1 : .72*std::exp(-(z-50)/230)+.28*std::exp(-(z-50)/1050);
        return {z,bedM_,m.pressurePa+g*(1025*z+.0023*(g/9.80665)*z*z),cold+(s-cold)*warm+std::max(0.,z-4000)*1.5e-4*g/9.80665,std::exp(-sea_.lossDown().z*z),!sst_.empty()};
    }
    void rest(gfx::Device& dev, int body) override { if (body==body_) { lantern_.rest(dev); shed(dev,0,-1); } }
    /// All kinds together are half a gigabyte. Over `most` bytes those go that nobody has asked for in `idle` seconds, the longest unseen first.
    void shed(gfx::Device& dev, double most, double idle) {
        double all=0; for (const auto& [f,m]:models_) all+=m.bytes;
        while (all>most) {
            auto old=models_.end(); for (auto i=models_.begin();i!=models_.end();++i) if (i->second.state==Model::Ready && now_-i->second.used>idle && (old==models_.end() || i->second.used<old->second.used)) old=i;
            if (old==models_.end()) return;
            all-=old->second.bytes; free(dev,old->second); asked_.erase(old->first); models_.erase(old);
        }
    }
    void shutdown(gfx::Device& dev) override {
        for (auto& [f,m]:models_) free(dev,m);
        models_.clear(); lantern_.shutdown(dev); siltPass_.shutdown(dev); drop(dev,places_); drop(dev,rays_); drop(dev,none_);
        for (auto* p:{&solid_,&clear_,&cast_,&flakes_,&bubbles_,&litters_,&halos_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto* s:{&life3d_,&castShader_,&flake_,&bubble_,&litter_,&halo_}) { if (s->valid()) dev.destroyShader(*s); *s={}; }
        for (auto* p:{&eyePass_,&lampPass_,&raysPass_}) p->shutdown(dev);
    }

private:
    static constexpr int kRow=256, kRows=16, kRays=128;             // places of 4096 bodies; the sheet of rays
    static constexpr double kNearSea=2500;                          // from here down the models come in, one by one
    struct Model { enum State { Asked, Ready, Lost } state=Asked; LifeShape shape; gfx::BufferHandle vertices[4], indices[4]; std::uint32_t count[4]{}, nodes[4]{}; gfx::TextureHandle skin, relief; float deep=0; double used=0, bytes=0; int row=0, rows=0, joints=0; std::vector<int> points; Hide hide{}; float eye[4]{}, bait[4]{}; };      // bait: the light on a rod, metres of the model, and its radius; row, rows: of a grown body its movement and the joints of its points in the sheet of places; points: where each level begins there; eye: iris, pupil
    struct Block { float clip[16]; float4 unit, body, form, main, second, flow, lamp, aim, gain, misc, air, up, tint, hide, murk, litter; };
    Sea& sea_; bool phone_; Silt silt_; SiltPass siltPass_; Solids near_; Vec nearAt_{}; double nearAge_=1e9; bool instant_=false, normals_=false, shown_=false, close_=false, above_=false;
    SeaLife life_;
    int body_=-1, sstWidth_=0;
    double coldC_=-19, middleC_=15, airC_=15, surface_=15, bedM_=0, air_=-1, sight_=60, dark_=0, lamp_=0, ahead_=5, pale_=1, rayShare_=0, share_=0; bool survey_=false, bounce_=true, split_=false, tall_=false;
    std::vector<float> sst_;
    std::map<std::string,Model> models_;
    std::set<std::string> asked_; double now_=0, visit_=0;
    const std::vector<LifeLot>* lots_=nullptr;
    std::vector<float> rows_; std::vector<int> first_;
    Block u_{}; Vec white_{}, entered_{}, stirred_{}; std::size_t fish_=0;
    gfx::TextureHandle places_, rays_, none_;
    gfx::ShaderHandle life3d_, castShader_, flake_, bubble_, litter_, halo_; gfx::PipelineHandle solid_, clear_, cast_, flakes_, bubbles_, litters_, halos_; Murk murk_;
    Program eyePass_, lampPass_, raysPass_; Lamp lantern_;
    std::string error_, vertex_, beast_, flakeV_, flakeF_;

    static gfx::TextureHandle sheet(gfx::Device& dev, int rows) { gfx::TextureDesc d; d.width=kRow*3; d.height=rows; d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.label="sea life places"; return dev.createTexture(d); }
    /// The movement of a grown body goes into the sheet the places are read from, below them: no program has a slot to spare. The sheet grows when the first of them comes.
    bool joints(gfx::Device& dev, Model& m, const std::uint8_t* bytes, std::size_t size) {
        std::uint32_t head[2]; float say[8]; if (size<sizeof head+sizeof say+4) return false; std::memcpy(head,bytes,sizeof head); std::memcpy(say,bytes+sizeof head,sizeof say); if (head[0]<1 || head[0]>255 || head[1]!=24) return false;
        std::size_t all=std::size_t(head[0])*48; m.points.clear(); for (int l=0;l<m.shape.levels;++l) { m.points.push_back(int(all)); all+=m.nodes[l]; } if (size<sizeof head+sizeof say+all*16+4) return false;
        const int wide=kRow*3, rows=int((all+std::size_t(wide)-1)/std::size_t(wide)), most=kRows+(phone_ ? 512 : 1024); int row=kRows; for (bool again=true;again;) { again=false; for (const auto& [f,o]:models_) if (o.rows && row<o.row+o.rows && o.row<row+rows) { row=o.row+o.rows; again=true; } } if (row+rows>most) return false;
        if (!tall_) { const auto more=sheet(dev,most); if (!more.valid()) return false; drop(dev,places_); places_=more; tall_=true; }
        std::vector<float> a(std::size_t(rows)*std::size_t(wide)*4,0); std::memcpy(a.data(),bytes+sizeof head+sizeof say,all*16); gfx::TextureUploadDesc u; u.y=row; u.width=wide; u.height=rows; u.rowPitchBytes=wide*16; u.slicePitchBytes=u.rowPitchBytes*rows; u.data=a.data(); dev.updateTextureRegion(places_,u);
        m.row=row; m.rows=rows; m.joints=int(head[0]); m.hide={int(say[1]),say[2],say[3]}; std::copy(say+4,say+8,m.eye); return true;
    }
    static void free(gfx::Device& dev, Model& m) {
        for (auto* b:{&m.vertices,&m.indices}) for (auto& q:*b) { if (q.valid()) dev.destroyBuffer(q); q={}; }
        drop(dev,m.skin); drop(dev,m.relief); m.rows=0;
    }
    const LifeShape* shape(const std::string& file) {
        const auto [i,fresh]=models_.try_emplace(file);
        i->second.used=now_; if (fresh) { asked_.insert(file); if (askModel) askModel(file); }
        return i->second.state==Model::Ready ? &i->second.shape : nullptr;
    }
    // Before the dive: models two at a time, then the bed under the eye.
    void load(const SeaLife::View& v, bool close) {
        if (askModel) {
            int busy=0; for (const auto& [f,m]:models_) busy+=m.state==Model::Asked;
            const auto wanted=life_.wanted(v); for (const auto& f:wanted) if (const auto i=models_.find(f); i!=models_.end()) i->second.used=now_;
            if (busy<2 || instant_) for (const auto& f:wanted) if (!models_.contains(f)) { shape(f); if (++busy>=2 && !instant_) break; }
        }
        if ((close_=close)) life_.approach(v);
    }
    double surfaceC(Vec d) {
        if (sst_.empty()) return surface_=std::max(airC_-3,-1.8);
        const int w=sstWidth_, h=int(sst_.size())/w;
        const double x=(planet::longitude(d)/360+.5)*w-.5, y=std::clamp((.5-planet::latitude(d)/180)*h-.5,0.,h-1.), i=std::floor(x), j=std::min(std::floor(y),h-2.);
        const auto at=[&](int a, int b) { return double(sst_[std::size_t(int(j)+b)*std::size_t(w)+std::size_t(((int(i)+a)%w+w)%w)]); };
        return surface_=std::max(life::mix(life::mix(at(0,0),at(1,0),x-i),life::mix(at(0,1),at(1,1),x-i),y-j),-1.8);
    }
    // sea clip of scene places to clip of places in the body's axes
    static void matrix(float* to, const aiverse::render::mat4& clip, const Frame& f) {
        aiverse::render::mat4 turn; const Vec body[3]={{1,0,0},{0,1,0},{0,0,1}};
        for (int c=0;c<3;++c) { const auto v=f.toSceneAxis(body[c]); turn.at(0,c)=v.x; turn.at(1,c)=v.y; turn.at(2,c)=v.z; }
        const auto m=clip*turn; std::copy(m.m,m.m+16,to);
    }
    static Vec toBody(const Frame& f) { return f.turn[0]*double(f.sun.x)+f.turn[1]*double(f.sun.y)+f.turn[2]*double(f.sun.z); }
    static Vec root(Vec v) { return {std::sqrt(v.x),std::sqrt(v.y),std::sqrt(v.z)}; }
    // The gain an eye calls white with, under a star so high and so much water; left: the light that is there.
    Vec wants(double mu, double z, double* light=nullptr) const {
        const Vec kd=sea_.lossDown(); const double high=std::pow(std::clamp(mu,.06,1.),1.15), day=life::smooth(-.06,.1,mu);
        const double r=(.92*high+.08)*day*std::exp(-kd.x*z), g=(.88*high+.08)*day*std::exp(-kd.y*z), b=(.80*high+.08)*day*std::exp(-kd.z*z), left=std::max(g,b*.8); if (light) *light=left;
        // The eye opens as far as it can, and calls white the light it lives in. It cannot keep up with the depth: at 200 m (.2 % of the light) the picture has a fifth of its brightness, from 1000 m on none.
        const double open=std::exp(-std::pow(z/140,1.2))*1.4*(1+.25*life::smooth(0,40,z))/std::pow(std::max(left,1e-4),.93), e=1e-9;
        // The light of the night is blue: with it brown silt looks grey-green, so there the eye is set warmer; and little of that light gets through muddy water.
        const double thick=life::smooth(16,4,murk_.sight)*(1-day), dim=life::mix(1,.3,thick), warm=thick*(1-day)*(1-day)*(1-day);
        return {dim*life::mix(1,1.4,warm)*open*std::clamp(std::pow((b+e)/(r+e),.75),1.,6.),dim*open,dim*life::mix(1,.7,warm)*open*std::clamp(std::pow((g+e)/(b+e),.72),.96,3.)*life::mix(1,.86,life::smooth(8,90,z))};
    }
    void light(const Frame& f, const Lens& lens, const SeaLife::View& v) {
        const Vec up=planet::normalize(f.eye), kd=sea_.lossDown(), lost=sea_.lossAlong(); double left=0;
        const double z=sea_.litDepth(), mu=planet::dot(up,toBody(f)); const Vec want=wants(mu,z,&left);
        dark_=1-life::smooth(-5.7,-3.6,std::log10(std::max(left,1e-12)));
        bedM_=-v.bed; sight_=std::clamp(4.6/std::min({lost.x,lost.y,lost.z}),14.,130.)*life::mix(1,.5,dark_);
        const double k=instant_ ? 1 : 1-std::exp(-f.dt/.45);
        if (planet::length(white_)<=0) white_=instant_ ? want : Vec{1,1,1};
        white_=white_+(want-white_)*k;
        const double lit=share_=std::max(dark_,.8*life::smooth(90,280,z));
        // The camera is set for what it looks at: so much light and so much more red as makes grey steel grey there. Nearer things turn warm,
        // farther ones blue and dark. A lamp has its limits: past ten metres it can do no more.
        const Vec look=lens.z*-1; const double to=stage.ahead ? stage.ahead(f) : 1e9;
        // Halfway between the middle of the picture and the nearest thing in it; a slope of the bed may stand right before the eye.
        const auto reach=[&](Vec d) { d=planet::normalize(d); for (double t=.3;t<60;t*=1.25) { const Vec q=f.eye+d*t; if (planet::length(q)-f.radius-sea_.model().level<bedHeight(planet::normalize(q))) return t; } return 60.; };
        const double bed=std::sqrt(reach(look)*reach(look-lens.y*.44)), seen=std::min(to,bed), want2=seen>40 ? 5 : std::max(seen,.8);      // nothing in sight: open water does not call for more light
        ahead_=instant_ ? want2 : ahead_+(want2-ahead_)*(1-std::exp(-f.dt/.6));
        // A torch in the hand of whoever looks: it shines where the eye looks. The hand is a little off the eye, else no shadow would ever be seen.
        const double set=std::min(ahead_,10.); const Vec at=(lens.x*.18-lens.y*.12)*std::min(ahead_,1.);
        const double from=planet::length(lens.z*-set-at), way=set+from, red=std::min(way,2*kRedReach);
        pale_+=((bed<to ? .42 : 1.)-pale_)*(instant_ ? 1. : 1-std::exp(-f.dt/.6)); lamp_=kLampPower*lit*pale_*(1+from*from/(kHalfLight*kHalfLight));      // mud and sand are far paler than rust: the camera stops down
         // The photographs of divers and small vessels were taken from some metres; close by their lamp is as white as any.
        const double off=life::smooth(2,8,way), r1=survey_ ? 1.2 : life::mix(.80,.36,off), g1=survey_ ? 1. : life::mix(.96,.84,off), b1=survey_ ? 1. : life::mix(1.25,2.5,off);
        // In muddy water no camera makes up for the way any more: past three times e the light is simply gone, and the lamp is left white, so that the water shows its own colour.
        const Vec part{lost.x*red,lost.y*.95*way,lost.z*way}; const double gone=std::max(0.,std::max({part.x,part.y,part.z})-3), mud=gone/(gone+1), plain=std::exp(std::min(part.y,3.));
        const auto made=[&](double p, double by) { return float(life::mix(std::exp(std::min(p,3.))*by,plain,mud)); };
        u_.tint={made(part.x,r1),made(part.y,g1),made(part.z,b1),float(1/(kHalfLight*kHalfLight))};
        rayShare_=std::exp(-z/26)*life::smooth(.05,.4,mu);
        Block& u=u_;
        matrix(u.clip,f.camera.proj(float(f.width)/float(f.height),false)*f.camera.view(),f);
        u.unit={float(f.unit),1,float(std::fmod(f.seconds,4096)),survey_ ? 1.f : 0.f};
        const Vec east=planet::normalize(std::fabs(up.y)>.9999 ? Vec{0,0,1} : planet::cross({0,1,0},up)), north=planet::cross(up,east);
        u.flow=pack(planet::normalize(east+north*.4),1.2*std::exp(-z/18)+.25);
        u.lamp=pack(at,lamp_); u.aim=pack(planet::normalize(look*std::max(ahead_,3.)-at),dark_);
        u.gain=pack(white_,rayShare_); u.up=pack(up,z); { const Vec q=entered_-f.eye; u.air={float(q.x),float(q.y),float(q.z),float(air_)}; } u.misc={2*lens.wide[1]/float(f.height),float(sight_),normals_ ? 1.f : 0.f,1};
        // Where the flakes stand: they stay behind as the eye moves.
        const Vec box=f.eye*(1/kMurkBox); u.litter={float(box.x-std::floor(box.x)),float(box.y-std::floor(box.y)),float(box.z-std::floor(box.z)),float(murk_.dense())};
        u.murk={float(murk_.sight),float(murk_.silt),float(murk_.algae),float(murk_.peat)};
        const Vec q=f.eye*(1/kFlakes); u.second={float(q.x-std::floor(q.x)),float(q.y-std::floor(q.y)),float(q.z-std::floor(q.z)),float(f.width)/float(f.height)};
    }
    double bedHeight(Vec d) const { return stage.bed ? stage.bed(d)-sea_.model().level : sea_.bed(d*sea_.model().radius); }
    // Whoever is low over the bed stirs it: the eye, what swims near it, and the eye again on the silt that lies on a wreck.
    void raise(const Frame& f, double level, const SeaLife::View& v) {
        if (f.dt<=0) return;
        const auto bed=[&](Vec d) { const double h=bedHeight(d); const Bed k=life_.kind(d); return SiltBed{h,std::clamp(double(k.rock)+double(k.reef)*.8,0.,1.),life::smooth(90,500,-h)}; };
        const Vec up=planet::normalize(f.eye), was=stirred_; stirred_=f.eye; const double pace=planet::length(was)>1 ? planet::length(f.eye-was)/f.dt : 0;
        silt_.swimmer(f.eye,v.look,level,f.dt,bed);
        if (lots_ && planet::length(f.eye)-level-v.bed<14) {
            int left=phone_ ? 3 : 7; if (++fish_>1000) fish_=0; std::size_t k=0;
            for (const auto& lot:*lots_) { const int m=lot.kind->move; const bool swims=m && m!=6 && m!=4; for (const auto& q:lot.rows) {
                if (!swims || !left || (++k+fish_)%4) continue; const Vec at{q.at[0],q.at[1],q.at[2]}; if (const double off=planet::length(at);off>9 || (off<4 && planet::dot(at,v.look)>0)) continue;      // nor does a fish raise a curtain right before the eyes
                const double half=lot.half*q.size; if (half<.12) continue; const Vec place=f.eye+at, d=planet::normalize(place); const SiltBed b=bed(d); const double gap=planet::length(place)-level-b.height, near=std::exp(-std::max(gap-half*.3,0.)/(half*.35+.05))*(1-.94*b.rock); if (near<.05) continue;
                const Vec ahead{q.ahead[0],q.ahead[1],q.ahead[2]}, side=planet::cross(ahead,d); const double beat=std::sin(q.phase);
                Silt::Stir s; s.at=d*(level+b.height+.02)-ahead*(half*.7); s.push=side*(.25*beat*std::min(half,1.))+d*.12-ahead*.08; s.amount=near*f.dt*4*std::min(half*1.6,2.); s.size=.08+half*.25; s.kind=b.mud>.5; silt_.stir(s); --left; } }
        }
        // The nearest place of a hull that is not before the eyes, a few times a second: brown silt with rust in it comes off where one swims close by.
        if (stage.solids && survey_ && pace>.1 && pace<20) {
            if ((nearAge_+=f.dt)>.3) { nearAge_=0; near_.triangles.clear(); near_.albedos.clear(); stage.solids(f.eye,3,near_); nearAt_={}; double least=2.2; for (const auto& t:near_.triangles) { const Vec c{(t.a.x+t.b.x+t.c.x)/3.,(t.a.y+t.b.y+t.c.y)/3.,(t.a.z+t.b.z+t.c.z)/3.}; const double r=planet::length(c); if (r<least && planet::dot(c,v.look)<0) { least=r; nearAt_=f.eye+c; } } }
            if (planet::length(nearAt_)>1 && planet::dot(nearAt_-f.eye,v.look)<0) { const Vec to=nearAt_-f.eye; const double r=planet::length(to), k=life::smooth(2.8,.8,r); if (k>0) { Silt::Stir s; s.at=nearAt_; const Vec go=planet::normalize(f.eye-was); s.push=go*(.3*std::min(pace,3.))+to*(-.12/std::max(r,.3))+up*.05; s.amount=k*f.dt*2.4*std::min(pace,3.); s.size=.35; s.kind=2; silt_.stir(s); } }
        }
        const double z=sea_.depth(); Silt::Sea w; w.seconds=f.seconds; w.surge=.22*std::exp(-z/12); w.current=Vec{u_.flow.x,u_.flow.y,u_.flow.z}*(.03+.05*std::exp(-z/60));
        w.bed=[&](Vec d) { return bedHeight(d); };
        silt_.step(f.dt,w,level);
    }
    // Metres of water between the eye and the bed.
    double z0(const Frame& f) const { return planet::length(f.eye)-f.radius-sea_.model().level-sea_.bed(f.eye); }
    // The bed as the bounce needs it: every metre and a half, in the colour of silt.
    void bedAround(Vec middle, double reach, Solids& s) const {
        constexpr int n=14; const Vec up=planet::normalize(middle), x=planet::normalize(std::fabs(up.y)>.9999 ? Vec{0,0,1} : planet::cross({0,1,0},up)), y=planet::cross(up,x); const double R=sea_.model().radius+sea_.model().level, step=2*reach/n;
        aiverse::render::float3 at[n+1][n+1]; const auto silt=s.paint({.30f,.27f,.21f});
        for (int j=0;j<=n;++j) for (int i=0;i<=n;++i) { const Vec p=middle+x*((i-n*.5)*step)+y*((j-n*.5)*step), q=planet::normalize(p)*(R+sea_.bed(p))-middle; at[j][i]={float(q.x),float(q.y),float(q.z)}; }
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) { s.add(at[j][i],at[j][i+1],at[j+1][i+1],silt); s.add(at[j][i],at[j+1][i+1],at[j+1][i],silt); }
    }
    static float4 hides(const LifeModel& k, double length) { const Hide h=Hide::sea(k.file,k.move,float(length)); return {float(h.kind),h.size,h.much,0}; }
    enum Part { Solid, Shadow, Clear, Halo };
    void draw(gfx::Device& dev, Block b, const Frame* f, int part) {
        if (rows_.empty()) return;
        const int skin=sea_.textures();
        if (f) sea_.bind(dev,*f);
        dev.setTexture(skin+1,places_);
        for (std::size_t i=0;i<lots_->size();++i) {
            const LifeLot& lot=(*lots_)[i]; const double clear=SeaLife::clear(lot.kind->file); const int n=first_[i+1]-first_[i];
            if (n<1 || (part!=Halo && (part==Clear)!=(clear>0))) continue;
            const auto found=models_.find(lot.kind->file);
            if (found==models_.end() || found->second.state!=Model::Ready) continue;
            const Model& m=found->second; const LifeModel& k=*lot.kind; const std::size_t level=std::size_t(part==Shadow ? std::min(m.shape.levels-1,std::max(lot.level,1)) : lot.level);
            b.unit.w=float(first_[i]);
            b.body={float(m.shape.half),float(m.shape.length*k.form[0]),float(k.move),float(k.stroke)}; b.form={k.form[0],k.form[1],k.form[2],float(clear)};
            b.main={k.main[0],k.main[1],k.main[2],k.tinted ? 1.f : 0.f}; if (m.bait[3]>0 && !k.tinted) b.main={m.bait[0],m.bait[1],m.bait[2],-m.bait[3]}; b.second={k.second[0],k.second[1],k.second[2],m.deep}; b.hide=hides(k,m.shape.length*k.form[0]);
            if (m.shape.grown) { b.main={m.eye[3],float(m.row),float(m.joints),0}; b.second={m.eye[0],m.eye[1],m.eye[2],m.deep}; b.hide={float(m.hide.kind),m.hide.size,m.hide.much,float(m.points[level])}; }
            if (part!=Shadow) { dev.setTexture(skin,m.skin); dev.setTexture(skin+3,lamp_>0 ? lantern_.sheet() : none_); dev.setTexture(skin+4,m.relief.valid() ? m.relief : none_); }
            if (part==Halo) { if (b.main.w<0) { dev.setUniforms(3,&b,sizeof(b)); dev.draw(n*6); } continue; }
            dev.setUniforms(3,&b,sizeof(b)); dev.setVertexBuffer(m.vertices[level]); dev.setIndexBuffer(m.indices[level]);
            dev.drawIndexed(m.count[level],0,0,std::uint32_t(n));
        }
    }
    static constexpr double kFlakes=10, kLampPower=8, kHalfLight=2., kRedReach=8;                          // metres of the box the flakes fill; light of the lamp on what the eye looks at (LAMP_SET); metres where the lamp has half its light, where it still shows red

    // Places are metres from the eye in the body's axes, as in Sea.h.
    static constexpr const char* kBlock=R"(
layout(std140) uniform U3 { mat4 lClip; vec4 lUnit,lBody,lForm,lMain,lSecond,lFlow,lLamp,lAim,lGain,lMisc,lAir,lUp,lTint,lHide,lMurk,lLitter; };
// unit: metres, squeezed far things, seconds, first row; body: half size, length, motion, stroke; form.w: seen through; main.w: painted here; second.w: depth of the skin's relief in half sizes;
// second of a full picture: where the flakes stand, shape of the picture; flow.w: surge; lamp.w: its light; aim.w: dark; gain.w: rays; misc.x: a pixel at one metre, y: sight, z: normals; air: where the eye came through the surface, from the eye; w: seconds since; up.w: water over the eye; tint: what the camera gives back of each colour, one over the square of the lamp's half way; hide: what covers the body, its size in metres, how strong: Hide.h
#define RAYS 20.
#define LAMP_SET 9.
// a lamp at the shoulder is hooded, or the water before the glass would be all one sees
// Muddy water throws the lamp's light back in its own colour: the one it takes least of. Clear water does it in blue.
#define MUDDY(clear,green) mix(clear,green*pow(min(min(uLost.r,uLost.g),uLost.b)/uLost.rgb,vec3(1.5)),smoothstep(16.,4.,lMurk.x))
#define GLOWING (MUDDY(vec3(.00030,.00042,.00140),.00055)*min(1.,.4*dot(lLamp.xyz,lLamp.xyz))*min(1.,26./lLamp.w))
)";
    // Light that animals make, 0..1 of the most they give, by what it is for. h: one's own number, f: where on the body (SeaCreature.h).
    // A bait on a rod is to be found: a low glow that swells and sinks for no rhythm, now and then a flicker of a few flashes, now and then it goes dark.
    // Lights along the sides hide the body against what light is left above it; deeper down they call one's own kind, by a code of flashes all of the kind share and each gives in its own time.
    // What drifts or creeps without eyes to answer has it against whoever touches it: a rare ring of light that runs round.
    // GIVEN(living light): how long and how often: nobody has timed them on enough animals; blue-green, as nearly all light made in the deep sea.
    static constexpr const char* kLiving=R"(
#define LIVING vec3(.07,.60,.78)
float lot(float a,float b){ return fract(sin(a*12.9898+b*78.233)*43758.5453); }
float flash(float t){ return t<0.?0.:min(t/.09,1.)*exp(-max(t-.09,0.)*4.2); }
float baited(float h,float t){ t=t*mix(.75,1.3,h)+h*611.; float T=9., i=floor(t/T), u=t-i*T, a=lot(h,i), b=lot(h,i+1.);
  float low=mix(a*a,b*b,smoothstep(T*.55,T,u))*.34, s=lot(h+.37,i); if(s<.16) low*=1.-.97*smoothstep(0.,1.5,u)*smoothstep(T,T-1.5,u);
  float all=0.; if(s>.42){ float at=1.+3.*lot(h+.61,i); int n=2+int(4.*lot(h+.83,i)); for(int k=0;k<n;k++){ all=max(all,flash(u-at)*(.6+.4*lot(h+float(k),i))); at+=.28+.65*lot(h-float(k)*.7,i); } } return min(1.,low+all); }
float lighted(float h,float f,float move,float kind,float deep,float t){
  if(move==4.||move==6.||move==8.||move==14.||move==16.){ float T=mix(14.,34.,h), v=t+h*613., i=floor(v/T), u=v-i*T-T*.5*lot(h,i); return .05+.95*(u>0.&&u<2.4?pow(max(0.,cos(3.14159*(f-u*1.1))),6.)*smoothstep(2.4,1.6,u):0.); }
  float c=lot(kind,3.), T=mix(5.,13.,c), v=t*mix(.9,1.1,h)+h*617., i=floor(v/T), u=v-i*T-f*.35, code=0.; int n=1+int(3.*lot(kind,5.)); if(lot(h,i)>.3) for(int k=0;k<n;k++) code=max(code,flash(u-1.-float(k)*mix(.35,.9,lot(kind,7.))));
  float hides=smoothstep(1000.,650.,deep)*(.30+.03*sin(t*.4+h*40.)); return max(max(hides,.05),code); }
)";
    static constexpr const char* kBeast=R"(
layout(location=0) in vec4 aA; layout(location=1) in vec4 aB; layout(location=2) in vec4 aC; layout(location=3) in vec4 aD;
out vec3 vP; out vec3 vN; out vec2 vT; out float vAo; flat out float vK; flat out float vDeep; flat out float vShare; out vec3 vRest; out vec3 vOwn; flat out vec3 vFore; flat out vec3 vUp; flat out vec4 vBait;
float s16(float lo,float hi){ float v=lo+hi*256.; return (v>=32768.?v-65536.:v)/32767.; } float s8(float v){ return (v>=128.?v-256.:v)/127.; }
vec4 JOINT(int i){ return texelFetch(ROWS,ivec2(i%768,int(lMain.y+.5)+i/768),0); }
void main(){ int id=int(lUnit.w+.5)+gl_InstanceID; ivec2 at=ivec2((id&255)*3,id>>8); vec4 iA=texelFetch(ROWS,at,0), iB=texelFetch(ROWS,at+ivec2(1,0),0), iC=texelFetch(ROWS,at+ivec2(2,0),0);
  vShare=fract(iC.w)/.49-1.; float half_=lBody.x, L=lBody.y, m=lBody.z, A=floor(iC.w)*.01*lBody.w, ph=iB.w, time=lUnit.z, f=max(s16(aB.z,aB.w),0.); int k=int(aC.w+.5);
  vec3 p=vec3(s16(aA.x,aA.y),s16(aA.z,aA.w),s16(aB.x,aB.y))*half_*lForm.xyz, n=normalize(vec3(s8(aC.x),s8(aC.y),s8(aC.z))/lForm.xyz), sway=vec3(0.); vRest=p*iA.w; vOwn=n; vFore=iB.xyz; vUp=iC.xyz; vT=vec2(aD.x+aD.y*256.,aD.z+aD.w*256.)/65535.; vAo=1.; float s=clamp(.5-p.x/L,0.,1.3);
  // The body moves as its kind does. 1 fish: a wave from side to side that grows to the tail; 2 whales: up and down; 3 ray: wings; 4 jellyfish: the bell;
  // 5 turtle: flippers; 6 what stands in the current; 7 octopus; 8 legs; 9 squid;
  // 17 any body that grew, by its joints; 10 to 16 as src/Swimming.h: four wings, waves along side fins, a corkscrew, a row of pumps, hops on long legs, a glider with its bladder, rowing plates. k: which part of the body, f: how far along it.
  if(m==1.){ float a=L*A*(.012+.135*s*s), w=ph-s*5.6; p.z+=a*sin(w); n.x-=n.z*(a/L)*5.6*cos(w); if(k==1){ p.z+=sign(p.z)*f*L*.03*sin(ph*.6+p.x*9.); p.y+=f*L*.02*sin(ph*.6); } }
  else if(m==2.){ float a=L*A*(.004+.085*s*s*s), w=ph-s*3.; p.y+=a*sin(w); n.x-=n.y*(a/L)*3.*cos(w); if(k==1) p.y+=f*L*.035*sin(ph*.5+.7); }
  else if(m==3.){ if(k==1){ float g=pow(f,.75), w=ph-s*1.6-g*1.1; p.y+=L*A*.21*g*sin(w); float sl=L*A*.21*.75*sin(w)/(half_*max(pow(f,.17),.35)); n.z-=n.y*sl*sign(p.z); p.z*=1.-.06*g*(1.+sin(w)); } }
  else if(m==4.){ float q=sin(ph), c=.5+.5*q; if(k==5){ p.xz*=1.-.24*A*f*c; p.y+=half_*.10*A*(1.-f)*c; } else if(k==2){ p.xz*=1.-.16*A*c*(1.-f*.5); sway=vec3(sin(ph*.5-f*4.+p.z*30.),0.,cos(ph*.45-f*3.6+p.x*30.))*f*L*.05; } }
  else if(m==5.){ if(k==1){ p.y+=f*f*L*.20*A*sin(ph); p.x+=f*L*.10*A*cos(ph); } else if(k==6) p.y+=f*L*.03*sin(ph+1.); }
  else if(m==7.){ float c=.5+.5*sin(ph); if(k==2){ p.xz*=1.-.30*A*f*c; p.y-=f*L*.05*c; p.xz+=f*f*L*.02*vec2(sin(ph*.7+p.y*20.),cos(ph*.6+p.y*18.)); } if(k==1) p.y+=f*L*.14*sin(ph*2.); }
  else if(m==8.){ if(k==2){ float w=ph+p.x/L*26.+(p.z>0.?3.14:0.); p.x+=f*L*.05*sin(w); p.y+=f*L*.02*max(cos(w),0.); } }
  else if(m==9.){ if(k==2) p.yz+=f*f*L*.018*vec2(sin(ph-f*7.+p.z*3.),cos(ph*.9-f*6.+p.y*3.)); if(k==1) p.y+=f*L*.012*sin(ph*3.+p.x/L*40.); }
  else if(m==10.){ if(k==1){ float w=ph-(p.x<0.?2.4:0.), c=.5-(vT.x-.02)/.56; p.y+=f*L*A*(.17*sin(w)+.075*c*sqrt(max(1.-f*f*f,0.))*cos(w)); n.z-=n.y*sign(p.z)*.5*A*sin(w); } p.y-=L*A*.006*(sin(ph)+sin(ph-2.4)); }      // the wing turns its edge into the stroke; the hind pair follows by three eighths of a beat
  else if(m==11.){ if(k==1){ float w=ph-s*15.708; p.y+=f*L*A*.055*sin(w); n.x+=n.y*f*A*.055*15.708*cos(w); } }
  else if(m==12.){ float g=smoothstep(-.02,.22,s)*.05*A, w=ph-s*12.566, t=-.125*ph; p.yz=mat2(cos(t),sin(t),-sin(t),cos(t))*p.yz; n.yz=mat2(cos(t),sin(t),-sin(t),cos(t))*n.yz; p.yz+=L*g*vec2(cos(w),sin(w)); n.x-=g*12.566*(n.y*sin(w)-n.z*cos(w)); }      // the bend runs round, the body itself rolls slowly the other way
  else if(m==13.){ float u=fract(ph/6.2832), g=u<.35?0.:(u-.35)/.65, h=u<.35?-.05*sin(u/.35*3.1416):.60*g*(1.-g), x=u<.35?1.1*(.175-u):mix(-.1925,.1925,smoothstep(0.,1.,g)); if(k==2){ p.x+=f*L*A*x; p.y+=L*A*(u<.35?h*(1.-f):h+f*.05*sin(g*3.1416)); } else p.y+=L*A*h; }      // a foot on the bed stays there while the body goes over it
  else if(m==14.){ if(k==5) p.yz*=1.-.20*A*f*(.5+.5*sin(ph-s*6.2832)); float b=ph*.125-s*4.; p.y+=L*.025*sin(b); p.z+=L*.03*cos(b*1.); }
  else if(m==15.){ float c=cos(ph); if(k==2) p+=n*f*L*A*.028*(-c); if(k==1) p.y+=f*f*L*A*.035*c; }
  else if(m==16.){ if(k==10) p+=n*L*A*.010*(.5+.5*sin(ph-s*18.85)); if(k==2) p.yz+=f*f*L*.03*vec2(sin(ph*.125+f*3.),cos(ph*.125+f*2.)); }
  else if(m==17.){      // grown bodies: four joints a point, each a turn and a way at 24 moments of a beat (DescendedSea.h)
    float u=fract(ph/6.2832)*24., r=fract(u); int k0=int(u)%24, k1=(k0+1)%24, J=int(lMain.z+.5); vec4 w=JOINT(int(lHide.w+.5)+gl_VertexID); vec3 q=vec3(0.), g=vec3(0.); float all=0.;
    for(int i=0;i<4;i++){ float e=fract(w[i]); int j=int(w[i])*2; if(e<.002) continue; vec4 a=JOINT(k0*J*2+j), b=JOINT(k1*J*2+j); vec3 t=mix(JOINT(k0*J*2+j+1).xyz,JOINT(k1*J*2+j+1).xyz,r); a=normalize(mix(a,dot(a,b)<0.?-b:b,r)); q+=e*(p+2.*cross(a.xyz,cross(a.xyz,p)+a.w*p)+t); g+=e*(n+2.*cross(a.xyz,cross(a.xyz,n)+a.w*n)); all+=e; }
    if(all>0.){ p=q/all; n=normalize(g); } }
  vec3 F=iB.xyz, U=iC.xyz, R=cross(F,U), q=(F*(p.x+sway.x)+U*(p.y+sway.y)+R*(p.z+sway.z))*iA.w;
  if(m==6.){ float g=f*f*half_*iA.w*A; q+=lFlow.xyz*g*(.55+lFlow.w*sin(time*.9+ph)+.18*sin(time*2.3+ph*3.+f*4.)); q+=cross(lFlow.xyz,U)*g*.25*sin(time*1.3+ph*2.+f*5.); }
  // Rays of fins and feelers thinner than a pixel would break into dots: nothing is drawn thinner than one.
  float slim=lMisc.x*length(iA.xyz+q)*.55; q+=(F*n.x+U*n.y+R*n.z)*slim;
  if(m==0.||m==6.) vAo=mix(.45,1.,smoothstep(0.,.45,p.y/half_+.1));                                  // what stands close on the bed gets less light at its foot
  vP=iA.xyz+q; vN=F*n.x+U*n.y+R*n.z; vK=float(k); vDeep=lSecond.w*half_*iA.w;
  vBait=vec4(0.); if(lAim.w>0.){ float h=fract(iA.w*977.31); if(lMain.w<0.){ vec3 b=lMain.xyz*lForm.xyz*iA.w; vBait=vec4(iA.xyz+F*b.x+U*b.y+R*b.z,baited(h,time)*lAim.w); } else if(k==4) vBait.w=lighted(h,f,m,lBody.y,lUp.w,time)*lAim.w; } vec3 g=vP/lUnit.x; gl_Position=lClip*vec4(lUnit.y>.5?place(g):g,1.); }
)";
    // Light on a thing in the water: x the day's part, still to be dimmed on its way to the eye; the lamp's part is ready for the open eye.
    static constexpr const char* kLit=R"(
float ign(){ return fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))); }
// What the eye makes of the light of the day there in the picture, as the pass "sea eye" does for all that was drawn before.
vec3 eyeAt(){ vec2 c=gl_FragCoord.xy/uSize.xy-.5; return lGain.rgb*(1.-.45*dot(c,c)*lMisc.w); }
// Light of the lamp in open water; what stands in its way says the map of Lamp.h.
vec3 lampOn(vec3 p,out vec3 l){ l=lLamp.xyz-p; float r=length(l); l/=max(r,1e-3); vec3 way=max(exp(-uLost.rgb*r),vec3(1e-6)), c=lTint.rgb*way;
  // What comes nearer than the camera is set for: film gives in softly, it neither burns out nor turns red.
  float full=lLamp.w/(1.+r*r*lTint.w), x=full*c.g*way.g/LAMP_SET; vec3 k=c*way/max(c.g*way.g,1e-9); k=min(k,k*1.05/(k+.05)); return c.g*full*(2.4/(x+1.4))*(k*way.g/way)*(smoothstep(.58,.95,dot(-l,lAim.xyz))*.98+.02); }
vec3 dayAt(vec3 p){ return daylight(uA.w,uSun.w)*exp(-uKd.rgb*max(uKd.w-dot(p,uUp.xyz),0.)); }
float lNet=1.;        // how much of the net of light reaches it: less through a body, none under a roof
void lit(vec3 alb,vec3 N,vec3 p,float ao,float gloss,out vec3 day,out vec3 lamp){
  vec3 up=uUp.xyz, S=sunUnder(up), V=normalize(-p), E=dayAt(p), l, I=lampOn(p,l);
#ifdef LAMP_MAP
  if(lLamp.w>0.) I*=lampShade(p,N,l,fract(ign()+kMore.x));
#endif
  float z=max(uKd.w-dot(p,up),0.), nl=max(dot(N,S),0.)/max(dot(up,S),.35), hemi=.5+.5*dot(N,up), foot=length(p)*uB.w, k=1.;
  float beam=.78*exp(-z*.018)*smoothstep(.02,.3,uSun.w); if(lNet>0.&&z<60.&&uSun.w>.02) k=mix(1.,seaCaustic(seaQ(p+S*(z/max(dot(S,up),.35))),z,foot),lNet*smoothstep(0.,.4,z)*exp(-z*.05)*smoothstep(.6,.15,foot)*smoothstep(.02,.2,uSun.w));
  day=alb*E*(beam*nl*k+(1.-beam*.85)*mix(.16,1.,hemi)*ao+beam*.10*(1.-hemi)*ao)*.3183; lamp=alb*I*max(dot(N,l),0.)*mix(.6,1.,ao)*.3183;
  if(gloss>0.){ vec3 H=normalize(V+S); float f=pow(1.-max(dot(N,V),0.),4.); day+=gloss*E*.35*(beam*k*pow(max(dot(N,H),0.),36.)*.5*step(0.,dot(N,S))+f*hemi*.06); lamp+=gloss*I*pow(max(dot(N,normalize(V+l)),0.),42.)*.15; } }
// What reaches the eye.
vec3 seen(vec3 p,vec3 day,vec3 lamp){ float t=length(p); vec3 T=exp(-uLost.rgb*t); return (day*T+waterGlow(p/t,t,uKd.w,uUp.xyz,daylight(uA.w,uSun.w)))*eyeAt()+lamp*T; }
)";
    static constexpr const char* kSkin=R"(
in vec3 vP; in vec3 vN; in vec2 vT; in float vAo; flat in float vK; flat in float vDeep; flat in float vShare; in vec3 vRest; in vec3 vOwn; flat in vec3 vFore; flat in vec3 vUp; flat in vec4 vBait;
// The height of the skin tilts the normal: scales, folds, suckers. A step of one in 255 is the grain of the picture itself and would draw contour lines on a smooth shell.
vec3 relief(vec3 N){ if(vDeep<=0.) return N; vec2 z=1./vec2(textureSize(RELIEF,0)), g=vec2(texture(RELIEF,vT+vec2(z.x,0.)).r-texture(RELIEF,vT-vec2(z.x,0.)).r,texture(RELIEF,vT+vec2(0.,z.y)).r-texture(RELIEF,vT-vec2(0.,z.y)).r);
  g=(g-clamp(g,-.006,.006))/z*.5*vDeep; vec3 px=dFdx(vP), py=dFdy(vP), a=cross(py,N), b=cross(N,px); float d=dot(px,a); return normalize(max(abs(d),1e-12)*N-sign(d)*(dot(g,dFdx(vT))*a+dot(g,dFdy(vT))*b)); }
// The hide under the lens, Hide.h: the place on the body at rest, the coat lies from nose to tail. Gives how much of the open water it leaves to the skin.
float close(inout vec3 a,inout vec3 N){ float px=length(vP)*lMisc.x, much=lHide.z; int kind=int(lHide.x+.5); bool trunk=lBody.z==17.||vT.y<.655; if(px>lHide.y*.40||lHide.y<=0.) return 1.; vec3 n=normalize(vOwn), t=vec3(-1.,0.,0.)+n*n.x; t=dot(t,t)<.01?normalize(cross(n,vec3(0.,0.,1.))):normalize(t);
  vec4 h; if(kind==6){ if(!trunk||vK>0.) return 1.; much*=smoothstep(.09,.24,vT.x); h=hideFish(vec2(vT.x/lHide.y*lBody.y,vT.y*.55/lHide.y*lBody.y),px/lHide.y); }      // as many rows round the tail as round the middle: scales grow smaller to it, as they do
  else { if(lBody.z==5.&&trunk) much*=.3;                                                          // the horn of a turtle's back is smooth, its head and flippers are not
    Hide q=hideAt(kind,lHide.y,vRest,n,t,vec3(0.,0.,1.),px); h=vec4(q.tone,q.slope,q.open); }
  vec3 b=cross(n,t), g=(t*h.y+b*h.z)*much, R=cross(vFore,vUp); a*=mix(1.,h.x,much); N=normalize(N-(vFore*g.x+vUp*g.y+R*g.z)); return mix(1.,h.w,much); }
void main(){ if(abs(vShare)<.99){ float n=fract(ign()+fract(lUnit.z*37.17)); if(vShare>0.?n>=vShare:n<-vShare) discard; }      // a share of the grains: levels that change places, what only just takes shape
  // The rim of a blade of kelp: small teeth that lean to the tip, none like its neighbour. Cut only where they are wider than a pixel.
  if(vK==7.){ float t=(vT.x-.01)/.72*38., e=abs((vT.y-.677083)/.3125*2.-1.), w=fwidth(t), i=floor(t), r=fract(sin(i*12.9898+step(.833,vT.y)*4.1)*437.58), c=fract(t)-.35-.3*r; if(w<.6&&t>2.) { float rim=.925+.012*sin(t*.9), lim=mix(1.,rim+.075*(.55+.45*r)*max(0.,1.-abs(c+.10*(e-rim)/.075)*6.5),smoothstep(.6,.25,w)); if(e>lim) discard; } }
  vec4 s=texture(SKIN,vT); vec3 a=s.rgb*s.rgb; if(lMain.w>0.) a=lMain.rgb*a.r+lSecond.rgb*a.g+vec3(a.b);
  a=mix(a,vec3(dot(a,vec3(.2,.6,.2))),.75*smoothstep(0.,14.,uKd.w)*smoothstep(200.,90.,uKd.w)*smoothstep(.3,.9,1.-a.b/max(a.g,1e-4)));      // yellow in blue light is a dull olive, not a green lamp
  a.b=min(a.b,a.g*3.5+.03);                                                                       // the blue of a skin is no blue lamp either
  if(vK==10.){ float h=vRest.x/max(lBody.y,1e-3)*2.4+lUnit.z*.55; vec3 c=.5+.5*cos(6.2832*(h+vec3(0.,.33,.67))); a=mix(a,c*c*.85+.05,.35+.65*pow(.5+.5*sin(vT.x*330.),2.)); }      // plates finer than the light is long split it: the colours run as they row, and there are none in the dark
  vec3 N=normalize(vN), V=normalize(-vP), d, l, d2=vec3(0.), l2=vec3(0.); bool grown=lBody.z==17.; float away=min(dot(N,V),0.); if(grown&&vK==0.) N=normalize(N-V*away*1.02); else if(away<0.&&vK!=8.) N=-N;      // a closed body has no other side: at its rim a smooth normal only looks past the edge
  float thin=vDeep>0.&&!(grown&&vK==8.)?(1.-texture(RELIEF,vT).a)/.7:0.; if(!(grown&&vK==8.)) N=relief(N); float bare=1.; if(lHide.x>0.&&(vK<3.||vK==6.)) bare=close(a,N);
  if(vK==8.){      // the eye of a computed body: the picture holds the colour of its iris and shows whether its pupil is a slit
    vec3 iris=textureLod(SKIN,vec2(.78,.84),2.).rgb, slit=textureLod(SKIN,vec2(.7557,.84),2.).rgb; vec3 p=vec3((vT-vec2(.72,.84))/vec2(.085,-.17),0.), F=N, S, U; float pupil=dot(slit,vec3(1.))>.45?1.:0.; if(grown){ p.xy=vT*2.-1.; iris=sqrt(lSecond.rgb); pupil=lMain.x; } for(int i=0;i<4;i++){ S=normalize(vFore-F*dot(vFore,F)); U=normalize(vUp-F*dot(vUp,F)-S*dot(vUp,S)); F=normalize(N-S*p.x-U*p.y); } mat3 E=mat3(S,U,F); vec3 Vn=V*E; p.z=sqrt(max(1.-dot(p.xy,p.xy),1e-4));
    EyeDot e=eyeAt(p,normalize(vec3(Vn.xy,max(Vn.z,.05))),normalize((lLamp.w>0.?normalize(lLamp.xyz-vP):uUp.xyz)*E),iris*iris*1.2,pupil,max(length(dFdx(p.xy)),length(dFdy(p.xy)))); a=e.color*1.6; N=normalize(E*e.normal); bare=e.open; s.a=1.; }
  lit(a,N,vP,vAo*bare,s.a*.45,d,l); float al=1.;
  if(thin>.02){ lit(a,-N,vP,vAo,0.,d2,l2); float through_=vK==7.?1.15:.6; d+=d2*thin*through_; l+=l2*thin*through_; }                              // fins, blades and soft bodies let light through
  float dusk=smoothstep(40.,220.,uKd.w)*smoothstep(900.,600.,uKd.w); if(dusk>0.){ vec3 up=uUp.xyz; float h=.5+.5*dot(N,up), to=dot(reflect(-V,N),up), m=.94*min(1.,s.a*1.25)*smoothstep(.14,.42,dot(a,vec3(.3,.4,.3)));
    d*=mix(1.,.22+.78*h*h,dusk);                                                                     // in the twilight light comes straight from above: a side gets a quarter of what a back gets
    vec3 flat_=normalize(-V+up*dot(V,up)); d=mix(d,waterGlow(flat_,300.,uKd.w,up,daylight(uA.w,uSun.w))*(.35+2.2*a*a)*exp(2.*to),m*dusk); }     // silver sides mirror the water around
  if(lLamp.w>0.){ vec3 q; l+=a*lampOn(vP,q)*mix(.03,.08,.5-.5*dot(N,uUp.xyz))*.3183*vAo; }                // what the bed and the water throw back: a side in the shade is not a black hole
  // The camera is set for the bed or a hull; silver and white skin before it would burn out to a flat shape. The whole body is taken back by how
  // pale it is, not each bright spot, so light and shade stay on it. What is red down there is a dark red: it is black to all who live there.
  { vec3 w=textureLod(SKIN,vT,5.).rgb; w*=w; float pale=lMain.w>0.?dot(lMain.rgb,vec3(.3,.5,.2)):dot(w,vec3(.3,.5,.2)), ruddy=smoothstep(.35,.85,1.-max(a.g,a.b)/max(a.r,1e-3))*smoothstep(150.,500.,uKd.w)*smoothstep(.30,.12,pale), r2=dot(lLamp.xyz-vP,lLamp.xyz-vP);
    vec3 L=normalize(lLamp.xyz-vP); float sits=lBody.z==0.||lBody.z==6.||lBody.z==8.||lBody.z==13.?1.:0., mir=(1.-sits)*min(1.,s.a*1.25)*smoothstep(.14,.42,dot(a,vec3(.3,.4,.3))), h=max(dot(N,normalize(V+L)),0.);
    l*=mix(1.,.10+.75*pow(h,7.),mir);                                                                  // silver throws the lamp back only where it faces it: the belly and the back stay dark
    l*=mix(mix(.62,.8,smoothstep(1.,20.,r2))/(1.+3.6*pale),1.35/(1.+.6*pale),sits)*mix(1.,.38,ruddy);      // what sits on the rock is seen beside the rock, in one light with it
    float g=dot(l,vec3(.35,.45,.2)); l=mix(l,vec3(g)*vec3(1.25,.92,.85),ruddy*.22); }
  if(lForm.w>0.&&vK==5.){ float e=1.-abs(dot(N,V)); lit(a,-N,vP,1.,0.,d2,l2); d=d*.55+d2*.65; l=l*.55+l2*.65; al=mix(.42,.95,smoothstep(.2,.95,e))*mix(1.,lForm.w,.5); al=clamp(al+max(a.r-a.g,0.)*1.6,0.,1.); }
  if(vK==4.){ float c=max(dot(N,V),0.); l=l*.5+mix(LIVING,a/max(max(a.r,max(a.g,a.b)),1e-3),lMain.w<0.?.1:.35)*vBait.w*(.25+.75*c*c)*1.8; }                                      // light organs, brightest in their middle
  else if(lMain.w<0.&&vBait.w>.004){ vec3 b=vBait.xyz-vP; float r=-lMain.w*lForm.x*5.5, q=dot(b,b); l+=a*LIVING*vBait.w*r*r/(q+r*r)*max(.08+.92*dot(N,b)/sqrt(q),0.); }      // the bait on the face it hangs before
  float near=smoothstep(.12,.4,length(vP)); al*=lForm.w>0.?near:1.; l*=.75; l*=1.25/(1.+max(l.r*.6,l.g)*1.5); vec3 S=seen(vP,d,l); if(lLamp.w>0.){ float t=length(vP); S+=textureLod(LAMP_GLOW,gl_FragCoord.xy/uSize.xy,0.).rgb*GLOWING*(t*t/(t*t+7.)); } o=vec4(rtsEncodeScene(S)*al,al); }
)";
    // How open a place is to the water round it, read from the depth of the picture: for the light that comes from all sides, never for the lamp itself.
    static constexpr const char* kCorners=R"(
in vec2 vUv;
float corners(vec3 p,vec3 N,float j){ float open=0., reach=clamp(length(p)*.13,.18,1.6);
  for(int i=0;i<LOOKS;i++){ float k=(float(i)+.5)/float(LOOKS), a=6.2832*(float(i)*.618+j), s=1.-2.*k, c=sqrt(max(0.,1.-s*s)), R=reach*mix(.08,1.,fract(k*3.7+j)*fract(k*3.7+j)); vec3 q=p+normalize(N*1.02+vec3(c*cos(a),c*sin(a),s))*R; float b=-dot(q,uZ.xyz); vec2 u=(vec2(dot(q,uX.xyz),dot(q,uY.xyz))/max(b,1e-3)/uLens.xy+uLens.zw)*.5+.5;
    if(b<.1||any(lessThan(u,vec2(.002)))||any(greaterThan(u,vec2(.998)))){ open+=1.; continue; } float gap=length(q)-groundFar(u,lensRay(u)); if(gap<.012*R+.004||gap>R*1.6+.1) open+=1.; }
  return open/float(LOOKS); }
)";
    // A phone looks for no corners and traces no bounce: the bed throws back an even share.
    static constexpr const char* kNoCorners=R"(
in vec2 vUv;
float corners(vec3 p,vec3 N,float j){ return .85; }
)";
    // The lamp on the bed, its beam in the water, and the shafts of the sun.
    static constexpr const char* kLamp=R"(
void main(){ vec3 d=lensRay(vUv), L=vec3(0.), l; float t=min(groundFar(vUv,d),1e4), j=fract(ign()+kMore.x);
  if(lLamp.w>0.){ if(t<60.){ vec3 p=d*t, I=lampOn(p,l), N; vec4 s=sheetAt(vUv); if(lMisc.z>.5) N=normalize(textureLod(tex7,vUv,0.).rgb*2.-1.); else { N=normalize(cross(dFdx(p),dFdy(p))); if(dot(N,d)>0.) N=-N; }
      if(s.a<5e4&&max(I.g,I.b)>1e-5){ float face=max(dot(N,l),0.), a=corners(p,N,j); if(face>0.) face*=lampShade(p,N,l,j); vec3 A=s.rgb*(I*(face+FILL*a)+thrownOn(p,N)*a)*.3183*exp(-uLost.rgb*t); L+=A*1.3/(1.+max(A.r*.6,A.g)*1.3); } }      // film gives in to pale things: mud, a white shell
    L+=glowAt(vUv,t)*GLOWING+MUDDY(mix(vec3(.0006,.0014,.0052),vec3(.0040,.0016,.0007),lUnit.w),.0020); }      // black water is never quite black for a camera at its highest gain
  if(lGain.w>.01){ vec3 up=uUp.xyz, S=sunUnder(up); float mu=dot(d,up), e=min(min(t,28.),mu>.02?uKd.w/mu:28.), s=0., c=dot(d,S), g=.80, k=1.+g*g-2.*g*c, ph=(1.-g*g)/(k*sqrt(k))*.24;
    for(int i=0;i<10;i++){ float r=e*(float(i)+j)/10.; vec3 p=d*r, q=p+S*(max(uKd.w-dot(p,up),0.)/max(dot(S,up),.35)); vec2 u=vec2(dot(q-up*dot(q,up),wEast.xyz),dot(q-up*dot(q,up),wNorth.xyz))/RAYS; float in1=smoothstep(1.,.75,max(abs(u.x),abs(u.y)));
      s+=(texture(SKIN,u*.5+.5).r*4.-.85)*in1*exp(-.05*r); }
    L+=dayAt(d*e*.5)*exp(-uLost.rgb*e*.5)*uLost.rgb*vec3(.224,.56,.924)*lGain.rgb*max(s*e/10.,0.)*(ph+.05)*.0796*2.2*lGain.w; }
  o=vec4(rtsEncodeScene(L),1.); }
)";
    // Flakes: bits of what lived above, sinking through every sea. They show that there is water between the eye and the dark.
    static constexpr const char* kFlakeVertex=R"(
out vec2 vQ; flat out vec4 vAt; flat out vec4 vHow;
void main(){ int id=gl_VertexID/6, c=gl_VertexID%6; vec2 q=vec2(c==1||c==2||c==4?1.:-1.,c==2||c==4||c==5?1.:-1.); uint h=hsh(ivec3(id,3,5),19u); vec3 r=h3(h); float a=float(h>>8&0xffffu)/65535., time=lUnit.z;
  vec3 up=normalize(lFlow.xyz), p=(fract(r-lSecond.xyz+vec3(sin(time*.2+a*40.),cos(time*.23+a*17.),cos(time*.17+a*31.))*.01)-.5)*10.; float d=length(p), big=.0006+.0022*a*a*a, blur=smoothstep(1.2,.25,d);
  vec4 g=lClip*vec4(p/lUnit.x,1.); vec2 px=vec2(length(vec3(lClip[0][0],lClip[1][0],lClip[2][0])),length(vec3(lClip[0][1],lClip[1][1],lClip[2][1])));
  float s=max(big*(1.6+blur*5.),d*.0022); vQ=q; vAt=vec4(p,min(1.,big*big/(s*s)*(1.+blur*2.))); vHow=vec4(a,blur,fract(a*77.7),0.); g.xy+=q*px*s/lUnit.x; gl_Position=g; }
)";
    static constexpr const char* kFlake=R"(
in vec2 vQ; flat in vec4 vAt; flat in vec4 vHow;
void main(){ float r=length(vQ), d=length(vAt.xyz); if(r>1.) discard; if(dot(vAt.xyz,uUp.xyz)>uKd.w) discard; vec3 l, I=lampOn(vAt.xyz,l)*exp(-uLost.rgb*d); I=min(I,vec3(1.,1.1,1.25)*max(I.g,1e-6)); vec3 c=dayAt(vAt.xyz)*lGain.rgb*.75*.3183*.6*exp(-uLost.rgb*d)+I*lampSees(vAt.xyz)*.75*.3183;
  c*=vAt.w*2.2*smoothstep(4.,1.4,d)*smoothstep(.3,1.1,d); c*=.22/(.22+max(c.r,max(c.g,c.b)));     /* far ones would look like stars, those before the glass like fog */ if(lAim.w>0.&&vHow.z>.965) c+=vec3(.05,.42,1.)*pow(max(0.,sin(lUnit.z*(.35+vHow.x)+vHow.x*90.)),14.)*lAim.w*.4*smoothstep(.5,1.4,d);       // living light
  o=vec4(rtsEncodeScene(c*(1.-r*r)*(1.-r*r)),1.); }
)";
    // The water round a bait: motes and the water itself throw a little of its light aside.
    static constexpr const char* kHaloVertex=R"(
out vec2 vQ; flat out vec4 vAt;
void main(){ int id=int(lUnit.w+.5)+gl_VertexID/6, c=gl_VertexID%6; ivec2 at=ivec2((id&255)*3,id>>8); vec4 iA=texelFetch(ROWS,at,0), iB=texelFetch(ROWS,at+ivec2(1,0),0), iC=texelFetch(ROWS,at+ivec2(2,0),0); vec3 F=iB.xyz, U=iC.xyz, b=lMain.xyz*lForm.xyz*iA.w, p=iA.xyz+F*b.x+U*b.y+cross(F,U)*b.z;
  float part=fract(iC.w)/.49-1., much=abs(part)>.99?1.:part>0.?part:1.+part, r=-lMain.w*lForm.x*iA.w, big=max(r*9.,length(p)*lMisc.x*3.); vec2 q=vec2(c==1||c==2||c==4?1.:-1.,c==2||c==4||c==5?1.:-1.);
  vec3 X=normalize(vec3(lClip[0][0],lClip[1][0],lClip[2][0])), Y=normalize(vec3(lClip[0][1],lClip[1][1],lClip[2][1])); vQ=q; vAt=vec4(p,baited(fract(iA.w*977.31),lUnit.z)*lAim.w*much*min(1.,r*r*81./(big*big))); vec3 v=(p+(X*q.x+Y*q.y)*big)/lUnit.x; gl_Position=vAt.w>.002?lClip*vec4(place(v),1.):vec4(0.,0.,-9.,1.); }
)";
    static constexpr const char* kHalo=R"(
in vec2 vQ; flat in vec4 vAt;
void main(){ float r=length(vQ); if(r>1.) discard; vec3 c=LIVING*vAt.w*.16*(1.-r)*(1.-r)/(r*3.+.45)*exp(-uLost.rgb*length(vAt.xyz)); o=vec4(rtsEncodeScene(c),1.); }
)";
    // Air that the diver takes along through the surface: a cloud of small bubbles, none like another, thrown down, slowed by the water at once
    // and gone up again, the large first. A bubble in water is a hole in it: its middle shows what is behind, its rim throws all light back.
    static constexpr const char* kBubbleVertex=R"(
out vec2 vQ; flat out vec4 vAt; flat out vec4 vHow; flat out vec3 vX; flat out vec3 vY;
void main(){ int id=gl_VertexID/6, c=gl_VertexID%6; vec2 q=vec2(c==1||c==2||c==4?1.:-1.,c==2||c==4||c==5?1.:-1.); vec3 r=h3(hsh(ivec3(id,11,7),23u)), s=h3(hsh(ivec3(id,2,31),29u)), up=lUp.xyz; float t=lAir.w-r.x*.22;
  vec3 X=normalize(vec3(lClip[0][0],lClip[1][0],lClip[2][0])), Y=normalize(vec3(lClip[0][1],lClip[1][1],lClip[2][1])), E=normalize(lFlow.xyz), W=cross(up,E);
  float big=mix(.0007,.0075,pow(s.x,3.)); if(id%37==0) big=mix(.007,.013,s.y*s.y); float rise=min(.33,big*90.+.02)*(.75+.5*s.z), life=mix(3.4,1.1,smoothstep(.0008,.006,big))*(.6+.8*s.y), a=r.y*6.2832, w=sqrt(r.z)*(.35+.75*s.z), jet=1.-exp(-max(t,0.)*3.2);
  // Plumes, not a ball: every eleventh share of the cloud has its own way.
  vec3 plume=h3(hsh(ivec3(id%11,5,3),31u))*2.-1.; vec3 p=lAir.xyz+(E*cos(a)+W*sin(a))*w*(.35+.8*jet)+(E*plume.x+W*plume.y)*.45*jet-up*((.12+1.05*s.y*s.y*(1.+.4*plume.z))*jet-rise*max(t,0.));
  float wob=big*smoothstep(.0009,.003,big); p+=(E*sin(t*(17.+9.*s.x)+a)+W*cos(t*(15.+8.*s.y)+a))*wob*2.4+(E*sin(p.y*2.1+t*1.7)+W*cos(p.x*1.9+t*1.3))*.035*jet;
  float d=length(p); big=min(big,d*.012); float size=max(big*1.15,d*.0009), al=smoothstep(0.,.05,t)*smoothstep(life,life*.55,t)*min(1.,big*big/(size*size)*1.4)*smoothstep(.10,.32,d); if(dot(p,up)>lUp.w-.01) al=0.;
  vQ=q*1.15; vAt=vec4(p,al); vHow=vec4(big,s.x*60.+t*(3.+5.*s.z),smoothstep(.0012,.006,big),s.y); vX=X; vY=Y;
  vec4 g=lClip*vec4(p/lUnit.x,1.); vec2 px=vec2(length(vec3(lClip[0][0],lClip[1][0],lClip[2][0])),length(vec3(lClip[0][1],lClip[1][1],lClip[2][1]))); g.xy+=q*px*size*1.15/lUnit.x; gl_Position=al>0.?g:vec4(0.,0.,-9.,1.); }
)";
    static constexpr const char* kBubble=R"(
in vec2 vQ; flat in vec4 vAt; flat in vec4 vHow; flat in vec3 vX; flat in vec3 vY;
vec3 around(vec3 p,vec3 d){ vec3 up=uUp.xyz, S=sunUnder(up); float mu=dot(d,up); vec3 c=waterGlow(d,30.,uKd.w-dot(p,up),up,daylight(uA.w,uSun.w)); // what comes from that side: the water, and above it the round window of the sky
  c+=dayAt(p)*(.55*smoothstep(.62,.74,mu)+14.*pow(max(dot(d,S),0.),260.)*smoothstep(.02,.2,uSun.w))*.3183*smoothstep(40.,4.,uKd.w); return c; }
void main(){ vec3 up=uUp.xyz; vec2 U=normalize(vec2(dot(up,vX),dot(up,vY))+1e-4); vec2 q=vec2(dot(vQ,vec2(U.y,-U.x)),dot(vQ,U));                                                        // the large are flat lenses that wobble, the small are round
  float a=atan(q.y,q.x), w=vHow.z; q.y*=1.+w*(.45+.25*sin(vHow.y)); q.y+=w*.16*(1.-q.x*q.x)*sin(vHow.y*.7+1.); float edge=1.-w*.10*(sin(a*2.+vHow.y)+.6*sin(a*3.-vHow.y*1.3+vHow.w*9.)), r=length(q)/edge; if(r>1.) discard;
  float z=sqrt(max(1.-r*r,0.)), foot=fwidth(r); vec3 V=normalize(vAt.xyz), F=-V, e=normalize(vX*q.x+vY*q.y+F*1e-4), N=normalize((vX*(U.y*q.x+U.x*q.y)+vY*(-U.x*q.x+U.y*q.y))/max(edge,.1)+F*z);
  // From water into air: past 48 degrees nothing goes in, all is thrown back.
  float ci=max(dot(N,F),0.), s2=1.777*(1.-ci*ci), ct=sqrt(max(1.-s2,0.)), f0=(1.333*ci-ct)/(1.333*ci+ct+1e-4), f1=(ci-1.333*ct)/(ci+1.333*ct+1e-4), fr=s2>=1.?1.:clamp((f0*f0+f1*f1)*.5,0.,1.);
  vec3 L=around(vAt.xyz,reflect(V,N))*fr, T=refract(V,N,1.333); if(s2<1.){ vec3 out2=normalize(mix(T,V,.35)); L+=around(vAt.xyz,out2)*(1.-fr)*.55; } vec3 l, I=lampOn(vAt.xyz,l); vec3 lost=exp(-uLost.rgb*length(vAt.xyz));
  vec3 lampL=I*(.02+fr*.10)*pow(max(dot(reflect(V,N),l),0.),24.); float al=vAt.w*smoothstep(1.,1.-max(foot*1.5,.04),r); float cover=mix(.30,1.,fr);
  o=vec4(rtsEncodeScene(L*lost*lGain.rgb+lampL*lost)*al*cover,al*cover); }
)";
};
} // namespace genesis::world
