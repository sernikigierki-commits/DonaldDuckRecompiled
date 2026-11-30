from windows_runtime import copy_alias
#!/usr/bin/env python3
"""STEP119D: 14 languages, PS2 FMV with Czech SRT rendered through libass, Czech Game Over AVI. Derived directly from 118Y; 119B installation not required."""
import argparse
import zipfile
import wave
import csv
import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import signal
import statistics
import struct
import subprocess
import tempfile
import time
from datetime import datetime

MODES = '640x480 800x600 1024x768 1152x864 1280x720 1280x768 1280x800 1280x960 1280x1024 1360x768 1366x768 1440x900 1600x900 1600x1200 1680x1050 1920x1080 1920x1200 2560x1080 2560x1440 2560x1600 3440x1440 3840x1600 3840x2160'.split()
FIELDS = ['resolution','display','status','exit_code','signal','last_phase','requested_mode_seen','target_frame_seen','menu_scene_seen','worldhub_scene_seen','trail_scene_seen','other_level_scene_seen','mode_changes','elapsed_s','menu_fps','menu_samples','hub_fps','hub_samples','trail_fps','trail_samples','other_fps','other_samples','present_fps','present_samples','log']
ENV = dict(DONALD_RES_MENU='1', DONALD_WIDESCREEN='1', DONALD_HUDFIX='1', DONALD_HUDWIDTH='1', DONALD_TEXTFIX='0', DONALD_HUDSPRITE='1', DONALD_HUDVERTEX='1', DONALD_SPRITECLIPFIX='1', DONALD_HUBHIDE='1', DONALD_E19F_COALESCE='1', DONALD_106D2_SKIP='1', HLE_D3DTHREADS='6', DONALD_106B_GPU='1', DONALD_106C_CACHE='1', DONALD_106D1_REUSE='1', DONALD_EGL_DEVICE='NVIDIA', __NV_PRIME_RENDER_OFFLOAD='1', __GLX_VENDOR_LIBRARY_NAME='nvidia', SDL_RENDER_DRIVER='opengl', HLE_PRESENTTRACE='1')

class Trace:
    def __init__(self, target):
        self.target=target; self.mode=None; self.phase='startup'; self.mode_seen=False; self.frame_seen=False; self.phase_frame=False
        self.scenes=set(); self.changes=[]; self.fps={k:[] for k in ('menu','hub','trail','other')}; self.present=[]
        self.skip_scene=True; self.skip_present=True
    def reset_interval(self):
        self.skip_scene=True; self.skip_present=True; self.phase_frame=False
    def feed(self, line):
        if "[LOC103F]" in line or "[LOC103A]" in line or "[DONALD CD] D:" in line or "[113B]" in line or "[113C]" in line or "[113D]" in line: print(line.rstrip(),flush=True)
        m=re.search(r'SetDisplayMode\((\d+)x(\d+)x\d+\)',line)
        if m:
            mode='x'.join(m.groups()); self.mode=mode; self.mode_seen |= mode==self.target
            self.changes.append(mode); self.reset_interval(); print('  MODE',mode,flush=True)
        m=re.search(r'fopen\("([^"]+\.ptx)",\s*"rb"\)\s*->\s*FILE=',line,re.I)
        if m:
            name=re.split(r'[\\/]+',m.group(1))[-1].lower()
            self.phase={'menu.ptx':'menu','mapmonde.ptx':'hub','trail.ptx':'trail'}.get(name,'other')
            self.reset_interval(); print('  LEVEL',name,flush=True)
        m=re.search(r'\[F3RAW\]\s+(\d+x\d+)\b.*?nonzero=(\d+)/',line)
        if m and m[1]==self.target and self.mode==self.target and int(m[2])>0:
            self.frame_seen=True; self.phase_frame=True
        if '[FRAME] BeginScene' in line and self.mode==self.target and self.phase!='startup':
            self.scenes.add(self.phase)
        m=re.search(r'\[E19E\] scenes=(\d+) wall_ms=([\d.]+) scenes_s=([\d.]+) max_scene_gap_ms=([\d.]+)',line)
        if m and self.mode==self.target and self.phase in self.fps:
            # First report after a change may include the previous scene/mode.
            if self.skip_scene: self.skip_scene=False
            elif self.phase_frame and float(m[2])>=3000 and float(m[4])<500:
                v=float(m[3]); self.fps[self.phase].append(v); print(f'  FPS {self.phase}: {v:.1f}',flush=True)
        m=re.search(r'\[screen\]\s+([\d.]+) frames shown/s.*?longest gap ([\d.]+) ms',line)
        if m and self.mode==self.target and self.phase!='startup':
            if self.skip_present: self.skip_present=False
            elif self.phase_frame and float(m[2])<500: self.present.append(float(m[1]))
    def row(self, display, status, rc, elapsed, log):
        sig=''
        if rc is not None and (rc<0 or rc in (139,134,135,132,136)):
            number=-rc if rc<0 else rc-128
            try: sig=signal.Signals(number).name
            except ValueError: sig=str(number)
        out=dict(resolution=self.target,display=display,status=status,exit_code=rc,signal=sig,last_phase=self.phase,requested_mode_seen=int(self.mode_seen),target_frame_seen=int(self.frame_seen),menu_scene_seen=int('menu' in self.scenes),worldhub_scene_seen=int('hub' in self.scenes),trail_scene_seen=int('trail' in self.scenes),other_level_scene_seen=int('other' in self.scenes),mode_changes=';'.join(self.changes),elapsed_s=round(elapsed,1),log=str(log.name))
        for k,v in self.fps.items(): out[k+'_fps']=round(statistics.median(v),2) if v else ''; out[k+'_samples']=len(v)
        out['present_fps']=round(statistics.median(self.present),2) if self.present else ''; out['present_samples']=len(self.present)
        return out

def stop(proc):
    if proc.poll() is not None: return
    try: os.killpg(proc.pid,signal.SIGTERM)
    except ProcessLookupError: return
    try: proc.wait(timeout=5)
    except subprocess.TimeoutExpired:
        try: os.killpg(proc.pid,signal.SIGKILL)
        except ProcessLookupError: pass
        proc.wait()

def result(rc, trace, forced):
    if forced: return forced
    if rc in (-signal.SIGSEGV,-signal.SIGABRT,-signal.SIGBUS,-signal.SIGILL,-signal.SIGFPE,139,134,135,132,136):
        return 'CRASH_STARTUP' if not trace.scenes else 'CRASH_RUNTIME'
    if rc in (-signal.SIGTERM,-signal.SIGINT,130,143): return 'TERMINATED'
    if rc!=0: return 'ERROR_EXIT'
    if not trace.mode_seen: return 'MODE_NOT_APPLIED'
    if not trace.frame_seen: return 'NO_NONBLACK_FRAME'
    if 'trail' in trace.scenes: return 'CLOSED_TRAIL'
    if 'hub' in trace.scenes or 'other' in trace.scenes: return 'CLOSED_GAMEPLAY'
    if 'menu' in trace.scenes: return 'CLOSED_MENU'
    return 'CLOSED_STARTUP'

def region_root(base, region, inventory=None):
    parent=base/'analysis/step114-regions'
    if inventory is None:
        reports=sorted(parent.glob('inventory114a.*/report/summary.json'),key=lambda x:x.stat().st_mtime_ns,reverse=True)
        if not reports: raise RuntimeError('Run STEP114A first')
        inventory=reports[0]
    rows=json.loads(inventory.read_text(encoding='utf-8'))
    aliases={'uk':{'uk'},'nordic':{'norsk','nordic'}}
    chosen=[r for r in rows if Path(r['iso']).parent.name.casefold() in aliases[region] and r['status']=='DATA_INVENTORIED']
    if len(chosen)!=1: raise RuntimeError(f'Expected one {region} inventory entry; found {len(chosen)}')
    r=chosen[0]; source=Path(r['data_roots'][0]).resolve(); disc=Path(r['extracted']).resolve()
    if source.parent!=disc or not source.is_relative_to(parent.resolve()): raise RuntimeError('Unexpected extracted Data path')
    if not (source/'Game.dsb').is_file(): raise RuntimeError('Missing regional Game.dsb')
    csv_path=inventory.parent/(disc.name+'-compare-data.csv')
    with csv_path.open(newline='',encoding='utf-8') as f: records=list(csv.DictReader(f))
    expected={x['region_path']:x['region_sha256'] for x in records if x['region_path']}
    if not expected or any(x['status']=='CASE_COLLISION' for x in records): raise RuntimeError('Invalid or ambiguous inventory')
    actual={p.relative_to(source).as_posix():p for p in source.rglob('*') if p.is_file()}
    if actual.keys()!=expected.keys(): raise RuntimeError('Regional file list changed; rerun 114A')
    original=base/'Original'; work=Path(tempfile.mkdtemp(prefix=f'114b-{region}.',dir=parent))
    root=work/'game'; root.mkdir()
    # Keep existing game executable and DLLs: only assets change in this test.
    for p in original.iterdir():
        if p.name.casefold()=='data': continue
        if p.is_dir(): shutil.copytree(p,root/p.name,symlinks=False)
        elif p.is_file(): shutil.copy2(p,root/p.name)
    shutil.copytree(source,root/'Data',symlinks=False)
    def sha(p):
        with p.open('rb') as f: return hashlib.file_digest(f,'sha256').hexdigest()
    for name,digest in expected.items():
        if sha(root/'Data'/name)!=digest: raise RuntimeError(f'Asset hash mismatch: {name}')
    binaries={}
    for rel in ('Donald.exe','DLL/GliDX6vf.dll'):
        a=root/rel; b=disc/'Donald'/rel
        if not a.is_file() or not b.is_file(): raise RuntimeError(f'Missing executable: {rel}')
        aa,bb=sha(a),sha(b); binaries[rel]={'PL':aa,'region':bb,'identical':aa==bb}
    meta={'region':region,'data_source':str(source),'root':str(root),'verified_files':len(expected),'binaries':binaries,'fmv':'existing FMV hook unchanged','language':'existing native language hooks unchanged'}
    return root,meta


def region_launcher(script, original, root):
    # Every quoted use of the old root is replaced, including cwd, CD root and PE path.
    old=str(original); new=str(root)
    if script.count('DONALD_ORIGINAL_DIR="'+old+'"')!=1 or script.count('DONALD_CD_ROOT="'+old+'"')!=1 or script.count('cd "'+old+'"')!=1:
        raise RuntimeError('Launcher root anchors differ from expected 113F layout')
    script=script.replace('"'+old+'"',shlex.quote(new)).replace('"'+old+'/Donald.exe"',shlex.quote(new+'/Donald.exe'))
    if old in script: raise RuntimeError('Old Original path still present in launcher')
    return script


# Native language IDs: PL and UK English both use engine ID 0.
LANGUAGES = {'pl':('pl',0,'English'),'en':('uk',0,'English'),'fr':('uk',1,'French'),
    'es':('uk',2,'Spanish'),'it':('uk',3,'Italian'),'de':('uk',4,'German'),
    'sv':('nordic',5,'Swedish'),'da':('nordic',6,'Danish'),'no':('nordic',7,'Norwegian'),
    'fi':('nordic',8,'Finnish'),'nl':('nordic',9,'Dutch'),'pt':('uk',0,'English'),'ru':('uk',0,'English'),'cs':('pl',0,'English')}
NATIVE = r"""
/* 114F: immutable bank, process-lifetime guest strings, original menu renderer. */
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
extern uint32_t res108_alloc(unsigned);
extern int (*hle_screen_key_hook)(int,int);
static int loc103l7_armed,loc103l7_owned[4];
static int (*loc103l7_previous_hook)(int,int);
static uint32_t loc103l7_slot(unsigned i){return 0x0058E760u+28u*i;}
static const char *const f114_codes[11]={"en","pl","fr","es","it","de","nl","sv","da","no","fi"};
static const unsigned f114_ids[11]={0,0,1,2,3,4,9,5,6,7,8};
static const char *const f114_names[3][5]={{"ENGLISH","POLSKI","FRANCAIS","Espa\361ol","Italiano"},{"Deutsch","Nederlands","Svenska","Dansk","Norsk"},{"Suomi","","","",""}};
static uint32_t f114_ptrs[11][940];
static int f114_active=0,f114_status=0;
#include <stdatomic.h>
static atomic_int g114_choice=-1;
int region114g_choice(void){
 return atomic_load_explicit(&g114_choice,memory_order_acquire);
}

static uint32_t f114_u32(const unsigned char *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static int f114_load(void){
 if(f114_status)return f114_status>0;
 f114_status=-1;
 const char *path=getenv("DONALD_114F_BANK"),*code=getenv("DONALD_114F_LANGUAGE");
 if(!path)return 0;
 FILE *f=fopen(path,"rb");if(!f)goto fail;
 if(fseek(f,0,SEEK_END)){fclose(f);goto fail;}
 long n=ftell(f);if(n<41565||n>2097152||fseek(f,0,SEEK_SET)){fclose(f);goto fail;}
 unsigned char *b=malloc((size_t)n);if(!b){fclose(f);goto fail;}
 size_t got=fread(b,1,(size_t)n,f);fclose(f);
 if(got!=(size_t)n||memcmp(b,"D114TXT1",8)||f114_u32(b+8)!=1||f114_u32(b+12)!=11||f114_u32(b+16)!=730||f114_u32(b+20)!=210||f114_u32(b+24)!=41564||b[41564])goto bad;
 size_t pool=(size_t)n-41564,total=0;
 for(unsigned i=0;i<11;i++){
  unsigned char *r=b+28+3776*i;
  if(memcmp(r,f114_codes[i],2)||r[2]||r[3]||f114_u32(r+12)!=f114_ids[i])goto bad;
  for(unsigned j=0;j<940;j++){
   uint32_t off=f114_u32(r+16+4*j);if(!off)continue;
   if(off>=pool)goto bad;
   unsigned char *p=b+41564+off,*end=memchr(p,0,pool-off);if(!end||end-p>8192)goto bad;
   total+=(size_t)(end-p)+1;if(total>2097152)goto bad;
  }
 }
 if(!total)goto bad;
 uint32_t va=res108_alloc((unsigned)total);if(!va||va>UINT32_MAX-total)goto bad;
 size_t cursor=0;
 for(unsigned i=0;i<11;i++)for(unsigned j=0;j<940;j++){
  uint32_t off=f114_u32(b+28+3776*i+16+4*j);if(!off)continue;
  const char *p=(const char*)b+41564+off;size_t len=strlen(p)+1;
  f114_ptrs[i][j]=va+(uint32_t)cursor;memcpy((void*)ADDR(f114_ptrs[i][j]),p,len);cursor+=len;
 }
 free(b);if(code)for(int i=0;i<11;i++)if(!strcmp(code,f114_codes[i]))f114_active=i;
 atomic_store_explicit(&g114_choice,f114_active,memory_order_release);
 f114_status=1;fprintf(stderr,"[114F] BANK_READY languages=11 guest_bytes=%zu active=%s\n",total,f114_codes[f114_active]);return 1;
 bad:free(b);
 fail:fprintf(stderr,"[114F] BANK_REJECTED; native text fallback\n");return 0;
}
static uint32_t f114_lookup(uint32_t id,uint32_t old){
 if(!f114_load()||!old)return old;
 /* Common IDs other than GO are engine names/selector labels; preserve native values. */
 unsigned j=(id>0&&id<730)?id:id==20009?739:940;
 if(j>=940||!f114_ptrs[f114_active][j])return old;
 static unsigned char seen[11][940];uint32_t ptr=f114_ptrs[f114_active][j];
 if(!seen[f114_active][j]&&(id==96||id==98||id==20009)){seen[f114_active][j]=1;fprintf(stderr,"[114F] TEXT code=%s id=%u value=%s\n",f114_codes[f114_active],id,(const char*)ADDR(ptr));}
 return ptr;
}
static void r114_apply_ini(uint32_t buffer){
 if(!f114_load())return;
 unsigned id=f114_ids[f114_active],count=MEM8(0x5AEEC9);uint32_t table=MEM32(0x5AE4A4);
 if(id>=count||!table)return;
 const char *name=(const char*)ADDR(table+40u*id);size_t len=strnlen(name,40);if(!len||len==40)return;
 memcpy((void*)ADDR(buffer),name,len+1);
}
/* 114J: the pause script uses formatted IDs 20032..20041; the main
 * script uses plain IDs 20022..20031. Detect either from native text writes.
 * Slots are discovered from the actual five consecutive writes, not assumed. */
static int j114_style=-1;
static unsigned j114_base;
static uint32_t j114_pages[2][3][5];
static uint32_t j114_seq[50];
static unsigned j114_serial;
static unsigned j114_write_serial[50];
static int loc103l7_current_page(void){
 if(!loc103l7_armed||j114_style<0||j114_base>45)return -1;
 for(int p=0;p<3;p++){int ok=1;for(unsigned i=0;i<5;i++)if(!j114_pages[j114_style][p][i]||MEM32(loc103l7_slot(j114_base+i))!=j114_pages[j114_style][p][i]){ok=0;break;}if(ok)return p;}return -1;
}
static void r114_page(int p){
 for(unsigned i=0;i<5;i++)MEM32(loc103l7_slot(j114_base+i))=j114_pages[j114_style][p][i];
 fprintf(stderr,"[114J] NATIVE_PAGE=%d context=%s base=%u\n",p+1,j114_style?"pause":"main",j114_base);
}
int region114_nav(int sc,int down){
 int key=sc==SDL_SCANCODE_LEFT?0:sc==SDL_SCANCODE_RIGHT?1:sc==SDL_SCANCODE_UP?2:sc==SDL_SCANCODE_DOWN?3:-1;
 if(key<0||f114_status!=1)return 0;
 if(loc103l7_owned[key]){if(!down)loc103l7_owned[key]=0;return 1;}
 if(!down)return 0;
 int p=loc103l7_current_page();if(p<0)return 0;
 if(key>=2){
  if(p!=2)return 0;
  loc103l7_owned[key]=1;
  fprintf(stderr,"[115D] SUOMI_VERTICAL_BLOCK context=%s\n",j114_style?"pause":"main");return 1;
 }
 loc103l7_owned[key]=1;r114_page((p+(key?1:2))%3);return 1;
}
/* Draw single visible row using the original engine font; no SDL overlay.
 * Do not change the native script's cursor or the slot pointers. */
extern void native113d_original_text(void);
int region115d_draw_single(void){
 if(loc103l7_current_page()!=2)return 0;
 uint32_t slot=loc103l7_slot(j114_base);
 unsigned char alpha=0;
 for(unsigned i=0;i<5;i++){unsigned char a=MEM8(loc103l7_slot(j114_base+i)+0x10);if(a>alpha)alpha=a;}
 if(!alpha)return 0;
 unsigned char old10[5],old13[5],old18[5];
 for(unsigned i=0;i<5;i++){
  uint32_t row=loc103l7_slot(j114_base+i);
  old10[i]=MEM8(row+0x10);old13[i]=MEM8(row+0x13);old18[i]=MEM8(row+0x18);
  if(i){MEM8(row+0x10)=0;MEM8(row+0x13)=old13[i]&~0x10;MEM8(row+0x18)=0;}
 }
 MEM8(slot+0x10)=alpha;MEM8(slot+0x13)=old13[0]|0x10;MEM8(slot+0x18)=3;
 native113d_original_text();
 for(unsigned i=0;i<5;i++){
  uint32_t row=loc103l7_slot(j114_base+i);
  MEM8(row+0x10)=old10[i];MEM8(row+0x13)=old13[i];MEM8(row+0x18)=old18[i];
 }
 return 1;
}
static int loc103l7_key(int sc,int down){if(region114_nav(sc,down))return 1;return loc103l7_previous_hook?loc103l7_previous_hook(sc,down):0;}
static int loc103l7_prepare(int style,unsigned base){
 static uint32_t storage;static int installed;
 if(!f114_load())return 0;
 if(!storage){storage=res108_alloc(30*32);if(!storage)return 0;for(unsigned k=0;k<2;k++)for(unsigned p=0;p<3;p++)for(unsigned i=0;i<5;i++){uint32_t va=storage+(k*15+p*5+i)*32;snprintf((char*)ADDR(va),32,"%s%s",k?"/c:":"",f114_names[p][i]);j114_pages[k][p][i]=va;}}
 if(!installed){loc103l7_previous_hook=hle_screen_key_hook;hle_screen_key_hook=loc103l7_key;installed=1;}
 j114_style=style;j114_base=base;loc103l7_armed=1;
 fprintf(stderr,"[114J] NATIVE_SELECTOR_READY context=%s base=%u\n",style?"pause":"main",base);
 r114_page(0);return 1;
}
static uint32_t loc103l7_selection(uint32_t requested){
 int p=loc103l7_current_page(),style=j114_style;loc103l7_armed=0;
 if(!f114_load())return requested;
 /* Original scripts also issue a setter before opening a selector (often 0).
  * Do not let that change the engine ID while our bank and region stay active. */
 if(p<0||requested>=10){fprintf(stderr,"[114J] SETTER_KEEP requested=%u active=%s\n",requested,f114_codes[f114_active]);return f114_ids[f114_active];}
 /* Native row may have been 1..4 when entering page 3. Only Suomi is selectable. */
 unsigned choice=p==2?10u:5u*(unsigned)p+requested%5u;
 if(choice>=11){fprintf(stderr,"[114J] EMPTY_SLOT ignored\n");return f114_ids[f114_active];}
 if(f114_ids[choice]>=MEM8(0x5AEEC9))return f114_ids[f114_active];
 f114_active=(int)choice;
 atomic_store_explicit(&g114_choice,(int)choice,memory_order_release);
 fprintf(stderr,"[114G] LIVE_LANGUAGE=%s region_switch_requested=1\n",f114_codes[choice]);
 fprintf(stderr,"[114F] LANGUAGE_SELECTED=%s engine_id=%u restart=0 context=%s\n",f114_codes[choice],f114_ids[choice],style?"pause":"main");
 return f114_ids[choice];
}
static void loc103l6_text(void){
 uint32_t slot=MEM32(esp+4),ptr=MEM32(esp+12);
 if(slot>=50||!f114_load())return;
 if(loc103l7_armed&&slot>=j114_base&&slot<j114_base+5&&ptr!=MEM32(loc103l7_slot(slot)))loc103l7_armed=0;
}
static void j114_after_text(unsigned slot){
 if(slot>=50||f114_status!=1)return;
 j114_seq[slot]=MEM32(loc103l7_slot(slot));j114_write_serial[slot]=++j114_serial;
 if(slot<4)return;
 unsigned base=slot-4;
 /* Require a fresh, ordered five-row group. Prevent stale slots in the game
  * or old menu from being interpreted as a new language selector. */
 for(unsigned i=0;i<5;i++)if(j114_write_serial[base+i]!=j114_serial-4+i)return;
 for(int style=0;style<2;style++){
  int match=1;
  for(unsigned i=0;i<5;i++){
   uint32_t q=MEM32(loc103l7_slot(base+i));unsigned k=10u*(unsigned)style+i;
   if(!q||q!=j114_seq[base+i]||(q!=loc103l6_labels[k]&&q!=loc103l6_labels[k+5])){match=0;break;}
  }
  if(match){loc103l7_prepare(style,base);return;}
 }
}

"""

