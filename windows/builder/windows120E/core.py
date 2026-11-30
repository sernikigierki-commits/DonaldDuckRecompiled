#!/usr/bin/env python3
"""119S developer preview: prepare regional profiles using user discs, publish atomically."""
import argparse, contextlib, hashlib, json, os, re, shutil, struct, subprocess, sys, tempfile, time, traceback, wave
from pathlib import Path
import regional as r
import delta as nd
ROOT=Path(__file__).resolve().parent
from windows_runtime import bootstrap,copy_alias,install_runtime,engine_name
bootstrap(ROOT)
ORDER=r.ORDER; IDS=r.IDS
PACKS={'uk':('en','fr','es','it','de'),'usa':('en','fr','es','it','de'),'nordic':('nl','sv','da','no','fi'),'pl':('pl',),'br':('pt',),'cz':('cs',),'ru':('ru',)}
NAMES={'uk':'UK / Quack Attack','usa':"USA / Goin' Quackers",'nordic':'Nordic','pl':'Polish','br':'Brazilian','cz':'Czech','ru':'Russian Fargus'}
MARKER='donald-install.json'
def helpers():
    l=r.load_l(); return l,*(l.helper(n) for n in ('f','g','k','d'))
def log(*a):print('[119S]',*a,flush=True)
def sha(p):
    with Path(p).open('rb') as h:return hashlib.file_digest(h,'sha256').hexdigest()
def write_json(p,obj):
    p=Path(p);t=p.with_name(p.name+'.tmp');t.write_text(json.dumps(obj,ensure_ascii=False,indent=2)+'\n',encoding='utf-8');os.replace(t,p)
def validate_packs(editions):
    e=set(editions)
    if not e or not e<=PACKS.keys():raise ValueError('Select at least one supported disc')
    if {'uk','usa'}<=e:raise ValueError('UK and USA share one slot; choose only one')
    if 'ru' in e and not e.intersection({'uk','usa'}):raise ValueError('Russian Fargus requires UK OR USA')
    return [c for c in ORDER if any(c in PACKS[x] for x in e)]
def records_from_bank(p):
    b=p.read_bytes();magic,ver,n,main,common,pool=struct.unpack_from('<8s5I',b)
    if (magic,ver,n,main,common,pool)!=(b'D114TXT1',1,14,730,210,52892) or len(b)<=pool:raise ValueError('Bad text bank')
    rows={}
    for j,(code,ident) in enumerate(zip(ORDER,IDS)):
        at=28+j*3776;c,reg,i=struct.unpack_from('<4s8sI',b,at)
        if c.rstrip(b'\0').decode()!=code or i!=ident:raise ValueError('Bank identity mismatch')
        offsets=struct.unpack_from('<940I',b,at+16)
        if not any(offsets):continue
        vals=[]
        for off in offsets:
            if not off:vals.append(None);continue
            if pool+off>=len(b):raise ValueError('Bank offset out of range')
            vals.append(b[pool+off:b.index(b'\0',pool+off)])
        rows[code]=(code,reg.rstrip(b'\0').decode(),ident,vals[:730],vals[730:])
    return rows
def merged_bank(f,version,editions):
    rows={}
    for e in editions:
        p=version/'profiles'/e/'single-text.bin';rr=records_from_bank(p)
        if set(rr)!=set(PACKS[e]):raise ValueError('Wrong regional bank: '+e)
        if set(rows)&set(rr):raise ValueError('Duplicate languages')
        rows.update(rr)
    codes=validate_packs(editions)
    if set(rows)!=set(codes):raise ValueError('Wrong language union')
    return f.write_bank(version/'text.bin',[rows.get(c,(c,'none',i,[None]*730,[None]*210)) for c,i in zip(ORDER,IDS)])
def active_version(dest):
    m=json.loads((dest/MARKER).read_text(encoding='utf-8'));v=m.get('version','')
    if m.get('schema')!=1 or not re.fullmatch(r'build-[A-Za-z0-9_-]+',v):raise ValueError('Not a compatible 119S installation')
    p=dest/'versions'/v
    if not p.is_dir():raise ValueError('Missing installed version')
    validate_packs(m['editions']);return m,p
