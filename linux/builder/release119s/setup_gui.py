#!/usr/bin/env python3
from pathlib import Path
import sys, os, time, json, traceback
from PySide6.QtCore import Qt,QProcess,QUrl,QTimer,QSize
from PySide6.QtGui import QPixmap,QPainter,QFont,QIcon,QTextCursor,QCursor
from PySide6.QtWidgets import (QApplication,QMainWindow,QWidget,QFrame,QVBoxLayout,QHBoxLayout,QLabel,QPushButton,QLineEdit,QFileDialog,QPlainTextEdit,QComboBox,QProgressBar,QMessageBox,QCheckBox,QGridLayout,QStackedWidget,QScrollArea,QSizePolicy,QLayout)
from PySide6.QtMultimedia import QSoundEffect
import core
import desktop122i
ROOT=Path(__file__).resolve().parent
SLOTS=[('english','English edition','EN · FR · DE · ES · IT'),('nordic','Nordic','NL · SV · DA · NO · FI'),('pl','Polish','PL'),('br','Brazilian','PT-BR'),('cz','Czech','CS'),('ru','Russian Fargus','RU · requires UK or USA')]
# 121M: native Linux music backend with Qt fallback.
class BuilderMusic:
    def __init__(self, parent):
        self.parent=parent; self.path=ROOT/'assets/INSTALL.WAV'
        self.proc=None; self.qt=None; self.enabled=False; self.epoch=0
        self.backends=[]; self.index=0
    def log(self, message):
        print('[121M MUSIC] '+str(message), file=sys.stderr, flush=True)
        self.parent.music.setToolTip(str(message))
    def play(self):
        if self.enabled: return
        self.enabled=True; self.epoch+=1
        self.backends=[]; self.index=0
        if not self.path.is_file():
            self.log('Missing '+str(self.path)); return
        import shutil
        ffplay=shutil.which('ffplay'); paplay=shutil.which('paplay')
        if ffplay:
            self.backends.append(('ffplay',ffplay,['-hide_banner','-loglevel','error','-nodisp','-autoexit','-loop','0','-volume','28',str(self.path)]))
        if paplay:
            self.backends.append(('paplay',paplay,['--volume=18350',str(self.path)]))
        self.start_backend()
    def start_backend(self):
        if not self.enabled: return
        if self.index>=len(self.backends):
            self.qt=QSoundEffect(self.parent)
            self.qt.statusChanged.connect(self.qt_status)
            self.qt.setLoopCount(-2); self.qt.setVolume(.28)
            self.qt.setSource(QUrl.fromLocalFile(str(self.path)))
            self.qt_status(); return
        name,program,args=self.backends[self.index]
        p=QProcess(self.parent); self.proc=p; started=time.monotonic()
        p.readyReadStandardError.connect(lambda: self.drain(p))
        p.started.connect(lambda: self.log('Backend started: '+name) if self.proc is p else None)
        p.errorOccurred.connect(lambda error: self.failed(p,name) if error==QProcess.ProcessError.FailedToStart else None)
        p.finished.connect(lambda code,status: self.finished(p,name,started,code,status))
        p.start(program,args)
    def drain(self,p):
        data=bytes(p.readAllStandardError()).decode('utf-8','replace').strip()
        if data and self.proc is p: self.log(data[-1000:])
    def failed(self,p,name):
        if self.proc is not p: return
        self.log(name+' failed to start: '+p.errorString())
        self.proc=None; p.deleteLater(); self.index+=1; self.start_backend()
    def finished(self,p,name,started,code,status):
        if self.proc is not p: return
        self.drain(p); self.proc=None; p.deleteLater()
        if not self.enabled: return
        if name=='paplay' and code==0 and status==QProcess.ExitStatus.NormalExit and time.monotonic()-started>=0.15:
            epoch=self.epoch
            QTimer.singleShot(0,lambda: self.start_backend() if self.enabled and self.epoch==epoch and self.proc is None else None)
        else:
            self.log(name+' exited (code '+str(code)+'); trying next backend')
            self.index+=1; self.start_backend()
    def qt_status(self):
        if not self.enabled or self.qt is None: return
        status=self.qt.status()
        if status==QSoundEffect.Status.Ready:
            self.log('Backend ready: QtMultimedia'); self.qt.play()
        elif status==QSoundEffect.Status.Error:
            self.log('All music backends failed; check WAV and audio output')
    def stop(self):
        self.enabled=False; self.epoch+=1
        if self.qt is not None:
            q=self.qt; self.qt=None; q.stop(); q.deleteLater()
        if self.proc is not None:
            p=self.proc; self.proc=None
            if p.state()!=QProcess.ProcessState.NotRunning:
                p.terminate()
                if not p.waitForFinished(700):
                    p.kill(); p.waitForFinished(1000)
            p.deleteLater()

