"""Diagnose Wine/PySide QProcess teardown exit status, without touching game data."""
import sys
from PySide6.QtCore import QCoreApplication,QProcess,QTimer
app=QCoreApplication([]);proc=QProcess();proc.setProcessChannelMode(QProcess.ProcessChannelMode.MergedChannels)
def done(rc,status):
 print('child returncode',rc,'status',status,'output',bytes(proc.readAllStandardOutput()),flush=True)
 QTimer.singleShot(100,app.quit)
proc.finished.connect(done);proc.start(sys.executable,['-X','utf8','-c','print("native child ok")'])
rc=app.exec();print('parent eventloop returncode',rc,flush=True);raise SystemExit(rc)
