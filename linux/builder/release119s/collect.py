#!/usr/bin/env python3
"""Collect exact engine and video-only assets from installed 119D; no game data copied."""
import argparse, json, os, re, shlex, shutil, subprocess, tempfile, traceback
from pathlib import Path
import core
ROOT=Path(__file__).resolve().parent

def patch_native(l,k):
    old_loc=k.patch_loc;old_menu=k.patch_menu
    def loc(s):
        s=l.patch_single_loc(type('X',(),{'patch_loc':staticmethod(old_loc),'one':staticmethod(k.one)}),s)
        s=k.one(s,'static atomic_int missing119i=-1;',r'''static atomic_int missing119i=-1;
static atomic_int restart119s=0;
int region119s_restart_notice(void){return atomic_load(&restart119s);}
static void persist119s(const char *key,const char *code){
 const char *p=getenv(key);if(!p||!*p)return;
 FILE *f=fopen(p,"wb");if(!f)return;fprintf(f,"%s\n",code);fclose(f);
}
''')
        s=k.one(s,'  atomic_store(&missing119i,(int)choice);atomic_store(&until119i,now119i()+5000);','  atomic_store(&restart119s,0);atomic_store(&missing119i,(int)choice);atomic_store(&until119i,now119i()+5000);')
        s=k.one(s,' if(f114_ids[choice]>=MEM8(0x5AEEC9))return f114_ids[f114_active];',r''' const char *pm=getenv("DONALD_119S_PROFILE_MASK");
 if(pm && !(strtoul(pm,NULL,10)&(1u<<choice))){
  /* Never discard progress from pause. Main menu switches whole serialized graph. */
  if(style){atomic_store(&restart119s,1);atomic_store(&missing119i,(int)choice);atomic_store(&until119i,now119i()+5000);return f114_ids[f114_active];}
  const char *req=getenv("DONALD_119S_REQUEST");if(!req||!*req)return f114_ids[f114_active];
  FILE *f=fopen(req,"wb");if(!f)return f114_ids[f114_active];
  int n=fprintf(f,"%s\n",f114_codes[choice]);int rc=fclose(f);
  if(n<0||rc)return f114_ids[f114_active];
  fprintf(stderr,"[119S] PROFILE_SWITCH %s -> %s\n",f114_codes[f114_active],f114_codes[choice]);fflush(stderr);exit(119);
 }
 if(f114_ids[choice]>=MEM8(0x5AEEC9))return f114_ids[f114_active];
 persist119s("DONALD_119S_CURRENT",f114_codes[choice]);''')
        return k.one(s,'"RUSSIAN FARGUS","CZECH"','"RUSSIAN FARGUS + UK/USA","CZECH"')
    def menu(s):
        s=old_menu(s)
        s=k.one(s,'extern int region119i_notice(void);','extern int region119i_notice(void);\nextern int region119s_restart_notice(void);')
        return k.one(s,' snprintf(lines[3],96,"%s",region119i_code((unsigned)missing));',r''' snprintf(lines[3],96,"%s",region119i_code((unsigned)missing));
 if(region119s_restart_notice()){
  snprintf(lines[0],96,"REGIONAL LANGUAGE");snprintf(lines[1],96,"CHANGE IN MAIN MENU");snprintf(lines[2],96,"RETURN TO MAIN MENU");
 }''')
    k.patch_loc=loc;k.patch_menu=menu

