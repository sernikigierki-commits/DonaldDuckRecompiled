from windows_runtime import copy_alias
#!/usr/bin/env python3
"""119K: test all optional disc language-lock profiles on the existing full 119D assets.
UK/USA base-only tests remain isolated. Full profiles are logical availability
tests, NOT fresh ISO installation or physical removal of disc assets.
"""
import argparse, hashlib, importlib.util, json, os, re, shlex, shutil, struct, subprocess, tempfile, time, zipfile
from pathlib import Path
CODES=('en','fr','es','it','de')
ORDER=('en','pl','fr','es','it','de','nl','sv','da','no','fi','pt','ru','cs')
IDS=(0,0,1,2,3,4,9,5,6,7,8,0,0,0)

PACKS={'nordic':('nl','sv','da','no','fi'),'pl':('pl',),'br':('pt',),'ru':('ru',),'cz':('cs',)}
def profile(spec):
    if spec=='all': names=list(PACKS)
    elif spec=='none': names=[]
    else:
        names=[x.strip().lower() for x in spec.split(',')]
        if not names or len(set(names))!=len(names) or any(x not in PACKS for x in names):
            raise ValueError('Use --packs none, all or comma-separated nordic,pl,br,ru,cz')
    enabled=set(CODES)
    for name in names:enabled.update(PACKS[name])
    codes=[c for c in ORDER if c in enabled]
    mask=sum(1<<ORDER.index(c) for c in codes)
    return names,codes,mask

def restrict_bank(source,dest,codes):
    # Keep ABI and byte-identical original strings; clear all offsets for locked languages.
    data=bytearray(source.read_bytes())
    if len(data)<52893 or struct.unpack_from('<8s5I',data)!=(b'D114TXT1',1,14,730,210,52892):
        raise ValueError('Unexpected 119D bank ABI')
    for i,(code,ident) in enumerate(zip(ORDER,IDS)):
        at=28+i*3776
        raw,_,id0=struct.unpack_from('<4s8sI',data,at)
        if raw.rstrip(b'\0').decode()!=code or id0!=ident:raise ValueError('Wrong bank directory '+code)
        offsets=struct.unpack_from('<940I',data,at+16)
        if not any(offsets):raise ValueError('Full bank missing '+code)
        if code not in codes:data[at+16:at+3776]=bytes(3760)
    dest.write_bytes(data)
    for i,c in enumerate(ORDER):
        assert bool(any(struct.unpack_from('<940I',data,28+i*3776+16)))==(c in codes)
    return dest

def module(name):
    p=Path(__file__).resolve().with_name(name+'.py')
    if not p.is_file():raise RuntimeError('Missing previous script next to 119I: '+str(p))
    spec=importlib.util.spec_from_file_location(name,p);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m

def one(s,a,b):
    if s.count(a)!=1:raise ValueError('119I source anchor mismatch: '+a[:180])
    return s.replace(a,b,1)

# Czech glyph replacements inspected in report118z. Legacy codepoints refer to
# original Latin slots, NOT UTF-8 or Windows-1250.
CZ_MAP={'Č':0xe8,'Ě':0xec,'Ň':0xf2,'Ů':0xf9,'Ž':0xdf,'Ř':0xf8,'Ď':0xef,'Š':0xe6,'Ť':0xf1,'Ý':0xe4,'Á':0xe1,'É':0xe9,'Í':0xed,'Ó':0xf3,'Ú':0xfa}
RU_MAP=dict(zip('АВЕКМНОРСТХ','ABEKMHOPCTX'))
RU_MAP.update({'Б':0xe0,'Г':0xe1,'Д':0xe2,'Ж':0xe4,'И':0xe5,'Й':0xe6,'Л':0xe7,'П':0xe8,'У':0xe9,'Ф':0xea,'Ц':0xec,'Ч':0xed,'Ш':0xee,'Щ':0xef,'Ъ':0xf1,'Ы':0xf2,'Ь':0xf3,'Э':0xf4,'Ю':0xf5,'Я':0xf6,'З':'3','Ё':'E'})
def lit(s,lang='ascii'):
    m=CZ_MAP if lang=='cs' else RU_MAP if lang=='ru' else {}
    values=[ord(c) if ord(c)<128 else m[c] for c in s]
    values=[ord(v) if isinstance(v,str) else v for v in values]
    return '"'+''.join(chr(v) if 32<=v<127 and v not in (34,92) else '\\%03o'%v for v in values)+'"'
