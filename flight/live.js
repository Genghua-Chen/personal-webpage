import {vertex,shadow,surface,fullscreen,composite} from './shaders.js';

const materials = 'jungle egypt rail harbor skyline desk forest nile mills city'.split(' ');
const clamp=(x,a,b)=>Math.max(a,Math.min(x,b));
function fade(a,b,x){
  const u=clamp((x-a)/(b-a),0,1);
  return u*u*(3-2*u);
}
function bend(z){
  return 4.2*Math.sin(z*.028)*fade(299,244,z)+5*Math.sin((z-310)*.025)*fade(310,410,z)*fade(476,409,z);
}
function camera(t,distance,view){
  const z=t<=9.6?50*t:535.32-distance(t);
  const x=bend(z), y=7.3-3.1*fade(0,92,z)+2.6*fade(148,266,z)+36.2*fade(325,472,z);
  const slope=(.078+.05*fade(270,342,z)+.103*fade(308,386,z)*fade(479,399,z))*fade(478,403,z);
  const yaw=(view.target?0:Math.atan((bend(z+45)-x)/45*.46))+view.yaw;
  const pitch=(view.target?0:Math.atan(slope))+view.pitch;
  const a=Math.sin(yaw),b=Math.cos(yaw),c=Math.sin(pitch),d=Math.cos(pitch);
  const eye=view.target?view.target.map((v,i)=>v-[a*d,c,b*d][i]*view.radius):[x+view.x,y,z];
  return {eye,basis:[b,0,-a,-a*c,d,-b*c,a*d,c,b*d]};
}

async function mesh(signal){
  const response=await fetch('flight/world.gz',{signal});
  if(!response.ok)throw Error('Flight mesh unavailable');
  const data=await response.arrayBuffer();
  if(new Uint8Array(data)[0]!==31)return data;
  const stream=new Blob([data]).stream().pipeThrough(new DecompressionStream('gzip'));
  return new Response(stream).arrayBuffer();
}

