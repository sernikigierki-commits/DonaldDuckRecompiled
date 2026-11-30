#!/usr/bin/env python3
"""119R: isolated UK/USA + verified Fargus localization. No Fargus levels or DLLs.
Requires installed 119D engine and the prior extracted 119F and 119L stages.
PS2 video by default (video only from 119D), or --pc-video for isolation.
"""
import argparse,base64,hashlib,json,os,shlex,shutil,struct,subprocess,tempfile,time,types,wave,zipfile,zlib
from pathlib import Path
ORDER=('en','pl','fr','es','it','de','nl','sv','da','no','fi','pt','ru','cs')
IDS=(0,0,1,2,3,4,9,5,6,7,8,0,0,0)
CODES=('en','fr','es','it','de','ru')
MASK=sum(1<<ORDER.index(c) for c in CODES)
RU_PCM={'intro':('fdc716462e9013a606dd3647a027a5475c63df6d95e152f1d4b93ba315c67489',2880391),'ending':('4e4099657f78d07e34f36312736bcac45ee7584bcb70953f502ec5f41c19fba9',3008392)}
SIDE_PCM={'ubisoft':'09bff31aa715d472c095766f7328528a81437e0cc1893104bd31d151eb14cf1c','gameover':'d31633cce5567121814d7cb68c5b2b36a65771a42ac3fa5b00ece470a2801ed3'}
def load_l():
    path=Path(__file__).with_name('helpers')/'l.py'
    m=types.ModuleType('step119lfix');m.__file__=str(path)
    exec(compile(path.read_bytes(),str(path),'exec'),m.__dict__);return m

def select_ru(parent,explicit,l,f):
    candidates=[explicit.resolve()] if explicit else sorted([*parent.glob('test119l-ru.*'),*parent.glob('test119lfix-ru.*')],key=lambda p:p.stat().st_mtime_ns,reverse=True)
    for root in candidates:
        if root.parent!=parent or not (root/'summary.json').is_file():continue
        meta=json.loads((root/'summary.json').read_text(encoding='utf-8'))
        if meta.get('edition')!='ru' or meta.get('status')!='PREPARED_FARGUS_RUNTIME_BLOCKED' or Path(meta.get('workspace','/')).resolve()!=root or meta.get('iso_sha256')!=l.IMAGE_HASHES['ru']:continue
        data=Path(meta['data_source']).resolve(strict=True)
        if not data.is_relative_to(root/'payload') or data.name.casefold()!='data':raise ValueError('Invalid Fargus source root')
        return root,l.verify_tree(data,l.DATA['ru'],f)
    raise ValueError('Missing verified Fargus 119L stage; run step119l.py --edition ru first')

def ru_record(l,f,files):
    raw=files['world/levels/fix.sna'].read_bytes();b=raw[4:]
    hits=[(va,at,size) for mod,idx,va,at,size in f.blocks(b) if (mod,idx)==(14,0) and size]
    if len(hits)!=1:raise ValueError('Unexpected Fargus text block')
    va,at,size=hits[0];block=b[at:at+size]
    _,main=f.parse_table(block,va,730,96,l.ANCHORS['ru']);_,common=f.parse_table(block,va,210,0,b'Antibug')
    return ('ru','fargus',0,main,common)

def bank(f,l,edition,base_files,ru_files,dest):
    rows=f.decode_tables(edition,base_files);rows['ru']=ru_record(l,f,ru_files)
    records=[rows[c] if c in CODES else (c,'none',i,[None]*730,[None]*210) for c,i in zip(ORDER,IDS)]
    meta=f.write_bank(dest,records);validate_bank(dest.read_bytes());return meta

def validate_bank(b):
    if struct.unpack_from('<8s5I',b)!=(b'D114TXT1',1,14,730,210,52892):raise ValueError('Invalid bank ABI')
    for j,(c,i) in enumerate(zip(ORDER,IDS)):
        at=28+j*3776;code,region,ident=struct.unpack_from('<4s8sI',b,at)
        if code.rstrip(b'\0').decode()!=c or ident!=i:raise ValueError('Bad bank identity '+c)
        offsets=struct.unpack_from('<940I',b,at+16)
        if bool(any(offsets))!=(c in CODES):raise ValueError('Bad availability '+c)
        for off in offsets:
            if off and (52892+off>=len(b) or b.find(b'\0',52892+off)<0):raise ValueError('Bad text offset '+c)
    return MASK