def row(values,lang='ascii'):return '{'+','.join(lit(v,lang) for v in values)+'}'
CZ_CONTROLS=['OVLÁDÁNÍ','KLÁVESNICE','GAMEPAD','ZMĚNIT ZAŘÍZENÍ','NAHORU','DOLŮ','VLEVO','VPRAVO','SKOK','ÚTOK','START','PAUZA','STISKNI TLAČÍTKO','ŽÁDNÉ','TLAČÍTKO','MRTVÁ ZÓNA','OBNOVIT VÝCHOZÍ','ULOŽIT A ZPĚT','STRANA','Z','ESC - ZRUŠIT','CHYBA ULOŽENÍ','ENTER - VYBRAT  ESC - ZPĚT','OSA']
# Choice order, not engine ID order. ISO names are intentionally invariant.
NOTICES=[
('LANGUAGE NOT INSTALLED','INSTALL THE REQUIRED ISO'),
('BRAK WERSJI JEZYKOWEJ','DOINSTALUJ WYMAGANE ISO'),
('LANGUE NON INSTALLEE','INSTALLEZ LE DISQUE ISO'),
('IDIOMA NO INSTALADO','INSTALA LA ISO NECESARIA'),
('LINGUA NON INSTALLATA','INSTALLA LA ISO RICHIESTA'),
('SPRACHE NICHT INSTALLIERT','INSTALLIERE DIE NOETIGE ISO'),
('TAAL NIET GEINSTALLEERD','INSTALLEER DE VEREISTE ISO'),
('SPRAK EJ INSTALLERAT','INSTALLERA ISO-FILEN'),
('SPROG IKKE INSTALLERET','INSTALLER ISO-FILEN'),
('SPRAAK IKKE INSTALLERT','INSTALLER ISO-FILEN'),
('KIELTA EI OLE ASENNETTU','ASENNA VAADITTU ISO'),
('IDIOMA NAO INSTALADO','INSTALE A ISO NECESSARIA'),
('ЯЗЫК НЕ УСТАНОВЛЕН','УСТАНОВИТЕ НУЖНЫЙ ISO'),
('JAZYK NENÍ NAINSTALOVÁN','DOINSTALUJ POTŘEBNÉ ISO')]

def patch_loc(s):
    s=one(s,'static atomic_int g114_choice=-1;',r'''static atomic_int g114_choice=-1;
#include <time.h>
static unsigned mask119i;
static atomic_int missing119i=-1;
static atomic_ullong until119i;
static unsigned long long now119i(void){
 struct timespec ts;if(clock_gettime(CLOCK_MONOTONIC,&ts))return 0;
 return (unsigned long long)ts.tv_sec*1000+ts.tv_nsec/1000000;
}
int region119i_notice(void){
 unsigned long long until=atomic_load(&until119i);
 return until&&now119i()<until?atomic_load(&missing119i):-1;
}
static int available119i(unsigned i){return i<14&&(mask119i&(1u<<i));}
static const char *const iso119i[14]={"UK / USA","POLISH","UK / USA","UK / USA","UK / USA","UK / USA","NORDIC","NORDIC","NORDIC","NORDIC","NORDIC","BRAZILIAN","RUSSIAN FARGUS","CZECH"};
const char *region119i_iso(unsigned i){return i<14?iso119i[i]:"UNKNOWN";}
const char *region119i_code(unsigned i){return i<14?f114_codes[i]:"?";}
''')
    s=one(s,'  f114_ptrs[i][j]=va+(uint32_t)cursor;', '  if(len>1)mask119i|=1u<<i;\n  f114_ptrs[i][j]=va+(uint32_t)cursor;')
    s=one(s,' atomic_store_explicit(&g114_choice,f114_active,memory_order_release);',r''' /* A manifest may restrict populated text slots; it can never enable an empty one. */
 const char *limit119i=getenv("DONALD_119I_MASK");
 if(limit119i&&*limit119i){char *end;unsigned long v=strtoul(limit119i,&end,10);if(*end||v>16383u||!(v&1u))goto fail;mask119i&=(unsigned)v;}
 if(!available119i(0))goto fail;
 if(!available119i(f114_active))f114_active=0;
 fprintf(stderr,"[119I] AVAILABLE_MASK=%u active=%s\n",mask119i,f114_codes[f114_active]);
 atomic_store_explicit(&g114_choice,f114_active,memory_order_release);''')
    s=one(s,'  snprintf((char*)ADDR(va),32,"%s%s",k?"/c:":"",name);j114_pages[k][p][i]=va;',r'''  if(p==2&&i==3&&f114_active==13)name=CS119I_NAME;
  snprintf((char*)ADDR(va),32,"%s%s%s",k?"/c:":"",5*p+i<14&&!available119i(5*p+i)?"X ":"",name);j114_pages[k][p][i]=va;'''.replace('CS119I_NAME',lit('ČEŠTINA','cs')))
    # Same selector for all 14 choices, including third-page four-row logic.
    s=one(s,' if(f114_ids[choice]>=MEM8(0x5AEEC9))return f114_ids[f114_active];',r''' if(!available119i(choice)){
  atomic_store(&missing119i,(int)choice);atomic_store(&until119i,now119i()+5000);
  fprintf(stderr,"[119I] LANGUAGE_LOCKED code=%s required_iso=%s active=%s\n",f114_codes[choice],region119i_iso(choice),f114_codes[f114_active]);
  return f114_ids[f114_active];
 }
 if(f114_ids[choice]>=MEM8(0x5AEEC9))return f114_ids[f114_active];''')
    # Suppress presses during the temporary native message; forward releases
    # so a key held before the message cannot remain stuck in the guest.
    s=one(s,' if(key<0||f114_status!=1)return 0;',r''' if(down&&region119i_notice()>=0&&(key>=0||sc==SDL_SCANCODE_RETURN||sc==SDL_SCANCODE_KP_ENTER||sc==SDL_SCANCODE_ESCAPE||sc==SDL_SCANCODE_B||sc==SDL_SCANCODE_V||sc==SDL_SCANCODE_SPACE))return 1;
 if(key<0||f114_status!=1)return 0;''')
    return s

