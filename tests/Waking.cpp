// When a beast is awake (senses::wakes()), against 122 beasts of the Earth. What each eats, how it moves and where it lives is written down from memory, one line a beast; all the rest
// (head, speed, who hunts it) follows from its weight by one rule for all, and how much colder the night is from how warm and how wooded its home is (Daily.h). The first 80 set the prices; the other 42 were written down before the last change of the model and looked at once.
//   way: g ground, c climbs, s climbs slowly, f flies, l flies slowly; food: G grass, L leaves, F fruit, S seeds and insects, I ants and worms, a number: prey of so many kilograms
//   blood: w warm, c cold, m cold and moist; top: nobody hunts it; hours: N by night, D by day, C both or at dusk
#include "../src/Daily.h"
#include "../src/Senses.h"
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
using namespace aiverse::genesis::senses;
static int failed=0;
#define CHECK(x) do { if (!(x)) { std::printf("line %d: %s\n",__LINE__,#x); ++failed; } } while (0)
struct Beast { const char* name; double kg; char way; const char* food; double C, trees; char blood; bool top; char hours; };

static double dark(const Beast& b) {
    Site s; s.C=b.C; s.trees=b.trees; { aiverse::genesis::daily::Place p; p.meanC=b.C; p.latDeg=std::clamp((28-b.C)*2.2,0.,65.); p.rainMm=200+1800*b.trees; p.cloud=.3+.4*b.trees; s.swing=aiverse::genesis::daily::swing(p).air; } Life l; const std::string food=b.food; const bool prey=std::isdigit(food[0]) || food[0]=='.'; const char f=food[0];
    l.kg=b.kg; l.flies=b.way=='f' || b.way=='l'; l.climbs=b.way=='c'; l.head=(l.flies ? .075 : .08)*std::pow(b.kg,.29); l.warm=b.blood=='w'; l.moist=b.blood=='m'; l.speed=(b.way=='s' ? .5 : b.way=='l' ? 5 : b.way=='f' ? 11*std::pow(b.kg,.08) : std::min(16.,6*std::pow(b.kg,.2)))*(l.warm ? 1 : .4);
    l.hunts=prey; l.grazes=f=='G' && b.kg>5; l.foodKg=prey ? std::atof(b.food) : f=='G' ? .3 : f=='L' ? .5 : f=='F' ? .05 : f=='S' ? .0003 : .002; l.search=prey ? 1 : f=='G' ? .15 : f=='L' ? .25 : f=='S' ? .7 : .6; l.clear=l.flies && f=='S';
    if (!b.top) { l.foeKg=std::clamp(b.kg*12,.3,150.); l.foeSpeed=12; } l.apart=100; l.coat=!l.flies; return wakes(s,l).dark; }

struct Told { int right=0, of=0, sure=0, surely=0; double ranked=0; };
/// right: night or day, of those that keep to one; ranked: how often one of the night is put over one of the day; surely right of the sure: where it says two thirds or more for one half, those that keep to none count as wrong.
static Told tell(const std::vector<Beast>& all) {
    Told o; std::vector<double> d; for (const auto& b:all) d.push_back(dark(b)); double over=0, pairs=0;
    for (std::size_t i=0;i<all.size();++i) { const char t=all[i].hours; if (t!='C') { ++o.of; o.right+=(d[i]>.5)==(t=='N'); } if (std::fabs(d[i]-.5)>1/6.) { ++o.sure; o.surely+=t==(d[i]>.5 ? 'N' : 'D'); } if (t=='N') for (std::size_t j=0;j<all.size();++j) if (all[j].hours=='D') { over+=d[i]>d[j] ? 1 : d[i]==d[j] ? .5 : 0; ++pairs; } }
    o.ranked=over/pairs; return o; }

