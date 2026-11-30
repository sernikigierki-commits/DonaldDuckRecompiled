"""119U: one process, one graph, native language selection. No original ISO needed after import."""
import hashlib,json,os,shutil,subprocess,sys,tempfile,time
from pathlib import Path
from windows_runtime import copy_alias,engine_name
REGIONS={'uk':0,'usa':0,'pl':1,'nordic':2,'br':3,'ru':4,'cz':5}
TAGS=dict(en='eng',pl='pol',fr='fra',es='spa',it='ita',de='deu',nl='nld',sv='swe',da='dan',no='nor',fi='fin',pt='por',ru='rus',cs='ces')
PRIORITY=('uk','usa','pl','nordic','cz','br')
def log(*a):print('[119W]',*a,flush=True)
def core():
    import core as c
    return c

def rel_link(src,dst):
    if not src.is_file():raise ValueError('Missing asset '+str(src))
    dst.parent.mkdir(parents=True,exist_ok=True)
    copy_alias(src,dst)

def run(*args):return subprocess.check_output([str(x) for x in args],stderr=subprocess.PIPE)
def pcm(path,idx):return hashlib.sha256(run('ffmpeg','-nostdin','-v','error','-i',path,'-map',f'0:{idx}','-c:a','pcm_s16le','-f','s16le','-')).hexdigest()
def merge_movies(c,g,profiles,editions,codes,out):
    out.mkdir()
    for scene in ('intro','ending'):
        order=sorted(editions);paths=[profiles/e/'movies'/f'{scene}_tagged.mkv' for e in order]
        streams={};hashes={}
        for e,p in zip(order,paths):
            if g.vhash(p)!=g.PS2_HASH[scene]:raise ValueError('Wrong PS2 video '+str(p))
            aud=[s for s in g.streams(p) if s['codec_type']=='audio']
            if len(aud)!=len(c.PACKS[e]):raise ValueError('Wrong audio count '+e)
            for code,s in zip(c.PACKS[e],aud):
                tag=s.get('tags',{}).get('language');expected='eng' if code in ('pl','cs') else TAGS[code]
                if tag!=expected:raise ValueError(f'Wrong input audio tag {code}: {tag}')
                streams[code]=(order.index(e),s['index']);hashes[code]=pcm(p,s['index'])
        args=['ffmpeg','-nostdin','-v','error','-n']
        for p in paths:args+=['-i',str(p)]
        args+=['-map','0:v:0']
        for code in codes:
            a,b=streams[code];args+=['-map',f'{a}:{b}']
        args+=['-map_metadata','-1','-map_chapters','-1','-c','copy']
        for i,code in enumerate(codes):args+=[f'-metadata:s:a:{i}',f'language={TAGS[code]}',f'-disposition:a:{i}','default' if i==0 else '0']
        target=out/f'{scene}_tagged.mkv';run(*args,target)
        if g.vhash(target)!=g.PS2_HASH[scene]:raise ValueError('Output video changed')
        aud=[s for s in g.streams(target) if s['codec_type']=='audio']
        if len(aud)!=len(codes):raise ValueError('Output audio count')
        for code,s in zip(codes,aud):
            if s.get('tags',{}).get('language')!=TAGS[code] or pcm(target,s['index'])!=hashes[code]:raise ValueError('Output PCM mismatch '+code)
        log('FMV_READY',scene,','.join(codes))

# Exact archive and decoded-member hashes from 119F / 119T, not relaxed checks.
VIGNETTE_BASE_SHA={'uk':'e2619abcf0a3e5bfc18f7be566679fdc1a373b85b54e16439cb89d9884819210','nordic':'e2619abcf0a3e5bfc18f7be566679fdc1a373b85b54e16439cb89d9884819210','usa':'d0c296a15077f90feec8d10d427a825197424181969295e061b17a17a45df18f'}
USA_LOGO_SHA='b63630a07ed8a1aa06d4c71cc3a23715f690fad7964a87f228237b80cd89ee44'
BR_VIGNETTE_SHA='3399662936bc31f577115ae7a8e14b6fcfafcb0920d94628ca25bf5ddf7d4f80'

def archive_file(data,name):
    matches=[p for p in data.iterdir() if p.name.casefold()==name.casefold() and p.is_file()]
    if len(matches)!=1:raise ValueError(f'Expected exactly one {name} in {data}; found {len(matches)}')
    return matches[0]