def one(s,a,b):
    if s.count(a)!=1: raise RuntimeError(f'Anchor count {s.count(a)}: {a[:120]}')
    return s.replace(a,b,1)

H114_MACRO = '\n/* 114H: build the new archive pair before publishing it. Native CRT/allocator only. */\nextern void sub_00496CB0(void);\nextern void sub_00496F40(void);\nextern void sub_00428130(void);\nstatic int h114_begin(void);\nstatic uint32_t h114_storage(void);\nstatic void h114_commit(void);\nstatic void h114_abort(void);\nstatic int h114_reload_pending;\n#define H114_SYNC(ok) do { \\\n  int hplan=h114_begin(); \\\n  if(hplan<0){(ok)=0;} \\\n  if(hplan==1){ \\\n    uint32_t hs=h114_storage(); \\\n    if(!hs){h114_abort();(ok)=0;} else { \\\n      uint32_t ha=eax,hb=ebx,hc=ecx,hd=edx,hsi=esi,hdi=edi,hbp=ebp,hsp=esp; \\\n      uint32_t hfa=_flag_a,hfb=_flag_b,hfk=_flag_k,hcf=_cf; int hdf=_df,hfc=_fpu_cmp; \\\n      uint32_t ht=0,hv=0,hot=MEM32(0x4A964Cu),hov=MEM32(0x565E84u); \\\n      PUSH32(esp,hs); RECOMP_CALL(sub_00496CB0); RECOMP_FLAGS_IN(); esp+=4; ht=eax; \\\n      if(ht){PUSH32(esp,hs+32u); RECOMP_CALL(sub_00496CB0); RECOMP_FLAGS_IN(); esp+=4; hv=eax;} \\\n      if(ht&&hv){ \\\n        MEM32(0x4A964Cu)=ht; MEM32(0x565E84u)=hv; h114_commit(); \\\n        h114_reload_pending=1; \\\n        fprintf(stderr,"[114H] CNT_COMMIT old=%08x/%08x new=%08x/%08x\\n",hot,hov,ht,hv); \\\n      }else{ \\\n        hot=ht; hov=hv; h114_abort(); (ok)=0; \\\n        fprintf(stderr,"[114H] CNT_ROLLBACK\\n"); \\\n      } \\\n      if(hot){MEM32(hs+64u)=hot;PUSH32(esp,hs+64u);RECOMP_CALL(sub_00496F40);RECOMP_FLAGS_IN();esp+=4;} \\\n      if(hov){MEM32(hs+68u)=hov;PUSH32(esp,hs+68u);RECOMP_CALL(sub_00496F40);RECOMP_FLAGS_IN();esp+=4;} \\\n      eax=ha;ebx=hb;ecx=hc;edx=hd;esi=hsi;edi=hdi;ebp=hbp;esp=hsp; \\\n      _flag_a=hfa;_flag_b=hfb;_flag_k=hfk;_cf=hcf;_df=hdf;_fpu_cmp=hfc; \\\n    } \\\n  } \\\n}while(0)\n/* Use the engine\'s own ReloadTextures entry, not an SDL restart. */\n#define H114_RELOAD() do { \\\n if(h114_reload_pending){ \\\n  uint32_t ha=eax,hb=ebx,hc=ecx,hd=edx,hsi=esi,hdi=edi,hbp=ebp,hsp=esp; \\\n  uint32_t hfa=_flag_a,hfb=_flag_b,hfk=_flag_k,hcf=_cf;int hdf=_df,hfc=_fpu_cmp; \\\n  h114_reload_pending=0; \\\n  fprintf(stderr,"[114H] RELOAD_TEXTURES_BEGIN\\n"); \\\n  RECOMP_CALL(sub_00428130); RECOMP_FLAGS_IN(); \\\n  fprintf(stderr,"[114H] RELOAD_TEXTURES_END\\n"); \\\n  eax=ha;ebx=hb;ecx=hc;edx=hd;esi=hsi;edi=hdi;ebp=hbp;esp=hsp; \\\n  _flag_a=hfa;_flag_b=hfb;_flag_k=hfk;_cf=hcf;_df=hdf;_fpu_cmp=hfc; \\\n } \\\n}while(0)\n'
H114_HELPER = '\n/* Region IDs: 0=UK, 1=PL, 2=Nordic. UK/Nordic share both CNT archives. */\nstatic atomic_int h114_region=-1;\nstatic int h114_target=-1;\nstatic uint32_t h114_scratch;\nstatic int h114_region_of(int choice){return choice==1?1:choice>=6?2:0;}\nstatic int h114_boot_region(void){const char *c=getenv("DONALD_114H_BOOT");return c&&!strcmp(c,"pl")?1:c&&!strcmp(c,"nordic")?2:0;}\nint region114h_asset_region(void){int r=atomic_load_explicit(&h114_region,memory_order_acquire);return r<0?h114_boot_region():r;}\n/* Only the game thread sets this during synchronous native CNT opens. */\nstatic _Thread_local int h114_open_region=-1;\nint region114h_archive_region(void){return h114_open_region<0?region114h_asset_region():h114_open_region;}\nstatic int h114_begin(void){\n int current=region114h_asset_region(),desired=h114_region_of(region114g_choice());\n if(region114g_choice()<0||desired==current)return 0;\n h114_target=desired;\n if(current!=1&&desired!=1){atomic_store_explicit(&h114_region,desired,memory_order_release);h114_target=-1;fprintf(stderr,"[114H] REGION_COMMIT %d -> %d shared_cnt=1\\n",current,desired);return 0;}\n if(!MEM32(0x4A964Cu)||!MEM32(0x565E84u)){h114_target=-1;fprintf(stderr,"[114H] CNT_NOT_READY\\n");return -1;}\n h114_open_region=desired;fprintf(stderr,"[114H] CNT_PREPARE %d -> %d\\n",current,desired);return 1;\n}\nstatic uint32_t h114_storage(void){\n if(!h114_scratch){h114_scratch=res108_alloc(72);if(h114_scratch){memset((void*)ADDR(h114_scratch),0,72);memcpy((void*)ADDR(h114_scratch),"Data\\\\Textures.cnt",18);memcpy((void*)ADDR(h114_scratch+32),"Data\\\\Vignette.cnt",18);}}\n return h114_scratch;\n}\nstatic void h114_commit(void){atomic_store_explicit(&h114_region,h114_target,memory_order_release);fprintf(stderr,"[114H] REGION_COMMIT region=%d\\n",h114_target);h114_target=-1;h114_open_region=-1;}\nstatic void h114_abort(void){h114_target=-1;h114_open_region=-1;}\nstatic int h114_old_choice(void){return f114_active;}\nstatic unsigned h114_revert(int old){f114_active=old;atomic_store_explicit(&g114_choice,old,memory_order_release);return f114_ids[old];}\n'

def patch_loc(s):
    s=one(s,'static uint32_t loc103l6_labels[10];','static uint32_t loc103l6_labels[20];')
    s=one(s,'id > 20031 || !ptr','id > 20041 || !ptr')
    s=one(s,'    if (esi == loc103l7_slot(4))\n        loc103l8_initial_page();','    j114_after_text((esi-0x58E760u)/28u);')
    start=s.index('static uint32_t loc103l7_pages[2][5];')
    end=s.index('static uint32_t loc103c_label(',start)
    s=s[:start]+NATIVE+'\n'+H114_HELPER+'\n'+s[end:]
    s=one(s,'void sub_00403A20(void) {',H114_MACRO+'\nstatic int h114_old_choice(void);\nstatic unsigned h114_revert(int);\nvoid sub_00403A20(void) {')
    anchor='        uint32_t requested = loc103l7_selection(eax);'
    if s.count(anchor)!=2: raise RuntimeError('Expected two native setters')
    s=s.replace(anchor,'        int previous=h114_old_choice();\n'+anchor+'\n        int h_ok=1; H114_SYNC(h_ok); if(!h_ok)requested=h114_revert(previous);')
    anchor='            eax = requested;'
    if s.count(anchor)!=2: raise RuntimeError('Expected two native setter commits')
    s=s.replace(anchor,anchor+'\n            H114_RELOAD();')
    # Verify region again at the real native level loader, after previous level teardown.
    s=one(s,'L_00403AB3:\n','L_00403AB3:\n    { int h_ok=1; H114_SYNC(h_ok); if(!h_ok)fprintf(stderr,"[114H] LEVEL_SWITCH_FAILED\\n"); }\n    H114_RELOAD();\n')
    s=one(s,'static uint32_t loc103l7_selection(uint32_t requested);','static uint32_t loc103l7_selection(uint32_t requested);\nstatic void r114_apply_ini(uint32_t buffer);')
    anchor='esp = esp + 0x10u; /* 0x00404759: add esp, 0x10 */'
    s=one(s,anchor,anchor+'\n    r114_apply_ini(esp+0x124u);')
    anchor='    loc103e_trace(loc_id, eax);'
    if s.count(anchor)!=2:raise RuntimeError('Expected two native text branches')
    return s.replace(anchor,'    eax = f114_lookup(loc_id, eax);\n'+anchor)

PATH_HELPER = '\n/* 114H: never route save/config paths, and never route writes into the immutable pack. */\nextern int region114g_choice(void);\nextern int region114h_asset_region(void);\nextern int region114h_archive_region(void);\nstatic _Thread_local int g114_write;\nstatic int g114_language_file(const char *host,char *out,size_t n){\n if(g114_write||!g_overlay_base)return -1;\n char abs[1024],norm[1024];absolute(host,abs,sizeof abs);\n if(!normalize_absolute(abs,norm,sizeof norm))return -1;\n const char *rel=step101_suffix(norm,g_overlay_base);\n if(!rel||strncasecmp(rel,"/Data/",6))return -1;\n const char *sub=rel+6;\n int archive=!strcasecmp(sub,"Textures.cnt")||!strcasecmp(sub,"Vignette.cnt");\n int level=!strncasecmp(sub,"World/Levels/",13)&&strchr(sub+13,\'/\')!=NULL;\n int sound=!strncasecmp(sub,"World/Sound/",12)&&sub[12]!=0;\n if(!archive&&!level&&!sound)return -1;\n const char *leaf=strrchr(sub,\'/\');leaf=leaf?leaf+1:sub;\n if(!archive&&!strchr(leaf,\'.\'))return -1;\n /* Fix.* was loaded before selection: never silently swap this live serialized graph. */\n int id=archive?region114h_archive_region():region114h_asset_region();\n /* Nordic serialized level files may be incompatible with the currently loaded Fix graph.\n    Keep a coherent UK level bundle, including its PTX and SND tables; actual WAV/CSB\n    and global CNT remain regional. Full Nordic is a diagnostic opt-in. */\n int requested=id;\n const char *full=getenv("DONALD_114I_FULL_NORDIC");\n if(level&&id==2&&(!full||strcmp(full,"1")))id=0;\n\n static const char *const regions[]={"uk","pl","nordic"};if(id<0||id>2)return -1;\n const char *pack=getenv("DONALD_114G_PACK");if(!pack||pack[0]!=\'/\')return -1;\n char candidate[4096];int count=snprintf(candidate,sizeof candidate,"%s/regions/%s/Data",pack,regions[id]);\n if(count<0||(size_t)count>=sizeof candidate)return -1;\n const char *p=sub;int found=1;\n while(*p){while(*p==\'/\')p++;const char *e=p;while(*e&&*e!=\'/\')e++;\n if(e>p)found=join_component(candidate,sizeof candidate,NULL,p,(size_t)(e-p))&&found;p=e;}\n struct stat st;found=found&&stat(candidate,&st)==0&&S_ISREG(st.st_mode);\n /* hle_host_path is also used for directories; preserve correct directory semantics. */\n if(strlen(candidate)>=n)return -1;\n snprintf(out,n,"%s",candidate);\n if(archive||level||sound||!found)fprintf(stderr,"[114I] ASSET requested=%s source=%s exists=%d path=%s\\n",regions[requested],regions[id],found,candidate);\n return found;\n}\n'

PATH_HELPER=PATH_HELPER.replace(' static const char *const regions[]={"uk","pl","nordic"};',r''' if(archive&&id!=1&&!strcasecmp(sub,"Textures.cnt")){
  const char *clock=getenv("DONALD_115D_CLOCK_CNT");
  if(clock&&clock[0]=='/'&&strlen(clock)<n){struct stat st;if(stat(clock,&st)==0&&S_ISREG(st.st_mode)){
   snprintf(out,n,"%s",clock);fprintf(stderr,"[115D] CLOCK_CNT region=%d path=%s\n",id,clock);return 1;
  }}
 }
 static const char *const regions[]={"uk","pl","nordic"};''')

def patch_path(s):
    anchor='int hle_host_path_for_write(const char *guest, char *out, size_t n, int keep) {'
    s=one(s,anchor,'static _Thread_local int g114_write;\n'+anchor)
    s=one(s,'    int exists = hle_host_path(guest, out, n);','    ++g114_write;\n    int exists = hle_host_path(guest, out, n);\n    --g114_write;')
    helper=PATH_HELPER.replace('static _Thread_local int g114_write;\n','')
    anchor='int hle_host_path(const char *guest, char *out, size_t n) {'
    s=one(s,anchor,helper+'\n'+anchor)
    s=one(s,'    int exists = host_path_plain(guest, out, n);','    int exists = host_path_plain(guest, out, n);\n    int regional=g114_language_file(out,out,n);\n    if(regional>=0)return regional;')
    return s

def patch_fmv(s):
    s=one(s,'static int busy;','static int busy;\nextern int region114g_choice(void);')
    # ID 10 is an FMV-only sentinel for English; existing audio_language fallback is eng.
    s=one(s,'    unsigned language=MEM8(0x5AEEC8);','    unsigned language=MEM8(0x5AEEC8);\n    int choice=region114g_choice();\n    if(choice==0 || (choice<0 && getenv("DONALD_114F_LANGUAGE") && !strcmp(getenv("DONALD_114F_LANGUAGE"),"en"))) language=10;\n    fprintf(stderr,"[114G] FMV choice=%d fmv_id=%u polish_subtitles=%d\\n",choice,language,language==0);')
    s=one(s,'{"eng","eng","eng","eng","eng","swe","dan","nor","fin","nld"}','{"eng","fra","spa","ita","deu","swe","dan","nor","fin","nld"}')
    s=one(s,'    if(choice==0 || (choice<0 && getenv("DONALD_114F_LANGUAGE") && !strcmp(getenv("DONALD_114F_LANGUAGE"),"en"))) language=10;',r'''    static const unsigned ids[]={10,0,1,2,3,4,9,5,6,7,8};
    static const char *const codes[]={"en","pl","fr","es","it","de","nl","sv","da","no","fi"};
    if(choice>=0 && choice<11) language=ids[choice];
    else {const char *code=getenv("DONALD_114F_LANGUAGE");if(code)for(int i=0;i<11;i++)if(!strcmp(code,codes[i])){language=ids[i];break;}}''')
    s=one(s,'    char path[4096]; int n=snprintf(path,sizeof path,"%s/%s",root,movie);',r'''    const char *pack=getenv("DONALD_FMV_115C_ROOT");
    if(pack && pack[0]=='/' && (!strcmp(movie,"intro_tagged.mkv") || !strcmp(movie,"ending_tagged.mkv")))root=pack;
    char path[4096]; int n=snprintf(path,sizeof path,"%s/%s",root,movie);''')
    return s


# UI labels use original engine indices 0..9 and a separate English index 10.
UI115E_EN = ('CONTROLS','KEYBOARD','CONTROLLER','CHANGE DEVICE','UP','DOWN','LEFT','RIGHT','JUMP','ATTACK','START','PAUSE','PRESS A BUTTON','NONE','BUTTON','DEAD ZONE','RESTORE DEFAULTS','SAVE AND RETURN','PAGE','OF','ESC - CANCEL','SAVE ERROR','ENTER - SELECT  ESC - BACK','AXIS')
UI115E_LANGUAGE = r"""extern int region114g_choice(void);
static unsigned r108_language(void) {
    /* Active bank choice is authoritative; engine ID 0 aliases EN and PL. */
    static const unsigned map[11]={10,0,1,2,3,4,9,5,6,7,8};
    int choice=region114g_choice();
    if(choice>=0 && choice<11) return map[choice];
    /* Before the bank is loaded, use the same boot language as the bank. */
    const char *boot=getenv("DONALD_114F_LANGUAGE");
    static const char *const codes[11]={"en","pl","fr","es","it","de","nl","sv","da","no","fi"};
    if(boot)for(unsigned i=0;i<11;i++)if(!strcmp(boot,codes[i]))return map[i];
    unsigned lang=MEM8(0x5AEEC8);
    return lang<10?lang:10;
}
"""

def ui115e_sub(s, pattern, replacement, description):
    result, n = re.subn(pattern, lambda m: replacement, s)
    if n != 1:
        raise RuntimeError(f'115E: {description}: expected 1 match, found {n}')
    return result

# Restrict edits to the named initializer, regardless of whitespace or comments.
# A C string may be split across adjacent literals (Polish font encoding).
UI115E_STRING = r'"(?:\\.|[^"\\])*"'
UI115E_ROW = re.compile(r'\{(?:[^{}"\\]|'+UI115E_STRING+r')*\}', re.S)

def ui115e_table(s, name, expected_rows):
    pattern = r'\b'+name+r'\s*(?:\[[^\]]*\]\s*)+\s*=\s*\{(.*?)\}\s*;'
    hits=list(re.finditer(pattern,s,re.S))
    if len(hits)!=1:raise RuntimeError(f'115E: cannot identify {name} initializer ({len(hits)})')
    h=hits[0]; rows=list(UI115E_ROW.finditer(h.group(1)))
    if len(rows)!=expected_rows:raise RuntimeError(f'115E: {name}: expected {expected_rows} rows, got {len(rows)}')
    return h,rows

def patch115e_menu(s):
    anchor=r'static\s+unsigned\s+r108_language\s*\(\s*void\s*\)\s*\{[^{}]*\}'
    hits=list(re.finditer(anchor,s))
    if len(hits)!=1 or not re.search(r'MEM8\s*\(\s*0x5AEEC8\s*\)',hits[0].group(),re.I):
        raise RuntimeError('115E: unexpected r108_language implementation')
    h=hits[0];s=s[:h.start()]+UI115E_LANGUAGE+s[h.end():]
    if not re.search(r'#define\s+R108_LANGS\s+11\b',s):raise RuntimeError('115E: expected 11 display language rows')
    h,rows=ui115e_table(s,'r108_mode_labels',11)
    row=rows[10]; old=row.group()
    # Preserve each existing /c: directive, if present. Only replace row 10.
    literals=re.findall(UI115E_STRING,old)
    if len(literals)!=3:raise RuntimeError('115E: unexpected English display row: '+old)
    labels=['FULLSCREEN','WINDOWED','APPLY']
    new='{'+', '.join(json.dumps(('/c:' if x.startswith('"/c:') else '')+v) for x,v in zip(literals,labels))+'}'
    start=h.start(1)+row.start();end=h.start(1)+row.end()
    s=s[:start]+new+s[end:]
    print('[115E] DISPLAY_EN_ROW',old,'->',new,flush=True)
    s=ui115e_sub(s,r'\bc113_rowlabel\s*\[\s*10\s*\](?=\s*;)', 'c113_rowlabel[11]', 'controller row storage')
    # Edit the specific names array; no dependency on Dutch spelling.
    names=list(re.finditer(r'(static\s+const\s+char\s*\*\s*const\s+names\s*\[\s*10\s*\]\s*=\s*\{)([^{}]*)(\}\s*;)',s))
    names=[m for m in names if len(re.findall(UI115E_STRING,m.group(2)))==10 and 'PAD' in m.group(2)]
    if len(names)!=1:raise RuntimeError('115E: cannot identify controller entry names')
    m=names[0]; head=re.sub(r'\[\s*10\s*\]','[11]',m.group(1)); body=m.group(2).rstrip().rstrip(',')
    s=s[:m.start()]+head+body+',"KEYBOARD AND GAMEPAD"'+m.group(3)+s[m.end():]
    s=ui115e_sub(s,r'unsigned\s+lang\s*=\s*MEM8\(\s*0x5AEEC8\s*\)\s*;\s*if\s*\(\s*lang\s*>=\s*10\s*\)\s*lang\s*=\s*0\s*;', 'unsigned lang=r108_language();','controller entry language')
    s=ui115e_sub(s,r'unsigned\s+lang\s*=\s*MEM8\(\s*0x5AEEC8\s*\)\s*;\s*atomic_store\(\s*&e113_language\s*,\s*lang\s*<\s*10\s*\?\s*lang\s*:\s*0\s*\)\s*;',
          'unsigned lang=r108_language();atomic_store(&e113_language,lang);\n'
          ' static int ui115e_last=-1;if(ui115e_last!=(int)lang){ui115e_last=(int)lang;fprintf(stderr,"[115E] UI_LANGUAGE=%u\\n",lang);}', 'controller draw language')
    return s

def patch115e_controls(s):
    h,rows=ui115e_table(s,'e113_text',10)
    if any(len(re.findall(UI115E_STRING,row.group()))!=24 for row in rows):raise RuntimeError('115E: invalid controller translation row')
    last=h.start(1)+rows[-1].end()
    s=s[:last]+',\n{'+', '.join(json.dumps(x) for x in UI115E_EN)+'}'+s[last:]
    s=ui115e_sub(s,r'\be113_text\s*\[\s*10\s*\]\s*\[\s*24\s*\]', 'e113_text[11][24]', 'controller translation table size')
    s=ui115e_sub(s,r'if\s*\(\s*lang\s*>=\s*10\s*\)\s*lang\s*=\s*0\s*;(?=\s*const\s+char\s*\*\s*const\s*\*\s*t\s*=\s*e113_text\[lang\])', 'if(lang>=11)lang=10;', 'controller translation fallback')
    return s