int main() {
    const std::vector<Beast> set{
        {"woodmouse",.02,'g',"S",12,.5,'w',0,'N'}, {"rat",.3,'g',"S",15,.2,'w',0,'N'}, {"groundsquirrel",.4,'g',"G",15,.02,'w',0,'D'}, {"hare",3.5,'g',"G",10,.05,'w',0,'N'}, {"rabbit",1.8,'g',"G",12,.1,'w',0,'C'},
        {"prairiedog",1,'g',"G",15,.02,'w',0,'D'}, {"hedgehog",.8,'g',"I",13,.4,'w',0,'N'}, {"shrew",.008,'g',"S",12,.5,'w',0,'C'}, {"jerboa",.06,'g',"S",25,.01,'w',0,'N'}, {"porcupine",12,'g',"L",24,.3,'w',0,'N'},
        {"badger",11,'g',"I",11,.5,'w',0,'N'}, {"fox",6,'g',".03",10,.3,'w',0,'N'}, {"wolf",40,'g',"60",4,.4,'w',1,'C'}, {"lion",170,'g',"150",24,.1,'w',1,'N'}, {"leopard",50,'g',"30",24,.5,'w',1,'N'},
        {"cheetah",45,'g',"30",25,.05,'w',0,'D'}, {"wildcat",5,'g',".03",13,.5,'w',0,'N'}, {"hyena",60,'g',"60",24,.1,'w',0,'N'}, {"meerkat",.7,'g',"I",24,.02,'w',0,'D'}, {"dwarfmongoose",.3,'g',"I",25,.1,'w',0,'D'},
        {"polecat",1,'g',".05",10,.4,'w',0,'N'}, {"weasel",.1,'g',".02",10,.3,'w',0,'C'}, {"bear",180,'g',"F",6,.6,'w',1,'C'}, {"reddeer",150,'g',"G",8,.5,'w',0,'C'}, {"roedeer",25,'g',"L",10,.5,'w',0,'C'},
        {"horse",400,'g',"G",12,.02,'w',0,'C'}, {"zebra",300,'g',"G",24,.05,'w',0,'C'}, {"cow",600,'g',"G",14,.1,'w',0,'D'}, {"bison",700,'g',"G",6,.05,'w',1,'C'}, {"sheep",50,'g',"G",10,.05,'w',0,'D'},
        {"ibex",70,'g',"G",4,.05,'w',0,'D'}, {"gazelle",22,'g',"G",25,.05,'w',0,'C'}, {"wildebeest",200,'g',"G",24,.05,'w',0,'C'}, {"giraffe",900,'g',"L",25,.1,'w',0,'C'}, {"elephant",4000,'g',"L",25,.2,'w',1,'C'},
        {"hippo",1500,'g',"G",26,.1,'w',1,'N'}, {"rhino",1200,'g',"L",25,.2,'w',1,'C'}, {"warthog",70,'g',"G",25,.1,'w',0,'D'}, {"boar",90,'g',"I",12,.6,'w',0,'N'}, {"tapir",220,'g',"L",26,.9,'w',0,'N'},
        {"camel",500,'g',"L",26,.01,'w',0,'D'}, {"kangaroo",50,'g',"G",22,.1,'w',0,'N'}, {"wombat",27,'g',"G",13,.4,'w',0,'N'}, {"armadillo",5,'g',"I",22,.4,'w',0,'N'}, {"aardvark",55,'g',"I",25,.1,'w',0,'N'},
        {"squirrel",.5,'c',"S",11,.8,'w',0,'D'}, {"macaque",7,'c',"F",25,.8,'w',0,'D'}, {"chimpanzee",45,'c',"F",25,.9,'w',0,'D'}, {"baboon",20,'c',"F",24,.1,'w',0,'D'}, {"loris",1,'s',"S",26,.9,'w',0,'N'},
        {"galago",.2,'c',"S",24,.6,'w',0,'N'}, {"possum",3,'s',"L",16,.8,'w',0,'N'}, {"dormouse",.1,'c',"S",12,.8,'w',0,'N'}, {"marten",1.3,'c',".03",9,.8,'w',0,'N'}, {"howler",7,'c',"L",26,.9,'w',0,'D'},
        {"treeshrew",.15,'c',"S",26,.9,'w',0,'D'}, {"sloth",4,'s',"L",26,.9,'w',0,'C'}, {"pigeon",.35,'f',"S",12,.1,'w',0,'D'}, {"sparrow",.03,'f',"S",12,.2,'w',0,'D'}, {"eagle",4,'f',"2",8,.05,'w',1,'D'},
        {"kestrel",.2,'f',".02",12,.05,'w',0,'D'}, {"swallow",.02,'f',"S",15,.05,'w',0,'D'}, {"owl",.5,'l',".03",11,.6,'w',0,'N'}, {"nightjar",.08,'l',"S",15,.3,'w',0,'N'}, {"bat",.008,'l',"S",13,.5,'w',0,'N'},
        {"fruitbat",.8,'l',"F",26,.7,'w',0,'N'}, {"crow",.5,'f',"S",11,.2,'w',0,'D'}, {"heron",1.5,'l',".05",13,.1,'w',0,'C'}, {"parrot",.4,'f',"F",26,.8,'w',0,'D'}, {"hen",1,'g',"S",25,.8,'w',0,'D'},
        {"ostrich",100,'g',"L",26,.02,'w',0,'D'}, {"lizard",.02,'g',"S",18,.1,'c',0,'D'}, {"gecko",.04,'g',"S",27,.2,'c',0,'N'}, {"iguana",3,'c',"L",27,.6,'c',0,'D'}, {"tortoise",10,'g',"L",20,.05,'c',0,'D'},
        {"viper",.15,'g',".02",14,.2,'c',0,'D'}, {"frog",.03,'g',"S",13,.3,'m',0,'N'}, {"toad",.1,'g',"S",13,.4,'m',0,'N'}, {"crocodile",200,'g',"10",27,.1,'c',1,'N'}, {"komodo",70,'g',"30",28,.2,'c',1,'D'}};
    const std::vector<Beast> unseen{
        {"goldenhamster",.11,'g',"S",18,.02,'w',0,'N'}, {"gerbil",.06,'g',"S",24,.02,'w',0,'N'}, {"marmot",4,'g',"G",6,.05,'w',0,'D'}, {"capybara",50,'g',"G",25,.4,'w',0,'C'}, {"paca",8,'g',"F",26,.9,'w',0,'N'},
        {"agouti",3,'g',"F",26,.9,'w',0,'D'}, {"guineapig",.7,'g',"G",16,.1,'w',0,'C'}, {"chinchilla",.5,'g',"G",8,.02,'w',0,'N'}, {"beaver",20,'g',"L",6,.7,'w',0,'N'}, {"flyingsquirrel",.1,'s',"S",10,.9,'w',0,'N'},
        {"raccoon",7,'g',"F",14,.7,'w',0,'N'}, {"skunk",2,'g',"I",14,.4,'w',0,'N'}, {"coati",4,'g',"I",25,.8,'w',0,'D'}, {"jaguar",80,'g',"20",26,.9,'w',1,'C'}, {"tiger",180,'g',"80",20,.7,'w',1,'N'},
        {"lynx",20,'g',"3.5",3,.8,'w',0,'N'}, {"jackal",9,'g',".1",24,.1,'w',0,'C'}, {"aardwolf",9,'g',"I",23,.05,'w',0,'N'}, {"pangolin",8,'g',"I",25,.6,'w',0,'N'}, {"anteater",35,'g',"I",25,.2,'w',0,'C'},
        {"kudu",200,'g',"L",23,.4,'w',0,'C'}, {"moose",400,'g',"L",3,.8,'w',0,'C'}, {"muskox",300,'g',"G",-8,.01,'w',0,'C'}, {"muntjac",15,'g',"L",24,.8,'w',0,'C'}, {"tarsier",.12,'s',".005",26,.9,'w',0,'N'},
        {"ayeaye",2.5,'s',"I",25,.9,'w',0,'N'}, {"gibbon",6,'c',"F",26,.95,'w',0,'D'}, {"marmoset",.3,'c',"F",25,.8,'w',0,'D'}, {"gorilla",140,'g',"L",22,.9,'w',0,'D'}, {"gerenuk",40,'g',"L",27,.1,'w',0,'D'},
        {"barnowl",.35,'l',".02",14,.2,'w',0,'N'}, {"hawk",1,'f',".3",12,.3,'w',0,'D'}, {"tit",.012,'f',"S",9,.8,'w',0,'D'}, {"hummingbird",.005,'f',"F",22,.6,'w',0,'D'}, {"kiwi",2.3,'g',"I",12,.8,'w',0,'N'},
        {"gull",1,'f',"S",12,.01,'w',0,'D'}, {"turkey",6,'g',"S",14,.5,'w',0,'D'}, {"monitor",5,'g',".3",27,.2,'c',0,'D'}, {"python",40,'g',"5",27,.5,'c',1,'N'}, {"salamander",.02,'g',"S",10,.8,'m',0,'N'},
        {"turtlebox",.5,'g',"F",18,.7,'c',0,'D'}, {"rattlesnake",1,'g',".1",27,.05,'c',0,'N'}};
    const auto a=tell(set), b=tell(unseen); for (const auto& [n,t]:{std::pair{"set by",a},std::pair{"unseen",b}}) std::printf("%s: night or day right %d of %d, a night one over a day one %.2f; where it is sure %d of %d\n",n,t.right,t.of,t.ranked,t.surely,t.sure);
    CHECK(a.ranked>.70 && b.ranked>.70); CHECK(b.right>=.65*b.of && b.surely>=.7*b.sure);
    std::printf("waking: %d faults\n",failed); return failed!=0;
}
