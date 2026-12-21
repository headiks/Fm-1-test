"""Stage the web preview. Never ship experimental flash packages to Pages."""
import json, pathlib, shutil, re, zipfile
root=pathlib.Path(__file__).resolve().parents[1]
dst=root/'build/pages'
if dst.exists(): shutil.rmtree(dst)
shutil.copytree(root/'site',dst)
foma=root/'build/foma'
source=foma/'build/web'
if (source/'firmware.wasm').is_file():
    emulator=dst/'emulator'
    shutil.copytree(source,emulator,ignore=shutil.ignore_patterns('*.fwsc'))
    f=emulator/'app.js'
    js=f.read_text()
    # Make the upstream installer refuse every write even if the install tab is opened.
    pattern=r'(async function run\(getPkg, \{ isStock = false, resumeOnly = false \} = \{\}\) \{)'
    js,n=re.subn(pattern,r'\1\n  throw new Error("Firmware flashing disabled in DARK FM preview");',js,count=1)
    if n!=1: raise RuntimeError('Unexpected upstream installer, refusing to publish')
    # Keep upstream events (all 27 keys, 14 buttons, 8 rotary controls)
    # and improve the instrument panel without changing the DSP or transport.
    marker="const keys = []"
    assert marker in js
    js=js.replace(marker,"""add('brandmark', 50, 16, 215, 30, 'DARK FM')
add('modelmark', 745, 15, 225, 22, 'FM-1 / DIGITAL SYNTH')
const ops=['OP1','OP2','OP3','OP4','OP5','OP6','PIT','GLO','MONO','POLY','']
const marks=[0,1,2,4,5,7,8,9,11,12,14]
for(let i=0;i<marks.length;i++) add('oplabel', 36+12+(marks[i]+1)*56.5-24, 322, 48, 16, ops[i])
const tips={'MASTER':'Hardware master volume','SELECT':'Select menu bank / HOME preset','PRESETS':'Select sound','ALGORITHM':'Track / EDIT engine','KNOB1':'Screen parameter 1; hold white step for note','KNOB2':'Screen parameter 2; ROLL note / DRUM lane; hold white step for velocity','KNOB3':'Screen parameter 3','KNOB4':'Screen parameter 4','OCT-':'Octave / SEQ page down','OCT+':'Octave / SEQ page up','FX':'Effects; repeat to cycle banks; FX+REC captures USB','SEL':'Tap: context action. Hold: SHIFT shortcuts; right-click to latch','ENV':'ADSR envelope','LFO':'Rate, depth, wave and target','EDIT':'Sound engine, FM, filter, noise and drive','GLO':'Global mix, velocity, transpose and LED brightness','HOME':'Home / stop / panic','SAVE':'Save project when stopped; EDIT+SAVE resets sound','ARP':'Arpeggiator settings','SEQ':'Eight pages: grid, step, mixer, pattern, song, project, pages, 27-key fixed-window piano roll / 11-row drum grid','PLAY':'Play / stop','REC':'Edit steps; FX+REC captures USB'}
knobs.forEach(k=>k.el.title=tips[k.el.getAttribute('aria-label')]||'')
buttons.forEach(b=>b.title=tips[b.textContent]||'')
const keys = []""",1)
    js=js.replace("keys.forEach((el, i) => el.setAttribute('aria-label', `key ${i + 1}`))","keys.forEach((el, i) => {const n=53+i;const note=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'][n%12]+(Math.floor(n/12)-1);el.setAttribute('aria-label', note);const w=[0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26].indexOf(i),c=[1,3,5,8,10,13,15,17,20,22,25].indexOf(i);el.title=note+(w>=0?' · Step '+(w+1):' · '+['Page −','Page +','Track −','Track +','Mute','Clear step','Audition','Follow','Undo / redo','Rest / next','Previous step'][c]);el.tabIndex=0;el.setAttribute('role','button')})")
    # Keyboard accessibility for focused keys/buttons, forwarded to the same event path.
    js=js.replace("function pointerUp(e) {", """for (const [els,map,sync,prefix] of [[keys,heldKeys,syncKeys,'key'],[buttons,heldBtns,syncButtons,'btn']]){
  els.forEach((el,i)=>{
    el.addEventListener('keydown',e=>{if((e.key===' '||e.key==='Enter')&&!e.repeat){e.preventDefault();e.stopPropagation();map.set(prefix+i,i);sync()}})
    el.addEventListener('keyup',e=>{if(e.key===' '||e.key==='Enter'){e.preventDefault();e.stopPropagation();map.delete(prefix+i);sync()}})
    el.addEventListener('blur',()=>{if(map.delete(prefix+i))sync()})
  })
}
// Original shortcut bar sends real panel chords, never mutates firmware state directly.
const quick=document.createElement('div')
quick.className='quick-nav'
quick.setAttribute('aria-label','DARK FM quick navigation')
const commands=[['ROLL / DRUM','SEQ'],['STEP','ENV'],['MIX','EDIT'],['PATTERN','LFO'],['SONG','ARP'],['PROJECT','GLO'],['PAGES','FX'],['REC INPUT','REC'],['LIVE HOME','HOME']]
let shortcutBusy=false
const selIndex=buttons.findIndex(b=>b.textContent.trim()==='SEL')
for(const [label,name] of commands){
 const b=document.createElement('button');b.type='button';b.textContent=label;b.title='SEL + '+name
 b.addEventListener('click',()=>{
  if(shortcutBusy)return
  const i=buttons.findIndex(el=>el.textContent.trim()===name)
  if(i<0||selIndex<0)return
  shortcutBusy=true;heldBtns.set('quick-shift',selIndex);heldBtns.set('quick-command',i);syncButtons()
  setTimeout(()=>{heldBtns.delete('quick-command');heldBtns.delete('quick-shift');syncButtons();shortcutBusy=false},140)
 })
 quick.append(b)
}
device.insertAdjacentElement('afterend',quick)
addEventListener('keydown',e=>{if(e.code==='ShiftLeft'||e.code==='ShiftRight'){if(!e.repeat&&selIndex>=0){heldBtns.set('shift-'+e.code,selIndex);syncButtons()}}})
addEventListener('keyup',e=>{if(heldBtns.delete('shift-'+e.code))syncButtons()})
function pointerUp(e) {""",1)
    # No installer even via direct hash navigation.
    js=js.replace("const tab = (location.hash || '#emulator').slice(1)","const tab = 'emulator'")
    f.write_text(js)
    shutil.copy(root/'site/panel/skin.css',emulator/'skin.css')
    f=emulator/'build.json' 
    j=json.loads(f.read_text());j['fwsc']=False;j['ok']=bool(j.get('wasm'));j['log']='Browser build only. Firmware installation is disabled.'
    f.write_text(json.dumps(j))
    f=emulator/'index.html'; h=f.read_text().replace('href="https://github.com/konsumer/foma"','href="https://github.com/headiks/Fm-1-test"')
    h=h.replace('<a href="#install" data-tab="install">Install</a>','').replace('<a href="#rescue" data-tab="rescue">Rescue</a>','')
    h=h.replace('</head>','<link rel="stylesheet" href="skin.css"></head>')
    h=h.replace('<body>','<body><script>if(new URLSearchParams(location.search).has("embedded"))document.body.classList.add("embedded")</script><p class="preview-notice" style="text-align:center">DARK FM — C/WASM preview; firmware flashing disabled.</p>')
    h=h.replace('>Switch on</button>','>POWER</button>').replace('>Restart</button>','>RESET</button>').replace('>Forget settings</button>','>Clear settings</button>')
    h=h.replace('<nav>','<nav><a href="../">FM-1</a><a href="../studio.html">Studio</a><a href="../manual.html">Manual / RU</a>')
    f.write_text(h)
    (emulator/'LICENSE').write_text((foma/'LICENSE').read_text())
    shutil.copy(foma/'LICENSING.md',emulator/'LICENSING.md')
    # Preserve corresponding source, not a binary-only distribution.
    with zipfile.ZipFile(emulator/'corresponding-source.zip','w',zipfile.ZIP_DEFLATED) as z:
        for path in foma.rglob('*'):
            if path.is_file() and not ({'.git','build'} & set(path.relative_to(foma).parts)):
                z.write(path,path.relative_to(foma))
        for name in ['app.js','index.html','skin.css']:
            z.write(emulator/name,'dark-fm-preview/'+name)
        z.write(root/'tools/stage-site.py','dark-fm-preview/stage-site.py')
    # The exact source snapshot and its license accompany the WASM.
assert not list(dst.rglob('*.fwsc'))
print('Pages staged:',dst)
