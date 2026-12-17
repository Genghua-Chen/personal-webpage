// Prepare texture and silhouette maps for the offline renderer, from the site root.
const sharp = require('sharp');
const fs = require('node:fs');
const out = process.argv[2];
const sources=['jungle','egypt','rail','harbor','skyline','desk','forest','nile','mills','city'];
const masks={
  ridge:[0,'M400 251L436 212L451 212L490 170L517 154L526 116L543 125L560 99L583 53L599 57L615 30L629 53L645 23L658 38L695 0H800V295L740 289L654 266L623 281L565 282L530 268L400 273Z'],
  ship:[1,'M571 354L596 369L644 283L704 225L671 267L667 299L679 364L622 355L613 375L679 390L710 391L699 416L630 404L580 390Z'],
  ferry:[3,'M588 292L602 292L606 275L632 279L634 250L640 278L650 284L664 272L666 290L693 295L698 310L711 312L714 332L700 338L592 317Z'],
  train:[2,'M99 71H506L517 65H529V69L585 70L594 61L605 61L608 69L617 70L626 84L637 106H99Z'],
};
(async()=>{
  for (const [name,[i,d]] of Object.entries({...Object.fromEntries(sources.map((s,i)=>[s,[i]])),...masks})) {
    let image=sharp('flight/'+sources[i]+'.webp').resize(1600,900,{fit:'fill'}).ensureAlpha();
    if(d) {
      const svg='<svg width="1600" height="900" viewBox="0 0 800 450" xmlns="http://www.w3.org/2000/svg"><path d="'+d+'"/></svg>';
      image=image.composite([{input:Buffer.from(svg),blend:'dest-in'}]);
    }
    const pixels=await image.raw().toBuffer();
    // Remove the ivory backing above the waterfront using a soft luminance key.
    if(i>=6) {
      for(let k=0;k<pixels.length;k+=4) {
        const y=k/(4*1600*900);
        if(y>.53) break;
        const value=Math.min(pixels[k],pixels[k+1],pixels[k+2]+15);
        const coverage=Math.max(0, Math.min(1,(241-value)/36));
        pixels[k+3]=Math.round(255*coverage);
      }
    }
    fs.writeFileSync(out+'/'+name+'.rgba',pixels);
  }
})();
