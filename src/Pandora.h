#pragma once
// GENESIS, the beasts of the moon Pandora as the film «Avatar» shows them. Not a finding of the model: by it an air with 18 % of carbon
// dioxide lets no animal live there. What is taken from the film is who they are, how large, how many legs, eyes and wings, and their colours;
// bodies, skin and gait are made here (Creature.h), no file and no picture of the film is in them.
//
// The plan most of them share: three pairs of legs, the front two close together and in step, four eyes, two long feelers from the back of
// the head, bare skin, and freckles that shine at night. Those that fly have four wings. A pack does not eat with a herd.
#include "Bestiary.h"

namespace aiverse::genesis::bestiary {

/// Weight, length in metres, height in metres and the size of a herd: after the film's own guide, rounded.
inline std::vector<Species> pandora(const Input& in) {
    using creature::Genome; std::vector<Species> all; const double g9=double(in.planet.env.gravity_mg)/1000*9.80665;
    /// T: the length of the trunk; everything else is a share of it.
    const auto beast=[&](const char* name, const char* line, Way way, double T, double wide, double deep, double hip, double kg) -> Species& {
        all.emplace_back(); Species& s=all.back(); Genome& c=s.genome; s.name=name; s.line=line; s.way=way; s.massKg=kg; s.hunts=way==Way::hunter || way==Way::stalker; c.seed=in.seed^(0x9e3779b97f4a7c15ull*std::uint64_t(all.size()+40));
        c.gravity=g9; c.legs=3; c.eyes=4; c.yoke=1; c.trunk=T; c.wide=T*wide; c.deep=T*deep; c.hip=T*hip; c.cover=Cover::skin; c.gloss=.42; c.wrinkle=.30; c.glow=.9; c.level=true; c.pillar=.6; c.speed=.36*std::sqrt(g9*c.hip); s.warm={-20,60}; s.cover={0,1}; s.trees={0,1}; return s; };
    const auto colours=[](Genome& c, V base, V belly, V mark, V accent, Marks m, double contrast) { c.base=base; c.belly=belly; c.mark=mark; c.accent=accent; c.marks=m; c.contrast=contrast; };
    /// One that flies: four wings by default, the rear ones smaller; span: of both front wings.
    const auto wings=[&](Species& s, double span, double chord, double low, double top, double speed) { Genome& c=s.genome; c.plan=Plan::flyer; c.wings=2; c.legs=1; c.yoke=0; c.span=span/2; c.chord=chord; c.hip=c.trunk*.62; c.thick=c.trunk*.05; c.speed=speed; c.level=false; s.low=low; s.top=top; };

    {   // A tall grey-blue grazer with a small head on a bowed neck, the mount of the forest people.
        auto& s=beast("Лютоконь","Шесть ног, четыре глаза и два длинных уса на затылке. В фильме на нём ездят лесные охотники.",Way::herd,1.95,.36,.44,.98,900); auto& c=s.genome; c.thick=.155; c.slope=.10; c.neck=1.75; c.rise=1.05; c.skull=.66; c.head=Head::snout; c.tail=1.5; c.tailThick=.34; c.eye=.040; c.whip=1.05; c.sail=0; c.hump=.12;
        colours(c,{.060,.085,.105},{.17,.20,.20},{.012,.016,.024},{.10,.40,.42},Marks::stripes,.85); s.least=5; s.most=9; s.share=5; s.trees={0,.97}; }
    {   // The largest that walks: armoured shoulders, a head as wide as the body and flags on it.
        auto& s=beast("Титанотерий-молотоглав","Одиннадцать метров в длину. Голова шире плеч, гребень на ней поднимается, когда зверь грозит.",Way::giant,5.6,.44,.50,.52,24000); auto& c=s.genome; c.thick=.62; c.pillar=.8; c.slope=.16; c.neck=1.35; c.rise=.12; c.skull=1.95; c.head=Head::hammer; c.broad=1.75; c.horn=Horn::flags; c.horns=1.35; c.tail=2.3; c.tailThick=.42; c.eye=.075; c.hump=.35; c.shield=.42; c.gloss=.55;
        colours(c,{.085,.100,.110},{.20,.18,.15},{.020,.026,.034},{.42,.20,.05},Marks::net,.6); s.least=4; s.most=6; s.share=3; s.trees={0,.7}; }
    {   // A humped beast of the open land, in large herds.
        auto& s=beast("Стурмбист","Ходит большими стадами по открытым местам. Горб над плечами держит тяжёлую голову.",Way::herd,3.3,.42,.50,.62,4200); auto& c=s.genome; c.thick=.31; c.slope=.20; c.neck=.75; c.rise=.10; c.skull=1.05; c.head=Head::blunt; c.horn=Horn::nose; c.horns=.55; c.hump=.85; c.tail=1.5; c.tailThick=.32; c.eye=.050; c.whip=1.0;
        colours(c,{.050,.085,.125},{.40,.19,.07},{.012,.018,.032},{.55,.22,.04},Marks::saddle,.8); s.least=8; s.most=13; s.share=5; s.trees={0,.75}; }
    {   // Light and shy, with skin stretched between two horns.
        auto& s=beast("Гексапод","Лёгкий и пугливый. Между рогами натянута кожа: веер раскрывается, когда зверь насторожился.",Way::herd,.92,.27,.36,.98,55); auto& c=s.genome; c.thick=.058; c.slope=.02; c.neck=.66; c.rise=1.10; c.skull=.27; c.head=Head::snout; c.horn=Horn::veil; c.horns=.30; c.tail=.42; c.tailThick=.34; c.eye=.021; c.whip=.34;
        colours(c,{.035,.110,.150},{.34,.40,.36},{.44,.46,.33},{.50,.42,.12},Marks::stripes,.8); s.least=7; s.most=14; s.share=6; }
    {   // Black, low and long; hunts at night in a pack.
        auto& s=beast("Змееволк","Охотится стаей, чаще ночью. Чёрная блестящая кожа, зубы видны и при закрытой пасти.",Way::hunter,1.05,.25,.27,.62,60); auto& c=s.genome; c.thick=.072; c.slope=.05; c.neck=.40; c.rise=.30; c.skull=.36; c.head=Head::maw; c.tail=1.15; c.tailThick=.36; c.eye=.019; c.fangs=.045; c.mane=.17; c.whip=.30; c.gloss=.30;
        colours(c,{.014,.018,.026},{.035,.045,.058},{.030,.075,.110},{.05,.22,.30},Marks::stripes,.7); s.least=5; s.most=8; s.share=2.4; }
    {   // The one all others flee from.
        auto& s=beast("Танатор","Самый опасный наземный хищник Пандоры, охотится один. Пластины на затылке встают торчком перед нападением.",Way::stalker,2.55,.31,.36,.60,2600); auto& c=s.genome; c.thick=.235; c.slope=.12; c.neck=.95; c.rise=.28; c.skull=.98; c.head=Head::maw; c.tail=2.7; c.tailThick=.40; c.eye=.042; c.fangs=.21; c.mane=.95; c.whip=1.15; c.shield=.34; c.gloss=.30;
        colours(c,{.016,.018,.025},{.060,.040,.050},{.045,.022,.050},{.34,.05,.07},Marks::net,.55); s.least=1; s.most=1; s.share=1.4; s.trees={0,.97}; }
    {   // Mountain flyers in small flocks about rocks.
        auto& s=beast("Икран","Горный летун, гнездится на скалах. Четыре крыла, размах до двенадцати метров.",Way::soarer,2.3,.25,.29,.6,210); wings(s,11.5,1.75,35,160,13); auto& c=s.genome; c.sweep=.34; c.hind=.46; c.fingers=5; c.neck=1.35; c.rise=.22; c.skull=.95; c.head=Head::jaw; c.horn=Horn::blade; c.horns=.42; c.fangs=.085; c.tail=2.2; c.tailThick=.30; c.eye=.040; c.whip=1.0; c.gloss=.40;
        colours(c,{.022,.120,.165},{.14,.27,.23},{.006,.016,.045},{.06,.30,.20},Marks::stripes,.95); s.least=4; s.most=7; s.share=3; s.roost[0]=in.rocks[0]!=0 ? in.rocks[0] : 14.8018; s.roost[1]=in.rocks[0]!=0 ? in.rocks[1] : -40.2992; s.roost[2]=900; s.roost[3]=1400; }      // over the gorge with the rocks in the air
    {   // The last shadow: red, black and yellow, alone.
        auto& s=beast("Большой леоноптерикс","Крупнейший летун Пандоры, размах около двадцати пяти метров. Летает один, врагов в небе у него нет.",Way::soarer,4.9,.27,.31,.6,1500); wings(s,25,3.8,90,260,17); s.hunts=true; auto& c=s.genome; c.sweep=.30; c.hind=.52; c.fingers=6; c.neck=2.0; c.rise=.24; c.skull=2.0; c.head=Head::jaw; c.horn=Horn::blade; c.horns=1.30; c.keel=.75; c.fangs=.17; c.tail=4.2; c.tailThick=.30; c.eye=.070; c.whip=1.8; c.gloss=.42;
        colours(c,{.27,.035,.012},{.42,.19,.05},{.010,.008,.012},{.46,.25,.03},Marks::stripes,1); c.lit={.55,.62,.35}; s.least=1; s.most=1; s.share=.7; }
    {   // Small flyers in flocks, with a beak.
        auto& s=beast("Тетраптерон","Небольшой четырёхкрылый летун, держится стаями над лесом и водой.",Way::flock,.62,.27,.30,.6,3.5); wings(s,1.9,.32,6,30,8.5); auto& c=s.genome; c.sweep=.22; c.hind=.72; c.fingers=3; c.neck=.52; c.rise=.35; c.skull=.24; c.head=Head::beak; c.tail=.55; c.tailThick=.30; c.eye=.018; c.eyes=2;
        colours(c,{.42,.12,.11},{.58,.34,.26},{.055,.020,.045},{.62,.22,.08},Marks::plain,.6); s.least=9; s.most=18; s.share=3; }
    {   // A lizard that unrolls a glowing disc and turns away under it.
        auto& s=beast("Веерная ящерица","Прячет на спине свёрнутый веер. Если её спугнуть, раскрывает его и улетает, вращаясь, а веер светится.",Way::drifter,.15,.30,.24,.55,.12); auto& c=s.genome; c.plan=Plan::whirl; c.wings=0; c.legs=3; c.yoke=0; c.span=.36; c.thick=.013; c.hip=.10; c.neck=.02; c.rise=.05; c.skull=.055; c.head=Head::blunt; c.tail=.20; c.tailThick=.45; c.eye=.0075; c.eyes=2; c.speed=.9; c.glow=1;
        colours(c,{.10,.20,.10},{.34,.40,.22},{.028,.045,.030},{.30,.12,.40},Marks::spots,.8); c.lit={.40,.35,.85}; s.low=1.0; s.top=5.5; s.least=9; s.most=18; s.share=4; s.trees={.10,1}; }
    {   // Seeds of the sacred tree: threads of light in the air.
        auto& s=beast("Семена Священного древа","Похожи на медуз и парят над землёй. Лесной народ в фильме считает их чистыми духами.",Way::drifter,.10,.30,.30,.3,.01); auto& c=s.genome; c.plan=Plan::seed; c.wings=0; c.eyes=0; c.yoke=0; c.legs=46; c.wide=.050; c.deep=.09; c.trunk=.30; c.span=.21; c.thick=.0030; c.tail=0; c.speed=.28; c.glow=1; c.gloss=.6;
        colours(c,{.62,.66,.66},{.72,.76,.76},{.40,.44,.46},{.62,.72,.74},Marks::plain,0); c.lit={.70,.88,.94}; s.low=.7; s.top=6; s.least=14; s.most=26; s.share=6; s.trees={.10,1}; }
    for (std::size_t i=0;i<all.size();++i) for (std::size_t j=0;j<all.size();++j) if (i!=j && all[i].way==Way::herd && all[j].way==Way::herd && all[i].massKg>300 && all[j].massKg>300) all[i].with.push_back(int(j));
    return all;
}

} // namespace aiverse::genesis::bestiary
