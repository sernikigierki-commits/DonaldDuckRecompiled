"""Pin and fetch the complete native UCRT multimedia dependency closure.
No host package installation; lock stores the repository database digest and each archive.
"""
import concurrent.futures, hashlib, json, re, subprocess, tarfile, urllib.request
from pathlib import Path
W=Path(__file__).resolve().parents[1]
lock=W/'audit/120D1/media-lock.json'; db=W/'downloads/ucrt64-120D1.db'
base='https://repo.msys2.org/mingw/ucrt64/'
def digest(p):
 with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
if not lock.exists():
 packages={}
 with tarfile.open(db) as t:
  for m in t:
   if not m.name.endswith('/desc'):continue
   parts=t.extractfile(m).read().decode().split('\n\n')
   d={p.splitlines()[0].strip('%'):p.splitlines()[1:] for p in parts if p.strip()}
   packages[d['NAME'][0]]=d
 providers={re.split("[<>=]",v)[0]:name for name,d in packages.items() for v in d.get("PROVIDES",[])}
 selected={}
 def add(name):
  name=re.split('[<>=]',name)[0]
  name=providers.get(name,name) if name not in packages else name
  if name in selected:return
  d=packages[name];selected[name]={'name':name,'version':d['VERSION'][0],'file':d['FILENAME'][0],'sha256':d['SHA256SUM'][0],'dependencies':d.get('DEPENDS',[]),'license':d.get('LICENSE',[])}
  for dep in d.get('DEPENDS',[]):add(dep)
 for name in ('ffmpeg','libass','sdl2-ttf'):add('mingw-w64-ucrt-x86_64-'+name)
 lock.write_text(json.dumps({'repository':base,'database_sha256':digest(db),'packages':list(selected.values())},indent=2)+'\n')
data=json.loads(lock.read_text()); dest=W/'deps/msys2';dest.mkdir(exist_ok=True); stamps=dest/'.installed';stamps.mkdir(exist_ok=True)
def fetch(p):
 archive=W/'downloads'/p['file']
 if not archive.exists():
  tmp=archive.with_suffix('.part')
  for attempt in range(3):
   try:urllib.request.urlretrieve(base+p['file'],tmp);break
   except Exception:
    if attempt==2:raise
  if digest(tmp)!=p['sha256']:raise RuntimeError('checksum '+p['file'])
  tmp.rename(archive)
 if digest(archive)!=p['sha256']:raise RuntimeError('checksum '+p['file'])
 return p,archive
print('Locked packages:',len(data['packages']),flush=True)
# Extraction is sequential: packages can share directories.
with concurrent.futures.ThreadPoolExecutor(max_workers=6) as ex:
 for p,archive in ex.map(fetch,data['packages']):
  stamp=stamps/p['file']
  if not stamp.exists():
   subprocess.run(['tar','--zstd','-xf',str(archive),'-C',str(dest),'--no-same-owner'],check=True)
   stamp.write_text(p['sha256']+'\n')
  print(p['file'],flush=True)