def prepare_russian(d,g,base_files,ru_files,out):
    base_cnt=base_files['textures.cnt'].read_bytes();ru_cnt=ru_files['textures.cnt'].read_bytes()
    result=d.patch118s_glyphs(base_cnt,ru_cnt)
    # 118U tested this graft; keep original base archives outside the localized font slots.
    target=out/'Textures119r-ru.cnt';target.write_bytes(result)
    voices=out/'ru-voices';voices.mkdir();rows={}
    for name,expected in d.RU118U_VOICES.items():
        key='world/sound/english/'+name
        orig=base_files[key];src=ru_files[key]
        sr,n=d.wav118u_info(orig)
        if sr!=11025:raise ValueError('Unexpected base voice sample rate '+name)
        rows[name]=d.convert118u_voice(src,voices/orig.name,expected)
        rows[name]['base_sha256']=g.sha(orig)
        print('[119R] RU_VOICE_READY',name,flush=True)
    return target,voices,{'glyphs':len(d.RU118S_GLYPHS),'archive_sha256':g.sha(target),'voices':rows}

def prepare_movies(l,g,base,stage,sd,files,ru_files,out,vgm,pc,ps2):
    dest=out/'movies';dest.mkdir();pcc=dest/'pc';pcc.mkdir();aud=out/'audio';aud.mkdir();g.TAGS['ru']='rus'
    plan={x['code']:x for x in g.validate_plan(sd)};meta={}
    for scene,(filename,num,secs) in g.SCENES.items():
        tracks=[]
        for code in CODES:
            src=(ru_files if code=='ru' else files)[f'world/sound/bnk_{num+IDS[ORDER.index(code)]}.bnm']
            where=aud/f'{scene}-{code}'
            if code=='ru' and scene=='ending':
                where.mkdir();p=where/'stream.wav';pcm=src.read_bytes()[168:]
                if len(pcm)%2:raise ValueError('Invalid Fargus ending PCM')
                with wave.open(str(p),'wb') as w:w.setnchannels(1);w.setsampwidth(2);w.setframerate(22050);w.writeframes(pcm)
                info=g.wav_info(p)
            else:p,info=g.decode(vgm,src,where,out/f'{scene}-{code}.log')
            if info['channels']!=1 or info['sample_rate']!=22050 or abs(info['seconds']-secs)>1:raise ValueError('FMV format mismatch '+scene+'/'+code)
            if code=='ru':
                if (info['pcm_sha256'],info['frames'])!=RU_PCM[scene]:raise ValueError('Fargus PCM mismatch '+scene)
            elif info['pcm_sha256']!=plan[code]['fmv'][scene]['audit_pcm_sha256']:raise ValueError('Base PCM mismatch '+scene+'/'+code)
            tracks.append((code,p,{**info,'bank_sha256':g.sha(src),'source':'fargus' if code=='ru' else sd['base']['edition']}))
        video=g.verify(sd['base']['binaries'][filename]['path'],stage,sd['base']['binaries'][filename]['sha256']) if pc else l.hd_video(base,g,scene,ps2.get(scene))
        meta[scene]=g.mux(video,tracks,dest/f'{scene}_tagged.mkv');meta[scene]['video_source']=str(video)
        if not pc and meta[scene]['video_payload']!=g.PS2_HASH[scene]:raise ValueError('HD video hash mismatch')
        print('[119R] FMV_READY',scene,'six tracks',flush=True)
    for name,(num,h,c,n) in g.SIDES.items():
        src=files[f'world/sound/bnk_{num}.bnm'];p,info=g.decode(vgm,src,aud/name,out/f'{name}.log')
        if (g.sha(src),info['channels'],info['sample_rate'],info['frames'],info['pcm_sha256'])!=(h,c,22050,n,SIDE_PCM[name]):raise ValueError('Sidecar mismatch '+name)
        shutil.copy2(p,dest/f'{name}.wav');meta[name]=info
    for key,name in [('gameover.avi','GameOver.avi'),('ubi400x300.avi','Ubi400X300.avi')]:
        b=sd['base']['binaries'][key];shutil.copy2(g.verify(b['path'],stage,b['sha256']),pcc/name)
    return dest,meta

