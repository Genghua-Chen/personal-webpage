// Offline flight renderer. World axes are right, up and forward. Distances are in scene units.
// Compile with clang++ -O3 -std=c++17. See render.sh for the movie pipeline.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>
using namespace std;
using V=float __attribute__((ext_vector_type(3)));
using C=float __attribute__((ext_vector_type(4)));
using Pixel=unsigned char __attribute__((ext_vector_type(4)));
constexpr float pi=3.14159265f;
float sat(float x){return min(1.f,max(0.f,x));}
float fade(float a,float b,float x){float f=sat((x-a)/(b-a));return f*f*(3-2*f);}
float rnd(int n){unsigned v=n*2654435761u; v=(v^(v>>16))*2246822519u;return (v>>8)/16777216.f;}
float dot(V a,V b){V p=a*b;return p.x+p.y+p.z;}
V cross(V a,V b){return a.yzx*b.zxy-a.zxy*b.yzx;}
V norm(V a){return a/sqrtf(dot(a,a));}
int W,H;
float timeSec,F,jitter;
V eye,rightDir,upDir,frontDir;
C mist;
float fogStart,fogEnd;
vector<C> rgb,reflection,horizon;
vector<float> depth;
struct Map {
  vector<Pixel> pix;
  void read(string dir,string name){
    FILE *f=fopen((dir+"/"+name+".rgba").c_str(),"rb");
    pix.resize(1600*900);
    if(!f || fread(pix.data(),4,pix.size(),f)!=pix.size()){fprintf(stderr,"Missing %s\n",name.c_str());exit(1);}
    fclose(f);
  }
  C get(float u,float v) const{
    u=clamp(u*2,0.f,1598.99f);v=clamp(v*2,0.f,898.99f);
    int x=u,y=v;
    auto p=&pix[x+y*1600];
    C a=__builtin_convertvector(p[0],C),b=__builtin_convertvector(p[1],C);
    C d=__builtin_convertvector(p[1600],C),e=__builtin_convertvector(p[1601],C);
    return (a+(b-a)*(u-x))*(1-(v-y))+(d+(e-d)*(u-x))*(v-y);
  }
};
Map forest,nile,mills,city,glass,jungle,egypt,rail,harbor,skyline,desk,ridge,ship,ferry,train;
struct Vertex {V p;float u,v;float shade=1;};
struct Face {Vertex a,b,c; Map* tex; float light;};
vector<Face> scene;
void triangle(Map& m,Vertex a,Vertex b,Vertex c,float light=1){
  scene.push_back({a,b,c,&m,light});
}
void quad(Map& m,V a,V b,V d,V e,C uv,float light=1){
  Vertex A{a,uv.x,uv.y},B{b,uv.z,uv.y},D{d,uv.z,uv.w},E{e,uv.x,uv.w};
  triangle(m,A,B,D,light);triangle(m,D,E,A,light);
}
void panel(Map& m,float x,float y,float z,float width,float height,C uv,float slant=0,float light=1){
  quad(m,V{x,y+height,z},V{x+width,y+height,z+slant},V{x+width,y,z+slant},V{x,y,z},uv,light);
}
void box(Map& m,float x,float y,float z,float w,float h,float d,C uv,float light=1){
  panel(m,x,y,z,w,h,uv,0,light);
  panel(m,x,y,z,0,h,uv,d,light*.75f);
  panel(m,x+w,y,z,0,h,uv,d,light*.61f);
  quad(m,V{x,y+h,z},V{x+w,y+h,z},V{x+w,y+h,z+d},V{x,y+h,z+d},uv,light*1.22f);
}
// Glass reflected radiance, coarse-to-fine mullions and floor spandrels.
// Grid contrast falls away before the sampling frequency reaches Nyquist.
C curtain(float x,float y,float z,float facet){
  float panel=x/.319f+.5f, floor=y/.81f+.5f;
  float footprint=z/F;
  float du=abs(panel-roundf(panel))*.319f,dv=abs(floor-roundf(floor))*.81f;
  int id=int(roundf(panel))+int(roundf(floor))*137;
  float shift=(rnd(id)-.5f)*.0035f;
  // The reflected skyline sits behind the viewer. Its angular scale depends
  // on eye-to-glass distance, so reflections don't stretch as the lens closes.
  float inv=1/z;
  float azimuth=(x-eye.x)*inv+shift+(facet-1)*1.4f;
  float altitude=(43+y-eye.y)*inv+shift;

  C reflected=harbor.get(258-122*tanhf(azimuth*1.75f),118-104*tanhf((altitude+.08f)*2.6f));
  // The tower cannot reflect its own silhouette. Use the opposite bank
  // and let the neighbouring roofs move through the lower part of the glass.
  float scale=clamp(1.f+z*.008f,1.f,1.4f);
  float skyV=87-411*(altitude+.01f)*scale;
  C other=city.get(376+313*tanhf(azimuth*1.38f)*scale,clamp(skyV,0.f,409.f));
  reflected+=(other-reflected)*sat(other.w/255)*fade(-.39f,-.11f,altitude);
  reflected+=(C{42,76,99,255}-reflected)*fade(-.26f,-.49f,altitude);
  C glassTint=skyline.get(399+clamp(x*7.f,-43.f,43.f),273-y*4.4f);
  float close=fade(54,5,z);
  C color=glassTint*(1-close)+(reflected*C{.68f,.73f,.79f,1}+C{11,19,28,0})*close;
  color*=facet*(.965f+.07f*rnd(id)*fade(.31,.025,footprint));
  if(rnd(id+301)>.94f && dv<.29f)
    color+=C{60,38,15,0}*fade(.16f,0,footprint);
  float edge=1-fade(.012f,.054f+footprint,dv);
  color*=1-.59f*edge*fade(.3f,.04f,footprint);
  float mullion=(1-fade(.003f,.008f+footprint,du))*fade(.2f,.003f,footprint);
  color+=(C{27,37,48,255}-color)*mullion;
  if(panel>roundf(panel))color+=C{76,68,58,0}*mullion;
  return color;
}

