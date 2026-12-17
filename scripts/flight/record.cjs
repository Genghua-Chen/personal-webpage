// Run from the site root, with Playwright, Chrome and FFmpeg installed.
// Render the same camera and shaders as the homepage without capturing the DOM.
const { chromium } = require('playwright');
const { spawn } = require('node:child_process');
const { once } = require('node:events');
const fs = require('node:fs');
const path = require('node:path');

async function record() {
  const browser = await chromium.launch({
    channel:'chrome', headless:true,
    args:['--use-angle=metal','--ignore-gpu-blocklist','--disable-renderer-backgrounding','--disable-backgrounding-occluded-windows']
  });
  const tmp = fs.mkdtempSync('flight/.render-');
  let encoder;
  try {
    const page = await browser.newPage({viewport:{width:1440,height:810}});
    await page.route('**/*', route => {
      const url = new URL(route.request().url());
      if(url.origin!=='http://localhost')return route.abort();
      const file = url.pathname.slice(1);
      if(file==='opening.js') {
        const body = fs.readFileSync(file,'utf8').replace('module.start({', `module.start({
          capture(draw,canvas) {
            window.capture = i => {
              draw(i/60);
              return canvas.toDataURL('image/jpeg',.958).split(',')[1];
            };
          },`);
        return route.fulfill({contentType:'application/javascript',body});
      }
      if(!/^flight\/[\w.-]+$/.test(file)&&file!=='index.html')return route.abort();
      return route.fulfill({path:file,contentType:file.endsWith('.gz')?'application/octet-stream':undefined});
    });
    await page.goto('http://localhost/index.html');
    await page.waitForFunction(()=>!!window.capture,null,{timeout:12000});
    encoder=spawn(process.env.FFMPEG || 'ffmpeg',[
      '-loglevel','error','-y','-f','image2pipe','-framerate','60','-vcodec','mjpeg','-i','-',
      '-vcodec','libx264','-preset','fast','-crf','19','-maxrate','12M','-bufsize','6M',
      '-pix_fmt','yuv420p','-an','-movflags','+faststart',path.join(tmp,'river.mp4')
    ],{stdio:['pipe','inherit','inherit']});
    const done = once(encoder,'close');
    for(let i=0;i<888;i++){
      const jpg=Buffer.from(await page.evaluate(i=>window.capture(i),i),'base64');
      if(!i)fs.writeFileSync(path.join(tmp,'poster.jpg'),jpg);
      if(!encoder.stdin.write(jpg))await once(encoder.stdin,'drain');
    }
    encoder.stdin.end();
    if((await done)[0]!==0)throw Error('Video encoding failed');
    for(const file of ['river.mp4','poster.jpg'])fs.renameSync(path.join(tmp,file),path.join('flight',file));
  } finally {
    encoder?.stdin.destroy();
    encoder?.kill('SIGKILL');
    await browser.close();
    fs.rmSync(tmp,{recursive:true,force:true});
  }
}
record().catch(e=>{console.error(e);process.exitCode=1;});
