from pathlib import Path
from PySide6.QtWidgets import QApplication
from PySide6.QtCore import QTimer,QUrl
from PySide6.QtMultimedia import QMediaDevices,QSoundEffect
app=QApplication([]);devices=QMediaDevices.audioOutputs();print('devices',[(x.description(),x.isDefault(),x.isNull()) for x in devices],flush=True)
s=QSoundEffect();s.statusChanged.connect(lambda:print('status',s.status(),s.source().toString(),flush=True));s.playingChanged.connect(lambda:print('playing',s.isPlaying(),flush=True))
p=Path('app/assets/INSTALL.WAV').resolve();print('path',p,p.exists(),flush=True)
s.setSource(QUrl.fromLocalFile(str(p)));s.setLoopCount(-2);s.play();QTimer.singleShot(5000,app.quit);app.exec()
print('final',s.status(),s.isPlaying(),flush=True)
raise SystemExit(0 if s.isPlaying() else 1)
