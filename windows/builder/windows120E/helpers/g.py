from windows_runtime import copy_alias
#!/usr/bin/env python3
"""119G: build standalone movie packs from one verified 119F stage (UK or USA).
PC video is the independent default. Optional user-provided PS2 video is copied,
never its existing audio. No existing runtime, ISO, or 119F stage is modified.
"""
import argparse, hashlib, json, shutil, subprocess, tempfile, wave, zipfile
from pathlib import Path

TAGS=dict(en='eng',fr='fra',es='spa',it='ita',de='deu',nl='nld',sv='swe',da='dan',no='nor',fi='fin')
IDS=dict(en=0,fr=1,es=2,it=3,de=4,nl=9,sv=5,da=6,no=7,fi=8)
SCENES={'intro':('introgame.avi',400,130.633),'ending':('endgame.avi',800,136.467)}
PS2_HASH={'intro':'SHA256=aca5562afa541b8dde7aca80228a03e6b8a8e97d895d970fe02a5ec12c46d728','ending':'SHA256=4d704b1e5b87b16737b258407985c3a744cccc507653212911b2746e05284893'}
SIDES={'ubisoft':(200,'39e0dfb2b06b9b7738da7e4f67c359b055e39ac62efb88261cabeffdc4aadf28',2,520159),'gameover':(600,'798a862e972d0b1a7167a559d02ce52ce0fb27ea8f26ccd9de37f9fc8e87cf8b',1,145530)}

def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def cmd(*args):
    p=subprocess.run([str(x) for x in args],capture_output=True,timeout=600)
    if p.returncode:raise RuntimeError(f'{args[0]}: '+p.stderr.decode(errors='replace')[-3000:])
    return p.stdout

def inside(path,root):
    p=Path(path).resolve(strict=True)
    if not p.is_relative_to(root.resolve()) or not p.is_file():raise ValueError('Invalid staged path: '+str(path))
    return p

def verify(path,root,h):
    p=inside(path,root)
    if sha(p)!=h:raise ValueError('Hash mismatch: '+str(p))
    return p

def select(parent,edition,explicit):
    candidates=[explicit.expanduser().resolve()] if explicit else sorted(parent.glob('stage119f.*'),key=lambda x:x.stat().st_mtime_ns,reverse=True)
    for stage in candidates:
        if stage.parent!=parent or not stage.name.startswith('stage119f.'):raise ValueError('Expected a 119F workspace in '+str(parent))
        p=stage/'report/summary.json'
        if not p.is_file():continue
        d=json.loads(p.read_text(encoding='utf-8'))
        if d.get('status')=='BASE_STAGED_NOT_RUNTIME_INSTALLED' and d.get('base',{}).get('edition')==edition:
            if Path(d['workspace']).resolve()!=stage:raise ValueError('Stale workspace paths')
            return stage,d
    raise ValueError('No successful 119F stage for '+edition)

def validate_plan(d):
    edition=d['base']['edition']; nordic='nordic' in d
    if edition not in ('uk','usa'):raise ValueError('Invalid edition')
    codes=d['fmv_eligible_codes'];expected=[k for k,v in IDS.items() if v<5 or edition=='uk' or nordic]
    if codes!=expected:raise ValueError('Unexpected eligible languages')
    rows={r['code']:r for r in d['languages']}
    if len(rows)!=10 or set(rows)!=set(IDS):raise ValueError('Invalid language plan')
    for k in codes:
        r=rows[k]
        if r['engine_id']!=IDS[k] or r['fmv_status']!='AUDITED_LANGUAGE_SLOT' or r['source']!=('nordic' if IDS[k]>=5 and nordic else edition):raise ValueError('Invalid language source: '+k)
        for s in SCENES:
            if Path(r['fmv'][s]['path']).name.casefold()!=f'bnk_{SCENES[s][1]+IDS[k]}.bnm':raise ValueError('Wrong bank number')
    return [rows[k] for k in codes]

def find_vgm(project,explicit):
    if explicit:
        p=Path(shutil.which(explicit) or explicit).expanduser().resolve()
        if p.is_file():return p
        raise ValueError('Invalid --vgm')
    p=shutil.which('vgmstream-cli')
    if p:return Path(p)
    for root in (Path.home()/'.local/bin',project/'tools',Path.home()/'Pobrane'):
        for p in root.rglob('vgmstream-cli') if root.is_dir() else []:
            if p.is_file():return p
    raise ValueError('vgmstream-cli not found; pass --vgm PATH')

