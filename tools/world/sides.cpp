// Which sides of the triangles of a model can be seen: rays from both sides of every triangle that find a way out. For sides.py.
//   sides RAYS [BOUNCES] < LIST      LIST: a file NAME.raw on every line: u32 corners, triangles, ground (0 or 1); float3 of every corner; three u32 of every triangle
// It writes NAME.seen: two bytes a triangle, how many of the rays from its front and from its back come out into the open. ground: the model stands on something, and a ray that goes
// down into it is not out. BOUNCES: a ray that meets a side which is itself seen counts too, so often: for rooms one looks into through a door.
#include <vector>
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <string>
#include <thread>
#include <atomic>
#include <iostream>
#include <numeric>
struct V{float x,y,z;}; static V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};} static V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};} static V operator*(V a,float k){return{a.x*k,a.y*k,a.z*k};}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;} static V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
struct N{V lo,hi;int a,n;};      // n>0 leaf at a; else children a,a+1
struct Mesh{std::vector<V>p;std::vector<uint32_t>t;std::vector<N>b;std::vector<int>o;
 void build(){int n=t.size()/3;o.resize(n);std::iota(o.begin(),o.end(),0);std::vector<V>c(n);for(int i=0;i<n;i++)c[i]=(p[t[3*i]]+p[t[3*i+1]]+p[t[3*i+2]])*(1/3.f);b.reserve(2*n);b.push_back({{},{},0,n});
  for(size_t i=0;i<b.size();i++){int a=b[i].a,m=b[i].n;V lo{1e30f,1e30f,1e30f},hi{-1e30f,-1e30f,-1e30f},cl=lo,ch=hi;auto g=[](V&l,V&h,V q){l={std::min(l.x,q.x),std::min(l.y,q.y),std::min(l.z,q.z)};h={std::max(h.x,q.x),std::max(h.y,q.y),std::max(h.z,q.z)};};
   for(int k=a;k<a+m;k++){for(int j=0;j<3;j++)g(lo,hi,p[t[3*o[k]+j]]);g(cl,ch,c[o[k]]);}b[i].lo=lo;b[i].hi=hi;if(m<=4)continue;V e=ch-cl;int ax=e.x>e.y&&e.x>e.z?0:e.y>e.z?1:2;auto key=[&](int q){return ax==0?c[q].x:ax==1?c[q].y:c[q].z;};int mid=a+m/2;std::nth_element(o.begin()+a,o.begin()+mid,o.begin()+a+m,[&](int x,int y){return key(x)<key(y);});int ch0=b.size();b.push_back({{},{},a,mid-a});b.push_back({{},{},mid,a+m-mid});b[i].a=ch0;b[i].n=0;}}
 // -1: out into the open; -2: into the ground; else 2*triangle + 1 if its back is hit
 int hit(V s,V d,int self,float eps,bool ground)const{float best=1e30f;int id=-1;V inv{1/d.x,1/d.y,1/d.z};int st[64],n=0;st[n++]=0;while(n){const N&q=b[st[--n]];float x0=(q.lo.x-s.x)*inv.x,x1=(q.hi.x-s.x)*inv.x,y0=(q.lo.y-s.y)*inv.y,y1=(q.hi.y-s.y)*inv.y,z0=(q.lo.z-s.z)*inv.z,z1=(q.hi.z-s.z)*inv.z;float a=std::max({std::min(x0,x1),std::min(y0,y1),std::min(z0,z1),0.f}),e=std::min({std::max(x0,x1),std::max(y0,y1),std::max(z0,z1),best});if(a>e*1.00001f)continue;if(!q.n){st[n++]=q.a;st[n++]=q.a+1;continue;}
   for(int k=q.a;k<q.a+q.n;k++){int i=o[k];if(i==self)continue;V A=p[t[3*i]],e1=p[t[3*i+1]]-A,e2=p[t[3*i+2]]-A,h=cross(d,e2);float det=dot(e1,h);if(std::fabs(det)<1e-20f)continue;float f=1/det;V r=s-A;float u=f*dot(r,h);if(u<-1e-4f||u>1.0001f)continue;V qv=cross(r,e1);float v=f*dot(d,qv);if(v<-1e-4f||u+v>1.0001f)continue;float tt=f*dot(e2,qv);if(tt>-eps&&tt<best){best=std::max(tt,0.f);id=2*i+(det<0);}}}
  if(id<0&&ground&&d.z<0){const N&q=b[0];float k=std::min(d.x>0?(q.hi.x-s.x)/d.x:d.x<0?(q.lo.x-s.x)/d.x:1e9f,d.y>0?(q.hi.y-s.y)/d.y:d.y<0?(q.lo.y-s.y)/d.y:1e9f);if(s.z+d.z*k<q.lo.z+.1f)return -2;}return id;}
};
int main(int c,char**v){int R=c>1?atoi(v[1]):48,B=c>2?atoi(v[2]):0;std::string f;while(std::getline(std::cin,f)){FILE*F=fopen(f.c_str(),"rb");uint32_t h[3];if(!F||fread(h,4,3,F)!=3)return 1;Mesh m;m.p.resize(h[0]);m.t.resize(h[1]*3);if(fread(m.p.data(),12,h[0],F)!=h[0]||fread(m.t.data(),12,h[1],F)!=h[1])return 1;fclose(F);if(!h[1])continue;m.build();V e=m.b[0].hi-m.b[0].lo;float eps=std::sqrt(dot(e,e))*2e-6f;const int T=h[1],S=2;
 std::vector<uint16_t>o(size_t(T)*2);std::vector<int>H(B?size_t(T)*2*R:0);std::atomic<int>at{0};std::vector<std::thread>w;for(int k=0;k<4;k++)w.emplace_back([&]{for(int i;(i=at.fetch_add(256))<T;)for(int j=i;j<std::min(i+256,T);j++)for(int side=1;side>1-S;side--){V A=m.p[m.t[3*j]],B0=m.p[m.t[3*j+1]],C=m.p[m.t[3*j+2]],n=cross(B0-A,C-A);float l=std::sqrt(dot(n,n));if(l<1e-30f)continue;n=n*((side?-1:1)/l);V x=std::fabs(n.x)<.7f?V{1,0,0}:V{0,1,0};V y=cross(n,x);y=y*(1/std::sqrt(dot(y,y)));x=cross(y,n);uint32_t r=(2*j+side+1)*2654435761u;for(int q=0;q<R;q++){auto rnd=[&]{r^=r<<13;r^=r>>17;r^=r<<5;return(r>>8)/16777216.f;};float u=rnd(),w0=rnd();if(u+w0>1){u=1-u;w0=1-w0;}u=.02f+.94f*u;w0=.02f+.94f*w0;V s0=A+(B0-A)*u+(C-A)*w0+n*(eps*2);float a=6.2831853f*rnd(),z=std::sqrt(rnd()*.98f+.01f),k0=std::sqrt(1-z*z);V d=x*(std::cos(a)*k0)+y*(std::sin(a)*k0)+n*z;int g=m.hit(s0,d,j,eps,h[2]);if(g==-1)o[2*j+side]++;if(B)H[size_t(2*j+side)*R+q]=g;}}});for(auto&t:w)t.join();
 for(int b=0;b<B;b++){auto was=o;for(size_t i=0;i<o.size();i++){int s=0;for(int q=0;q<R;q++){int g=H[i*R+q];s+=g==-1||(g>=0&&was[g]>=2);}o[i]=s;}}
 std::vector<uint8_t>out(2*T);for(int j=0;j<2*T;j++)out[j]=std::min<int>(o[j],255);F=fopen((f.substr(0,f.size()-4)+".seen").c_str(),"wb");fwrite(out.data(),1,2*T,F);fclose(F);}}
