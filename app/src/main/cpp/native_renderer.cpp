#include <jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <algorithm>
#include <string>

namespace {
GLuint program = 0;
GLuint vao = 0;
GLint timeLocation = -1;
GLint resolutionLocation = -1;
GLint inputLocation = -1;
float elapsed = 0.0f;
float moveX = 0.0f, moveY = 0.0f, lookX = 0.0f, lookY = 0.0f;

constexpr const char* kVertexShader = R"(
#version 300 es
precision highp float;
out vec2 uv;
const vec2 positions[3] = vec2[3](vec2(-1.0,-1.0), vec2(3.0,-1.0), vec2(-1.0,3.0));
void main() { vec2 p=positions[gl_VertexID]; uv=p*0.5+0.5; gl_Position=vec4(p,0.0,1.0); }
)";

constexpr const char* kFragmentShader = R"(
#version 300 es
precision highp float;
in vec2 uv;
out vec4 fragColor;
uniform float uTime;
uniform vec2 uResolution;
uniform vec4 uInput;
float hash(vec2 p) { return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453); }
void main() {
    vec2 p=uv;
    float horizon=0.43 + uInput.y*0.015 + uInput.w*0.01;
    vec3 ceiling=vec3(0.115,0.095,0.09);
    vec3 wall=vec3(0.19,0.155,0.13);
    vec3 floorColor=vec3(0.075,0.062,0.055);
    vec3 color=mix(floorColor,wall,smoothstep(horizon-0.02,horizon+0.02,p.y));
    color=mix(color,ceiling,smoothstep(0.78,0.92,p.y));
    float lamp=exp(-length((p-vec2(0.52,0.78))*vec2(1.0,1.6))*8.0);
    color+=vec3(0.32,0.22,0.12)*lamp;
    float vignette=smoothstep(1.15,0.18,length((p-0.5)*vec2(1.0,0.78)));
    float grain=(hash(floor(p*uResolution*0.7)+floor(uTime*18.0))-0.5)*0.018;
    float scan=0.992+0.008*sin(p.y*uResolution.y*1.35);
    float lookShift=(uInput.z*0.006);
    color.r+=lookShift;
    color.b-=lookShift;
    color=(color+grain)*vignette*scan;
    fragColor=vec4(color,1.0);
}
)";

GLuint compileShader(GLenum type,const char* source) {
    GLuint shader=glCreateShader(type); glShaderSource(shader,1,&source,nullptr); glCompileShader(shader);
    GLint ok=GL_FALSE; glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if(ok!=GL_TRUE){ GLint n=0; glGetShaderiv(shader,GL_INFO_LOG_LENGTH,&n); std::string log(static_cast<size_t>(std::max(n,1)),'\0'); glGetShaderInfoLog(shader,n,nullptr,log.data()); __android_log_print(ANDROID_LOG_ERROR,"0333","Shader: %s",log.c_str()); glDeleteShader(shader); return 0; }
    return shader;
}
void createPipeline() {
    GLuint vs=compileShader(GL_VERTEX_SHADER,kVertexShader), fs=compileShader(GL_FRAGMENT_SHADER,kFragmentShader);
    if(!vs||!fs) return;
    program=glCreateProgram(); glAttachShader(program,vs); glAttachShader(program,fs); glLinkProgram(program); glDeleteShader(vs); glDeleteShader(fs);
    GLint ok=GL_FALSE; glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if(ok!=GL_TRUE){ glDeleteProgram(program); program=0; return; }
    timeLocation=glGetUniformLocation(program,"uTime");
    resolutionLocation=glGetUniformLocation(program,"uResolution");
    inputLocation=glGetUniformLocation(program,"uInput");
    glGenVertexArrays(1,&vao);
}
}

extern "C" JNIEXPORT void JNICALL Java_com_desttry_game_MainActivity_nativeSurfaceCreated(JNIEnv*,jclass) {
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); createPipeline();
}
extern "C" JNIEXPORT void JNICALL Java_com_desttry_game_MainActivity_nativeSurfaceChanged(JNIEnv*,jclass,jint w,jint h) { glViewport(0,0,w,h); }
extern "C" JNIEXPORT void JNICALL Java_com_desttry_game_MainActivity_nativeRenderFrame(JNIEnv*,jclass) {
    if(!program){ glClearColor(0.025f,0.035f,0.055f,1); glClear(GL_COLOR_BUFFER_BIT); return; }
    elapsed+=1.0f/60.0f; glUseProgram(program);
    glUniform1f(timeLocation,elapsed);
    GLint vp[4]={0,0,1,1}; glGetIntegerv(GL_VIEWPORT,vp);
    glUniform2f(resolutionLocation,static_cast<float>(vp[2]),static_cast<float>(vp[3]));
    glUniform4f(inputLocation,moveX,moveY,lookX,lookY);
    glBindVertexArray(vao); glDrawArrays(GL_TRIANGLES,0,3);
}
extern "C" JNIEXPORT void JNICALL Java_com_desttry_game_MainActivity_nativeSetPlayerInput(JNIEnv*,jclass,jfloat x,jfloat y,jfloat lx,jfloat ly) {
    moveX=std::clamp(x,-1.0f,1.0f); moveY=std::clamp(y,-1.0f,1.0f);
    lookX=std::clamp(lx,-1.0f,1.0f); lookY=std::clamp(ly,-1.0f,1.0f);
}
