// GPU-TWIN: exempt — InputFlow camera placement and one analytic pick per zoom.
#pragma once
#include "FlightCamera.h"
#include <cstdint>
#include <numbers>

namespace lunar::flight {
struct WebLocation {
    static constexpr double rad=std::numbers::pi/180.,a=.67416*rad,b=23.47314*rad;
    double lat=a,lon=b;
    render::Camera3D previous{};
    float radius=0;
    bool picked=false,returning=false;
    void set(double north,double east) {
        lat=std::clamp(north,-90*rad,90*rad);
        lon=std::remainder(east,360*rad);
    }
    render::mat4 frame() const {
        using M=render::mat4;
        return M::rotateX(float(lat))*M::rotateZ(float(lon-b))*M::rotateX(float(-a));
    }
    // Equatorial lighting study. Advance the hour angle westward
    // about the lunar pole, preserving the original Apollo phase at zero.
    static render::float3 lunarSun(double offset=0) {
        const auto initial=render::normalize(render::float3{-1,.42f,0});
        const auto equator=render::mat4::rotateZ(float(offset*15*rad)).transformPoint(initial);
        return render::mat4::rotateX(float(a)).transformPoint(equator);
    }
    render::float3 sunDirection(double offset=0) const {
        return frame().transformPoint(lunarSun(offset));
    }
    static double localHour(double longitude,double offset) {
        const double hour=12.+(longitude-b+std::atan2(1.,.42))/(15*rad)+offset;
        return hour-24.*std::floor(hour/24.);
    }
    render::quat moonFromLocal() const {
        using Q=render::quat;
        return Q::axisAngle({1,0,0},float(a))*Q::axisAngle({0,0,1},float(b-lon))*
               Q::axisAngle({1,0,0},float(-lat));
    }
    // Move the eye and all three view axes into the fixed globe frame.
    // Transforming only the view direction would roll near the poles.
    void orbitPose(render::Camera3D& c,float centreDepth) const {
        using Q=render::quat;
        const auto rotation=moonFromLocal();
        const auto eye=rotation.rotate(c.eye()+render::float3{0,centreDepth,0});
        c.setPose(eye,rotation*Q::axisAngle({0,1,0},c.yaw)*Q::axisAngle({1,0,0},-c.pitch));
    }
    uint32_t seed() const {
        if (std::hypot(lat-a,lon-b)<.000003) return 0;
        const auto x=uint32_t(std::llround((lon+180*rad)*1737400));
        const auto y=uint32_t(std::llround((lat+90*rad)*1737400));
        return ((x*2654435761u)^(y*2246822519u))|1u;
    }
    bool pick(float x,float y,int w,int h) {
        if (!radius) return false;
        using namespace render;
        const auto eye=previous.eye(),f=normalize(previous.target-eye);
        const auto right=normalize(cross(f,float3{0,1,0})),up=cross(right,f);
        const float k=std::tan(previous.fovY*.5f)/h;
        const auto ray=normalize(f+right*((2*x-w)*k)+up*((h-2*y)*k));
        const auto p=eye+float3{0,radius,0};
        const float along=-dot(p,ray);
        const float disc=along*along-dot(p,p)+radius*radius;
        if (disc<0 || along<=0) return false;
        const auto n=normalize(p+ray*(along-std::sqrt(disc)));
        const auto q=mat4::rotateX(float(-lat)).transformPoint(n);
        set(std::asin(std::clamp(-double(q.z),-1.,1.)),lon+std::atan2(q.x,q.y));
        return true;
    }
    struct Target { double lat,lon; };
    bool rebased=false;
    // The survey mesh is a tangent-plane projection onto the sphere.
    // Use the same projection in reverse, including across +/-180 degrees.
    Target target(const Navigation& nav) const {
        const double east=nav.east,south=nav.south;
        if (!east && !south) return {lat,lon};
        constexpr double R=1737400.;
        const double up=std::sqrt(std::max(0.,R*R-east*east-south*south));
        const double along=up*std::cos(lat)+south*std::sin(lat);
        const double north=up*std::sin(lat)-south*std::cos(lat);
        return {std::atan2(north,std::hypot(along,east)),
                std::remainder(lon+std::atan2(east,along),360*rad)};
    }
    // Keep the entire skyline in range at every local pitch. Clipping
    // must not change by three orders of magnitude on a one-pixel drag.
    static constexpr double localOnly=270000., globeOnly=625000.;
    static float inspectionNear(double distance,double units) {
        return float(std::min(.012,.6*distance)*units);
    }
    static float farPlane(double distance,double units) {
        return float(std::max(80*distance,8192.)*units);
    }
    static double globeWeight(double distance) {
        return Navigation::blend(distance,localOnly,globeOnly);
    }
    static float pitch(const Navigation& nav,double walk) {
        const double d=nav.distance;
        const double level=.90+.56*Navigation::blend(d,20000.,3200000.)
                           -.22*(1-Navigation::blend(d,.02,4.));
        // Apply the resolved tilt after the automatic top-down approach.
        // Raise the lower limit only where the regional mesh ends in view.
        const double high=Navigation::blend(d,20000.,235000.);
        const double floor=.08*Navigation::blend(d,45.,220.)+.90*Navigation::blend(d,45000.,550000.);
        const double down=std::clamp(std::max(level,1.47*high)+nav.tilt,floor,1.55);
        const double angle=std::lerp(down,std::clamp(.065+nav.tilt,-1.45,1.52),walk);
        return float(std::lerp(angle,1.5706,Navigation::blend(d,580000.,700000.)));
    }
    // Ground under the observer determines sampling. The orbit radius
    // remains a separate input, even looking horizontally along a slope.
    struct Inspection { double height,x,z; };
    template<class Height>
    static Inspection inspect(render::Camera3D& c,double units,double walk,Height terrain) {
        const double radius=c.distance/units;
        if (radius>=globeOnly) return {radius,c.target.x/units,c.target.z/units};
        const double base=terrain(c.target.x/units,c.target.z/units);
        auto eye=c.eye();
        const auto floor=[&] { return terrain(eye.x/units,eye.z/units); };
        if (radius<=220. && walk==0.) {
            const double pitch=c.pitch;
            const double low=1-Navigation::blend(std::max(pitch,.01),.025,.36);
            const double drop=std::max(closeM,radius*std::sin(pitch));
            // Aim back at the fixed point on the ground when the observer
            // descends a slope. Re-evaluate the ground at each updated XZ.
            // Close to the minimum radius, keep the inspection angle and
            // translate the view vertically to preserve its clearance.
            const double adjust=low*Navigation::blend(radius,.08,.75);
            for (int i=0;i<5 && adjust>0;++i) {
                const double grade=std::clamp((floor()+drop-base)/radius,-.65,.65);
                c.pitch=float(std::lerp(pitch,std::asin(grade),adjust));
                eye=c.eye();
            }
            const double above=base+radius*std::sin(c.pitch)-floor();
            const double desired=std::max(closeM,std::lerp(above,drop,low));
            c.target.y=float((floor()+desired-radius*std::sin(c.pitch))*units);
            eye=c.eye();
        }
        const double clearance=std::max(closeM,eye.y/units-floor());
        // Macro 3 follows the visible bed, independently of the orbit pivot.
        // Try successively lower screen rays if the centre points into space.
        if(clearance<.05 && walk==0.) {
            for(float v:{0.f,-.16f,-.35f,-.6f,-.88f}) {
                const auto ray=cursorRay(c,0,v);
                const auto gap=[&](double t) {
                    return eye.y/units+t*ray.y-terrain(eye.x/units+t*ray.x,eye.z/units+t*ray.z);
                };
                double lo=0,hi=0;
                for(int i=0;i<96 && hi<1.6;++i) {
                    const double space=gap(hi);
                    if(space<=0)break;
                    lo=hi;
                    hi+=std::clamp(.65*space,.00035,.024);
                }
                if(hi>1.6 || gap(hi)>0)continue;
                for(int i=0;i<12;++i) {
                    const double mid=.5*(lo+hi);
                    if(gap(mid)>0)lo=mid;else hi=mid;
                }
                return {clearance,eye.x/units+hi*ray.x,eye.z/units+hi*ray.z};
            }
        }
        // Centre fine geometry at the near visible strip on a grazing view.
        // On steep views the original point of interest stays centred.
        const double px=c.target.x/units,pz=c.target.z/units;
        // Use the ground-relative angle here too. A positive camera
        // pitch can still be tangent to a rising hillside.
        const double incidence=std::asin(std::min(1.,clearance/radius));
        const double grazing=1-Navigation::blend(std::max(.01,std::min(double(c.pitch),incidence)),.12,.66);
        const double run=std::hypot(c.target.x-eye.x,c.target.z-eye.z)/units;
        const double down=std::clamp(std::min(double(c.pitch),incidence)+c.fovY*.5,.16,1.52);
        const double near=clearance*(1/std::tan(down)+.6);
        const double fraction=grazing*(1-near/std::max(run,.001));
        return {clearance,px+(eye.x/units-px)*fraction,pz+(eye.z/units-pz)*fraction};
    }
    // The point under the wheel lives in lunar coordinates, independent of
    // tangent-frame rebases, GPU scale, view angle and the zoom easing rate.
    struct Cursor {
        Target site{};
        float u=0,v=0;
        bool active=false;
    } cursor;
    double previousUnits=1,previousDatum=0;
    static constexpr double moon=1737400.;
    static render::float3 cursorRay(const render::Camera3D& c,float u,float v) {
        using namespace render;
        const auto forward=normalize(c.target-c.eye());
        const auto right=normalize(cross(forward,float3{0,1,0}));
        return normalize(forward+(right*u+cross(right,forward)*v)*std::tan(c.fovY*.5f));
    }
    static bool spherePoint(const render::Camera3D& c,float u,float v,float radius,
                            float datum,render::float3& hit) {
        using namespace render;
        const auto dir=cursorRay(c,u,v),p=c.eye()+float3{0,radius+datum,0};
        const double along=-dot(p,dir),disc=along*along-dot(p,p)+double(radius)*radius;
        if (disc<0 || along<=0) return false;
        hit=normalize(p+dir*float(along-std::sqrt(disc)));
        return true;
    }
    template<class Height>
    void startZoom(const Navigation& old,const Navigation& nav,const Pilot& pilot,
                   int w,int h,Height terrain) {
        if (!pilot.havePointer || pilot.select || pilot.resetSite || old.east!=nav.east ||
            old.south!=nav.south || old.azimuth!=nav.azimuth || old.tilt!=nav.tilt ||
            old.horizon!=nav.horizon || (!pilot.wheel && nav.goal!=old.goal)) {
            cursor.active=false;
            return;
        }
        if (!pilot.wheel) return;
        const float u=(2*pilot.lastX-w)/h,v=(h-2*pilot.lastY)/h;
        if (cursor.active && u==cursor.u && v==cursor.v) return;
        cursor={};
        // Odd canvas sizes straddle two integer pointer positions. Both
        // centre pixels must retain the selected site's guided descent.
        const bool centre=std::abs(2*pilot.lastX-w)<=1 && std::abs(2*pilot.lastY-h)<=1;
        if (!radius || centre || std::abs(u)>float(w)/h || std::abs(v)>1) return;
        if (old.distance>=globeOnly) {
            render::float3 hit;
            if (!spherePoint(previous,u,v,radius,float(previousDatum*previousUnits),hit)) return;
            const auto q=render::mat4::rotateX(float(-lat)).transformPoint(hit);
            cursor.site={std::asin(std::clamp(-double(q.z),-1.,1.)),lon+std::atan2(q.x,q.y)};
        } else {
            // Trace the receiving terrain rather than the target's tangent
            // plane. Bound the work on grazing rays and leave sky unanchored.
            const auto eye=previous.eye(),ray=cursorRay(previous,u,v);
            auto gap=[&](double t) {
                return eye.y/previousUnits+t*ray.y-
                    terrain(eye.x/previousUnits+t*ray.x,eye.z/previousUnits+t*ray.z);
            };
            const double limit=std::min(800000.,std::max(2.,old.distance*12));
            double lo=0,hi=0;
            for (int i=0;i<128;++i) {
                const double space=gap(hi);
                if (space<=0) break;
                lo=hi;
                hi+=std::max(.00002,.48*space);
                if (hi>limit) return;
            }
            if (hi<=0 || gap(hi)>0) return;
            for (int i=0;i<32;++i) {
                const auto t=(hi+lo)*.5;
                if (gap(t)>0) lo=t; else hi=t;
            }
            auto point=old;
            point.east=eye.x/previousUnits+hi*ray.x;
            point.south=eye.z/previousUnits+hi*ray.z;
            cursor.site=target(point);
        }
        cursor.u=u;cursor.v=v;cursor.active=true;
    }
    void zoomOrbit(render::Camera3D c,double units,double d) {
        const float focus=float(moon*units*Navigation::blend(d,650000.,orbitM));
        c.target.y-=focus;
        c.distance+=focus;
        render::float3 q;
        if (!spherePoint(c,cursor.u,cursor.v,float(moon*units),0,q)) {
            cursor.active=false;
            return;
        }
        // Inverse latitude and longitude of the new sub-camera frame.
        const double norm=std::hypot(double(q.y),double(q.z));
        const double north=std::asin(std::clamp(std::sin(cursor.site.lat)/norm,-1.,1.))+
                           std::atan2(q.z,q.y);
        set(north,cursor.site.lon-std::atan2(q.x,q.y*std::cos(north)+q.z*std::sin(north)));
    }
    template<class Height>
    Inspection zoomSurface(Navigation& nav,Navigation& pose,render::Camera3D& c,
                           double units,double walk,double datum,Height terrain) {
        if (!cursor.active || nav.distance>=700000.) {
            pose.place(c,units,true,terrain,true);
            c.target.y+=float(1.65*walk);
            return inspect(c,units,walk,terrain);
        }
        const auto base=c;
        const double dl=cursor.site.lon-lon;
        const double radial=moon*std::cos(cursor.site.lat);
        const double x=radial*std::sin(dl);
        const double z=radial*std::cos(dl)*std::sin(lat)-moon*std::sin(cursor.site.lat)*std::cos(lat);
        const double sag=-(x*x+z*z)/(moon+std::sqrt(std::max(0.,moon*moon-x*x-z*z)));
        const double y=std::lerp(terrain(x,z),sag-datum,globeWeight(nav.distance));
        for (int i=0;;++i) {
            c=base;
            pose.place(c,units,true,terrain,true);
            c.target.y+=float(1.65*walk);
            const auto result=inspect(c,units,walk,terrain);
            if (i>=8) return result;
            const auto ray=cursorRay(c,cursor.u,cursor.v),eye=c.eye();
            if (std::abs(ray.y)<.035f) return result;
            const double t=(y-eye.y/units)/ray.y;
            if (t<=0 || t>12*nav.distance) return result;
            const double dx=x-eye.x/units-t*ray.x,dz=z-eye.z/units-t*ray.z;
            if (std::hypot(dx,dz)<1.e-7*nav.distance) return result;
            nav.east+=dx;nav.south+=dz;
            pose.east+=dx;pose.south+=dz;
        }
    }
    void shift(Navigation& nav) {
        const auto next=target(nav);
        // Transport the eye vector to the new east/up/south basis. Do not
        // rotate an almost vertical camera about an undefined horizontal axis.
        const double angle=pitch(nav,nav.horizon?1.:0.);
        const double yaw=nav.yaw(),dlon=next.lon-lon;
        const double x=std::sin(yaw)*std::cos(angle),z=std::cos(yaw)*std::cos(angle);
        const double y=std::sin(angle);
        const double along=y*std::cos(lat)+z*std::sin(lat);
        const double north=y*std::sin(lat)-z*std::cos(lat);
        const double radial=x*std::sin(dlon)+along*std::cos(dlon);
        const double up=north*std::sin(next.lat)+radial*std::cos(next.lat);
        const double east=x*std::cos(dlon)-along*std::sin(dlon);
        const double south=radial*std::sin(next.lat)-north*std::cos(next.lat);
        if (angle<1.46) {
            nav.azimuth+=std::remainder(std::atan2(east,south)-yaw,360*rad);
            nav.tilt=std::clamp(nav.tilt+std::atan2(up,std::hypot(east,south))-angle,-.9,.9);
        }
        // Preserve the nozzle offset when leaving the Apollo patch.
        if (!seed()) nav.east=-6.*(1-Navigation::blend(nav.distance,2.,10.));
        else nav.east=0;
        nav.south=0;
        set(next.lat,next.lon);
        picked=rebased=true;
    }
    void navigate(Navigation& nav,Pilot& pilot,int w,int h,double oldYaw,double oldTilt,double oldDistance) {
        rebased=false;
        if (pilot.resetSite) returning=true;
        if (returning && nav.goal<orbitM) returning=false;
        if (returning && nav.distance>=700000) {
            returning=picked=false;
            set(a,b);
            return;
        }
        if (oldDistance<700000 || nav.horizon) {
            // Small movements are local. At the 2 cm stop, keep the target
            // inside the +/-60 m fine grid. Expand the window with distance.
            const double reach=std::clamp(5.*nav.distance,48.,180000.);
            if (cursor.active && nav.distance>=700000.) nav.recenter();
            else if (std::hypot(nav.east,nav.south)>reach) {
                if (!cursor.active) shift(nav);
                else if (nav.distance<100000.) {
                    set(cursor.site.lat,cursor.site.lon);
                    nav.recenter();
                    rebased=picked=true;
                }
            }
            return;
        }
        const double dx=nav.azimuth-oldYaw,dy=nav.tilt-oldTilt;
        if (dx || dy || nav.east || nav.south) {
            const auto next=target(nav);
            // The globe pans in screen axes, rotated from the default
            // geographic view by the heading carried up from the surface.
            const double c=std::cos(oldYaw),s=std::sin(oldYaw);
            set(next.lat+s*dx+c*dy,next.lon+c*dx-s*dy);
            nav.recenter();
            picked=true;
        } else if (pilot.select) {
            picked=pick(pilot.lastX,pilot.lastY,w,h);
        }
        // Consume only this frame's globe drag. A zoom has no yaw delta.
        nav.azimuth=oldYaw;
        nav.tilt=0;
    }
};

// Exercise the web InputFlow context in the native camera test as well.
inline void verifyWebLocation() {
    auto require=[](bool pass) { if (!pass) throw std::runtime_error("lunar globe navigation"); };
    for (double d:{.02,.021,.10,.523,1.,17.,20.}) {
        // Even a ridge 6 km out needs several D24 steps before clear depth.
        for (double units : {1.,128.}) {
            const double n=WebLocation::inspectionNear(d,units);
            const double f=WebLocation::farPlane(d,units);
            require(n < .02*units && n*(f-6000*units)/((f-n)*6000*units)*16777215 > 6);
        }
        require(WebLocation::farPlane(d,1.)==8192.f);
        require(WebLocation::farPlane(d,128.)==1048576.f);
    }
    for (double d:{250300.,173800.,114000.}) require(WebLocation::globeWeight(d)==0.);
    double last=0;
    for (int d=0;d<=650000;d+=1000) {
        const double w=WebLocation::globeWeight(d);
        require(w>=last && w-last<.005);
        last=w;
    }
    require(last==1);
    // Cross the orbital threshold and coast for several more frames.
    // Previously the second orbital frame snapped back to the default yaw.
    for (double heading : {-2.7, 1.57, 7.25}) {
        WebLocation view;
        Navigation flight;
        Pilot input(true);
        flight.set(690000.);
        flight.azimuth=heading;
        platform::Event wheel{};
        wheel.type=platform::EventType::MouseWheel;
        wheel.wheelY=-12;
        input.event(wheel);
        for (int i=0;i<80;++i) {
            const auto before=flight;
            input.update(flight,.04,false);
            view.navigate(flight,input,1280,720,before.azimuth,before.tilt,before.distance);
            require(flight.azimuth==heading);
        }
        require(flight.distance==orbitM);
        // Screen right is no longer necessarily geographic east.
        const auto start=view.lat;
        flight.azimuth+=.02;
        view.navigate(flight,input,1280,720,heading,0,orbitM);
        require(flight.azimuth==heading && std::abs(view.lat-start-.02*std::sin(heading))<1e-8);
    }
    // Wheel events retain a geographic surface point through an oblique
    // descent and its reverse, including a GPU unit change at macro scale.
    {
        WebLocation view;
        Navigation dolly;
        Pilot input(true);
        dolly.set(17);
        auto bed=[](double x,double z) { return .02*x+.03*z; };
        auto place=[&] {
            auto pose=dolly;
            const double scale=dolly.distance<1 ? 128. : 1.;
            auto c=pose.camera(scale);
            c.pitch=view.pitch(dolly,0);
            view.zoomSurface(dolly,pose,c,scale,0.,0.,bed);
            view.previous=c;
            view.previousUnits=scale;
            view.radius=float(WebLocation::moon*scale);
        };
        place();
        const auto initial=dolly;
        platform::Event event{};
        event.type=platform::EventType::MouseMove;
        event.x=875;event.y=430;
        input.event(event);
        event.type=platform::EventType::MouseWheel;
        event.wheelY=4;
        input.event(event);
        input.update(dolly,.02,false);
        view.startZoom(initial,dolly,input,1280,720,bed);
        require(view.cursor.active && view.cursor.site.lon>view.lon);
        auto odd=view;
        odd.startZoom(initial,dolly,input,1751,861,bed);
        require(!odd.cursor.active);
        odd.startZoom(initial,dolly,input,1749,859,bed);
        require(!odd.cursor.active);
        for (double d:{10.,1.,.12,.02,3.,17.}) {
            dolly.set(d);
            place();
            const auto eye=view.previous.eye();
            const auto ray=view.cursorRay(view.previous,470.f/720,-140.f/720);
            const double t=(bed(eye.x,eye.z)-eye.y)/(ray.y-.02*ray.x-.03*ray.z);
            Navigation point;
            point.east=(eye.x+t*ray.x)/view.previousUnits;
            point.south=(eye.z+t*ray.z)/view.previousUnits;
            const auto hit=view.target(point);
            require(std::hypot(hit.lat-view.cursor.site.lat,hit.lon-view.cursor.site.lon)*
                    WebLocation::moon<.000005*std::max(1.,d));
        }
        input.cancel();
        view.startZoom(initial,dolly,input,1280,720,bed);
        require(!view.cursor.active);
    }
    WebLocation location;
    Navigation nav;
    Pilot pilot(true);
    platform::Event e{};
    e.type=platform::EventType::KeyDown;
    e.key=platform::Key::Space;
    pilot.event(e);
    pilot.update(nav,.05,false);
    require(!nav.cruising && nav.goal==orbitM);
    pilot.cancel();
    location.previous=nav.camera(1);
    location.previous.pitch=1.5706f;
    location.radius=1737400.f;
    location.previous.target.y=-location.radius;
    location.previous.distance+=location.radius;
    require(!location.pick(0,0,1280,720) && !location.seed());
    require(location.pick(760,360,1280,720) && location.seed());
    const auto selected=location.seed();
    e.type=platform::EventType::MouseWheel;
    e.wheelY=12;
    pilot.event(e);
    pilot.update(nav,.04,false);
    require(nav.goal<orbitM);
    for (double d:stops) {
        nav.set(d);
        require(location.seed()==selected);
    }
    pilot.cancel();
    // Pan through the previous site restriction and across the antimeridian.
    location.set(37*WebLocation::rad,179.999*WebLocation::rad);
    nav.set(40); nav.azimuth=0;
    e={}; e.type=platform::EventType::KeyDown; e.key=platform::Key::D;
    pilot.event(e);
    int changes=0;
    for (int i=0;i<200;++i) {
        const auto old=nav;
        pilot.update(nav,.05,false);
        require(std::abs(nav.east-old.east-1.3*std::cos(old.yaw()))<1e-6 &&
                std::abs(nav.south-old.south+1.3*std::sin(old.yaw()))<1e-6);
        const auto expected=location.target(nav);
        location.navigate(nav,pilot,1280,720,old.azimuth,old.tilt,old.distance);
        const auto actual=location.target(nav);
        require(nav.distance==40 && std::abs(actual.lon-expected.lon)<1e-10 &&
                std::abs(actual.lat-expected.lat)<1e-10);
        if (location.rebased) ++changes;
        auto camera=nav.camera(1);
        nav.place(camera,1,true,[](double,double){return 0.;},true);
        require(std::abs(camera.target.x-nav.east)<.001);
    }
    require(changes==1 && location.lon<0);
    pilot.cancel();
    nav.recenter();
    nav.horizon=true; nav.set(16);
    e={}; e.type=platform::EventType::KeyDown; e.key=platform::Key::W;
    pilot.event(e);
    pilot.update(nav,.05,false);
    require(std::abs(nav.east+.52*std::sin(nav.yaw()))<1e-6 &&
            std::abs(nav.south+.52*std::cos(nav.yaw()))<1e-6);
    pilot.cancel();
    nav.horizon=false;
    nav.set(17);
    e={}; e.type=platform::EventType::MouseDown; e.y=520; pilot.event(e);
    e.type=platform::EventType::MouseMove; e.y=210; pilot.event(e);
    pilot.update(nav,.02,false);
    for (double slope:{-.25,0.,.20}) {
        auto terrain=[slope](double x,double z) { return .08*x+slope*z; };
        auto camera=nav.camera(1);
        camera.pitch=location.pitch(nav,0);
        nav.place(camera,1,true,terrain,true);
        const auto detail=location.inspect(camera,1,0,terrain);
        const auto eye=camera.eye();
        require(std::abs(eye.y-terrain(eye.x,eye.z)-closeM)<1.e-5 &&
                std::abs(camera.distance-17)<1.e-5 && std::abs(detail.height-closeM)<1.e-5 &&
                std::hypot(detail.x-eye.x,detail.z-eye.z)<.25);
    }
    pilot.cancel(); nav.tilt=0;
    // Vertical dragging still works above the old automatic pitch floor.
    nav.set(250000);
    const auto angle=location.pitch(nav,0);
    e={}; e.type=platform::EventType::MouseDown; e.y=200; pilot.event(e);
    e.type=platform::EventType::MouseMove; e.y=150; pilot.event(e);
    pilot.update(nav,.02,false);
    require(location.pitch(nav,0)<angle-.1);
    pilot.cancel();
    nav.set(orbitM); nav.recenter(); nav.azimuth=1.; nav.tilt=0;
    const auto start=location.lat;
    e={}; e.type=platform::EventType::KeyDown; e.key=platform::Key::W;
    pilot.event(e);
    pilot.update(nav,.05,false);
    location.navigate(nav,pilot,1280,720,1.,0.,orbitM);
    require(location.lat>start && !nav.east && !nav.south && !location.rebased && nav.azimuth==1.);
    // The subsolar point, terminator and antisolar point must stay
    // attached to the same longitudes while the observer orbits.
    const double noon=WebLocation::b-std::atan2(1.,.42);
    location.set(0,noon);
    for (double h:{-24.,-12.,-6.,0.,6.,12.,24.}) {
        require(std::abs(location.sunDirection(h).y-std::cos(h*15*WebLocation::rad))<1.e-5);
        require(std::abs(WebLocation::localHour(noon,h)-std::fmod(36.+h,24.))<1.e-6);
    }
    require(location.sunDirection(6).x<-.99 && location.sunDirection(-6).x>.99);
    for (double hour:{0.,90.,180.}) {
        location.set(0,noon+hour*WebLocation::rad);
        require(std::abs(location.sunDirection().y-std::cos(hour*WebLocation::rad))<1.e-5);
    }
    for (double degrees:{-90.,-35.,0.,42.,90.}) {
        location.set(degrees*WebLocation::rad,179*WebLocation::rad);
        const auto m=location.frame();
        const auto rotated=location.moonFromLocal();
        require(render::length(rotated.rotate(location.sunDirection())-location.lunarSun())<1.e-5f);
        auto camera=nav.camera(1);
        const auto ray=render::normalize(camera.target-camera.eye());
        const auto eye=rotated.rotate(camera.eye()+render::float3{0,1737400.f,0});
        location.orbitPose(camera,1737400.f);
        require(camera.usePose && render::length(camera.eye()-eye)<1.f &&
                render::length(render::normalize(camera.target-camera.eye())-rotated.rotate(ray))<1.e-5f);
        const auto normal=render::mat4::rotateX(float(WebLocation::a))*
            render::mat4::rotateZ(float(WebLocation::b-location.lon))*
            render::mat4::rotateX(float(-location.lat));
        const auto v=(m*normal).transformPoint({0,1,0});
        require(std::abs(v.x)+std::abs(v.y-1)+std::abs(v.z)<1.e-5);
    }
}
}