def replace_row(s,old,new):return one(s,row(old),row(new,'cs'))
def patch_menu(s):
    s=replace_row(s,['CELA OBRAZOVKA','OKNO','POUZIT'],['CELÁ OBRAZOVKA','OKNO','POUŽÍT'])
    s=one(s,'"KLAVESNICE A GAMEPAD"',lit('KLÁVESNICE A GAMEPAD','cs'))
    # All notice strings use the active bank choice; do not confuse engine ID 0
    # (aliased by five languages) with the user-visible language.
    rows=',\n'.join(row(v,'cs' if i==13 else 'ru' if i==12 else 'ascii') for i,v in enumerate(NOTICES))
    code=r'''extern int region119i_notice(void);
extern int region114g_choice(void);
extern const char *region119i_iso(unsigned);
extern const char *region119i_code(unsigned);
static const char *const notice119i_text[14][2]={
ROWS119I
};
static int draw119i_notice(void){
 int missing=region119i_notice();if(missing<0||missing>=14)return 0;
 int lang=region114g_choice();if(lang<0||lang>=14)lang=0;
 static uint32_t storage;static int logged=-1;
 if(!storage)storage=res108_alloc(4*100);if(!storage)return 0;
 char lines[4][96];snprintf(lines[0],96,"%s",notice119i_text[lang][0]);
 snprintf(lines[1],96,"%s",notice119i_text[lang][1]);
 snprintf(lines[2],96,"ISO: %s",region119i_iso((unsigned)missing));
 snprintf(lines[3],96,"%s",region119i_code((unsigned)missing));
 unsigned char saved[50*28];memcpy(saved,(const void*)ADDR(0x58E760u),sizeof saved);
 memset((void*)ADDR(0x58E760u),0,sizeof saved);
 for(unsigned i=0;i<4;i++){
  uint32_t slot=0x58E760u+28u*i,p=storage+100*i;
  snprintf((char*)ADDR(p),100,"/c:%s",lines[i]);MEM32(slot)=p;
  n113_float(slot+4,500.0f);n113_float(slot+8,300.0f+125.0f*i);
  n113_float(slot+12,i==0?20.0f:16.0f);MEM8(slot+0x10)=255;
  if(i==0){MEM8(slot+0x13)=0x10;MEM8(slot+0x18)=3;}
 }
 native113d_original_text();memcpy((void*)ADDR(0x58E760u),saved,sizeof saved);
 if(logged!=missing){fprintf(stderr,"[119I] NATIVE_NOTICE_DRAW code=%s iso=%s lang=%d\n",region119i_code((unsigned)missing),region119i_iso((unsigned)missing),lang);logged=missing;}
 return 1;
}
'''.replace('ROWS119I',rows)
    s=one(s,'void sub_004691A0(void){',code+'void sub_004691A0(void){\n if(draw119i_notice())return;')
    return patch_video119j(s)

