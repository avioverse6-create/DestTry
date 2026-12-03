#include <jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <mutex>
#include <time.h>
#include <vector>

namespace {
GLuint program = 0, vao = 0, vbo = 0;
GLint mvpLocation = -1, modelLocation = -1, colorLocation = -1, hallLightLocation = -1, flashlightLocation = -1, cameraPositionLocation = -1, cameraForwardLocation = -1, blackoutLocation = -1, tvGlowLocation = -1;
float moveX = 0.0f, moveY = 0.0f;
float cameraX = 0.0f, cameraY = 1.58f, cameraZ = 3.2f;
float yaw = 0.0f, pitch = 0.0f;
float lastFrame = 0.0f;
std::mutex stateMutex;
bool hallwayLightOn = false;
bool kitchenTapOn = false;
bool observerVisible = false;
bool drawerOpen = false;
bool equipmentCollected = false;
bool flashlightOn = false;
bool blackoutMode = false;
bool televisionOn = false;
bool medicationUsed = false;
bool powerRestored = false;
bool redCactusAwake = false;
bool redCactusDead = false;
float redCactusX = 0.0f, redCactusZ = -8.0f, redCactusClock = 0.0f, redCactusTeleportClock = 0.0f;
int redCactusTarget = 0;
bool redCactusRelocated = false;
std::array<int,12> redCactusParts{-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
int televisionScreenIndex = -1;
int electricalPanelIndex = -1;
int breakerHandleIndex = -1;
std::array<int,6> tvCatIndices{-1,-1,-1,-1,-1,-1};
int kitchenWaterIndex = -1;
std::array<int,7> observerPartIndices{-1,-1,-1,-1,-1,-1,-1};
int hallwayLampIndex = -1;
int hallwaySwitchIndex = -1;
int bedroomDoorClosedIndex = -1;
int bedroomDoorHandleIndex = -1;
int drawerFaceIndex = -1;
std::array<int,5> equipmentIndices{-1,-1,-1,-1,-1};

struct Vec3 { float x,y,z; };
using Mat4 = std::array<float,16>;

constexpr const char* kVertexShader = R"(
#version 300 es
layout(location=0) in vec3 aPosition;
layout(location=1) in vec3 aNormal;
uniform mat4 uMVP;
uniform mat4 uModel;
out vec3 vNormal;
out vec3 vWorldPosition;
void main(){ vec4 world=uModel*vec4(aPosition,1.0); gl_Position=uMVP*world; vNormal=mat3(uModel)*aNormal; vWorldPosition=world.xyz; }
)";
constexpr const char* kFragmentShader = R"(
#version 300 es
precision highp float;
in vec3 vNormal;
in vec3 vWorldPosition;
uniform vec4 uColor;
uniform float uHallLightOn;
uniform float uFlashlightOn;
uniform vec3 uCameraPosition;
uniform vec3 uCameraForward;
uniform float uBlackout;
uniform float uTvOn;
out vec4 fragColor;
void main(){
 vec3 n=normalize(vNormal);
 vec3 lightDir=normalize(vec3(-0.35,0.82,0.48));
 float diffuse=max(dot(n,lightDir),0.0);
 float ambient=mix(0.16,0.018,uBlackout);
 float light=ambient+diffuse*mix(0.30,0.045,uBlackout);
 float distanceToLamp=length(vWorldPosition-vec3(0.0,2.85,-7.0));
 float hallGlow=uHallLightOn*max(0.0,1.0-distanceToLamp/5.5)*0.55;
 vec3 toSurface=vWorldPosition-uCameraPosition;
 float flashlightDistance=length(toSurface);
 float cone= smoothstep(0.78,0.94,dot(normalize(uCameraForward),normalize(toSurface)));
 float flashlightFalloff=max(0.0,1.0-flashlightDistance/10.0);
 float flashlightDiffuse=max(dot(n,-normalize(toSurface)),0.0);
 float flashlight= uFlashlightOn*cone*flashlightFalloff*flashlightDiffuse*3.8;
 float tvDistance=length(vWorldPosition-vec3(-2.7,1.25,-3.18));
 float tvGlow=uTvOn*max(0.0,1.0-tvDistance/4.5)*0.72;
 fragColor=vec4(uColor.rgb*(light+hallGlow+flashlight+tvGlow),uColor.a);
}
)";

