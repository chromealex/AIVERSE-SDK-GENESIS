// Stills of the stuffs of a street alone (Pave.h) on a headless GLES 3 context, nothing of the engine: a plane under the eye.
//   genesis_pave_check OUT.ppm STUFF METRES PITCH [WET] [WIDTH HEIGHT]      STUFF 1..8 as Pave::Stuff, METRES from the eye to the plane
// Prints the time of a frame, so what one more grain costs is seen.
#include "Pave.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

static bool context() {
    const EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY); EGLint n=0; EGLConfig c{};
    if (d==EGL_NO_DISPLAY || !eglInitialize(d,nullptr,nullptr) || !eglBindAPI(EGL_OPENGL_ES_API)) return false;
    const EGLint want[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_NONE};
    if (!eglChooseConfig(d,want,&c,1,&n) || n!=1) return false;
    const EGLint size[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE}, version[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    const auto s=eglCreatePbufferSurface(d,c,size); const auto x=eglCreateContext(d,c,EGL_NO_CONTEXT,version);
    return s!=EGL_NO_SURFACE && x!=EGL_NO_CONTEXT && eglMakeCurrent(d,s,s,x);
}
static const char* kView=R"(
uniform vec4 uEye; uniform vec3 uSize; out vec4 o;
void main(){ vec2 s=(gl_FragCoord.xy*2.-uSize.xy)/uSize.y*.364; float c=cos(uEye.z),k=sin(uEye.z); vec3 d=normalize(vec3(s.x,c+s.y*k,-k+s.y*c)); float t=uEye.y/max(-d.z,1e-3); vec2 p=vec2(3.137,2.718)+d.xy*t; float px=t*.728/uSize.y/sqrt(max(-d.z,.1));
  int stuff=int(uEye.x+.5); vec3 alb=stuff==1?vec3(.085,.083,.080):stuff==2?vec3(.27,.26,.24):stuff==3?vec3(.25,.24,.225):stuff==4?vec3(.36,.34,.31):stuff==5?vec3(.62,.61,.58):stuff==6?vec3(.09):stuff==7?vec3(.27,.105,.060):vec3(.60,.50,.33);
  vec3 n=vec3(0,0,1),v=-d,l=normalize(vec3(-.62,.35,.62)); float rough=.9,sky=1.,lit=1.; paveMacro(stuff,p,ivec2(5,9),px,v,l,uSize.z,alb,n,rough,sky,lit);
  vec3 h=normalize(v+l); float nl=max(dot(n,l),0.),a2=pow(rough,4.),nh=max(dot(n,h),0.),q=nh*nh*(a2-1.)+1.,f=.04+.96*pow(1.-max(dot(h,v),0.),5.),fv=.04+.96*pow(1.-max(dot(n,v),0.),5.);
  vec3 c3=alb*(vec3(3.,2.85,2.6)*nl*lit+vec3(.42,.55,.8)*sky)+vec3(3.,2.85,2.6)*nl*lit*f*a2/(q*q*4.*max(nl,.1)+1e-5)+vec3(.55,.7,.95)*fv*(1.-rough)*sky; c3*=.5;
  c3=(c3*(2.51*c3+.03))/(c3*(2.43*c3+.59)+.14); o=vec4(pow(clamp(c3,0.,1.),vec3(1./2.2)),1.); }
)";
int main(int argc,char** argv) {
    if (argc<5) { std::fprintf(stderr,"genesis_pave_check OUT.ppm STUFF METRES PITCH [WET] [WIDTH HEIGHT]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    const int width=argc>7 ? std::atoi(argv[6]) : 800, height=argc>7 ? std::atoi(argv[7]) : 500; const float wet=argc>5 ? float(std::atof(argv[5])) : 0;
    const std::string head="#version 300 es\nprecision highp float; precision highp int;\n#define MC_STEPS 4\n", f=head+genesis::world::kGrainGlsl+genesis::world::kPaveGlsl+kView;
    const char* v="#version 300 es\nvoid main(){ gl_Position=vec4(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.,0.,1.); }\n"; const char* fs=f.c_str();
    const GLuint prog=glCreateProgram(); bool good=true;
    for (const auto& [kind,text] : {std::pair{GL_VERTEX_SHADER,v},std::pair{GL_FRAGMENT_SHADER,fs}}) { const GLuint s=glCreateShader(kind); glShaderSource(s,1,&text,nullptr); glCompileShader(s); GLint ok=0; glGetShaderiv(s,GL_COMPILE_STATUS,&ok); if (!ok) { char log[4000]; glGetShaderInfoLog(s,sizeof log,nullptr,log); std::fprintf(stderr,"%s\n",log); good=false; } glAttachShader(prog,s); }
    glLinkProgram(prog); GLint ok=0; glGetProgramiv(prog,GL_LINK_STATUS,&ok); if (!ok || !good) return 1;
    GLuint t=0, b=0; glGenTextures(1,&t); glBindTexture(GL_TEXTURE_2D,t); glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,width,height); glGenFramebuffers(1,&b); glBindFramebuffer(GL_FRAMEBUFFER,b); glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);
    glViewport(0,0,width,height); glUseProgram(prog); glUniform4f(glGetUniformLocation(prog,"uEye"),float(std::atof(argv[2])),float(std::atof(argv[3])),float(std::atof(argv[4])*3.14159265/180),0); glUniform3f(glGetUniformLocation(prog,"uSize"),float(width),float(height),wet);
    std::vector<unsigned char> px(std::size_t(width)*std::size_t(height)*4); const auto from=std::chrono::steady_clock::now(); glDrawArrays(GL_TRIANGLES,0,3); glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
    const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-from).count();
    std::FILE* out=std::fopen(argv[1],"wb"); if (!out) return 1; std::fprintf(out,"P6 %d %d 255\n",width,height); for (int y=height-1;y>=0;--y) for (int x=0;x<width;++x) std::fwrite(&px[(std::size_t(y)*std::size_t(width)+std::size_t(x))*4],1,3,out); std::fclose(out);
    double mean=0; for (std::size_t i=0;i<px.size();i+=4) mean+=px[i]; std::printf("stuff %s: %.0f ms, mean red %.0f\n",argv[2],ms,mean/(px.size()/4)); return glGetError()==GL_NO_ERROR ? 0 : 1;
}
