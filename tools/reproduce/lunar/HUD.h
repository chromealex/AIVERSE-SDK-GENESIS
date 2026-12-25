// Read-only flight telemetry. Renderer3D::resolvePrisma leaves the UI pass open.
#pragma once

#include "engine/render/ImGuiLayer.h"
#include "imgui.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace lunar::flight {
struct Hud {
    aiverse::render::ImGuiLayer layer;
    ImFont* font=nullptr;

    bool init(aiverse::gfx::Device& dev) {
        if (!layer.init(dev,nullptr)) {
            layer.shutdown();
            return false;
        }
        // Embedded scalable face, independent of the installed game content.
        font=ImGui::GetIO().Fonts->AddFontDefaultVector();
        if (!font) layer.shutdown();
        return font!=nullptr;
    }

    void draw(int w,int h,std::string_view lod,std::string_view strata,std::string_view macro) {
        if (!font || w<=0 || h<=0) return;
        layer.newFrame(1./60.);
        auto* draw=ImGui::GetForegroundDrawList();
        const auto display=ImGui::GetIO().DisplaySize;
        const float scale=std::min(display.x/w,display.y/h)*
            std::min(float(w)/418.f,std::clamp(float(h)/720.f,.84f,2.4f));
        auto pt=[scale](float x,float y){return ImVec2(x*scale,y*scale);};
        const auto muted=IM_COL32(171,184,199,255);
        const auto bright=IM_COL32(239,245,251,255);
        const auto active=IM_COL32(117,229,224,255);
        const auto rule=IM_COL32(61,74,89,255);
        draw->AddRectFilled(pt(12,10),pt(402,44),IM_COL32(13,20,29,255),5*scale);
        draw->AddRect(pt(12,10),pt(402,44),rule,5*scale);
        constexpr std::array<float,4> edges={12,112,256,402};
        const std::array<std::string_view,3> fields={lod,strata,macro};
        for (size_t i=0;i<fields.size();++i) {
            const float x=edges[i], right=edges[i+1];
            if (i) draw->AddLine(pt(x,18),pt(x,36),rule);
            auto text=fields[i];
            if (text.empty()) continue;
            const size_t split=text.find(' ');
            auto label=text.substr(0,split);
            auto value=split==text.npos?std::string_view{}:text.substr(split+1);
            const auto width=[&](std::string_view s,float size) {
                return font->CalcTextSizeA(size*scale,10000,0,s.data(),s.data()+s.size()).x;
            };
            const float labelW=width(label,15);
            draw->AddText(font,15*scale,pt(x+13,19),muted,label.data(),label.data()+label.size());
            if (value.empty()) continue;
            const float space=(right-x-32)*scale-labelW;
            const float ratio=std::max(0.f,std::min(1.f,space/std::max(1.f,width(value,17))));
            const auto pos=pt(right-13,27-8.5f*ratio);
            const auto colour=value=="OFF"?muted:i==2?active:bright;
            draw->AddText(font,17*scale*ratio,{pos.x-width(value,17*ratio),pos.y},
                          colour,value.data(),value.data()+value.size());
        }
        layer.render();
    }

    void shutdown(aiverse::gfx::Device&) {
        if (font) layer.shutdown();
        font=nullptr;
    }
};
} // namespace lunar::flight