WARNING116_OLD = '/* 116A: startup card on the existing FMV video-owner thread. No guest memory. */\n#include <SDL2/SDL_ttf.h>\n\ntypedef struct { const char *text; int y, size, color; } Warning116Line;\nstatic const Warning116Line warning116_lines[]={\n {"WARNING",49,54,1},\n {"THIS IS A COMPLETELY NON-COMMERCIAL FAN RECOMP MADE OUT OF",126,27,0},\n {"NOSTALGIA AND LOVE FOR DONALD DUCK: QUACK ATTACK.",155,27,0},\n {"THIS GAME WAS A HUGE PART OF MY CHILDHOOD. THIS PROJECT IS MY WAY",199,27,0},\n {"OF KEEPING THOSE MEMORIES ALIVE AND A SMALL TRIBUTE TO THE",228,27,0},\n {"TALENTED PEOPLE AT UBISOFT WHO CREATED THE ORIGINAL GAME.",257,27,0},\n {"I AM NOT AFFILIATED WITH, SPONSORED BY, OR ENDORSED BY DISNEY,",301,27,0},\n {"UBISOFT, OR ANY COMPANY CONNECTED TO THE ORIGINAL RELEASE.",330,27,0},\n {"THIS PROJECT IS NOT FOR SALE AND IS ONLY INTENDED TO HELP FANS",363,26,0},\n {"RUN THEIR OWN COPY OF THE GAME ON MODERN HARDWARE.",389,26,0},\n {"AND SERIOUSLY, DISNEY?",426,34,1},\n {"YOU GIVE US TOY STORY RETRO ROUNDUP, BUT WHAT ABOUT",460,26,0},\n {"DONALD DUCK: QUACK ATTACK? HAVE YOU FORGOTTEN ABOUT YOUR OTHER CLASSICS?",487,26,0},\n {"IF THIS GAME EVER GETS AN OFFICIAL RE-RELEASE, I\'LL BE FIRST IN LINE TO BUY IT.",529,26,0},\n {"UNTIL THEN, SOMEONE HAS TO KEEP THE DUCK ALIVE.",570,32,1},\n {"DONALD DUCK, QUACK ATTACK, GOIN\' QUACKERS AND ALL RELATED MATERIALS",619,22,0},\n {"BELONG TO THEIR RESPECTIVE OWNERS.",643,22,0},\n {"PRESS ANY BUTTON TO CONTINUE",686,24,2}\n};\nstatic int warning116_seen;\nstatic int warning116_logo(const char *path){\n const char *name=strrchr(path,\'/\');name=name?name+1:path;\n return !strcasecmp(name,"Ubi400X300.avi")||!strcasecmp(name,"ubi logo.avi");\n}\nstatic Uint8 warning116_fade(Uint32 elapsed,Uint32 duration){\n if(elapsed<450)return (Uint8)(elapsed*255/450);\n if(elapsed>=duration)return 0;\n if(duration-elapsed<450)return (Uint8)((duration-elapsed)*255/450);\n return 255;\n}\nstatic int warning116_show(Movie *m,const char *path){\n if(warning116_seen||!warning116_logo(path))return 0;\n warning116_seen=1;\n const char *enabled=getenv("DONALD_116A_WARNING");if(enabled&&!strcmp(enabled,"0"))return 0;\n const char *fontpath=getenv("DONALD_116A_FONT");\n if(!fontpath||!*fontpath){fprintf(stderr,"[116A] WARNING_SKIPPED no usable font\\n");return 0;}\n int owned=0;if(!TTF_WasInit()){if(TTF_Init()<0){fprintf(stderr,"[116A] TTF_INIT_FAILED %s\\n",TTF_GetError());return 0;}owned=1;}\n enum{N=sizeof(warning116_lines)/sizeof(warning116_lines[0])};\n SDL_Texture *textures[N];memset(textures,0,sizeof textures);int widths[N],heights[N];\n SDL_Color palette[3]={{255,255,255,255},{255,218,36,255},{36,116,232,255}};\n int ok=1,quit=0,shown=0,changed_state=0;\n const char *why="timeout";\n for(int i=0;i<N;i++){\n  const Warning116Line *line=&warning116_lines[i];\n  TTF_Font *font=TTF_OpenFont(fontpath,line->size);\n  if(!font){ok=0;break;}\n  SDL_Surface *surface=TTF_RenderUTF8_Blended(font,line->text,palette[line->color]);\n  TTF_CloseFont(font);\n  if(!surface){ok=0;break;}\n  textures[i]=SDL_CreateTextureFromSurface(m->renderer,surface);widths[i]=surface->w;heights[i]=surface->h;SDL_FreeSurface(surface);\n  if(!textures[i]||SDL_SetTextureBlendMode(textures[i],SDL_BLENDMODE_BLEND)<0){ok=0;break;}\n }\n if(!ok){fprintf(stderr,"[116A] WARNING_TEXTURE_FAILED %s\\n",SDL_GetError());goto cleanup;}\n SDL_Rect viewport,clip;int logical_w,logical_h;float sx,sy;Uint8 red,green,blue,alpha;SDL_BlendMode blend;\n SDL_RenderGetViewport(m->renderer,&viewport);SDL_RenderGetClipRect(m->renderer,&clip);SDL_bool clipped=SDL_RenderIsClipEnabled(m->renderer);\n SDL_RenderGetLogicalSize(m->renderer,&logical_w,&logical_h);SDL_RenderGetScale(m->renderer,&sx,&sy);\n SDL_GetRenderDrawColor(m->renderer,&red,&green,&blue,&alpha);SDL_GetRenderDrawBlendMode(m->renderer,&blend);\n changed_state=1;\n if(SDL_RenderSetLogicalSize(m->renderer,0,0)<0||SDL_RenderSetScale(m->renderer,1,1)<0||SDL_RenderSetViewport(m->renderer,NULL)<0||SDL_RenderSetClipRect(m->renderer,NULL)<0){ok=0;goto restore;}\n SDL_SetRenderDrawBlendMode(m->renderer,SDL_BLENDMODE_NONE);\n unsigned duration=20000;const char *seconds=getenv("DONALD_116A_SECONDS");if(seconds){long n=strtol(seconds,NULL,10);if(n>=5&&n<=120)duration=(unsigned)n*1000;}\n Uint32 start=SDL_GetTicks(),fade_start=0;int skipping=0;\n fprintf(stderr,"[116A] WARNING_BEGIN font=%s source=%s duration_ms=%u\\n",fontpath,getenv("DONALD_116A_FONT_SOURCE")?getenv("DONALD_116A_FONT_SOURCE"):"unknown",duration);\n for(;;){\n  Uint32 elapsed=SDL_GetTicks()-start;\n  SDL_Event e;while(SDL_PollEvent(&e)){\n   if(e.type==SDL_QUIT||(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_CLOSE)){quit=1;why="quit";break;}\n   if(e.type==SDL_KEYUP){int sc=e.key.keysym.scancode;if(sc>=0&&sc<SDL_NUM_SCANCODES)m->release[sc]=1;}\n   int press=(e.type==SDL_KEYDOWN&&!e.key.repeat)||e.type==SDL_JOYBUTTONDOWN||e.type==SDL_CONTROLLERBUTTONDOWN||e.type==SDL_MOUSEBUTTONDOWN;\n   if(press&&shown&&elapsed>=500&&!skipping){skipping=1;fade_start=elapsed;why="input";}\n  }\n  if(quit||elapsed>=duration||(skipping&&elapsed-fade_start>=450))break;\n  Uint8 a=warning116_fade(elapsed,duration);\n  if(skipping){Uint8 b=(Uint8)((450-(elapsed-fade_start))*255/450);if(b<a)a=b;}\n  int w=0,h=0;if(SDL_GetRendererOutputSize(m->renderer,&w,&h)<0){ok=0;break;}if(w<=0||h<=0){SDL_Delay(10);continue;}\n  float scale=fminf(w/1280.f,h/720.f);int ox=(int)((w-1280*scale)/2),oy=(int)((h-720*scale)/2);\n  SDL_SetRenderDrawColor(m->renderer,0,0,0,255);if(SDL_RenderClear(m->renderer)<0){ok=0;break;}\n  SDL_Rect line={ox+(int)(70*scale),oy+(int)(92*scale),(int)(1140*scale),(int)fmaxf(1,3*scale)};\n  SDL_SetRenderDrawColor(m->renderer,36*a/255,116*a/255,232*a/255,255);SDL_RenderFillRect(m->renderer,&line);\n  for(int i=0;i<N;i++){\n   float fs=scale;if(widths[i]>1140)fs*=1140.f/widths[i];\n   SDL_Rect dst={ox+(int)(640*scale-widths[i]*fs/2),oy+(int)(warning116_lines[i].y*scale-heights[i]*fs/2),(int)fmaxf(1,widths[i]*fs),(int)fmaxf(1,heights[i]*fs)};\n   Uint8 opacity=a;if(i==N-1)opacity=(Uint8)(a*(0.72+0.28*cos(elapsed*0.004))/1.0);\n   SDL_SetTextureAlphaMod(textures[i],opacity);if(SDL_RenderCopy(m->renderer,textures[i],NULL,&dst)<0){ok=0;break;}\n  }\n  if(!ok)break;SDL_RenderPresent(m->renderer);shown=1;SDL_Delay(15);\n }\nrestore:\n if(changed_state){SDL_RenderSetLogicalSize(m->renderer,logical_w,logical_h);SDL_RenderSetScale(m->renderer,sx,sy);SDL_RenderSetViewport(m->renderer,&viewport);SDL_RenderSetClipRect(m->renderer,clipped?&clip:NULL);SDL_SetRenderDrawColor(m->renderer,red,green,blue,alpha);SDL_SetRenderDrawBlendMode(m->renderer,blend);}\ncleanup:\n for(int i=0;i<N;i++)if(textures[i])SDL_DestroyTexture(textures[i]);\n if(owned)TTF_Quit();\n fprintf(stderr,"[116A] WARNING_END shown=%d ok=%d reason=%s\\n",shown,ok,ok?why:"render-error");\n if(quit){m->quit=1;m->stop=1;return 1;}\n return 0;\n}\n'
WARNING116_C = '/* 116B: startup card on the existing FMV video-owner thread. No guest memory. */\n\n/* Local bitmap glyphs extracted from the user\'s own GF archive. */\n#define W116_CELL 64\n#define W116_BYTES (128*W116_CELL*W116_CELL*4)\nstatic SDL_Surface *warning116_bitmap_line(const unsigned char *atlas,const unsigned char *gw,int gh,const char *str,SDL_Color color){\n int w=0;for(const unsigned char *p=(const unsigned char*)str;*p;p++){\n  if(*p>=128||!gw[*p])return NULL;\n  w+=gw[*p]+2;\n }\n if(w<=0||w>8192||gh<1||gh>64)return NULL;\n SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,w,gh,32,SDL_PIXELFORMAT_RGBA32);\n if(!s)return NULL;\n if(SDL_LockSurface(s)<0){SDL_FreeSurface(s);return NULL;}\n memset(s->pixels,0,(size_t)s->pitch*gh);\n int x=0;\n for(const unsigned char *p=(const unsigned char*)str;*p;p++){\n  const unsigned char *g=atlas+(size_t)*p*64*64*4;\n  for(int y=0;y<gh;y++)for(int i=0;i<gw[*p];i++){\n   const unsigned char *a=g+(y*64+i)*4;\n   unsigned char *d=(unsigned char*)s->pixels+y*s->pitch+(x+i)*4;\n   d[0]=(unsigned char)(a[0]*color.r/255);d[1]=(unsigned char)(a[1]*color.g/255);d[2]=(unsigned char)(a[2]*color.b/255);d[3]=a[3];\n  }\n  x+=gw[*p]+2;\n }\n SDL_UnlockSurface(s);return s;\n}\n\n\ntypedef struct { const char *text; int y, size, color; } Warning116Line;\nstatic const Warning116Line warning116_lines[]={\n {"WARNING",49,54,1},\n {"THIS IS A COMPLETELY NON-COMMERCIAL FAN RECOMP MADE OUT OF",126,27,0},\n {"NOSTALGIA AND LOVE FOR DONALD DUCK: QUACK ATTACK.",155,27,0},\n {"THIS GAME WAS A HUGE PART OF MY CHILDHOOD. THIS PROJECT IS MY WAY",199,27,0},\n {"OF KEEPING THOSE MEMORIES ALIVE AND A SMALL TRIBUTE TO THE",228,27,0},\n {"TALENTED PEOPLE AT UBISOFT WHO CREATED THE ORIGINAL GAME.",257,27,0},\n {"I AM NOT AFFILIATED WITH, SPONSORED BY, OR ENDORSED BY DISNEY,",301,27,0},\n {"UBISOFT, OR ANY COMPANY CONNECTED TO THE ORIGINAL RELEASE.",330,27,0},\n {"THIS PROJECT IS NOT FOR SALE AND IS ONLY INTENDED TO HELP FANS",363,26,0},\n {"RUN THEIR OWN COPY OF THE GAME ON MODERN HARDWARE.",389,26,0},\n {"AND SERIOUSLY, DISNEY?",426,34,1},\n {"YOU GIVE US TOY STORY RETRO ROUNDUP, BUT WHAT ABOUT",460,26,0},\n {"DONALD DUCK: QUACK ATTACK? HAVE YOU FORGOTTEN ABOUT YOUR OTHER CLASSICS?",487,26,0},\n {"IF THIS GAME EVER GETS AN OFFICIAL RE-RELEASE, I\'LL BE FIRST IN LINE TO BUY IT.",529,26,0},\n {"UNTIL THEN, SOMEONE HAS TO KEEP THE DUCK ALIVE.",570,32,1},\n {"DONALD DUCK, QUACK ATTACK, GOIN\' QUACKERS AND ALL RELATED MATERIALS",619,22,0},\n {"BELONG TO THEIR RESPECTIVE OWNERS.",643,22,0},\n {"PRESS ANY BUTTON TO CONTINUE",686,24,2}\n};\nstatic int warning116_seen;\nstatic int warning116_logo(const char *path){\n const char *name=strrchr(path,\'/\');name=name?name+1:path;\n return !strcasecmp(name,"Ubi400X300.avi")||!strcasecmp(name,"ubi logo.avi");\n}\nstatic Uint8 warning116_fade(Uint32 elapsed,Uint32 duration){\n if(elapsed<450)return (Uint8)(elapsed*255/450);\n if(elapsed>=duration)return 0;\n if(duration-elapsed<450)return (Uint8)((duration-elapsed)*255/450);\n return 255;\n}\nstatic int warning116_show(Movie *m,const char *path){\n if(warning116_seen||!warning116_logo(path))return 0;\n warning116_seen=1;\n const char *enabled=getenv("DONALD_116B_WARNING");if(enabled&&!strcmp(enabled,"0"))return 0;\n const char *fontpath=getenv("DONALD_116B_FONT");\n if(!fontpath||!*fontpath){fprintf(stderr,"[116B] WARNING_SKIPPED no usable font\\n");return 0;}\n unsigned char header[8],gw[128];int gh=0;\n unsigned char *atlas=malloc(W116_BYTES);FILE *fp=fopen(fontpath,"rb");\n int valid=atlas&&fp&&fread(header,1,8,fp)==8&&!memcmp(header,"DGF116B",7)&&header[7]>=1&&header[7]<=64&&fread(gw,1,128,fp)==128&&fread(atlas,1,W116_BYTES,fp)==W116_BYTES&&fgetc(fp)==EOF;\n if(fp)fclose(fp);\n if(valid){gh=header[7];for(int i=0;i<128;i++)if(gw[i]>64)valid=0;}\n if(!valid){free(atlas);fprintf(stderr,"[116B] INVALID_GLYPH_PACK %s\\n",fontpath);return 0;}\n enum{N=sizeof(warning116_lines)/sizeof(warning116_lines[0])};\n SDL_Texture *textures[N];memset(textures,0,sizeof textures);int widths[N],heights[N];\n SDL_Color palette[3]={{255,255,255,255},{255,218,36,255},{36,116,232,255}};\n int ok=1,quit=0,shown=0,changed_state=0;\n const char *why="timeout";\n for(int i=0;i<N;i++){\n  const Warning116Line *line=&warning116_lines[i];\n  SDL_Surface *surface=warning116_bitmap_line(atlas,gw,gh,line->text,palette[line->color]);\n  if(!surface){ok=0;break;}\n  textures[i]=SDL_CreateTextureFromSurface(m->renderer,surface);widths[i]=surface->w;heights[i]=surface->h;SDL_FreeSurface(surface);\n  if(!textures[i]||SDL_SetTextureBlendMode(textures[i],SDL_BLENDMODE_BLEND)<0){ok=0;break;}\n }\n if(!ok){fprintf(stderr,"[116B] WARNING_TEXTURE_FAILED %s\\n",SDL_GetError());goto cleanup;}\n SDL_Rect viewport,clip;int logical_w,logical_h;float sx,sy;Uint8 red,green,blue,alpha;SDL_BlendMode blend;\n SDL_RenderGetViewport(m->renderer,&viewport);SDL_RenderGetClipRect(m->renderer,&clip);SDL_bool clipped=SDL_RenderIsClipEnabled(m->renderer);\n SDL_RenderGetLogicalSize(m->renderer,&logical_w,&logical_h);SDL_RenderGetScale(m->renderer,&sx,&sy);\n SDL_GetRenderDrawColor(m->renderer,&red,&green,&blue,&alpha);SDL_GetRenderDrawBlendMode(m->renderer,&blend);\n changed_state=1;\n if(SDL_RenderSetLogicalSize(m->renderer,0,0)<0||SDL_RenderSetScale(m->renderer,1,1)<0||SDL_RenderSetViewport(m->renderer,NULL)<0||SDL_RenderSetClipRect(m->renderer,NULL)<0){ok=0;goto restore;}\n SDL_SetRenderDrawBlendMode(m->renderer,SDL_BLENDMODE_NONE);\n unsigned duration=20000;const char *seconds=getenv("DONALD_116B_SECONDS");if(seconds){long n=strtol(seconds,NULL,10);if(n>=5&&n<=120)duration=(unsigned)n*1000;}\n Uint32 start=SDL_GetTicks(),fade_start=0;int skipping=0;\n fprintf(stderr,"[116B] WARNING_BEGIN font=%s source=%s duration_ms=%u\\n",fontpath,getenv("DONALD_116B_FONT_SOURCE")?getenv("DONALD_116B_FONT_SOURCE"):"unknown",duration);\n for(;;){\n  Uint32 elapsed=SDL_GetTicks()-start;\n  SDL_Event e;while(SDL_PollEvent(&e)){\n   if(e.type==SDL_QUIT||(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_CLOSE)){quit=1;why="quit";break;}\n   if(e.type==SDL_KEYUP){int sc=e.key.keysym.scancode;if(sc>=0&&sc<SDL_NUM_SCANCODES)m->release[sc]=1;}\n   int press=(e.type==SDL_KEYDOWN&&!e.key.repeat)||e.type==SDL_JOYBUTTONDOWN||e.type==SDL_CONTROLLERBUTTONDOWN||e.type==SDL_MOUSEBUTTONDOWN;\n   if(press&&shown&&elapsed>=500&&!skipping){skipping=1;fade_start=elapsed;why="input";}\n  }\n  if(quit||elapsed>=duration||(skipping&&elapsed-fade_start>=450))break;\n  Uint8 a=warning116_fade(elapsed,duration);\n  if(skipping){Uint8 b=(Uint8)((450-(elapsed-fade_start))*255/450);if(b<a)a=b;}\n  int w=0,h=0;if(SDL_GetRendererOutputSize(m->renderer,&w,&h)<0){ok=0;break;}if(w<=0||h<=0){SDL_Delay(10);continue;}\n  float scale=fminf(w/1280.f,h/720.f);int ox=(int)((w-1280*scale)/2),oy=(int)((h-720*scale)/2);\n  SDL_SetRenderDrawColor(m->renderer,0,0,0,255);if(SDL_RenderClear(m->renderer)<0){ok=0;break;}\n  SDL_Rect line={ox+(int)(70*scale),oy+(int)(92*scale),(int)(1140*scale),(int)fmaxf(1,3*scale)};\n  SDL_SetRenderDrawColor(m->renderer,36*a/255,116*a/255,232*a/255,255);SDL_RenderFillRect(m->renderer,&line);\n  for(int i=0;i<N;i++){\n   float fs=scale*warning116_lines[i].size*0.82f/heights[i];if(widths[i]*fs>1140*scale)fs=1140*scale/widths[i];\n   SDL_Rect dst={ox+(int)(640*scale-widths[i]*fs/2),oy+(int)(warning116_lines[i].y*scale-heights[i]*fs/2),(int)fmaxf(1,widths[i]*fs),(int)fmaxf(1,heights[i]*fs)};\n   Uint8 opacity=a;if(i==N-1)opacity=(Uint8)(a*(0.72+0.28*cos(elapsed*0.004))/1.0);\n   SDL_SetTextureAlphaMod(textures[i],opacity);if(SDL_RenderCopy(m->renderer,textures[i],NULL,&dst)<0){ok=0;break;}\n  }\n  if(!ok)break;SDL_RenderPresent(m->renderer);shown=1;SDL_Delay(15);\n }\nrestore:\n if(changed_state){SDL_RenderSetLogicalSize(m->renderer,logical_w,logical_h);SDL_RenderSetScale(m->renderer,sx,sy);SDL_RenderSetViewport(m->renderer,&viewport);SDL_RenderSetClipRect(m->renderer,clipped?&clip:NULL);SDL_SetRenderDrawColor(m->renderer,red,green,blue,alpha);SDL_SetRenderDrawBlendMode(m->renderer,blend);}\ncleanup:\n for(int i=0;i<N;i++)if(textures[i])SDL_DestroyTexture(textures[i]);\n free(atlas);\n fprintf(stderr,"[116B] WARNING_END shown=%d ok=%d reason=%s\\n",shown,ok,ok?why:"render-error");\n if(quit){m->quit=1;m->stop=1;return 1;}\n return 0;\n}\n'

def patch116_fmv(s):
    if s.count('if(warning116_show(&m,path))')!=1:raise RuntimeError('116B: unexpected warning call site')
    return one(s,WARNING116_OLD,WARNING116_C)


# The source bank and the exact decoded WAV hashes come from report117a.zip.
AUDIO117 = [('ubisoft', 'Bnk_200.bnm', '39e0dfb2b06b9b7738da7e4f67c359b055e39ac62efb88261cabeffdc4aadf28', '3143c6c76c487dfa44775cdf111931f60f47ee2a950ee8bf952cf82d0b903bc5', 2, 520159), ('gameover', 'Bnk_600.bnm', '798a862e972d0b1a7167a559d02ce52ce0fb27ea8f26ccd9de37f9fc8e87cf8b', '2e65ba65df7ef57bc014d6bae4aa51e878f3ee9ac57dc0f548a96cbc789ea37b', 1, 145530)]

def audio117_sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()

def check117_wav(p, row):
    import wave
    scene,bank,banksha,wavsha,channels,frames=row
    if audio117_sha(p)!=wavsha:raise RuntimeError('117B: WAV SHA256 mismatch: '+str(p))
    with wave.open(str(p),'rb') as w:
        if (w.getnchannels(),w.getframerate(),w.getsampwidth(),w.getnframes(),w.getcomptype())!=(channels,22050,2,frames,'NONE'):
            raise RuntimeError('117B: WAV format mismatch: '+str(p))
        if len(w.readframes(frames))!=frames*channels*2:raise RuntimeError('117B: truncated WAV')
    return dict(scene=scene,bank=bank,source_sha256=banksha,wav_sha256=wavsha,channels=channels,samples=frames,sample_rate=22050,seconds=frames/22050)