def patch_video119j(s):
    # Preset 2 has been retired since 108C4E. Its label must be blank in every language.
    s=one(s,'R108_STRIDE,"/c:%s",r108_mode_labels[l][k]);','R108_STRIDE,"/c:%s",k==2?" ":r108_mode_labels[l][k]);')
    code=r"""/* 119J: visual-only correction on the actual native text draw path.
 * The original menu script may write positions again after res108_tick().
 * Recognize guest-heap strings by allocation and stride, not translated words.
 * Never alter the original slot array permanently or change input/focus. */
static int r108_kind119j(uint32_t p){
 if(!r108_ready||!r108_storage||p<r108_storage)return -1;
 uint32_t d=p-r108_storage;if(d%R108_STRIDE)return -1;
 unsigned n=d/R108_STRIDE;
 if(n<r108_count)return 0;
 if(n<R108_MAX||n>=R108_MAX+3*R108_LANGS)return -1;
 return (n-R108_MAX)%3==2?2:1;
}
static int r108_draw_video119j(void){
 if(!r108_ready)return 0;
 uint32_t slots[3]={0},save_slot=0;unsigned hits[3]={0};int title=0,save=0;
 for(unsigned i=0;i<50;i++){
  uint32_t slot=0x58E760u+28u*i,p=MEM32(slot);
  if(!p||!MEM8(slot+0x10))continue;
  if(p==r108_title)title=1;
  if(p==r108_save){save=1;save_slot=slot;}
  int kind=r108_kind119j(p);
  if(kind>=0){slots[kind]=slot;hits[kind]++;}
 }
 /* Only a VIDEO screen with both selectors is eligible. */
 static int last=-1;
 int eligible=save&&hits[0]==1&&hits[1]==1&&hits[2]<=1;
 int state=eligible?2:(title||save)?1:0;
 if(state!=last){last=state;if(state)fprintf(stderr,"[119J] VIDEO_DRAW eligible=%d title=%d save=%d hits=%u,%u,%u\n",eligible,title,save,hits[0],hits[1],hits[2]);}
 if(!eligible)return 0;
 unsigned char saved[50*28];memcpy(saved,(const void*)ADDR(0x58E760u),sizeof saved);
 for(unsigned j=0;j<2;j++){
  uint32_t slot=slots[j],raw=MEM32(slot+12);float size;memcpy(&size,&raw,4);
  n113_float(slot+4,760.0f);
  /* The right column is only 480 virtual units wide. Keep long labels inside it. */
  if(j==1&&size>15.0f)n113_float(slot+12,15.0f);
 }
 /* /c: centers horizontally; changing X alone cannot separate overlapping rows.
  * Use the vacant row between the current mode and SAVE RESOLUTION. */
 float mode_y,save_y;uint32_t my=MEM32(slots[1]+8),sy=MEM32(save_slot+8);
 memcpy(&mode_y,&my,4);memcpy(&save_y,&sy,4);
 float target=(mode_y+save_y)*0.5f;
 /* Require a meaningful gap in the guest's 1000-unit coordinate space. */
 if(mode_y>=0.0f&&save_y<=1000.0f&&save_y-mode_y>=80.0f){
  n113_float(slots[1]+4,500.0f);n113_float(slots[1]+8,target);
 }
 static uint32_t last_my=~0u,last_sy=~0u;
 if(my!=last_my||sy!=last_sy){
  last_my=my;last_sy=sy;
  fprintf(stderr,"[119J] VIDEO_ROWS mode_y=%.2f save_y=%.2f proposed_y=%.2f moved=%d\n",mode_y,save_y,target,mode_y>=0.0f&&save_y<=1000.0f&&save_y-mode_y>=80.0f);
  for(unsigned i=0;i<50;i++){
   uint32_t a=0x58E760u+28u*i,p=MEM32(a);if(!p||!MEM8(a+0x10))continue;
   float x,y,z;uint32_t u=MEM32(a+4),v=MEM32(a+8),w=MEM32(a+12);
   memcpy(&x,&u,4);memcpy(&y,&v,4);memcpy(&z,&w,4);
   fprintf(stderr,"[119J] VIDEO_SLOT i=%u ptr=%08x kind=%d x=%.2f y=%.2f size=%.2f focus=%u\n",i,p,r108_kind119j(p),x,y,z,(unsigned)(MEM8(a+0x13)&0x10));
  }
 }
 if(hits[2]==1)MEM8(slots[2]+0x10)=0;
 native113d_original_text();
 memcpy((void*)ADDR(0x58E760u),saved,sizeof saved);
 return 1;
}
"""
    s=one(s,'void sub_004691A0(void){',code+'void sub_004691A0(void){')
    return one(s,'if(!region115d_draw_single())native113d_original_text();','if(!region115d_draw_single()&&!r108_draw_video119j())native113d_original_text();')

def patch_controls(s):
    old=['OVLADANI','KLAVESNICE','GAMEPAD','ZMENIT ZARIZENI','NAHORU','DOLU','VLEVO','VPRAVO','SKOK','UTOK','START','PAUZA','STISKNI TLACITKO','ZADNE','TLACITKO','MRTVA ZONA','OBNOVIT VYCHOZI','ULOZIT A ZPET','STRANA','Z','ESC - ZRUSIT','CHYBA ULOZENI','ENTER - VYBRAT  ESC - ZPET','OSA']
    return replace_row(s,old,CZ_CONTROLS)

