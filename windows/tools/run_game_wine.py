"""Bounded run of the actual native engine against the isolated119W fixture."""
import argparse,json,os,subprocess,sys
from pathlib import Path
W=Path(__file__).resolve().parents[1];p=argparse.ArgumentParser();p.add_argument('--bundle',type=Path,required=True);p.add_argument('--log',type=Path,required=True);p.add_argument('--seconds',default=30,type=int);p.add_argument('--input');p.add_argument('--driver-keys',type=Path);p.add_argument('--capture',type=Path);a=p.parse_args()
fixture=W/'out/fixture120D1';env={k:v for k,v in os.environ.items() if not k.startswith('DONALD_')};env.update(json.loads((fixture/'env.json').read_text()));env.update(WINEPREFIX=str(W/'wine-prefix'),WINEDEBUG='-all',WINEDLLOVERRIDES='mscoree,mshtml=d')
if a.input:env['DONALD_INPUT_FILE']=a.input
if a.capture:
 a.capture.mkdir(parents=True,exist_ok=True);env['DONALD_CAPTURE_DIR']='Z:'+str(a.capture.resolve());env['DONALD_CAPTURE_EVERY_MS']='3000'
exe=a.bundle.resolve()/'DonaldRecompiled.exe';game=fixture/'game'
cmd=[sys.executable,str(W/'tools/run_bounded.py'),'--output',str(a.log),'--seconds',str(a.seconds),'--cwd',str(game),'--','wine',str(exe),'Z:'+str(game/'Donald.exe')]
driver=None;driverlog=None
if a.driver_keys:
 driverlog=a.log.with_suffix('.input.log').open('xb')
 driver=subprocess.Popen(['wine',str(W/'out/windows-game/dpc_game_input_driver.exe'),'Z:'+str(a.driver_keys.resolve())],env=env,stdout=driverlog,stderr=subprocess.STDOUT)
try:rc=subprocess.call(cmd,env=env)
finally:
 if driver:
  try:driver.wait(timeout=5)
  except subprocess.TimeoutExpired:driver.terminate();driver.wait()
  driverlog.close()
  a.log.with_suffix('.input.json').write_text(json.dumps({'process_returncode':driver.returncode}))
raise SystemExit(rc)