def prepare117_audio(base,run,args):
    root=run/'fmv117';root.mkdir();report=[]
    for row in AUDIO117:
        scene,bank,banksha,wavsha,channels,frames=row
        src=base/'Original/Data/World/Sound'/bank
        if audio117_sha(src)!=banksha:raise RuntimeError('117B: source bank differs from report117a: '+str(src))
        candidates=[]
        for directory in dict.fromkeys([args.output,Path.home()/'Pobrane']):
            candidates.extend(directory.glob('step117a-*/audio/*_'+Path(bank).stem+'/stream_*.wav'))
        matches=[p for p in candidates if p.is_file() and audio117_sha(p)==wavsha]
        if not matches:raise RuntimeError('117B: verified WAV not found for '+bank+'; keep the extraction folder from 117A or rerun 117A')
        target=root/(scene+'.wav');shutil.copyfile(matches[0],target)
        report.append(check117_wav(target,row));print('[117B] AUDIO_VERIFIED',scene,report[-1]['seconds'],flush=True)
    (root/'manifest.json').write_text(json.dumps(report,indent=2)+'\n', encoding='utf-8')

def patch117_fmv(s):
    if s.count('if(warning116_show(&m,path))')!=1:raise RuntimeError('117B: expected 116B warning hook')
    if 'if(duration>target && duration<target+1.0) target=duration;' not in s:raise RuntimeError('117B: expected FMV audio-tail handling')
    anchor='    audio_prepare(&m,path);'
    return one(s,anchor,r'''    /* Only these two silent AVI assets receive verified sidecar PCM. */
    const char *audio117=path;
    const char *name117=strrchr(path,'/');name117=name117?name117+1:path;
    const char *side117=NULL;
    if(!strcasecmp(name117,"Ubi400X300.avi")||!strcasecmp(name117,"ubi logo.avi"))side117=getenv("DONALD_117B_UBISOFT");
    else if(!strcasecmp(name117,"GameOver.avi"))side117=getenv("DONALD_117B_GAMEOVER");
    if(side117&&side117[0]=='/') {audio117=side117;fprintf(stderr,"[117B] FMV_AUDIO %s -> %s\n",name117,audio117);}
    audio_prepare(&m,audio117);''')

def gameover117c_probe(path):
    d=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_format','-show_streams','-of','json',str(path)]))
    v=[x for x in d['streams'] if x.get('codec_type')=='video']
    if len(v)!=1:raise RuntimeError('117C: expected exactly one video stream: '+str(path))
    t=float(v[0].get('duration') or d['format']['duration'])
    return dict(width=v[0]['width'],height=v[0]['height'],seconds=t,codec=v[0]['codec_name'],audio_streams=sum(x.get('codec_type')=='audio' for x in d['streams']))

def gameover117c_pixels(path):
    return subprocess.check_output(['ffmpeg','-nostdin','-v','error','-i',str(path),'-map','0:v:0','-an','-sn','-dn','-c:v','rawvideo','-pix_fmt','rgb24','-f','hash','-hash','sha256','-'],text=True).strip()

def gameover117c_source(base,explicit=None,inventory=None):
    if explicit:
        p=explicit.expanduser().resolve()
        if not p.is_file():raise RuntimeError('117C: UK video not found: '+str(p))
        return p
    parent=base/'analysis/step114-regions'
    roots=[]
    ptr=parent/'latest114d-pack.txt'
    if ptr.is_file():
        pack=Path(ptr.read_text(encoding='utf-8').strip()).resolve()
        if pack.parent==parent.resolve():roots.append(pack/'regions/uk')
    reports=[inventory] if inventory else sorted(parent.glob('inventory114a.*/report/summary.json'),key=lambda p:p.stat().st_mtime_ns,reverse=True)[:1]
    for report in reports:
        for row in json.loads(report.read_text(encoding='utf-8')):
            if row.get('status')=='DATA_INVENTORIED' and Path(row.get('iso','')).parent.name.casefold()=='uk':
                root=Path(row['extracted']).resolve()
                if root.is_relative_to(parent.resolve()):roots.append(root)
    found={}
    for root in roots:
        if root.is_dir():
            for p in root.rglob('*'):
                if p.is_file() and p.name.casefold()=='gameover.avi':
                    found.setdefault(audio117_sha(p),p)
    if len(found)!=1:
        print('[117C] UK candidates:',*[str(p) for p in found.values()],sep='\n',flush=True)
        raise RuntimeError('117C: expected one unique UK GameOver.avi; use --gameover-uk /path/to/GameOver.avi')
    return next(iter(found.values()))

def prepare117c_video(base,run,args):
    pl=base/'assets/movies/pc/GameOver.avi'
    uk=gameover117c_source(base,args.gameover_uk,args.inventory)
    a,b=gameover117c_probe(pl),gameover117c_probe(uk)
    if (a['width'],a['height'])!=(b['width'],b['height']) or abs(a['seconds']-b['seconds'])>0.5:
        raise RuntimeError(f'117C: regional video timing/dimensions mismatch: PL={a} UK={b}')
    ah,bh=gameover117c_pixels(pl),gameover117c_pixels(uk)
    if ah==bh:raise RuntimeError('117C: UK candidate decodes to identical pixels as current Polish video; find a different AVI')
    root=run/'fmv117/uk';root.mkdir(parents=True)
    dest=root/'GameOver.avi';shutil.copyfile(uk,dest)
    digest=audio117_sha(uk)
    if audio117_sha(dest)!=digest:raise RuntimeError('117C: video copy SHA mismatch')
    meta=dict(source=str(uk),sha256=digest,pl_sha256=audio117_sha(pl),pl=a,uk=b,pl_pixels=ah,uk_pixels=bh,policy='PL keeps original AVI; all other languages use UK candidate; visual confirmation required')
    (root/'manifest.json').write_text(json.dumps(meta,indent=2)+'\n', encoding='utf-8')
    for label,p in [('pl',pl),('uk',dest)]:
        subprocess.run(['ffmpeg','-nostdin','-v','error','-y','-i',str(p),'-vf','fps=1,scale=320:-2,tile=3x2','-frames:v','1','-threads','1',str(root/(label+'-preview.png'))],check=True)
    print('[117C] UK VIDEO VERIFIED',uk,b,flush=True)

def patch117c_fmv(s):
    if s.count('audio_prepare(&m,audio117);')!=1:raise RuntimeError('117C: missing STEP117B audio hook')
    return one(s,'    busy=1; int result=play_on_owner(path,language); busy=0;',r'''    /* Language is already mapped: 0=Polish, 10=English; 1..9 other languages. */
    if(!strcmp(movie,"pc/GameOver.avi") && language!=0) {
        const char *uk117c=getenv("DONALD_117C_GAMEOVER_UK");
        if(uk117c && uk117c[0]=='/' && strlen(uk117c)<sizeof path) {
            memcpy(path,uk117c,strlen(uk117c)+1);
            fprintf(stderr,"[117C] GAMEOVER UK language=%u %s\n",language,path);
        }
    } else if(!strcmp(movie,"pc/GameOver.avi")) {
        fprintf(stderr,"[117C] GAMEOVER PL %s\n",path);
    }
    busy=1; int result=play_on_owner(path,language); busy=0;''')

def patch118f_loc(s):
    # Verified 117C localization source layout; fail closed if it differs.
    s=one(s,'f114_codes[11]={"en","pl","fr","es","it","de","nl","sv","da","no","fi"}', 'f114_codes[12]={"en","pl","fr","es","it","de","nl","sv","da","no","fi","pt"}')
    s=one(s,'f114_ids[11]={0,0,1,2,3,4,9,5,6,7,8}','f114_ids[12]={0,0,1,2,3,4,9,5,6,7,8,0}')
    s=one(s,'f114_ptrs[11][940]','f114_ptrs[12][940]')
    s=one(s,'seen[11][940]','seen[12][940]')
    a=s.index('static int f114_load(void){'); b=s.index('static uint32_t f114_lookup',a)
    block=s[a:b]
    for old,new,count in [('41565','45341',1),('41564','45340',5),('f114_u32(b+12)!=11','f114_u32(b+12)!=12',1),('i<11','i<12',3),('BANK_READY languages=11','BANK_READY languages=12',1)]:
        if block.count(old)!=count:raise RuntimeError('118F loader anchor mismatch '+old+' '+str(block.count(old)))
        block=block.replace(old,new)
    s=s[:a]+block+s[b:]
    s=one(s,'return choice==1?1:choice>=6?2:0;','return choice==11?0:choice==1?1:choice>=6?2:0;')
    # PT boot experiment: leave current graph and glyph fixed, never switch language live.
    a=s.index('static uint32_t loc103l7_selection(uint32_t requested){'); b=s.index('static void loc103l6_text',a)
    block=s[a:b];block=one(block,' if(!f114_load())return requested;', ' if(!f114_load())return requested;\n if(f114_active==11){fprintf(stderr,"[118F] PT_BOOT_LOCK requested=%u\\n",requested);return f114_ids[11];}')
    s=s[:a]+block+s[b:]
    return s

def patch118f_menu(s):
    # Temporary English host-side display/controller labels, not Polish engine ID 0.
    a=s.index('static unsigned r108_language(void) {'); b=s.index('\n}',a)+2
    block=s[a:b];block=one(block,'    if(choice>=0 && choice<11) return map[choice];','    if(choice==11)return 10;\n    if(choice>=0 && choice<11) return map[choice];')
    block=one(block,'    const char *boot=getenv("DONALD_114F_LANGUAGE");','    const char *boot=getenv("DONALD_114F_LANGUAGE");\n    if(boot&&!strcmp(boot,"pt"))return 10;')
    return s[:a]+block+s[b:]

def patch118f_fmv(s):
    # English fallback until the user identifies PT dialogue. ID 10 prevents PL subtitles.
    a='    if(choice>=0 && choice<11) language=ids[choice];'
    return one(s,a,'    const char *ptboot=getenv("DONALD_114F_LANGUAGE");\n    if(choice==11 || (choice<0 && ptboot && !strcmp(ptboot,"pt"))) language=10;\n    else if(choice>=0 && choice<11) language=ids[choice];')

def bank118f(base):
    parent=(base/'analysis/step118-regions').resolve()
    work=parent/'bank118e.8elq8klv';bank=work/'localization118e.bin'
    if audio117_sha(bank)!='60cb5c98b811c9f525d823e7ce9e7a8ca7afaa4b009cb91682b484fffd1df1d5':raise RuntimeError('118E bank SHA mismatch')
    data=bank.read_bytes()
    if struct.unpack_from('<8s5I',data)!=(b'D114TXT1',1,12,730,210,45340):raise RuntimeError('118E bank header mismatch')
    return bank


def patch118h_loc(s):
    s=one(s,'{"Suomi","","","",""}',r'{"Suomi","Portugu\352s","","",""}')
    s=one(s,'static unsigned j114_base;', 'static unsigned j114_base;\nstatic unsigned j118_row;')
    s=one(s,'static void r114_page(int p){','static void r114_page(int p){\n if(p==2)j118_row=0;')
    s=one(s,'fprintf(stderr,"[115D] SUOMI_VERTICAL_BLOCK context=%s\\n",j114_style?"pause":"main");return 1;', 'j118_row^=1;\n  fprintf(stderr,"[118H] PAGE3_ROW=%u context=%s\\n",j118_row,j114_style?"pause":"main");return 1;')
    a=s.index('int region115d_draw_single(void){');b=s.index('static int loc103l7_key',a)
    s=s[:a]+r'''int region115d_draw_single(void){
 if(loc103l7_current_page()!=2)return 0;
 unsigned char alpha=0;
 for(unsigned i=0;i<5;i++){unsigned char a=MEM8(loc103l7_slot(j114_base+i)+0x10);if(a>alpha)alpha=a;}
 if(!alpha)return 0;
 unsigned char old10[5],old13[5],old18[5];
 for(unsigned i=0;i<5;i++){
  uint32_t row=loc103l7_slot(j114_base+i);
  old10[i]=MEM8(row+0x10);old13[i]=MEM8(row+0x13);old18[i]=MEM8(row+0x18);
  MEM8(row+0x10)=i<2?alpha:0;
  MEM8(row+0x13)=(old13[i]&~0x10)|(i==j118_row?0x10:0);
  MEM8(row+0x18)=i==j118_row?3:0;
 }
 native113d_original_text();
 for(unsigned i=0;i<5;i++){
  uint32_t row=loc103l7_slot(j114_base+i);
  MEM8(row+0x10)=old10[i];MEM8(row+0x13)=old13[i];MEM8(row+0x18)=old18[i];
 }
 return 1;
}
'''+s[b:]
    s=one(s,' if(f114_active==11){fprintf(stderr,"[118F] PT_BOOT_LOCK requested=%u\\n",requested);return f114_ids[11];}\n','')
    s=one(s,'unsigned choice=p==2?10u:5u*(unsigned)p+requested%5u;','unsigned choice=p==2?10u+j118_row:5u*(unsigned)p+requested%5u;')
    s=one(s,'if(choice>=11){fprintf(stderr,"[114J] EMPTY_SLOT ignored','if(choice>=12){fprintf(stderr,"[114J] EMPTY_SLOT ignored')
    s=one(s,'return choice==11?0:choice==1?1:choice>=6?2:0;','return choice==11?3:choice==1?1:choice>=6?2:0;')
    s=one(s,'return c&&!strcmp(c,"pl")?1:c&&!strcmp(c,"nordic")?2:0;','return c&&!strcmp(c,"pt")?3:c&&!strcmp(c,"pl")?1:c&&!strcmp(c,"nordic")?2:0;')
    s=one(s,'if(current!=1&&desired!=1){','if((current==0||current==2)&&(desired==0||desired==2)){')
    return s

def patch118h_path(s):
    s=one(s,'int requested=id;', 'int requested=id;\n if(id==3 && !(archive&&!strcasecmp(sub,"Textures.cnt")))id=0;')
    s=one(s,'const char *clock=getenv("DONALD_115D_CLOCK_CNT");','const char *clock=getenv(id==3?"DONALD_118H_PT_CNT":"DONALD_115D_CLOCK_CNT");')
    s=one(s,'fprintf(stderr,"[115D] CLOCK_CNT region=%d path=%s\\n",id,clock);return 1;', 'fprintf(stderr,"[118H] TEXTURE_CNT region=%d path=%s\\n",id,clock);return 1;')
    s=one(s,'static const char *const regions[]={"uk","pl","nordic"};if(id<0||id>2)return -1;', '/* PT archive must not silently fall back to an umlaut. */\n if(id==3){out[0]=0;fprintf(stderr,"[118H] PT_CNT_MISSING\\n");return 0;}\n static const char *const regions[]={"uk","pl","nordic","pt"};if(id<0||id>2)return -1;')
    return s

def patch118k_path(s):
    return one(s, 'int requested=id;', r'''int requested=id;
 /* Only the audited named WAVs, never bank indices or level metadata. */
 if(id==3 && sound && !strncasecmp(sub,"World/Sound/english/",20)){
  const char *voice=getenv("DONALD_118K_VOICES");
  const char *name=sub+20;
  if(voice&&voice[0]=='/'&&*name&&!strchr(name,'/')&&!strchr(name,'\\')){
   char v[4096];int k=snprintf(v,sizeof v,"%s",voice);
   if(k>=0&&(size_t)k<sizeof v&&join_component(v,sizeof v,NULL,name,strlen(name))){
    struct stat st;if(strlen(v)<n&&stat(v,&st)==0&&S_ISREG(st.st_mode)){
     snprintf(out,n,"%s",v);fprintf(stderr,"[118K] PT_VOICE %s\n",v);return 1;
    }
   }
  }
 }
''')

PT118K_VOICES = {'World/Sound/english/boyhey.wav': '97ab61147a6b61a9742247e58da4fa7786c741bafacc58efd1f7d7de0a35e098', 'World/Sound/english/boymef.wav': '473da45dd04428f3752d2f80d8d89289d42aa90ebe7e9e3424cfb78ba465423b', 'World/Sound/english/boywhat2.wav': '870270ddee4365c32c44d9845043bab7bd6ad91f0a226fc159496c1ea7c3949d', 'World/Sound/english/gg_lab02.wav': '38a5141b59712f9c124191f59d1c78f24eb1ae3a99b3659c4627666202ca3d34', 'World/Sound/english/gg_lab03.wav': 'edd9339eb8fef90bb73b45e0b124e27b9c4b122b1306f0d75d9b363b6e489905', 'World/Sound/english/gg_lab04.wav': '4d17087462326f266f8824cfd163a6f42841071e15d8f77f97cb1bb0a1e68a87', 'World/Sound/english/gg_lab05.wav': '6b899c4839a2b9ad7cb563ed52a19dcc6bf8a9e6b1db41a8cf62038fa3e1744c', 'World/Sound/english/gg_lab07.wav': 'e1d0247e227868cc24c1f6f5b29c6e5422e1371a019fe2b248c600b95779bb98', 'World/Sound/english/gg_lab08.wav': 'f2b6df0869d958e7dadb060e978a803379dc7bfe01063c57303f7b42ce1acddf', 'World/Sound/english/gg_lab09.wav': 'c72d6e88d11b2e444b123b13d366ee5ae5d395437a2065382f136a5546a4a863', 'World/Sound/english/gs_atk01.wav': '5c6805010888c0497acd98eba4a7814cc7f1c28cf5581ee6ded23324884040b1', 'World/Sound/english/gs_atk02.wav': 'cc2ec520c521a360019cd0957a7b62642513be74c44e510c58f652944bcb3238', 'World/Sound/english/gs_atk03.wav': '5840c1c35b29b889d1a765b1221952668393d2c8071c4331dc7c01ed5a604c42', 'World/Sound/english/gs_atk04.wav': 'e6f648e180636a4d90f7a757acc2dce43192b015efc7264420d234841363d579', 'World/Sound/english/Md_bo01.wav': '495f0b0f4233a8cb3848226648799201d1ff17175961b258cddca547f241ee3d', 'World/Sound/english/Md_bo02.wav': '52164c41e1f9e93b9a9b00d94f74613a45fa78aa35705db2d8717c7e496085b2', 'World/Sound/english/Mk_bo01.wav': '9104844ba1ed7215df1110e35bf0f12922c654a9ecfae3337a5ada75e74649f9', 'World/Sound/english/Mk_bo02.wav': '68b929680a93ecdeb89028d06fd024f6b88db8f6ef529c341e0f8fc6f3d145e7', 'World/Sound/english/nw_swp01.wav': '65e686ab89e03d940c7c5022014c7e927c65a081a7e23f300828c579f3d1214b', 'World/Sound/english/nw_swp02.wav': 'b561b794e1623616f93de2b0b838a8c4a6c8de23d5c1f76a7cb06f51f72e7e52', 'World/Sound/english/nw_swp03.wav': '67082b6205be44dc18831115be8795538e93670251fc434521eb28fb1e7443e7', 'World/Sound/english/nw_swp04.wav': '36dbf95d177fcdbe09f81a6c4088bcbe8a9b5f4f820ed2db1c74ff0ac555f8ba', 'World/Sound/english/nw_swp05.wav': '1dd0fc123722e05905d45618ce3ee93ff947e69b8b808f03d5055e9cc8d15f03', 'World/Sound/english/nw_swp06.wav': 'a398cb084ef0751ee427d10fdcab495e2afc7d814d8029c4046b412a2188268f'}

def prepare118k_voices(base,out):
    src=base/'analysis/step118-regions/audit118a.vlx_95er/brasil/Data'
    dest=out/'pt118k-voices';dest.mkdir()
    for name,sha in PT118K_VOICES.items():
        p=src/name
        if not p.is_file() or audio117_sha(p)!=sha:raise RuntimeError('118K voice SHA mismatch: '+name)
        shutil.copy2(p,dest/p.name)
        if audio117_sha(dest/p.name)!=sha:raise RuntimeError('118K copy verification failed')
    print('[118K] VERIFIED named WAVs',len(PT118K_VOICES),flush=True)
    (out/'voices118k.json').write_text(json.dumps(PT118K_VOICES,indent=2)+'\n', encoding='utf-8')
    return dest


