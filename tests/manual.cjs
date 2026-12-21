const fs=require('node:fs/promises');
const assert=require('node:assert/strict');
const path=require('node:path');
module.exports=async function buildManual(browser){
 const out=path.resolve('build/pages/manual-assets');await fs.mkdir(out,{recursive:true});
 const page=await browser.newPage({viewport:{width:1280,height:1000}});
 const frame=page.frameLocator('#device-frame'), panel=frame.locator('#device'),screen=frame.locator('#screen');
 const btn=async name=>{await panel.getByRole('button',{name,exact:true}).click({delay:140});await page.waitForTimeout(170);};
 const knob=async(name,direction,count=1)=>{const k=frame.getByRole('slider',{name,exact:true});for(let i=0;i<count;i++){await k.press(direction);if(i%10===9)await page.waitForTimeout(70);}await page.waitForTimeout(150);};
 const captures=new Set();
 const shot=async(name)=>{
  await page.waitForTimeout(150);
  const data=await screen.evaluate(c=>c.toDataURL('image/png'));
  assert.ok(data.startsWith('data:image/png;base64,'));
  const b=Buffer.from(data.split(',')[1],'base64');
  assert.ok(b.length>500);
  await fs.writeFile(path.join(out,name+'.png'),b);
  captures.add(name);
 };
 try{
  await page.goto('http://127.0.0.1:8766/');
  await panel.waitFor();await frame.locator('#power').click();
  await frame.locator('#console').getByText(/firmware started|DARK FM.*started/i).waitFor({timeout:15000});
  await btn('HOME');await shot('home');
  const sel=panel.getByRole('button',{name:'SEL',exact:true});await sel.click({button:'right'});await shot('shift');await btn('ENV');await sel.click({button:'right'});await page.waitForTimeout(170);await btn('HOME');await panel.screenshot({path:path.join(out,'panel.png')});
  for(const [name,files] of [['EDIT',['edit1','edit2','edit3']],['ENV',['env']],['LFO',['lfo']],['FX',['fx1','fx2','fx3']],['GLO',['glo']],['ARP',['arp1','arp2']]]){
   for(const file of files){await btn(name);await shot(file);}
   await btn('HOME');
  }
  // Set pattern and all tracks to 64 by physical knobs. Then record page 4.
  for(let i=0;i<4;i++)await btn('SEQ');
  await knob('KNOB4','ArrowUp',48);await shot('pattern');
  await btn('HOME');await btn('SEQ');
  for(let t=0;t<4;t++){await knob('KNOB1','ArrowUp',48);if(t<3)await knob('ALGORITHM','ArrowUp');}
  await shot('grid');await btn('REC');
  for(let i=0;i<3;i++)await btn('OCT+');
  await panel.locator('.key.white').nth(15).click({delay:140});await page.waitForTimeout(180);
  await shot('step');await btn('SEQ');await shot('mix');
  await btn('SEQ');await shot('pattern64');await btn('SEQ');await btn('SEL');await shot('song');
  await btn('SEQ');await shot('project');await btn('SEQ');await shot('pages');await btn('SEQ');await shot('roll');
  // Exercise actual note entry on the C display and show populated 11-row drum grid.
  const rollBefore=await screen.evaluate(c=>c.toDataURL());await btn('REC');await panel.locator('.key').nth(3).click({delay:140});await page.waitForTimeout(170);await btn('REC');
  assert.notEqual(await screen.evaluate(c=>c.toDataURL()),rollBefore,'piano roll note entry changes firmware framebuffer');
  await knob('ALGORITHM','ArrowDown',3);
  for(let i=0;i<3;i++)await btn('OCT-');
  await btn('REC');const drumBefore=await screen.evaluate(c=>c.toDataURL());await panel.locator('.key.white').nth(3).click({delay:140});await page.waitForTimeout(170);
  assert.notEqual(await screen.evaluate(c=>c.toDataURL()),drumBefore,'percussion hit changes firmware framebuffer');await knob('KNOB2','ArrowUp',10);await panel.locator('.key.white').nth(3).click({delay:140});await page.waitForTimeout(170);await btn('REC');await shot('drum');
  await btn('HOME');await btn('SAVE');await shot('save');
  await btn('FX');await btn('FX');await btn('FX');await btn('SEL');await shot('sample');
  await page.goto('http://127.0.0.1:8766/manual.html');
  await page.evaluate(async()=>{await document.fonts.ready;await Promise.all([...document.images].map(i=>i.decode()));});
  const images=await page.locator('img').evaluateAll(xs=>xs.map(i=>({src:i.getAttribute('src'),ok:i.complete&&i.naturalWidth>0})));
  assert.ok(images.length>=20&&images.every(i=>i.ok),'all real manual images load');
  assert.ok(await page.locator('.screen-lesson').count()>=20);
  assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),true);
  const pdf=path.resolve('build/pages/DARK-FM-0.6-manual-ru.pdf');
  await page.pdf({path:pdf,format:'A4',printBackground:true,preferCSSPageSize:true,displayHeaderFooter:true,headerTemplate:'<span></span>',footerTemplate:'<div style="width:100%;text-align:center;font-size:9px;color:#666">DARK FM 0.6 · <span class="pageNumber"></span> / <span class="totalPages"></span></div>',margin:{bottom:'15mm'}});
  const bytes=await fs.readFile(pdf);assert.ok(bytes.length>100000&&bytes.subarray(0,4).toString()==='%PDF');
  await page.setViewportSize({width:390,height:844});assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),true);
  console.log('PASS illustrated Russian manual: '+captures.size+' real firmware frames, all images decoded, responsive HTML, PDF '+bytes.length+' bytes');
 }finally{await page.close();}
};
