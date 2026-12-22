// Red Square, Moscow, made by hand from photographs and the plan of the map: how, Places.h tells. Buildings, tribunes, graves and monuments
// are models (tools/landmarks); here lie the ground, its markings, trees and lamps. No post stands in the middle of the square: there is none.
#pragma once
namespace genesis::town::places {
/// The outline takes the wall in: the one of the map gives way to the model of the Kremlin.
inline constexpr Spot kRedSquare[]={{-140,82},{-112,117},{-101,119},{-70,152},{-55,169},{-44,160},{18,107},{92,43},{148,-6},{159,-4},{174,-8},{262,-117},{258,-163},{252,-172},{240,-232},{126,-232},{112,-208},{92,-157},{82,-142},{-31,-32}};

inline void redSquare(Dresser& d) {
    // Along the square to the south-east and across it to GUM, metres from the middle of the Mausoleum's side.
    const auto at=[](double s, double v) { return Spot{.7526*s+.6585*v,-.6585*s+.7526*v}; };
    const auto line=[&](double v, double s0, double s1, double wide, Color k) { d.band({at(s0,v),at(s1,v)},wide,k,Marking); };
    const auto dashes=[&](double v, double s0, double s1, double on, double off, double wide, Color k) { for (double s=s0;s+on<=s1;s+=on+off) line(v,s,s+on,wide,k); };
    constexpr int kCover=25, kHere=2;       // Manhole of Street.h, Russia
    const auto box=[&](double s0, double s1, double v0, double v1) { return std::vector<Spot>{at(s0,v0),at(s1,v0),at(s1,v1),at(s0,v1)}; };
    const Color setts{95,98,103}, darker{90,93,99}, granite{158,155,150}, slabs{140,138,134}, kerb{150,147,141}, dark{72,68,68}, lawn{70,92,46}, white{206,206,200}, yellow{196,160,62}, iron{52,52,54};

    std::vector<Spot> all(std::begin(kRedSquare),std::end(kRedSquare)); d.area(all,setts,Setts);
    d.people(box(-118,112,17,83)); d.people(box(-122,112,86.5,97)); d.people({{118,-119},{150,-96},{155,-112},{176,-172},{194,-228},{156,-230},{126,-152}});
    // The row of the setts turns where the square was laid anew: long fields a shade apart.
    for (int i=0;i<4;++i) d.area(box(-118+i*62,-88+i*62,20,82),darker,Setts);
    // Under the wall: lawn, the path along the graves, and the walks around the Mausoleum.
    d.area({{-131,79},{-24,-17},{-14,-22},{92,-120},{100,-112},{98,-107},{-30,9},{-98,68},{-120,92}},lawn,Grass);
    d.band({{-124,79},{-20,-14},{-10,-18},{88,-112}},3.2,slabs,Slabs);
    d.band({{-105,70},{-33,6}},2.2,granite,Slabs); d.band({{10,-29},{88,-100}},2.2,granite,Slabs);
    d.area({{-37,0},{-22,-13},{10,-32},{25,-10},{31,1},{0,31},{-10,27},{-25,14}},slabs,Slabs);
    d.area({{-22,3},{-4,-17},{0,-16},{19,2},{-2,20}},dark,Slabs);
    // Light granite before the tribunes, with a kerb and dark setts beyond.
    d.area(box(-124,118,7,15),granite,Slabs); d.area(box(-26,26,12,26),granite,Slabs); d.band({at(-124,15),at(-26,15),at(-26,26),at(26,26),at(26,15),at(118,15)},.34,kerb,KerbStone);
    // The walk of GUM with its lindens.
    d.area(box(-126,118,84.5,99.5),slabs,Slabs); line(84.5,-126,118,.36,kerb);
    for (double s=-122;s<114;s+=9) { const Spot p=at(s,90.5); if (std::fabs(s+4)<9) continue; d.disc(p,1.1,{74,62,50},Gravel,8); d.tree(p.e,p.n,.30f+.05f*float(int(s*7)&3)/3,0); }
    // Markings: a pair of yellow lines down the middle, a third to the side of the Mausoleum, and broken white ones between them.
    line(47,-104,104,.20,yellow); line(61,-104,104,.20,yellow); line(31,-108,108,.20,yellow);
    dashes(36,-100,104,3,5,.15,white); dashes(26.5,-100,104,1.6,1.6,.15,white); dashes(69,-104,104,3,5,.15,white); line(78,-108,108,.15,white);
    for (double s=-96;s<=100;s+=14) { line(54,s,s+.5,.5,white); }
    // Covers of the wells, each in a ring of small stones.
    for (const auto& [s,v]:{std::pair{-84.,42.},{-52.,57.},{-31.,33.},{-8.,65.},{12.,44.},{37.,58.},{58.,35.},{83.,52.},{-70.,73.},{25.,75.},{101.,40.},{70.,71.}}) { const Spot p=at(s,v); d.disc(p,.78,darker,Slabs,20); d.disc(p,.44,iron,Slabs,20); d.thing(p.e,p.n,kCover,131,kHere); }
    // The Place of Skulls stands in a round of slabs.
    d.disc({163.4,-51.6},10.5,slabs,Slabs,40); d.disc({163.4,-51.6},7.6,granite,Slabs,40);
    // Vasilyevsky Descent: the walk under the wall, its lawn, the crossing and the lanes.
    d.area({{104,-147},{119,-152},{148,-232},{134,-229}},lawn,Grass); d.band({{112,-128},{121,-152},{151,-232}},4,slabs,Slabs); d.band({{114.2,-128},{123.2,-152},{153.2,-232}},.3,kerb,KerbStone);
    d.area({{92,-121},{106,-107},{116,-118},{104,-135}},granite,Slabs);
    for (int i=0;i<13;++i) { const Spot p{118+i*2.9*.92,-131.5+i*2.9*.40}; d.band({{p.e-.8,p.n+1.9},{p.e+.8,p.n-1.9}},1.05,white,Marking); }
    d.band({{137,-134},{170,-229}},.15,white,Marking); for (int i=0;i<13;++i) { const double t=i*7.4; d.band({{126+t*.33,-139-t*.94},{126.99+t*.33,-141.8-t*.94}},.15,white,Marking); }
    // The yard of Saint Basil's.
    d.area({{152,-93},{166,-86},{180,-86},{196,-91},{214,-104},{230,-128},{233,-150},{229,-163},{183,-177},{176,-172},{154,-110}},slabs,Slabs);
    d.area({{174,-112},{171,-109},{177,-100},{172,-92},{182,-89},{193,-93},{205,-101}},lawn,Grass); d.area({{201,-155},{210,-149},{219,-145},{224,-151},{204,-161}},lawn,Grass);
    d.band({{152,-93},{166,-86},{180,-86},{196,-91},{214,-104},{230,-128},{233,-150},{229,-163},{183,-177},{176,-172},{154,-110},{152,-93}},.36,kerb,KerbStone);
    d.tree(181,-91,.55f,3); d.tree(190,-96,.4f,0); d.tree(214,-150,.45f,0); d.tree(178,-105,.35f,2);

    // Blue spruces: in two rows under the wall, smaller ones before.
    for (const double off:{0.,1.}) { d.row({-117+off*5,79+off*4.5},{-39+off*4,11.5+off*4},5.6,.42f-.12f*float(off),2); d.row({12+off*3,-32+off*3},{80+off*3,-99+off*3},5.6,.42f-.12f*float(off),2); }
    // Limes on the lawn of the descent.
    for (int i=0;i<9;++i) d.tree(116+i*3.1+(i&1)*3,-160-i*8.2,.5f+.05f*float(i%3),0);

    // At night projectors on the roofs of GUM and of the Museum light the square.
    for (int i=0;i<7;++i) for (int j=0;j<3;++j) { const Spot p=at(-105+i*37,16+j*30); d.pool(p.e,p.n,42,215,j==1 ? 150 : 175); }
    for (const auto& p:{Spot{150,-60},{125,-105},{190,-60},{165,-90}}) d.pool(p.e,p.n,40,205,150);

    // Tall masts stand only at the edges: before Saint Basil's, along the descent and at the corner of Ilyinka.
    for (const auto& p:{Spot{148,-92},{147,-118},{157,-146},{166,-173},{175,-199},{184,-225},{122,-170},{133,-200},{170,-13},{205,-52},{238,-96}}) d.lamp(p.e,p.n);
}
}