RU118S_GLYPHS = {'a_common/alphabet/l_accaa_aaa.gf': ('f3baf0367b6940278b2897eb544ac5d47ea6db186130635a9ba4c090b53feadd', '6ade744ef340fe4a0a7fca0cb3ea78c4b6243b8ce750eeb6f8320f0cfc329ff6'), 'a_common/alphabet/l_accae_aaa.gf': ('7f6f82f021922f6e5c8505218549d07e0162a8e17aee8a642dacc5bcdb7eaba2', '8ea99b8dbcedd6ea275dca7817b19a7baa5be313d840879e651cbfe8f04b5e17'), 'a_common/alphabet/l_accai_aaa.gf': ('af0caed547c7be51a2d38d1bc12d9b6dca811a6cda6982ccdc31cdc9c92aef42', '444b1dbd241198c3b215f586d1cee7df5a43b848b7eafdc97a822b5506da14de'), 'a_common/alphabet/l_accao_aaa.gf': ('6b5dbc4e2e0b93f212df4ec02b2f1c088ac06d0803be5c1cfd0e952788024e45', '3b35021f038606d84fb1e990a570693aaa08d7748f751217eed1b42fa211c905'), 'a_common/alphabet/l_accga_aaa.gf': ('2c7b11c5a65eb116ed52325f5391cf0e06d7b0b06c2a372efbbef54882296414', '38ed077603af7cd8968c1b46b1d103601d55c8c78eec493f5f751442248ea82c'), 'a_common/alphabet/l_accge_aaa.gf': ('11a5617b94021ca49edcfb163d0f6b97b6c926dff6505a16d4b4ec7f48803685', 'c4b8bb09a879fbd55e6c2c7d5ceab4957b40a45d880b4679489ee0c1fc755b95'), 'a_common/alphabet/l_accgi_aaa.gf': ('7ed2feee217d8359c3ac95f8ce05acd9f1890149245c96b7e35201380a18da8b', 'd2a7fd11f169373983f7eea4dc87df96ff0876d79fa3c6c5001c2e64e9c95f17'), 'a_common/alphabet/l_accgo_aaa.gf': ('a7c288820168d2e5486c3a4984f3deaef0e05ec18e30c32428e196ae543fe94a', '4ec73a0d2e14cf785cfa2cb04acfb427e4bb8c24ff872eeda4e413755eec1033'), 'a_common/alphabet/l_tilden_aaa.gf': ('0f3bd3483805487e419067e0ac25c5a717ce177b194bf0e4dbe64e848144d7f6', 'cb07ae5276755379f664f2829937958d1d7022889dbbbf512eb4fa68e3792501'), 'a_common/alphabet/l_tildeo_aaa.gf': ('4dfb716431cfaaeeae27cd4efa98856f50b42af03cb6811c3a414f46bb9429ec', '310dbc9bcf15a591683486a087ebd2b6cb27558350ef14d6d5074e54e3c73408'), 'a_common/alphabet/l_tremaa_aaa.gf': ('9a1ff031bd4f4c9e5974a606a7d0c0e46795a9a80da2c9019dc838aed79ef4ec', '11552668399622ffbb3669c4992c4317e25c2f3d01f304f1db4ec56dd5b6336b'), 'a_common/alphabet/l_tremao_aaa.gf': ('f919820ae770f08ea4e2791a905d8c04370552b98284ab0065439194d5e18c99', 'f845fcd8df6f9349e34802a699778f832f5225e35fc5f0ae305e5a18bebc7c32'), 'a_common/alphabet/m_c_cd_aaa.gf': ('c51206ad5607fe605c9e58b0a117f0a983ca4ee838725551ecff83f7bd49974c', '378ff0e9daa230a60025839895bf00e41296f91d71990100b9da232c986258bf'), 'a_common/alphabet/m_e_chap_aaa.gf': ('13802ec3db82cb5fc97491dfe6de04c91e7be4c3d44af6a21965fa48067186dc', 'f976a23622c6547fec4bcd3a5b9d7b1ac29b490c127f9be4c873804c7ff12232'), 'a_common/alphabet/pcm_a_chap_aaa.gf': ('78b6d8a459e34c4810a21e9cebec013c4fc6eb2149afa73187897937ac7dfff8', '058cf44d92668454cd39c813b8a1cc78bf291a9d15e2be60ff9dc7cdeec50340'), 'a_common/alphabet/pcm_a_rd_aaa.gf': ('a24f9e7f6ad31fed7bb3e59608da7649c473be3b1323e0369da19fab167bbe71', '57e6af050b50cefda0593b861596617fa63430769e99179f2be4ee7210a747be'), 'a_common/alphabet/pcm_ae_aaa.gf': ('d69c5c1af5ab15f7c175272911c4c7b9b0e950a0c188b186a3b79a3333f81bbf', 'bb802788a317665f60e5a7e776812b23fd08a59e87b65c94662020c4bbff3175'), 'a_common/alphabet/pcm_i_chap_aaa.gf': ('c0c702d76cad2977ea6fddf03bb295d5f8ef0368bd132ae402e417f78227390c', 'ebb32a64972d64badb7dfd68fe0ee295983ef045d6246e51848c38756550246a'), 'a_common/alphabet/pcm_i_trem_aaa.gf': ('f2850952ccedb9bfc22923807de692b8f770b6e6b311fa3488449d543fb9a91a', '75b6564dcfa7b1246383ad8b36f531b3c4c03bdf61da6945f3dda0305cf6e37e'), 'a_common/alphabet/pcm_o_chap_aaa.gf': ('6c3b96e75b813dace95e55daebad33f1ec8fd7a5b36e95d8cfaf544bfa1f3817', '193bb03b0b0da26fc14f807cfd756db646f31701eb5b5257362a9d462bbedcbe')}
RU118S_VOICES = {'Data/World/Sound/english/gg_lab02.wav': '45e04e0f6b838a9c2dd6c6c938643e26bca4719bb91c73afccac0d4ebb52e940', 'Data/World/Sound/english/gg_lab03.wav': '09918805ff32e5a9b4ae9d5ed7fa4f7a1e2053efc4529820b4f2b1806fb0eab3', 'Data/World/Sound/english/gg_lab04.wav': '173df93cf020a2301c71f31d9008a64d7a32eed53f3acd9a6922d580ab32bea0', 'Data/World/Sound/english/gg_lab05.wav': 'c8760bbd8ca067f8c359d78bac6d85e77994f733e32fbead64e04ae713c31e6d', 'Data/World/Sound/english/gg_lab07.wav': '8b469b6c2beaa1376a870a2b931e143f5b7033fec6e04fd15dd468cb81909b60', 'Data/World/Sound/english/gg_lab08.wav': '7cd098ec9c3bee5b65e51825849bb5ddbe988cd29f637b6546c3501dfd3740d5', 'Data/World/Sound/english/gg_lab09.wav': '8b35248582a714093b9a1ace64792832ae6737496ab5aea9b6afaed79b0346ba'}
RU118S_MOVIES = [{'file': 'intro_tagged.mkv', 'source_sha256': '7338d1ab7a48ebb31f5113a3a4439e0286a88fc12727d97c3d26871fa388dd4d', 'sha256': 'f6ac7a3ac5c124aeb7571cf220a56d1d2b6770e3dce5836eafbc79dc1041fc6a', 'video_payload': 'SHA256=aca5562afa541b8dde7aca80228a03e6b8a8e97d895d970fe02a5ec12c46d728', 'audio_tracks': 12, 'unchanged_original_tracks': 11, 'tags': ['eng', 'fra', 'spa', 'ita', 'deu', 'nld', 'swe', 'dan', 'nor', 'fin', 'por', 'rus'], 'ru_seconds': 130.62997732426305, 'delta_vs_english': 0.0, 'ru_native_pcm_sha256': 'fdc716462e9013a606dd3647a027a5475c63df6d95e152f1d4b93ba315c67489', 'ru_stream_index': 12, 'whisper_language': 'ru', 'whisper_confidence': 0.9961}, {'file': 'ending_tagged.mkv', 'source_sha256': 'cf532b8fd237158be3df5dd99c3f64eeaa29c583ecf23471e2dbdee7d7f876ae', 'sha256': '365d56ee2742573279fc8b068f14bbff76a95e75e3d6a094a6087fb95bf424d1', 'video_payload': 'SHA256=4d704b1e5b87b16737b258407985c3a744cccc507653212911b2746e05284893', 'audio_tracks': 12, 'unchanged_original_tracks': 11, 'tags': ['eng', 'fra', 'spa', 'ita', 'deu', 'nld', 'swe', 'dan', 'nor', 'fin', 'por', 'rus'], 'ru_seconds': 136.43496598639456, 'delta_vs_english': 0.0, 'ru_native_pcm_sha256': 'a21636756981c3cbc5d1c8047c2a22205308debf723084fee0d894eec5b3f9e4', 'ru_stream_index': 12, 'whisper_language': 'ru', 'whisper_confidence': 0.9969432950019836}]

def bank118s(base):
    p=base/'analysis/step118-regions/audit118p.lozm9p_3/localization118p.bin'
    if audio117_sha(p)!='e23153ec057df19cae6cb2c3425a47023cb43cf62274baab095236c20c1950d1':raise RuntimeError('118S text bank SHA mismatch')
    data=p.read_bytes()
    if struct.unpack_from('<8s5I',data)!=(b'D114TXT1',1,13,730,210,49116):raise RuntimeError('118S bank header mismatch')
    return p

def patch118s_loc(s):
    for a,b in [('f114_codes[12]={"en","pl","fr","es","it","de","nl","sv","da","no","fi","pt"}', 'f114_codes[13]={"en","pl","fr","es","it","de","nl","sv","da","no","fi","pt","ru"}'),('f114_ids[12]={0,0,1,2,3,4,9,5,6,7,8,0}','f114_ids[13]={0,0,1,2,3,4,9,5,6,7,8,0,0}'),('f114_ptrs[12][940]','f114_ptrs[13][940]'),('seen[12][940]','seen[13][940]')]:s=one(s,a,b)
    a=s.index('static int f114_load(void){');b=s.index('static uint32_t f114_lookup',a);block=s[a:b]
    for x,y,n in [('45341','49117',1),('45340','49116',5),('f114_u32(b+12)!=12','f114_u32(b+12)!=13',1),('i<12','i<13',3),('BANK_READY languages=12','BANK_READY languages=13',1)]:
        if block.count(x)!=n:raise RuntimeError('118S loader anchor '+x)
        block=block.replace(x,y)
    s=s[:a]+block+s[b:]
    a=s.index('static uint32_t loc103l7_selection(uint32_t requested){');b=s.index('static void loc103l6_text',a)
    block=one(s[a:b],' if(!f114_load())return requested;',r' if(!f114_load())return requested;'+ '\n'+r' if(f114_active==12){fprintf(stderr,"[118S] RU_BOOT_LOCK requested=%u\n",requested);return f114_ids[12];}')
    s=s[:a]+block+s[b:]
    s=one(s,'return choice==11?3:choice==1?1:choice>=6?2:0;','return choice==12?4:choice==11?3:choice==1?1:choice>=6?2:0;')
    s=one(s,'return c&&!strcmp(c,"pt")?3:', 'return c&&!strcmp(c,"ru")?4:c&&!strcmp(c,"pt")?3:')
    return s

def patch118s_menu(s):
    s=one(s,'if(choice==11)return 10;','if(choice==11||choice==12)return 10;')
    return one(s,'if(boot&&!strcmp(boot,"pt"))return 10;','if(boot&&(!strcmp(boot,"pt")||!strcmp(boot,"ru")))return 10;')

def patch118s_fmv(s):
    s=one(s,'return id==11 ? "por" : id<10 ? tags[id] : "eng";','return id==12 ? "rus" : id==11 ? "por" : id<10 ? tags[id] : "eng";')
    return one(s,'if(choice==11 || (choice<0 && ptboot && !strcmp(ptboot,"pt"))) language=11;','if(choice==12 || (choice<0 && ptboot && !strcmp(ptboot,"ru"))) language=12;\n    else if(choice==11 || (choice<0 && ptboot && !strcmp(ptboot,"pt"))) language=11;')

def patch118s_path(s):
    # The 118K voice override remains untouched. RU only selects verified named WAVs.
    s=one(s,' if(id==3 && !(archive&&!strcasecmp(sub,"Textures.cnt")))id=0;',r''' if(id==4 && sound && !strncasecmp(sub,"World/Sound/english/",20)){
  const char *voice=getenv("DONALD_118S_RU_VOICES");const char *name=sub+20;
  if(voice&&voice[0]=='/'&&*name&&!strchr(name,'/')&&!strchr(name,'\\')){
   char v[4096];int k=snprintf(v,sizeof v,"%s",voice);
   if(k>=0&&(size_t)k<sizeof v&&join_component(v,sizeof v,NULL,name,strlen(name))){
    struct stat st;if(strlen(v)<n&&stat(v,&st)==0&&S_ISREG(st.st_mode)){
     snprintf(out,n,"%s",v);fprintf(stderr,"[118S] RU_VOICE %s\n",v);return 1;
    }
   }
  }
 }
 if((id==3||id==4) && !(archive&&!strcasecmp(sub,"Textures.cnt")))id=0;''')
    s=one(s,'getenv(id==3?"DONALD_118H_PT_CNT":"DONALD_115D_CLOCK_CNT")','getenv(id==4?"DONALD_118S_RU_CNT":id==3?"DONALD_118H_PT_CNT":"DONALD_115D_CLOCK_CNT")')
    s=one(s,'if(id==3){out[0]=0;', 'if(id==3||id==4){out[0]=0;')
    return one(s,'{"uk","pl","nordic","pt"}', '{"uk","pl","nordic","pt","ru"}')

def verify118s_movies(out):
    for r in RU118S_MOVIES:
        if audio117_sha(out/r['file'])!=r['sha256']:raise RuntimeError('118S movie SHA mismatch '+r['file'])
    return out

def ru118s_root(base):return base/'analysis/step118-regions/audit118n.fi726ofx/payload'

def patch118s_glyphs(uk,ru,expected=RU118S_GLYPHS):
    ui,ri=cnt_index(uk),cnt_index(ru);result=bytearray(uk)
    for k,(old_sha,new_sha) in expected.items():
        a,b=ui[k],ri[k]
        if hashlib.sha256(cnt_payload(uk,a)).hexdigest()!=old_sha or hashlib.sha256(cnt_payload(ru,b)).hexdigest()!=new_sha:raise RuntimeError('118S glyph SHA mismatch '+k)
        offset=len(result);result.extend(ru[b[3]:b[3]+b[4]])
        struct.pack_into('<4sIII',result,a[0],b[1],b[2],offset,b[4])
    idx=cnt_index(result)
    if idx.keys()!=ui.keys():raise RuntimeError('118S directory changed')
    check=bytearray(result[:len(uk)])
    for k in expected:
        a=ui[k];check[a[0]:a[0]+16]=uk[a[0]:a[0]+16]
        if hashlib.sha256(cnt_payload(result,idx[k])).hexdigest()!=expected[k][1]:raise RuntimeError('118S output glyph mismatch '+k)
    if check!=uk or any(idx[k]!=ui[k] for k in ui if k not in expected):raise RuntimeError('118S unrelated bytes changed')
    return bytes(result)

RU118U_VOICES = {'boyhey.wav': ('da0e6491705c01ba1cfe8fc0a46f93b4b6c2d4c4d10848eeb8dd88568ea9059e', 22050, 81050), 'boymef.wav': ('f6c4b2117c4646170a2ff17892ff1f34fa2dbb42eff6008af7e1a849a8f57968', 22050, 128240), 'boywhat2.wav': ('b64fc4c6a4226cf78e65f0301ffb0ea5dec6d3c8380882a300833d571b6aca98', 22050, 145414), 'gg_lab02.wav': ('45e04e0f6b838a9c2dd6c6c938643e26bca4719bb91c73afccac0d4ebb52e940', 22050, 587044), 'gg_lab03.wav': ('09918805ff32e5a9b4ae9d5ed7fa4f7a1e2053efc4529820b4f2b1806fb0eab3', 22050, 288264), 'gg_lab04.wav': ('173df93cf020a2301c71f31d9008a64d7a32eed53f3acd9a6922d580ab32bea0', 22050, 352704), 'gg_lab05.wav': ('c8760bbd8ca067f8c359d78bac6d85e77994f733e32fbead64e04ae713c31e6d', 22050, 468196), 'gg_lab07.wav': ('8b469b6c2beaa1376a870a2b931e143f5b7033fec6e04fd15dd468cb81909b60', 22050, 353664), 'gg_lab08.wav': ('7cd098ec9c3bee5b65e51825849bb5ddbe988cd29f637b6546c3501dfd3740d5', 22050, 170408), 'gg_lab09.wav': ('8b35248582a714093b9a1ace64792832ae6737496ab5aea9b6afaed79b0346ba', 22050, 211578), 'gs_atk01.wav': ('322de7f5ef458defb63e71d179bd84314f2174dac956960f87f462ee02f042f0', 22050, 1211534), 'gs_atk02.wav': ('966b2bb3aeaf5ba0f916f676d4f83ffce6433411be119be3344a18e2d493380c', 22050, 153832), 'gs_atk03.wav': ('fdae29dc1e5992df9060bb46b3e56c315bf81ef7940f6b06f316f5f5e06fc3f5', 22050, 317776), 'gs_atk04.wav': ('00f4d78fd1680fda3760b30374aea0c8784eac2c8a82886b03dc2958c80c6719', 22050, 268306), 'md_bo01.wav': ('f26009ffa6f091513e6a4e9312e9e00ab9620def5cf02283108098e390563508', 22050, 263896), 'md_bo02.wav': ('62ca4c6340707ecbdd5872be72c6eddb70041e208d3855977634ab150cdaf8f2', 22050, 253424), 'mk_bo01.wav': ('de0f0b90e00745864edf37d0e0b66266e9d9144bfd57b9321313bd70ad32d448', 22050, 667462), 'mk_bo02.wav': ('66fed803a16d7dc6301f47ea53595baf0a0d885f3c87409ec4ed165734ed9244', 22050, 138120), 'nw_swp02.wav': ('2870a58b728da767e8ce07263311bda75d13e6d84a22de428cc846a22432fd47', 22050, 1303696), 'nw_swp03.wav': ('7d66aa8b5c4e30ecb7f06e5f35924fadecbe02662f42a28e557a1ab99bacd952', 22050, 305578), 'nw_swp04.wav': ('4bdb2d52ebea330fe3b8c287f033b20a6cceb0b501e6d7f1d1da0c5ff7d30731', 22050, 446246), 'nw_swp05.wav': ('45452f1b5aebddc06149bfc9474b449b06176a4ad50bf52f2279a4c114b6ddaa', 22050, 170606), 'nw_swp06.wav': ('12af4acc37aec544c330e4ba878909946ebe37b5825c18458815ffb428bd78fd', 22050, 233712)}

def wav118u_info(path):
    with wave.open(str(path),'rb') as w:
        if w.getcomptype()!='NONE' or w.getnchannels()!=1 or w.getsampwidth()!=2:
            raise RuntimeError('Not mono PCM16: '+str(path))
        rate=w.getframerate(); frames=w.getnframes(); raw=w.readframes(frames)
        if len(raw)!=frames*2:raise RuntimeError('Truncated PCM '+str(path))
    return rate,frames

def convert118u_voice(src,dst,expected):
    sha,rate,byte_count=expected
    if audio117_sha(src)!=sha:raise RuntimeError('RU source SHA mismatch: '+str(src))
    sr,n=wav118u_info(src)
    if sr!=rate or n*2!=byte_count or sr!=22050:raise RuntimeError('Unexpected RU input format: '+str(src))
    subprocess.run(['ffmpeg','-nostdin','-v','error','-y','-i',str(src),'-map','0:a:0','-map_metadata','-1','-ac','1','-ar','11025','-c:a','pcm_s16le',str(dst)],check=True)
    dr,m=wav118u_info(dst)
    if dr!=11025 or abs(m*2-n)>2:raise RuntimeError('Resampling changed duration: '+str(src))
    return dict(source_sha256=sha,output_sha256=audio117_sha(dst),source_rate=sr,output_rate=dr,source_frames=n,output_frames=m,source_seconds=n/sr,output_seconds=m/dr)

def prepare118s_ru(base,clock,out):
    if not clock:raise RuntimeError('118U needs verified clock archive')
    root=ru118s_root(base);src=root/'Data/Textures.cnt'
    if audio117_sha(src)!='200d8abb9550c2c12b76a3d028041709ab8b48f943d3db44ea0d18ff5d2f39a9':raise RuntimeError('Fargus CNT SHA mismatch')
    dest=out/'Textures118s-ru.cnt';dest.write_bytes(patch118s_glyphs(clock.read_bytes(),src.read_bytes()))
    voice=out/'ru118s-voices';voice.mkdir()
    directory=root/'Data/World/Sound/english'
    sources={}
    for p in directory.iterdir():
        if p.is_file():
            key=p.name.casefold()
            if key in sources:raise RuntimeError('Voice case collision '+key)
            sources[key]=p
    converted={}
    for name,expected in RU118U_VOICES.items():
        p=sources[name.casefold()]
        # Preserve exact source spelling for the existing case-insensitive path resolver.
        converted[name]=convert118u_voice(p,voice/p.name,expected)
        print('[118U] NORMALIZED',name,'22050 -> 11025 Hz',flush=True)
    (out/'ru118s.json').write_text(json.dumps(dict(glyphs=RU118S_GLYPHS,voices=converted,archive_sha256=audio117_sha(dest),live_switch=True,live_switch_validation='runtime_pending'),indent=2)+'\n', encoding='utf-8')
    print('[118U] RU_READY',len(converted),'normalized WAVs',flush=True)
    return dest,voice

def install(base,args):
    stage=(base/'analysis/step106-opengl').resolve()
    old=Path((stage/'latest118k.txt').read_text(encoding='utf-8').strip()).resolve()
    if old.parent!=stage or not old.name.startswith('integration118k.'):
        raise RuntimeError('Expected installed STEP118K checkpoint')
    bank118s(base)
    required=('build.sh','run.sh','menu115d.c','screen114f.c','controls113c.inc','display108_config.h','localization114f.c','path114g.c','fmv114g.c')
    for n in required:
        if not (old/n).is_file():raise RuntimeError('118F missing '+n)
    verify118g_movies(old)
    patches={n:fn((old/n).read_text(encoding='utf-8')) for n,fn in [('path114g.c',patch118s_path),('localization114f.c',patch118s_loc),('menu115d.c',patch118s_menu),('fmv114g.c',patch118s_fmv)]}
    run=Path(tempfile.mkdtemp(prefix='integration118s.',dir=stage))
    for n in ('overlay','compat_c','fmv117','fmv118g'):shutil.copytree(old/n,run/n,symlinks=False)
    staged=base/'analysis/step118-regions/audit118r.tjyre77j/fmv118r'
    verify118s_movies(staged);shutil.copytree(staged,run/'fmv118r');verify118s_movies(run/'fmv118r')
    for n in required:
        if n in patches:(run/n).write_text(patches[n], encoding='utf-8')
        else:shutil.copy2(old/n,run/n)
    for n in ('build.sh','run.sh'):
        t=(old/n).read_text(encoding='utf-8').replace(str(old)+'/',str(run)+'/');(run/n).unlink();(run/n).write_text(t, encoding='utf-8');subprocess.run(['bash','-n',str(run/n)],check=True)
    build=(run/'build.sh').read_text(encoding='utf-8')
    for n in ('localization114f.o','menu115d.o','fmv114g.c','screen114f.c','path114g.c'):
        if str(run/n) not in build:raise RuntimeError('118F: unexpected build dependency '+n)
    flags=shlex.split(subprocess.check_output(['pkg-config','--cflags','sdl2'],text=True))
    for n in ('localization114f','menu115d'):
        subprocess.run(['gcc','-std=gnu11','-O1','-g0','-I',str(base/'generated/donald'),'-I',str(base/'pcrecomp/runtime/recomp32'),'-I',str(base/'pcrecomp/runtime/win32hle'),*flags,'-c',str(run/(n+'.c')),'-o',str(run/(n+'.o'))],check=True)
    try:subprocess.run(['bash',str(run/'build.sh'),str(run/'donald_recomp_renderer106d1')],check=True)
    except subprocess.CalledProcessError:
        if (run/'link106b.log').is_file():print('\n'.join((run/'link106b.log').read_text(errors='replace', encoding='utf-8').splitlines()[-80:]))
        raise
    syms=subprocess.check_output(['nm','--defined-only',str(run/'donald_recomp_renderer106d1')],text=True)
    for n in ('region114g_choice','region114h_asset_region','region114h_archive_region','region114_nav','region115d_draw_single','sub_0049864C','sub_00468FE0','controls113d_publish','controls113e_language','res108_label','donald_fmv104b2_service'):
        if not re.search(r'\b[Tt] '+n+r'$',syms,re.M):raise RuntimeError('Missing symbol '+n)
    verify118g_movies(run)
    pointer=stage/'latest118s.txt';tmp=pointer.with_suffix('.tmp');tmp.write_text(str(run)+'\n', encoding='utf-8');tmp.replace(pointer)
    print('[118S] BUILD_READY',run,flush=True)
    return run

def patch118f_glyph(uk,br,*,expected_old='9a1ff031bd4f4c9e5974a606a7d0c0e46795a9a80da2c9019dc838aed79ef4ec',expected_new='10918cb5323f93eed8fd31f04aa9e9702f18fe1ffa4b90735c53a526cf310265'):
    # Preserve encoded payload, its key and checksum; update only one directory record.
    key='a_common/alphabet/l_tremaa_aaa.gf'
    ui,bi=cnt_index(uk),cnt_index(br);a,b=ui[key],bi[key]
    old,new=cnt_payload(uk,a),cnt_payload(br,b)
    if hashlib.sha256(old).hexdigest()!=expected_old:raise RuntimeError('118F UK glyph checksum mismatch')
    if hashlib.sha256(new).hexdigest()!=expected_new:raise RuntimeError('118F BR glyph checksum mismatch')
    result=bytearray(uk);offset=len(result);result.extend(br[b[3]:b[3]+b[4]])
    struct.pack_into('<4sIII',result,a[0],b[1],b[2],offset,b[4]);ri=cnt_index(result)
    if ri.keys()!=ui.keys() or cnt_payload(result,ri[key])!=new:raise RuntimeError('118F glyph verification failed')
    if any(ri[k]!=ui[k] for k in ui if k!=key):raise RuntimeError('118F unrelated CNT entry changed')
    check=bytearray(result[:len(uk)]);check[a[0]:a[0]+16]=uk[a[0]:a[0]+16]
    if check!=uk:raise RuntimeError('118F unrelated CNT bytes changed')
    return bytes(result)