void raster(Vertex a,Vertex b,Vertex c,const Face& face){
  // Perspective-correct texture interpolation, depth test and distance haze.
  for(Vertex* p:{&a,&b,&c}){
    float iz=1/p->p.z;
    p->p=V{W*.5f+jitter+p->p.x*F*iz,H*.5f-jitter-p->p.y*F*iz,iz};
    p->u*=iz;p->v*=iz;p->shade*=iz;
  }
  V B=b.p-a.p,D=c.p-a.p;
  float det=B.x*D.y-B.y*D.x;
  if(abs(det)<.001f)return;
  float dx=D.y/det,dy=-D.x/det,ex=-B.y/det,ey=B.x/det;
  int x0=max(0,int(min({a.p.x,b.p.x,c.p.x}))),x1=min(W-1,int(max({a.p.x,b.p.x,c.p.x})));
  int y0=max(0,int(min({a.p.y,b.p.y,c.p.y}))),y1=min(H-1,int(max({a.p.y,b.p.y,c.p.y})));
  if(x0>x1)return;
  for(int y=y0;y<=y1;y++){
    float ky=y+.5f-a.p.y;
    for(int x=x0;x<=x1;x++){
      float kx=x+.5f-a.p.x;
      float s=dx*kx+dy*ky,r=ex*kx+ey*ky;
      if(s<-.00001f||r<-.00001f||r+s>1.00001f)continue;
      int i=y*W+x;
      float iz=a.p.z+s*B.z+r*D.z;
      if(iz<=depth[i]) continue;
      float z=1/iz;
      float u=(a.u+(b.u-a.u)*s+(c.u-a.u)*r)*z;
      float v=(a.v+(b.v-a.v)*s+(c.v-a.v)*r)*z;
      C color;
      if(face.tex==&glass){
        if(abs(u)<.479f && abs(v)<.365f && eye.z>533.00f)continue;
        color=curtain(u,v,z,face.light);
      } else {
        color=face.tex->get(u,v);
        if(color.w<111)continue;
        color*=face.light*(a.shade+(b.shade-a.shade)*s+(c.shade-a.shade)*r)*z;
      }
      float fog=fade(fogStart,fogEnd,z);
      C farColor=mist+(horizon[i]-mist)*fade(.52,1,fog);
      rgb[i]=color+(farColor-color)*fog;
      depth[i]=iz;
    }
  }
}
void draw(bool mirror){
  fill(depth.begin(),depth.end(),0);
  for(const Face &f:scene){
    Vertex pts[]={f.a,f.b,f.c},clipped[5];
    int n=0;
    for(auto &p:pts){
      if(mirror)p.p.y=-p.p.y;
      V d=p.p-eye;
      p.p=V{dot(d,rightDir),dot(d,upDir),dot(d,frontDir)};
    }
    const float near=.012f;
    for(int j=0;j<3;j++){
      auto a=pts[j],b=pts[(j+1)%3];
      if(a.p.z>=near)clipped[n++]=a;
      if((a.p.z>=near)!=(b.p.z>=near)){
        float k=(near-a.p.z)/(b.p.z-a.p.z);
        clipped[n++]={a.p+(b.p-a.p)*k,a.u+k*(b.u-a.u),a.v+k*(b.v-a.v),a.shade+k*(b.shade-a.shade)};
      }
    }
    for(int j=2;j<n;j++)raster(clipped[0],clipped[j-1],clipped[j],f);
  }
}
float noise(float x,float y){
  int X=floorf(x),Y=floorf(y);
  float u=x-X,v=y-Y;
  int i=X+Y*827;
  return (rnd(i)*(1-u)+rnd(i+1)*u)*(1-v)+(rnd(i+827)*(1-u)+rnd(i+828)*u)*v;
}
V ray(int x,int y){return frontDir+rightDir*((x-W*.5f)/F)+upDir*((H*.5f-y)/F);}
void sky(){
  float urban=fade(201,340,eye.z);
  mist=C{255,211,157,255}*(1-urban)+C{255,174,122,255}*urban;
  fogStart=22+urban*43;
  fogEnd=149+urban*205;
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
    V d=ray(x,y);
    float a=atan2f(d.x,d.z),h=d.y/sqrtf(d.z*d.z+d.x*d.x);
    float u=224+108*tanhf(a*1.54f),v=140-139*tanhf(max(0.f,h)*2.2f);
    C clouds=egypt.get(u,v);
    float dawn=1-fade(43,134,eye.z);
    clouds+=(jungle.get(414+96*tanhf(a*1.44f),193-192*tanhf(max(0.f,h)*1.67f))-clouds)*dawn;
    clouds+=(C{40,82,112,255}-clouds)*fade(.5f,1.33f,h);
    C evening=harbor.get(269+a*146,128-127*tanhf(max(0.f,h)*2.5f));
    evening+=(C{19,48,78,255}-evening)*fade(.52,1.04,h);
    C color=clouds+(evening-clouds)*urban;
    rgb[y*W+x]=mist+(color-mist)*fade(-.02,.145,h);
  }
}
void water(){
  float dusk=fade(247,355,eye.z);
  C deep=C{16,65,69,255}*(1-dusk)+C{16,46,71,255}*dusk;
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
    int i=y*W+x;
    V d=ray(x,y);
    if(d.y>=-.0001f) continue;
    float z=-eye.y/d.y;
    if(z*depth[i]>1)continue;
    V pos=eye+d*z;
    float X=pos.x,Z=pos.z;
    float n=.56f*noise(X*.61f,Z*1.12f+timeSec*.52f)+.30f*noise(X*1.6f-timeSec*.32f,Z*3.1f)+.14f*noise(X*3,Z*6-timeSec);
    n=.5f+(n-.5f)*(.38f+.62f*fade(65,9,z));
    float slope=(n-.5f);
    float offset=F*min(.028f,.98f/z);
    int a=clamp(int(x+slope*offset*.5f),0,W-1),b=clamp(int(y+slope*offset*1.7f),0,H-1);
    C bounce=reflection[b*W+a];
    float fresnel=.23f+.54f*expf(3.9f*d.y);
    C base=deep*(1-fresnel)+bounce*fresnel;
    float sun=expf(-abs(d.x+.064f)*12);
    float flash=fade(.16,.43,slope+sun*.23f);
    C col=base*(.82f+n*.36f)+C{255,199,113,0}*(flash*(.08f+.59f*sun));
    float shadow=fade(21,2,abs(Z-303));
    col*=1-shadow*.63f;
    // Retain the painted water detail at grazing angles without subpixel sparkle.
    float u=421+112*d.x+8*slope;
    float v=285+110*sat(-d.y*1.9f)+slope*6;
    C river=jungle.get(u,v);
    river+=(harbor.get(479+142*d.x,351+85*sat(-d.y)+slope*7)-river)*dusk;
    col+=(river-col)*(.29f+.09f*sun);
    if(Z<113){
      float dx=X-(Z<82?-13.9f:19.3f),dz=Z-(Z<82?63:101);
      float r=sqrtf(dx*dx+dz*dz)+slope*.7f;
      col*=1-.29f*fade(7,2,r);
      col+=C{47,36,21,0}*(fade(8,4,r)*fade(2,4,r)*fade(.49f,1,sinf(r*8-timeSec*3)));
    }
    rgb[i]=col+(mist-col)*fade(fogStart,fogEnd,z);
  }
}

