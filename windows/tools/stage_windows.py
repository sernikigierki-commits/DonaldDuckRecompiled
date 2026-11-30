"""Stage a PE executable and its non-system import closure; reject missing DLLs."""
import argparse,hashlib,json,re,shutil,subprocess
from pathlib import Path
W=Path(__file__).resolve().parents[1];p=argparse.ArgumentParser();p.add_argument('exe',type=Path);p.add_argument('dest',type=Path);a=p.parse_args()
cc=W/'toolchains/llvm-mingw-20261117-ucrt-ubuntu-22.04-x86_64';dirs=[W/'deps/SDL2-2.32.10/x86_64-w64-mingw32/bin',cc/'x86_64-w64-mingw32/bin',W/'deps/msys2/ucrt64/bin']
lookup={}
for d in dirs:
 for f in d.glob('*.dll'):lookup.setdefault(f.name.lower(),f)
system=set('avicap32 kernel32 ntdll user32 gdi32 opengl32 advapi32 ole32 oleaut32 shell32 shlwapi winmm ws2_32 iphlpapi setupapi imm32 version comdlg32 comctl32 secur32 crypt32 bcrypt bcryptprimitives usp10 dwrite dxgi d3d11 d3d12 d3d9 mf mfplat mfreadwrite mfuuid avrt dwmapi uxtheme hid powrprof normaliz userenv propsys rpcrt4 netapi32 winhttp wininet dbghelp psapi ncrypt wsock32 gdiplus msimg32 cfgmgr32 ksuser msacm32 msvcrt ucrtbase dnsapi wldap32 authz sspicli'.split())
a.dest.mkdir(parents=True,exist_ok=True);queue=[a.exe];seen={};imports={}
while queue:
 f=queue.pop();name=f.name.lower()
 if name in seen:continue
 b=f.read_bytes()
 if b[:2]!=b'MZ':raise ValueError('Not PE: '+str(f))
 digest=hashlib.sha256(b).hexdigest();target=a.dest/f.name
 if target.exists() and hashlib.sha256(target.read_bytes()).hexdigest()!=digest:raise ValueError('Refusing overwrite: '+str(target))
 if not target.exists():shutil.copy2(f,target)
 seen[name]={'sha256':digest,'source':str(f.resolve().relative_to(W)),'bytes':len(b)}
 text=subprocess.check_output([str(cc/'bin/llvm-objdump'),'-p',str(f)],text=True)
 deps=re.findall(r'DLL Name:\s*(\S+)',text);imports[name]=deps
 for dep in deps:
  key=dep.lower()
  if key.removesuffix('.dll') in system or key.startswith(('api-ms-','ext-ms-')):continue
  if key not in lookup:raise ValueError('Missing runtime '+dep+' required by '+f.name)
  queue.append(lookup[key])
(a.dest/'runtime-manifest.json').write_text(json.dumps({'files':seen,'imports':imports},indent=2)+'\n');print('Staged',len(seen),'PE files in',a.dest)