def dependencies():
    missing=[x for x in ('ffmpeg','ffprobe') if not shutil.which(x)]
    if not any(shutil.which(x) for x in ('7zz','7z','7za')):missing.append('7-Zip')
    if missing:raise ValueError('Missing dependencies: '+', '.join(missing))
def bundle_verify(root):
    m=json.loads((root/'bundle.json').read_text(encoding='utf-8'))
    if m.get('schema')!=1:raise ValueError('Unsupported builder bundle')
    for rel,h in m['files'].items():
        p=(root/rel).resolve(strict=True)
        if not p.is_relative_to(root.resolve()) or sha(p)!=h:raise ValueError('Bundle integrity: '+rel)
    return m
def prep_base(l,f,g,edition,image,work):
    work.mkdir();meta={}
    if edition in ('uk','usa'):
        raw=l.helper('raw');layout=raw.raw_layout(image);src=image
        if layout=='raw2352':src=work/'normalized.iso';raw.convert_raw(image,src);meta['tail_audit']=raw.checked_tail_padding(src)
        elif layout!='iso2048':raise ValueError('Unsupported disc layout')
        actual,data,files,m=f.extract(src,work/'disc',work,'base',(edition,));bins=m['binaries'];app=Path(bins['donald.exe']['path']).parent
        meta.update(m);meta['iso_sha256']=sha(image)
    else:data,app,files,bins=l.extract(image,work,edition,f,meta)
    return data,app,files,bins,meta
def write_single(f,l,edition,files,p):
    if edition in ('uk','usa'):rows=f.decode_tables(edition,files);f.write_bank(p,[rows[c] if c in PACKS[edition] else (c,'none',i,[None]*730,[None]*210) for c,i in zip(ORDER,IDS)])
    else:l.bank(f,files,edition,p)
    if set(records_from_bank(p))!=set(PACKS[edition]):raise ValueError('Bad regional text bank')
def copy_game(data,app,dest):
    dest.mkdir()
    for p in app.iterdir():
        if p.name.casefold()=='data':continue
        if p.is_dir():shutil.copytree(p,dest/p.name)
        elif p.is_file():shutil.copy2(p,dest/p.name)
    shutil.copytree(data,dest/'Data')
    if not (dest/'Donald.exe').is_file():raise ValueError('Game executable missing')

# 119T-AUDIT: verified regional audio normalization
AUDIO105_SPEC = {'WAVPWBVR.DLL': ('8cb15a774b5b4b14cb55856e04332cd132f22ba2c6e89bddfad6379e228be0d1', '3fa62b1de58c7621bfcca135b2f9fec5253a54fb8915b9602e105977a0510662', 805306368), 'APMP5BVR.DLL': ('2fa20510cd0c71ab58f4ce7dd4185395961aaf8cef590ce221b9dc4f9c42359b', '370aaf5d2bf07430fdd66d952b1deabbc1daa3e60c7a260a3b23d9aecc2088ef', 822083584)}

def audio105_base(b):
    if len(b)<64 or b[:2]!=b'MZ':raise ValueError('Not a PE file')
    p=struct.unpack_from('<I',b,0x3c)[0]
    if p+56>len(b) or b[p:p+4]!=b'PE\0\0' or struct.unpack_from('<H',b,p+24)[0]!=0x10b:raise ValueError('Not PE32')
    return struct.unpack_from('<I',b,p+52)[0]

def audio105_prepare(raw,name,patch):
    source,target,base=AUDIO105_SPEC[name]
    if (patch['source_sha256'],patch['target_sha256'],patch['image_base'])!=(source,target,base):raise ValueError('Wrong audio patch identity: '+name)
    if hashlib.sha256(raw).hexdigest()!=source or len(raw)!=patch['size']:raise ValueError('Unsupported original audio DLL: '+name)
    out=bytearray(raw);last=0
    for off,h in patch['ranges']:
        b=bytes.fromhex(h)
        if not b or off<last or off+len(b)>len(out):raise ValueError('Invalid audio patch range: '+name)
        out[off:off+len(b)]=b;last=off+len(b)
    if hashlib.sha256(out).hexdigest()!=target or audio105_base(out)!=base:raise ValueError('Audio normalization failed: '+name)
    return bytes(out)

