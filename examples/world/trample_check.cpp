// Grass and flowers under feet and trunks (Trample.h): they lie down, rise again, and nothing jumps, stretches or sinks into the ground.
#include "Trample.h"
#include <cstdio>

using genesis::world::Trample; using Vec=Trample::Vec; namespace gp=genesis::planet;
static int bad=0;
static void check(bool ok, const char* what, double is) { std::printf("%s %s: %.4f\n",ok ? "ok  " : "FAIL",what,is); bad+=!ok; }

int main() {
    const Vec up=gp::normalize({.3,.8,-.5}), way=gp::normalize(gp::cross(up,{0,0,1})), side=gp::cross(up,way), root=up*6.4e6;
    {   // ---- one foot: down, up, and the grass after it
        Trample t; double most=0, jump=0, last=0, at1=0, at20=0; bool any=true;
        for (int i=0;i<60*50;++i) { const double now=5+i/60.; t.step(0,now); if (now<7) t.foot(1,root,way,.12,1);
            const double a=gp::length(t.press(root+side*.05,.3)); most=std::max(most,a); jump=std::max(jump,std::fabs(a-last)); last=a; if (i==60) at1=a; if (i==60*20) at20=a; any=t.any(0); }
        check(at1>1.3,"under a foot it lies, radians",at1); check(most<=Trample::kFlat+1e-9,"never flatter than flat",most); check(jump<.25,"largest step between two frames",jump);
        check(at20>.1 && at20<.8*at1,"half risen after a while",at20); check(last==0 && !any && t.prints()==0,"nothing is left of it",last);
    }
    {   // ---- away from the foot nothing moves, and the edge is soft
        Trample t; t.step(0,1); t.foot(1,root,way,.12,1); t.step(0,1.1); t.foot(1,root,way,.12,1); t.step(0,1.2); t.foot(1,root,way,.12,1); double last=0, jump=0;
        for (const double wide:{0.,.16,2.}) { jump=0; last=gp::length(t.press(root,.3,wide)); for (int i=1;i<=900;++i) { const double a=gp::length(t.press(root+side*(i*.001)+way*(i*.0004),.3,wide)); jump=std::max(jump,std::fabs(a-last)); last=a; }
            check(last==0,"beside a foot",last); check(jump<.03,"largest step in a millimetre",jump); }
    }
    {   // ---- a flower of a metre under a belly at half a metre, a blade of grass there, a tree
        Trample t; t.step(0,1); t.trunk(root,way,.8,.3,.5,1.4); t.step(0,1.02); const Vec f=t.press(root+side*.1,1.0,.2), top=Trample::bend(up*1.0,up,f,1.0);
        check(gp::dot(top,up)<.62,"a flower bends under the belly",gp::dot(top,up)); check(gp::length(t.press(root,.2))==0,"grass lower than the belly stands",gp::length(t.press(root,.2)));
        check(gp::length(t.press(root,4))==0,"a tree stands",gp::length(t.press(root,4))); check(gp::length(t.press(root+side*2,1.0,.2))==0,"a flower beside it stands",0);
        double jump=0, last=0; for (int i=0;i<=600;++i) { const double a=gp::length(t.press(root+way*(3-i*.01),1.0,.2)); if (i) jump=std::max(jump,std::fabs(a-last)); last=a; } check(jump<.06,"it bows as the body comes, step in a centimetre",jump);
    }
    {   // ---- the bend itself: a stem keeps its length, no point goes under the ground
        double least=1e9, stretch=0; for (int k=1;k<=20;++k) { const Vec f=way*(Trample::kFlat*k/20); double sum=0; Vec was; for (int i=0;i<=200;++i) { const Vec p=Trample::bend(up*(i*.005),up,f,1.0,0,0); if (i) sum+=gp::length(p-was); was=p; } stretch=std::max(stretch,std::fabs(sum-1));
            for (int i=1;i<=50;++i) for (int j=-20;j<=20;++j) least=std::min(least,gp::dot(Trample::bend(up*(i*.02)+way*(j*.03),up,f,1.0),up)); }
        check(stretch<.03,"a stem keeps its length",stretch); check(least>0,"above the ground",least);
        Vec n=up; Trample::bend(up*.9,up,way*1.2,1.0,0,0,&n); check(std::fabs(gp::dot(n,way)-std::sin(1.2))<1e-9 && std::fabs(gp::length(n)-1)<1e-9,"directions turn with it",gp::dot(n,way));
    }
    {   // ---- a herd for a long time: the list stays bounded and its grid in order
        Trample t; std::size_t most=0; for (int i=0;i<60*120;++i) { t.step(0,i/60.); for (int b=0;b<60;++b) for (int l=0;l<4;++l) if (((i+b*7+l*15)/30)%2) t.foot(std::uint64_t(b)<<8|std::uint64_t(l),root+way*(double((i+b*7+l*15)/60)*1.2+b*.4)+side*(b*1.7+l*.3),way,.1,1); most=std::max(most,t.prints()); }
        check(most<=Trample::kPrints,"prints of a large herd",double(most)); t.step(0,400); check(t.prints()==0 && gp::length(t.press(root,.3))==0,"all of it goes",double(t.prints()));
    }
    std::printf("%s\n",bad ? "FAILED" : "all right"); return bad ? 1 : 0;
}