def portuguese_vignette(d,base,base_bytes,br_bytes):
    sha=lambda b:hashlib.sha256(b).hexdigest()
    if sha(base_bytes)!=VIGNETTE_BASE_SHA[base]:raise ValueError('Unexpected base Vignette SHA '+base+': '+sha(base_bytes))
    if sha(br_bytes)!=BR_VIGNETTE_SHA:raise ValueError('Unexpected Brazilian Vignette SHA: '+sha(br_bytes))
    expected=dict(d.PT118X_ASSETS)
    if base=='usa':
        for name in ('donald_uk.gf','donald_us.gf'):
            expected[name]=(USA_LOGO_SHA,expected[name][1])
    # Inspect all six member hashes before patching; retain strict payload checks.
    bi,pi=d.vignette_index(base_bytes),d.vignette_index(br_bytes)
    for name,(old,new) in expected.items():
        observed=(sha(d.vignette_payload(base_bytes,bi[name])),sha(d.vignette_payload(br_bytes,pi[name])))
        log('PT_VIGNETTE_MEMBER',base,name,*observed)
        if observed!=(old,new):raise ValueError(f'Vignette member SHA mismatch {base}/{name} expected {old}/{new} got {observed}')
    result,rows=d.patch118x_vignette(base_bytes,br_bytes,expected)
    log('PT_VIGNETTE_READY',base,sha(result),len(rows))
    return result

def prepare(version,editions):
    c=core();l,f,g,k,d=c.helpers();editions=set(editions);codes=c.validate_packs(editions);profiles=version/'profiles';base=next(e for e in PRIORITY if e in editions);bp=profiles/base
    out=version/'unified119u'
    if out.exists():raise ValueError('Unified directory already exists; use a fresh generation')
    out.mkdir();log('GRAFT_BASE',base)
    # Previous 119D routes PL and Nordic files by region, while PT/RU use named voice grafts.
    # The original 119D router chooses region-specific level and sound files.
    for e in sorted(editions):
        p=profiles/e;rid=REGIONS[e];data=p/'game/Data' if e!='ru' else bp/'game/Data';folder=out/'archives'/str(rid)
        texture=archive_file(data,'Textures.cnt');vignette=archive_file(data,'Vignette.cnt')
        if (p/'Textures115d.cnt').is_file():texture=p/'Textures115d.cnt'
        if e=='ru':
            texture=p/'Textures119r-ru.cnt'
            if (bp/'Textures115d.cnt').is_file():
                folder.mkdir(parents=True,exist_ok=True);target=folder/'Textures.cnt'
                target.write_bytes(d.patch118s_glyphs((bp/'Textures115d.cnt').read_bytes(),texture.read_bytes()));texture=target
        if e=='br' and base in ('uk','usa'):
            # Restore the original selective glyph patch for standard (UK/USA/Nordic) bases.
            base_texture=bp/'Textures115d.cnt' if (bp/'Textures115d.cnt').is_file() else archive_file(bp/'game/Data','Textures.cnt')
            if base in ('uk','usa','nordic'):
                folder.mkdir(parents=True,exist_ok=True);target=folder/'Textures.cnt';target.write_bytes(d.patch118f_glyph(base_texture.read_bytes(),texture.read_bytes()));texture=target
                target=folder/'Vignette.cnt'
                blob=portuguese_vignette(d,base,archive_file(bp/'game/Data','Vignette.cnt').read_bytes(),vignette.read_bytes())
                target.write_bytes(blob);vignette=target
            else:log('EXPERIMENTAL',base,'+ BR: original Portuguese archives')
        for src,name in ((texture,'Textures.cnt'),(vignette,'Vignette.cnt')):
            dest=folder/name
            if src!=dest:rel_link(src,dest)
    if 'br' in editions:
        voices=out/'pt-voices';voices.mkdir()
        index=f.index(profiles/'br/game/Data')
        for name,h in d.PT118K_VOICES.items():
            src=index[name.casefold()]
            if c.sha(src)!=h:raise ValueError('PT voice mismatch '+name)
            rel_link(src,voices/src.name)
        log('PT_VOICES',len(d.PT118K_VOICES))
    merge_movies(c,g,profiles,editions,codes,out/'movies')
    c.write_json(out/'plan.json',{'base':base,'editions':sorted(editions),'codes':codes,'format':1})
    log('UNIFIED_READY',','.join(codes))
    return out

def boot_edition(editions,code):
    c=core();selected=next(e for e in editions if code in c.PACKS[e]);western=next((e for e in ('uk','usa') if e in editions),None)
    if selected in ('uk','usa','pl'):return selected
    if selected in ('nordic','br','ru'):return western or selected
    if selected=='cz':return 'pl' if 'pl' in editions else 'cz'
    raise ValueError('Unknown language')

def stable_graph(dest,state,editions,code):
    marker=state/'graph119w.txt'
    if marker.is_file():
        base=marker.read_text(encoding='utf-8').strip()
        if base not in editions or base=='ru':raise ValueError('Saved graph no longer installed: '+base)
        return base
    # Recover previous actual boot graph, not the last selected language.
    for lp in sorted((dest/'logs').glob('game-*-119v.log'),key=lambda p:p.stat().st_mtime_ns,reverse=True):
        with lp.open('rb') as f:line=f.readline(1024).decode(errors='replace').split()
        if len(line)>=3 and line[:2]==['[119V]','BOOT_GRAPH'] and line[2] in editions and line[2]!='ru':
            log('GRAPH_RECOVERED',line[2],lp.name);return line[2]
    return boot_edition(editions,code)