export async function start({film,signal,distance,project,finish,fallback,capture}){
  const canvas=document.createElement('canvas');
  canvas.addEventListener('webglcontextcreationerror',e=>console.warn(e.statusMessage));
  const gl=canvas.getContext('webgl2',{alpha:false,antialias:false,powerPreference:'high-performance'});
  if(!gl)throw Error('WebGL2 unavailable');
  const studio=new URLSearchParams(location.search).has('studio');
  const view={yaw:0,pitch:0,x:0};
  let frame,mounted=false,stopped=false;
  function dispose(){
    if(stopped)return;
    stopped=true;
    cancelAnimationFrame(frame);
    canvas.remove();
    gl.getExtension('WEBGL_lose_context')?.loseContext();
  }
  signal.addEventListener('abort',dispose,{once:true});
  canvas.addEventListener('webglcontextlost',()=>{
    if(!stopped&&mounted){dispose();fallback();}
  },{signal});

  function program(v,f){
    const p=gl.createProgram();
    for(const [type,src] of [[gl.VERTEX_SHADER,v],[gl.FRAGMENT_SHADER,f]]){
      const sh=gl.createShader(type);
      gl.shaderSource(sh,src);gl.compileShader(sh);gl.attachShader(p,sh);
      gl.deleteShader(sh);
    }
    gl.linkProgram(p);
    if(!gl.getProgramParameter(p,gl.LINK_STATUS)){
      throw Error(gl.getAttachedShaders(p).map(s=>gl.getShaderInfoLog(s)).join(' ')+gl.getProgramInfoLog(p));
    }
    const loc={};
    for(let i=0;i<gl.getProgramParameter(p,gl.ACTIVE_UNIFORMS);i++){
      const name=gl.getActiveUniform(p,i).name;
      loc[name]=gl.getUniformLocation(p,name);
    }
    gl.useProgram(p);
    for(const [i,k] of ['maps','shadowMap','scene','depthMap','reflection'].entries())
      if(loc[k])gl.uniform1i(loc[k],i);
    return {p,loc};
  }
  const [buffer,images]=await Promise.all([mesh(signal),Promise.all(materials.map(async name=>{
    const r=await fetch('flight/'+name+'.webp',{signal});
    return createImageBitmap(await r.blob(),{resizeWidth:1600,resizeHeight:900,resizeQuality:'high'});
  }))]);
  if(signal.aborted||stopped)return;
  if(!buffer.byteLength||buffer.byteLength%60)throw Error('Invalid flight mesh');
  const depthOnly=program(vertex,shadow),solid=program(vertex,surface),post=program(fullscreen,composite);
  gl.bindBuffer(gl.ARRAY_BUFFER,gl.createBuffer());
  gl.bufferData(gl.ARRAY_BUFFER,buffer,gl.STATIC_DRAW);
  for(const [i,n,type,offset] of [[0,3,gl.FLOAT,0],[1,2,gl.UNSIGNED_SHORT,12],[2,4,gl.UNSIGNED_BYTE,16]]){
    gl.enableVertexAttribArray(i);
    gl.vertexAttribPointer(i,n,type,false,20,offset);
  }
  function texture(unit,target,filter){
    gl.activeTexture(gl.TEXTURE0+unit);
    const tex=gl.createTexture();
    gl.bindTexture(target,tex);
    gl.texParameteri(target,gl.TEXTURE_MIN_FILTER,filter);
    gl.texParameteri(target,gl.TEXTURE_MAG_FILTER,filter===gl.NEAREST?filter:gl.LINEAR);
    for(const axis of [gl.TEXTURE_WRAP_S,gl.TEXTURE_WRAP_T])gl.texParameteri(target,axis,gl.CLAMP_TO_EDGE);
    return tex;
  }
  const array=gl.TEXTURE_2D_ARRAY;
  texture(0,array,gl.LINEAR_MIPMAP_LINEAR);
  gl.texStorage3D(array,11,gl.RGBA8,1600,900,images.length);
  images.forEach((img,i)=>{
    gl.texSubImage3D(array,0,0,0,i,1600,900,1,gl.RGBA,gl.UNSIGNED_BYTE,img);
    img.close();
  });
  gl.generateMipmap(array);
  const ext=gl.getExtension('EXT_texture_filter_anisotropic');
  if(ext)gl.texParameterf(array,ext.TEXTURE_MAX_ANISOTROPY_EXT,Math.min(4,gl.getParameter(ext.MAX_TEXTURE_MAX_ANISOTROPY_EXT)));

  function target(w,h,unit){
    const fb=gl.createFramebuffer();
    gl.bindFramebuffer(gl.FRAMEBUFFER,fb);
    function attach(i,format,attachment,filter){
      const tex=texture(i,gl.TEXTURE_2D,filter);
      gl.texStorage2D(gl.TEXTURE_2D,1,format,w,h);
      gl.framebufferTexture2D(gl.FRAMEBUFFER,attachment,gl.TEXTURE_2D,tex,0);
    }
    if(unit===1){
      attach(1,gl.DEPTH_COMPONENT24,gl.DEPTH_ATTACHMENT,gl.LINEAR);
      gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_COMPARE_MODE,gl.COMPARE_REF_TO_TEXTURE);
      gl.drawBuffers([gl.NONE]);gl.readBuffer(gl.NONE);
    }else{
      attach(unit,gl.RGBA8,gl.COLOR_ATTACHMENT0,gl.LINEAR);
      attach(unit+1,gl.DEPTH_COMPONENT24,gl.DEPTH_ATTACHMENT,gl.NEAREST);
    }
    if(gl.checkFramebufferStatus(gl.FRAMEBUFFER)!==gl.FRAMEBUFFER_COMPLETE)throw Error('Incomplete render target');
    return {fb,w,h};
  }
  const width=clamp(Math.ceil(Math.max(innerWidth,innerHeight*16/9)*devicePixelRatio/32)*32,960,1792);
  const height=width*9/16;
  canvas.width=width;canvas.height=height;
  const light=target(2048,2048,1),normal=target(width,height,2),mirror=target(width/2,height/2,4);
  const output={fb:null,w:width,h:height};
  gl.clearColor(0,0,0,0);
  function draw(t){
    const {eye,basis}=camera(t,distance,view);
    function pass({p,loc},{fb,w,h},sign){
      gl.bindFramebuffer(gl.FRAMEBUFFER,fb);
      gl.viewport(0,0,w,h);
      gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
      gl.useProgram(p);
      gl.uniformMatrix3fv(loc.basis,false,basis);
      gl.uniform3fv(loc.eye,eye);
      gl.uniform1f(loc.t,t);
      if(loc.inspect)gl.uniform1f(loc.inspect,view.target?(view.target[2]===63?1:7):0);
      if(loc.radius)gl.uniform1f(loc.radius,view.target?view.radius:0);
      if(loc.mirror)gl.uniform1f(loc.mirror,sign);
      if(loc.shadowPass)gl.uniform1i(loc.shadowPass,p===depthOnly.p);
      if(loc.urban)gl.uniform1f(loc.urban,fade(201,340,eye[2]));
      if(loc.dawn)gl.uniform1f(loc.dawn,1-fade(43,134,eye[2]));
      if(loc.clipNear)gl.uniform1f(loc.clipNear,t<9.6?.13:.003);
      gl.drawArrays(gl.TRIANGLES,0,fb?buffer.byteLength/20:3);
    }
    gl.enable(gl.DEPTH_TEST);
    if(t<10)pass(depthOnly,light,1);
    if(eye[2]<431||view.target)pass(solid,mirror,-1);
    pass(solid,normal,1);
    gl.disable(gl.DEPTH_TEST);
    pass(post,output,1);
    project(t,canvas,studio);
    if(view.target)canvas.style.transform='translateX('+Math.min(0,(innerWidth-innerHeight*16/9)/2)+'px)';
  }
  draw(0);
  if(gl.isContextLost()||gl.getError()!==gl.NO_ERROR)throw Error('GPU setup failed');
  film.prepend(canvas);mounted=true;
  let clock=0,last=0,paused=studio,dirty=true;
  if(capture)return capture(draw,canvas);
  if(studio){
    const bar=document.createElement('div');
    bar.className='flight-tools';
    bar.innerHTML='<button type="button">播放</button><input type="range" min="0" max="14.78" step=".01" value="0" aria-label="时间"><output></output><button type="button">复位</button>';
    const presets=document.createElement('div');
    presets.className='flight-presets';
    presets.innerHTML='<button type="button">恐龙</button><button type="button">自由女神像</button>';
    document.body.append(bar,presets);
    signal.addEventListener('abort',()=>{bar.remove();presets.remove();},{once:true});
    film.classList.add('studio');
    const [play,slider,time,reset]=bar.children;
    const clear=()=>{view.target=null;view.x=view.yaw=view.pitch=0;dirty=true;};
    const inspect=(target,radius,t,yaw,pitch)=>{
      clear();
      Object.assign(view,{target,radius,yaw,pitch});
      clock=t;paused=true;play.textContent='播放';
    };
    presets.children[0].onclick=()=>inspect([-12,11.2,63],34,.58,-.46,.09);
    presets.children[1].onclick=()=>inspect([-31,22,396],59,6.4,-.43,.05);
    window.addEventListener('resize',()=>{dirty=true;},{signal});
    play.onclick=()=>{if(view.target)clear();paused=!paused;play.textContent=paused?'播放':'暂停';if(clock>=14.78)clock=0;};
    slider.oninput=()=>{clock=+slider.value;paused=true;play.textContent='播放';clear();};
    reset.onclick=clear;
    canvas.style.touchAction='none';
    canvas.onpointerdown=e=>canvas.setPointerCapture(e.pointerId);
    canvas.onpointermove=e=>{
      if(!canvas.hasPointerCapture(e.pointerId)||clock>9.6)return;
      view.yaw-=e.movementX*.003;
      view.pitch=clamp(view.pitch+e.movementY*.003,-1.35,1.35);
      if(view.target)view.pitch=clamp(view.pitch,-.64,Math.asin((view.target[1]-1)/view.radius));
      dirty=true;
    };
    canvas.onwheel=e=>{
      e.preventDefault();
      if(view.target){
        const scale=view.target[2]===63?1:2;
        view.radius=clamp(view.radius+e.deltaY*.035,14*scale,37*scale);
        view.pitch=Math.min(view.pitch,Math.asin((view.target[1]-1)/view.radius));
      }else if(clock<9.6)view.x=clamp(view.x+e.deltaY*.025,-13,13);
      dirty=true;
    };
    function tick(now){
      if(!paused){
        clock=Math.min(14.78,clock+Math.min(.06,(now-last)/1000));dirty=true;
        if(clock>=14.78){paused=true;play.textContent='播放';}
        if(clock>=9.6)clear();
      }
      if(dirty){draw(clock);slider.value=clock;time.value=clock.toFixed(2)+'s';dirty=false;}
      last=now;
      if(!stopped)frame=requestAnimationFrame(tick);
    }
    frame=requestAnimationFrame(tick);
  }else{
    function tick(now){
      if(last)clock+=Math.min(.08,(now-last)/1000);
      last=now;
      draw(clock);
      if(clock>=14.8)finish();
      if(!stopped)frame=requestAnimationFrame(tick);
    }
    frame=requestAnimationFrame(tick);
  }
}
