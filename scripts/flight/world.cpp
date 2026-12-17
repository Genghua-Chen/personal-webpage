#include <array>
// Build the WebGL scene with the same coordinate system and painted materials
// as the offline fallback. Units increase toward Manhattan along +Z.
#define FLIGHT_GEOMETRY
#include "render.cpp"
#include <cstdint>

Map *materials[]={&jungle,&egypt,&rail,&harbor,&skyline,&desk,&forest,&nile,&mills,&city,&glass};
struct Packed {
  float x,y,z;
  uint16_t u,v;
  uint8_t material,brightness,rig,pad;
};
static_assert(sizeof(Packed)==20);
void flush(int rig=0){
  for(auto &f:scene){
    int m=find(begin(materials),end(materials),f.tex)-begin(materials);
    if(m==11){fprintf(stderr,"Undefined material\n");exit(1);}
    for(auto a:{f.a,f.b,f.c}){
      // Glass coordinates are reconstructed from world position in the shader.
      Packed v{a.p.x,a.p.y,a.p.z,uint16_t(clamp(a.u*80,0.f,65535.f)),
        uint16_t(clamp(a.v*144,0.f,65535.f)),uint8_t(m),
        uint8_t(clamp(a.shade*f.light*112,0.f,255.f)),uint8_t(rig),0};
      fwrite(&v,sizeof(v),1,stdout);
    }
  }
  scene.clear();
}
void block(Map &m,V p,V dims,C uv,float k=1){
  auto [x,y,z]=array<float,3>{p.x,p.y,p.z};
  box(m,x,y,z,dims.x,dims.y,dims.z,uv,k);
  panel(m,x+dims.x,y,z+dims.z,-dims.x,dims.y,uv,0,.81f*k);
}
void drum(Map &m,V p,float a,float b,float h,C uv,float k=1,int n=12){
  auto point=[&](int j,float r){return V{r*cosf(2*pi*j/n),0,r*sinf(2*pi*j/n)};};
  for(int j=0;j<n;j++){
    V u=p+V{0,h,0},A=u+point(j,b),B=u+point(j+1,b);
    quad(m,A,B,p+point(j+1,a),p+point(j,a),uv,k*(.88f+.24f*cosf(2*pi*j/n)));
    triangle(m,{u,uv.x,uv.y},{A,uv.z,uv.w},{B,uv.x,uv.w},k*1.14f);
  }
}
void palm(V p,float scale){
  drum(jungle,p,.31f*scale,.19f*scale,8*scale,C{35,105,40,147},.93f,8);
  for(int j=0;j<14;j++){
    float a=j*2.4f;
    V dir={cosf(a),0,sinf(a)},side={-dir.z,0,dir.x};
    float reach=3.8f+1.6f*rnd(j),lift=1.7f+3*rnd(j+74);
    auto tip=[&](float t,float sign){
      float w=sinf(pi*t)*.6f*sign;
      return p+scale*(dir*(reach*t)+side*w+V{0,8+t*(lift-4.1f*t)-abs(w)*.5f,0});
    };
    for(float s:{-1.f,1.f})for(int i=0;i<5;i++){
      float u=i*.2f,v=u+.2f;
      quad(jungle,tip(u,0),tip(v,0),tip(v,s),tip(u,s),
        C{6+u*54,15,6+v*54,34},s<0?1.22f:.83f);
    }
  }
}
void valley(){
  for(int side:{-1,1}){
    for(int j=0;j<20;j++){
      float z=j*7-6,h=20+16*rnd(j*side+7);
      Sculpture cliff{forest,{side*(49+5*rnd(3*j)),0,z},400,414,h/264,.4f*j,1};
      cliff.sweep({{401,132,401,132,2},{363,151,450,151,41},{332,199,478,199,82},
        {314,290,497,290,93},{299,427,514,427,112}},.86f,.074f,12);
    }
    for(int j=0;j<22;j++){
      float z=4.9f*j+6+side*4,x=bend(z)+side*(27+9*rnd(43*j+side));
      if((side<0&&abs(z-63)<10)||(side>0&&abs(z-101)<12))x+=side*7;
      float size=.07f+.21f*rnd(37*j+side);
      Sculpture b{jungle,{x,-.8f,z},242,382,size,2*rnd(j+46),1};
      b.sweep({{220,387,265,387,23},{221,372,259,372,20},{229,361,252,361,12},
        {237,358,239,358,1}},.8f+.27f*rnd(j),.13f,11);
      if(j%3!=0)palm(V{x,0,z},.9f+1.4f*rnd(65+j*side));
      Sculpture tree{forest,{x+side*6,0,z},420,287,.09f+.11f*rnd(j*71+side),.36f*j,1};
      tree.sweep({{419,205,422,205,1},{403,210,437,210,18},{386,228,454,228,32},
                  {390,267,450,267,29},{412,302,428,302,9}},.95f,.12f,12);
    }
  }
  outcrop(-1,83,18);outcrop(1,95,20);
  flush();
  sauropod(bend(63)-18,63,.103f,1);flush(1);
  sauropod(bend(101)+18,101,.081f,-1);flush(2);
}
void waterfront(int side,bool industrial){
  Map &m=industrial?mills:nile;
  float z0=industrial?206:114;
  float radius=(industrial?15:19)+side*1.8f;
  C stone=industrial?C{350,382,486,422}:C{318,383,460,412};
  C trim=industrial?C{366,273,410,283}:C{39,144,87,157};
  C wall=industrial?C{365,203,467,346}:C{350,170,505,301};
  for(int i=0;i<11;i++){
    float z=z0+8*i;
    if(side>0&&!industrial&&i>1)continue;
    float h=7+13*rnd(i+side+12);
    V p={side*39.f-6.f,0,z};
    block(m,p,V{12,h,7.6f},wall,.91f);
    block(m,p+V{-.2f,h,0},V{12.4f,.57f,7.8f},trim);
    if(industrial&&i%3==0)drum(m,p+V{5,h,4},1.14f,.72f,14,C{132,74,142,150});
  }
  for(int j=0;j<7;j++){
    float z=z0+13*j,near=side*radius;
    float x=near+(side<0?-20:0);
    block(m,V{x,-.5f,z},V{20,2.1f,13},stone);
    float h=industrial?8+11*rnd(j+side):4+8*rnd(j*side+33);
    float w=9+2.9f*rnd(j+16);
    float f=near+side*(4+3*rnd(18+j+side));
    float left=f-(side<0?w:0);
    if(!industrial&&side>0&&(j==2||j==3||j==5)){
      palm(V{near+side*3,1.6f,z+6},.91f);
      continue;
    }
    V base={left,1.6f,z+.25f};
    if(industrial&&j%2==0)wall=C{31,171,133,337};
    else if(industrial)wall=C{365,203,467,346};
    else wall=j%2==0?C{39,147,169,299}:C{350,170,505,301};
    block(m,base,V{w,h,12},wall,1.09f);
    block(m,base+V{-.23f,h-.36f,-.24f},V{w+.46f,.63f,12.48f},trim,1.08f);
    // Continuous paving, stairs, bollards and overhanging landing stages.
    for(int n=0;n<4;n++){
      V p={near,0,z+.5f+3.25f*n};
      drum(m,p,.16f,.14f,2.05f,stone,.72f,7);
      if(industrial && n%2==0){
        V lamp=p+V{side*.66f,1.6f,0};
        drum(rail,lamp,.088f,.056f,3.5f,C{61,204,64,235},.62f,6);
        drum(rail,lamp+V{0,3.46f,0},.17f,.28f,.52f,C{58,139,65,156},1.98f,6);
        drum(rail,lamp+V{0,3.98f,0},.34f,.04f,.31f,C{57,109,65,120},.7f,6);
      }
      if(j%3==1)block(m,p+V{side>0?-3.4f:0,1.29f,0},V{3.4f,.24f,3.23f},trim,.82f);
    }
    if(industrial){
      // Slate gables, projecting brick piers and smokestacks.
      V e=base+V{0,h+.24f,0},ridgeLine=e+V{0,3.4f,6},across={w,0,0},back={0,0,12};
      for(V end:{e,e+back})quad(m,end,end+across,ridgeLine+across,ridgeLine,C{78,151,112,176},.69f);
      for(V d:{V{0,0,0},across})triangle(m,{e+d,369,191},{e+d+back,458,191},{ridgeLine+d,398,146});
      for(int k=0;k<=4;k++)block(m,V{f-.17f,1.6f,z+.14f+3*k},V{.34f,h,.29f},C{359,195,364,340});
      if(j%2==0){
        V p=base+V{w*.55f,h,8};
        float rise=7+9*rnd(j+6);
        drum(m,p,1.08f,.64f,rise,C{132,74,142,150},.96f);
        drum(m,p+V{0,rise-.52f,0},.8f,.8f,.55f,trim);
      }
    }else{
      for(int k=0;k<5;k++){
        V p={f-side*1.6f,1.6f,z+1.1f+k*2.57f};
        drum(egypt,p,.58f,.44f,h-.7f,C{38,54,55,108});
        drum(egypt,p+V{0,h-1.1f,0},.44f,.81f,1.1f,C{23,24,65,49});
      }
      block(nile,V{f-(side>0?2.6f:.25f),h+1.57f,z+.15f},V{2.85f,.52f,12.28f},trim);
      if(j%2==0)palm(V{near+side*1.76f,1.55f,z+2},.98f+.34f*rnd(j));
    }
  }
}
void boat(V p,float s,bool steamer){
  auto pt=[&](float x,float y,float z){return p+s*V{x+.48f*z,y,z-.48f*x};};
  Map& m=steamer?harbor:egypt;
  C hull=steamer?C{607,312,690,321}:C{622,392,671,403};
  for(int j=0;j<14;j++){
    auto r=[](float i){return powf(max(0.f,sinf(pi*i/14)),.64f);};
    auto rail=[&](float i,float side){return pt(side*r(i),1.12f-.25f*r(i),i*.5f);};
    for(float side:{-1.f,1.f}){
      quad(m,rail(j,side),rail(j+1,side),pt(side*.65f*r(j+1),-.24f,(j+1)*.5f),
           pt(side*.65f*r(j),-.24f,j*.5f),hull,side>0?1:.78f);
    }
    quad(m,rail(j,1),rail(j,-1),rail(j+1,-1),rail(j+1,1),hull,1.54f);
  }
  if(steamer){
    for(int i=0;i<3;i++){
      float w=.88f-.12f*i;
      for(float side:{-w,w})
        quad(m,pt(side,1.53f+i*.6f,1+i*.45f),pt(side,1.53f+i*.6f,6),pt(side,.9f+i*.6f,6),
          pt(side,.9f+i*.6f,1+i*.45f),C{604,298,678,309},1.23f);
      quad(m,pt(-w,1.53f+i*.6f,1+i*.45f),pt(w,1.53f+i*.6f,1+i*.45f),pt(w,.9f+i*.6f,1+i*.45f),
           pt(-w,.9f+i*.6f,1+i*.45f),C{615,297,641,310});
      quad(m,pt(-w,1.53f+i*.6f,1+i*.45f),pt(w,1.53f+i*.6f,1+i*.45f),pt(w,1.53f+i*.6f,6),pt(-w,1.53f+i*.6f,6),hull);
    }
    drum(m,pt(0,2.7,4),.31f*s,.31f*s,1.24f*s,hull);
  }else{
    drum(m,pt(0,.86f,3.5f),.08f*s,.045f*s,7.4f*s,hull);
    auto sail=[&](float u,float v){
      float a=u*(1-v);
      return pt(-2.46f+4.72f*(a+v),1.52f+6.45f*v+.46f*a,3.5f-1.21f*sinf(pi*u)*(1-v)+.68f*u);
    };
    for(int i=0;i<14;i++)for(int j=0;j<10;j++){
      float u=i/14.f,v=j*.1f;
      quad(m,sail(u,v),sail(u+1/14.f,v),sail(u+1/14.f,v+.1f),sail(u,v+.1f),
        C{641+u*18,348-v*43,642+u*18,344-v*43},.72f+.42f*u);
    }
  }
}
void downtown(){
  C faces[]={C{6,87,42,244},C{325,119,371,282},C{616,115,652,260},C{416,142,459,237}};
  C brick[]={C{140,264,184,351},C{492,329,537,395},C{409,289,443,375}};
  C ledge={330,117,370,123};
  block(city,V{-147,-1,431},V{294,2.4f,190},C{3,392,797,406});
  for(int side:{-1,1})for(int j=0;j<12;j++){
    int seed=j*35+side+4;
    float x=side*(j*11+6)-4.8f;
    float height=5+7*rnd(seed);
    block(city,V{x,1,434},V{9.7f,height,10},brick[j%3]);
    block(city,V{x-.1f,height+.95f,433.85f},V{9.9f,.34f,10.3f},ledge);
    for(int k=0;k<10;k++){
      int id=seed*379+75*k;
      float w=7+3*rnd(id),z=450+15*k+3*rnd(id+1);
      if(j<1&&k>=5&&k<=6)continue;
      float h=9+(j?36.f:10.f)*rnd(id+67)+k*.89f;
      if(k<2)h*=.55f;
      if(j==1&&k>4&&k<8)h*=.61f;
      if(j>=3&&k>=4)h+=21*rnd(id+19);
      C uv=k<2?brick[id%3]:faces[id%4];
      int bands=max(1,int(h/(k<2?9:16)));
      for(int n=0;n<bands;n++)
        block(city,V{x,1+h*n/bands,z},V{w,h/bands,w},uv,1.04f+.08f*rnd(id+n));
      block(city,V{x-.1f,h+.9f,z-.1f},V{w+.2f,.35f,w+.2f},ledge);
      block(city,V{x+w*.12f,h+1,z+w*.12f},V{w*.76f,h*.13f,w*.76f},C{20,107,43,146});
      if(j<5){
        for(int l=1;l<6;l++){
          block(city,V{x+l*w/6,1,z-.12f},V{.135f,h,.16f},C{45,97,47,222},1.12f);
        }
        for(int l=1;l<4;l++)block(city,V{x-.075f,1+h*l/4,z-.15f},V{w+.15f,.18f,w+.24f},ledge,.85f);
      }
      if(h>38)drum(city,V{x+w*.5f,1.12f*h+1,z+w*.5f},.09f,.025f,3.8f,ledge);
    }
  }
  tower();
}
int main(){
  valley();
  for(int side:{-1,1}){
    waterfront(side,false);
    waterfront(side,true);
  }
  for(int j=0;j<3;j++){
    pyramid(bend(175+33*j)+67,175+33*j,32-2*j);
    float z=127+j*41.f;
    boat(V{bend(z)+(j%2?-7:5),0,z},1,false);
  }
  // Keep the vault, replace the cutout locomotive with a solid engine.
  viaduct(false);
  flush();
  for(int j=0;j<10;j++)
    block(rail,V{-14.f*j-14,19,301},V{13.8f,4.4f,3.4f},C{114,72,262,106});
  block(rail,V{0,19,301},V{13,4.6f,3.4f},C{448,68,633,107});
  drum(rail,V{10,23,302.6f},.54f,.87f,1.4f,C{537,65,549,74});
  flush(3);
  libertyIsland();flush(7);
  downtown();
  flush();
  boat(V{21,0,367},2.1f,true);boat(V{-37,0,425},1.6f,true);flush(4);
  office();flush(5);
  // A flock with articulated wings. Store the wing distance as a UV offset.
  for(int j=0;j<38;j++){
    V p={31*rnd(j)-16,13+9*rnd(j+12),j<17?65+76*rnd(j+2):352+46*rnd(j+2)};
    for(float side:{-1.f,1.f}){
      Vertex a={p,80,410},b={p+V{.72f*side,.25f,.17f},81,415};
      Vertex c={p+V{1.58f*side,.16f,.56f},82,418},d={p+V{.52f*side,.19f,.47f},81,421};
      triangle(desk,a,b,d,.59f);triangle(desk,b,c,d,.68f);
    }
  }
  flush(6);
}
