"""Native Windows installer music using the already bundled SDL2/WASAPI backend.
Qt remains responsible for the GUI. Original INSTALL.WAV is never modified.
"""
import array,ctypes as C,wave
from pathlib import Path
from PySide6.QtCore import QObject,QTimer
class AudioSpec(C.Structure):
    _fields_=[('freq',C.c_int),('format',C.c_uint16),('channels',C.c_uint8),('silence',C.c_uint8),('samples',C.c_uint16),('padding',C.c_uint16),('size',C.c_uint32),('callback',C.c_void_p),('userdata',C.c_void_p)]
class InstallerMusic(QObject):
    def __init__(self,parent=None):
        super().__init__(parent);self.device=0;self.pcm=b'';self.volume=1.;self.loops=-2;self.state='Null';self.raw=b''
        self.sdl=C.CDLL(str(Path(__file__).parent/'engine/SDL2.dll'))
        signatures={'SDL_InitSubSystem':(C.c_int,[C.c_uint32]),'SDL_OpenAudioDevice':(C.c_uint32,[C.c_char_p,C.c_int,C.POINTER(AudioSpec),C.POINTER(AudioSpec),C.c_int]),'SDL_QueueAudio':(C.c_int,[C.c_uint32,C.c_void_p,C.c_uint32]),'SDL_GetQueuedAudioSize':(C.c_uint32,[C.c_uint32]),'SDL_PauseAudioDevice':(None,[C.c_uint32,C.c_int]),'SDL_ClearQueuedAudio':(None,[C.c_uint32]),'SDL_CloseAudioDevice':(None,[C.c_uint32]),'SDL_GetAudioDeviceStatus':(C.c_int,[C.c_uint32]),'SDL_GetError':(C.c_char_p,[]),'SDL_GetCurrentAudioDriver':(C.c_char_p,[])}
        for name,(result,args) in signatures.items():f=getattr(self.sdl,name);f.restype=result;f.argtypes=args
        self.timer=QTimer(self);self.timer.setInterval(250);self.timer.timeout.connect(self.refill)
    def error(self):
        self.state='Error';message=self.sdl.SDL_GetError().decode('utf-8','replace');print('[120E MUSIC] ERROR',message,flush=True);raise RuntimeError(message)
    def setSource(self,url):
        if self.device:self.stop();self.sdl.SDL_CloseAudioDevice(self.device);self.device=0
        with wave.open(url.toLocalFile(),'rb') as f:
            if f.getsampwidth()!=2 or f.getcomptype()!='NONE':raise ValueError('Expected original PCM16 installer WAV')
            self.rate=f.getframerate();self.channels=f.getnchannels();self.raw=f.readframes(f.getnframes())
        self.setVolume(self.volume)
        if self.sdl.SDL_InitSubSystem(0x10):self.error()
        desired=AudioSpec(freq=self.rate,format=0x8010,channels=self.channels,samples=1024);actual=AudioSpec()
        self.device=self.sdl.SDL_OpenAudioDevice(None,0,C.byref(desired),C.byref(actual),0)
        if not self.device:self.error()
        self.state='Ready';print('[120E MUSIC] driver',self.sdl.SDL_GetCurrentAudioDriver().decode(),'rate',actual.freq,'channels',actual.channels,'bytes',len(self.raw),flush=True)
    def setVolume(self,volume):
        self.volume=max(0.,min(1.,float(volume)));samples=array.array('h');samples.frombytes(self.raw)
        self.pcm=array.array('h',(round(x*self.volume) for x in samples)).tobytes()
    def setLoopCount(self,n):
        if n!=-2:raise ValueError('Installer music is configured for continuous looping')
        self.loops=n
    def loopCount(self):return self.loops
    def refill(self):
        if self.device and self.sdl.SDL_GetQueuedAudioSize(self.device)<len(self.pcm):
            data=C.create_string_buffer(self.pcm)
            if self.sdl.SDL_QueueAudio(self.device,data,len(self.pcm)):self.error()
    def play(self):
        if not self.device:return
        self.refill();self.sdl.SDL_PauseAudioDevice(self.device,0);self.timer.start()
    def stop(self):
        self.timer.stop()
        if self.device:self.sdl.SDL_PauseAudioDevice(self.device,1);self.sdl.SDL_ClearQueuedAudio(self.device)
    def isPlaying(self):return bool(self.device and self.sdl.SDL_GetAudioDeviceStatus(self.device)==1 and self.sdl.SDL_GetQueuedAudioSize(self.device)>0)
    def status(self):return self.state
    def close(self):
        self.stop()
        if self.device:self.sdl.SDL_CloseAudioDevice(self.device);self.device=0
