// Closed cross sections in the coordinates of the painted texture. Each ring
// specifies the two visible profile edges, depth and centerline displacement.
struct Ring { float l,t,r,b,radius,z=0; };
struct Sculpture {
  Map& texture;
  V origin;
  float u0,v0,scale,heading,flip;
  V world(float x,float y,float z) const{
    x=(x-u0)*flip;
    return origin+scale*V{x*cosf(heading)+z*sinf(heading),v0-y,z*cosf(heading)-x*sinf(heading)};
  }
  void sweep(initializer_list<Ring> rings,float light=1,float pleat=0,int count=28){
    auto vertex=[&](const Ring& r,float theta){
      float u=cosf(theta),v=sinf(theta);
      float fold=1+pleat*sinf(13*theta+.026f*r.t);
      float x=.5f*(r.l+r.r),y=.5f*(r.t+r.b);
      float dx=.5f*u*(r.r-r.l),dy=.5f*u*(r.b-r.t);
      V p=world(x+fold*dx,y+fold*dy,r.z+v*fold*r.radius);
      float shade=.86f+.21f*u*flip+.14f*abs(v)+.19f*powf(max(0.f,u*flip),6);
      shade*=1+pleat*2.8f*cosf(13*theta+.026f*r.t);
      float tx=x+.87f*dx,ty=y+.87f*dy;
      if(&texture==&jungle){
        if(abs(r.z)==19)tx+=fade(211,232,ty)*((x<125?99:145)+dx*.44f-tx);
        tx-=7*fade(116,157,ty)*fade(212,187,ty)*fade(155,189,tx);
      }
      return Vertex{p,tx,ty,shade};
    };
    for(auto it=rings.begin()+1;it!=rings.end();++it){
      Vertex a=vertex(it[-1],0),b=vertex(*it,0);
      for(int j=1;j<=count;j++){
        float angle=2*pi*j/count;
        Vertex c=vertex(it[-1],angle),d=vertex(*it,angle);
        triangle(texture,a,b,d,light);triangle(texture,d,c,a,light);
        a=c;b=d;
      }
    }
  }
  // Tapered masonry courses, with a separate UV strip for each side.
  void course(float bottom,float top,float w,float cap,C uv,C side){
    auto pt=[&](int j,bool high){
      float r=high?cap:w;
      return world(u0+((j==1||j==2)?r:-r),high?top:bottom,(j<2?-r:r));
    };
    for(int j=0;j<4;j++){
      int k=(j+1)%4;
      quad(texture,pt(j,true),pt(k,true),pt(k,false),pt(j,false),j%2?side:uv,j%2?1.08f:.96f);
    }
    quad(texture,pt(3,true),pt(2,true),pt(1,true),pt(0,true),uv,1.15f);
  }
};

void sauropod(float x,float z,float size,float direction){
  // The far legs are offset along the body and separated across the chest.
  Sculpture s{jungle,V{x,-.75f,z},136,270,size,.30f*direction,direction};
  for(float sign:{1.f,-1.f}){
    float d=sign*19,step=sign*8;
    float shade=sign>0?.68f:1;
    s.sweep({{94,191,113,191,6,d},{89,199,120,199,14,d},{90,216,116,216,13,d},
      {93+step,231,110+step,231,9,d},{92+step,248,105+step,248,7,d},
      {89+step,265,104+step,265,8,d},{88+step,273,107+step,273,9,d}},shade);
    s.sweep({{143,188,158,189,7,d},{141,197,164,197,13,d},{140,213,159,213,10,d},
      {139-step,232,157-step,232,8,d},{140-step,253,154-step,253,7,d},
      {139-step,265,154-step,265,8,d},{138-step,273,158-step,273,10,d}},shade);
  }
  // One continuous surface from tail tip to muzzle.
  float swish=19*sinf(timeSec*1.55f);
  float nod=4*sinf(1.85f*timeSec+direction);
  s.sweep({{1,253,1,255,1,swish-16},{31,236,35,249,6,swish*.52f-8},
    {57,215,65,236,10,-6},{79,194,92,229,18,-2},{91,183,108,229,24},
    {111,171,128,233,29},{131,161,149,229,31},{151,154,172,214,28},
    {163,146,189,195,23},{177,127,199,167,17},{190,108,211,139,14,1},
    {201,88,220,112,12,3},{214,70,231,89,11,5},{229,56,241,75,10,7},
    {244,46,252,64,9,9+nod*.25f},{259,41,262,59,9,10+nod*.5f},
    {276,39,276,58,10,11+nod},{286,41,284,60,10,11+nod},
    {297,45,290,61,8,11+nod},{303,53,295,64,7,11+nod},
    {307,60,301,66,4,11+nod},{306,64,304,66,1,11+nod}},1.04f,0,40);
}

