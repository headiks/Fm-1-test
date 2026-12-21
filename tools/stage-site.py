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
    f.write_text(js)
    f=emulator/'build.json'
    j=json.loads(f.read_text());j['fwsc']=False;j['ok']=bool(j.get('wasm'));j['log']='Browser build only. Firmware installation is disabled.'
    f.write_text(json.dumps(j))
    f=emulator/'index.html'; h=f.read_text().replace('href="https://github.com/konsumer/foma"','href="https://github.com/headiks/Fm-1-test"')
    h=h.replace('<a href="#install" data-tab="install">Install</a>','').replace('<a href="#rescue" data-tab="rescue">Rescue</a>','')
    h=h.replace('<body>','<body><p style="text-align:center">DARK FM — C/WASM preview; firmware flashing disabled.</p>')
    f.write_text(h)
    (emulator/'LICENSE').write_text((foma/'LICENSE').read_text())
    shutil.copy(foma/'LICENSING.md',emulator/'LICENSING.md')
    # Preserve corresponding source, not a binary-only distribution.
    with zipfile.ZipFile(emulator/'corresponding-source.zip','w',zipfile.ZIP_DEFLATED) as z:
        for path in foma.rglob('*'):
            if path.is_file() and not ({'.git','build'} & set(path.relative_to(foma).parts)):
                z.write(path,path.relative_to(foma))
    # The exact source snapshot and its license accompany the WASM.
assert not list(dst.rglob('*.fwsc'))
print('Pages staged:',dst)
