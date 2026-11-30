"""Download pinned official Windows builder components into the local deps tree."""
import concurrent.futures,hashlib,json,urllib.request,zipfile,subprocess,shutil
from pathlib import Path
W=Path(__file__).resolve().parents[1];audit=W/'audit/120E1';audit.mkdir(exist_ok=True);lock=audit/'builder-deps-lock.json';downloads=W/'downloads'
def sha(p):
 with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
if lock.exists():items=json.loads(lock.read_text())
else:
 items=[]
 for pkg in ('PySide6_Essentials','PySide6_Addons','shiboken6'):
  d=json.load(urllib.request.urlopen('https://pypi.org/pypi/'+pkg+'/6.12.0/json'))
  a=next(a for a in d['urls'] if a['filename'].endswith('win_amd64.whl'));items.append(dict(name=pkg,file=a['filename'],url=a['url'],sha256=a['digests']['sha256'],dest='builder-python/Lib/site-packages'))
 d=json.loads((audit/'vgmstream-metadata.json').read_text());a=next(a for a in d['assets'] if a['name']=='vgmstream-win64.zip');items.append(dict(name='vgmstream',file='vgmstream-r2168-win64.zip',url=a['browser_download_url'],sha256=a['digest'].split(':')[1],dest='builder-tools/vgmstream'))
 for name,file,url,dest in [('python','python-3.13.16-embed-amd64.zip','https://www.python.org/ftp/python/3.13.16/python-3.13.16-embed-amd64.zip','builder-python'),('nsis','nsis-3.13.zip','https://downloads.sourceforge.net/project/nsis/NSIS%203/3.13/nsis-3.13.zip','nsis'),('7zip','7z2606-x64.exe','https://github.com/ip7z/7zip/releases/download/26.06/7z2606-x64.exe','builder-tools/7zip'),('unrar','unrarw64.exe','https://www.rarlab.com/rar/unrarw64.exe','builder-tools/unrar-console')]:items.append(dict(name=name,file=file,url=url,sha256=None,dest=dest))
def fetch(d):
 p=downloads/d['file']
 if not p.exists():
  tmp=p.with_suffix('.part');urllib.request.urlretrieve(d['url'],tmp);tmp.rename(p)
 actual=sha(p)
 if d['sha256'] and d['sha256']!=actual:raise ValueError('Checksum '+d['file'])
 return d,p,actual
# Complete downloads before extraction so a failed archive never publishes the lock.
with concurrent.futures.ThreadPoolExecutor(max_workers=4) as ex:results=list(ex.map(fetch,items))
for d,p,actual in results:
 d['sha256']=actual;dest=W/'deps'/d['dest'];dest.mkdir(parents=True,exist_ok=True)
 if d["name"]=="unrar":
  subprocess.run(['unrar','x','-o+',str(p),str(dest)+'/'],check=True,stdout=subprocess.DEVNULL)
 elif zipfile.is_zipfile(p):
  with zipfile.ZipFile(p) as z:z.extractall(dest)
 else:subprocess.run(['7z','x','-y',str(p),'-o'+str(dest)],check=True,stdout=subprocess.DEVNULL)
 print(d['name'],actual,flush=True)
lock.write_text(json.dumps(items,indent=2)+'\n')
# Embeddable runtime remains isolated; explicitly expose our bundled Python modules.
(W/'deps/builder-python/python313._pth').write_text('python313.zip\n.\nLib/site-packages\n../app\nimport site\n')