// A gently curving track. The horizon stays level throughout the flight.
float bend(float z){
  return 4.2f*sinf(z*.028f)*fade(299,244,z)+5*sinf((z-310)*.025f)*fade(310,410,z)*fade(476,409,z);
}
float height(float z){
  return 7.3f-3.1f*fade(0,92,z)+2.6f*fade(148,266,z)+36.2f*fade(325,472,z);
}
float approach(float t){
  float dt=t-9.6f;
  return .181f+55.139f*expf(-.906801f*dt-.53f*dt*dt)-.119f*fade(12.78f,14.84f,t);
}
void camera(float t){
  float z=t<=9.6f?50*t:535.32f-approach(t);
  eye=V{bend(z),height(z),z};
  float yaw=(bend(z+45)-eye.x)/45*.46f;
  float pitch=.078f+.05f*fade(270,342,z);
  pitch+=.103f*fade(308,386,z)*fade(479,399,z);
  pitch*=fade(478,403,z);
  frontDir=norm(V{yaw,pitch,1});
  rightDir=norm(cross(V{0,1,0},frontDir));
  upDir=cross(frontDir,rightDir);
  F=W*.5375f;
}

void pyramid(float x,float z,float radius){
  V tip={x,radius*1.36f,z};
  auto point=[&](float a){return V{x+radius*cosf(a),0,z+radius*sinf(a)};};
  for(int j=0;j<4;j++){
    V a=point(j*pi/2-.23f),b=point((j+1)*pi/2-.23f);
    triangle(egypt,{a,514,179},{tip,621,76},{b,606,173},j==2?1.08f:.72f);
  }
}
// Follow the bends of the river with textured banks. Each surveyed
// shoreline is broken into short facets with its own depth and silhouette.
void bank(Map& m,int side,float start,float end,float radius,float high,float bottom,float phase){
  auto vertex=[&](float f){
    float z=start+(end-start)*f;
    float r=radius+1.2f*sinf(phase+z*.078f)+1.1f*cosf(z*.051f);
    if(&m==&forest)r+=13*fade(.68f,1,f);
    if(&m==&mills)r+=7*fade(.2f,0,f);
    if(&m==&nile)r+=9*fade(.78f,1,f)+37*fade(.18f,0,f);
    return V{bend(z)+side*r,-.31f,z};
  };
  const int n=36;
  V top={0,high,0};
  for(int i=0;i<n;i++){
    float t=i/float(n),s=(i+1)/float(n);
    V a=vertex(t),b=vertex(s);
    // Allocate more of the texture to the curving inlet.
    auto along=[&](float f){return &m==&nile?.8f*f+.2f*min(1.f,f/.18f):f;};
    float u=phase>1?799-798*along(t):1+798*along(t);
    float v=phase>1?799-798*along(s):1+798*along(s);
    auto taper=[&](float u){
      if(&m==&forest)return fade(1,.83f,u);
      return fade(0,.063f,u)*fade(1,.91f,u);
    };
    quad(m,a+top*taper(t),b+top*taper(s),b,a,C{u,0,v,bottom},side>0?.94f:1.f);
  }
}
#include "landmarks.h"