def make_bank(f, edition, files, dest):
    rows=f.decode_tables(edition,files)
    # The 119D binary ABI has 14 directory slots. Nine are empty, never selectable.
    records=[rows[c] if c in CODES else (c,'uk',i,[None]*730,[None]*210) for c,i in zip(ORDER,IDS)]
    m=f.write_bank(dest,records)
    raw=dest.read_bytes();h=struct.unpack_from('<8s5I',raw)
    assert h==(b'D114TXT1',1,14,730,210,52892)
    for j,(c,i) in enumerate(zip(ORDER,IDS)):
        at=28+j*3776;code,_,ident=struct.unpack_from('<4s8sI',raw,at)
        assert code.rstrip(b'\0').decode()==c and ident==i
        offsets=struct.unpack_from('<940I',raw,at+16)
        assert bool(any(offsets))==(c in CODES)
    return {**m,'available':list(CODES),'disabled_empty_slots':[c for c in ORDER if c not in CODES]}

def choose_stage(parent,edition):
    # Select only a base-only stage, never a Nordic-augmented plan.
    for stage in sorted(parent.glob('stage119f.*'),key=lambda p:p.stat().st_mtime_ns,reverse=True):
        p=stage/'report/summary.json'
        if not p.is_file():continue
        d=json.loads(p.read_text(encoding='utf-8'))
        if d.get('status')=='BASE_STAGED_NOT_RUNTIME_INSTALLED' and d.get('base',{}).get('edition')==edition and 'nordic' not in d and Path(d['workspace']).resolve()==stage.resolve():return stage,d
    raise RuntimeError('No base-only 119F stage for '+edition+'; run step119f.py --edition '+edition)

def choose_movies(parent,stage,edition,g):
    for p in sorted(parent.glob('stage119g.*/manifest.json'),key=lambda p:p.stat().st_mtime_ns,reverse=True):
        d=json.loads(p.read_text(encoding='utf-8'));root=p.parent.resolve()
        if d.get('status')=='MOVIES_STAGED_NOT_RUNTIME_INSTALLED' and d.get('edition')==edition and d.get('source_stage')==str(stage) and d.get('source_manifest_sha256')==g.sha(stage/'report/summary.json') and d.get('video_source')=='PC' and set(CODES).issubset(d.get('languages',[])) and Path(d['workspace']).resolve()==root:return root,d
    raise RuntimeError('No matching 119G PC movie stage; run step119g.py --edition '+edition+' --stage '+str(stage))

def prepare_game(f,g,stage,sd,edition,src,game):
    # 119F records the actual disc layout: Data is at the disc root, while
    # Donald.exe, DLL and AVI are under Donald/. Reassemble the installed tree.
    disc=(stage/'base-disc').resolve(strict=True)
    src=src.resolve(strict=True)
    if src.parent!=disc or src.name.casefold()!='data':
        raise ValueError('Unexpected Data directory: '+str(src))
    binaries={k:g.verify(sd['base']['binaries'][k]['path'],disc,h)
              for k,h in f.SPECIAL_HASHES[edition].items()}
    app=binaries['donald.exe'].parent
    if app.parent!=disc or app.name.casefold()!='donald':
        raise ValueError('Unexpected executable directory: '+str(app))
    if any(not p.is_relative_to(app) for p in binaries.values()):
        raise ValueError('Binary outside selected Donald directory')
    if any(p.name.casefold()=='data' for p in app.iterdir()):
        raise ValueError('Ambiguous Data directory in Donald folder')
    shutil.copytree(app,game,symlinks=False)
    shutil.copytree(src,game/'Data',symlinks=False)
    if not (game/'Donald.exe').is_file():
        raise ValueError('Expected Donald.exe in staged game root')
    for k,p in binaries.items():
        g.verify(game/p.relative_to(app),game,f.SPECIAL_HASHES[edition][k])
    print('[119I] Reassembled',edition,'Donald/ + Data/',flush=True)
    return {'disc':str(disc),'executable_source':str(app),'data_source':str(src),
            'game_root':str(game),'verified_binary_count':len(binaries)}

