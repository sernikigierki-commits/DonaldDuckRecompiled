"""Check shipped video-only assets and strict audio DLL rejection on private copies."""
import argparse,json,shutil,subprocess,tempfile
from pathlib import Path
import core,unified119u
p=argparse.ArgumentParser();p.add_argument('target',type=Path);a=p.parse_args();bundle=Path(core.__file__).parent
core.bundle_verify(bundle)
for path in (bundle/'assets/movies').glob('*.mkv'):
 r=subprocess.run(['ffprobe','-v','error','-show_streams','-of','json',str(path)],capture_output=True,check=True)
 streams=json.loads(r.stdout)['streams'];assert streams and all(s['codec_type']=='video' for s in streams),path
 print('VIDEO_ONLY',path.name,[s['codec_name'] for s in streams])
m,v=core.active_version(a.target);editions=set(m['editions']);assert len(m['enabled'])==14
for e in editions:
 profile=v/'profiles'/e;base=v/'profiles'/json.loads((profile/'source.json').read_text(encoding='utf-8'))['base_edition'] if e=='ru' else profile
 core.runtime119t_preflight(v,profile,base,e)
with tempfile.TemporaryDirectory() as td:
 root=Path(td);dlls=root/'dlls';shutil.copytree(v/'profiles/usa/audio105',dlls);core.audio105_check(dlls)
 p=dlls/'WAVPWBVR.DLL';data=bytearray(p.read_bytes());data[-1]^=1;p.write_bytes(data)
 try:core.audio105_check(dlls)
 except ValueError as e:assert 'Unprepared audio DLL' in str(e);print('PASS: tampered guest WAVPWBVR.DLL rejected')
 else:raise AssertionError('Tampered DLL accepted')
 state=root/'state';state.mkdir();(state/'graph119w.txt').write_text('usa\n')
 for lang in m['enabled']:assert unified119u.stable_graph(root,state,editions,lang)=='usa'
print('PASS: video-only distribution,14 languages,all region preflights,strict DLL hashes,graph pin policy')