void riverbanks(){
  if(eye.z<124) {
    bank(forest,-1,-12,106,32,34,426,.2);
    bank(forest,1,-19,114,27,31,426,2.1);
    panel(ridge,43,-2,85,69,49,C{407,1,800,295},21,.92f);
    panel(ridge,-35,-3,112,-69,49,C{407,1,800,295},25,.92f);
    outcrop(-1,83,18);outcrop(1,95,20);
    sauropod(bend(63)-18,63,.103f,1);
    sauropod(bend(101)+18,101,.081f,-1);
  }
  if(eye.z<240){
    bank(nile,-1,91,229,16.8f,29,421,.6f);
    bank(nile,1,100,218,21.f,13,421,2.4f);
    for(int j=0;j<3;j++)pyramid(bend(158+32*j)+54,158+32*j,32-2*j);
    for(int j=0;j<3;j++){
      float z=127+j*41.f;
      panel(ship,bend(z)+(j%2?-4.5f:5.2f),-.2f,z,j%2?-6:6,9,C{569,222,711,417},3);
    }
  }
  if(eye.z>56){
    bank(mills,-1,200,299,15.6f,27,428,.6f);
    bank(mills,1,194,301,18.2,25,428,2.6f);
  }
}
void viaduct(bool includeTrain=true){
  // A barrel vault: matching front and back rings joined by a curved soffit.
  for(int j=0;j<44;j++){
    float a=pi*j/44,b=pi*(j+1)/44;
    auto point=[](float angle){return V{16*cosf(angle),3.7f+10.9f*sinf(angle),298};};
    V p=point(a),q=point(b),back={0,0,10};
    auto face=[](V v){return Vertex{v,422+12.52f*v.x,324-12.05f*v.y};};
    V r={p.x,18,298},s={q.x,18,298};
    triangle(rail,face(p),face(q),face(r),1.27f);
    triangle(rail,face(q),face(s),face(r),1.27f);
    quad(rail,p,q,q+back,p+back,C{98,132,130,190},.54f);
  }
  box(rail,-80,0,298,64,18,10,C{96,108,224,319});
  box(rail,16,0,298,64,18,10,C{625,108,774,307});
  box(rail,-80,17.7,297.8,160,1.5,11,C{99,103,632,125});
  if(!includeTrain)return;
  float x=23*(timeSec-4.86f);
  panel(train,x-62,19,302,62,5.3,C{99,60,637,106});
  for(int j=0;j<12;j++)
    box(rail,x-65-13*j,19,302,13,4.2,3,C{204,69,323,104});
}
// Eight triangular faces between a square podium and a rotated crown.
// Compressed world scale: one render unit represents approximately 5 m.
void tower(){
  const float radius=6.1f, base=11.4f, crown=83.4f;
  auto corner=[](float x,float y,float z){
    return Vertex{V{x,y,541.1f+z},x,y-43};
  };
  Vertex a=corner(-radius,base,-radius), b=corner(radius,base,-radius);
  Vertex top=corner(0,crown,-radius);
  triangle(glass,a,b,top);
  for(float side:{-1.f,1.f}){
    Vertex edge=corner(side*radius,crown,0);
    triangle(glass,side<0?a:b,top,edge,side<0?1.22f:.68f);
    for(int i=0;i<60;i++){
      float h=base+(crown-base)*i/60;
      float x=side*radius*(1-i/60.f);
      panel(skyline,x-.023f,h,534.988f,.046f,1.22f,C{400,108,401,141});
    }
  }
  box(skyline,-radius,0,535,2*radius,base,12.2f,C{345,329,449,446});
  box(skyline,-2.7f,crown,538.3f,5.4f,1.28f,5.4f,C{371,74,434,90});
  box(skyline,-.17f,84.6f,540.9f,.34f,23.7f,.34f,C{398,1,405,73});
  for(int j=0;j<4;j++)box(skyline,-.39f,85+j*.67f,540.6f,.78f,.22f,.78f,C{374,75,428,88});
}
void manhattan(){
  if(eye.z<421)libertyIsland();
  panel(ferry,24,-1,367,15,10,C{587,249,715,339},-5);
  panel(ferry,-38,-.7f,426,11,7,C{587,249,715,339},1);
  // Irregular depth bands preserve an open corridor above the waterfront.
  for(float side:{-1.f,1.f}){
    panel(city,side*3.5f,-1,558,side*172,65,side>0?C{0,0,800,411}:C{800,0,0,411},45,.88f);
    panel(city,side*11,-1,490,side*141,43,C{0,0,799,409},-27,.96f);
    panel(city,side*25,-1,446,side*84,26,C{799,0,1,409},33,.86f);

    for(int j=0;j<6;j++){
      float z=459+j*14+side*3;
      float w=7+3*rnd(j*31);
      float x=(15+9*rnd(j*8+int(side)))*side-(side<0?w:0);
      float h=14+33*rnd(j*34+int(side));
      C towers[]={C{8,86,44,262},C{322,116,366,284},C{615,110,659,278},C{418,130,470,287}};
      int kind=(j+int(side)+1)%4;
      box(city,x,0,z,w,h,w,towers[kind],.87f);
      for(int k=0;k<2;k++){
        float X=side*(32+12*k+5*rnd(j+13))-(side<0?w:0);
        float H=18+26*rnd(j+side*7+k*13);
        box(city,X,0,z-6,w,H,w,towers[(kind+k+2)%4],.81f);
      }
      box(city,x+.22f*w,h,z+1,w*.56f,1.2f,w*.58f,C{231,270,282,308},.85f);
    }
  }
  // Lower Manhattan is on land, with a low waterfront in front of the towers.
  panel(city,-77,-1,432,149,13,C{3,295,798,410});
  box(city,-145,.25f,431,290,.91f,150,C{5,378,787,405});
  for(int j=0;j<9;j++){
    float z=445+10*j;
    for(float side:{-1.f,1.f})
      box(city,side*10-4,1,z,8,6+13*rnd(j+int(side)),7,C{270,288,311,387});
  }
  tower();
}
void office(){
  // Reproject the painted office on a desk plane, monitor and window return.
  // Keep the monitor perpendicular to the optical axis for the DOM handoff.

  auto interior=[](float u,float v){
    float offset=.006f*fade(150,0,u)+.006f*fade(561,798,u);
    offset-=.019f*fade(288,449,v);
    offset-=.018f*fade(242,174,u)*fade(62,142,v);
    float ratio=(.205f+offset)/.205f;
    // Extend the outer frame only, keeping straight window mullions.
    float X=u-399.5f,Y=202-v;
    X*=1+.52f*fade(322,400,abs(X));
    Y*=1+.58f*fade(160,202,Y)+.46f*fade(-193,-248,Y);
    return V{X*.0005f*ratio,43+Y*.0005f*ratio,535.32f+offset};
  };
  for(int i=0;i<48;i++)for(int j=0;j<32;j++){
    float u=800.f*i/48,v=450.f*j/32,U=800.f*(i+1)/48,B=450.f*(j+1)/32;
    quad(desk,interior(u,v),interior(U,v),interior(U,B),interior(u,B),C{u,v,U,B});
  }

}
// Depth-tested billows, dust and practical lights.
void haze(V p,float size,C tint,float strength){
  V d=p-eye;
  float z=dot(d,frontDir);
  if(z<.32f||z>fogEnd)return;
  float x0=W*.5f+dot(d,rightDir)*F/z,y0=H*.5f-dot(d,upDir)*F/z,r=F*size/z;
  float opacity=strength*(1-fade(fogStart,fogEnd,z));
  for(int y=max(0,int(y0-r));y<=min(H-1,int(y0+r));y++)
    for(int x=max(0,int(x0-r));x<=min(W-1,int(x0+r));x++){
      int i=y*W+x;
      if(depth[i]*z>1.02f)continue;
      float a=(x-x0)/r,b=(y-y0)/r,w=sat(1-a*a-b*b);
      rgb[i]+=(tint-rgb[i])*(w*w*opacity);
    }
}
void effects(){
  if(eye.z<305){
    float trainX=23*(timeSec-4.86f);
    for(int j=0;j<45;j++){
      float age=fmodf(timeSec*.55f+j/45.f,1.f);
      haze(V{trainX-4-54*age,24+sqrtf(age)*11+2*rnd(j),301},1.5f+age*7,C{108,89,83,255},.72f*(1-age));
    }
    haze(V{trainX-1.7f,22.2f,301},1.2f,C{335,242,118,255},.82f);
  }
  if(eye.z>240&&eye.z<390)haze(V{-31.5,44,394.5},2.6f,C{255,202,83,255},.48f);
  if(eye.z>533.00f && timeSec<12.62f) {
    // Reflection diminishes as the lens crosses the actual window pane.
    float d=max(.001f,535-eye.z);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
      float u=(x+.5f-W*.5f)*d/F,v=(H*.5f-y-.5f)*d/F;
      if(abs(u)>.479f||abs(v)>.365f)continue;
      C tint=curtain(u,v,d,1);
      float frame=1-fade(.004f,.009f+d/F,abs(abs(u)-.1595f));
      float sx=(x+.5f-W*.5f)*(535.32f-eye.z)/F;
      float sy=(H*.5f-y-.5f)*(535.32f-eye.z)/F;
      float radius=sqrtf(sx*sx+sy*sy*2.7f);
      float focus=fade(11.35f,12.53f,timeSec);
      float clear=focus*(1-fade(.105f,.28f,radius)*(1-fade(12.31f,12.62f,timeSec)));
      float outside=max(abs(sx)/.24f,abs(sy)/.135f);
      clear*=1-fade(.82f,1.12f,outside)*fade(12.62f,12.39f,timeSec);
      tint+=(C{28,34,48,255}-tint)*(fade(11.89f,12.58f,timeSec)*fade(.14f,.26f,radius));
      clear*=1-frame;
      C &p=rgb[y*W+x];
      float glint=expf(-abs(u+.16f-.39f*focus+v*.56f)*12);
      tint+=C{76,42,16,0}*(4*focus*(1-focus)*glint);
      p=tint+(p-tint)*clear;
    }
  }

  for(int j=0;j<1400;j++){
    float z=481*rnd(j);
    if(z<eye.z+1||z>eye.z+35)continue;
    haze(V{bend(z)+26*rnd(j+26)-13,height(z)+15*rnd(j+34)-7,z},.035f,C{255,228,159,255},.42f*fade(1,5,z-eye.z)*fade(35,23,z-eye.z));
  }
}