def audio105_check(folder):
    for name,(_,target,base) in AUDIO105_SPEC.items():
        p=folder/name
        b=p.read_bytes()
        if hashlib.sha256(b).hexdigest()!=target or audio105_base(b)!=base:raise ValueError('Unprepared audio DLL: '+str(p))
        log('AUDIO_DLL_VERIFIED',name,hex(base))

def runtime119t_preflight(v,p,base,e):
    required=[v/engine_name(),v/'text.bin',v/'launch-env.json',v/'audio-template/SND_CPA.INI',base/'game/Donald.exe',p/'single-text.bin',p/'warning116b.glyphs']
    required.extend(p/'movies'/x for x in ('intro_tagged.mkv','ending_tagged.mkv','ubisoft.wav','gameover.wav','pc/Ubi400X300.avi','pc/GameOver.avi'))
    if e in ('pl','cz'):
        code='pl' if e=='pl' else 'cs'
        required.extend(p/'subtitles'/f'{scene}_{code}.{ext}' for scene in ('intro','ending') for ext in ('srt','ass'))
    if e=='ru':required.append(p/'Textures119r-ru.cnt')
    for file in required:
        if not file.is_file() or not file.stat().st_size:raise ValueError('Runtime asset missing or empty: '+str(file))
    if not (base/'game/Data').is_dir():raise ValueError('Missing game Data directory')
    if e=='ru' and len(list((p/'ru-voices').glob('*.wav')))!=23:raise ValueError('Incomplete Russian voices')
    audio105_check(base/'audio105')
    log('PREFLIGHT_OK',e,len(required),'files')

def copy_audio_dll(game,profile,l,bundle):
    out=profile/'audio105';out.mkdir()
    patches=json.loads((bundle/'patches/audio105.json').read_text(encoding='utf-8'))
    for name in ('APMP5BVR.DLL','WAVPWBVR.DLL'):
        src=l.unique(game,name);(out/name).write_bytes(audio105_prepare(src.read_bytes(),name,patches[name]))
    audio105_check(out)
def make_movies(l,g,f,edition,files,bins,profile,vgm,bundle,base_files=None,base_bins=None):
    dest=profile/'movies';dest.mkdir();pc=dest/'pc';pc.mkdir();aud=profile/'audio-work';aud.mkdir();meta={}
    g.TAGS.update(pl='eng',cs='eng',pt='por',ru='rus')
    for scene,(filename,num,secs) in g.SCENES.items():
        tracks=[]
        for c in PACKS[edition]:
            idx=IDS[ORDER.index(c)];src=files[f'world/sound/bnk_{num+idx}.bnm'];where=aud/f'{scene}-{c}'
            if c=='ru' and scene=='ending':
                where.mkdir();p=where/'stream.wav';pcm=src.read_bytes()[168:]
                if len(pcm)%2:raise ValueError('Fargus ending PCM alignment')
                with wave.open(str(p),'wb') as w:w.setnchannels(1);w.setsampwidth(2);w.setframerate(22050);w.writeframes(pcm)
                info=g.wav_info(p)
            else:p,info=g.decode(vgm,src,where,profile/f'{scene}-{c}.log')
            if info['channels']!=1 or info['sample_rate']!=22050 or abs(info['seconds']-secs)>1:raise ValueError('FMV format '+scene+'/'+c)
            if c=='ru' and (info['pcm_sha256'],info['frames'])!=r.RU_PCM[scene]:raise ValueError('Fargus audio mismatch')
            if edition in ('uk','usa','nordic') and info['pcm_sha256']!=f.PCM_HASHES[edition][num+idx]:raise ValueError('PCM hash mismatch')
            tracks.append((c,p,info));log('AUDIO',edition,scene,c)
        v=bundle/'assets/movies'/f'{scene}.mkv'
        if g.vhash(v)!=g.PS2_HASH[scene]:raise ValueError('HD video changed')
        meta[scene]=g.mux(v,tracks,dest/f'{scene}_tagged.mkv')
    source=base_files if edition=='ru' else files;binary=base_bins if edition=='ru' else bins
    for name,(num,h,c,n) in g.SIDES.items():
        p,info=g.decode(vgm,source[f'world/sound/bnk_{num}.bnm'],aud/name,profile/f'{name}.log')
        if (info['channels'],info['sample_rate'],info['frames'])!=(c,22050,n):raise ValueError('Sidecar format mismatch')
        shutil.copy2(p,dest/f'{name}.wav')
    for key,name in [('gameover.avi','GameOver.avi'),('ubi400x300.avi','Ubi400X300.avi')]:shutil.copy2(binary[key]['path'],pc/name)
    shutil.rmtree(aud);return meta