GLuint compileShader(GLenum type,const char* source){
 GLuint s=glCreateShader(type); glShaderSource(s,1,&source,nullptr); glCompileShader(s);
 GLint ok=GL_FALSE; glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
 if(ok!=GL_TRUE){ GLint n=0; glGetShaderiv(s,GL_INFO_LOG_LENGTH,&n); std::vector<char> log(static_cast<size_t>(std::max(n,1))); glGetShaderInfoLog(s,n,nullptr,log.data()); __android_log_print(ANDROID_LOG_ERROR,"0333","Shader: %s",log.data()); glDeleteShader(s); return 0; }
 return s;
}
Mat4 multiply(const Mat4&a,const Mat4&b){
 Mat4 r{};
 for(int c=0;c<4;c++) for(int row=0;row<4;row++)
  for(int k=0;k<4;k++) r[c*4+row]+=a[k*4+row]*b[c*4+k];
 return r;
}
Mat4 perspective(float fovy,float aspect,float nearZ,float farZ){
 Mat4 m{}; float f=1.0f/std::tan(fovy*0.5f);
 m[0]=f/aspect; m[5]=f; m[10]=(farZ+nearZ)/(nearZ-farZ); m[11]=-1.0f;
 m[14]=(2.0f*farZ*nearZ)/(nearZ-farZ); return m;
}
Mat4 viewMatrix(){
 Vec3 forward{std::sin(yaw)*std::cos(pitch),std::sin(pitch),-std::cos(yaw)*std::cos(pitch)};
 Vec3 right{std::cos(yaw),0.0f,std::sin(yaw)};
 Vec3 up{ -right.y*forward.z+right.z*forward.y, right.z*forward.x-right.x*forward.z, right.x*forward.y-right.y*forward.x };
 Mat4 m{};
 m[0]=right.x; m[4]=right.y; m[8]=right.z; m[12]=-(right.x*cameraX+right.y*cameraY+right.z*cameraZ);
 m[1]=up.x; m[5]=up.y; m[9]=up.z; m[13]=-(up.x*cameraX+up.y*cameraY+up.z*cameraZ);
 m[2]=-forward.x; m[6]=-forward.y; m[10]=-forward.z; m[14]=forward.x*cameraX+forward.y*cameraY+forward.z*cameraZ;
 m[15]=1.0f; return m;
}
void face(std::vector<float>&v,Vec3 a,Vec3 b,Vec3 c,Vec3 d,Vec3 n){
 const Vec3 p[6]={a,b,c,a,c,d};
 for(const auto&q:p){v.insert(v.end(),{q.x,q.y,q.z,n.x,n.y,n.z});}
}
void addCube(std::vector<float>&v,float x,float y,float z,float sx,float sy,float sz){
 float x0=x-sx*.5f,x1=x+sx*.5f,y0=y-sy*.5f,y1=y+sy*.5f,z0=z-sz*.5f,z1=z+sz*.5f;
 face(v,{x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1},{0,0,1});
 face(v,{x1,y0,z0},{x0,y0,z0},{x0,y1,z0},{x1,y1,z0},{0,0,-1});
 face(v,{x0,y0,z0},{x0,y0,z1},{x0,y1,z1},{x0,y1,z0},{-1,0,0});
 face(v,{x1,y0,z1},{x1,y0,z0},{x1,y1,z0},{x1,y1,z1},{1,0,0});
 face(v,{x0,y1,z1},{x1,y1,z1},{x1,y1,z0},{x0,y1,z0},{0,1,0});
 face(v,{x0,y0,z0},{x1,y0,z0},{x1,y0,z1},{x0,y0,z1},{0,-1,0});
}
struct DrawItem{float x,y,z,sx,sy,sz; std::array<float,4> color; GLint firstVertex=0;};
std::vector<float> sceneVertices;
std::vector<DrawItem> room;
int addItem(float x,float y,float z,float sx,float sy,float sz,std::array<float,4> c){room.push_back({x,y,z,sx,sy,sz,c,0}); return static_cast<int>(room.size()-1);}
void createRoom(){
 // One coherent bedroom blockout: floor, four walls, bed, bedside table and 03:33 alarm clock.
 addItem(0,-.12f,0,8,.24f,8,{.20f,.16f,.13f,1});
 // Back wall is split around a real doorway; the corridor continues into the house.
 addItem(-2.35f,1.65f,-4,3.3f,3.3f,.18f,{.30f,.24f,.20f,1});
 addItem(2.35f,1.65f,-4,3.3f,3.3f,.18f,{.30f,.24f,.20f,1});
 addItem(0,2.95f,-4,1.4f,.7f,.18f,{.30f,.24f,.20f,1});
 addItem(-4,1.65f,0,.18f,3.3f,8,{.26f,.20f,.17f,1});
 addItem(4,1.65f,0,.18f,3.3f,8,{.26f,.20f,.17f,1});
 addItem(0,3.3f,0,8,.18f,8,{.13f,.12f,.12f,1});
 addItem(-1.65f,.34f,-1.45f,2.1f,.42f,2.35f,{.20f,.19f,.18f,1});
 addItem(-1.65f,.62f,-2.05f,2.0f,.16f,1.15f,{.45f,.40f,.34f,1});
 addItem(-1.65f,.78f,-2.55f,.72f,.24f,.34f,{.72f,.68f,.60f,1});
 addItem(1.05f,.42f,-2.15f,.78f,.84f,.72f,{.24f,.14f,.09f,1});
 addItem(1.05f,.91f,-2.15f,.76f,.08f,.70f,{.34f,.21f,.13f,1});
 addItem(1.05f,1.06f,-2.15f,.25f,.18f,.18f,{.16f,.12f,.10f,1});
 // Bedside drawer and equipment props; these are interaction blockout meshes pending licensed final assets.
 drawerFaceIndex=addItem(1.05f,.36f,-1.77f,.62f,.34f,.055f,{.18f,.105f,.065f,1});
 equipmentIndices[0]=addItem(.82f,.91f,-2.18f,.28f,.10f,.14f,{.045f,.05f,.055f,1}); // pistol silhouette
 equipmentIndices[1]=addItem(1.18f,.91f,-2.18f,.10f,.22f,.10f,{.18f,.105f,.065f,1}); // flashlight
 equipmentIndices[2]=addItem(1.42f,.91f,-2.18f,.16f,.08f,.10f,{.18f,.105f,.065f,1}); // medication
 equipmentIndices[3]=addItem(.82f,.91f,-1.88f,.18f,.08f,.10f,{.18f,.105f,.065f,1}); // ammunition
 equipmentIndices[4]=addItem(1.22f,.91f,-1.88f,.12f,.08f,.08f,{.18f,.105f,.065f,1}); // cigarettes
 addItem(1.05f,1.065f,-2.045f,.17f,.11f,.012f,{.95f,.20f,.12f,1});
 // CRT television facing the bed; its screen wakes up during the second wake-up.
 addItem(-2.72f,1.10f,-3.55f,1.18f,.82f,.48f,{.055f,.052f,.05f,1});
 televisionScreenIndex=addItem(-2.72f,1.13f,-3.295f,.91f,.60f,.025f,{.015f,.018f,.022f,1});
 // Original surreal cartoon-cat broadcast, assembled as a small screen illustration.
 const std::array<float,4> catOff{.015f,.018f,.022f,1.0f};
 tvCatIndices[0]=addItem(-2.72f,1.14f,-3.265f,.38f,.34f,.025f,catOff);
 tvCatIndices[1]=addItem(-2.91f,1.34f,-3.265f,.14f,.16f,.025f,catOff);
 tvCatIndices[2]=addItem(-2.53f,1.34f,-3.265f,.14f,.16f,.025f,catOff);
 tvCatIndices[3]=addItem(-2.82f,1.20f,-3.245f,.055f,.065f,.018f,catOff);
 tvCatIndices[4]=addItem(-2.62f,1.20f,-3.245f,.055f,.065f,.018f,catOff);
 tvCatIndices[5]=addItem(-2.72f,1.02f,-3.245f,.11f,.07f,.018f,catOff);
 addItem(-2.72f,.57f,-3.52f,.82f,.12f,.42f,{.12f,.095f,.07f,1});
 // Door casing, corridor floor, ceiling and warm wood trim.
 addItem(-.78f,1.05f,-3.88f,.12f,2.1f,.16f,{.16f,.095f,.06f,1});
 addItem(.78f,1.05f,-3.88f,.12f,2.1f,.16f,{.16f,.095f,.06f,1});
 // Door leaf is parked open against the jamb; the closed leaf remains visually hidden until the scare.
 addItem(.69f,1.05f,-3.82f,.10f,2.08f,.07f,{.16f,.095f,.06f,1});
 bedroomDoorClosedIndex=addItem(0.0f,1.05f,-3.79f,1.36f,2.08f,.075f,{.12f,.115f,.11f,1});
 bedroomDoorHandleIndex=addItem(.48f,1.05f,-3.70f,.055f,.16f,.045f,{.12f,.10f,.07f,1});
 addItem(0,-.12f,-8,2.2f,.24f,8.0f,{.16f,.125f,.10f,1});
 addItem(-1.05f,1.65f,-8,.18f,3.3f,8.0f,{.24f,.19f,.15f,1});
 // The right hallway wall has a real opening into the connected bathroom.
 addItem(1.05f,1.65f,-5.85f,.18f,3.3f,3.7f,{.24f,.19f,.15f,1});
 addItem(1.05f,1.65f,-11.55f,.18f,3.3f,.9f,{.24f,.19f,.15f,1});
 // Bathroom floor and enclosing walls, connected through the hallway opening.
 addItem(4.0f,-.12f,-9.5f,5.9f,.24f,3.9f,{.22f,.20f,.18f,1});
 addItem(4.0f,1.65f,-7.55f,5.9f,3.3f,.18f,{.31f,.29f,.26f,1});
 addItem(4.0f,1.65f,-11.45f,5.9f,3.3f,.18f,{.31f,.29f,.26f,1});
 addItem(6.95f,1.65f,-9.5f,.18f,3.3f,3.9f,{.27f,.25f,.23f,1});
 addItem(4.0f,3.3f,-9.5f,5.9f,.18f,3.9f,{.14f,.13f,.13f,1});
 addItem(4.1f,3.12f,-9.5f,.52f,.08f,.68f,{.62f,.56f,.45f,1});
 // Bathroom furniture blockout: bathtub, vanity, toilet and a framed mirror.
 addItem(5.55f,.42f,-10.55f,2.1f,.72f,.72f,{.72f,.70f,.65f,1});
 addItem(5.55f,.80f,-10.55f,2.0f,.08f,.68f,{.82f,.81f,.77f,1});
 addItem(2.15f,.48f,-10.55f,1.05f,.96f,.62f,{.34f,.27f,.21f,1});
 addItem(2.15f,1.00f,-10.55f,1.12f,.10f,.68f,{.78f,.76f,.70f,1});
 addItem(2.15f,1.12f,-10.55f,.38f,.16f,.22f,{.76f,.77f,.74f,1});
 addItem(5.65f,.34f,-8.55f,.72f,.58f,.78f,{.78f,.77f,.73f,1});
 addItem(5.65f,.66f,-8.55f,.58f,.12f,.62f,{.85f,.84f,.80f,1});
 addItem(6.82f,2.02f,-9.15f,.035f,.92f,1.08f,{.045f,.055f,.065f,1});
 addItem(6.78f,2.02f,-9.15f,.025f,1.04f,1.20f,{.32f,.27f,.22f,1});
 // The Observer is initially blended into the bathroom wall; interaction reveals its cable-like silhouette in front of the mirror.
 const std::array<float,4> mirrorDark{.27f,.25f,.23f,1.0f};
 observerPartIndices[0]=addItem(6.48f,2.12f,-9.15f,.34f,.42f,.22f,mirrorDark); // head
 observerPartIndices[1]=addItem(6.48f,1.35f,-9.15f,.38f,1.05f,.24f,mirrorDark); // torso
 observerPartIndices[2]=addItem(6.48f,1.63f,-9.48f,.055f,.88f,.055f,mirrorDark); // left cable
 observerPartIndices[3]=addItem(6.48f,1.63f,-8.82f,.055f,.88f,.055f,mirrorDark); // right cable
 observerPartIndices[4]=addItem(6.48f,.65f,-9.38f,.06f,.85f,.06f,mirrorDark); // lower cable
 observerPartIndices[5]=addItem(6.48f,.65f,-8.92f,.06f,.85f,.06f,mirrorDark); // lower cable
 observerPartIndices[6]=addItem(6.30f,2.16f,-9.15f,.045f,.055f,.24f,mirrorDark); // face wire
 addItem(0,3.3f,-8,2.2f,.18f,8.0f,{.12f,.105f,.095f,1});
 // Hall runner, framed family photographs and warm ceiling fixtures.
 addItem(0,.015f,-8.0f,1.05f,.025f,5.8f,{.25f,.16f,.12f,1});
 addItem(-.92f,2.0f,-6.0f,.035f,.72f,.92f,{.12f,.075f,.05f,1});
 addItem(-.895f,2.0f,-6.0f,.02f,.58f,.76f,{.34f,.29f,.22f,1});
 addItem( .92f,2.0f,-9.0f,.035f,.72f,.92f,{.12f,.075f,.05f,1});
 addItem( .895f,2.0f,-9.0f,.02f,.58f,.76f,{.28f,.24f,.20f,1});
 hallwayLampIndex=addItem(0,3.12f,-7.0f,.42f,.08f,.52f,{.24f,.20f,.17f,1});
 hallwaySwitchIndex=addItem(-.94f,1.42f,-6.7f,.035f,.25f,.18f,{.34f,.32f,.28f,1});
 addItem(-.915f,1.42f,-6.7f,.018f,.09f,.055f,{.10f,.10f,.09f,1});
 addItem(0,3.12f,-10.4f,.42f,.08f,.52f,{.72f,.55f,.34f,1});
 // Opening into a compact kitchen at the end of the hall.
 addItem(-2.0f,1.65f,-12,2.0f,3.3f,.18f,{.28f,.22f,.18f,1});
 addItem(2.0f,1.65f,-12,2.0f,3.3f,.18f,{.28f,.22f,.18f,1});
 addItem(0,2.95f,-12,2.0f,.7f,.18f,{.28f,.22f,.18f,1});
 addItem(0,-.12f,-15,6.0f,.24f,6.0f,{.18f,.15f,.12f,1});
 // Kitchen's left wall has an opening into the attached storage room.
 addItem(-3.0f,1.65f,-13.05f,.18f,3.3f,2.1f,{.25f,.20f,.17f,1});
 addItem(-3.0f,1.65f,-16.95f,.18f,3.3f,2.1f,{.25f,.20f,.17f,1});
 addItem(-3.0f,1.05f,-14.0f,.16f,2.1f,.12f,{.16f,.095f,.06f,1});
 addItem(-3.0f,1.05f,-16.0f,.16f,2.1f,.12f,{.16f,.095f,.06f,1});
 // Connected storage room with a reachable electrical breaker panel.
 addItem(-6.0f,-.12f,-15.0f,6.0f,.24f,6.0f,{.16f,.14f,.12f,1});
 addItem(-9.0f,1.65f,-15.0f,.18f,3.3f,6.0f,{.22f,.19f,.17f,1});
 addItem(-6.0f,1.65f,-12.0f,6.0f,3.3f,.18f,{.22f,.19f,.17f,1});
 addItem(-6.0f,1.65f,-18.0f,6.0f,3.3f,.18f,{.22f,.19f,.17f,1});
 addItem(-6.0f,3.3f,-15.0f,6.0f,.18f,6.0f,{.12f,.11f,.10f,1});
 electricalPanelIndex=addItem(-8.78f,1.62f,-15.0f,.12f,1.05f,1.0f,{.09f,.10f,.11f,1});
 breakerHandleIndex=addItem(-8.69f,1.62f,-15.0f,.08f,.30f,.14f,{.22f,.18f,.12f,1});
 addItem(-8.72f,2.28f,-15.0f,.04f,.12f,.34f,{.20f,.04f,.035f,1});
 addItem(3.0f,1.65f,-15,.18f,3.3f,6.0f,{.25f,.20f,.17f,1});
 addItem(0,3.3f,-15,6.0f,.18f,6.0f,{.12f,.105f,.095f,1});
 // Kitchen: base cabinets, worktop, wall cupboards, refrigerator and cooker.
 addItem(-1.75f,.85f,-16.8f,1.8f,1.7f,.48f,{.25f,.16f,.10f,1});
 addItem(-1.75f,1.72f,-16.8f,1.9f,.12f,.55f,{.42f,.34f,.26f,1});
 addItem(-1.75f,2.45f,-16.85f,1.8f,.9f,.42f,{.30f,.20f,.13f,1});
 addItem(-1.75f,2.45f,-16.62f,1.72f,.78f,.025f,{.36f,.25f,.17f,1});
 addItem(1.35f,.48f,-14.5f,1.25f,.96f,.9f,{.20f,.16f,.13f,1});
 addItem(1.35f,1.0f,-14.5f,1.3f,.08f,.94f,{.38f,.31f,.24f,1});
 addItem(2.35f,1.05f,-16.6f,.95f,2.1f,1.05f,{.48f,.47f,.43f,1});
 addItem(2.35f,1.10f,-16.05f,.72f,1.25f,.025f,{.22f,.23f,.23f,1});
 addItem(1.25f,1.25f,-16.8f,.75f,.12f,.55f,{.18f,.18f,.17f,1});
 // A small sink basin and tap on the worktop.
 addItem(-1.75f,1.81f,-16.4f,.62f,.035f,.34f,{.52f,.53f,.50f,1});
 addItem(-1.75f,1.96f,-16.58f,.045f,.28f,.045f,{.48f,.50f,.49f,1});
 // A narrow water stream is kept in the static scene buffer and recolored on interaction.
 kitchenWaterIndex=addItem(-1.75f,1.65f,-16.42f,.025f,.22f,.025f,{.035f,.04f,.045f,1});
 // Red Cactus: articulated-looking silhouette built from separate meshes, kept hidden until the power is restored and medication is used.
 redCactusParts[0]=addItem(0,1.0f,0,.42f,1.48f,.30f,{.012f,.014f,.018f,1});
 redCactusParts[1]=addItem(0,2.02f,0,.62f,.62f,.48f,{.62f,.025f,.035f,1});
 redCactusParts[2]=addItem(-.18f,2.10f,.245f,.09f,.12f,.025f,{.006f,.006f,.008f,1});
 redCactusParts[3]=addItem(0,2.10f,.255f,.09f,.12f,.025f,{.006f,.006f,.008f,1});
 redCactusParts[4]=addItem(.18f,2.10f,.245f,.09f,.12f,.025f,{.006f,.006f,.008f,1});
 redCactusParts[5]=addItem(0,1.88f,.255f,.25f,.10f,.03f,{.002f,.002f,.003f,1});
 redCactusParts[6]=addItem(-.34f,1.10f,0,.48f,.12f,.12f,{.008f,.009f,.012f,1});
 redCactusParts[7]=addItem(.34f,1.10f,0,.48f,.12f,.12f,{.008f,.009f,.012f,1});
 redCactusParts[8]=addItem(-.27f,1.72f,0,.12f,.62f,.14f,{.008f,.009f,.012f,1});
 redCactusParts[9]=addItem(.27f,1.72f,0,.12f,.62f,.14f,{.008f,.009f,.012f,1});
 redCactusParts[10]=addItem(-.52f,1.45f,0,.38f,.10f,.10f,{.008f,.009f,.012f,1});
 redCactusParts[11]=addItem(.52f,1.45f,0,.38f,.10f,.10f,{.008f,.009f,.012f,1});
}
Mat4 identityMatrix(){ Mat4 m{}; m[0]=m[5]=m[10]=m[15]=1.0f; return m; }
Mat4 translationMatrix(float x,float y,float z){ Mat4 m=identityMatrix(); m[12]=x; m[13]=y; m[14]=z; return m; }
void drawCube(const DrawItem&i,const Mat4&vp,const Mat4&model=identityMatrix()){
 glUniformMatrix4fv(mvpLocation,1,GL_FALSE,vp.data());
 glUniformMatrix4fv(modelLocation,1,GL_FALSE,model.data()); glUniform4fv(colorLocation,1,i.color.data()); glUniform1f(hallLightLocation,hallwayLightOn?1.0f:0.0f);
 glUniform1f(flashlightLocation,flashlightOn?1.0f:0.0f);
 glUniform3f(cameraPositionLocation,cameraX,cameraY,cameraZ);
 glUniform3f(cameraForwardLocation,std::sin(yaw)*std::cos(pitch),std::sin(pitch),-std::cos(yaw)*std::cos(pitch));
 glUniform1f(blackoutLocation,blackoutMode?1.0f:0.0f);
 glUniform1f(tvGlowLocation,televisionOn?1.0f:0.0f);
 glDrawArrays(GL_TRIANGLES,i.firstVertex,36);
}
void createPipeline(){
 GLuint vs=compileShader(GL_VERTEX_SHADER,kVertexShader),fs=compileShader(GL_FRAGMENT_SHADER,kFragmentShader); if(!vs||!fs)return;
 program=glCreateProgram(); glAttachShader(program,vs); glAttachShader(program,fs); glLinkProgram(program); glDeleteShader(vs); glDeleteShader(fs);
 GLint ok=GL_FALSE; glGetProgramiv(program,GL_LINK_STATUS,&ok); if(ok!=GL_TRUE){glDeleteProgram(program);program=0;return;}
 mvpLocation=glGetUniformLocation(program,"uMVP"); modelLocation=glGetUniformLocation(program,"uModel"); colorLocation=glGetUniformLocation(program,"uColor"); hallLightLocation=glGetUniformLocation(program,"uHallLightOn"); flashlightLocation=glGetUniformLocation(program,"uFlashlightOn"); cameraPositionLocation=glGetUniformLocation(program,"uCameraPosition"); cameraForwardLocation=glGetUniformLocation(program,"uCameraForward"); blackoutLocation=glGetUniformLocation(program,"uBlackout"); tvGlowLocation=glGetUniformLocation(program,"uTvOn");
 glGenVertexArrays(1,&vao); glGenBuffers(1,&vbo); createRoom();
 for(auto &item:room){ item.firstVertex=static_cast<GLint>(sceneVertices.size()/6); addCube(sceneVertices,item.x,item.y,item.z,item.sx,item.sy,item.sz); }
 glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo); glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(sceneVertices.size()*sizeof(float)),sceneVertices.data(),GL_STATIC_DRAW);
 glEnableVertexAttribArray(0); glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),nullptr);
 glEnableVertexAttribArray(1); glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),reinterpret_cast<void*>(3*sizeof(float)));
}
}
extern "C" JNIEXPORT void JNICALL Java_com_desttry_game_MainActivity_nativeSurfaceCreated(JNIEnv*,jclass){
 glEnable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glClearColor(.025f,.02f,.02f,1); createPipeline();
}
extern "C" JNIEXPORT void JNICALL Java_com_desttry_game_MainActivity_nativeSurfaceChanged(JNIEnv*,jclass,jint w,jint h){glViewport(0,0,w,h);}
extern "C" JNIEXPORT void JNICALL Java_com_desttry_game_MainActivity_nativeRenderFrame(JNIEnv*,jclass){
 if(!program){glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);return;}
 timespec ts{}; clock_gettime(CLOCK_MONOTONIC,&ts); float now=static_cast<float>(ts.tv_sec)+static_cast<float>(ts.tv_nsec)*1.0e-9f;
 float dt=lastFrame>0?std::clamp(now-lastFrame,0.0f,.05f):0.016f; lastFrame=now;
 std::lock_guard<std::mutex> stateLock(stateMutex);
 float forwardX=std::sin(yaw),forwardZ=-std::cos(yaw);
 float rightX=std::cos(yaw),rightZ=std::sin(yaw);
 cameraX+=(rightX*moveX+forwardX*moveY)*1.8f*dt;
 cameraZ+=(rightZ*moveX+forwardZ*moveY)*1.8f*dt;
 cameraZ=std::clamp(cameraZ,-17.2f,3.45f);
 // Simple room-aware bounds keep the player inside the connected bedroom, hall and kitchen.
 // The corridor opens to the right only across the bathroom doorway.
 if(cameraZ < -7.65f && cameraZ > -11.25f){
  cameraX=std::clamp(cameraX,-.72f,5.75f);
 }else{
  float sideLimit = cameraZ > -4.25f ? 3.45f : (cameraZ > -12.1f ? .72f : 2.45f);
  if(cameraZ < -13.8f && cameraZ > -16.2f) sideLimit=8.35f;
  cameraX=std::clamp(cameraX,-sideLimit,sideLimit);
 }
 // Once inside the bathroom, keep the player between its front and rear walls.
 if(cameraX > 1.15f) cameraZ=std::clamp(cameraZ,-11.05f,-7.85f);
 if(redCactusAwake && !redCactusDead){
  redCactusClock+=dt; redCactusTeleportClock+=dt;
  if(redCactusTeleportClock>=13.0f){ redCactusTeleportClock=0.0f; redCactusTarget=(redCactusTarget+1)%4; redCactusX=std::array<float,4>{0.0f,0.0f,-1.55f,1.55f}[static_cast<size_t>(redCactusTarget)]; redCactusZ=std::array<float,4>{-5.7f,-10.9f,-14.1f,-15.0f}[static_cast<size_t>(redCactusTarget)]; redCactusRelocated=true; }
  const std::array<std::array<float,2>,4> route{{{{0.0f,-5.7f}},{{0.0f,-10.9f}},{{-1.55f,-14.1f}},{{1.55f,-15.0f}}}};
  // The entity relocates between fixed patrol anchors instead of walking through the player's view.
  const float dangerDx=redCactusX-cameraX,dangerDz=redCactusZ-cameraZ;
  const float dangerDistance=std::sqrt(dangerDx*dangerDx+dangerDz*dangerDz);
  const float lookDot=(std::sin(yaw)*dangerDx-std::cos(yaw)*dangerDz)/std::max(dangerDistance,0.001f);
  if(dangerDistance<4.2f && ((std::abs(moveX)+std::abs(moveY))>0.12f || lookDot>0.91f)){
   redCactusDead=true; moveX=0.0f; moveY=0.0f;
  }
 }
 glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT); glUseProgram(program);
 GLint vp[4]={0,0,1,1}; glGetIntegerv(GL_VIEWPORT,vp);
 Mat4 proj=perspective(1.12f,static_cast<float>(vp[2])/static_cast<float>(std::max(vp[3],1)),.08f,40.0f);
 Mat4 camera=viewMatrix(); Mat4 combined=multiply(proj,camera);
 for(size_t i=0;i<room.size();++i){
  bool monsterPart=false; for(const int part:redCactusParts) if(static_cast<int>(i)==part){monsterPart=true;break;}
  if(!monsterPart) drawCube(room[i],combined);
 }
 if(redCactusAwake && !redCactusDead){
  const Mat4 monsterModel=translationMatrix(redCactusX,0.0f,redCactusZ);
  for(const int index:redCactusParts) if(index>=0 && index<static_cast<int>(room.size())) drawCube(room[index],combined,monsterModel);
 }
}
extern "C" JNIEXPORT void JNICALL Java_com_desttry_game_MainActivity_nativeSetPlayerInput(JNIEnv*,jclass,jfloat x,jfloat y,jfloat lx,jfloat ly){
 std::lock_guard<std::mutex> stateLock(stateMutex);
 moveX=std::clamp(x,-1.0f,1.0f); moveY=std::clamp(y,-1.0f,1.0f);
 yaw+=std::clamp(lx,-1.0f,1.0f)*.055f;
 pitch=std::clamp(pitch-std::clamp(ly,-1.0f,1.0f)*.04f,-.85f,.85f);
}

