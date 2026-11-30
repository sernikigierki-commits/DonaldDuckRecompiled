#!/usr/bin/env python3
from pathlib import Path
import sys, os, time, json, traceback, re, math
from PySide6.QtCore import Qt,QProcess,QUrl,QTimer,QSize
from PySide6.QtGui import QPixmap,QPainter,QFont,QIcon,QTextCursor,QCursor
from PySide6.QtWidgets import (QApplication,QMainWindow,QWidget,QFrame,QVBoxLayout,QHBoxLayout,QLabel,QPushButton,QLineEdit,QFileDialog,QPlainTextEdit,QComboBox,QProgressBar,QMessageBox,QCheckBox,QGridLayout,QStackedWidget,QScrollArea,QSizePolicy,QLayout)
if os.name=='nt':
    from installer_music import InstallerMusic as QSoundEffect
else:
    from PySide6.QtMultimedia import QSoundEffect
import core
import desktop122i
ROOT=Path(__file__).resolve().parent
SLOTS=[('english','English edition','EN · FR · DE · ES · IT'),('nordic','Nordic','NL · SV · DA · NO · FI'),('pl','Polish','PL'),('br','Brazilian','PT-BR'),('cz','Czech','CS'),('ru','Russian Fargus','RU · requires UK or USA')]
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
        self.scale_factor=1.0
        self.scale_callback=None
        self.setObjectName('adaptiveOuter')
        self.setWidgetResizable(True)
        self.setFrameShape(QFrame.Shape.NoFrame)
        self.setHorizontalScrollBarPolicy(Qt.ScrollBarPolicy.ScrollBarAsNeeded)
        self.setVerticalScrollBarPolicy(Qt.ScrollBarPolicy.ScrollBarAsNeeded)
        self.setMinimumSize(0,0)
        self.setSizePolicy(QSizePolicy.Policy.Ignored,QSizePolicy.Policy.Ignored)
    def update_logo(self):
        if self.brand is not None:
            scale=self.scale_factor
            h=round(scale*max(120,min(220,round(self.viewport().height()/scale*0.25),round(self.viewport().width()/scale*0.38))))
            if self.brand.height()!=h:self.brand.setFixedHeight(h)
    def resizeEvent(self,event):
        super().resizeEvent(event)
        self.update_logo()
        if self.scale_callback is not None:self.scale_callback()

