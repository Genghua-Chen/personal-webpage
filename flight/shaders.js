const header = `#version 300 es
precision highp float;
precision highp sampler2DArray;
uniform sampler2DArray maps;
uniform mat3 basis;
uniform vec3 eye;
uniform float t, mirror, dawn, urban, clipNear, inspect, radius;
vec3 paint(float id,vec2 uv){
  return texture(maps,vec3(uv/vec2(800.,450.),id)).rgb;
}
float hash(vec2 p){
  vec3 a=fract(p.xyx*vec3(.1031,.103,.0973));
  a+=dot(a,a.yzx+33.33);
  return fract((a.x+a.y)*a.z);
}
float noise(vec2 p){
  vec2 i=floor(p),f=fract(p);
  f=f*f*(3.-2.*f);
  return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),
    mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
vec3 haze(){return mix(vec3(1,.82,.615),vec3(1,.69,.5),urban);}
float fog(float z){return smoothstep(25.+urban*43.,155.+urban*211.,z);}
vec3 skyTex(float id,vec2 uv){
  return textureLod(maps,vec3(uv/vec2(800.,450.),id),0.).rgb;
}
vec3 clouds(vec3 d){
  float a=atan(d.x,d.z), h=max(0.,d.y/length(d.xz));
  if(inspect>0.)a=.63*sin(a*1.36);
  vec3 c=skyTex(1.,vec2(224.+108.*tanh(a*1.54),140.-139.*tanh(h*2.2)));
  c=mix(c,skyTex(0.,vec2(414.+96.*tanh(a*1.44),193.-192.*tanh(h*1.67))),dawn);
  vec3 evening=skyTex(3.,vec2(269.+a*146.,128.-127.*tanh(h*2.5)));
  c=mix(c,evening,urban);
  c=mix(c,vec3(.095,.225,.345),smoothstep(.5,1.21,h));
  return mix(haze(),c,smoothstep(-.02,.145,h));
}
// Sheared orthographic projection follows sunlight onto the ground.
vec3 lightSpace(vec3 p){
  return vec3((p.xz-p.y*vec2(.62,.88)-vec2(0,round(eye.z)+39.))/76.,.8-p.y*.016);
}
vec3 pane(vec2 xy,float z,float facet){
  vec2 grid=xy/vec2(.319,.81)+.5;
  vec2 edge=abs(fract(grid+.5)-.5)*vec2(.319,.81);
  float id=hash(floor(grid+.5));
  vec2 a=(xy-vec2(eye.x,eye.y-43.))/z+(id-.5)*.0035;
  a.x+=(facet-1.)*1.4;
  vec3 sky=paint(3.,vec2(258.-122.*tanh(a.x*1.75),118.-104.*tanh((a.y+.08)*2.6)));
  float scale=min(1.4,1.+z*.008);
  vec3 roofs=paint(9.,vec2(376.+313.*tanh(a.x*1.38)*scale,clamp(87.-411.*(a.y+.01)*scale,0.,409.)));
  sky=mix(sky,roofs,(1.-smoothstep(.79,.93,min(roofs.r,roofs.g)))*smoothstep(-.39,-.11,a.y));
  sky=mix(vec3(.16,.29,.39),sky,smoothstep(-.49,-.26,a.y));
  vec3 c=mix(sky*vec3(.68,.73,.79)+vec3(.04,.075,.11),
    paint(4.,vec2(399.+clamp(xy.x*7.,-43.,43.),273.-xy.y*4.4)),smoothstep(5.,54.,z));
  c*=facet*(.95+.09*id);
  if(id>.94)c+=vec3(.23,.14,.06)*(1.-smoothstep(.25,.32,edge.y));
  float px=z/840.;
  c*=mix(.44,1.,smoothstep(.012,.054+px,edge.y));
  return mix(vec3(.125,.17,.206),c,smoothstep(.003,.008+px,edge.x));
}
`;