extern "C" JNIEXPORT void JNICALL Java_com_desttry_game_MainActivity_nativeBeginSecondWake(JNIEnv*,jclass){
 std::lock_guard<std::mutex> stateLock(stateMutex);
 blackoutMode=true;
 televisionOn=true;
 flashlightOn=false;
 cameraX=0.0f;
 cameraY=1.58f;
 cameraZ=3.15f;
 yaw=0.0f;
 pitch=0.0f;
 moveX=0.0f;
 moveY=0.0f;
 hallwayLightOn=false;
 powerRestored=false;
 if(hallwayLampIndex>=0 && hallwayLampIndex<static_cast<int>(room.size()))
  room[hallwayLampIndex].color={.035f,.03f,.025f,1.0f};
 if(televisionScreenIndex>=0 && televisionScreenIndex<static_cast<int>(room.size()))
  room[televisionScreenIndex].color={.10f,.24f,.28f,1.0f};
 const std::array<std::array<float,4>,6> catOn{{
  {{.78f,.34f,.12f,1.0f}},{{.52f,.20f,.08f,1.0f}},{{.52f,.20f,.08f,1.0f}},
  {{.015f,.012f,.01f,1.0f}},{{.015f,.012f,.01f,1.0f}},{{.025f,.012f,.012f,1.0f}}
 }};
 for(size_t i=0;i<tvCatIndices.size();++i){
  const int index=tvCatIndices[i];
  if(index>=0 && index<static_cast<int>(room.size())) room[index].color=catOn[i];
 }
}
extern "C" JNIEXPORT void JNICALL Java_com_desttry_game_MainActivity_nativeEndSecondWake(JNIEnv*,jclass){
 std::lock_guard<std::mutex> stateLock(stateMutex);
 // Leave the house dark; only the television and the player's flashlight provide light.
 blackoutMode=true;
 televisionOn=true;
}
extern "C" JNIEXPORT void JNICALL Java_com_desttry_game_MainActivity_nativeResetGame(JNIEnv*,jclass){
 std::lock_guard<std::mutex> stateLock(stateMutex);
 cameraX=0.0f; cameraY=1.58f; cameraZ=3.15f; yaw=0.0f; pitch=0.0f; moveX=0.0f; moveY=0.0f;
 hallwayLightOn=false; kitchenTapOn=false; observerVisible=false; drawerOpen=false;
 equipmentCollected=false; flashlightOn=false; blackoutMode=false; televisionOn=false;
 medicationUsed=false; powerRestored=false; redCactusAwake=false; redCactusDead=false;
 redCactusX=0.0f; redCactusZ=-8.0f; redCactusClock=0.0f; redCactusTeleportClock=0.0f; redCactusTarget=0; redCactusRelocated=false;
 if(hallwayLampIndex>=0 && hallwayLampIndex<static_cast<int>(room.size())) room[hallwayLampIndex].color={.24f,.20f,.17f,1.0f};
 if(drawerFaceIndex>=0 && drawerFaceIndex<static_cast<int>(room.size())) room[drawerFaceIndex].color={.18f,.105f,.065f,1.0f};
 if(televisionScreenIndex>=0 && televisionScreenIndex<static_cast<int>(room.size())) room[televisionScreenIndex].color={.015f,.018f,.022f,1.0f};
 for(const int index:tvCatIndices) if(index>=0 && index<static_cast<int>(room.size())) room[index].color={.015f,.018f,.022f,1.0f};
 if(breakerHandleIndex>=0 && breakerHandleIndex<static_cast<int>(room.size())) room[breakerHandleIndex].color={.20f,.04f,.035f,1.0f};
 const std::array<float,4> hidden{.27f,.25f,.23f,1.0f};
 for(const int index:observerPartIndices) if(index>=0 && index<static_cast<int>(room.size())) room[index].color=hidden;
 for(const int index:equipmentIndices) if(index>=0 && index<static_cast<int>(room.size())) room[index].color={.18f,.105f,.065f,1.0f};
}
extern "C" JNIEXPORT jint JNICALL Java_com_desttry_game_MainActivity_nativeGetRedCactusState(JNIEnv*,jclass){
 std::lock_guard<std::mutex> stateLock(stateMutex);
 if(!redCactusAwake) return 0;
 if(redCactusDead) return 4;
 const float dx=redCactusX-cameraX,dz=redCactusZ-cameraZ;
 const float distance=std::sqrt(dx*dx+dz*dz);
 if(redCactusRelocated){ redCactusRelocated=false; return 3; }
 if(distance<4.2f) return 2;
 if(distance<7.0f) return 1;
 return 5;
}
extern "C" JNIEXPORT jfloat JNICALL Java_com_desttry_game_MainActivity_nativeGetStorageBearing(JNIEnv*,jclass){
 std::lock_guard<std::mutex> stateLock(stateMutex);
 if(!blackoutMode) return 999.0f;
 const float dx=-6.0f-cameraX;
 const float dz=-15.0f-cameraZ;
 float bearing=std::atan2(dx,-dz)-yaw;
 while(bearing>3.14159265f) bearing-=6.2831853f;
 while(bearing< -3.14159265f) bearing+=6.2831853f;
 return bearing;
}
extern "C" JNIEXPORT jint JNICALL Java_com_desttry_game_MainActivity_nativeUseMedication(JNIEnv*,jclass){
 std::lock_guard<std::mutex> stateLock(stateMutex);
 if(!equipmentCollected) return 17;
 if(!powerRestored) return 18;
 if(medicationUsed) return 16;
 medicationUsed=true;
 redCactusAwake=true; redCactusDead=false; redCactusX=0.0f; redCactusZ=-8.0f; redCactusClock=0.0f; redCactusTeleportClock=0.0f; redCactusTarget=0; redCactusRelocated=false;
 return 15;
}
extern "C" JNIEXPORT jint JNICALL Java_com_desttry_game_MainActivity_nativeToggleFlashlight(JNIEnv*,jclass){
 std::lock_guard<std::mutex> stateLock(stateMutex);
 if(!equipmentCollected) return 12;
 flashlightOn=!flashlightOn;
 return flashlightOn ? 10 : 11;
}
extern "C" JNIEXPORT void JNICALL Java_com_desttry_game_MainActivity_nativeEscapeMirror(JNIEnv*,jclass){
 std::lock_guard<std::mutex> stateLock(stateMutex);
 // The bathroom door slams; the player is thrown back into the bedroom.
 if(bedroomDoorClosedIndex>=0 && bedroomDoorClosedIndex<static_cast<int>(room.size()))
  room[bedroomDoorClosedIndex].color={.22f,.105f,.055f,1.0f};
 if(bedroomDoorHandleIndex>=0 && bedroomDoorHandleIndex<static_cast<int>(room.size()))
  room[bedroomDoorHandleIndex].color={.72f,.52f,.25f,1.0f};
  cameraX=0.0f;
 cameraY=1.58f;
 cameraZ=2.65f;
 yaw=0.0f;
 pitch=0.0f;
 moveX=0.0f;
 moveY=0.0f;
 observerVisible=false;
 const std::array<float,4> hidden{.27f,.25f,.23f,1.0f};
 for(size_t i=0;i<observerPartIndices.size();++i){
  const int index=observerPartIndices[i];
  if(index>=0 && index<static_cast<int>(room.size())) room[index].color=hidden;
 }
}
extern "C" JNIEXPORT jint JNICALL Java_com_desttry_game_MainActivity_nativeInteract(JNIEnv*,jclass){
 // Return codes let the touch UI show a context-specific response without reading render state.
 std::lock_guard<std::mutex> stateLock(stateMutex);
 // The electrical breaker is at the far wall of the attached storage room.
 if(cameraX <= -7.25f && cameraX >= -8.75f && cameraZ >= -16.0f && cameraZ <= -14.0f){
  if(blackoutMode){
   blackoutMode=false;
   televisionOn=false;
   powerRestored=true;
   hallwayLightOn=true;
   if(hallwayLampIndex>=0 && hallwayLampIndex<static_cast<int>(room.size()))
    room[hallwayLampIndex].color={.95f,.72f,.43f,1.0f};
   if(televisionScreenIndex>=0 && televisionScreenIndex<static_cast<int>(room.size()))
    room[televisionScreenIndex].color={.015f,.018f,.022f,1.0f};
   for(const int index:tvCatIndices)
    if(index>=0 && index<static_cast<int>(room.size())) room[index].color={.015f,.018f,.022f,1.0f};
   if(breakerHandleIndex>=0 && breakerHandleIndex<static_cast<int>(room.size()))
    room[breakerHandleIndex].color={.22f,.62f,.28f,1.0f};
   return 13;
  }
  return 14;
 }
 // The bedside drawer is accessible from the side of the bed.
 if(cameraX >= 0.25f && cameraX <= 1.85f && cameraZ >= -3.25f && cameraZ <= -1.0f){
  if(!drawerOpen){
   drawerOpen=true;
   if(drawerFaceIndex>=0 && drawerFaceIndex<static_cast<int>(room.size()))
    room[drawerFaceIndex].color={.34f,.20f,.12f,1.0f};
   return 7;
  }
  if(!equipmentCollected){
   equipmentCollected=true;
   for(size_t i=0;i<equipmentIndices.size();++i){
    const int index=equipmentIndices[i];
    if(index>=0 && index<static_cast<int>(room.size())){
     switch(i){
      case 0: room[index].color={.025f,.028f,.035f,1.0f}; break;
      case 1: room[index].color={.82f,.76f,.58f,1.0f}; break;
      case 2: room[index].color={.42f,.62f,.34f,1.0f}; break;
      case 3: room[index].color={.58f,.52f,.42f,1.0f}; break;
      default: room[index].color={.36f,.25f,.18f,1.0f}; break;
     }
    }
   }
   return 9;
  }
  drawerOpen=false;
  if(drawerFaceIndex>=0 && drawerFaceIndex<static_cast<int>(room.size()))
   room[drawerFaceIndex].color={.18f,.105f,.065f,1.0f};
  return 8;
 }

 if(cameraZ >= -7.45f && cameraZ <= -5.75f && cameraX <= -0.42f){
  hallwayLightOn=!hallwayLightOn;
  if(hallwayLampIndex>=0 && hallwayLampIndex<static_cast<int>(room.size())){
   room[hallwayLampIndex].color = hallwayLightOn
    ? std::array<float,4>{.95f,.72f,.43f,1.0f}
    : std::array<float,4>{.24f,.20f,.17f,1.0f};
  }
  if(hallwaySwitchIndex>=0 && hallwaySwitchIndex<static_cast<int>(room.size())){
   room[hallwaySwitchIndex].color = hallwayLightOn
    ? std::array<float,4>{.72f,.48f,.20f,1.0f}
    : std::array<float,4>{.34f,.32f,.28f,1.0f};
  }
  return hallwayLightOn ? 1 : 4; // hallway light on/off
 }
 // Looking closely into the bathroom mirror triggers the first Observer manifestation.
 if(cameraX >= 5.15f && cameraZ >= -10.15f && cameraZ <= -8.2f){
  observerVisible=!observerVisible;
  const std::array<float,4> hidden{.27f,.25f,.23f,1.0f};
  const std::array<float,4> revealed{.008f,.009f,.012f,1.0f};
  for(size_t i=0;i<observerPartIndices.size();++i){
   const int index=observerPartIndices[i];
   if(index>=0 && index<static_cast<int>(room.size()))
    room[index].color = observerVisible ? revealed : hidden;
  }
  return observerVisible ? 5 : 6;
 }
 // The kitchen tap is reachable from the sink side of the worktop.
 if(cameraZ >= -17.2f && cameraZ <= -15.25f &&
    cameraX >= -2.55f && cameraX <= -0.85f){
  kitchenTapOn=!kitchenTapOn;
  if(kitchenWaterIndex>=0 && kitchenWaterIndex<static_cast<int>(room.size())){
   room[kitchenWaterIndex].color = kitchenTapOn
    ? std::array<float,4>{.20f,.48f,.62f,1.0f}
    : std::array<float,4>{.035f,.04f,.045f,1.0f};
  }
  return kitchenTapOn ? 2 : 3; // kitchen tap on/off
 }
 return 0;
}
