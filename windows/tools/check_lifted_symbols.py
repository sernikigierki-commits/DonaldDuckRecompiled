import json,subprocess,sys,re,shlex
from pathlib import Path
w=Path(__file__).resolve().parents[1];original=Path(sys.argv[1]);build=w/'out/windows';mapping={'donald':'analysis/step106-opengl/integration113d.S5WWxZ/donald_merged113d.weak.o','glidx':'analysis/step106-opengl/integration108b7.WjetEF/renderer0000.weak.o','wavpwbvr':'analysis/step105-audio/lift105d17.3w4j0S/wavpwbvr/obj/module.o','apmp5bvr':'analysis/step105-audio/lift105d17.3w4j0S/apmp5bvr/obj/module.o'}
def symbols(paths):
 s=set()
 for p in paths:
  out=subprocess.check_output(['nm','-g','--defined-only',str(p)],text=True)
  for line in out.splitlines():
   words=line.split()
   if len(words)==3 and re.fullmatch(r'sub_[0-9A-Fa-f]+',words[-1]):s.add(words[-1])
 return s
r={}
for group,elf in mapping.items():
 commands=json.loads((build/'compile_commands.json').read_text());objs=[]
 for c in commands:
  args=shlex.split(c['command']);output=args[args.index('-o')+1]
  if f'CMakeFiles/lift_{group}.dir/' in output:objs.append(Path(c['directory'])/output)
 assert objs
 for p in objs:assert p.read_bytes()[:2]==b'\x64\x86',(p,'notAMD64 COFF')
 expected=symbols([original/elf]);actual=symbols(objs);r[group]={'coff_objects':len(objs),'expected_functions':len(expected),'actual_functions':len(actual),'missing':sorted(expected-actual),'extra':sorted(actual-expected)}
(w/'audit/120B/lifted-symbol-comparison.json').write_text(json.dumps(r,indent=2));print(json.dumps(r));assert all(not x['missing'] and not x['extra'] for x in r.values())
