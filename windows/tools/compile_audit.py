"""Compile-check active non-lifted119W sources against Windows headers, no ELF linking."""
import json,subprocess,os,re,concurrent.futures
from pathlib import Path
w=Path(__file__).resolve().parents[1];ref=w/'reference';a=w/'audit/120B';cc=Path(os.environ['LLVM_MINGW_ROOT'])/'bin/x86_64-w64-mingw32-clang';sources=json.loads((w/'audit/120A/engine-sources.json').read_text());out=a/'hle-probes';out.mkdir(exist_ok=True)
paths=[p for p in sources if not Path(p).name.startswith(('recomp_','renderer_dispatch'))]
def check(p):
 argv=[str(cc),'-fsyntax-only','-std=gnu11','-ferror-limit=5','-I'+str(ref/'pcrecomp/runtime/win32hle'),'-I'+str(ref/'pcrecomp/runtime/recomp32'),'-I'+str(ref/'generated/donald'),'-I'+str(ref/'analysis/step96-input-queue'),'-I'+str(w/'deps/SDL2-2.32.10/x86_64-w64-mingw32/include'),'-I'+str(w/'deps/SDL2-2.32.10/x86_64-w64-mingw32/include/SDL2'),str(ref/p)]
 r=subprocess.run(argv,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True);log=out/(p.replace('/','__')+'.log');log.write_text(r.stdout)
 return {'source':p,'returncode':r.returncode,'log':str(log.relative_to(w)),'errors':[line.strip() for line in r.stdout.splitlines() if 'error:' in line]}
with concurrent.futures.ThreadPoolExecutor(max_workers=4) as ex:results=list(ex.map(check,paths))
(a/'hle-compile-audit.json').write_text(json.dumps(results,indent=2));print('checked',len(results),'pass',sum(x['returncode']==0 for x in results),'blocked',sum(x['returncode']!=0 for x in results))
