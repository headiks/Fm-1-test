const frame=document.getElementById('device-frame'),scroll=document.getElementById('device-scroll'),missing=document.getElementById('device-message');
let lang='ru';
const toggle=document.getElementById('lang');
toggle.onclick=()=>{lang=lang==='ru'?'en':'ru';document.documentElement.lang=lang;toggle.textContent=lang==='ru'?'EN':'RU';document.querySelectorAll('[data-ru]').forEach(x=>x.textContent=x.dataset[lang]);};
function unavailable(){scroll.hidden=true;missing.hidden=false;document.getElementById('fullscreen').hidden=true;}
fetch('emulator/build.json',{cache:'no-store'}).then(async r=>{if(!r.ok||!(await r.json()).wasm)unavailable();}).catch(unavailable);
// Fit to the rendered same-origin emulator without a second vertical scrollbar.
frame.addEventListener('load',()=>{try{const doc=frame.contentDocument;if(!doc?.querySelector('#device'))return;const resize=()=>{frame.style.height=Math.ceil(doc.body.getBoundingClientRect().height + 2)+'px';};const observer=new ResizeObserver(resize);observer.observe(doc.body);resize();}catch{}});
// Display the real framebuffer, not a separately simulated sequencer.
const mirror=document.getElementById('screen-mirror'), mirrorStatus=document.getElementById('mirror-status');
const mirrorCtx=mirror.getContext('2d',{alpha:false});
let lastMirror=0;
function mirrorLoop(now){
 if(now-lastMirror>=100){
  lastMirror=now;
  try{
   const screen=frame.contentDocument?.querySelector('#screen');
   if(screen?.width&&screen?.height){
    mirrorCtx.imageSmoothingEnabled=false;
    mirrorCtx.drawImage(screen,0,0,240,240);
    const ready=!!frame.contentDocument?.querySelector('#console')?.textContent?.match(/firmware started|DARK FM.*started/i);
    const ru=ready?'Живой экран':'Нажми POWER',en=ready?'Live screen':'Press POWER';
    mirrorStatus.dataset.ru=ru;mirrorStatus.dataset.en=en;mirrorStatus.textContent=lang==='ru'?ru:en;
    mirrorStatus.classList.toggle('ready',ready);
   }
  }catch{}
 }
 requestAnimationFrame(mirrorLoop);
}
requestAnimationFrame(mirrorLoop);
