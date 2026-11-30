from pathlib import Path
from PySide6.QtWidgets import QApplication
from PySide6.QtCore import QTimer,QUrl
from installer_music import InstallerMusic
import core
app=QApplication([]);m=InstallerMusic();m.setSource(QUrl.fromLocalFile(str(Path(core.__file__).parent/'assets/INSTALL.WAV')));m.setVolume(.28);m.setLoopCount(-2);m.play()
samples=[]
def sample():samples.append(m.sdl.SDL_GetQueuedAudioSize(m.device))
timer=QTimer();timer.setInterval(1000);timer.timeout.connect(sample);timer.start()
def finish():
 ok=m.isPlaying() and len(samples)>30 and any(b>a for a,b in zip(samples[2:],samples[3:])) and any(b<a for a,b in zip(samples,samples[1:]))
 print('queue samples:',samples,flush=True);print('PASS: native installer music consumed and loop refilled' if ok else 'FAIL: music loop',flush=True);m.close();app.exit(0 if ok else 1)
QTimer.singleShot(35000,finish);raise SystemExit(app.exec())
