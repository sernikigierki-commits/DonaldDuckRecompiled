"""Windows packaging adapters; game/region/graph algorithms remain119W."""
import json,os,shutil,subprocess,sys
from pathlib import Path

def bootstrap(root):
    root=Path(root).resolve()
    if os.name!='nt':return
    tools=next((p for p in (root.parent/'tools',root.parents[1]/'tools') if p.is_dir()),None)
    if tools:os.environ['PATH']=str(tools)+os.pathsep+str(tools/'vgmstream')+os.pathsep+os.environ.get('PATH','')
    os.environ['PYTHONUTF8']='1';os.environ['PYTHONIOENCODING']='utf-8'
    if hasattr(sys.stdout,'reconfigure'):sys.stdout.reconfigure(encoding='utf-8',errors='replace')
    if hasattr(sys.stderr,'reconfigure'):sys.stderr.reconfigure(encoding='utf-8',errors='replace')

def copy_alias(source,dest):
    """No admin/developer-mode symlinks, and no hardlink writes to source assets."""
    source=Path(source);dest=Path(dest)
    if source.is_dir():shutil.copytree(source,dest)
    else:shutil.copy2(source,dest)

def install_runtime(bundle,dest,version):
    for f in (bundle/'engine').iterdir():
        if f.is_file() and (f.suffix.lower() in ('.exe','.dll') or f.name=='runtime-manifest.json'):shutil.copy2(f,version/f.name)
    for name in ('helpers','windows_runtime.py'):
        source=bundle/name
        if source.is_dir():shutil.copytree(source,version/name)
        else:shutil.copy2(source,version/name)
    # Installed game has its own Python runtime; it does not depend on the builder
    # remaining installed. Qt is only needed by the builder GUI, not the game launcher.
    runtime=dest/'runtime'
    if not runtime.exists():
        tmp=dest/'runtime.preparing';tmp.mkdir()
        for f in (bundle.parent/'runtime').iterdir():
            if f.is_file():shutil.copy2(f,tmp/f.name)
        (tmp/'python313._pth').write_text('python313.zip\n.\nimport site\n',encoding='utf-8')
        tmp.rename(runtime)
    shutil.copy2(bundle.parent/'PlayDonald.exe',dest/'PlayDonald.exe')

def engine_name():return 'DonaldRecompiled.exe' if os.name=='nt' else 'donald'
