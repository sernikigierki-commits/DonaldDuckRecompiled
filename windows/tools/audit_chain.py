"""Read-only provenance and portability inventory. Pass original project root."""
import json,re,subprocess,sys
from pathlib import Path
w=Path(__file__).resolve().parents[1];b=Path(sys.argv[1]).resolve();a=w/'audit/120A'
inputs=json.loads((a/'linux-link-inputs.json').read_text());inventory=json.loads((a/'source-inventory.json').read_text());manifest=json.loads((a/'protected-before.json').read_text());objects=[];sources=[]
for inp in inputs:
 if inp.endswith('.c'):sources.append(inp);continue
 rows=subprocess.check_output(['readelf','-Ws',str(b/inp)],text=True).splitlines();names=[r.split()[-1] for r in rows if ' FILE ' in r];found=[]
 for n in names:
  if '/wavpwbvr/' in inp or '/apmp5bvr/' in inp:p=Path(inp).parent.parent/'generated'/n
  elif 'donald_merged' in inp:p=Path('analysis/step69-yield')/n if 'step69' in n else Path('analysis')/n if 'jit33' in n else Path('generated/donald')/n
  elif 'renderer0000' in inp:p=Path('analysis/renderer44.LJvcf9/generated')/n
  else:p=Path(inp).parent/n
  if not (b/p).is_file():
   matches=[x['path'] for x in inventory if Path(x['path']).name==n]
   assert len(matches)==1,(inp,n,matches);p=Path(matches[0])
  found.append(str(p));sources.append(str(p))
 weak=[r.split()[-1] for r in rows if ' WEAK ' in r and ' FUNC ' in r and ' UND ' not in r]
 objects.append({'object':inp,'sources':found,'weak_functions':weak,'elf_sha256':manifest[inp]['sha256']})
(a/'object-source-map.json').write_text(json.dumps(objects,indent=2));(a/'engine-sources.json').write_text(json.dumps(sources,indent=2))
seen=set();unresolved=[]
def visit(p):
 if p in seen:return
 seen.add(p);text=(b/p).read_text(errors='replace')
 for n in re.findall(r'^\s*#\s*include\s*"([^"]+)"',text,re.M):
  q=Path(n)
  if q.is_absolute():q=q.relative_to(b) if q.is_relative_to(b) else q
  else:
   choices=[Path(p).parent/q,Path('pcrecomp/runtime/win32hle')/q,Path('pcrecomp/runtime/recomp32')/q,Path('generated/donald')/q,Path('analysis/step96-input-queue')/q]
   q=next((q for q in choices if (b/q).is_file()),None)
  if q is None or not (b/q).is_file():unresolved.append({'from':p,'include':n});continue
  q=str((b/q).resolve().relative_to(b));visit(q)
for p in sources:visit(p)
(a/'engine-include-closure.json').write_text(json.dumps(sorted(seen),indent=2));(a/'unresolved-includes.json').write_text(json.dumps(unresolved,indent=2))
patterns={'memory':r'mmap|munmap|mprotect|madvise|process_vm_[a-z]+|/proc/self/maps','thread':r'pthread_[a-z_]+|sem_[a-z_]+|sched_[a-z_]+','clock':r'clock_gettime|nanosleep|gettimeofday','process':r'fork\(|vfork\(|execvp|execlp|popen|pipe\(|waitpid|posix_spawn','filesystem':r'openat|unlinkat|fstatat|readlink|statx|realpath|lstat|symlink','graphics':r'egl[A-Z][A-Za-z]+|glX[A-Z][A-Za-z]+','assembly':r'__asm__|__asm|\basm\s*\(','loader':r'dlopen|dlsym|dlclose'}
report=[]
for p in sorted(seen):
 for i,line in enumerate((b/p).read_text(errors='replace').splitlines(),1):
  for kind,pat in patterns.items():
   if re.search(pat,line):report.append({'path':p,'line':i,'category':kind,'text':line[:240]})
(a/'portability-sites.json').write_text(json.dumps(report,indent=2));print('Sources',len(sources),'closure',len(seen),'unresolved',unresolved,'portability sites',len(report))