def play(k,d,base,out,game,movies,bankfile,ru_cnt,voices,pack,a,meta):
    # Unlike 119L, retain the native regional asset router from 119D.
    run=k.clone_engine(d,base,out,full=False)
    path=(run/'path114g.c').read_text(encoding='utf-8')
    for token in ('DONALD_118S_RU_CNT','DONALD_118S_RU_VOICES','if((id==3||id==4)'):
        if token not in path:raise ValueError('Missing native Fargus routing '+token)
    if 'only selected disc, no regional pack fallback' in path:raise ValueError('Unexpected disabled regional router')
    opts=run/'overlay/Data/Options';opts.mkdir(parents=True,exist_ok=True)
    (opts/'resolution108.cfg').write_text(a.res.replace('x',' ')+'\n', encoding='utf-8');(opts/'fullscreen108.cfg').write_text(('1' if a.display=='fullscreen' else '0')+' 0\n', encoding='utf-8')
    font,fs=d.warning116_font(base,pack,out,argparse.Namespace(skip_warning=False,warning_flip_y=False))
    d.set_flags();env={x:y for x,y in os.environ.items() if not x.startswith('DONALD_')};env.update(d.ENV)
    override=dict(DONALD_119I_MASK=str(MASK),DONALD_114H_BOOT='ru' if a.language=='ru' else 'uk',DONALD_114I_FULL_NORDIC='0',DONALD_114G_PACK=str(pack),DONALD_114F_BANK=str(bankfile),DONALD_114F_LANGUAGE=a.language,DONALD_RESOLUTION=a.res,DONALD_FMV_ROOT=str(movies),DONALD_FMV_115C_ROOT=str(movies),DONALD_FMV_SUB_ROOT='',DONALD_119D_CS_SUB_ROOT='',DONALD_117B_UBISOFT=str(movies/'ubisoft.wav'),DONALD_117B_GAMEOVER=str(movies/'gameover.wav'),DONALD_117C_GAMEOVER_UK=str(movies/'pc/GameOver.avi'),DONALD_119B_CZ_GAMEOVER='',DONALD_116B_WARNING='1',DONALD_116B_SECONDS='5',DONALD_116B_FONT=str(font),DONALD_116B_FONT_SOURCE=fs,DONALD_115D_CLOCK_CNT='',DONALD_118H_PT_CNT='',DONALD_118X_PT_VIGNETTE='',DONALD_118K_VOICES='',DONALD_118S_RU_CNT=str(ru_cnt),DONALD_118S_RU_VOICES=str(voices),DONALD_119B_CZ_TEXTURES='',DONALD_119B_CZ_VIGNETTE='')
    env.update(override);s=d.region_launcher((run/'run.sh').read_text(encoding='utf-8'),base/'Original',game);s=k.override_shell(s,override)
    runner=out/'run.sh';runner.write_text(s, encoding='utf-8');subprocess.run(['bash','-n',str(runner)],check=True)
    meta['runtime_overrides']=override;log=out/'game.log';trace=d.Trace(a.res);start=time.monotonic();events=[]
    print('[119R] PLAY',a.edition,'+ FARGUS',a.language,'|',','.join(CODES),flush=True)
    with log.open('wb') as dst,log.open('r',encoding='utf-8',errors='replace') as rd:
        proc=subprocess.Popen(['bash',str(runner)],env=env,stdout=dst,stderr=subprocess.STDOUT,start_new_session=True);pending='';interrupted=False
        def drain(final=False):
            nonlocal pending
            pending+=rd.read();lines=pending.split('\n');pending=lines.pop()
            if final and pending:lines.append(pending);pending=''
            for line in lines:
                trace.feed(line)
                if line.startswith(('[119I]','[119J]','[114F]','[114J]','[114H]','[118S]','[118H]','[FMV104B]','[FMV104C]','[FMV104D]')):
                    events.append(line);print(line,flush=True)
        try:
            while proc.poll() is None:drain();time.sleep(.2)
        except KeyboardInterrupt:interrupted=True
        finally:d.stop(proc);drain(True)
    result=d.result(proc.returncode,trace,'USER_STOP' if interrupted else None)
    meta.update(status='RUNTIME_RECORDED',result=result,events=events,row=trace.row(a.display,result,proc.returncode,time.monotonic()-start,log))
    return 0 if proc.returncode==0 else 1