def wav_info(p):
    with wave.open(str(p),'rb') as w:
        c,b,r,n=w.getnchannels(),w.getsampwidth(),w.getframerate(),w.getnframes()
        raw=w.readframes(n)
        if w.getcomptype()!='NONE' or b!=2 or len(raw)!=n*c*b:raise ValueError('Unexpected WAV format')
    return dict(channels=c,sample_rate=r,frames=n,seconds=n/r,pcm_sha256=hashlib.sha256(raw).hexdigest(),wav_sha256=sha(p))

def decode(vgm,bank,dest,log):
    dest.mkdir()
    p=subprocess.run([str(vgm),'-i','-S','0','-o',str(dest/'stream_?s.wav'),str(bank)],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=180)
    log.write_bytes(p.stdout)
    files=sorted(dest.glob('*.wav'))
    if p.returncode or len(files)!=1:raise ValueError('Expected one decoded WAV from '+str(bank))
    return files[0],wav_info(files[0])

def streams(p):return json.loads(cmd('ffprobe','-v','error','-show_streams','-of','json',p))['streams']
def vhash(p):return cmd('ffmpeg','-nostdin','-v','error','-i',p,'-map','0:v:0','-c','copy','-f','hash','-hash','sha256','-').decode().strip()
def mux(video,tracks,out):
    vh=vhash(video);args=['ffmpeg','-nostdin','-v','error','-n','-i',video]
    for k,p,m in tracks:args+=['-i',p]
    args+=['-map','0:v:0']
    for i in range(len(tracks)):args+=['-map',f'{i+1}:a:0']
    args+=['-map_metadata','-1','-map_chapters','-1','-c:v','copy','-c:a','flac']
    for i,(k,p,m) in enumerate(tracks):args += [f'-metadata:s:a:{i}',f'language={TAGS[k]}',f'-disposition:a:{i}','default' if k=='en' else '0']
    cmd(*args,out)
    if vhash(out)!=vh:raise ValueError('Video payload changed')
    ss=streams(out);aud=[x for x in ss if x['codec_type']=='audio']
    if len(aud)!=len(tracks) or len([x for x in ss if x['codec_type']=='video'])!=1:raise ValueError('Wrong stream count')
    for s,(k,p,m) in zip(aud,tracks):
        if s.get('tags',{}).get('language')!=TAGS[k] or s['channels']!=m['channels'] or int(s['sample_rate'])!=m['sample_rate']:raise ValueError('Stream metadata mismatch '+k)
        raw=cmd('ffmpeg','-nostdin','-v','error','-i',out,'-map',f'0:{s["index"]}','-c:a','pcm_s16le','-f','s16le','-')
        if len(raw)!=m['frames']*m['channels']*2 or hashlib.sha256(raw).hexdigest()!=m['pcm_sha256']:raise ValueError('PCM mismatch '+k)
    return dict(file=str(out),sha256=sha(out),video_payload=vh,tracks=[{'code':k,'tag':TAGS[k],**m} for k,p,m in tracks])

