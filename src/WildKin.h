#pragma once
// GENESIS, two ways a people that stands as we do may take after its forebears: those who lay in wait in shallow water, and those who lived in the crowns of trees.
// Which planet raises them, and why each trait is there; no engine and no pictures here. The bodies: WildBody.h.
//
// A frog lies in the water with nothing over it but its eyes, seizes what comes near and swallows it whole; an ape sits high in the rain, holds on with four hands and reads the faces
// of its kin. Of each trait it is said what it is good for, and how far it goes is reckoned from the planet, the lives of the forebears (Upright.h) and dice of its own, so that
// all the other peoples keep their numbers. Not every people of swimmers or climbers takes after them so far: the same water has more than one answer.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

namespace aiverse::genesis::wild {

/// Shares, 0..1 or of the usual, unless said otherwise.
struct Wild {
    double frog=0, ape=0;                                                                   // one of them, or none
    double domes=0, gape=0, flat=0, snout=0;                                                // how high the eyes stand over the skull; how far round the head the mouth runs, radians; how low the skull is; how far the face stands out
    double sac=0, glands=0, warts=0, drum=0, ridges=0, pads=0, pleats=0;                    // of a frog: the bag of the throat, swellings behind the eyes, knobs, the ear drum, folds along the back, discs at the fingertips, folds of the throat
    double brow=0, cheeks=0, crown=0, beard=0, bags=0, seams=0, fur=0;                      // of an ape: the ridge over the eyes, flat pads beside the face, the crest of the skull, hair of the chin, folds under the eyes, lines of the face, the coat
    double hair=1;                                                                          // length of the coat against the usual
    double crouch=0;                                                                        // how deep it stands with bent knees; 1: it sits on its heels
    double skin[3]{.3,.2,.15}, pattern=0, bars=0;                                           // of an ape the bare skin; how strong the patches of the back are; stripes across lips and legs
    bool spear=false;
    bool on() const { return frog>0 || ape>0; }
};

struct Luck { std::uint64_t x; double operator()(double a, double b) { x+=0x9e3779b97f4a7c15ull; std::uint64_t z=x; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return a+(b-a)*double((z^z>>31)>>11)*0x1p-53; } };

/// Shape: upright::Shape, reckoned to the end. rainMm, warmC, air: the planet's; air: density against the Earth's.
template<class Shape> void look(Shape& u, double rainMm, double warmC, double air) {
    const auto& l=u.life; if (!u.present || u.wings || l.fly>.99) return; Luck roll{u.seed^0x6f09a9eull}; const double which=roll(0,1);
    const auto unit=[](double v) { return std::clamp(v,0.,1.); }; const auto ramp=[](double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); };
    const bool frog=l.swim>.6 && l.swim>=l.climb && u.wet>.25 && u.cold<.75 && which<.60, ape=!frog && l.climb>.55 && l.climb>l.swim && u.heavy<.6 && which<(u.arms>1 ? .30 : .65); if (!frog && !ape) return;
    auto& w=u.wild; const auto drop=[&](std::initializer_list<const char*> all) { for (const char* t:all) std::erase_if(u.why,[&](const auto& k) { return k.trait==t; }); }; const auto say=[&](std::string a, std::string b) { u.why.push_back({std::move(a),std::move(b)}); };
    // What the head of another people carries has no place on these.
    u.lobes=u.ridge=u.skew=u.horns=u.curl=u.gills=u.hood=u.knobs=u.mane=u.trunk=u.fangs=u.black=u.deep=u.muzzle=u.plates=0; u.across=false; u.eyes=2; u.locks=u.pleats=0; u.nape=false; u.veil=u.bulb=u.lock=0; if (u.arms>1) { u.arms=1; drop({"Четыре руки"}); } u.tail=0; u.neck=0; u.strokes=u.stripe=u.eyeband=u.bib=u.bands=u.core=u.veins=u.saddle=0; u.spots=0;
    drop({"Мясистые косы вместо волос","Косы сначала растут вверх","Полосы на косах","Светлый рисунок на лице","Видны белки глаз","Складки кожи на щеках","Череп шире лица, с плоскими лопастями по бокам","Высокий плоский череп, как веер","Высокий тонкий гребень черепа","Одно ухо выше другого","Длинный затылок","Короткие рога","Два длинных рога","Перистые жабры за щеками","Капюшон из собственной кожи","Костяные бугры на темени","Грива","Хобот","Вытянутое лицо","Вторая пара глаз","Третий глаз на лбу","Хвост","Толстый короткий хвост","Длинная шея","Полосы на коже","Крупный нос","Зубы на виду","Широкие челюсти","Тяжёлые надбровья, глаза глубоко","Почти чёрная кожа","Кожа темнее обычного","Блестящий гладкий покров","Глаза почти исчезли","Светлая кожа","Влажная гладкая кожа","Узкие зрачки","Огромные тёмные глаза","Большие глаза","Подвижные уши","Длинные подвижные уши","Высокий череп","Худое жилистое тело","Глаза смотрят прямо вперёд","Поперечные зрачки и тяжёлые веки"});
    if (frog) {
        w.frog=1; drop({"Глаза высоко на голове","Короткая шерсть","Прямая спина","Ноздри закрываются"}); u.ear=0; u.ears=0; u.coat=0; u.nose=0; const double wait=unit(.35+.65*l.hunt+roll(-.25,.25)), damp=ramp(900,2400,rainMm), warm=ramp(6,28,warmC);
        w.domes=unit(roll(.0,1.)); w.gape=roll(.92,1.28)+.08*wait; w.flat=roll(.1,1.); w.snout=roll(.0,1.)*(.6+.4*wait); say("Глаза на буграх, выше темени","предки лежали в мелкой воде, и над водой оставались одни глаза"); say("Рот до ушей","добычу хватали целиком и глотали, не жуя");
        w.sac=unit(roll(.15,1.)*(.75+.25*damp)); if (w.sac>.45) say("Горловой мешок",air>1.6 ? "в плотном воздухе низкий голос уходит далеко за болото" : "голос слышен через всё болото, и надувать мешок легче, чем кричать"); w.pleats=1-.6*w.sac;
        w.warts=unit(roll(.0,1.)*(1.15-.55*damp)+.15*u.uv); w.glands=roll(0,1)<.55 ? roll(.4,1.) : 0; if (w.warts>.5) say("Кожа в буграх","бугры держат воду, когда лужи пересыхают"); else say("Мокрая гладкая кожа","кожей он дышит, пока она влажная"); if (w.glands>0) say("Валики за глазами","в них горький сок, и хищник его выплёвывает");
        w.drum=roll(.5,1.); w.ridges=roll(0,1)<.5 ? roll(.4,1.) : 0; w.pads=unit(.25+.9*l.climb+roll(-.2,.45)); if (w.pads>.6) say("Круглые подушечки на пальцах","ими держатся за мокрый тростник и скользкие стволы");
        w.crouch=roll(.42,.62); w.pattern=roll(.25,1.); w.bars=roll(0,1)<.6 ? roll(.3,.9) : 0; w.spear=true; say("Стоит на согнутых ногах","ноги прыгуна: длинные кости сложены, как пружина"); say("Копьё в руке","рыбу ждут у берега, не шевелясь, и бьют один раз"); (void)warm;
        // The body: a low one, all belly and thigh, the head on it without a neck.
        u.heightM*=roll(.80,.92)*(1-.05*u.belly); u.massKg*=.80; u.head=std::clamp(roll(.205,.245),.098,.250); u.hip=roll(.425,.465); u.arm=roll(.44,.50); u.thick=std::clamp(u.thick*1.10,.050,.074); u.shoulder=roll(.84,.98); u.pelvis=roll(1.02,1.22); u.throat=roll(1.65,2.35); u.belly=std::max(u.belly,roll(.35,.95)); u.stoop=roll(.35,.75); u.toe=1.45; u.web=1; u.hand=roll(1.22,1.42); u.foot=roll(1.45,1.65); u.fingers=4;
        u.face=roll(.86,1.14); u.jaw=1; u.chin=.3; u.brow=0; u.dome=.2; u.back=0; u.eye=roll(.074,.112); u.deep=.85; u.eyeX=roll(.190,.250); u.eyeY=.125+.115*w.domes-.03*w.flat; u.aside=roll(.30,.90); u.lid=roll(.44,.64)-.12*wait; u.stern=roll(-.15,.45)+.45*l.hunt; u.pupil=l.night>.6 ? 3 : 2; u.mouth=.30; u.low=roll(-.215,-.170); u.smile=roll(.35,1.15); u.lips=roll(.4,.9); u.folds=roll(.3,.9); u.gloss=1; u.pale=.9; u.dark=std::clamp(u.dark+roll(-.25,.25),0.,1.);
        say(u.pupil==2 ? "Поперечные зрачки" : "Узкие зрачки",u.pupil==2 ? "видят весь берег разом, не поворачивая головы" : "ночью раскрываются во весь глаз, а днём прячут его от света"); return; }
    w.ape=1; drop({"Прямая спина","Большие глаза смотрят вперёд"}); const double rain=ramp(900,2400,rainMm), cool=ramp(24,4,warmC);
    w.snout=roll(.10,1.); w.brow=unit(roll(.05,1.)+.25*u.uv); w.crown=roll(0,1)<.4 ? roll(.4,1.) : 0; w.cheeks=roll(0,1)<.35 ? roll(.4,1.) : 0; w.beard=roll(0,1)<.5 ? roll(.35,1.) : 0; w.bags=roll(.3,1.); w.seams=roll(.45,1.); w.fur=1; w.hair=roll(.7,1.3)*(.75+.35*rain+.45*cool);
    say("Голое лицо в морщинах","в листве плохо слышно, и сородичи говорят лицом"); say("Глаза рядом и смотрят вперёд","прыжок с ветки на ветку требует точно видеть расстояние"); say("Шерсть на теле",cool>.5 ? "она держит тепло и под дождём" : "по ней стекает дождь"); if (w.brow>.6) say("Козырёк над глазами",u.uv>.35 ? "прикрывает глаза от солнца над кронами" : "отводит дождь от глаз"); if (w.snout>.6) say("Тяжёлые челюсти","твёрдые плоды и орехи раскусывают сами"); if (w.crown>0) say("Гребень на темени","к нему крепятся мышцы челюстей"); if (w.cheeks>0) say("Плоские щёки-валики","по ним издали узнают взрослого");
    say("Длинные руки, а стопа хватает","предки держались за ветки всеми четырьмя"); say("Отдыхает на корточках","так сидели на ветке, и руки оставались свободны"); w.crouch=1; w.pattern=roll(0,1);
    u.heightM*=roll(.84,.98); u.massKg*=roll(.90,1.10); u.head=std::clamp(roll(.158,.186),.098,.250); u.hip=roll(.425,.465); u.arm=roll(.50,.56); u.thick=std::clamp(u.thick*roll(.95,1.10),.044,.070); u.shoulder=roll(1.05,1.24); u.pelvis=roll(.88,1.); u.throat=roll(1.20,1.60); u.belly=std::max(u.belly,roll(0,.35)); u.stoop=roll(.45,.9); u.toe=roll(1.8,2.3); u.web=0; u.hand=roll(1.22,1.42); u.foot=roll(1.15,1.32); u.fingers=roll(0,1)<.75 ? 5 : 4;
    u.face=roll(.92,1.08); u.jaw=1; u.chin=.2; u.dome=roll(-.6,.6); u.back=roll(0,.25); u.eye=roll(.064,.088)+.018*l.night; u.eyeX=roll(.122,.150)+.35*(u.eye-.075); u.eyeY=roll(-.02,.04); u.aside=roll(.10,.24); u.lid=roll(.24,.44); u.stern=roll(-.45,.15)+.25*l.hunt; u.pupil=l.night>.6 || roll(0,1)<.3 ? 0 : 4; if (u.pupil) say("Видны белки глаз","работают вместе и молча: по глазам видно, куда смотрит другой"); u.mouth=roll(.135,.190); u.low=roll(-.300,-.262); u.smile=roll(-.5,1.6); u.lips=roll(.35,.9); u.folds=w.seams; u.nose=0; u.broad=roll(.75,1.45); u.coat=1; u.gloss=0; u.ear=2; u.ears=roll(.20,.44); u.point=.5;
}

} // namespace aiverse::genesis::wild