def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--edition',choices=('uk','usa'),required=True);ap.add_argument('--language',choices=CODES,default='ru');ap.add_argument('--project',type=Path,default=Path.home()/'Projekty/DonaldPCRecomp');ap.add_argument('--output',type=Path,default=Path.home()/'Pobrane');ap.add_argument('--ru-stage',type=Path);ap.add_argument('--vgm');ap.add_argument('--prepare-only',action='store_true');ap.add_argument('--pc-video',action='store_true');ap.add_argument('--ps2-intro',type=Path);ap.add_argument('--ps2-ending',type=Path);ap.add_argument('--res',default='640x480');ap.add_argument('--display',choices=('window','fullscreen'),default='window');a=ap.parse_args()
    if bool(a.ps2_intro)!=bool(a.ps2_ending) or (a.pc_video and a.ps2_intro):ap.error('Choose --pc-video or both PS2 paths, not both')
    base=a.project.expanduser().resolve();parent=base/'analysis/step119-install';parent.mkdir(parents=True,exist_ok=True);out=Path(tempfile.mkdtemp(prefix=f'test119r-{a.edition}.',dir=parent));meta=dict(status='FAILED',edition=a.edition,workspace=str(out),enabled=list(CODES),locked=[c for c in ORDER if c not in CODES],mask=MASK,initial_language=a.language,checkpoint_modified=False,graph_source=a.edition,video_source='PC' if a.pc_video else 'PS2 image only',clock_flag_patch='disabled: do not depend on Polish disc',scope='test using prepared stages and existing 119D code, not a clean installer');rc=1
    try:
        l=load_l();f,g,k,d=(l.helper(n) for n in ('f','g','k','d'))
        if a.res not in d.MODES:raise ValueError('Unsupported resolution')
        stage,sd=k.choose_stage(parent,a.edition);src=Path(sd['base']['data']).resolve(strict=True)
        if not src.is_relative_to((stage/'base-disc').resolve()):raise ValueError('Wrong base Data root')
        edition,files=f.detect(src,(a.edition,));ru_root,ru_files=select_ru(parent,a.ru_stage,l,f)
        meta.update(source_stage=str(stage),fargus_stage=str(ru_root),base_verified_files=len(files),fargus_verified_files=len(ru_files));print('[119R] VERIFIED',edition,len(files),'FARGUS',len(ru_files),flush=True)
        game=out/'game';meta['disc_layout']=k.prepare_game(f,g,stage,sd,edition,src,game);f.detect(game/'Data',(edition,))
        v=game/'Data/Vignette.cnt'
        if edition=='usa':raw,logo=f.usa119e_logo(v.read_bytes());v.write_bytes(raw)
        else:logo={'source_slot':'donald_uk.gf','changed':False}
        if g.sha(v)!=sd['logo']['sha256']:raise ValueError('Regional logo mismatch')
        meta['logo']={**logo,'sha256':g.sha(v)}
        # All native graph resources remain byte-identical to the base disc.
        actual=f.index(game/'Data')
        for name,h in f.DATA_HASHES[edition].items():
            if name!='vignette.cnt' and g.sha(actual[name])!=h:raise ValueError('Unexpected base graph change '+name)
        meta['base_graph_unchanged']=True
        bankfile=out/'hybrid-text.bin';meta['bank']=bank(f,l,edition,files,ru_files,bankfile)
        ru_cnt,voices,meta['russian']=prepare_russian(d,g,files,ru_files,out)
        movies,meta['movies']=prepare_movies(l,g,base,stage,sd,files,ru_files,out,g.find_vgm(base,a.vgm),a.pc_video,dict(intro=a.ps2_intro,ending=a.ps2_ending))
        pack=out/'pack';alias=pack/'regions/uk';alias.mkdir(parents=True);(alias/'Data').symlink_to(game/'Data',target_is_directory=True)
        meta['status']='PREPARED_NOT_PLAYED';rc=0
        if not a.prepare_only:rc=play(k,d,base,out,game,movies,bankfile,ru_cnt,voices,pack,a,meta)
    except Exception as ex:meta.update(status='FAILED',error=str(ex));print('[119R] FAILED:',ex,flush=True);rc=1
    finally:
        (out/'summary.json').write_text(json.dumps(meta,indent=2,ensure_ascii=False)+'\n', encoding='utf-8');dest=a.output.expanduser().resolve();dest.mkdir(parents=True,exist_ok=True);z=dest/f'report119r-{out.name}.zip'
        with zipfile.ZipFile(z,'w',zipfile.ZIP_DEFLATED) as archive:
            for p in sorted(out.glob('*.log'))+[out/'summary.json',out/'engine/localization114f.c',out/'engine/path114g.c',out/'engine/menu115d.c',out/'engine/build.sh',out/'font116b.json']:
                if p.is_file():archive.write(p,p.relative_to(out).as_posix())
        print('[119R] REPORT',z,flush=True)
    return rc


if __name__=="__main__":raise SystemExit(main())
