"""Fetch exact audited official releases, verify SHA256, extract locally; no install/sudo."""
import hashlib,json,tarfile,urllib.request
from pathlib import Path
w=Path(__file__).resolve().parents[1]
for lock,folder in [('audit/120A/toolchain-lock.json','toolchains'),('audit/120B/sdl-lock.json','deps')]:
 x=json.loads((w/lock).read_text());p=w/'downloads'/x['name'];p.parent.mkdir(exist_ok=True)
 if not p.exists():urllib.request.urlretrieve(x['browser_download_url'],p)
 assert 'sha256:'+hashlib.sha256(p.read_bytes()).hexdigest()==x['digest'],p
 target=w/folder;target.mkdir(exist_ok=True)
 with tarfile.open(p) as t:
  first=t.getmembers()[0].name.split('/')[0]
  if not (target/first).exists():t.extractall(target,filter='data')
 print('verified',p.name)