void libertyIsland(){
  Sculpture s{harbor,V{-31,0,396},130,396,.127f,.12f,1};
  // Low island with a stone quay and an irregular tree line.
  V center={-38,0,395};
  auto shore=[&](float a,float h){
    float r=1+.027f*cosf(10*a);
    return center+V{30*r*cosf(a),h,20*r*sinf(a)};
  };
  for(int i=0;i<100;i++){
    float a=i*.02f*pi,b=(i+1)*.02f*pi;
    quad(harbor,shore(a,1.45),shore(b,1.45),shore(b,-.4),shore(a,-.4),C{67,404,84,416},.9f);
    V outer=shore(a,1.49),next=shore(b,1.49);
    V inner=outer+(center-outer)*.105f,far=next+(center-next)*.105f;
    inner.y=far.y=1.5f;
    quad(harbor,outer,next,far,inner,C{137,341,168,346},1.22f);
    quad(harbor,outer,next,next-V{0,.15f,0},outer-V{0,.15f,0},C{101,259,117,262});
    V rail={0,.27f,0};
    quad(harbor,outer+rail,next+rail,next+rail*.85f,outer+rail*.85f,C{107,251,118,253},.63f);
    box(harbor,outer.x,outer.y,outer.z,.052f,.31f,.052f,C{102,247,105,252});
    if(i%5==0){
      box(harbor,inner.x,inner.y,inner.z,.067f,.83f,.067f,C{102,247,105,252},.49f);
      box(harbor,inner.x-.04f,inner.y+.8f,inner.z-.04f,.15f,.17f,.15f,C{125,48,127,51},1.9f);
    }
    triangle(harbor,{center+V{0,1.45,0},267,373},{shore(a,1.45),267+12*cosf(a),375+6*sinf(a)},
      {shore(b,1.45),267+12*cosf(b),375+6*sinf(b)},.92f);
  }
  for(int i=0;i<40;i++){
    float a=1.38f+i*.116f,r=.6f+.22f*rnd(i);
    V p=center+V{29*cosf(a)*r,1.43f,19*sinf(a)*r};
    float h=2+6*rnd(i+57);
    box(harbor,p.x-.23f,p.y,p.z,.47f,h*.55f,.43f,C{35,369,38,396},.68f);
    Sculpture tree{harbor,p,36,355,h/72,0,1};
    tree.sweep({{36,284,36,284,0},{14,290,58,290,23},{4,306,68,306,33},
      {8,325,64,325,29},{30,338,42,338,5}},.87f+.25f*rnd(i+14),.073f,18);
  }
  s.course(386,345,94,91,C{129,347,224,381},C{231,348,271,373});
  s.course(345,340,95,95,C{152,341,224,348},C{213,342,265,348});
  s.course(340,325,57,52,C{118,314,171,326},C{121,310,162,322});
  s.course(325,301,45,38,C{83,304,121,323},C{123,307,168,324});
  s.course(301,300,40,40,C{119,304,163,307},C{119,304,163,307});
  s.course(300,264,36,34,C{92,263,121,299},C{125,263,163,299});
  s.course(264,258,39,39,C{93,257,121,264},C{122,258,166,265});
  s.course(258,244,34,34,C{93,245,120,257},C{122,245,159,258});
  s.course(244,239,35,35,C{100,239,160,244},C{100,239,160,244});
  // Pleated copper robe, draped sleeve, tablet and separate head.
  s.sweep({{101,241,152,241,24},{105,221,152,221,22},{114,196,151,196,20},
    {112,175,151,175,18},{116,155,149,155,15},{115,136,150,136,14},
    {122,125,144,125,10},{130,121,140,121,6}},1,.069f,56);
  s.sweep({{113,163,130,164,11,-7},{110,145,129,146,11,-8},{112,125,129,127,9,-8},
    {116,111,125,111,5,-9},{118,86,125,86,3.6f,-11},{118,72,127,72,4,-11}});
  s.sweep({{144,157,157,162,8,-4},{147,172,158,172,7,-9},{152,158,162,158,6,-11}});
  quad(harbor,s.world(154,143,-14),s.world(167,149,-14),s.world(159,166,-14),
       s.world(146,159,-14),C{154,148,161,158});
  s.sweep({{130,128,141,128,6},{128,118,145,118,8},{127,110,145,110,9},
    {128,103,145,103,8},{133,99,140,99,5}});
  s.sweep({{125,109,147,109,10},{127,104,145,104,9}},.9f);
  for(int j=-3;j<=3;j++){
    float angle=j*.45f;
    V base=s.world(136+8*sin(angle),108-7*cos(angle),-2);
    V tip=s.world(136+21*sin(angle),108-19*cos(angle),-4);
    V across={.23f*cosf(angle),-.23f*sinf(angle),0};
    triangle(harbor,{base-across,135,107},{tip,139,103},{base+across,144,108},1.35f);
  }
  s.sweep({{119,79,125,79,3,-11},{120,66,126,66,3,-11},{115,61,131,61,8,-11},
    {115,57,131,57,8,-11},{119,55,128,55,4,-11}});
  s.sweep({{118,56,129,56,5,-11},{120,49,130,49,4,-11},{129,43,130,43,.4f,-11}},1.48f);
}

// Broken rock shelves in front of the transition between the two valleys.
void outcrop(int side,float start,float radius){
  for(int i=0;i<28;i++){
    float z=start+i*1.34f;
    float size=.035f+.13f*rnd(i+77)*fade(0,10,i)*fade(28,16,i);
    Sculpture rock{jungle,{bend(z)+side*(radius+3*rnd(i)+.064f*(i-13)*(i-13)),-.45f,z},
      242,382,size,2*rnd(i+46),1};
    rock.sweep({{220,383,265,383,23},{221,372,259,372,20},{229,361,252,361,12},
      {237,358,239,358,1}},.78f+.24f*rnd(i+90),.09f,13);
  }
}
