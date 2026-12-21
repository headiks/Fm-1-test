const {chromium}=require('playwright');
const assert=require('node:assert/strict');
(async()=>{
 const browser=await chromium.launch({headless:true,args:['--autoplay-policy=no-user-gesture-required']});
 try{
  const page=await browser.newPage({viewport:{width:1280,height:1000}});
  const errors=[];page.on('pageerror',e=>errors.push(e.message));
  await page.goto('http://127.0.0.1:8766/');
  const frame=page.frameLocator('#device-frame');
  const panel=frame.locator('#device');
  await panel.waitFor();
  assert.equal(await panel.locator('.key').count(),27);
  assert.equal(await panel.locator('.btn').count(),14);
  assert.equal(await panel.locator('.knob').count(),8);
  await frame.locator('#power').click();
  await frame.locator('#console').getByText(/firmware started|DARK FM.*started/i).waitFor({timeout:15000});
  const screen=frame.locator('#screen');
  const image=()=>screen.evaluate(el=>el.toDataURL());
  await page.waitForTimeout(300);
  const old=await image();
  const select=frame.getByRole('slider',{name:'PRESETS',exact:true});
  await select.press('ArrowUp');
  await page.waitForTimeout(350);
  assert.notEqual(await image(),old,'physical preset encoder must change C/WASM screen');
  const key=panel.locator('.key').first();
  const rect=await key.boundingBox();await page.mouse.move(rect.x+rect.width/2,rect.y+rect.height/2);await page.mouse.down();
  assert.ok(await key.evaluate(e=>e.classList.contains('held')));
  await page.waitForTimeout(150);await page.mouse.up();
  assert.equal(await key.evaluate(e=>e.classList.contains('held')),false);
  let before=await image();
  await panel.getByRole('button',{name:'PLAY',exact:true}).click({delay:200});
  await page.waitForTimeout(400);
  assert.notEqual(await image(),before,'PLAY button must affect firmware');
  await panel.getByRole('button',{name:'HOME',exact:true}).click({delay:200});
  await page.waitForTimeout(250);
  // Each menu and its parameters must render through the C/WASM path.
  for(const name of ['EDIT','ENV','LFO','FX','GLO','ARP','SEQ']){
    await panel.getByRole('button',{name,exact:true}).click({delay:180});
    await page.waitForTimeout(200);
    const menu=await image();
    const k=frame.getByRole('slider',{name:'KNOB4',exact:true});
    await k.press('ArrowDown');await k.press('ArrowUp');await k.press('ArrowUp');
    await page.waitForTimeout(250);
    assert.notEqual(await image(),menu,name+' K4 changes firmware screen');
    await panel.getByRole('button',{name:'HOME',exact:true}).click({delay:180});
    await page.waitForTimeout(150);
  }
  await panel.getByRole('button',{name:'REC',exact:true}).click({delay:180});
  await page.waitForTimeout(200);
  const rec=await image();
  await panel.locator('.key.white').nth(1).click({delay:180});await page.waitForTimeout(200);
  assert.notEqual(await image(),rec,'REC toggles step on C screen');
  await panel.getByRole('button',{name:'HOME',exact:true}).click({delay:180});
  await page.waitForTimeout(200);
  await panel.getByRole('button',{name:'SAVE',exact:true}).click({delay:180});await page.waitForTimeout(200);
  // Pattern and arranger pages on the actual C framebuffer.
  const seq=panel.getByRole('button',{name:'SEQ',exact:true});
  for(let i=0;i<4;i++){await seq.click({delay:140});await page.waitForTimeout(140);}
  const patterns=await image();
  await panel.locator('.key.white').nth(1).click({delay:180});await page.waitForTimeout(250);
  assert.notEqual(await image(),patterns,'pattern pad selects another C pattern');
  const pat=await image();await seq.click({delay:180});await page.waitForTimeout(200);
  assert.notEqual(await image(),pat,'song page differs from pattern grid');
  const song=await image();
  await panel.getByRole('button',{name:'SEL',exact:true}).click({delay:180});await page.waitForTimeout(200);
  assert.notEqual(await image(),song,'SEL toggles song mode');
  await seq.click({delay:180});await page.waitForTimeout(200);
  const projects=await image();await frame.getByRole('slider',{name:'KNOB1',exact:true}).press('ArrowUp');await page.waitForTimeout(200);
  assert.notEqual(await image(),projects,'project slot selection changes screen');
  await panel.getByRole('button',{name:'SEL',exact:true}).click({delay:180});await page.waitForTimeout(200);
  // Web shortcut sends the actual SEL+SEQ chord through the C/WASM input path.
  const beforeQuick=await image();await frame.getByRole('button',{name:'ROLL / DRUM',exact:true}).click();await page.waitForTimeout(350);
  assert.notEqual(await image(),beforeQuick,'one-click shortcut changes firmware screen');
  await page.locator('#mirror-status.ready').waitFor();
  assert.ok(await page.locator('#screen-mirror').evaluate(c=>c.getContext('2d').getImageData(8,8,1,1).data[3]===255));
  // Mirror must be the same framebuffer, compare RGB bytes at several coordinates.
  assert.ok(await page.evaluate(()=>{
    const a=document.getElementById('screen-mirror').getContext('2d').getImageData(0,0,240,240).data;
    const c=document.getElementById('device-frame').contentDocument.getElementById('screen');
    const copy=document.createElement('canvas');copy.width=copy.height=240;const ctx=copy.getContext('2d');ctx.drawImage(c,0,0,240,240);
    const b=ctx.getImageData(0,0,240,240).data;
    let same=0;for(let i=0;i<a.length;i+=40)if(a[i]===b[i]&&a[i+1]===b[i+1]&&a[i+2]===b[i+2])same++;
    return same>a.length/40*.95;
  }));
  await page.screenshot({path:'panel-desktop.png',fullPage:true});
  await page.setViewportSize({width:390,height:844});
  await page.screenshot({path:'panel-mobile.png',fullPage:true});
  assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),true);
  assert.ok(await page.locator('#device-scroll').evaluate(e=>e.scrollWidth>e.clientWidth));
  assert.deepEqual(errors,[]);
  await require('./manual.cjs')(browser);
  console.log('PASS actual C/WASM panel: power, 27 keys, 14 buttons, 8 knobs, encoder display update, key hold/release, playback, patterns, song, projects, live mirror and mobile');
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exit(1)});
