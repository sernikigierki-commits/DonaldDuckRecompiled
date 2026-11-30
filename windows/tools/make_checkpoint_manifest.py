"""SHA256 of current port sources and a selected immutable native bundle."""
import argparse,hashlib,json,subprocess
from pathlib import Path
W=Path(__file__).resolve().parents[1];p=argparse.ArgumentParser();p.add_argument('audit',type=Path);p.add_argument('bundle',type=Path);p.add_argument('--extra',type=Path,action='append',default=[]);a=p.parse_args()
files=[]
for folder in ('platform','engine','cmake','tests','tools','builder'):
 files.extend(x for x in (W/folder).rglob('*') if x.is_file() and '__pycache__' not in x.parts)
files.extend([W/'CMakeLists.txt',W/'REPRODUCE.txt']);files.extend(x for x in a.bundle.resolve().rglob('*') if x.is_file())
for extra in a.extra:
 files.extend(x for x in extra.resolve().rglob("*") if x.is_file()) if extra.is_dir() else files.append(extra.resolve())
rows={}
for f in sorted(files):
 with f.open('rb') as h:sha=hashlib.file_digest(h,'sha256').hexdigest()
 rows[str(f.relative_to(W))]={'sha256':sha,'size':f.stat().st_size}
a.audit.mkdir(parents=True,exist_ok=True)
(a.audit/'SHA256.json').write_text(json.dumps({'git_parent':subprocess.check_output(['git','rev-parse','HEAD'],cwd=W,text=True).strip(),'files':rows},indent=2)+'\n')
print('Manifest:',len(rows),'files')