class Tiled(QWidget):
    def __init__(self):
        super().__init__();self.tile=QPixmap(str(ROOT/'assets/Instbg.bmp'))
    def paintEvent(self,event):
        p=QPainter(self);p.fillRect(self.rect(),Qt.GlobalColor.darkYellow)
        if not self.tile.isNull():p.drawTiledPixmap(self.rect(),self.tile)
        p.end()
# 121O: adaptive builder layout
class AdaptiveLogo(QLabel):
    def __init__(self, pixmap):
        super().__init__()
        self.source_pixmap=pixmap
        self.setObjectName('recompLogo')
        self.setAlignment(Qt.AlignmentFlag.AlignCenter)
        self.setStyleSheet('background: transparent; border: none; padding: 0;')
        self.setSizePolicy(QSizePolicy.Policy.Ignored,QSizePolicy.Policy.Fixed)
        self.setFixedHeight(180)
    def sizeHint(self):
        return QSize(1,self.height())
    def minimumSizeHint(self):
        return QSize(1,self.height())
    def resizeEvent(self,event):
        super().resizeEvent(event)
        r=self.contentsRect()
        if r.width()>0 and r.height()>0:
            self.setPixmap(self.source_pixmap.scaled(r.size(),Qt.AspectRatioMode.KeepAspectRatio,Qt.TransformationMode.SmoothTransformation))

class AdaptiveScroll(QScrollArea):
    def __init__(self):
        super().__init__()
        self.brand=None
        self.setObjectName('adaptiveOuter')
        self.setWidgetResizable(True)
        self.setFrameShape(QFrame.Shape.NoFrame)
        self.setHorizontalScrollBarPolicy(Qt.ScrollBarPolicy.ScrollBarAsNeeded)
        self.setVerticalScrollBarPolicy(Qt.ScrollBarPolicy.ScrollBarAsNeeded)
        self.setMinimumSize(0,0)
        self.setSizePolicy(QSizePolicy.Policy.Ignored,QSizePolicy.Policy.Ignored)
    def update_logo(self):
        if self.brand is not None:
            h=max(120,min(220,round(self.viewport().height()*0.25),round(self.viewport().width()*0.38)))
            if self.brand.height()!=h:self.brand.setFixedHeight(h)
    def resizeEvent(self,event):
        super().resizeEvent(event)
        self.update_logo()

