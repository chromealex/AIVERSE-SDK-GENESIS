#pragma once
// What the camera of the viewer does with the light: PRISMA's settings in one place.
#include "engine/render/Prisma.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace genesis::world {

class Finish {
public:
    struct Now {
        float history=.9f;          // weight of the frames before
        double unit=1;              // metres in a unit of the scene
        double reach=1;             // metres to what the camera looks at
        bool corners=false;         // shade where the sky does not get to: near things only
        int close=0;                // 0..4: how near the ground is. There, too, the sky does not reach under a stone, a hoof or a wall
        int meter=0;                // 0..4: how much the camera goes by the picture itself, over what is known of the light; by day near the ground
        bool film=false;            // a camera in the dark at its highest gain: grain, darker corners
        int cinema=0;               // seen through the lens of a film. 1, a world: a glow round what is bright, warm on the edges, deeper shadows, a little grain; 2, the station of 1977: lamps glow wide, fine grain, corners a little darker
        int dusk=0;                 // 0..5, with cinema 1: the eye looks into a low sun, and the ground under it must not drown in black
        bool lean=false;            // a phone: no passes over the whole picture, no memory for the frame before
        float scale=1;              // share of the sides of the picture that is drawn; the frames before give the rest back
        float shake=.35f;           // of the camera, pixels. Never quite 0: without it the engine does not draw a part of the picture only
        double street=0;            // TownLight::metered(): among houses, how much light there is, -1 at night; 0 elsewhere
    };
    void set(aiverse::render::Prisma& prisma, const Now& n) {
        if (n.lean) {
            if (!lean_) prisma.configure(aiverse::Json::parse(R"({"hdr":"on","effects":[{"type":"fxaa"}]})"),aiverse::Json());       // a glow round bright things is nine passes, an eighth of the frame of a Galaxy A05s
            lean_=true; return;
        }
        // The radius follows the view in steps, so a slow approach does not set everything anew each frame.
        const bool corners_=n.corners || n.close>0; const double wide=corners_ ? std::exp2(std::round(std::log2(std::max(n.reach*.12,1e-4))*2)/2)/n.unit : 0;
        // Film and eye are set for the light of the street: in the shade of houses the sky is what is white. Greens of a town are dusty.
        const int shade=n.street>0 ? 1+int(std::lround(8*std::clamp((.62-n.street)/.55,0.,1.))) : n.street<0 ? -1 : 0;
        if (n.history==history_ && n.scale==scale_ && n.shake==shake_ && shade==shade_ && n.close==close_ && n.meter==meter_ && n.film==film_ && n.cinema==cinema_ && n.dusk==dusk_ && std::fabs(wide-wide_)<=.02*wide_) return;
        history_=n.history; scale_=n.scale; shake_=n.shake; shade_=shade; close_=n.close; meter_=n.meter; film_=n.film; cinema_=n.cinema; dusk_=n.dusk; char grade[256]=""; if (shade) std::snprintf(grade,sizeof grade,R"({"type":"colorGrade","saturation":0.88,"temperature":%.3f},)",shade<0 ? -.16 : .03+.022*(shade-1));
        else if (n.cinema==1) std::snprintf(grade,sizeof grade,R"({"type":"halation","intensity":0.14,"threshold":1.5,"radius":0.4},{"type":"colorGrade","contrast":1.02,"saturation":1.04,"lift":[0.008,0.007,0.006],"gamma":[%.2f,%.2f,%.2f]},)",1+.08*n.dusk,1+.09*n.dusk,1+.10*n.dusk);
        wide_=wide;
        char corners[256]="", meter[320]="", text[2048];
        if (wide>0) std::snprintf(corners,sizeof corners,R"({"type":"ambientOcclusion","intensity":%.2f,"radius":%.4f,"power":1.2,"bias":0.05,"maxDistance":%.2f,"maxPixels":96},)",n.corners ? .9 : .2*n.close,std::clamp(wide,.05,20.),50.);
        // The mean of the picture may move it by half a stop, no more: what is known of the ground and the star has the say, or dusk would look like noon.
        if (n.meter>0) std::snprintf(meter,sizeof meter,R"({"type":"autoExposure","keyValue":0.22,"minEV":%.2f,"maxEV":%.2f,"speedUp":1.5,"speedDown":2.5,"centerWeight":0.5,"minMeterLogL":-6,"maxMeterLogL":2},)",-.10*n.meter,.10*n.meter);
        std::snprintf(text,sizeof text,R"({"hdr":"on","effects":[%s%s
            {"type":"temporalResolve","historyWeight":%.2f,"jitterPixels":%.3f,"reactiveStrength":0.36,"renderScale":%.4f,"reconstructionSharpness":%.2f,"minQuality":"high"},
            {"type":"bloom","intensity":%.2f,"threshold":%.2f},%s
            {"type":"smaa","threshold":0.065,"searchSteps":16},{"type":"fxaa"}%s]})",corners,meter,n.history,n.shake,n.scale,n.scale<1 ? .3 : 0.,n.cinema==2 ? .30 : n.cinema ? .20 : .12,n.cinema==2 ? .9 : n.cinema ? 1.2 : 1.6,grade,
            n.film ? R"(,{"type":"vignette","intensity":0.25},{"type":"grain","intensity":0.045,"size":1.5})" : n.cinema==2 ? R"(,{"type":"vignette","intensity":0.22},{"type":"grain","intensity":0.018,"size":1.4})"
                : n.cinema ? R"(,{"type":"sharpen","amount":0.3},{"type":"vignette","intensity":0.24},{"type":"grain","intensity":0.02,"size":1.3})" : "");
        prisma.configure(aiverse::Json::parse(text),aiverse::Json());
    }
private:
    bool lean_=false, film_=false; int cinema_=0, dusk_=0, close_=0, meter_=0; float history_=-1, scale_=-1, shake_=-1; double wide_=-1; int shade_=-1;
};

} // namespace genesis::world
