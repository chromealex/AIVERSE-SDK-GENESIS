#pragma once
// Where the airliners of the last snapshot are now. The file is tools/traffic/aircraft.py's aircraft.bin, measured by the receivers of adsb.lol
// (ODbL 1.0). Between two fixes an aircraft flies a smooth way through both; after the last one it keeps its course and speed, so its place is an
// estimate that grows worse with age(). No renderer here.
#include "../planet/Tile.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace genesis::world {
using planet::Vec;

struct Flight {
    struct Fix { double time=0, lat=0, lon=0, altitude=0, course=0, speed=0, climb=0; bool ground=false; };     // Unix seconds, degrees, m over the sea, m/s
    std::uint32_t icao=0;
    std::string call, type;
    std::vector<Fix> fixes;         // newest first, one to three
    int model=0;
    // A new fix moves the aircraft from where it was thought to be; it makes the way good in flight, not in one jump.
    Vec error; double since=0, mend=0;

    double age(double now) const { return now-fixes[0].time; }
};

/// Where an aircraft is: metres over the sea, unit vectors in the body's axes. `sure` 1 as long as the guess is worth showing, then down to 0.
struct Flying { Vec up, ahead; double altitude=0, speed=0, climb=0, bank=0, sure=1; bool ground=false; };

class Flights {
public:
    static constexpr double kGuess=5400;        // s after the last fix an aircraft is still carried on
    std::vector<Flight> all;
    double taken=0;                             // Unix time of the snapshot

    /// False when the bytes are not a snapshot; the old one stays then.
    bool read(const std::uint8_t* b, std::size_t size, double now, double radius) {
        const auto u32=[&](std::size_t at) { std::uint32_t v; std::memcpy(&v,b+at,4); return v; };
        constexpr std::size_t kRow=58;
        if (size<16 || std::memcmp(b,"GAIR",4) || u32(4)!=1 || size<16+std::size_t(u32(8))*kRow) return false;
        std::map<std::uint32_t,const Flight*> before;
        for (const auto& f:all) before[f.icao]=&f;
        std::vector<Flight> next; next.reserve(u32(8));
        taken=u32(12);
        for (std::size_t i=0;i<u32(8);++i) {
            const auto* p=b+16+i*kRow; Flight f;
            std::memcpy(&f.icao,p,4); f.call=word(p+4,8); f.type=word(p+12,4); f.model=modelOf(f.type);
            for (int k=0;k<3;++k) if (Flight::Fix x; fix(p+16+k*14,x)) f.fixes.push_back(x);
            if (f.fixes.empty()) continue;
            if (const auto o=before.find(f.icao); o!=before.end() && o->second->fixes[0].time<f.fixes[0].time-1) {
                const Flying was=at(*o->second,now), is=at(f,now);
                if (was.sure>0 && is.sure>0 && !is.ground && !was.ground) {
                    f.error=was.up*(radius+was.altitude)-is.up*(radius+is.altitude); f.since=now;
                    f.mend=std::clamp(planet::length(f.error)/std::max(is.speed*.4,40.),4.,900.);
                }
            } else if (o!=before.end()) { f.error=o->second->error; f.since=o->second->since; f.mend=o->second->mend; }
            next.push_back(std::move(f));
        }
        all=std::move(next); return true;
    }

    /// By the fixes alone.
    static Flying at(const Flight& f, double now) {
        const auto& last=f.fixes[0]; Flying o;
        if (last.ground) { o.up=planet::direction(last.lat,last.lon); o.ahead=ahead(o.up,last.course); o.ground=true; o.sure=1-std::clamp((now-last.time-9000)/600,0.,1.); return o; }
        for (std::size_t i=0;i+1<f.fixes.size();++i) if (now<f.fixes[i].time && now>=f.fixes[i+1].time && !f.fixes[i+1].ground) return between(f.fixes[i+1],f.fixes[i],now);
        const double dt=std::max(now-last.time,0.);
        o.up=planet::direction(last.lat,last.lon); o.ahead=ahead(o.up,last.course); o.speed=last.speed;
        const double way=last.speed*dt/kEarth; const Vec u=o.up;
        o.up=u*std::cos(way)+o.ahead*std::sin(way); o.ahead=o.ahead*std::cos(way)-u*std::sin(way);
        // It climbs on to a cruising height and comes down to a kilometre: where it lands nobody has told.
        if (last.climb>.6) { const double top=std::max(last.altitude,last.speed>190 ? 10700. : last.speed>120 ? 7000. : 3000.); o.altitude=std::min(top,last.altitude+last.climb*.75*dt); o.climb=o.altitude<top ? last.climb : 0; }
        else if (last.climb<-.6) { const double low=std::min(last.altitude,900.); o.altitude=std::max(low,last.altitude+last.climb*.75*dt); o.climb=o.altitude>low ? last.climb : 0; if (o.altitude<=low) o.sure=1-std::clamp((dt-(last.altitude-low)/(-last.climb*.75))/60,0.,1.); }
        else o.altitude=last.altitude;
        o.sure=std::min(o.sure,1-std::clamp((dt-kGuess)/300,0.,1.));
        return o;
    }
    /// The same with what is left of the correction.
    static Flying place(const Flight& f, double now, double radius) {
        Flying o=at(f,now);
        if (f.mend<=0 || now>=f.since+f.mend || o.ground) return o;
        const double k=1-(now-f.since)/f.mend; const Vec p=o.up*(radius+o.altitude)+f.error*(k*k*(3-2*k));
        o.altitude=planet::length(p)-radius; o.up=planet::normalize(p); o.ahead=planet::normalize(o.ahead-o.up*planet::dot(o.ahead,o.up)); return o;
    }
    static Vec ahead(Vec up, double course) {
        const Vec n=std::fabs(up.y)>.99999 ? Vec{1,0,0} : planet::normalize(Vec{0,1,0}-up*up.y), e=planet::cross(n,up); const double a=course*planet::kPi/180;
        return n*std::cos(a)+e*std::sin(a);
    }

