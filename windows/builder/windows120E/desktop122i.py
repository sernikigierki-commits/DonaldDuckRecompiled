# STEP 122I: desktop integration after successful game installation.
import hashlib, json, os, shutil, subprocess, sys
from pathlib import Path

def desktop_exec(path):
    # Desktop Entry spec: escape shell-sensitive characters and field codes.
    if any(ord(c)<32 for c in str(path)): raise ValueError('Control character in shortcut path')
    s=str(path).replace('%','%%').replace('\\','\\\\\\\\')
    for c in ('"','`','$'):
        s=s.replace(c,'\\\\'+c)
    return '"'+s+'"'

def linux_python():
    p=Path(getattr(sys,'_base_executable',sys.executable)).resolve()
    if not p.is_file(): raise RuntimeError('System Python unavailable')
    return str(p)

def create(dest, logo):
    dest=Path(dest).resolve(); logo=Path(logo)
    marker=json.loads((dest/'donald-install.json').read_text(encoding='utf-8'))
    if marker.get('schema')!=1 or not (dest/'play.py').is_file():
        raise ValueError('Game installation not committed')
    key=hashlib.sha256(os.path.normcase(str(dest)).encode()).hexdigest()[:12]
    name='Donald Duck Recompiled '+key
    if os.name=='nt':
        exe=dest/'PlayDonald.exe'
        if not exe.is_file(): raise FileNotFoundError(exe)
        # Known-folder lookup handles localized and redirected Desktop folders.
        ps=r"""$ErrorActionPreference='Stop'
$s=New-Object -ComObject WScript.Shell
foreach($kind in @('Desktop','Programs')) {
  $dir=$s.SpecialFolders.Item($kind)
  if(-not $dir) { throw ('Missing known folder: '+$kind) }
  $file=Join-Path $dir ($env:DPC_SHORTCUT_NAME+'.lnk')
  $link=$s.CreateShortcut($file)
  $link.TargetPath=$env:DPC_SHORTCUT_EXE
  $link.WorkingDirectory=$env:DPC_SHORTCUT_DIR
  $link.Description='Play Donald Duck Recompiled'
  $link.Save()
}"""
        env=dict(os.environ,DPC_SHORTCUT_NAME=name,DPC_SHORTCUT_EXE=str(exe),DPC_SHORTCUT_DIR=str(dest))
        power=Path(os.environ['SystemRoot'])/'System32/WindowsPowerShell/v1.0/powershell.exe'
        subprocess.run([str(power),'-NoProfile','-NonInteractive','-Command',ps],env=env,check=True,timeout=30,creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True)
    else:
        icon=dest/'recompiled-launcher-icon.png'
        if logo.is_file(): shutil.copy2(logo,icon)
        data=Path(os.environ.get('XDG_DATA_HOME',str(Path.home()/'.local/share')))
        if not data.is_absolute(): data=Path.home()/'.local/share'
        app=data/'applications';app.mkdir(parents=True,exist_ok=True)
        file='donald-recompiled-'+key+'.desktop'
        body='[Desktop Entry]\nType=Application\nName=Donald Duck Recompiled\nExec='+desktop_exec(linux_python())+' '+desktop_exec(dest/'play.py')+'\nTerminal=false\nCategories=Game;\n'
        # Icon is a Desktop Entry string, not an Exec argument.
        if icon.is_file() and '\n' not in str(icon) and '\r' not in str(icon):
            body+='Icon='+str(icon).replace('\\','\\\\')+'\n'
        def write(p):
            import tempfile
            fd,tmp=tempfile.mkstemp(prefix='.donald-',dir=p.parent)
            try:
                with os.fdopen(fd,'w',encoding='utf-8') as f:f.write(body)
                os.chmod(tmp,0o755);os.replace(tmp,p)
            finally:
                if os.path.exists(tmp):os.unlink(tmp)
        write(app/file)
        xdg=shutil.which('xdg-user-dir');desk=Path.home()/'Desktop'
        if xdg:
            r=subprocess.run([xdg,'DESKTOP'],capture_output=True,text=True,timeout=10)
            if r.returncode==0 and r.stdout.strip():desk=Path(r.stdout.strip())
        if desk.is_absolute() and desk.is_dir() and desk.resolve()!=Path.home().resolve():write(desk/file)
        else: raise RuntimeError('Application menu shortcut created; Desktop folder unavailable')
