#pragma once
// The Moon of another age: its dark seas are frozen lava and came long after the Moon itself, its bright rays are splashes of young craters.
// The map is of today, so the seas are lifted to the tone of the highlands until their time and spread over the ground while the lava flows.
//
//   base=moonOf(base, d, ago);      // GLSL: d: direction in the axes of the body, ago: billions of years before now, 0: today
//
// First and last lava of each sea, billions of years ago, by counts of craters: Hiesinger et al. 2000, 2003, 2010, 2011 (GSA SP 477, 1) for
// Procellarum, Imbrium, Serenitatis, Tranquillitatis, Nubium, Insularum, Humboldtianum, Australe, Marginis and Grimaldi; Hiesinger et al. 2011 (EPSC-DPS 1095)
// for Crisium. A sea without numbers of its own takes 3.8 to 3.1, when most of the lava came. The floor of the South Pole-Aitken basin is dark rock
// of its own, older than any sea. Rays: Tycho 0.11, Copernicus 0.8. The order in which one sea was flooded is drawn, the craters are today's.
#include <cstdio>
#include <string>

namespace genesis::world {

struct Mare { double lat, lon, reach, first, last; };      // degrees; reach: of the ground around the middle

inline constexpr Mare kMaria[]{
    {18.4,-57.4,38,3.93,1.2},      // Procellarum
    {32.8,-15.6,19,3.57,2.01},     // Imbrium
    {28,17.5,11.5,3.81,2.44},      // Serenitatis
    {8.5,31.4,14.5,4.23,3.39},     // Tranquillitatis
    {17,59.1,9,3.61,2.71},         // Crisium
    {-21.3,-16.6,12,3.67,2.77},    // Nubium
    {7.5,-30.9,8.5,3.54,2.93},     // Insularum
    {56.8,81.5,7,3.94,3.40},       // Humboldtianum
    {-47,91,15,3.91,3.08},         // Australe
    {13.3,86.1,7,3.88,3.38},       // Marginis
    {-5.5,-68.3,4,3.48,3.16},      // Grimaldi
    {-53,-169,34,9,9},             // South Pole-Aitken: always there
};
inline constexpr double kLava=3.8, kLavaEnd=3.1;      // of a sea without numbers

inline std::string mariaGlsl() {
    constexpr int n=int(sizeof kMaria/sizeof *kMaria); char line[160]; std::string at, when;
    for (int i=0;i<n;++i) {
        const Mare& m=kMaria[i]; const char* end=i+1<n ? "," : "";
        std::snprintf(line,sizeof line,"vec3(%.2f,%.2f,%.4f)%s",m.lat,m.lon,m.reach,end); at+=line;
        std::snprintf(line,sizeof line,"vec2(%.3f,%.3f)%s",m.first,m.last,end); when+=line;
    }
    const std::string N=std::to_string(n); char tail[96]; std::snprintf(tail,sizeof tail,"const vec2 kLava=vec2(%.3f,%.3f);\n",kLava,kLavaEnd);
    return "const vec3 kMareAt["+N+"]=vec3["+N+"]("+at+");\nconst vec2 kMareWhen["+N+"]=vec2["+N+"]("+when+");\n"+tail+"const int kMaria="+N+";\n"+R"(
float mareHash(vec3 p){ p=fract(p*0.3183+0.1); p*=17.0; return fract(p.x*p.y*p.z*(p.x+p.y+p.z)); }
float mareNoise(vec3 p){ vec3 i=floor(p),f=p-i; f=f*f*(3.0-2.0*f);
    return mix(mix(mix(mareHash(i),mareHash(i+vec3(1,0,0)),f.x),mix(mareHash(i+vec3(0,1,0)),mareHash(i+vec3(1,1,0)),f.x),f.y),mix(mix(mareHash(i+vec3(0,0,1)),mareHash(i+vec3(1,0,1)),f.x),mix(mareHash(i+vec3(0,1,1)),mareHash(i+vec3(1,1,1)),f.x),f.y),f.z); }
vec3 mareDir(float lat,float lon){ lat=radians(lat); lon=radians(lon); return vec3(cos(lat)*cos(lon),sin(lat),-cos(lat)*sin(lon)); }
vec3 moonOf(vec3 base,vec3 d,float ago) {
    float lum=max(dot(base,vec3(0.3,0.59,0.11)),0.003);
    // Rays fade among rays of their own time; those are not known.
    float tycho=smoothstep(0.55,0.75,dot(d,mareDir(-43.3,-11.4))),young=max(tycho*smoothstep(0.10,0.12,ago),smoothstep(0.75,0.85,ago));
    base*=mix(1.0,pow(min(0.24/lum,1.0),0.75),young);
    float dark=1.0-smoothstep(0.055,0.14,lum);
    if(dark<=0.0||ago<1.0)return base;
    vec2 when=kLava*0.05; float sum=0.05;
    for(int i=0;i<kMaria;i++){ float x=degrees(acos(clamp(dot(d,mareDir(kMareAt[i].x,kMareAt[i].y)),-1.0,1.0)))/kMareAt[i].z,w=exp(-3.0*x*x*x*x); when+=kMareWhen[i]*w; sum+=w; }
    when/=sum;
    float front=0.62*mareNoise(d*9.0)+0.26*mareNoise(d*27.0)+0.12*mareNoise(d*80.0),full=(when.x-ago)/max(when.x-when.y,0.05);
    float dry=1.0-smoothstep(-0.03,0.03,full*1.1-0.05-clamp((front-0.25)*2.0,0.0,1.0));
    // Lifted to the highlands, with a part of the pattern left.
    return base*mix(1.0,0.155*pow(lum/0.045,0.3)/lum,dark*dry);
}
)";
}

} // namespace genesis::world