class Setup(QMainWindow):
    def __init__(self):
        super().__init__();self.setWindowTitle('Donald Duck Recompiled | Linux Builder 122J1');self.setMinimumSize(0,0)
        self.proc=None;self.logfile=None;self.installed=[];self.selected={};self.mode='install';self.target=''
        bg=Tiled();self.adaptive_scroll=AdaptiveScroll();self.setCentralWidget(self.adaptive_scroll);self.adaptive_scroll.setWidget(bg)
        # 122J1: one outer scroll area, centred width-limited content.
        shell=QHBoxLayout(bg);shell.setSizeConstraint(QLayout.SizeConstraint.SetMinimumSize);shell.setContentsMargins(0,0,0,0);shell.setSpacing(0)
        shell.addStretch(1)
        content=QWidget();content.setObjectName('builderContent');content.setMaximumWidth(1200);content.setSizePolicy(QSizePolicy.Policy.Expanding,QSizePolicy.Policy.Maximum)
        shell.addWidget(content,100,Qt.AlignmentFlag.AlignTop);shell.addStretch(1)
        outer=QVBoxLayout(content);outer.setSizeConstraint(QLayout.SizeConstraint.SetMinimumSize);outer.setContentsMargins(16,14,16,14);outer.setSpacing(10)
        # 121N: original user-supplied recomp logo
        logo_path=ROOT/'assets/recomp_logo.png'
        logo_pix=QPixmap(str(logo_path))
        if not logo_pix.isNull():
            brand=AdaptiveLogo(logo_pix)
            self.adaptive_scroll.brand=brand
            outer.addWidget(brand)
            self.setWindowIcon(QIcon(logo_pix))
        else:
            print('[121N] Cannot decode logo; using text header',file=sys.stderr,flush=True)
            title=QLabel('DONALD DUCK');title.setObjectName('hero');outer.addWidget(title)
            sub=QLabel('R E C O M P I L E D   /   B U I L D E R');sub.setObjectName('subtitle');outer.addWidget(sub)
        panel=QFrame();panel.setObjectName('panel');panel.setSizePolicy(QSizePolicy.Policy.Expanding,QSizePolicy.Policy.Maximum);outer.addWidget(panel);layout=QVBoxLayout(panel);layout.setContentsMargins(16,12,16,12);layout.setSpacing(9)
        bar=QHBoxLayout();self.new=QPushButton('New installation');self.add=QPushButton('Add languages');self.new.setCheckable(True);self.add.setCheckable(True);self.new.setChecked(True);bar.addWidget(self.new);bar.addWidget(self.add);bar.addStretch();self.music=QCheckBox('Music');self.music.setChecked(True);bar.addWidget(self.music);layout.addLayout(bar)
        self.sound=BuilderMusic(self);self.sound.play();self.music.toggled.connect(lambda v:self.sound.play() if v else self.sound.stop())
        self.new.clicked.connect(lambda:self.setmode('install'));self.add.clicked.connect(lambda:self.setmode('add'))
        self.pages=QStackedWidget();self.pages.setSizePolicy(QSizePolicy.Policy.Expanding,QSizePolicy.Policy.Maximum);layout.addWidget(self.pages)
        choices=QWidget();c=QVBoxLayout(choices);c.setContentsMargins(0,0,0,0)
        head=QLabel('01  /  Installation folder');head.setObjectName('heading');c.addWidget(head)
        pathrow=QHBoxLayout();self.dest=QLineEdit();self.dest.setPlaceholderText('Choose a folder for the recompiled game');self.dest.setReadOnly(True);pick=QPushButton('Browse…');pick.clicked.connect(self.pickdest);pathrow.addWidget(self.dest,1);pathrow.addWidget(pick);c.addLayout(pathrow)
        head=QLabel('02  /  Original game discs');head.setObjectName('heading');c.addWidget(head)
        desc=QLabel('One supported disc is enough. UK and USA share one slot. Fargus needs UK or USA.');desc.setWordWrap(True);desc.setObjectName('muted');c.addWidget(desc)
        # No nested scroll or expanding ISO rows: outer scroll handles short screens.
        holder=QWidget();holder.setSizePolicy(QSizePolicy.Policy.Expanding,QSizePolicy.Policy.Maximum);c.addWidget(holder)
        grid=QGridLayout(holder);grid.setContentsMargins(0,4,0,4);grid.setHorizontalSpacing(12);grid.setVerticalSpacing(9);grid.setColumnStretch(1,1);grid.setAlignment(Qt.AlignmentFlag.AlignTop)
        self.rows={};self.english=QComboBox();self.english.addItem('UK — Quack Attack','uk');self.english.addItem("USA — Goin' Quackers",'usa');self.english.currentIndexChanged.connect(self.refresh)
        for i,(key,name,langs) in enumerate(SLOTS):
            box=QWidget();box.setSizePolicy(QSizePolicy.Policy.Preferred,QSizePolicy.Policy.Fixed);col=QVBoxLayout(box);col.setContentsMargins(0,0,0,0);col.setSpacing(1)
            label=QLabel(name);label.setObjectName('discname');col.addWidget(label);small=QLabel(langs);small.setObjectName('muted');col.addWidget(small)
            if key=='english':col.addWidget(self.english)
            edit=QLineEdit();edit.setReadOnly(True);edit.setPlaceholderText('Not selected');select=QPushButton('Select disc');clear=QPushButton('×');clear.setFixedWidth(34)
            select.clicked.connect(lambda _,k=key:self.pickdisc(k));clear.clicked.connect(lambda _,k=key:self.clear(k));grid.addWidget(box,i,0,Qt.AlignmentFlag.AlignVCenter);grid.addWidget(edit,i,1,Qt.AlignmentFlag.AlignVCenter);grid.addWidget(select,i,2,Qt.AlignmentFlag.AlignVCenter);grid.addWidget(clear,i,3,Qt.AlignmentFlag.AlignVCenter);self.rows[key]=(edit,select,clear)
        self.summary=QLabel('0 / 14 languages');self.summary.setObjectName('heading');c.addWidget(self.summary);self.warn=QLabel('');self.warn.setWordWrap(True);self.warn.setObjectName('muted');c.addWidget(self.warn)
        self.pages.addWidget(choices)
        progress=QWidget();q=QVBoxLayout(progress);q.setContentsMargins(0,0,0,0);h=QLabel('03  /  Installation log');h.setObjectName('heading');q.addWidget(h);self.status=QLabel('Preparing…');q.addWidget(self.status);self.pb=QProgressBar();self.pb.setRange(0,0);q.addWidget(self.pb);self.console=QPlainTextEdit();self.console.setReadOnly(True);self.console.setFixedHeight(240);self.console.setMaximumBlockCount(12000);self.console.setFont(QFont('monospace',10));q.addWidget(self.console);self.logpath=QLabel('');self.logpath.setWordWrap(True);self.logpath.setObjectName('muted');q.addWidget(self.logpath);self.pages.addWidget(progress)
        foot=QHBoxLayout();self.back=QPushButton('Back');self.back.clicked.connect(self.backto);self.back.hide();foot.addWidget(self.back);foot.addStretch();self.go=QPushButton('Install');self.go.setObjectName('primary');self.go.clicked.connect(self.start);foot.addWidget(self.go);self.launch=QPushButton('Play');self.launch.clicked.connect(self.play);self.launch.hide();foot.addWidget(self.launch);layout.addLayout(foot);outer.addStretch(1)
        self.setStyleSheet('''QWidget{font-size:11pt;color:#f6f5ea;} QWidget#builderContent{background:transparent;} QFrame#panel{background:#192936;border:2px solid #0c1720;border-radius:15px;} QLabel#hero{font-size:42px;font-weight:900;color:#173247;background:#f7d23b;padding:5px 15px;border-radius:6px;} QLabel#subtitle{font-size:15px;font-weight:800;color:#132e43;background:#f7d23b;padding:4px 15px;} QLabel#heading{font-size:13pt;font-weight:700;color:#ffdc62;} QLabel#discname{font-weight:700;} QLabel#muted{color:#adbfca;font-size:10pt;} QLineEdit,QComboBox,QPlainTextEdit{background:#0f1c25;color:#f6f5ea;border:1px solid #486171;border-radius:5px;padding:7px;} QComboBox QAbstractItemView{background:#152631;color:white;} QPushButton{background:#304b5e;border:1px solid #638094;border-radius:6px;padding:9px 13px;font-weight:600;} QPushButton:hover{background:#41647b;} QPushButton:checked{background:#25688b;border:1px solid #79c7e9;} QPushButton:disabled{color:#71818a;background:#24323b;border-color:#34434b;} QPushButton#primary{background:#f8d441;color:#152631;border:none;padding:12px 26px;font-weight:800;} QPushButton#primary:disabled{background:#6d6b4a;color:#222;} QScrollArea{background:transparent;} QScrollArea>QWidget>QWidget{background:#192936;} QProgressBar{border:1px solid #486171;border-radius:5px;text-align:center;height:12px;} QProgressBar::chunk{background:#f8d441;}''')
        self.refresh()
        self._fit_screen121o(QApplication.screenAt(QCursor.pos()) or QApplication.primaryScreen(),initial=True)
    def _screen_changed121o(self,screen):
        previous=getattr(self,'_screen121o',None)
        if previous is not None:
            try:previous.availableGeometryChanged.disconnect(self._geometry_changed121o)
            except (RuntimeError,TypeError):pass
        self._screen121o=screen
        if screen is not None:screen.availableGeometryChanged.connect(self._geometry_changed121o)
        self._fit_screen121o(screen)
    def _geometry_changed121o(self,*args):
        self._fit_screen121o(getattr(self,'_screen121o',None))
    def _fit_screen121o(self,screen=None,initial=False):
        screen=screen or QApplication.primaryScreen()
        if screen is None:return
        g=screen.availableGeometry()
        handle=self.windowHandle()
        # Qt coordinates are logical pixels; reserve room for window decorations.
        m=handle.frameMargins() if handle else None
        dw=max(16,m.left()+m.right()) if m else 16
        dh=max(48,m.top()+m.bottom()) if m else 48
        mw=max(1,g.width()-dw);mh=max(1,g.height()-dh)
        self.setMaximumSize(mw,mh)
        if not (self.isMaximized() or self.isFullScreen()):
            w=min(mw,1100) if initial else min(mw,self.width())
            h=min(mh,800) if initial else min(mh,self.height())
            self.resize(w,h)
            # The compositor may ignore position requests on Wayland.
            f=self.frameGeometry()
            if initial or not g.contains(f):
                self.move(g.x()+max(0,(g.width()-f.width())//2),g.y()+max(0,(g.height()-f.height())//2))
        self.adaptive_scroll.update_logo()
        print('[122J1] screen=%s available=%dx%d window=%dx%d' % (screen.name(),g.width(),g.height(),self.width(),self.height()),flush=True)
    def showEvent(self,event):
        super().showEvent(event)
        if not getattr(self,'_screen_bound121o',False):
            handle=self.windowHandle()
            if handle is not None:
                self._screen_bound121o=True
                handle.screenChanged.connect(self._screen_changed121o)
                self._screen_changed121o(handle.screen())
                QTimer.singleShot(0,self._geometry_changed121o)
    def setmode(self,mode):
        if self.proc and self.proc.state()!=QProcess.ProcessState.NotRunning:return
        self.pages.setCurrentIndex(0);self.back.hide();self.launch.hide();self.mode=mode;self.new.setChecked(mode=='install');self.add.setChecked(mode=='add');self.installed=[];self.selected.clear();self.dest.clear();self.target='';self.refresh()
    def pickdest(self):
        s=QFileDialog.getExistingDirectory(self,'Choose installation directory' if self.mode=='add' else 'Choose an empty destination folder')
        if not s:return
        try:
            if self.mode=='add':m,_=core.active_version(Path(s));self.installed=m['editions']
            else:
                if any(Path(s).iterdir()):raise ValueError('New installation needs an empty directory.')
                self.installed=[]
            self.target=s;self.dest.setText(s);self.refresh()
        except Exception as e:QMessageBox.warning(self,'Invalid installation folder',str(e))
    def pickdisc(self,k):
        p,_=QFileDialog.getOpenFileName(self,'Select original game disc',str(Path.home()),'Disc images (*.iso *.ISO *.img *.IMG *.bin *.BIN);;All files (*)')
        if p:self.selected[k]=p;self.refresh()
    def clear(self,k):self.selected.pop(k,None);self.refresh()
    def discs(self):return {(self.english.currentData() if k=='english' else k):v for k,v in self.selected.items()}
    def refresh(self):
        for k,(edit,btn,clear) in self.rows.items():
            present=bool(set(self.installed)&{'uk','usa'}) if k=='english' else k in self.installed
            if present:self.selected.pop(k,None)
            if k=='english':self.english.setEnabled(not present)
            edit.setText('INSTALLED' if present else self.selected.get(k,''));btn.setEnabled(not present);clear.setEnabled(k in self.selected and not present)
        e=set(self.installed)|set(self.discs());codes=set(c for x in e for c in core.PACKS[x]);self.summary.setText(f'{len(codes)} / 14 languages available')
        self.go.setText('Add selected languages' if self.mode=='add' else 'Install game')
        try:core.validate_packs(e);err=''
        except Exception as ex:err=str(ex)
        self.warn.setText(err or 'Ready to verify the selected images. Original discs will not be modified.')
        self.go.setEnabled(bool(self.target and self.selected and not err))
    def start(self):
        try:core.validate_packs(set(self.installed)|set(self.discs()))
        except Exception as e:QMessageBox.warning(self,'Missing disc',str(e));return
        logdir=Path.home()/'.local/state/DonaldPCRecomp/builder-logs';logdir.mkdir(parents=True,exist_ok=True)
        lp=logdir/f'installation-{time.time_ns()}.log';self.logfile=lp.open('wb');self.logpath.setText(str(lp));self.console.clear();self.pages.setCurrentIndex(1);self.back.hide();self.launch.hide();self.go.setEnabled(False);self.new.setEnabled(False);self.add.setEnabled(False);self.pb.setRange(0,0);self.status.setText('Importing and verifying original discs…')
        self.proc=QProcess(self);self.proc.setProcessChannelMode(QProcess.ProcessChannelMode.MergedChannels);self.proc.readyReadStandardOutput.connect(self.drain);self.proc.finished.connect(self.finished);self.proc.errorOccurred.connect(self.process_error)
        args=['-u',str(ROOT/'core.py'),self.mode,'--target',self.target]
        for k,p in self.discs().items():args+=['--disc',f'{k}={p}']
        self.proc.start(sys.executable,args)
    def drain(self):
        if not self.proc:return
        b=bytes(self.proc.readAllStandardOutput());
        if self.logfile:self.logfile.write(b);self.logfile.flush()
        if b:self.console.moveCursor(QTextCursor.MoveOperation.End);self.console.insertPlainText(b.decode('utf-8',errors='replace'));self.console.ensureCursorVisible()
    def process_error(self,e):
        if self.proc.state()==QProcess.ProcessState.NotRunning and self.logfile:self.finished(-1,QProcess.ExitStatus.CrashExit)
    def finished(self,rc,status):
        self.drain();self.pb.setRange(0,1);self.pb.setValue(int(rc==0));self.status.setText('Installation complete.' if rc==0 else f'Installation failed (exit {rc}). See log.');self.back.show();self.launch.setVisible(rc==0);self.new.setEnabled(True);self.add.setEnabled(True)
        if self.logfile:self.logfile.close();self.logfile=None
        if rc==0:
            try:
                desktop122i.create(Path(self.target),ROOT/'assets/recomp_logo.png')
            except Exception as e:
                self.console.appendPlainText('Shortcut warning: '+str(e))
                self.status.setText('Installation complete (shortcut warning).')
            self.installed=core.active_version(Path(self.target))[0]['editions'];self.selected.clear();self.mode='add';self.new.setChecked(False);self.add.setChecked(True)
    def backto(self):
        self.pages.setCurrentIndex(0);self.back.hide();self.launch.hide();self.refresh()
    def play(self):
        self.sound.stop();QProcess.startDetached(desktop122i.linux_python(),[str(Path(self.target)/'play.py')],self.target)
    def closeEvent(self,event):
        if self.proc and self.proc.state()!=QProcess.ProcessState.NotRunning:
            QMessageBox.information(self,'Installation in progress','Wait for the current operation to finish before closing the builder.');event.ignore();return
        self.sound.stop();event.accept()
if __name__=='__main__':
    app=QApplication(sys.argv);w=Setup();w.show();sys.exit(app.exec())
