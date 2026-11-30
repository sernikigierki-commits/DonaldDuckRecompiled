"""Build a complete relocatable Windows builder tree from audited inputs."""
import argparse,hashlib,json,shutil,subprocess,sys
from pathlib import Path
W=Path(__file__).resolve().parents[1];p=argparse.ArgumentParser();p.add_argument('--source-assets',type=Path,required=True);p.add_argument('--engine',type=Path,required=True);p.add_argument('--dest',type=Path,required=True);a=p.parse_args();dest=a.dest.resolve();dest.mkdir(exist_ok=False);app=dest/'app';shutil.copytree(W/'builder/windows120E',app,ignore=shutil.ignore_patterns('__pycache__','*.pyc'))
# Original asset digests come from the protected119W snapshot, never a current
# mutable Linux builder manifest or a later engine version.
manifest=json.loads((W/'reference/builder/release119s/bundle.json').read_text())
for name,expected in manifest['files'].items():
 if not name.startswith(('assets/','patches/','engine/compat-template/','engine/audio-template/','engine/launch-env.json')):continue
 src=a.source_assets/name
 with src.open('rb') as f:actual=hashlib.file_digest(f,'sha256').hexdigest()
 if actual!=expected:raise ValueError('119W asset differs: '+name)
 target=app/name;target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(src,target)
engine=app/'engine';engine.mkdir(exist_ok=True)
for f in a.engine.iterdir():
 if f.is_file() and (f.suffix.lower() in ('.exe','.dll') or f.name=='runtime-manifest.json'):shutil.copy2(f,engine/f.name)
shutil.copytree(W/'deps/builder-python',dest/'runtime',ignore=shutil.ignore_patterns('__pycache__','*.pyc'));shutil.copy2(W/'out/windows-builder/Builder.exe',dest/'Builder.exe');shutil.copy2(W/'out/windows-builder/PlayDonald.exe',dest/'PlayDonald.exe')
tools=dest/'tools';tools.mkdir()
for exe in ('ffmpeg.exe','ffprobe.exe'):
 subprocess.run([sys.executable,str(W/'tools/stage_windows.py'),str(W/'deps/msys2/ucrt64/bin'/exe),str(tools)],check=True)
# Isolate codecs by their original upstream filenames. Never rename DLL exports.
for sub in ('vgmstream','7zip','unrar'):
 source=W/'deps/builder-tools'/('unrar-console' if sub=='unrar' else sub)
 if sub=='vgmstream':
  shutil.copytree(source,tools/'vgmstream');continue
 for f in source.rglob('*'):
  if f.is_file() and f.suffix.lower() in ('.exe','.dll'):
   if f.name.lower() in ('uninstall.exe','7zg.exe','7zfm.exe'):continue
   target=tools/f.name
   if target.exists() and target.read_bytes()!=f.read_bytes():raise ValueError('Tool collision: '+f.name)
   if not target.exists():shutil.copy2(f,target)
# MSYS2/Python/Qt/vgmstream licenses accompany their binary redistributions.
licenses=dest/'licenses';licenses.mkdir();shutil.copytree(W/'deps/msys2/ucrt64/share/licenses',licenses/'msys2')
for name in ('python','vgmstream','7zip','unrar'):
 source=W/('deps/builder-python' if name=='python' else 'deps/builder-tools/'+('unrar-console' if name=='unrar' else name))
 for f in source.rglob('*'):
  if f.is_file() and any(k in f.name.lower() for k in ('license','copying','licence','authors')):
   target=licenses/name/f.relative_to(source);target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(f,target)
# A Linux stage must not contain names that overwrite one another on Windows.
seen={}
for f in dest.rglob('*'):
 if f.is_file():
  rel=f.relative_to(dest).as_posix();key=rel.casefold()
  if key in seen:raise ValueError('Windows case collision: '+seen[key]+' / '+rel)
  seen[key]=rel
files={}
for f in app.rglob('*'):
 if f.is_file() and f.name!='bundle.json':
  with f.open('rb') as h:files[f.relative_to(app).as_posix()]=hashlib.file_digest(h,'sha256').hexdigest()
(app/'bundle.json').write_text(json.dumps({'schema':1,'build':'120E1-windows-x64','platform':'windows-x86_64','files':files},indent=2)+'\n')
print('Builder stage:',dest,'verified app files:',len(files))