def movie_pack(f,g,stage,sd,ms,md,out):
    dest=out/'movies';dest.mkdir();pc=dest/'pc';pc.mkdir();meta={}
    rows={r['code']:r for r in sd['languages']}
    for scene,(filename,num,seconds) in g.SCENES.items():
        m=md['movies'][scene];src=g.verify(m['file'],ms,m['sha256'])
        original=g.verify(sd['base']['binaries'][filename]['path'],stage,f.SPECIAL_HASHES[sd['base']['edition']][filename])
        if g.vhash(src)!=g.vhash(original):raise ValueError('Movie video source mismatch '+scene)
        aud=[x for x in g.streams(src) if x['codec_type']=='audio'];mapped={x.get('tags',{}).get('language'):x for x in aud}
        args=['ffmpeg','-nostdin','-v','error','-n','-i',src,'-map','0:v:0'];tracks=[]
        for c in CODES:
            s=mapped[g.TAGS[c]];args+=['-map',f'0:{s["index"]}'];tracks.append(s)
        target=dest/f'{scene}_tagged.mkv';g.cmd(*args,'-c','copy',target)
        if g.vhash(target)!=g.vhash(original):raise ValueError('Video changed')
        ss=[x for x in g.streams(target) if x['codec_type']=='audio']
        if len(ss)!=5:raise ValueError('Expected exactly five FMV tracks')
        checked=[]
        for c,s in zip(CODES,ss):
            if s.get('tags',{}).get('language')!=g.TAGS[c]:raise ValueError('Wrong language tag')
            pcm=g.cmd('ffmpeg','-nostdin','-v','error','-i',target,'-map',f'0:{s["index"]}','-c:a','pcm_s16le','-f','s16le','-')
            digest=hashlib.sha256(pcm).hexdigest()
            if digest!=rows[c]['fmv'][scene]['audit_pcm_sha256']:raise ValueError('Wrong regional PCM '+scene+'/'+c)
            checked.append({'code':c,'pcm_sha256':digest})
        meta[scene]={'sha256':g.sha(target),'video':g.vhash(target),'tracks':checked}
    for key,name in [('gameover.avi','GameOver.avi'),('ubi400x300.avi','Ubi400X300.avi')]:
        b=sd['base']['binaries'][key];shutil.copy2(g.verify(b['path'],stage,f.SPECIAL_HASHES[sd['base']['edition']][key]),pc/name)
    for name in ('ubisoft','gameover'):
        p=g.verify(ms/'movies'/f'{name}.wav',ms,md['sidecars'][name]['wav_sha256']);info=g.wav_info(p)
        if info['pcm_sha256']!=md['sidecars'][name]['pcm_sha256']:raise ValueError('Sidecar PCM mismatch')
        shutil.copy2(p,dest/p.name);meta[name]=info
    return dest,meta

def clone_engine(e,base,out,full=False):
    stage=(base/'analysis/step106-opengl').resolve();old=Path((stage/'latest119d.txt').read_text(encoding='utf-8').strip()).resolve()
    if old.parent!=stage or not old.name.startswith('integration119d.') or not (old/'donald_recomp_renderer106d1').is_file():raise ValueError('Expected installed 119D')
    run=out/'engine';run.mkdir()
    required=('build.sh','run.sh','menu115d.c','screen114f.c','controls113c.inc','display108_config.h','localization114f.c','path114g.c','fmv114g.c')
    for name in required:
        p=old/name
        if name.endswith('.o'):shutil.copy2(p,run/name);continue
        s=p.read_text(encoding='utf-8').replace(str(old)+'/',str(run)+'/')
        if name=='localization114f.c':s=patch_loc(s)
        if name=='menu115d.c':s=patch_menu(s)
        if name=='controls113c.inc':s=patch_controls(s)
        if name=='screen114f.c':
            s,n=re.subn(r'(?m)^([ \t]*#[ \t]*include[ \t]*)["<][^"<>\n]*controls113c\.inc[">]',r'\1"controls113c.inc"',s)
            if n!=1:raise ValueError('Unexpected controller include count')
        (run/name).write_text(s, encoding='utf-8')
    for name in ('overlay','compat_c')+(('fmv117','fmv118g','fmv118r') if full else ()):shutil.copytree(old/name,run/name,symlinks=False)
    # Retain compiled engine and controller code; start with a fresh save/profile.
    d=run/'overlay/Data'
    if d.is_dir():
        for p in d.iterdir():
            if p.name.casefold()!='options':
                if p.is_dir():shutil.rmtree(p)
                else:p.unlink()
    # Check build paths and use the same compiler command as 119D.
    flags=shlex.split(subprocess.check_output(['pkg-config','--cflags','sdl2'],text=True))
    with (out/'build.log').open('wb') as log:
        for stem in ('localization114f','menu115d'):
            subprocess.run(['gcc','-std=gnu11','-O1','-g0','-I',str(base/'generated/donald'),'-I',str(base/'pcrecomp/runtime/recomp32'),'-I',str(base/'pcrecomp/runtime/win32hle'),*flags,'-c',str(run/(stem+'.c')),'-o',str(run/(stem+'.o'))],stdout=log,stderr=subprocess.STDOUT,check=True)
        subprocess.run(['bash','-n',str(run/'build.sh')],check=True)
        subprocess.run(['bash',str(run/'build.sh'),str(run/'donald_recomp_renderer106d1')],stdout=log,stderr=subprocess.STDOUT,check=True)
    return run

def override_shell(s,env):
    # Old launchers may export a default movie path. Replace simple literal assignments
    # in the copied script as well as passing the environment; fail on unfamiliar syntax.
    for k,v in env.items():
        pat=r'(?m)(?<![\w$])'+re.escape(k)+r'=(?:"[^"\n]*"|\x27[^\x27\n]*\x27|[^\s;]+)'
        s=re.sub(pat,lambda _:k+'='+shlex.quote(v),s)
    return s