def create_profile(bundle,version,edition,image,vgm,base_edition=None):
    l,f,g,k,d=helpers();profile=version/'profiles'/edition;profile.mkdir(parents=True);work=profile/'extract-work'
    log('IMPORT',edition,image);data,app,files,bins,meta=prep_base(l,f,g,edition,image,work)
    write_single(f,l,edition,files,profile/'single-text.bin')
    base_files=base_bins=None
    if edition=='ru':
        bp=version/'profiles'/base_edition;bg=bp/'game';base_files=f.index(bg/'Data');base_bins={name:{'path':str(l.unique(bg,name))} for name in ('gameover.avi','ubi400x300.avi')}
        # Data/Textures.cnt from base is unmodified; Russian glyphs and voices are built from these two user discs.
        r.prepare_russian(d,g,base_files,files,profile)
        meta['base_edition']=base_edition
    else:
        game=profile/'game';copy_game(data,app,game)
        if edition=='usa':
            p=game/'Data/Vignette.cnt';b,info=f.usa119e_logo(p.read_bytes());p.write_bytes(b);meta['logo']=info
        if edition=='nordic':
            p=l.unique(game,'glidx6vf.dll');delta=json.loads((bundle/'patches/nordic.json').read_text(encoding='utf-8'));p.write_bytes(nd.apply_delta(p.read_bytes(),delta));log('NORDIC DLL normalized')
        copy_audio_dll(game,profile,l,bundle)
    meta['movies']=make_movies(l,g,f,edition,files,bins,profile,vgm,bundle,base_files,base_bins)
    if edition in ('pl','cz'):l.prepare_subs(bundle,profile,edition,g)
    write_json(profile/'source.json',{'edition':edition,'iso_sha256':meta['iso_sha256'],'base_edition':base_edition,'languages':PACKS[edition]})
    for p in work.glob('*.log'):shutil.copy2(p,profile/('disc-'+p.name))
    shutil.rmtree(work)
    write_json(profile/'files.json',{p.relative_to(profile).as_posix():sha(p) for p in profile.rglob('*') if p.is_file() and not p.name.endswith('.log')})
    log('PROFILE_READY',edition)
def create_fonts(bundle,version,editions):
    l,f,g,k,d=helpers();
    for e in editions:
        p=version/'profiles'/e;actual=p if e!='ru' else version/'profiles'/json.loads((p/'source.json').read_text(encoding='utf-8'))['base_edition']
        # Existing function expects fixed path; temporary alias is never shipped.
        with tempfile.TemporaryDirectory(dir=p) as td:
            alias=Path(td)/'regions/uk';alias.mkdir(parents=True);copy_alias(actual/'game/Data',alias/'Data')
            d.warning116_font(bundle,Path(td),p,argparse.Namespace(skip_warning=False,warning_flip_y=False))
    # Clock patch is only derived from installed PL textures, never included in distribution.
    if 'pl' in editions:
        for e in ('uk','usa','nordic'):
            if e not in editions:continue
            p=version/'profiles'/e
            with tempfile.TemporaryDirectory(dir=p) as td:
                pack=Path(td)
                for name,target in [('uk',p),('nordic',p),('pl',version/'profiles/pl')]:
                    alias=pack/'regions'/name;alias.mkdir(parents=True);copy_alias(target/'game/Data',alias/'Data')
                d.clock_archive(pack,p)
    else:log('Clock texture graft not applied: PL disc absent')