class Setup(QMainWindow):
    def __init__(self):
        super().__init__();self.setWindowTitle('Donald Duck Recompiled | Windows Builder 122J2');self.setMinimumSize(0,0)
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
        self.sound=QSoundEffect(self);self.sound.setSource(QUrl.fromLocalFile(str(ROOT/'assets/INSTALL.WAV')));self.sound.setLoopCount(-2);self.sound.setVolume(.28);self.sound.play();self.music.toggled.connect(lambda v:self.sound.play() if v else self.sound.stop())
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
        # Capture the original layout metrics once; only our own layouts are scaled.
        self._scale_base_css=self.styleSheet()
        self._scale_layouts=[]
        for lay in (shell,outer,layout,bar,c,pathrow,grid,q,foot):
            m=lay.contentsMargins()
            self._scale_layouts.append((lay,(m.left(),m.top(),m.right(),m.bottom()),lay.spacing(),lay.horizontalSpacing() if isinstance(lay,QGridLayout) else None,lay.verticalSpacing() if isinstance(lay,QGridLayout) else None))
        self._scale_content=content
        self._scale_value=None
        self._scale_pending=False
        self.adaptive_scroll.scale_callback=self._queue_scale122j2
        self.refresh()
        self._fit_screen121o(QApplication.screenAt(QCursor.pos()) or QApplication.primaryScreen(),initial=True)
    def _queue_scale122j2(self):
        if not self._scale_pending:
            self._scale_pending=True
            QTimer.singleShot(0,self._apply_scale122j2)
    def _apply_scale122j2(self):
        self._scale_pending=False
        vp=self.adaptive_scroll.viewport()
        w,h=vp.width(),vp.height()
        if w<100 or h<100:return
        # Qt viewport units are already DPI-aware. Only scale extra on large
        # logical viewports (e.g. Wine exposes a full UHD virtual desktop).
        scale=max(1.0,min(2.5,math.floor(min(w/1280.0,h/850.0)*10)/10))
        if self._scale_value==scale:return
        self._scale_value=scale
        px=lambda n:round(n*scale)
        self.adaptive_scroll.scale_factor=scale
        self._scale_content.setMaximumWidth(px(1200))
        css=re.sub(r'(\d+)(px|pt)\b',lambda m:str(px(int(m.group(1))))+m.group(2),self._scale_base_css)
        self.setStyleSheet(css)
        for lay,m,spacing,hs,vs in self._scale_layouts:
            lay.setContentsMargins(*(px(x) for x in m))
            if hs is not None:
                if hs>=0:lay.setHorizontalSpacing(px(hs))
                if vs>=0:lay.setVerticalSpacing(px(vs))
            elif spacing>=0:lay.setSpacing(px(spacing))
        for edit,select,clear in self.rows.values():clear.setFixedWidth(px(34))
        self.console.setFixedHeight(px(240))
        self.adaptive_scroll.update_logo()
        screen=self.screen()
        print('[122J2] viewport=%dx%d scale=%.1f panelMax=%d dpi=%.1f dpr=%.2f window=%dx%d maximized=%s' % (w,h,scale,self._scale_content.maximumWidth(),screen.logicalDotsPerInch() if screen else 0,self.devicePixelRatioF(),self.width(),self.height(),self.isMaximized()),flush=True)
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
            # Allow a proportionate initial window on very large logical desktops.
            startup_scale=max(1.0,min(2.0,g.width()/1920.0,g.height()/1080.0))
            w=min(mw,round(1100*startup_scale)) if initial else min(mw,self.width())
            h=min(mh,round(800*startup_scale)) if initial else min(mh,self.height())
            self.resize(w,h)
            # The compositor may ignore position requests on Wayland.
            f=self.frameGeometry()
            if initial or not g.contains(f):
                self.move(g.x()+max(0,(g.width()-f.width())//2),g.y()+max(0,(g.height()-f.height())//2))
        self.adaptive_scroll.update_logo()
        self._queue_scale122j2()
        print('[122J2] screen=%s available=%dx%d window=%dx%d' % (screen.name(),g.width(),g.height(),self.width(),self.height()),flush=True)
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
        logdir=Path(os.environ.get('LOCALAPPDATA',str(Path.home())))/'DonaldPCRecomp/builder-logs';logdir.mkdir(parents=True,exist_ok=True)
        lp=logdir/f'installation-{time.time_ns()}.log';self.logfile=lp.open('wb');self.logpath.setText(str(lp));self.console.clear();self.pages.setCurrentIndex(1);self.back.hide();self.launch.hide();self.go.setEnabled(False);self.new.setEnabled(False);self.add.setEnabled(False);self.pb.setRange(0,0);self.status.setText('Importing and verifying original discs…')
        self.proc=QProcess(self);self.proc.setProcessChannelMode(QProcess.ProcessChannelMode.MergedChannels);self.proc.readyReadStandardOutput.connect(self.drain);self.proc.finished.connect(self.finished);self.proc.errorOccurred.connect(self.process_error)
        args=['-X','utf8','-u',str(ROOT/'core.py'),self.mode,'--target',self.target]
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
        self.sound.stop();QProcess.startDetached(str(Path(self.target)/'PlayDonald.exe'),[],self.target)
    def closeEvent(self,event):
        if self.proc and self.proc.state()!=QProcess.ProcessState.NotRunning:
            QMessageBox.information(self,'Installation in progress','Wait for the current operation to finish before closing the builder.');event.ignore();return
        if os.name=='nt':self.sound.close()
        else:self.sound.stop()
        event.accept()
if __name__=='__main__':
    app=QApplication(sys.argv);w=Setup();w.show();sys.exit(app.exec())