def portuguese_archive(base,clock,out):
    if not clock:raise RuntimeError('118F requires verified clock-patched UK archive')
    root=base/'analysis/step118-regions/audit118a.vlx_95er/brasil/Data'
    matches=[p for p in root.iterdir() if p.name.casefold()=='textures.cnt']
    if len(matches)!=1:raise RuntimeError('118F missing original Brazilian CNT')
    dest=out/'Textures118f-pt.cnt';dest.write_bytes(patch118f_glyph(clock.read_bytes(),matches[0].read_bytes()))
    (out/'pt118f.json').write_text(json.dumps(dict(mode='boot-only',bank_sha256=audio117_sha(bank118f(base)),base_archive_sha256=audio117_sha(clock),archive_sha256=audio117_sha(dest),changed=['a_common/alphabet/l_tremaa_aaa.gf'],fmv='Portuguese (Bnk_400/800)',graph='UK',host_menu='English fallback',live_switch=False),indent=2)+'\n', encoding='utf-8')
    print('[118F] PT_GLYPH_READY',dest,flush=True)
    return dest


# GF format reference: https://github.com/byvar/raymap/blob/master/Assets/Scripts/OpenSpace/FileFormat/Texture/GF.cs
# PC GF8888 uses four planar RLE channels (B,G,R,A), bottom-up rows.
def gf116_decode(data, flip=True):
    if len(data)<14:raise ValueError('Truncated GF header')
    fmt,w,h,n,mark=struct.unpack_from('<IIIBB',data)
    if fmt!=8888 or n!=4 or not (1<=w<=64 and 1<=h<=64):raise ValueError(f'Unsupported glyph GF: {fmt}, {w}x{h}, {n} channels')
    planes=[];pos=14;size=w*h
    for _ in range(4):
        p=bytearray()
        while len(p)<size:
            if pos>=len(data):raise ValueError('Truncated GF channel')
            v=data[pos];pos+=1;count=1
            if v==mark:
                if pos+2>len(data):raise ValueError('Truncated GF RLE')
                v,count=data[pos:pos+2];pos+=2
                if not count:raise ValueError('Zero-length GF RLE')
            if len(p)+count>size:raise ValueError('GF RLE exceeds channel size')
            p.extend(bytes([v])*count)
        planes.append(p)
    if pos!=len(data):raise ValueError(f'GF trailing bytes: {len(data)-pos}')
    rgba=bytearray(size*4)
    for y in range(h):
        for x in range(w):
            i=(h-1-y if flip else y)*w+x;j=(y*w+x)*4
            rgba[j:j+4]=bytes((planes[2][i],planes[1][i],planes[0][i],planes[3][i]))
    return w,h,rgba

def gf116_crop(w,h,rgba):
    coords=[(x,y) for y in range(h) for x in range(w) if rgba[(y*w+x)*4+3]>0]
    if not coords or len(coords)==w*h:raise ValueError('Glyph alpha has no usable transparent background')
    x0=min(x for x,y in coords);x1=max(x for x,y in coords)+1;y0=min(y for x,y in coords);y1=max(y for x,y in coords)+1
    crop=b''.join(rgba[(y*w+x0)*4:(y*w+x1)*4] for y in range(y0,y1))
    return x1-x0,y1-y0,crop,[x0,y0,x1,y1]