def collect(project,dest):
    project=project.resolve(strict=True);dest=dest.resolve()
    if dest.exists():raise ValueError('Output already exists; use a fresh directory')
    l,f,g,k,d=core.helpers();old=Path((project/'analysis/step106-opengl/latest119d.txt').read_text().strip()).resolve(strict=True)
    if old.parent!=(project/'analysis/step106-opengl').resolve() or not old.name.startswith('integration119d.'):raise ValueError('Wrong checkpoint')
    work=Path(tempfile.mkdtemp(prefix='collect119s-',dir=project/'analysis/step119-install'))
    print('[119S] collecting into',dest,'work',work,flush=True)
    try:
        patch_native(l,k);run=k.clone_engine(d,project,work,full=False)
        dest.mkdir(parents=True);(dest/'engine').mkdir();(dest/'assets/movies').mkdir(parents=True);(dest/'assets/subtitles').mkdir();(dest/'patches').mkdir();(dest/'tools').mkdir()
        for name in ('core.py','regional.py','delta.py','setup_gui.py','README.txt','requirements.txt','collect.py','start-builder.sh'):
            shutil.copy2(ROOT/name,dest/name)
        exe=dest/'engine/donald';shutil.copy2(run/'donald_recomp_renderer106d1',exe);exe.chmod(0o755)
        # Capture exact static runtime flags from the existing launcher; dynamic paths are assigned at launch.
        d.set_flags();env=dict(d.ENV);env.pop('DONALD_EGL_DEVICE',None);env.pop('__NV_PRIME_RENDER_OFFLOAD',None);env.pop('__GLX_VENDOR_LIBRARY_NAME',None)
        s=(run/'run.sh').read_text();
        # Include simple scalar launcher settings only. Never retain paths or environment secrets.
        for m in re.finditer(r'(?<![\w$])((?:DONALD_|HLE_)[A-Z0-9_]+)=(?:"([A-Za-z0-9_.-]+)"|([A-Za-z0-9_.-]+)(?=\s|$))',s):
            key=m[1];val=m[2] or m[3]
            if key not in env and not key.endswith(('_ROOT','_DIR','_OVERLAY','_CNT','_BANK','_FONT','_VOICES')):env[key]=val
        env.update(DONALD_RENDERER_DLLMAIN='1',DONALD_VISIBLE='1',DONALD_CD_LABEL='DONALD')
        core.write_json(dest/'engine/launch-env.json',env)
        # No previous overlay/savegame or guest DLL is shipped. Recreate C: template from the generated INI only.
        ini=run/'compat_c/WINDOWS/UbiSoft/ubi.ini'
        if not ini.is_file():raise ValueError('Missing compatibility ini')
        b=ini.read_bytes()
        if len(b)>65536 or str(project).encode() in b or str(Path.home()).encode() in b:raise ValueError('Compatibility ini contains local paths; inspect before packaging')
        p=dest/'engine/compat-template/WINDOWS/UbiSoft/ubi.ini';p.parent.mkdir(parents=True);p.write_bytes(b)
        for scene in ('intro','ending'):
            src=l.hd_video(project,g,scene);out=dest/'assets/movies'/f'{scene}.mkv'
            g.cmd('ffmpeg','-nostdin','-v','error','-n','-i',src,'-map','0:v:0','-c:v','copy','-an','-sn','-dn','-map_metadata','-1','-map_chapters','-1',out)
            streams=g.streams(out)
            if len(streams)!=1 or streams[0]['codec_type']!='video' or g.vhash(out)!=g.PS2_HASH[scene]:raise ValueError('Video-only verification failed '+scene)
            core.log('VIDEO_ONLY',scene,out.stat().st_size,g.vhash(out))
        for code in ('pl','cs'):
            for scene in ('intro','ending'):
                src=project/'assets/subtitles'/f'{scene}_{code}.srt'
                if not src.is_file() and code=='cs':src=project/'assets/subtitles'/('IntroGame czech.srt' if scene=='intro' else 'EndGame czech.srt')
                if not src.is_file():raise ValueError('Missing SRT '+str(src))
                text=src.read_bytes().decode('utf-8-sig');(dest/'assets/subtitles'/f'{scene}_{code}.srt').write_text(text,encoding='utf-8')
        for name in ('Instbg.bmp','INSTALL.WAV'):
            matches=[p for p in (project/'builder').iterdir() if p.is_file() and p.name.casefold()==name.casefold()]
            if len(matches)!=1:raise ValueError('Missing or ambiguous builder asset '+name)
            shutil.copy2(matches[0],dest/'assets'/name)
        delta=project/'analysis/step119-install/compat119n/nordic.json';a=json.loads(delta.read_text())
        if (a.get('source_sha256'),a.get('target_sha256'))!=('81f94cf49e919dacc0f3749b4fee4b0e46f757c28902a2f20fec8d1a2cbb4403','65fe939169facfff95fb928ab5921e7420f1708777cba18e188bccc563087f3f'):raise ValueError('Wrong Nordic compatibility patch')
        shutil.copy2(delta,dest/'patches/nordic.json')
        vgm=g.find_vgm(project,None);shutil.copy2(vgm,dest/'tools/vgmstream-cli');(dest/'tools/vgmstream-cli').chmod(0o755)
        # Audit dependencies and only package the explicitly selected engine, builder assets and tools.
        libs={}
        for p in (exe,dest/'tools/vgmstream-cli'):
            x=subprocess.run(['ldd',str(p)],capture_output=True,text=True);libs[p.name]=x.stdout+x.stderr
            if 'not found' in libs[p.name]:raise ValueError('Unresolved shared libraries for '+p.name)
        core.write_json(dest/'engine/dependencies.json',libs)
        # Validate both subtitle conversions before publishing the package manifest.
        for e in ('pl','cz'):
            with tempfile.TemporaryDirectory(dir=work) as td:l.prepare_subs(dest,Path(td),e,g)
        files={p.relative_to(dest).as_posix():core.sha(p) for p in sorted(dest.rglob('*')) if p.is_file()}
        core.write_json(dest/'bundle.json',{'schema':1,'build':'119S-alpha','platform':'linux-x86_64','files':files,'video_audio_tracks':0,'notes':'No PC ISO, extracted Data, prebuilt language bank or game audio included.'})
        core.bundle_verify(dest);core.log('BUNDLE_READY',dest,len(files),'files',sum(p.stat().st_size for p in dest.rglob('*') if p.is_file()),'bytes')
    except BaseException:
        core.log('COLLECT_FAILED',work);raise
    finally:
        # Source diagnostics remain local and are not bundled.
        core.log('COLLECT_LOGS',work)
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--project',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
    collect(a.project,a.output)