def build_boot(v,u,game,editions,base):
    # Same private startup tree + union of sound directories as 119D, never mutate ISO imports.
    shutil.copytree(v/'profiles'/base/'game',game)
    sound=game/'Data/World/Sound'
    existing={p.relative_to(sound).as_posix().casefold() for p in sound.rglob('*') if p.is_file()}
    for e in ('uk','usa','pl','nordic','cz','br'):
        if e not in editions or e==base:continue
        source=v/'profiles'/e/'game/Data/World/Sound'
        for p in source.rglob('*'):
            if not p.is_file():continue
            rel=p.relative_to(source)
            if len(rel.parts)<2 or p.suffix.lower() not in ('.wav','.csb'):continue
            key=rel.as_posix().casefold()
            if key not in existing:
                dest=sound/rel;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,dest);existing.add(key)

def build_pack(v,u,pack,editions,base):
    # Original router expects pack/regions/{uk,pl,nordic}/Data. Relative links refer to imported trees.
    western=next((e for e in ('uk','usa') if e in editions),None)
    mapping={'uk':western or base,'pl':'pl' if 'pl' in editions else 'cz' if 'cz' in editions else base,'nordic':'nordic' if 'nordic' in editions else base}
    for region,e in mapping.items():
        alias=pack/'regions'/region;alias.mkdir(parents=True)
        copy_alias(v/'profiles'/e/'game/Data',alias/'Data')
    log('PACK',mapping)
    return western