def install(bundle,dest,discs,upgrade=False):
    bundle=bundle.resolve(strict=True);dest=dest.resolve();bundle_verify(bundle);dependencies()
    if dest==bundle or dest.is_relative_to(bundle) or bundle.is_relative_to(dest):raise ValueError('Select a separate installation directory')
    if upgrade:m,previous=active_version(dest);old=set(m['editions'])
    else:
        if dest.exists() and any(dest.iterdir()):raise ValueError('New installation requires empty directory; use Add languages')
        old=set();previous=None
    new=set(discs);editions=old|new;codes=validate_packs(editions)
    if not new:raise ValueError('No new disc selected')
    if old&new:raise ValueError('Already installed edition: '+str(old&new))
    for e,p in discs.items():
        if not p.is_file():raise ValueError('Disc missing: '+str(p))
    if 'ru' in new and not shutil.which('unrar'):raise ValueError('unrar required for Fargus')
    vgm=shutil.which('vgmstream-cli') or str(bundle.parent/'tools/vgmstream/vgmstream-cli.exe')
    if not Path(vgm).is_file():raise ValueError('vgmstream-cli required')
    for binary in (bundle/'engine'/engine_name(),Path(vgm)):
        if os.name!='nt' and shutil.which('ldd'):
            result=subprocess.run(['ldd',str(binary)],capture_output=True,text=True)
            if 'not found' in result.stdout+result.stderr:raise ValueError('Missing runtime libraries for '+str(binary)+'\n'+result.stdout+result.stderr)
    dest.mkdir(parents=True,exist_ok=True);versions=dest/'versions';versions.mkdir(exist_ok=True)
    # Lock is exclusive, and removed even on failure. No active version touched until commit.
    lock=dest/'.install.lock';fd=os.open(lock,os.O_CREAT|os.O_EXCL|os.O_WRONLY,0o600);os.close(fd)
    version=Path(tempfile.mkdtemp(prefix='build-',dir=versions));log('STAGING',version)
    try:
        (version/'profiles').mkdir()
        if previous:
            for e in sorted(old):
                source=previous/'profiles'/e
                for rel,h in json.loads((source/'files.json').read_text(encoding='utf-8')).items():
                    p=(source/rel).resolve(strict=True)
                    if not p.is_relative_to(source.resolve()) or sha(p)!=h:raise ValueError('Existing regional asset changed: '+e+'/'+rel)
                shutil.copytree(source,version/'profiles'/e)
        for e in sorted(new,key=lambda x:x=='ru'):
            create_profile(bundle,version,e,discs[e],vgm,next((x for x in ('uk','usa') if x in editions),None))
        l,f,g,k,d=helpers();bank=merged_bank(f,version,editions);create_fonts(bundle,version,editions)
        for e in editions:
            profile=version/'profiles'/e
            write_json(profile/'files.json',{p.relative_to(profile).as_posix():sha(p) for p in profile.rglob('*') if p.is_file() and p.name!='files.json' and not p.name.endswith('.log')})
        from unified119u import prepare
        prepare(version,editions)
        # A new generation includes its own code; add-on keeps previous version and saves intact.
        for name in ('core.py','regional.py','delta.py','unified119u.py'):
            shutil.copy2(bundle/name,version/name)
        install_runtime(bundle,dest,version)
        shutil.copy2(bundle/'engine/launch-env.json',version/'launch-env.json')
        if (bundle/'engine/compat-template').is_dir():shutil.copytree(bundle/'engine/compat-template',version/'compat-template')
        shutil.copytree(bundle/'engine/audio-template',version/'audio-template')
        write_json(version/'version.json',{'editions':sorted(editions),'enabled':codes,'bank':bank})
        # launcher outside version resolves active marker each time.
        launcher=dest/'play.py';text='''#!/usr/bin/env python3\nimport json,runpy,sys\nfrom pathlib import Path\nr=Path(__file__).resolve().parent\nv=json.loads((r/"donald-install.json").read_text())["version"]\np=r/"versions"/v\nif p.parent!=r/"versions" or not v.startswith("build-"):raise SystemExit("Invalid installation")\nsys.path.insert(0,str(p));sys.argv=[str(p/"core.py"),"play","--target",str(r),*sys.argv[1:]]\nrunpy.run_path(str(p/"core.py"),run_name="__main__")\n'''
        launcher.write_text(text, encoding='utf-8');launcher.chmod(0o755)
        initial=m.get('default_language',codes[0]) if upgrade else codes[0]
        if initial not in codes:initial=codes[0]
        write_json(dest/MARKER,{'schema':1,'version':version.name,'editions':sorted(editions),'enabled':codes,'default_language':initial})
        log('INSTALL_READY',dest,'languages',','.join(codes));return version
    except BaseException:
        # Keep failed generation and logs for inspection; never publish it.
        log('FAILED_STAGE_RETAINED',version);raise
    finally:lock.unlink(missing_ok=True)
