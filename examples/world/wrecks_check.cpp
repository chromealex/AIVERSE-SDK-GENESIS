// The wrecks of examples/places without a video card: every model opens, the bed lies at the measured depth under each of them and as before
// far from them, tiles that meet agree there, the view of a diver looks at the hull, marks stand where the camera looks. A dive reaches the
// depth it was sent to, though the bed is coarse at first.
//   genesis_wrecks_check PLACES      the folder examples/places
#include "Wrecks.h"
#include "Dive.h"
#include <cstdio>
#include <fstream>

namespace gw=genesis::world;
namespace gp=genesis::planet;
using gp::Vec;

namespace {
int wrong=0;
void check(bool good, const std::string& what) { if (!good) { ++wrong; std::fprintf(stderr,"wrong: %s\n",what.c_str()); } }
std::string file(const std::string& path) { std::ifstream f(path,std::ios::binary); return {std::istreambuf_iterator<char>(f),{}}; }

// A planet of one ocean whose map knows no wreck.
struct Plain final : gp::Surface {
    double radius() const override { return 6371000; }
    double sea() const override { return 0; }
    double height(Vec, double) const override { return -2500; }
    void fill(const gp::Tile&, int n, double* h, gp::Cover* c) const override { std::fill(h,h+(n+3)*(n+3),-2500.); if (c) std::fill(c,c+(n+3)*(n+3),gp::Cover{}); }
};
gp::Tile tileAt(Vec d, int level) { double a, b; const int f=gp::faceOf(d,a,b); const double n=std::ldexp(1.,level-1); return {f,level,int((a+1)*n),int((b+1)*n)}; }
}

int main(int argc, char** argv) {
    if (argc<2) { std::fprintf(stderr,"genesis_wrecks_check PLACES\n"); return 2; }
    const std::string folder=argv[1]; const double R=6371000;
    gw::Wrecks wrecks({}); wrecks.add(3,R,0,file(folder+"/earth.json"));
    int parts=0; check(wrecks.places().size()>60,"places");
    gp::Seabed bed(std::make_unique<Plain>(),{}), bare(std::make_unique<Plain>(),{}); bed.deeps(wrecks.deeps());
    constexpr int n=32, row=n+3; std::vector<double> a(row*row), b(row*row);
    for (const auto& p:wrecks.places()) {
        for (std::size_t k=0;k<p.parts.size();++k) {
            const auto& q=p.parts[k]; ++parts; double length=0;
            const auto glb=file(folder+"/models/"+q.model+".glb"); const auto faces=gw::Wrecks::count(reinterpret_cast<const std::uint8_t*>(glb.data()),glb.size(),length);
            check(faces>500 && length>5 && length<400,q.model+": "+std::to_string(faces)+" triangles, "+std::to_string(length)+" m");
            check(gw::Wrecks::count(reinterpret_cast<const std::uint8_t*>(glb.data()),glb.size()/2,length)==0,q.model+": half a file opens");
            const double h=bed.height(q.up,.5); check(std::fabs(h+p.depth)<1.5,p.id+": the bed at "+std::to_string(h));
            Vec eye, look; check(wrecks.view(p.id,int(k),eye,look),p.id+": no view");
            const double over=gp::length(eye)-(R+bed.height(eye,.5)), away=gp::length(eye-look); check(over>1 && over<80 && away>5 && away<200,p.id+": the eye is "+std::to_string(over)+" m over the bed, "+std::to_string(away)+" m away");
        }
        if (p.parts.empty()) continue;
        const Vec east=gp::normalize(gp::cross({0,1,0},p.at)), far=gp::normalize(p.at+east*(40000/R));
        bool alone=true; for (const auto& d:wrecks.deeps()) alone&=gp::length(far-d.at)*R>13000;
        if (alone) check(bed.height(far,.5)==bare.height(far,.5),p.id+": the bed has moved far away");
        // The common side of two tiles beside the wreck, and the mesh against the single heights.
        const auto t=tileAt(p.at,14); const gp::Tile side{t.face,t.level,t.x+1,t.y};
        if (side.x<(1<<14)) { bed.fill(t,n,a.data(),nullptr); bed.fill(side,n,b.data(),nullptr); double most=0; for (int j=0;j<=n;++j) most=std::max(most,std::fabs(a[std::size_t((j+1)*row+n+1)]-b[std::size_t((j+1)*row+1)])); check(most<1e-3,p.id+": tiles part by "+std::to_string(most)+" m"); }
        gw::Frame f; f.body=3; f.width=960; f.height=600; f.radius=R; f.eye=p.at*(R+3e6); f.turn[0]=east; f.turn[1]=gp::cross(p.at,east); f.turn[2]=p.at; f.camera.setPose({0,0,0},{});
        bool seen=false, hidden=true; for (const auto& m:wrecks.marks(f)) { const auto& o=wrecks.places()[std::size_t(m.place)]; if (o.id==p.id) seen=std::fabs(m.x-.5f)<.01f && std::fabs(m.y-.5f)<.01f; hidden&=gp::dot(o.at,p.at)>.6; }
        check(seen,p.id+": its mark is not in the middle"); check(hidden,p.id+": marks shine through the planet");
    }
    double rough=-7490; const auto floor=[&](Vec) { return rough; }; gw::Dive dive;
    const auto swim=[&](double seconds) { for (double t=0;t<seconds;t+=.05) dive.step(.05,R,floor); };
    dive.start(3,{0,0,1},rough+gw::Dive::kLies,0,0); dive.lead(-7522); swim(1); check(std::fabs(dive.height()+7490-gw::Dive::kLies)<.01,"a diver stands in the coarse bed");
    rough=-7533; swim(.05); check(dive.swimming(),"the picture rests before the diver is down"); swim(5); check(std::fabs(dive.height()+7522)<.05 && !dive.swimming(),"a diver stays where the coarse bed has lifted him");
    rough=-7490; swim(1); dive.stroke(0,1,0,false); dive.stroke(0,0,0,false); rough=-7533; swim(5); check(std::fabs(dive.height()+7533-gw::Dive::kLies)<.05,"after a hand at the controls he stays by the bed, not at that depth");
    std::printf("%zu places, %d hulls and pieces, %d wrong\n",wrecks.places().size(),parts,wrong);
    return wrong ? 1 : 0;
}
