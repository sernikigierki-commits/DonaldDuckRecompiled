"""Create an isolated119W fixture using original preflight and graph constructors.
Imports/copies remain private; never runs the Linux engine or writes installed state.
"""
import json,os,shutil,sys
from pathlib import Path
W=Path(__file__).resolve().parents[1];root=W/'out/fixture120D1';v=root/'version';u=v/'unified119u'
sys.dont_write_bytecode=True;sys.path.insert(0,str(v));import core as c;import unified119u as g
plan=json.loads((u/'plan.json').read_text());editions=set(plan['editions']);base=plan['base'];selected=base;code='en'
for e in sorted(editions):
 p=v/'profiles'/e;b=v/'profiles'/json.loads((p/'source.json').read_text())['base_edition'] if e=='ru' else p;c.runtime119t_preflight(v,p,b,e)
game=root/'game';pack=root/'pack'
if not game.exists():g.build_boot(v,u,game,editions,base)
if not pack.exists():
 western=next((e for e in ('uk','usa') if e in editions),None)
 for region,e in {'uk':western or base,'pl':'pl' if 'pl' in editions else base,'nordic':'nordic' if 'nordic' in editions else base}.items():shutil.copytree(v/'profiles'/e/'game/Data',pack/'regions'/region/'Data')
overlay=root/'state/overlay';compat=root/'state/compat_c';opts=overlay/'Data/Options';opts.mkdir(parents=True,exist_ok=True);(overlay/'Data/SaveGame').mkdir(exist_ok=True)
for n,t in [('resolution108.cfg','640 480\n'),('fullscreen108.cfg','0 0\n')]:
 q=opts/n
 if not q.exists():q.write_text(t)
c.install_audio_ini(v,overlay)
if not compat.exists():shutil.copytree(v/'compat-template',compat)
for q in ('WINDOWS/UbiSoft','WINDOWS/TEMP'):(compat/q).mkdir(parents=True,exist_ok=True)
# Wine-only host path conversion. Production Windows launcher uses real drive paths.
def win(p):return 'Z:'+str(Path(p).resolve())
env=json.loads((v/'launch-env.json').read_text());env.update(DONALD_114F_BANK=win(v/'text.bin'),DONALD_114F_LANGUAGE=code,DONALD_119I_MASK=str(sum(1<<c.ORDER.index(x) for x in plan['codes'])),DONALD_119U_CURRENT=win(root/'state/language.txt'),DONALD_114H_BOOT='uk',DONALD_AUDIO105_ROOT=win(v/'profiles'/base/'audio105'),DONALD_COMPAT_C=win(compat),DONALD_SAVE_OVERLAY=win(overlay),DONALD_FMV_ROOT=win(u/'movies'),DONALD_FMV_115C_ROOT=win(u/'movies'),DONALD_116B_WARNING='1',DONALD_116B_SECONDS='5',DONALD_116B_FONT=win(v/'profiles'/selected/'warning116b.glyphs'),DONALD_116B_FONT_SOURCE='original-gf8888',DONALD_ORIGINAL_DIR=win(game),DONALD_CD_ROOT=win(game),DONALD_114G_PACK=win(pack),DONALD_119W_GRAPH=base,DONALD_114I_FULL_NORDIC='0')
for e in editions:env['DONALD_119U_MOVIE_'+str(g.REGIONS[e])]=win(v/'profiles'/e/'movies')
for e,key in [('pl','DONALD_FMV_SUB_ROOT'),('cz','DONALD_119D_CS_SUB_ROOT')]:env[key]=win(v/'profiles'/e/'subtitles') if e in editions else ''
for rid,key in [(0,'DONALD_115D_CLOCK_CNT'),(2,'DONALD_119V_NORDIC_CNT'),(3,'DONALD_118H_PT_CNT'),(4,'DONALD_118S_RU_CNT'),(5,'DONALD_119B_CZ_TEXTURES')]:env[key]=win(u/'archives'/str(rid)/'Textures.cnt')
for rid,key in [(3,'DONALD_118X_PT_VIGNETTE'),(5,'DONALD_119B_CZ_VIGNETTE')]:env[key]=win(u/'archives'/str(rid)/'Vignette.cnt')
env.update(DONALD_118K_VOICES=win(u/'pt-voices'),DONALD_118S_RU_VOICES=win(v/'profiles/ru/ru-voices'))
a0=u/'archives/0';a2=u/'archives/2';env['DONALD_119V_SHARED_CNT']='1' if all(c.sha(a0/n)==c.sha(a2/n) for n in ('Textures.cnt','Vignette.cnt')) else '0'
western=next((e for e in ('uk','usa') if e in editions),None)
for rid,e in [(0,western),(1,'pl'),(2,'nordic'),(3,'br'),(4,western),(5,'cz')]:env['DONALD_119W_VOICE_'+str(rid)]=win(v/'profiles'/e/'game/Data/World/Sound') if e in editions else ''
(root/'env.json').write_text(json.dumps(env,indent=2)+'\n')
print('Prepared private boot fixture',root,'graph',base,'languages',len(plan['codes']))