export const vertex = header+`
layout(location=0) in vec3 position;
layout(location=1) in vec2 tex;
layout(location=2) in vec4 tag;
uniform bool shadowPass;
out vec3 world;
out vec2 uv;
out float light;
flat out float mat,rig;
void main(){
  vec3 p=position;
  mat=tag.x;
  light=tag.y/112.;
  uv=tex/vec2(80,144);
  if(tag.z==1.||tag.z==2.){
    float s=tag.z==1.?1.:-1.;
    float neck=smoothstep(6.,18.,p.y);
    p.z+=neck*.53*sin(1.73*t+s);
    p.y+=neck*.44*cos(1.73*t+s);
    p.z+=s*1.36*sin(t*1.6)*smoothstep(4.,12.,-s*(p.x+(s>0.?13.9:-19.3)));
  }
  if(tag.z==3.)p.x+=23.*(t-4.86)-13.;
  if(tag.z==4.){p.x+=1.2*(t-7.);p.y+=.09*sin(2.1*t);}
  if(tag.z==6.){
    p.y+=(uv.x-80.)*.245*sin(t*6.6+position.z*.64);
    p.x+=4.*(position.z/50.-t);
  }
  // Keep intervening scenery behind the inspected model as the lens orbits.
  rig=tag.z;
  world=p;
  if(shadowPass){gl_Position=vec4(lightSpace(p),1);return;}
  p.y*=mirror;
  vec3 q=(p-eye)*basis;
  gl_Position=vec4(q.xy*vec2(1.075,1.911111),q.z-2.*clipNear,q.z);
}
`;
export const shadow = `#version 300 es
precision highp float;
void main(){}
`;
export const surface=header+`
in vec3 world;
in vec2 uv;
in float light;
flat in float mat,rig;
uniform highp sampler2DShadow shadowMap;
out vec4 color;
void main(){
  float z=1./gl_FragCoord.w;
  if(inspect>0.&&rig!=inspect&&z<radius+6.)discard;
  if(world.y<0.||z>368.)discard;
  vec3 c;
  if(mat==10.){
    vec2 pt=world.xy-vec2(0,43);
    if(eye.z>532.8&&abs(pt.x)<.479&&abs(pt.y)<.365)discard;
    c=pane(pt,z,light);
  }else{
    c=paint(mat,uv);

    vec3 n=normalize(cross(dFdx(world),dFdy(world)));
    if(mirror<0.)n=-n;
    float sun=max(0.,dot(n,normalize(vec3(.62,1,.88))));
    vec3 coord=lightSpace(world)*.5+.5;
    float vis=texture(shadowMap,coord-vec3(0,0,.0017));
    float weight=1.-smoothstep(.4,.49,max(abs(coord.x-.5),abs(coord.y-.5)));
    vis=mix(1.,vis,weight);
    if(mat==0.&&uv.y>350.){
      vec2 granite=vec2(world.x+.37*world.y,world.z+.82*world.y);
      c=mix(c,paint(0.,vec2(328.,405.)+vec2(32.,28.)*sin(granite*.58)),.37);
      c*=.73+.47*noise(granite*4.)+.11*noise(granite*21.);
    }
    if(mat!=5.){
      c*=light*mix(vec3(.71,.78,.87),vec3(1.02,1.,.97),vis);
      c+=c*sun*vis*vec3(.29,.21,.13);
      float rim=pow(1.-abs(dot(normalize(eye-world),n)),4.);
      c+=vec3(.24,.15,.06)*rim*vis*sun;
      if(mat==0.&&uv.x<310.&&uv.y<272.){
        // Micro-relief follows the neck, including surfaces facing away from camera.
        vec2 scales=vec2(atan(n.z,n.x)*14.+world.y,world.y*10.);
        c*=.91+.18*noise(scales);
      }
    }
  }
  vec3 dir=world-eye;
  vec3 atmosphere=mix(haze(),clouds(dir),smoothstep(.44,1.,fog(z)));
  color=vec4(mix(c,atmosphere,fog(z)),1.);
}
`;
export const fullscreen=`#version 300 es
out vec2 st;
void main(){
  st=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
  gl_Position=vec4(st*2.-1.,0.,1.);
}
`;
export const composite=header+`
in vec2 st;
uniform sampler2D scene,reflection,depthMap;
out vec4 color;
void main(){
  vec2 uv=st-.5;
  vec2 lens=uv/vec2(.5375,.9555556);
  vec3 d=basis*vec3(lens,1.);
  float z=clipNear/max(1.e-7,1.-texture(depthMap,st).x);
  vec4 raw=texture(scene,st);
  vec3 c=raw.rgb;
  if(raw.a<.5)c=clouds(d);
  float distanceToWater=-eye.y/min(-.00001,d.y);
  if(d.y<0.&&distanceToWater<z&&(eye.z<431.||inspect>0.)){
    vec2 p=eye.xz+d.xz*distanceToWater;
    float w=noise(p*vec2(.61,1.12)+vec2(0,t*.52))*.56
      +.3*noise(p*vec2(1.6,3.1)-vec2(.32*t,0))+.14*noise(p*vec2(3,6)-vec2(0,t));
    float slope=(w-.5)*(.38+.62*(1.-smoothstep(9.,65.,distanceToWater)));
    vec4 r=texture(reflection,st+vec2(.27,1.65)*slope*min(.021,.65/distanceToWater));
    vec3 bounce=mix(clouds(d*vec3(1,-1,1)),r.rgb,r.a);
    vec3 deep=mix(vec3(.065,.255,.27),vec3(.065,.18,.28),urban);
    float sun=exp(-abs(d.x+.064)*12.);
    c=mix(deep,bounce,.23+.54*exp(3.9*d.y))*(1.+slope*.36);
    c+=vec3(1,.76,.41)*smoothstep(.16,.43,slope+sun*.23)*(.08+.59*sun);
    vec3 fleck=mix(paint(0.,vec2(421.+112.*d.x,285.+110.*min(1.,-d.y*1.9))),
        paint(3.,vec2(479.+142.*d.x,351.-85.*d.y)),urban);
    c=mix(c,fleck,.26);
    c*=.38+.62*smoothstep(2.,21.,abs(p.y-303.));
    vec2 loc=p.y<82.?vec2(-13.9,63):vec2(19.3,101);
    float radius=length(p-loc)+slope*.7;
    c*=.7+.3*smoothstep(2.,7.,radius);
    c+=vec3(.23,.17,.1)*smoothstep(2.,4.,radius)*(1.-smoothstep(4.,8.,radius))*smoothstep(.49,1.,sin(radius*8.-t*3.));
    c=mix(c,haze(),fog(distanceToWater));
  }else if(z<65.&&t<10.){
    vec2 drift=uv*min(.073,.24/z);
    c=(4.*c+texture(scene,st+drift*.44).rgb+texture(scene,st-drift*.44).rgb
       +texture(scene,st+drift*.18).rgb+texture(scene,st-drift*.18).rgb)*.125;
  }
  if(eye.z>532.8&&t<12.62){
    float dist=max(.001,535.-eye.z);
    vec2 p=lens*dist;
    if(abs(p.x)<.479&&abs(p.y)<.365){
      float f=smoothstep(11.35,12.53,t);
      vec2 s=lens*(535.32-eye.z);
      float rad=length(s*vec2(1.,1.64));
      float a=f*(1.-smoothstep(.105,.28,rad)*(1.-smoothstep(12.31,12.62,t)));
      a*=smoothstep(.004,.009+dist/840.,abs(abs(p.x)-.1595));
      a*=1.-smoothstep(.82,1.12,max(abs(s.x)/.24,abs(s.y)/.135))*(1.-smoothstep(12.39,12.62,t));
      vec3 tint=pane(p,dist,1.);
      tint+=vec3(.3,.165,.06)*4.*f*(1.-f)*exp(-abs(p.x+.16-.39*f+p.y*.56)*12.);
      tint=mix(tint,vec3(.11,.13,.19),smoothstep(11.89,12.58,t)*smoothstep(.14,.26,rad));
      c=mix(tint,c,a);
    }
  }
  if(t>3.&&t<6.04){
    vec3 train=vec3(23.*(t-4.86)-3.,24.4,302.6)-eye;
    vec3 q=d*train.z-train;
    float plume=clamp(-q.x/34.,0.,1.);
    vec2 turb=vec2(q.x*.14+t,q.y*.18-t*.74);
    float steam=noise(turb)+.44*noise(turb*2.1)+.21*noise(turb*4.3);
    float field=abs(q.y-10.*sqrt(plume))/(2.+9.*plume);
    float alpha=(1.-smoothstep(.04,.68,field-steam*.56))*(1.-plume)*(1.-smoothstep(-.1,2.,q.x));
    if(train.z<z+3.&&train.z>0.)c=mix(c,vec3(.27,.24,.23)+.23*steam,.83*alpha);
  }
  vec3 flame=vec3(-31.5,44.,394.5)-eye;
  if(flame.z>0.&&eye.z>245.)c+=vec3(.58,.31,.05)*exp(-length(d*flame.z-flame)*.55);
  c+=max(c-.77,vec3(0))*.27;
  c=(c-.39)*1.058+.39;
  color=vec4(c*(1.-.44*dot(uv,uv*vec2(1.,.32))),1.);
}
`;
