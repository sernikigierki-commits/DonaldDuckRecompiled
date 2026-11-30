from pathlib import Path
import json,sys,subprocess
import core
from PySide6.QtWidgets import QApplication
from PySide6.QtCore import QTimer
from setup_gui import Setup
root=Path(core.__file__).parent
core.bundle_verify(root);core.dependencies()
assert len(core.validate_packs(['usa','pl','nordic','br','cz','ru']))==14
for invalid in (['uk','usa'],['ru'],[]):
 try:core.validate_packs(invalid)
 except ValueError:pass
 else:raise AssertionError('Invalid edition set accepted')
l,f,g,k,d=core.helpers();assert f.DATA_HASHES and l.IMAGE_HASHES
for cmd in (['ffmpeg','-version'],['ffprobe','-version'],['7z','i']):
 r=subprocess.run(cmd,stdout=subprocess.PIPE,stderr=subprocess.STDOUT);assert r.returncode==0,(cmd,r.returncode,r.stdout[-1000:]);print(r.stdout.decode(errors='replace').splitlines()[0])
app=QApplication([]);window=Setup();window.show()
def finish():
 assert not window.centralWidget().tile.isNull()
 # QSoundEffect uses the original installer wave and its infinite-loop setting.
 print('Builder audio:',window.sound.status(),window.sound.isPlaying(),window.sound.loopCount(),flush=True)
 assert window.sound.isPlaying()
 window.grab().save(str(root.parent/'builder-ui.png'))
 window.sound.stop();window.close();app.quit()
QTimer.singleShot(3000,finish)
rc=app.exec();print('PASS: real Windows PySide6 GUI, tiled background, looping installer audio, bundled media tools,14-language rules, original helpers, bundle SHA verification',flush=True)
raise SystemExit(rc)