def gf116_pack(glyphs):
    widths=bytearray(128);atlas=bytearray(128*64*64*4)
    cap=max(glyphs[c][1] for c in 'ABCDEFGHIJKLMNOPQRSTUVWXYZ')
    if not 1<=cap<=64:raise ValueError('Invalid cap height')
    widths[32]=max(3,cap//3)
    for ch,(w,h,pix,box) in glyphs.items():
        if not 1<=w<=64 or h>cap:raise ValueError('Glyph dimensions exceed atlas: '+ch)
        # Align glyphs by baseline, not transparent padding of individual textures.
        y0=0 if ch=="'" else (cap-h)//2 if ch in ':-' else cap-h
        widths[ord(ch)]=w
        for y in range(h):
            i=(ord(ch)*64*64+(y+y0)*64)*4
            atlas[i:i+w*4]=pix[y*w*4:(y+1)*w*4]
    return b'DGF116B'+bytes([cap])+bytes(widths)+atlas,cap

def warning116_font(base,pack,out,args):
    if args.skip_warning:
        (out/'font116b.json').write_text(json.dumps(dict(source='disabled'))+'\n', encoding='utf-8')
        return None,'disabled'
    path=pack/'regions'/'uk'/'Data'/'Textures.cnt'
    data=path.read_bytes();index=cnt_index(data)
    names={c:'m_'+c.lower()+'_aaa.gf' for c in 'ABCDEFGHIJKLMNOPQRSTUVWXYZ'}
    names.update({'.':'m_point_aaa.gf',',':'m_virgule_aaa.gf','?':'m_interro_aaa.gf',':':'m_2point_aaa.gf','-':'l_tiret_aaa.gf'})
    glyphs={};rows=[];prefix='a_common/alphabet/'
    for ch,name in names.items():
        key=prefix+name
        if key not in index:raise RuntimeError('116B: missing original glyph '+key)
        payload=cnt_payload(data,index[key]);w,h,rgba=gf116_decode(payload,not args.warning_flip_y)
        glyphs[ch]=gf116_crop(w,h,rgba)
        rows.append(dict(char=ch,path=key,sha256=hashlib.sha256(payload).hexdigest(),size=[w,h],bbox=glyphs[ch][3]))
    # No dedicated medium apostrophe was listed in the supplied report.
    # Reuse the actual comma glyph at the top of the line.
    glyphs["'"]=glyphs[','];rows.append(dict(char="'",path=prefix+names[','],placement='raised comma'))
    blob,cap=gf116_pack(glyphs)
    font=out/'warning116b.glyphs';font.write_bytes(blob)
    report=dict(source='original GF8888 game glyphs',archive=str(path),orientation='top-down' if args.warning_flip_y else 'bottom-up',cap_height=cap,glyphs=rows,pack_sha256=hashlib.sha256(blob).hexdigest(),original_bitmap_verified=True,visual_match_verified=False)
    (out/'font116b.json').write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n', encoding='utf-8')
    print('[116B] GF_FONT_READY glyphs=',len(glyphs),'cap_height=',cap,'pack=',font,flush=True)
    return font,'original-gf8888'

def set_flags():
    for n in ('109A','109B','109C','109D','110A','110B','110C','110D','110E','111A','111B','111D','112C','112D','112G','112H','113B','113C'):ENV['DONALD_'+n]='1'
    for n in ('111E','111F','112A','112I'):ENV['DONALD_'+n]='0'

def cnt_index(data):
    if len(data)<12:raise ValueError('Short CNT')
    nd,nf,xor,check,key=struct.unpack_from('<IIBBB',data)
    if not 0<nd<100000 or not 0<nf<1000000 or xor not in (0,1) or check not in (0,1):raise ValueError('Invalid CNT header')
    pos=11;dirs=[];entries={}
    def number():
        nonlocal pos
        v=struct.unpack_from('<I',data,pos)[0];pos+=4;return v
    def name():
        nonlocal pos
        n=number()
        if n>4096 or pos+n>len(data):raise ValueError('Invalid CNT name')
        b=bytes(data[pos:pos+n]);pos+=n
        if xor:b=bytes(c^key for c in b)
        return b.decode('latin1').rstrip('\0').replace('\\','/').casefold()
    for _ in range(nd):dirs.append(name())
    pos+=1 # directory checksum is unchanged by this patch
    for _ in range(nf):
        i=number();leaf=name();meta=pos
        if i!=0xffffffff and i>=nd:raise ValueError('Bad CNT directory')
        if pos+16>len(data):raise ValueError('Truncated CNT entry')
        key4,cs,offset,size=struct.unpack_from('<4sIII',data,pos);pos+=16
        path=(dirs[i]+'/' if i!=0xffffffff and dirs[i] else '')+leaf
        path=path.strip('/')
        if path in entries:raise ValueError('Duplicate CNT name '+path)
        if offset+size>len(data):raise ValueError('Out-of-bounds CNT file '+path)
        entries[path]=(meta,key4,cs,offset,size)
    if any(v[3]<pos for v in entries.values() if v[4]):raise ValueError('CNT payload overlaps directory')
    return entries

def cnt_payload(data,entry):
    _,key,cs,offset,size=entry
    # Raymap's CNT decoder XORs complete 4-byte words only.
    b=bytearray(data[offset:offset+size]);end=size-size%4
    for i in range(end):b[i]^=key[i%4]
    return bytes(b)

def clock_archive(pack,out):
    paths={r:pack/'regions'/r/'Data/Textures.cnt' for r in ('pl','uk','nordic')}
    pl=paths['pl'].read_bytes();uk=paths['uk'].read_bytes()
    with paths['nordic'].open('rb') as f:nordic_hash=hashlib.file_digest(f,'sha256').digest()
    if hashlib.sha256(uk).digest()!=nordic_hash:raise RuntimeError('UK/Nordic CNT differ: do not reuse clock patch')
    pi,ui=cnt_index(pl),cnt_index(uk)
    prefix='a_common/tocante/'
    clock=sorted(k for k in pi if k.startswith(prefix) and k.endswith(('.gf','.tga')))
    if not clock:raise RuntimeError('No original clock textures found in Polish CNT')
    if not any(k.endswith('/english_autolum.gf') or k.endswith('/english_autolum.tga') for k in clock):raise RuntimeError('Expected clock flag material not found')
    result=bytearray(uk);rows=[]
    for k in clock:
        if k not in ui:raise RuntimeError('Clock texture missing from UK: '+k)
        a,b=pi[k],ui[k];old=cnt_payload(uk,b);new=cnt_payload(pl,a)
        changed=old!=new
        rows.append(dict(path=k,changed=changed,pl_sha256=hashlib.sha256(new).hexdigest(),uk_sha256=hashlib.sha256(old).hexdigest()))
        if changed:
            # Preserve original encoded payload, XOR key and checksum; only its offset changes.
            offset=len(result);result.extend(pl[a[3]:a[3]+a[4]])
            struct.pack_into('<4sIII',result,b[0],a[1],a[2],offset,a[4])
    ri=cnt_index(result)
    if ri.keys()!=ui.keys():raise RuntimeError('CNT index changed')
    for k in ui:
        if k in clock:
            if cnt_payload(result,ri[k])!=cnt_payload(pl,pi[k]):raise RuntimeError('Clock payload verification failed '+k)
        elif ri[k]!=ui[k]:raise RuntimeError('Unrelated CNT entry changed '+k)
    # Existing UK bytes are identical except the metadata of changed clock files.
    # Check by restoring those metadata entries in a temporary view.
    check=bytearray(result[:len(uk)])
    for row in rows:
        if row['changed']:
            at=ui[row['path']][0];check[at:at+16]=uk[at:at+16]
    if check!=uk:raise RuntimeError('Unrelated archive bytes changed')
    count=sum(r['changed'] for r in rows)
    (out/'clock115d.json').write_text(json.dumps(dict(source='PL clock textures',changed=count,entries=rows),indent=2)+'\n', encoding='utf-8')
    if not count:
        print('[115D] CLOCK_NO_DIFF: no differing clock textures; flag fix not verified',flush=True)
        return None
    target=out/'Textures115d.cnt';target.write_bytes(result)
    print('[115D] CLOCK_PATCH changed=',count,'of',len(rows),'all non-clock entries preserved',flush=True)
    for r in rows:
        if r['changed']:print('[115D] CLOCK_TEXTURE',r['path'],flush=True)
    return target

def replace_clock_copy(src, dst):
    # Only operate on the private session tree, never the immutable regional pack.
    if dst.is_symlink() or not dst.is_file():
        raise RuntimeError('Expected regular session CNT: '+str(dst))
    parent=dst.parent
    mode=parent.stat().st_mode & 0o7777
    tmp=None
    try:
        if not mode & 0o200:parent.chmod(mode | 0o200)
        with tempfile.NamedTemporaryFile(prefix='.clock115d-',dir=parent,delete=False) as f:
            tmp=Path(f.name)
            with src.open('rb') as inp:shutil.copyfileobj(inp,f)
        # Atomic rename replaces the directory entry even when the old file is read-only.
        tmp.chmod(dst.stat().st_mode & 0o777)
        os.replace(tmp,dst)
        tmp=None
    finally:
        if tmp is not None:tmp.unlink(missing_ok=True)
        if parent.stat().st_mode & 0o7777 != mode:parent.chmod(mode)
    print('[115D] CLOCK_COPY_OK',dst,flush=True)


# STEP118X: preserve UK archive topology; append only verified Brazilian payloads.
PT118X_ASSETS = {'credit.gf': ('d5881fd310d4be61ea6de5f96b6a96b3f3ba406b4b787dcdbcff6068b50320f5', '889c0c76627a80becdd79a5b25f1f4beac3a5a4348f9293cdd85bdf6cba9138b'), 'donald_uk.gf': ('b63630a07ed8a1aa06d4c71cc3a23715f690fad7964a87f228237b80cd89ee44', '5ebf06d6e59d96032ae2276583b72bab8f2eb4f531271438dae6d609df02e9f0'), 'donald_us.gf': ('ddfe0baafd15a76513114670ddcbd893e90938ae1cb9d03d5f4f5cbbd23a421b', '5ebf06d6e59d96032ae2276583b72bab8f2eb4f531271438dae6d609df02e9f0')}
PT118X_UK_SHA = 'e2619abcf0a3e5bfc18f7be566679fdc1a373b85b54e16439cb89d9884819210'
PT118X_BR_SHA = '3399662936bc31f577115ae7a8e14b6fcfafcb0920d94628ca25bf5ddf7d4f80'

def vignette_index(data):
    # Vignette uses a root-only CNT (directory count zero).
    if len(data)<12 or struct.unpack_from('<I',data)[0]!=0:raise ValueError('Expected flat Vignette CNT')
    nd,nf,xor,check,key=struct.unpack_from('<IIBBB',data)
    if not 0<nf<10000 or xor not in (0,1) or check not in (0,1):raise ValueError('Bad Vignette header')
    pos=12; entries={}
    for _ in range(nf):
        if pos+8>len(data):raise ValueError('Truncated Vignette entry')
        di,n=struct.unpack_from('<II',data,pos);pos+=8
        if di!=0xffffffff or not 0<n<=4096 or pos+n+16>len(data):raise ValueError('Bad Vignette entry')
        raw=data[pos:pos+n];pos+=n
        name=bytes(c^key for c in raw).decode('latin1') if xor else raw.decode('latin1')
        name=name.rstrip('\0').casefold()
        k,cs,offset,size=struct.unpack_from('<4sIII',data,pos)
        if name in entries or offset+size>len(data):raise ValueError('Invalid Vignette member '+name)
        entries[name]=(pos,k,cs,offset,size);pos+=16
    if any(e[3]<pos for e in entries.values() if e[4]):raise ValueError('Overlapping Vignette header')
    return entries

def vignette_payload(data,e):
    _,key,_,off,size=e;b=bytearray(data[off:off+size]);end=size-size%4
    for i,k in enumerate(key):
        if k:b[i:end:4]=b[i:end:4].translate(bytes(j^k for j in range(256)))
    return bytes(b)

def patch118x_vignette(uk,br,expected=PT118X_ASSETS):
    ui,bi=vignette_index(uk),vignette_index(br); result=bytearray(uk); rows=[]
    for name,(old_sha,new_sha) in expected.items():
        u,b=ui[name],bi[name];old,new=vignette_payload(uk,u),vignette_payload(br,b)
        if hashlib.sha256(old).hexdigest()!=old_sha or hashlib.sha256(new).hexdigest()!=new_sha:raise RuntimeError('Vignette member SHA mismatch '+name)
        if len(old)<14 or len(new)<14 or old[:12]!=new[:12]:raise RuntimeError('Vignette format/dimensions differ '+name)
        off=len(result);result.extend(br[b[3]:b[3]+b[4]])
        struct.pack_into('<4sIII',result,u[0],b[1],b[2],off,b[4]);rows.append(dict(name=name,uk_sha256=old_sha,pt_sha256=new_sha))
    ri=vignette_index(result)
    if ri.keys()!=ui.keys():raise RuntimeError('Vignette directory changed')
    check=bytearray(result[:len(uk)])
    for name in ui:
        if name in expected:
            if hashlib.sha256(vignette_payload(result,ri[name])).hexdigest()!=expected[name][1]:raise RuntimeError('Vignette output SHA mismatch '+name)
            at=ui[name][0];check[at:at+16]=uk[at:at+16]
        elif ri[name]!=ui[name] or vignette_payload(result,ri[name])!=vignette_payload(uk,ui[name]):raise RuntimeError('Unrelated Vignette member changed '+name)
    if check!=uk:raise RuntimeError('Unrelated original bytes changed')
    return bytes(result),rows

def prepare118x_vignette(base,pack,out):
    uk=pack/'regions/uk/Data/Vignette.cnt';br=base/'analysis/step118-regions/audit118a.vlx_95er/brasil/Data/Vignette.cnt'
    if audio117_sha(uk)!=PT118X_UK_SHA or audio117_sha(br)!=PT118X_BR_SHA:raise RuntimeError('118W Vignette source SHA mismatch')
    data,rows=patch118x_vignette(uk.read_bytes(),br.read_bytes())
    target=out/'Vignette118x-pt.cnt';target.write_bytes(data)
    (out/'vignette118x.json').write_text(json.dumps(dict(changed=rows,entries=len(vignette_index(data)),sha256=audio117_sha(target),base_sha256=PT118X_UK_SHA,source_sha256=PT118X_BR_SHA),indent=2)+'\n', encoding='utf-8')
    print('[118X] VIGNETTE_READY',target,'changed=',len(rows),flush=True)
    return target

def patch118x_path(s):
    anchor=' if((id==3||id==4) && !(archive&&!strcasecmp(sub,"Textures.cnt")))id=0;'
    code=r''' if(id==3 && archive && !strcasecmp(sub,"Vignette.cnt")){
  const char *v=getenv("DONALD_118X_PT_VIGNETTE");struct stat st;
  if(v&&v[0]=='/'&&strlen(v)<n&&stat(v,&st)==0&&S_ISREG(st.st_mode)){
   snprintf(out,n,"%s",v);fprintf(stderr,"[118X] PT_VIGNETTE %s\n",v);return 1;
  }
  out[0]=0;fprintf(stderr,"[118X] PT_VIGNETTE_MISSING\n");return 0;
 }
'''
    return one(s,anchor,code+anchor)

# Fargus uses the original game's Latin font slots for Cyrillic. Verified
# against the paired UK/RU glyph images in report118o and the menu anchors.
RU118Y_MAP = dict(zip('АВЕКМНОРСТХ','ABEKMHOPCTX'))
RU118Y_MAP.update({'Б':0xe0,'Г':0xe1,'Д':0xe2,'Ж':0xe4,'И':0xe5,'Й':0xe6,'Л':0xe7,'П':0xe8,'У':0xe9,'Ф':0xea,'Ц':0xec,'Ч':0xed,'Ш':0xee,'Щ':0xef,'Ъ':0xf1,'Ы':0xf2,'Ь':0xf3,'Э':0xf4,'Ю':0xf5,'Я':0xf6,'З':'3','Ё':'E'})
PT118Y_MAP = {'Ã':0xe4,'Õ':0xf5,'Á':0xe1,'À':0xe0,'Â':0xe2,'É':0xe9,'Ê':0xea,'Í':0xed,'Ó':0xf3,'Ô':0xf4,'Ú':0xfa,'Ç':0xe7}
PT118Y_TEXT = ['CONTROLES','TECLADO','CONTROLE','TROCAR DISPOSITIVO','CIMA','BAIXO','ESQUERDA','DIREITA','PULAR','ATACAR','INICIAR','PAUSA','PRESSIONE UM BOTÃO','NENHUM','BOTÃO','ZONA MORTA','RESTAURAR PADRÕES','SALVAR E VOLTAR','PÁGINA','DE','ESC - CANCELAR','ERRO AO SALVAR','ENTER - SELECIONAR  ESC - VOLTAR','EIXO']
RU118Y_TEXT = ['УПРАВЛЕНИЕ','КЛАВИАТУРА','ГЕЙМПАД','СМЕНИТЬ УСТРОЙСТВО','ВВЕРХ','ВНИЗ','ВЛЕВО','ВПРАВО','ПРЫЖОК','АТАКА','СТАРТ','ПАУЗА','НАЖМИТЕ КНОПКУ','НЕТ','КНОПКА','МЕРТВАЯ ЗОНА','ПО УМОЛЧАНИЮ','СОХРАНИТЬ И ВЫЙТИ','СТРАНИЦА','ИЗ','ESC - ОТМЕНА','ОШИБКА СОХРАНЕНИЯ','ENTER - ВЫБОР  ESC - НАЗАД','ОСЬ']

def ui118y_bytes(s,lang):
    result=bytearray()
    for ch in s:
        if ord(ch)<128:result.append(ord(ch));continue
        v=(RU118Y_MAP if lang=='ru' else PT118Y_MAP)[ch]
        result.append(ord(v) if isinstance(v,str) else v)
    return bytes(result)

def ui118y_literal(s,lang):
    # Fixed-width octal escapes prevent C hex escapes consuming later letters.
    return '"'+''.join(chr(c) if 32<=c<127 and c not in (34,92) else '\\%03o'%c for c in ui118y_bytes(s,lang))+'"'

def ui118y_row(values,lang):return '{'+','.join(ui118y_literal(v,lang) for v in values)+'}'

def ui118y_append(s,name,rows,expected):
    h,old=ui115e_table(s,name,expected)
    pos=h.start(1)+old[-1].end()
    return s[:pos]+',\n'+',\n'.join(rows)+s[pos:]

def patch118y_loc(s):
    s=one(s,r'{"Suomi","Portugu\352s","","",""}',r'{"Suomi","Portugu\352s","Russian","",""}')
    s=one(s,'j118_row^=1;', 'j118_row=(j118_row+(key==2?2u:1u))%3u;')
    s=one(s,'MEM8(row+0x10)=i<2?alpha:0;', 'MEM8(row+0x10)=i<3?alpha:0;')
    s=one(s,' if(f114_active==12){fprintf(stderr,"[118S] RU_BOOT_LOCK requested=%u\\n",requested);return f114_ids[12];}\n','')
    s=one(s,'if(choice>=12){fprintf(stderr,"[114J] EMPTY_SLOT ignored','if(choice>=13){fprintf(stderr,"[114J] EMPTY_SLOT ignored')
    old='if(!storage){storage=res108_alloc(30*32);if(!storage)return 0;for(unsigned k=0;k<2;k++)for(unsigned p=0;p<3;p++)for(unsigned i=0;i<5;i++){uint32_t va=storage+(k*15+p*5+i)*32;snprintf((char*)ADDR(va),32,"%s%s",k?"/c:":"",f114_names[p][i]);j114_pages[k][p][i]=va;}}'
    new='''if(!storage){storage=res108_alloc(30*32);if(!storage)return 0;}
 /* Refresh names for the active font. Fargus repurposes accented Latin slots. */
 for(unsigned k=0;k<2;k++)for(unsigned p=0;p<3;p++)for(unsigned i=0;i<5;i++){
  uint32_t va=storage+(k*15+p*5+i)*32;const char *name=f114_names[p][i];
  if(f114_active==12){if(p==0&&i==3)name="Espanol";if(p==2&&i==1)name="Portugues";if(p==2&&i==2)name=RU_LABEL;}
  snprintf((char*)ADDR(va),32,"%s%s",k?"/c:":"",name);j114_pages[k][p][i]=va;
 }'''.replace('RU_LABEL',ui118y_literal('РУССКИЙ','ru'))
    return one(s,old,new)

def patch118y_menu(s):
    s=ui118y_append(s,'r108_mode_labels',[ui118y_row(['TELA CHEIA','JANELA','APLICAR'],'pt'),ui118y_row(['ПОЛНЫЙ ЭКРАН','ОКНО','ПРИМЕНИТЬ'],'ru')],11)
    s=one(s,'#define R108_LANGS 11','#define R108_LANGS 13')
    s=one(s,'if(choice==11||choice==12)return 10;','if(choice==11||choice==12)return (unsigned)choice;')
    s=one(s,'if(boot&&(!strcmp(boot,"pt")||!strcmp(boot,"ru")))return 10;','if(boot&&!strcmp(boot,"pt"))return 11;\n    if(boot&&!strcmp(boot,"ru"))return 12;')
    s=one(s,'c113_rowlabel[11]','c113_rowlabel[13]')
    s=one(s,'names[11]','names[13]')
    s=one(s,'"KEYBOARD AND GAMEPAD"};','"KEYBOARD AND GAMEPAD",'+ui118y_literal('TECLADO E CONTROLE','pt')+','+ui118y_literal('КЛАВИАТУРА И ГЕЙМПАД','ru')+'};')
    return s

def patch118y_controls(s):
    s=ui118y_append(s,'e113_text',[ui118y_row(PT118Y_TEXT,'pt'),ui118y_row(RU118Y_TEXT,'ru')],11)
    s=one(s,'e113_text[11][24]','e113_text[13][24]')
    s=one(s,'if(lang>=11)lang=10;','if(lang>=13)lang=10;')
    # Do not pass native-encoded labels through the ASCII-only hardware-name sanitizer.
    s=one(s,'n113_clean(device,sizeof device,d?(SDL_JoystickName(d->joy)?SDL_JoystickName(d->joy):t[2]):t[1]);','if(d&&SDL_JoystickName(d->joy))n113_clean(device,sizeof device,SDL_JoystickName(d->joy));else snprintf(device,sizeof device,"%s",d?t[2]:t[1]);')
    s=one(s,'r<=4&&d?"ANALOG - D PAD":t[13]','r<=4&&d?(lang==11?"ANALOGICO - D PAD":lang==12?'+ui118y_literal('АНАЛОГ - D PAD','ru')+':"ANALOG - D PAD"):t[13]')
    return s


# 119A report: exact hashes of the staged bank and original Czech assets.
CZ119B_BANK_SHA='53d622961534bb004bbc5af6475ed09e192ac8e4b37321621f8b639ff22a4d6e'
CZ119B_ROOT='analysis/step118-regions/audit118z.mh39clra/cz'
CZ119B_HASHES={
 'Data/Textures.cnt':'68e83a64132bede994042321ef2d31641903c92bb0ef116d69480d08845f5621',
 'Data/Vignette.cnt':'69396b1eac2d31f9e2b7f8312a8c3299e7bc4fe042fc91258174d7529347619b',
 'Data/World/Levels/credits/credits.sna':'e333ace5f4d40657fd0eb147ec0eddd398c288c3ee5e316084849384603c2e53',
 'Data/World/Levels/fix.sna':'781b07d44d08ac7835d07ad65dce3608252886f12c8a720c08634c494841aa9c',
 'Donald/IntroGame.avi':'0468ce9bfd3412d42207e53d21b16b5d7b3cbffaf8be6f2c721f48003019f72b',
 'Donald/EndGame.avi':'d2887ae8162d05c3846c6439417042e066fee698c335c7eb27006ace97e7a72a',
 'Donald/GameOver.avi':'f8d53088227c5dbe468d00722a38bf4e2aba6850586a0fafcc7de6ea42ac7ef5',
}

def case119b(root,rel):
    p=root
    for part in rel.split('/'):
        matches=[x for x in p.iterdir() if x.name.casefold()==part.casefold()]
        if len(matches)!=1:raise RuntimeError('Expected unique '+part+' under '+str(p))
        p=matches[0]
    if not p.is_file():raise RuntimeError('Not a file '+str(p))
    return p.resolve()

def bank119b(base):
    p=base/'analysis/step118-regions/bank119a.qxeh5cek/localization119a.bin'
    if audio117_sha(p)!=CZ119B_BANK_SHA:raise RuntimeError('119A bank SHA mismatch')
    data=p.read_bytes()
    if len(data)!=306309 or struct.unpack_from('<8s5I',data)!=(b'D114TXT1',1,14,730,210,52892):raise RuntimeError('119A bank header mismatch')
    return p

def assets119b(base):
    root=base/CZ119B_ROOT;files={}
    for rel,expected in CZ119B_HASHES.items():
        f=case119b(root,rel)
        if audio117_sha(f)!=expected:raise RuntimeError('Czech SHA mismatch '+rel)
        files[rel]=f
    return files

def patch119b_loc(s):
    for a,b in [('f114_codes[13]={"en","pl","fr","es","it","de","nl","sv","da","no","fi","pt","ru"}', 'f114_codes[14]={"en","pl","fr","es","it","de","nl","sv","da","no","fi","pt","ru","cs"}'),('f114_ids[13]={0,0,1,2,3,4,9,5,6,7,8,0,0}','f114_ids[14]={0,0,1,2,3,4,9,5,6,7,8,0,0,0}'),('f114_ptrs[13][940]','f114_ptrs[14][940]'),('seen[13][940]','seen[14][940]')]:s=one(s,a,b)
    a=s.index('static int f114_load(void){');b=s.index('static uint32_t f114_lookup',a);block=s[a:b]
    for x,y,n in [('49117','52893',1),('49116','52892',5),('f114_u32(b+12)!=13','f114_u32(b+12)!=14',1),('i<13','i<14',3),('BANK_READY languages=13','BANK_READY languages=14',1)]:
        if block.count(x)!=n:raise RuntimeError('119B loader anchor '+x)
        block=block.replace(x,y)
    s=s[:a]+block+s[b:]
    s=one(s,r'{"Suomi","Portugu\352s","Russian","",""}',r'{"Suomi","Portugu\352s","Russian","Cestina",""}')
    s=one(s,'j118_row=(j118_row+(key==2?2u:1u))%3u;','j118_row=(j118_row+(key==2?3u:1u))%4u;')
    s=one(s,'MEM8(row+0x10)=i<3?alpha:0;','MEM8(row+0x10)=i<4?alpha:0;')
    s=one(s,'if(choice>=13){fprintf(stderr,"[114J] EMPTY_SLOT ignored','if(choice>=14){fprintf(stderr,"[114J] EMPTY_SLOT ignored')
    # Fargus and Czech both repurpose extended Latin slots. Avoid foreign accents on the selector in either mode.
    s=one(s,'  snprintf((char*)ADDR(va),32,"%s%s",k?"/c:":"",name);j114_pages[k][p][i]=va;','  if(f114_active==13){if(p==0&&i==3)name="Espanol";if(p==2&&i==1)name="Portugues";}\n  snprintf((char*)ADDR(va),32,"%s%s",k?"/c:":"",name);j114_pages[k][p][i]=va;')
    s=one(s,'return choice==12?4:choice==11?3:choice==1?1:choice>=6?2:0;','return choice==13?5:choice==12?4:choice==11?3:choice==1?1:choice>=6?2:0;')
    s=one(s,'return c&&!strcmp(c,"ru")?4:', 'return c&&!strcmp(c,"cs")?5:c&&!strcmp(c,"ru")?4:')
    return s

def patch119b_path(s):
    # Czech has PL-identical sound and level assets except Fix/Credits SNA.
    # Retain the coherent PL graph (credits SNA left unchanged pending separate analysis).
    hook=r''' if(id==5){
  if(archive){
   const char *v=getenv(!strcasecmp(sub,"Textures.cnt")?"DONALD_119B_CZ_TEXTURES":"DONALD_119B_CZ_VIGNETTE");struct stat st;
   if(v&&v[0]=='/'&&strlen(v)<n&&stat(v,&st)==0&&S_ISREG(st.st_mode)){
    snprintf(out,n,"%s",v);fprintf(stderr,"[119B] CZ_ARCHIVE %s\n",v);return 1;
   }
   out[0]=0;fprintf(stderr,"[119B] CZ_ARCHIVE_MISSING\n");return 0;
  }
  id=1;
 }
'''
    s=one(s,' int requested=id;', ' int requested=id;\n'+hook)
    return one(s,'{"uk","pl","nordic","pt","ru"}', '{"uk","pl","nordic","pt","ru","cs"}')

def patch119b_fmv(s):
    # Separate FMV language ID 13 for Czech subtitles, while audio_language() retains English fallback.
    s=one(s,'    if(choice==12 || (choice<0 && ptboot && !strcmp(ptboot,"ru"))) language=12;', '    int czech119d=(choice==13 || (choice<0 && ptboot && !strcmp(ptboot,"cs")));\n    if(czech119d) language=13;\n    else if(choice==12 || (choice<0 && ptboot && !strcmp(ptboot,"ru"))) language=12;')
    a=s.index('    const char *file=NULL;',s.index('static void subtitles_prepare('))
    b=s.index('    char full[4096];',a)
    original=s[a:b]
    if 'intro_pl.ass' not in original or 'm->language!=0' not in original or 'DONALD_FMV_SUB_ROOT' not in original:raise RuntimeError('119D unexpected subtitle routing')
    s=s[:a]+r'''    const char *file=NULL;
    if(!strcasecmp(name,"intro_tagged.mkv")) file=m->language==13?"intro_cs.ass":"intro_pl.ass";
    else if(!strcasecmp(name,"ending_tagged.mkv")) file=m->language==13?"ending_cs.ass":"ending_pl.ass";
    if(!file) return;
    if(m->language!=0 && m->language!=13) {
        fprintf(stderr,"[FMV104D] SUB OFF language=%u\n",m->language); return;
    }
    const char *root=getenv(m->language==13?"DONALD_119D_CS_SUB_ROOT":"DONALD_FMV_SUB_ROOT");
'''+s[b:]
    s=one(s,r'    fprintf(stderr,"[FMV104D] SUB READY language=0 cues=%d file=%s\n",m->ass_track->n_events,full);',r'    fprintf(stderr,"[FMV104D] SUB READY language=%u cues=%d file=%s\n",m->language,m->ass_track->n_events,full);')
    # Only Czech Game Over uses the original Czech video. The two MKVs retain their original audio tracks.
    s=one(s,'    busy=1; int result=play_on_owner(path,language); busy=0;',r'''    if(czech119d && !strcmp(movie,"pc/GameOver.avi")){
        const char *v=getenv("DONALD_119B_CZ_GAMEOVER");
        if(v&&v[0]=='/'&&strlen(v)<sizeof path){memcpy(path,v,strlen(v)+1);fprintf(stderr,"[119D] CZ_GAMEOVER %s\n",path);}
    }
    busy=1; int result=play_on_owner(path,language); busy=0;''')
    return s


CZ119B_TEXT=['OVLADANI','KLAVESNICE','GAMEPAD','ZMENIT ZARIZENI','NAHORU','DOLU','VLEVO','VPRAVO','SKOK','UTOK','START','PAUZA','STISKNI TLACITKO','ZADNE','TLACITKO','MRTVA ZONA','OBNOVIT VYCHOZI','ULOZIT A ZPET','STRANA','Z','ESC - ZRUSIT','CHYBA ULOZENI','ENTER - VYBRAT  ESC - ZPET','OSA']
def ascii119b_row(values):return '{'+','.join(json.dumps(v,ensure_ascii=True) for v in values)+'}'

def patch119b_menu(s):
    s=ui118y_append(s,'r108_mode_labels',[ascii119b_row(['CELA OBRAZOVKA','OKNO','POUZIT'])],13)
    s=one(s,'#define R108_LANGS 13','#define R108_LANGS 14')
    s=one(s,'if(choice==11||choice==12)return (unsigned)choice;','if(choice>=11&&choice<=13)return (unsigned)choice;')
    s=one(s,'if(boot&&!strcmp(boot,"ru"))return 12;','if(boot&&!strcmp(boot,"ru"))return 12;\n    if(boot&&!strcmp(boot,"cs"))return 13;')
    s=one(s,'c113_rowlabel[13]','c113_rowlabel[14]')
    s=one(s,'names[13]','names[14]')
    # names array ends in the native RU literal; append without trying to decode it.
    name='names[14]';a=s.index(name);b=s.index('};',a);s=s[:b]+',"KLAVESNICE A GAMEPAD"'+s[b:]
    return s

def patch119b_controls(s):
    s=ui118y_append(s,'e113_text',[ascii119b_row(CZ119B_TEXT)],13)
    s=one(s,'e113_text[13][24]','e113_text[14][24]')
    s=one(s,'if(lang>=13)lang=10;','if(lang>=14)lang=10;')
    return s

def install119b(base,args):
    stage=(base/'analysis/step106-opengl').resolve()
    old=Path((stage/'latest118y.txt').read_text(encoding='utf-8').strip()).resolve()
    if old.parent!=stage or not old.name.startswith('integration118y.'):raise RuntimeError('Expected 118Y checkpoint (install step118y.py first)')
    bank119b(base);assets119b(base);verify118s_movies(old/'fmv118r')
    with tempfile.TemporaryDirectory(prefix='check119d.') as td:prepare119d_subtitles(base,Path(td))
    required=('build.sh','run.sh','menu115d.c','screen114f.c','controls113c.inc','display108_config.h','localization114f.c','path114g.c','fmv114g.c','localization114f.o','menu115d.o')
    for n in required:
        if not (old/n).is_file():raise RuntimeError('118Y missing '+n)
    patches={n:fn((old/n).read_text(encoding='utf-8')) for n,fn in [('localization114f.c',patch119b_loc),('menu115d.c',patch119b_menu),('controls113c.inc',patch119b_controls),('path114g.c',patch119b_path),('fmv114g.c',patch119b_fmv)]}
    if 'DONALD_118X_PT_VIGNETTE' not in (old/'path114g.c').read_text(encoding='utf-8'):raise RuntimeError('118X regional graphic routing missing')
    run=Path(tempfile.mkdtemp(prefix='integration119d.',dir=stage))
    for n in ('overlay','compat_c','fmv117','fmv118g','fmv118r'):shutil.copytree(old/n,run/n,symlinks=False)
    for n in required:
        if n in patches:(run/n).write_text(patches[n], encoding='utf-8')
        elif n in ('build.sh','run.sh'):
            t=(old/n).read_text(encoding='utf-8').replace(str(old)+'/',str(run)+'/');(run/n).write_text(t, encoding='utf-8');subprocess.run(['bash','-n',str(run/n)],check=True)
        elif n not in ('localization114f.o','menu115d.o'):shutil.copy2(old/n,run/n)
    if str(run/'path114g.c') not in (run/'build.sh').read_text(encoding='utf-8'):raise RuntimeError('118X build dependency missing')
    # The screen source includes the controller UI. Keep the include local to the new checkpoint.
    screen=run/'screen114f.c'; text=screen.read_text(encoding='utf-8').replace(str(old)+'/',str(run)+'/')
    text,ninc=re.subn(r'(?m)^([ \t]*#[ \t]*include[ \t]*)["<][^"<>\n]*controls113c\.inc[">]',r'\1"controls113c.inc"',text)
    if ninc!=1:raise RuntimeError(f'119B: expected one controller include, found {ninc}')
    screen.write_text(text, encoding='utf-8')
    flags=shlex.split(subprocess.check_output(['pkg-config','--cflags','sdl2'],text=True))
    for n in ('localization114f','menu115d'):
        subprocess.run(['gcc','-std=gnu11','-O1','-g0','-I',str(base/'generated/donald'),'-I',str(base/'pcrecomp/runtime/recomp32'),'-I',str(base/'pcrecomp/runtime/win32hle'),*flags,'-c',str(run/(n+'.c')),'-o',str(run/(n+'.o'))],check=True)
    try:subprocess.run(['bash',str(run/'build.sh'),str(run/'donald_recomp_renderer106d1')],check=True)
    except subprocess.CalledProcessError:
        if (run/'link106b.log').is_file():print('\n'.join((run/'link106b.log').read_text(errors='replace', encoding='utf-8').splitlines()[-80:]))
        raise
    verify118s_movies(run/'fmv118r')
    pointer=stage/'latest119d.txt';tmp=pointer.with_suffix('.tmp');tmp.write_text(str(run)+'\n', encoding='utf-8');tmp.replace(pointer)
    print('[119D] BUILD_READY',run,flush=True);return run


# SRT originals remain untouched. libass reads ASS; use a session-local conversion.
CS119D_SUBS = [('intro',27,130633),('ending',10,136467)]

def prepare119d_subtitles(base,out):
    dest=out/'subtitles119d';dest.mkdir()
    rows=[]
    for scene,count,duration in CS119D_SUBS:
        src=base/'assets/subtitles'/f'{scene}_cs.srt'
        if not src.is_file():raise RuntimeError(f'Missing {src}; copy the corrected SRT into assets/subtitles first')
        raw=src.read_bytes(); text=raw.decode('utf-8-sig').replace('\r\n','\n').replace('\r','\n').strip()
        blocks=re.split(r'\n[ \t]*\n',text); cues=[];prev=0
        def ms(t):
            h,m,se,frac=map(int,re.split('[:,]',t));
            if m>=60 or se>=60:raise RuntimeError('Invalid timestamp '+t)
            return ((h*60+m)*60+se)*1000+frac
        for i,block in enumerate(blocks,1):
            lines=block.splitlines()
            if len(lines)<3 or lines[0].strip()!=str(i):raise RuntimeError(f'{src}: invalid cue {i}')
            match=re.fullmatch(r'(\d{2}:\d{2}:\d{2},\d{3})\s+-->\s+(\d{2}:\d{2}:\d{2},\d{3})',lines[1].strip())
            if not match:raise RuntimeError(f'{src}: malformed timing {i}')
            start,end=map(ms,match.groups())
            if start<prev or end<=start or end>duration+100:raise RuntimeError(f'{src}: invalid or overlapping cue {i}')
            if any(not l.strip() or any(c in l for c in ('{','}','\\')) for l in lines[2:]):raise RuntimeError(f'{src}: unexpected ASS control character or empty line in {i}')
            cues.append((start,end,r'\N'.join(lines[2:])));prev=end
        if len(cues)!=count:raise RuntimeError(f'{src}: expected {count} cues, got {len(cues)}')
        def ts(ms):
            cs=(ms+5)//10; h,cs=divmod(cs,360000);m,cs=divmod(cs,6000);sec,cs=divmod(cs,100)
            return f'{h}:{m:02}:{sec:02}.{cs:02}'
        header="""[Script Info]
ScriptType: v4.00+
PlayResX: 640
PlayResY: 480
ScaledBorderAndShadow: yes
WrapStyle: 0

[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Default,Arial,22,&H00FFFFFF,&H000000FF,&H00000000,&H80000000,-1,0,0,0,100,100,0,0,1,1.6,0,2,24,24,18,1

[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
"""
        ass=dest/f'{scene}_cs.ass'
        ass.write_text(header+''.join(f'Dialogue: 0,{ts(a)},{ts(b)},Default,,0,0,0,,{t}\n' for a,b,t in cues),encoding='utf-8')
        rows.append(dict(scene=scene,source=str(src),source_sha256=hashlib.sha256(raw).hexdigest(),ass_sha256=audio117_sha(ass),cues=count,first_ms=cues[0][0],last_ms=cues[-1][1]))
        print('[119D] SUBTITLE_READY',scene,count,ass,flush=True)
    (dest/'manifest.json').write_text(json.dumps(rows,indent=2)+'\n', encoding='utf-8')
    return dest

def session(base,run,args):
    parent=(base/'analysis/step114-regions').resolve()
    bank=bank119b(base)
    cz=assets119b(base)
    args.output.mkdir(parents=True,exist_ok=True)
    out=Path(tempfile.mkdtemp(prefix='step119d-',dir=args.output)).resolve()
    cs_sub=prepare119d_subtitles(base,out)
    for n in ('overlay','compat_c'):shutil.copytree(run/n,out/n,symlinks=False)
    d=out/'overlay/Data'
    if d.is_dir():
        for p in d.iterdir():
            if p.name.casefold() not in ('options','savegame'):
                if p.is_dir():shutil.rmtree(p)
                else:p.unlink()
    opts=d/'Options';opts.mkdir(parents=True,exist_ok=True)
    (opts/'resolution108.cfg').write_text(args.res.replace('x',' ')+'\n', encoding='utf-8')
    (opts/'fullscreen108.cfg').write_text(('1' if args.display=='fullscreen' else '0')+' 0\n', encoding='utf-8')
    pack=Path((parent/'latest114d-pack.txt').read_text(encoding='utf-8').strip()).resolve()
    if pack.parent!=parent or not pack.name.startswith('unified114d.'):raise RuntimeError('Unexpected regional pack')
    manifest=json.loads((pack/'manifest.json').read_text(encoding='utf-8'))
    region=LANGUAGES[args.language][0]
    # Never pair an English startup with Polish global archives.
    args.asset_region=region
    graph_region='uk' if region=='nordic' and not args.full_nordic else region
    source=pack/'regions'/graph_region/'Data'
    verified=set()
    for rr in ('pl','uk','nordic'):
        rrroot=pack/'regions'/rr/'Data'; expected=manifest['regions'][rr]
        actual={p.relative_to(rrroot).as_posix().casefold():p for p in rrroot.rglob('*') if p.is_file()}
        if actual.keys()!=expected.keys():raise RuntimeError('Pack file list mismatch: '+rr)
        for key,p in actual.items():
            st=p.stat(); identity=(st.st_dev,st.st_ino,expected[key]['sha256'])
            if identity in verified:continue
            with p.open('rb') as f:digest=hashlib.file_digest(f,'sha256').hexdigest()
            if digest!=expected[key]['sha256']:raise RuntimeError('Pack hash mismatch: '+rr+'/'+key)
            verified.add(identity)
    try:clock=clock_archive(pack,out)
    except (OSError,ValueError,RuntimeError,struct.error) as exc:
        # Cursor fix is independent. Never replace an unvalidated archive.
        clock=None
        (out/'clock115d.json').write_text(json.dumps(dict(error=str(exc),changed=0,applied=False),indent=2)+'\n', encoding='utf-8')
        print('[115D] CLOCK_PATCH_SKIPPED',exc,flush=True)
    ptclock=portuguese_archive(base,clock,out)
    ptvignette=prepare118x_vignette(base,pack,out)
    meta=json.loads((out/'pt118f.json').read_text(encoding='utf-8'));meta.update(mode='live-switch-experiment',live_switch=True);(out/'pt118f.json').write_text(json.dumps(meta,indent=2)+'\n', encoding='utf-8')
    ruclock,ruvoice=prepare118s_ru(base,clock,out)
    root=out/'game';root.mkdir()
    for p in (base/'Original').iterdir():
        if p.name.casefold()=='data':continue
        if p.is_dir():shutil.copytree(p,root/p.name,symlinks=False)
        elif p.is_file():shutil.copy2(p,root/p.name)
    # Use copy for startup tree so no game write can mutate deduplicated pack objects.
    shutil.copytree(source,root/'Data')
    if clock and region!='pl':replace_clock_copy(ruclock if args.language=='ru' else ptclock if args.language=='pt' else clock,root/'Data/Textures.cnt')
    if args.language=='pt':replace_clock_copy(ptvignette,root/'Data/Vignette.cnt')
    if args.language=='cs':
        replace_clock_copy(cz['Data/Textures.cnt'],root/'Data/Textures.cnt')
        replace_clock_copy(cz['Data/Vignette.cnt'],root/'Data/Vignette.cnt')
    # Make unique language directories discoverable even through guest directory enumeration.
    # Copy only missing files into the temporary launch tree; runtime regional routing remains authoritative.
    sound=root/'Data/World/Sound'
    if not sound.is_dir():raise RuntimeError('Missing boot sound directory')
    existing={p.relative_to(sound).as_posix().casefold() for p in sound.rglob('*') if p.is_file()}
    for rr in ('pl','uk','nordic'):
        rs=pack/'regions'/rr/'Data/World/Sound'
        if not rs.is_dir():raise RuntimeError('Missing regional sound directory '+rr)
        for f in rs.rglob('*'):
            if not f.is_file():continue
            rel=f.relative_to(rs);key=rel.as_posix().casefold()
            if key in existing:continue
            dest=sound/rel;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(f,dest);existing.add(key)
    print('[114I] BOOT_GRAPH',graph_region,'requested_region=',region,'full_nordic=',int(args.full_nordic),flush=True)
    launcher=region_launcher((run/'run.sh').read_text(encoding='utf-8'),base/'Original',root)
    for n in ('overlay','compat_c'):launcher=one(launcher,'"'+str(run/n)+'"',shlex.quote(str(out/n)))
    if args.gdb:
        target='"'+str(run/'donald_recomp_renderer106d1')+'"'
        if launcher.count(target)!=1:raise RuntimeError('GDB launcher anchor mismatch')
        gdb=shutil.which('gdb')
        if not gdb:raise RuntimeError('Install GDB: sudo dnf install gdb')
        commands=['set confirm off','set pagination off','set disable-randomization off','set startup-with-shell off','handle SIGSEGV SIGBUS SIGABRT SIGILL SIGFPE stop print pass','run','info threads','p $_siginfo','bt 32','info registers','info symbol $pc','x/12i $pc','thread apply all bt 8']
        cmd=[gdb,'--nx','--quiet','--batch','--return-child-result']
        for c in commands:cmd.extend(['-ex',c])
        launcher=launcher.replace(target,shlex.join(cmd+['--args'])+' '+target,1)
    runner=out/'run.sh';runner.write_text(launcher, encoding='utf-8')
    set_flags();env=os.environ.copy();env.update(ENV);env.update(DONALD_114H_BOOT=(args.language if args.language in ('pt','ru','cs') else region),DONALD_114I_FULL_NORDIC=str(int(args.full_nordic)),DONALD_114G_PACK=str(pack),DONALD_114F_BANK=str(bank),DONALD_114F_LANGUAGE=args.language,DONALD_RESOLUTION=args.res)
    for row in AUDIO117:check117_wav(run/'fmv117'/(row[0]+'.wav'),row)
    env.update(DONALD_117B_UBISOFT=str(run/'fmv117/ubisoft.wav'),DONALD_117B_GAMEOVER=str(run/'fmv117/gameover.wav'))
    uk=run/'fmv117/uk/GameOver.avi'
    if audio117_sha(uk)!=json.loads((uk.parent/'manifest.json').read_text(encoding='utf-8'))['sha256']:raise RuntimeError('117C: UK video hash mismatch')
    env['DONALD_117C_GAMEOVER_UK']=str(uk)
    font,font_source=warning116_font(base,pack,out,args)
    env.update(DONALD_116B_WARNING=str(int(not args.skip_warning)),DONALD_116B_SECONDS=str(args.warning_seconds),DONALD_116B_FONT=str(font) if font else '',DONALD_116B_FONT_SOURCE=font_source)
    env['DONALD_118S_RU_CNT']=str(ruclock)
    env['DONALD_118S_RU_VOICES']=str(ruvoice)
    env['DONALD_118H_PT_CNT']=str(ptclock)
    env['DONALD_118X_PT_VIGNETTE']=str(ptvignette)
    env.update(DONALD_119B_CZ_TEXTURES=str(cz['Data/Textures.cnt']),DONALD_119B_CZ_VIGNETTE=str(cz['Data/Vignette.cnt']),DONALD_119B_CZ_GAMEOVER=str(cz['Donald/GameOver.avi']),DONALD_119D_CS_SUB_ROOT=str(cs_sub))
    (out/'czech119b.json').write_text(json.dumps(dict(bank_sha256=CZ119B_BANK_SHA,assets={k:{'file':str(v),'sha256':CZ119B_HASHES[k]} for k,v in cz.items()},graph='pl',credits_sna='pl_pending_analysis',fmv='PS2 MKV + English audio + Czech ASS; original Czech GameOver AVI',options='ASCII Czech'),indent=2)+'\n', encoding='utf-8')
    env['DONALD_118K_VOICES']=str(prepare118k_voices(base,out))
    for key in ('DONALD_118J_BR_GRAPH','DONALD_118I_BR_SOUND'):env.pop(key,None)
    if clock:env['DONALD_115D_CLOCK_CNT']=str(clock)
    else:env.pop('DONALD_115D_CLOCK_CNT',None)
    log=out/'game.log';trace=Trace(args.res);start=time.monotonic();events=[];interrupted=False
    print('[114J] REPORT',out,'startup_assets=',args.asset_region,'initial=',args.language,'native_cnt_switch=1',flush=True)
    with log.open('wb') as dst,log.open('r',encoding='utf8',errors='replace') as src:
        proc=subprocess.Popen(['bash',str(runner)],env=env,stdout=dst,stderr=subprocess.STDOUT,start_new_session=True)
        pending=''
        def drain(final=False):
            nonlocal pending
            pending+=src.read();lines=pending.split('\n');pending=lines.pop()
            if final and pending:lines.append(pending);pending=''
            for l in lines:
                trace.feed(l)
                if l.startswith(('[114F]','[114G]','[114H]','[114I]','[114J]','[115D]','[115E]','[116B]','[117B]','[117C]','[118F]','[118G]','[118H]','[118K]','[118S]','[118X]','[119B]','[119D]','[FMV104C] AUDIO READY','[FMV104C] AUDIO STOP','[FMV104C] AUDIO FAILED','[FMV104B] BEGIN','[FMV104D] SUB','[FMV104C] AUDIO SELECT')):events.append(l);print(l,flush=True)
        try:
            while proc.poll() is None:drain();time.sleep(.2)
        except KeyboardInterrupt:interrupted=True;stop(proc)
        finally:stop(proc);drain(True)
    row=trace.row(args.display,result(proc.returncode,trace,'USER_STOP' if interrupted else None),proc.returncode,time.monotonic()-start,log)
    (out/'summary.json').write_text(json.dumps(dict(row,asset_region=args.asset_region,initial_language=args.language,events=events,process_launches=1,boot_graph=graph_region,full_nordic=args.full_nordic,gdb=args.gdb),indent=2)+'\n', encoding='utf-8')
    import zipfile
    archive=out/'report119d.zip'
    with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
        for f in (log,out/'summary.json',out/'clock115d.json',out/'font116b.json',out/'pt118f.json',out/'voices118k.json',out/'ru118s.json',out/'vignette118x.json',out/'czech119b.json',cs_sub/'manifest.json',cs_sub/'intro_cs.ass',cs_sub/'ending_cs.ass'):z.write(f,('subtitles119d/'+f.name) if f.parent==cs_sub else f.name)
        z.write(run/'fmv117/manifest.json','audio117.json')
        z.write(run/'fmv118r/manifest.json','movies118r.json')
        for n in ('manifest.json','pl-preview.png','uk-preview.png'):z.write(run/'fmv117/uk'/n,'gameover/'+n)
        for f in (run/'localization114f.c',run/'path114g.c',run/'fmv114g.c',run/'menu115d.c',run/'controls113c.inc',run/'build.sh'):z.write(f,'source/'+f.name)
    print('[119D] ARCHIVE',archive,flush=True)

FMV_LANGS=('eng','fra','spa','ita','deu','nld','swe','dan','nor','fin')
FMV_TITLES=('English','Français','Español','Italiano','Deutsch','Nederlands','Svenska','Dansk','Norsk','Suomi')
NEW_LANGS={'fra','spa','ita','deu'}
def fmv_cmd(args):
    p=subprocess.run([str(x) for x in args],stdout=subprocess.PIPE,stderr=subprocess.PIPE)
    if p.returncode:raise RuntimeError(p.stderr.decode(errors='replace')[-3000:])
    return p.stdout

def fmv_probe(p):
    return json.loads(fmv_cmd(['ffprobe','-v','error','-show_streams','-of','json',p]))['streams']

def fmv_pcm(p,i):
    b=fmv_cmd(['ffmpeg','-nostdin','-v','error','-i',p,'-map',f'0:{i}','-ac','2','-ar','48000','-c:a','pcm_s16le','-f','s16le','-'])
    if not b:raise RuntimeError('Empty audio: '+str(p))
    return hashlib.sha256(b).hexdigest(),len(b)/192000

def fmv_video(p):
    return fmv_cmd(['ffmpeg','-nostdin','-v','error','-i',p,'-map','0:v:0','-c','copy','-f','hash','-hash','sha256','-']).decode().strip()

def fmv_tracks(p):
    tracks={}
    for st in fmv_probe(p):
        if st['codec_type']!='audio':continue
        tag=st.get('tags',{}).get('language','und').lower()
        if tag in tracks:raise RuntimeError('Duplicate audio tag '+tag+' in '+str(p))
        tracks[tag]=st
    return tracks

def prepare_movies(base,bank_report=None):
    for t in ('ffmpeg','ffprobe'):
        if not shutil.which(t):raise RuntimeError('Missing '+t)
    parent=base/'analysis/step115-fmv';parent.mkdir(parents=True,exist_ok=True)
    reports=sorted(parent.glob('banks115b.*/report.json'),key=lambda p:p.stat().st_mtime_ns,reverse=True)
    if not bank_report and not reports:raise RuntimeError('Run STEP115B first')
    report=(bank_report or reports[0]).resolve();data=json.loads(report.read_text(encoding='utf-8'))
    if data['errors']:raise RuntimeError('STEP115B contains errors')
    out=Path(tempfile.mkdtemp(prefix='movies115c.',dir=parent)); rows=[]
    for scene in ('intro','ending'):
        src=base/'assets/movies'/f'{scene}_tagged.mkv';dest=out/src.name
        existing=fmv_tracks(src)
        if set(existing)!=set(FMV_LANGS)-NEW_LANGS:raise RuntimeError('Unexpected original tracks: '+str(existing.keys()))
        cmd=['ffmpeg','-nostdin','-v','error','-n','-i',src];new={}; expected={}; maps=[]
        for lang in FMV_LANGS:
            if lang in NEW_LANGS:
                matches=[r for r in data['banks'] if r['scene']==scene and r['expected_language']==lang]
                if len(matches)!=1:raise RuntimeError('Missing or ambiguous bank '+scene+'/'+lang)
                r=matches[0];p=Path(r['flac']).resolve()
                if r['error'] or r['matches_english'] or r['matches_earlier_bank'] or not p.is_relative_to(report.parent.resolve()):raise RuntimeError('Invalid bank '+str(r))
                st=fmv_probe(p)
                if len(st)!=1 or st[0]['codec_type']!='audio' or st[0]['codec_name']!='flac':raise RuntimeError('Expected one FLAC '+str(p))
                h,d=fmv_pcm(p,st[0]['index'])
                if h!=r['pcm_sha256']:raise RuntimeError('Bank PCM mismatch '+str(p))
                idx=len(new)+1;new[lang]=p;cmd+=['-i',p];maps+=['-map',f'{idx}:a:0'];expected[lang]=(h,d)
            else:
                idx=existing[lang]['index'];maps+=['-map',f'0:{idx}'];expected[lang]=fmv_pcm(src,idx)
        if len({h for h,d in expected.values()})!=10:raise RuntimeError('Audio duplication in '+scene)
        # The original Dutch intro is 0.600 s shorter than English (audit115a).
        # Preserve it as-is; never trim, stretch or pad any track.
        for lang,(h,d) in expected.items():
            delta=d-expected['eng'][1]
            limit=0.75 if scene=='intro' and lang=='nld' else 0.5
            print(f'[115C] DURATION {scene}/{lang}: {d:.3f}s delta={delta:+.3f}s limit={limit:.2f}s',flush=True)
            if abs(delta)>limit:
                raise RuntimeError(f'Audio duration mismatch: {scene}/{lang} {d:.3f}s vs eng {expected["eng"][1]:.3f}s (delta={delta:+.3f}s)')
            if abs(delta)>0.5:
                print(f'[115C] WARNING existing {scene}/{lang} duration difference retained unchanged',flush=True)
        cmd+=['-map','0:v:0',*maps,'-map','0:s?','-map','0:t?','-map_metadata','0','-map_chapters','0','-c','copy']
        for i,(lang,title) in enumerate(zip(FMV_LANGS,FMV_TITLES)):
            cmd+= [f'-metadata:s:a:{i}',f'language={lang}',f'-metadata:s:a:{i}',f'title={title}',f'-disposition:a:{i}','default' if i==0 else '0']
        cmd+=[dest];fmv_cmd(cmd)
        if fmv_video(src)!=fmv_video(dest):raise RuntimeError('Video payload differs '+scene)
        actual=fmv_tracks(dest)
        if tuple(actual)!=FMV_LANGS:raise RuntimeError('Mux language order mismatch')
        for lang in FMV_LANGS:
            h,d=fmv_pcm(dest,actual[lang]['index'])
            if (h,d)!=expected[lang]:raise RuntimeError('Mux PCM mismatch '+scene+'/'+lang)
            rows.append(dict(scene=scene,language=lang,seconds=round(d,3),delta_vs_english_seconds=round(d-expected['eng'][1],3),pcm_sha256=h,stream=actual[lang]['index']))
        print('[115C] VERIFIED',dest,'10 audio tracks, unchanged video and PCM',flush=True)
    (out/'manifest.json').write_text(json.dumps(dict(bank_report=str(report),tracks=rows,language_identity='Bank slot mapping; verify by listening'),indent=2,ensure_ascii=False), encoding='utf-8')
    with zipfile.ZipFile(out/'report115c-movies.zip','w',zipfile.ZIP_DEFLATED) as z:z.write(out/'manifest.json','manifest.json')
    pointer=parent/'latest115c-movies.txt';tmp=pointer.with_suffix('.tmp');tmp.write_text(str(out)+'\n', encoding='utf-8');tmp.replace(pointer)
    return out

def movie_pack(base):
    parent=(base/'analysis/step115-fmv').resolve();p=Path((parent/'latest115c-movies.txt').read_text(encoding='utf-8').strip()).resolve()
    if p.parent!=parent or not p.name.startswith('movies115c.') or not all((p/n).is_file() for n in ('intro_tagged.mkv','ending_tagged.mkv','manifest.json')):raise RuntimeError('Invalid movie pack')
    return p



# Exact PCM16 mono identities from 118D, language confirmed by Whisper.
PT118G = (
    ('intro_tagged.mkv',400,2878932,'91ead0a45348e801ebfb4d37291d4fa267137863fc34ea39f07070c6b961dabb'),
    ('ending_tagged.mkv',800,3007685,'bcd80d05e4617c8300057a16e7f69f6b11a47217a95eabe3979d833859476341'),
)

def patch118g_fmv(s):
    s=one(s,'return id<10 ? tags[id] : "eng";', 'return id==11 ? "por" : id<10 ? tags[id] : "eng";')
    s=one(s,'if(choice==11 || (choice<0 && ptboot && !strcmp(ptboot,"pt"))) language=10;', 'if(choice==11 || (choice<0 && ptboot && !strcmp(ptboot,"pt"))) language=11;')
    return s

def pt118g_wav(base,bank,frames,sha):
    p=base/'analysis/step118-regions/audit118d.6mtnujwx/audio'/f'brasil_Bnk_{bank}'/'stream_1.wav'
    with wave.open(str(p),'rb') as w:
        if (w.getnchannels(),w.getsampwidth(),w.getframerate(),w.getnframes(),w.getcomptype())!=(1,2,22050,frames,'NONE'):
            raise RuntimeError('118G WAV format mismatch '+str(p))
        data=w.readframes(frames)
    if len(data)!=frames*2 or hashlib.sha256(data).hexdigest()!=sha:
        raise RuntimeError('118G WAV PCM mismatch '+str(p))
    return p

def mux118g(src,wav,dest):
    tracks=fmv_tracks(src)
    if set(tracks)!=set(FMV_LANGS):raise RuntimeError('118G expected exactly ten original tracks')
    before={tag:fmv_pcm(src,st['index']) for tag,st in tracks.items()}
    pt=fmv_pcm(wav,0)
    delta=pt[1]-before['eng'][1]
    if abs(delta)>0.75:raise RuntimeError(f'118G unexpected PT duration difference: {delta:+.3f}s')
    if any(pt[0]==v[0] for v in before.values()):raise RuntimeError('118G PT duplicates existing audio')
    # Lossless new FLAC track, existing streams copied without re-encoding.
    fmv_cmd(['ffmpeg','-nostdin','-v','error','-n','-i',src,'-i',wav,'-map','0','-map','1:a:0','-map_metadata','0','-map_chapters','0','-c','copy','-c:a:10','flac','-metadata:s:a:10','language=por','-metadata:s:a:10','title=Português (Brasil)','-disposition:a:10','0',dest])
    actual=fmv_tracks(dest)
    if set(actual)!=set(FMV_LANGS)|{'por'}:raise RuntimeError('118G output tag mismatch')
    if fmv_video(src)!=fmv_video(dest):raise RuntimeError('118G video payload mismatch')
    for tag,expected in {**before,'por':pt}.items():
        if fmv_pcm(dest,actual[tag]['index'])!=expected:raise RuntimeError('118G PCM mismatch '+tag)
    # Verify native-rate PCM too; canonical comparison alone is not sufficient.
    raw=fmv_cmd(['ffmpeg','-nostdin','-v','error','-i',dest,'-map',f"0:{actual['por']['index']}",'-acodec','pcm_s16le','-f','s16le','-'])
    with wave.open(str(wav),'rb') as w:
        if raw!=w.readframes(w.getnframes()):raise RuntimeError('118G native PCM mismatch')
    return dict(file=dest.name,sha256=audio117_sha(dest),source_sha256=audio117_sha(src),video_payload=fmv_video(dest),audio_tracks=11,unchanged_original_tracks=10,pt_seconds=pt[1],delta_vs_english=delta,pt_native_pcm_sha256=hashlib.sha256(raw).hexdigest())

def prepare118g_movies(base,run):
    original=movie_pack(base);out=run/'fmv118g';out.mkdir()
    rows=[]
    for name,bank,frames,sha in PT118G:
        wav=pt118g_wav(base,bank,frames,sha)
        row=mux118g(original/name,wav,out/name);row['bank']=bank;rows.append(row)
        print('[118G] VERIFIED',name,'bank',bank,'11 tracks, video/PCM unchanged',flush=True)
    (out/'manifest.json').write_text(json.dumps(dict(tracks=rows,language='por',identity='Whisper pt: intro 98.83%, ending 99.67%'),ensure_ascii=False,indent=2)+'\n', encoding='utf-8')
    return out

def verify118g_movies(run):
    out=run/'fmv118g';rows=json.loads((out/'manifest.json').read_text(encoding='utf-8'))['tracks']
    if len(rows)!=2 or {r['file'] for r in rows}!={r[0] for r in PT118G}:raise RuntimeError('118G manifest mismatch')
    for row in rows:
        if audio117_sha(out/row['file'])!=row['sha256']:raise RuntimeError('118G movie hash mismatch')
    return out


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--project',type=Path,default=Path.home()/'Projekty/DonaldPCRecomp');p.add_argument('--install',action='store_true');p.add_argument('--full-nordic',action='store_true',help='Diagnostic: use original Nordic serialized level data');p.add_argument('--gdb',action='store_true',help='Capture native crash backtrace');p.add_argument('--language',choices=list(LANGUAGES),default='en');p.add_argument('--res',choices=MODES,default='1920x1200');p.add_argument('--display',choices=['window','fullscreen'],default='fullscreen');p.add_argument('--inventory',type=Path);p.add_argument('--output',type=Path,default=Path.home()/'Pobrane');p.add_argument('--warning-flip-y',action='store_true',help='Diagnostic: interpret GF rows as top-down');p.add_argument('--warning-seconds',type=int,default=20,choices=range(5,121),metavar='5-120');p.add_argument('--skip-warning',action='store_true');args=p.parse_args();base=args.project.expanduser().resolve()
    stage=(base/'analysis/step106-opengl').resolve()
    run=install119b(base,args) if args.install else Path((stage/'latest119d.txt').read_text(encoding='utf-8').strip()).resolve()
    if run.parent!=stage or not run.name.startswith('integration119d.'):raise RuntimeError('Unexpected checkpoint')
    if not (run/'donald_recomp_renderer106d1').is_file():raise RuntimeError('119D executable missing')
    print('[119D] Using compiled 119D; normalized Russian voices retained',flush=True)
    routing=(run/'path114g.c').read_text(encoding='utf-8')
    if 'DONALD_118X_PT_VIGNETTE' not in routing or 'DONALD_118S_RU_VOICES' not in routing or 'join_component(v,sizeof v,NULL,name,strlen(name))' not in routing:raise RuntimeError('Unexpected 118S voice routing')
    ENV["DONALD_FMV_115C_ROOT"]=str(verify118s_movies(run/'fmv118r'))
    session(base,run,args)
if __name__=='__main__':main()