def install_audio_ini(version,overlay):
    # 119S-FIX2: the original disc selects an unlifted MMX driver without this overlay.
    src=version/'audio-template/SND_CPA.INI'
    b=src.read_bytes()
    tokens=(b'Sound_ON_OFF=ON',b'File0=WAVPW',b'File0=APMP5',b'Default=WAVPW',b'Default=APMP5')
    if not 0<len(b)<=65536 or not all(t.lower() in b.lower() for t in tokens):
        raise ValueError('Invalid audio driver template: '+str(src))
    dirs=[x for x in overlay.iterdir() if x.name.casefold()=='dll']
    if len(dirs)>1:raise ValueError('Ambiguous overlay DLL directory')
    dll=dirs[0] if dirs else overlay/'DLL'
    if dll.is_symlink():raise ValueError('Unexpected symlink: '+str(dll))
    dll.mkdir(exist_ok=True)
    files=[x for x in dll.iterdir() if x.name.casefold()=='snd_cpa.ini']
    if len(files)>1:raise ValueError('Ambiguous overlay SND_CPA.INI')
    dest=files[0] if files else dll/'SND_CPA.INI'
    if dest.is_symlink():raise ValueError('Unexpected symlink: '+str(dest))
    if dest.is_file() and dest.read_bytes()==b:
        log('AUDIO_INI_READY',dest,sha(dest));return
    if dest.exists():
        backup=dest.with_name(dest.name+'.119s-fix2.bak')
        if not backup.exists():shutil.copy2(dest,backup)
    fd,name=tempfile.mkstemp(prefix='.snd-cpa-',dir=dll)
    try:
        with os.fdopen(fd,'wb') as h:h.write(b)
        os.replace(name,dest)
    finally:Path(name).unlink(missing_ok=True)
    log('AUDIO_INI_READY',dest,sha(dest))

# 119U_NATIVE_RUNTIME
def play(dest,language=None):
    from unified119u import play as native_play
    return native_play(dest,language)

def main():
    a=argparse.ArgumentParser();s=a.add_subparsers(dest='mode',required=True)
    for name in ('install','add'):
        p=s.add_parser(name);p.add_argument('--target',type=Path,required=True);p.add_argument('--disc',action='append',default=[],metavar='REGION=PATH')
    p=s.add_parser('play');p.add_argument('--target',type=Path,required=True);p.add_argument('--language',choices=ORDER)
    args=a.parse_args()
    try:
        if args.mode=='play':return play(args.target.resolve(),args.language)
        discs={}
        for pair in args.disc:
            e,sep,path=pair.partition('=')
            if not sep or e not in PACKS or e in discs:raise ValueError('Invalid or duplicate disc slot')
            discs[e]=Path(path).expanduser().resolve(strict=True)
        install(ROOT,args.target,discs,args.mode=='add');return 0
    except Exception:traceback.print_exc();return 1
if __name__=='__main__':sys.exit(main())
