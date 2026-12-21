const {chromium}=require('playwright');
const assert=require('node:assert/strict');
(async()=>{
 const b=await chromium.launch({headless:true,args:['--autoplay-policy=no-user-gesture-required']});
 try{
 const p=await b.newPage({viewport:{width:1280,height:900}});
 const errs=[];p.on('pageerror',e=>errs.push(e.message));
 await p.goto('http://127.0.0.1:8765/');
 await p.locator('#device-frame').waitFor({state:'attached'});
 await p.locator('#device-message').waitFor({state:'visible'});
 await p.goto('http://127.0.0.1:8765/studio.html');
 await p.locator('#preset option').last().waitFor({state:'attached'});
 assert.equal(await p.locator('#preset option').count(),49);
 await p.locator('#start').click();
 await p.locator('#preset').selectOption({label:'Cold Violin'});
 assert.equal(await p.locator('#sound').innerText(),'Cold Violin');
 await p.locator('.key').nth(7).click();
 await p.locator('#play').click();await p.locator('.step.now').first().waitFor();
 await p.locator('#panic').click();
 await p.locator('#lang').click();
 assert.equal(await p.locator('html').getAttribute('lang'),'en');
 await p.locator('#clear').click();
 assert.equal(await p.locator('.step.on').count(),0);
 await p.screenshot({path:'desktop.png',fullPage:true});
 await p.setViewportSize({width:390,height:844});
 await p.screenshot({path:'mobile.png',fullPage:true});
 assert.equal(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),true);
 assert.deepEqual(errs,[]);
 console.log('PASS browser controls, responsive layout and no page errors');
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exit(1)});