    static constexpr const char* kModels[12]={"a320","a321","b738","b77w","b789","a333","a359","a388","b744","e190","crj9","at76"};
    /// The nearest of the models to an ICAO type.
    static int modelOf(const std::string& t) {
        static const std::map<std::string,int> of={{"A318",0},{"A319",0},{"A320",0},{"A19N",0},{"A20N",0},{"A321",1},{"A21N",1},{"B752",1},{"B753",1},{"BCS1",0},{"BCS3",0},{"B737",2},{"B738",2},{"B739",2},{"B37M",2},{"B38M",2},{"B39M",2},
            {"B772",3},{"B773",3},{"B77L",3},{"B77W",3},{"B788",4},{"B789",4},{"B78X",4},{"B762",4},{"B763",4},{"B764",4},{"A306",5},{"A310",5},{"A332",5},{"A333",5},{"A338",5},{"A339",5},{"A359",6},{"A35K",6},{"A388",7},{"B744",8},{"B748",8},
            {"E170",9},{"E75L",9},{"E75S",9},{"E190",9},{"E195",9},{"E290",9},{"E295",9},{"CRJ2",10},{"CRJ7",10},{"CRJ9",10},{"CRJX",10},{"E145",10},{"AT43",11},{"AT45",11},{"AT72",11},{"AT75",11},{"AT76",11},{"DH8D",11}};
        const auto i=of.find(t); return i==of.end() ? 0 : i->second;
    }

private:
    static constexpr double kEarth=6371000+10000;
    static std::string word(const std::uint8_t* p, int n) { std::string s(reinterpret_cast<const char*>(p),std::size_t(n)); s.erase(s.find_last_not_of(' ')+1); return s; }
    bool fix(const std::uint8_t* p, Flight::Fix& f) const {
        const auto u16=[&](int i) { return std::uint16_t(p[i]|p[i+1]<<8); };
        const auto i24=[&](int i) { return double(std::int32_t(std::uint32_t(p[i])<<8|std::uint32_t(p[i+1])<<16|std::uint32_t(p[i+2])<<24)>>8)*180/8388608; };
        if (u16(0)==65535) return false;
        const auto h=std::int16_t(u16(8));
        f={taken-u16(0),i24(2),i24(5),h==-32768 ? 0 : h*2.,u16(10)*360/65536.,p[12]*1.5,std::int8_t(p[13])*.2,h==-32768}; return true;
    }
    // Through both fixes with the speed and course of each: a cubic on the plane that touches the ground halfway, a good fit up to an hour of flight.
    static Flying between(const Flight::Fix& a, const Flight::Fix& b, double now) {
        const double T=b.time-a.time, s=(now-a.time)/T; const Vec A=planet::direction(a.lat,a.lon), B=planet::direction(b.lat,b.lon);
        const Vec va=ahead(A,a.course)*(a.speed*T/kEarth), vb=ahead(B,b.course)*(b.speed*T/kEarth);
        const double s2=s*s, s3=s2*s; const Vec p=A*(2*s3-3*s2+1)+va*(s3-2*s2+s)+B*(3*s2-2*s3)+vb*(s3-s2), v=A*(6*s2-6*s)+va*(3*s2-4*s+1)+B*(6*s-6*s2)+vb*(3*s2-2*s), w=A*(12*s-6)+va*(6*s-4)+B*(6-12*s)+vb*(6*s-2);
        Flying o; o.up=planet::normalize(p); const Vec t=v-o.up*planet::dot(v,o.up); const double l=planet::length(t);
        o.ahead=l>1e-9 ? t*(1/l) : ahead(A,a.course); o.speed=l*kEarth/T;
        const double hb=b.ground ? 0 : b.altitude; o.altitude=a.altitude+(hb-a.altitude)*s2*(3-2*s); o.climb=(hb-a.altitude)*6*s*(1-s)/T;
        // Banked for the turn it makes.
        const Vec side=planet::cross(o.ahead,o.up); o.bank=std::clamp(std::atan(planet::dot(w,side)*kEarth/(T*T)/9.81),-.45,.45);
        return o;
    }
};

} // namespace genesis::world