def play(dest,language=None):
    c=core();m,v=c.active_version(dest);codes=c.validate_packs(m['editions']);editions=set(m['editions']);u=v/'unified119u';plan=json.loads((u/'plan.json').read_text(encoding='utf-8'))
    if plan['codes']!=codes or set(plan['editions'])!=editions:raise ValueError('Invalid unified plan')
    state=dest/'state';state.mkdir(exist_ok=True);last=state/'language.txt';code=language or (last.read_text(encoding='utf-8').strip() if last.is_file() else m['default_language'])
    if code not in codes:raise ValueError('Language not installed: '+str(code))
    selected=next(e for e in editions if code in c.PACKS[e]);base=stable_graph(dest,state,editions,code);p=v/'profiles'/base
    data=state/'unified119u'
    if not data.exists():
        old=state/selected
        if old.is_dir():shutil.copytree(old,data);log('SAVE_SEED',selected)
        else:data.mkdir()
    overlay=data/'overlay';opts=overlay/'Data/Options';opts.mkdir(parents=True,exist_ok=True)
    (overlay/'Data/SaveGame').mkdir(exist_ok=True)
    for name,txt in [('resolution108.cfg','640 480\n'),('fullscreen108.cfg','0 0\n')]:
        q=opts/name
        if not q.exists():q.write_text(txt, encoding='utf-8')
    c.install_audio_ini(v,overlay)
    compat=data/'compat_c'
    if not compat.exists():
        if (v/'compat-template').is_dir():shutil.copytree(v/'compat-template',compat)
        else:compat.mkdir()
    for q in ('WINDOWS/UbiSoft','WINDOWS/TEMP'):(compat/q).mkdir(parents=True,exist_ok=True)
    for e in sorted(editions):
        pp=v/'profiles'/e;bb=v/'profiles'/json.loads((pp/'source.json').read_text(encoding='utf-8'))['base_edition'] if e=='ru' else pp;c.runtime119t_preflight(v,pp,bb,e)
    env={a:b for a,b in os.environ.items() if not a.startswith('DONALD_')};env.update(json.loads((v/'launch-env.json').read_text(encoding='utf-8')))
    for key in ('DONALD_119S_PROFILE_MASK','DONALD_119S_REQUEST','DONALD_119S_CURRENT'):env.pop(key,None)
    # Restore the original launcher flags, including renderer feature toggles. GPU selection stays portable.
    env.update(DONALD_114F_BANK=str(v/'text.bin'),DONALD_114F_LANGUAGE=code,DONALD_119I_MASK=str(sum(1<<c.ORDER.index(x) for x in codes)),DONALD_119U_CURRENT=str(last),DONALD_114H_BOOT={'br':'pt','cz':'cs','usa':'uk'}.get(selected,selected),DONALD_AUDIO105_ROOT=str(p/'audio105'),DONALD_COMPAT_C=str(compat),DONALD_SAVE_OVERLAY=str(overlay),DONALD_CD_LABEL='DONALD',DONALD_FMV_ROOT=str(u/'movies'),DONALD_FMV_115C_ROOT=str(u/'movies'),DONALD_116B_WARNING='1',DONALD_116B_SECONDS='5',DONALD_116B_FONT=str((v/'profiles'/selected)/'warning116b.glyphs'),DONALD_116B_FONT_SOURCE='original-gf8888')
    for e in editions:
        pp=v/'profiles'/e;rid=REGIONS[e];env['DONALD_119U_MOVIE_'+str(rid)]=str(pp/'movies')
    for e,keys in [('pl',('DONALD_FMV_SUB_ROOT',)),('cz',('DONALD_119D_CS_SUB_ROOT',))]:
        for key in keys:env[key]=str(v/'profiles'/e/'subtitles') if e in editions else ''
    for rid,key in [(0,'DONALD_115D_CLOCK_CNT'),(2,'DONALD_119V_NORDIC_CNT'),(3,'DONALD_118H_PT_CNT'),(4,'DONALD_118S_RU_CNT'),(5,'DONALD_119B_CZ_TEXTURES')]:
        q=u/'archives'/str(rid)/'Textures.cnt';env[key]=str(q) if q.is_file() else ''
    for rid,key in [(3,'DONALD_118X_PT_VIGNETTE'),(5,'DONALD_119B_CZ_VIGNETTE')]:
        q=u/'archives'/str(rid)/'Vignette.cnt';env[key]=str(q) if q.is_file() else ''
    env.update(DONALD_118K_VOICES=str(u/'pt-voices') if 'br' in editions else '',DONALD_118S_RU_VOICES=str(v/'profiles/ru/ru-voices') if 'ru' in editions else '')
    for scene in ('intro','ending'):
        if not (u/'movies'/f'{scene}_tagged.mkv').is_file():raise ValueError('Missing unified movie')
    a0=u/'archives/0';a2=u/'archives/2'
    env['DONALD_119V_SHARED_CNT']='1' if all((a0/n).is_file() and (a2/n).is_file() and c.sha(a0/n)==c.sha(a2/n) for n in ('Textures.cnt','Vignette.cnt')) else '0'
    logs=dest/'logs';logs.mkdir(exist_ok=True);lp=logs/f'game-{time.time_ns()}-119w.log'
    lock=dest/'.play119v.lock';fd=os.open(lock,os.O_CREAT|os.O_EXCL|os.O_WRONLY,0o600);os.close(fd)
    try:
        with tempfile.TemporaryDirectory(prefix='boot119v-',dir=state) as td:
            root=Path(td);game=root/'game';build_boot(v,u,game,editions,base);western=build_pack(v,u,root/'pack',editions,base)
            # Original 119D explicitly replaces startup global archives for selected region.
            archives=u/'archives'/str(REGIONS[selected]);
            for name in ('Textures.cnt','Vignette.cnt'):
                target=archive_file(game/'Data',name);shutil.copy2(archives/name,target)
            env.update(DONALD_ORIGINAL_DIR=str(game),DONALD_CD_ROOT=str(game),DONALD_114G_PACK=str(root/'pack'),DONALD_114I_FULL_NORDIC='1' if base=='nordic' and not western else '0')
            # The graph and its linked banks are always read from the private boot tree.
            env['DONALD_119W_GRAPH']=base
            western_voice=next((e for e in ('uk','usa') if e in editions),None)
            for rid,e in [(0,western_voice),(1,'pl'),(2,'nordic'),(3,'br'),(4,western_voice),(5,'cz')]:
                env['DONALD_119W_VOICE_'+str(rid)]=str(v/'profiles'/e/'game/Data/World/Sound') if e in editions else ''
            graph_marker=state/'graph119w.txt'
            if not graph_marker.exists():
                tmp=graph_marker.with_suffix('.tmp');tmp.write_text(base+'\n', encoding='utf-8');os.replace(tmp,graph_marker)
            log('BOOT_GRAPH',base,'initial',code,'graph_pinned=1 native_router=119D');last.write_text(code+'\n', encoding='utf-8')
            with lp.open('wb') as h:
                h.write((f'[119W] BOOT_GRAPH {base} initial={code} graph_pinned=1\n').encode())
                proc=subprocess.Popen([str(v/engine_name()),str(game/'Donald.exe')],cwd=game,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
                try:
                    for line in proc.stdout:h.write(line);sys.stdout.buffer.write(line);sys.stdout.buffer.flush()
                    rc=proc.wait()
                finally:
                    if proc.poll() is None:proc.terminate();proc.wait()
    finally:lock.unlink(missing_ok=True)
    log('EXIT',rc,'log',lp)
    if rc==119:raise RuntimeError('Unexpected legacy restart: wrong engine binary')
    return rc
