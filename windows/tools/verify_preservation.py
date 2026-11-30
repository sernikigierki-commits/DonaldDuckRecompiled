"""Read-only hash verification of the protected original project."""
import hashlib,json,sys
from pathlib import Path
w=Path(__file__).resolve().parents[1];root=Path(sys.argv[1]);m=json.loads((w/'audit/120A/protected-before.json').read_text());bad=[]
for name,v in m.items():
 p=root/name;h=hashlib.sha256()
 if not p.is_file():bad.append(name);continue
 with p.open('rb') as f:
  for b in iter(lambda:f.read(1024*1024),b''):h.update(b)
 if h.hexdigest()!=v['sha256']:bad.append(name)
r={'checked_files':len(m),'changed_or_missing':bad};print(json.dumps(r));(w/'audit/preservation-after.json').write_text(json.dumps(r,indent=2));raise SystemExit(bool(bad))