void finish(){
  // Optical falloff and a small separable bloom on highlights.
  vector<C> tmp(W*H);
  int R=max(1,W/102);
  for(int y=0;y<H;y++){
    C sum={};
    for(int x=-R;x<W;x++){
      auto bright=[&](int k){C p=rgb[y*W+k];return p*sat((p.x+p.y+p.z-530)/152);};
      if(x+R<W)sum+=bright(x+R);
      if(x>R)sum-=bright(x-R-1);
      if(x>=0)tmp[y*W+x]=sum/(2*R+1);
    }
  }
  vector<unsigned char> bytes(W*H*3);
  for(int x=0;x<W;x++){
    C sum={};
    for(int y=-R;y<H;y++){
      if(y+R<H)sum+=tmp[(y+R)*W+x];
      if(y>R)sum-=tmp[(y-R-1)*W+x];
      if(y<0)continue;
      float u=(x-.5f*W)/W,v=(y-.5f*H)/H;
      C p=rgb[y*W+x]+sum*(.19f/(2*R+1));
      p=(p-100)*1.06f+100;
      p*=1-.55f*(u*u+v*v);
      for(int j=0;j<3;j++)bytes[(y*W+x)*3+j]=clamp(p[j],0.f,255.f);
    }
  }
  fwrite(bytes.data(),1,bytes.size(),stdout);
}
void frame(float t){
  timeSec=t;
  camera(t);
  scene.clear();
  sky();horizon=rgb;
  if(eye.z<308){riverbanks();viaduct();}
  for(int i=0;i<32;i++){
    float z=58+154*(i/11)+rnd(i)*26;
    float a=sinf(t*8+i);
    V p={16*sinf(i*31.f)+6*(z/50-t),13+7*rnd(i+31)+a*.25f,z};
    for(float side:{-1.f,1.f})
      triangle(desk,{p,80,410},{p+V{side*1.34f,a*.63f,.25f},100,422},
        {p+V{side*.37f,.16f,.35f},99,395},.9f);
  }
  if(eye.z>122){manhattan();if(eye.z>533.00f)office();}
  if(eye.z<427){
    reflection=rgb;
    draw(true);
    rgb.swap(reflection);
  }
  draw(false);
  if(eye.z<427)water();
  effects();
  // Integrate a short shutter along each pixel's projected optical flow.
  if(t<11.5f) {
    reflection=rgb;
    float speed=t<9.6f?50:(approach(t)-approach(t+.001f))*1000;
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
      int i=y*W+x;
      float travel=min(.12f,depth[i]*speed*.0075f);
      if(travel<.002f)continue;
      float dx=(x-W*.5f)*travel,dy=(y-H*.5f)*travel;
      C sum=rgb[i]*3;
      for(int j=-4;j<=4;j++){
        int a=clamp(int(x+.5f+j*dx*.125f),0,W-1),b=clamp(int(y+.5f+j*dy*.125f),0,H-1);
        sum+=reflection[b*W+a];
      }
      rgb[i]=sum/12;
    }
  }
}
#ifndef FLIGHT_GEOMETRY
int main(int argc,char** argv){
  if(argc!=7)return 1;
  string dir=argv[1];
  W=atoi(argv[2]);H=W*9/16;
  float fps=atof(argv[3]);
  rgb.resize(W*H);depth.resize(W*H);
  for(auto [name,map]:map<string,Map*>{
    {"forest",&forest},{"nile",&nile},{"mills",&mills},{"city",&city},
    {"jungle",&jungle},{"egypt",&egypt},{"rail",&rail},{"harbor",&harbor},{"skyline",&skyline},
    {"desk",&desk},{"ridge",&ridge},
    {"ship",&ship},{"ferry",&ferry},
    {"train",&train}})
    map->read(dir,name);
  // Two stratified shutter samples also cover alternate subpixel positions.
  vector<C> first;
  for(int i=atoi(argv[4]);i<atoi(argv[5]);i+=atoi(argv[6])){
    if(fps>=60){
      jitter=-.22f;
      frame((i-.14f)/fps);
      first=rgb;
      jitter=.22f;
      frame((i+.14f)/fps);
      for(int k=0;k<W*H;k++)rgb[k]=(rgb[k]+first[k])*.5f;
    }else frame(i/fps);
    finish();
  }
}
#endif
