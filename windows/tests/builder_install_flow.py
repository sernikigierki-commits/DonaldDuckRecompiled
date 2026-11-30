"""Exercise the production Qt button -> QProcess worker -> publication path."""
import argparse,json,sys,time
from pathlib import Path
from PySide6.QtWidgets import QApplication
from PySide6.QtCore import QTimer,QProcess
from setup_gui import Setup
import core
p=argparse.ArgumentParser();p.add_argument('job',type=Path);a=p.parse_args();job=json.loads(a.job.read_text(encoding='utf-8'))
app=QApplication([]);window=Setup();window.show();window.target=job['target'];window.dest.setText(job['target'])
window.english.setCurrentIndex(1 if 'usa' in job['discs'] else 0)
window.selected={('english' if e in ('uk','usa') else e):path for e,path in job['discs'].items()};window.refresh()
assert window.go.isEnabled()
start=time.monotonic();window.go.click()
def inspect():
 if window.proc.state()!=QProcess.ProcessState.NotRunning:return
 try:
  assert window.proc.exitCode()==0,(window.proc.exitCode(),window.console.toPlainText()[-4000:])
  assert window.launch.isVisible(),window.status.text()
  m,v=core.active_version(Path(job['target']));assert set(m['editions'])==set(job['discs'])
  assert len(m['enabled'])==job['languages']
  window.grab().save(str(Path(job['capture'])))
  print('PASS: real Qt Install button, QProcess worker, log, committed installation, languages',m['enabled'],'elapsed',time.monotonic()-start,flush=True)
  timer.stop();window.close();app.exit(0)
 except BaseException:
  import traceback;traceback.print_exc();timer.stop();window.close();app.exit(1)
timer=QTimer();timer.timeout.connect(inspect);timer.start(500)
raise SystemExit(app.exec())