def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--project',type=Path,default=Path.home()/'Projekty/DonaldPCRecomp');ap.add_argument('--edition',required=True,choices=('uk','usa'));ap.add_argument('--stage',type=Path);ap.add_argument('--vgm');ap.add_argument('--output',type=Path,default=Path.home()/'Pobrane');ap.add_argument('--ps2-intro',type=Path);ap.add_argument('--ps2-ending',type=Path);a=ap.parse_args()
    if bool(a.ps2_intro)!=bool(a.ps2_ending):ap.error('Specify both PS2 video paths or neither')
    project=a.project.expanduser().resolve();parent=project/'analysis/step119-install';parent.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='stage119g.',dir=parent));logs=run/'report';logs.mkdir();out=run/'movies';out.mkdir();audio=run/'audio';audio.mkdir();meta=dict(status='FAILED',edition=a.edition,workspace=str(run),runtime_modified=False,video_source='PS2' if a.ps2_intro else 'PC',movies={},sidecars={})
    try:
        stage,d=select(parent,a.edition,a.stage);rows=validate_plan(d);meta['source_stage']=str(stage);meta['source_manifest_sha256']=sha(stage/'report/summary.json');meta['languages']=[r['code'] for r in rows]
        for key,name in [('all_text_bank','all-text-candidates.bin'),('fmv_eligible_text_bank','fmv-eligible-text.bin')]:
            p=verify(stage/name,stage,d[key]['sha256']);shutil.copyfile(p,run/name)
        p=verify(d['logo']['path'],stage,d['logo']['sha256']);shutil.copyfile(p,run/'Vignette.english.cnt')
        vgm=find_vgm(project,a.vgm);meta['vgm']=str(vgm)
        for scene,(filename,number,seconds) in SCENES.items():
            original=d['base']['binaries'][filename];src=verify(original['path'],stage,original['sha256']);hd=getattr(a,'ps2_'+scene)
            if hd:
                src=hd.expanduser().resolve(strict=True)
                if vhash(src)!=PS2_HASH[scene]:raise ValueError('Unrecognized PS2 video payload: '+scene)
            tracks=[]
            for row in rows:
                code=row['code'];entry=row['fmv'][scene];bank=verify(entry['path'],stage,entry['sha256']);expected_root=stage/('nordic-disc' if row['source']=='nordic' else 'base-disc')
                if not bank.is_relative_to(expected_root.resolve()):raise ValueError('Incorrect source disc')
                print('[119G] Decode',scene,code,row['source'],flush=True)
                p,m=decode(vgm,bank,audio/f'{scene}-{code}',logs/f'{scene}-{code}.log')
                if m['pcm_sha256']!=entry['audit_pcm_sha256'] or m['channels']!=1 or m['sample_rate']!=22050 or abs(m['seconds']-seconds)>0.75:raise ValueError('Decoded audio mismatch '+scene+'/'+code)
                tracks.append((code,p,{**m,'bank_sha256':entry['sha256'],'source':row['source']}))
            meta['movies'][scene]=mux(src,tracks,out/f'{scene}_tagged.mkv')
            print('[119G] Verified',scene,len(tracks),'tracks',flush=True)
        data=Path(d['base']['data']).resolve(strict=True)
        if not data.is_relative_to((stage/'base-disc').resolve()):raise ValueError('Invalid base Data')
        for name,(num,h,c,n) in SIDES.items():
            matches=[p for p in data.rglob('*') if p.is_file() and p.name.casefold()==f'bnk_{num}.bnm']
            if len(matches)!=1:raise ValueError('Missing sidecar bank '+name)
            bank=verify(matches[0],stage,h);p,m=decode(vgm,bank,audio/name,logs/f'{name}.log')
            if (m['channels'],m['sample_rate'],m['frames'])!=(c,22050,n):raise ValueError('Sidecar format mismatch '+name)
            shutil.copyfile(p,out/f'{name}.wav');meta['sidecars'][name]={**m,'bank_sha256':h}
        for name in ('gameover.avi','ubi400x300.avi'):
            b=d['base']['binaries'][name];p=verify(b['path'],stage,b['sha256']);shutil.copyfile(p,out/('GameOver.avi' if name.startswith('gameover') else 'Ubi400X300.avi'))
        meta['status']='MOVIES_STAGED_NOT_RUNTIME_INSTALLED';(run/'manifest.json').write_text(json.dumps(meta,indent=2)+'\n', encoding='utf-8')
    except Exception as e:meta['error']=str(e);print('[119G] FAILED:',e,flush=True)
    finally:
        (logs/'summary.json').write_text(json.dumps(meta,indent=2)+'\n', encoding='utf-8');a.output.mkdir(parents=True,exist_ok=True);z=a.output/f'report119g-{run.name}.zip'
        with zipfile.ZipFile(z,'w',zipfile.ZIP_DEFLATED) as f:
            for p in sorted(logs.iterdir()):f.write(p,p.name)
        print('[119G] REPORT',z,flush=True)
    return 0 if meta['status']=='MOVIES_STAGED_NOT_RUNTIME_INSTALLED' else 1
if __name__=='__main__':raise SystemExit(main())