def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--edition',choices=('uk','usa','full'),required=True);ap.add_argument('--packs',default=None,help='Full checkpoint logical profile: none, all, nordic,pl,br,ru,cz or comma-separated list');ap.add_argument('--language',choices=ORDER,default='en');ap.add_argument('--project',type=Path,default=Path.home()/'Projekty/DonaldPCRecomp');ap.add_argument('--output',type=Path,default=Path.home()/'Pobrane');ap.add_argument('--res',default='640x480');ap.add_argument('--display',choices=('window','fullscreen'),default='window');ap.add_argument('--prepare-only',action='store_true');a=ap.parse_args()
    try:
        packs,codes,mask=profile(a.packs if a.packs is not None else ('all' if a.edition=='full' else 'none'))
        if a.edition!='full' and packs:raise ValueError('Optional profiles currently require --edition full (existing 119D assets); UK/USA are isolated base-only tests')
        if a.language not in codes:raise ValueError('Initial language is locked: '+a.language+'; choose '+','.join(codes))
    except ValueError as exc:ap.error(str(exc))
    base=a.project.expanduser().resolve();parent=base/'analysis/step119-install';parent.mkdir(parents=True,exist_ok=True);out=Path(tempfile.mkdtemp(prefix=f'test119k-{a.edition}.',dir=parent));meta={'edition':a.edition,'status':'FAILED','available_languages':list(CODES),'initial_language':a.language,'video_source':'PC','clock_flag_patch':'disabled: base-disc isolation','checkpoint_modified':False,'video_layout_patch':'native draw separate display row, hide retired row, log coordinates','workspace':str(out)}
    meta.update(selected_optional_packs=packs,available_languages=codes,locked_languages=[c for c in ORDER if c not in codes],availability_mask=mask,profile_scope='logical existing full assets' if a.edition=='full' else 'isolated base-only')
    print('[119K] ENABLED',','.join(codes),'LOCKED',','.join(meta['locked_languages']),'MASK',mask,flush=True)
    try:
        if a.edition=='full':
            d=module('step119d');meta.update(video_source='119D HD',clock_flag_patch='119D preserved')
            original_bank=d.bank119b(base)
            bank=restrict_bank(original_bank,out/'profile-text.bin',codes)
            d.bank119b=lambda _base: bank
            meta['profile_bank_sha256']=hashlib.sha256(bank.read_bytes()).hexdigest()
            meta['source_bank_sha256']=hashlib.sha256(original_bank.read_bytes()).hexdigest()
            if a.res not in d.MODES:raise ValueError('Unsupported resolution')
            run=clone_engine(d,base,out,full=True)
            d.ENV['DONALD_FMV_115C_ROOT']=str(d.verify118s_movies(run/'fmv118r'))
            d.ENV['DONALD_119I_MASK']=str(mask)
            if a.prepare_only:meta['status']='PREPARED_NOT_PLAYED';return 0
            args=argparse.Namespace(language=a.language,res=a.res,display=a.display,output=out/'sessions',full_nordic=False,gdb=False,skip_warning=False,warning_flip_y=False,warning_seconds=5,inventory=None)
            d.session(base,run,args)
            reports=list(args.output.glob('*/report119d.zip'))
            if len(reports)!=1:raise RuntimeError('Expected one full-session report')
            dest=a.output.expanduser().resolve();dest.mkdir(parents=True,exist_ok=True)
            shutil.copy2(reports[0],dest/f'report119k-full-{out.name}.zip')
            meta['status']='FULL_PROFILE_RUNTIME_RECORDED';return 0
        if a.language not in CODES:raise ValueError('Initial language not installed; choose en/fr/es/it/de')
        f,g,e=module('step119f'),module('step119g'),module('step119e')
        if a.res not in e.MODES:raise ValueError('Unsupported resolution')
        stage,sd=choose_stage(parent,a.edition);ms,md=choose_movies(parent,stage,a.edition,g);meta.update(source_stage=str(stage),movie_stage=str(ms))
        src=Path(sd['base']['data']).resolve(strict=True)
        if not src.is_relative_to((stage/'base-disc').resolve()):raise ValueError('Wrong data root')
        edition,files=f.detect(src,(a.edition,));meta['verified_data_files']=len(files)
        game=out/'game'
        meta['disc_layout']=prepare_game(f,g,stage,sd,edition,src,game)
        # No other edition's game files are copied or mounted.
        f.detect(game/'Data',(edition,))
        v=game/'Data/Vignette.cnt';raw=v.read_bytes()
        if edition=='usa':raw,logo=f.usa119e_logo(raw);v.write_bytes(raw)
        else:logo={'source_slot':'donald_uk.gf','changed':False}
        if g.sha(v)!=sd['logo']['sha256']:raise ValueError('Logo hash mismatch')
        meta['logo']={**logo,'sha256':g.sha(v)}
        pack=out/'pack';r=pack/'regions/uk';r.mkdir(parents=True);copy_alias(game/'Data',r/'Data')
        bank=out/'base-text.bin';meta['text_bank']=make_bank(f,edition,files,bank)
        movies,meta['movies']=movie_pack(f,g,stage,sd,ms,md,out)
        print('[119I] VERIFIED',edition,'469 Data files, five languages, two movies',flush=True)
        if a.prepare_only:meta['status']='PREPARED_NOT_PLAYED';return 0
        print('[119I] Building isolated 119D engine. Existing checkpoint untouched.',flush=True)
        run=clone_engine(e,base,out)
        opts=run/'overlay/Data/Options';opts.mkdir(parents=True,exist_ok=True)
        (opts/'resolution108.cfg').write_text(a.res.replace('x',' ')+'\n', encoding='utf-8');(opts/'fullscreen108.cfg').write_text(('1' if a.display=='fullscreen' else '0')+' 0\n', encoding='utf-8')
        font,fs=e.warning116_font(base,pack,out,argparse.Namespace(skip_warning=False,warning_flip_y=False))
        e.set_flags();env={k:v for k,v in os.environ.items() if not k.startswith('DONALD_')};env.update(e.ENV)
        override=dict(DONALD_119I_MASK=str(mask),DONALD_114H_BOOT='uk',DONALD_114I_FULL_NORDIC='0',DONALD_114G_PACK=str(pack),DONALD_114F_BANK=str(bank),DONALD_114F_LANGUAGE=a.language,DONALD_RESOLUTION=a.res,DONALD_FMV_ROOT=str(movies),DONALD_FMV_115C_ROOT=str(movies),DONALD_FMV_SUB_ROOT='',DONALD_117B_UBISOFT=str(movies/'ubisoft.wav'),DONALD_117B_GAMEOVER=str(movies/'gameover.wav'),DONALD_117C_GAMEOVER_UK=str(movies/'pc/GameOver.avi'),DONALD_116B_WARNING='1',DONALD_116B_SECONDS='5',DONALD_116B_FONT=str(font),DONALD_116B_FONT_SOURCE=fs,DONALD_115D_CLOCK_CNT='')
        env.update(override)
        s=e.region_launcher((run/'run.sh').read_text(encoding='utf-8'),base/'Original',game);s=override_shell(s,override)
        runner=out/'run.sh';runner.write_text(s, encoding='utf-8');subprocess.run(['bash','-n',str(runner)],check=True)
        log=out/'game.log';trace=e.Trace(a.res);events=[];start=time.monotonic();interrupted=False
        print('[119I] PLAY',edition,'| test menu, intro, level and audio, then exit normally',flush=True)
        with log.open('wb') as dst,log.open('r',encoding='utf-8',errors='replace') as rd:
            proc=subprocess.Popen(['bash',str(runner)],env=env,stdout=dst,stderr=subprocess.STDOUT,start_new_session=True)
            pending=''
            def drain(final=False):
                nonlocal pending
                pending+=rd.read();lines=pending.split('\n');pending=lines.pop()
                if final and pending:lines.append(pending);pending=''
                for l in lines:
                    trace.feed(l)
                    if l.startswith(('[119I]','[119J]','[114F]','[114J]','[114G]','[FMV104B] BEGIN','[FMV104C] AUDIO','[117C]','[118H]')):events.append(l);print(l,flush=True)
            try:
                while proc.poll() is None:drain();time.sleep(.2)
            except KeyboardInterrupt:interrupted=True
            finally:e.stop(proc);drain(True)
        meta.update(status='RUNTIME_RECORDED',result=e.result(proc.returncode,trace,'USER_STOP' if interrupted else None),row=trace.row(a.display,e.result(proc.returncode,trace,'USER_STOP' if interrupted else None),proc.returncode,time.monotonic()-start,log),events=events)
        return 0 if proc.returncode==0 else 1
    except Exception as ex:
        meta['error']=str(ex);print('[119I] FAILED:',ex,flush=True);return 1
    finally:
        (out/'summary.json').write_text(json.dumps(meta,indent=2,ensure_ascii=False)+'\n', encoding='utf-8')
        dest=a.output.expanduser().resolve();dest.mkdir(parents=True,exist_ok=True);z=dest/f'report119k-{out.name}.zip'
        with zipfile.ZipFile(z,'w',zipfile.ZIP_DEFLATED) as archive:
            for p in (out/'summary.json',out/'game.log',out/'build.log',out/'engine/link106b.log',out/'engine/localization114f.c',out/'engine/menu115d.c',out/'engine/controls113c.inc',out/'font116b.json'):
                if p.is_file():archive.write(p,p.relative_to(out).as_posix())
        print('[119I] REPORT',z,flush=True)
if __name__=='__main__':raise SystemExit(main())
