// The Earth of the application for GENESIS.swift. With PIPE defined a program for serve.mjs: a line "h z x y" or "t theme z x y",
// the answer is a line with the size and the words, then the bytes.
#include "Shelf.h"
#include "shelf_c.h"
#include <cstdio>

// Never destroyed: the threads of the server still read them while the application closes.
namespace { auto& heights=*new genesis::relief::Shelf; auto& towns=*new genesis::towns::Shelf; }
int genesis_relief_open(const char* path) { return heights.open(path); }
int genesis_towns_open(const char* path) { return towns.open(path); }
void genesis_relief(int z,int x,int y,unsigned char* rgb,char* names) {
    const auto t=heights.tile(z,x,y); std::snprintf(names,64,"%s",genesis::relief::named(*t,z).c_str());
    for (std::size_t i=0;i<t->h.size();++i) { const long v=std::lround((double(t->h[i])+32768)*256); rgb[3*i]=static_cast<unsigned char>(v>>16); rgb[3*i+1]=static_cast<unsigned char>(v>>8); rgb[3*i+2]=static_cast<unsigned char>(v); }
}
int genesis_town(int theme,int z,int x,int y,unsigned char** bytes,long* size) {
    std::string o; const int kind=towns.tile(theme,z,x,y,o); *size=long(o.size()); *bytes=static_cast<unsigned char*>(std::malloc(o.size()+1)); std::memcpy(*bytes,o.data(),o.size()); return kind;
}
#ifdef PIPE
int main(int n,char** v) {
    if (n<3 || !genesis_relief_open(v[1])) { std::fprintf(stderr,"no heights\n"); return 1; }
    if (!genesis_towns_open(v[2])) std::fprintf(stderr,"no towns\n");
    char what; int k=0, z=0, x=0, y=0; static unsigned char rgb[196608]; char names[64];
    while (std::scanf(" %c",&what)==1) {
        if (what=='h') { if (std::scanf("%d %d %d",&z,&x,&y)!=3) break; genesis_relief(z,x,y,rgb,names); std::printf("%zu %s\n",sizeof rgb,names); std::fwrite(rgb,1,sizeof rgb,stdout); }
        else { if (std::scanf("%d %d %d %d",&k,&z,&x,&y)!=4) break; unsigned char* b; long s; const int kind=genesis_town(k,z,x,y,&b,&s); std::printf("%ld %d\n",s,kind); std::fwrite(b,1,std::size_t(s),stdout); std::free(b); }
        std::fflush(stdout);
    }
}
#endif
