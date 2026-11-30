"""One bounded subprocess; complete combined log and actual return code. No pipes."""
import argparse,datetime,json,os,signal,subprocess,time
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);p.add_argument('--seconds',type=float,default=60);p.add_argument('--cwd',type=Path);p.add_argument('command',nargs=argparse.REMAINDER);a=p.parse_args();cmd=a.command
if cmd and cmd[0]=='--':cmd=cmd[1:]
a.output.parent.mkdir(parents=True,exist_ok=True);start=time.monotonic();timed=False
with a.output.with_suffix('.log').open('xb') as f:
 proc=subprocess.Popen(cmd,cwd=a.cwd,stdout=f,stderr=subprocess.STDOUT,start_new_session=True)
 try:proc.wait(timeout=a.seconds)
 except subprocess.TimeoutExpired:
  timed=True;os.killpg(proc.pid,signal.SIGTERM)
  try:proc.wait(timeout=3)
  except subprocess.TimeoutExpired:os.killpg(proc.pid,signal.SIGKILL);proc.wait()
r={'command':cmd,'cwd':str(a.cwd),'timeout_seconds':a.seconds,'timed_out':timed,'process_returncode':proc.returncode,'elapsed_seconds':time.monotonic()-start,'ended_utc':datetime.datetime.now(datetime.timezone.utc).isoformat()}
with a.output.with_suffix('.json').open('x') as f:json.dump(r,f,indent=2)
print(json.dumps(r));raise SystemExit(0 if proc.returncode==0 else 1)
