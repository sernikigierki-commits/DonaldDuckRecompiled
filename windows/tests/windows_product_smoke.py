"""Launch the shipped EXE; use ordinary Windows messages, never guest memory.
Run under packaged Windows Python/Qt. Full child logs remain in the product tree.
"""
import argparse,ctypes,json,subprocess,time
from ctypes import wintypes as w
from pathlib import Path
from PySide6.QtGui import QGuiApplication,QImage
p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--title',required=True);p.add_argument('--seconds',type=float,default=10);p.add_argument('--keys',type=Path);p.add_argument('--real-keys',action='store_true');p.add_argument('--capture',type=Path,required=True);a=p.parse_args()
a.capture.mkdir(parents=True,exist_ok=False)
u=ctypes.WinDLL('user32',use_last_error=True)
u.FindWindowW.argtypes=[w.LPCWSTR,w.LPCWSTR];u.FindWindowW.restype=w.HWND
u.PostMessageW.argtypes=[w.HWND,w.UINT,w.WPARAM,w.LPARAM];u.PostMessageW.restype=w.BOOL
u.MapVirtualKeyW.argtypes=[w.UINT,w.UINT];u.MapVirtualKeyW.restype=w.UINT
u.ShowWindow.argtypes=[w.HWND,ctypes.c_int];u.ShowWindow.restype=w.BOOL
u.SetForegroundWindow.argtypes=[w.HWND];u.SetForegroundWindow.restype=w.BOOL
u.IsIconic.argtypes=[w.HWND];u.IsIconic.restype=w.BOOL
u.GetForegroundWindow.restype=w.HWND
class Keyboard(ctypes.Structure):
 _fields_=[('vk',w.WORD),('scan',w.WORD),('flags',w.DWORD),('time',w.DWORD),('extra',ctypes.c_size_t)]
class InputData(ctypes.Union):
 _fields_=[('keyboard',Keyboard),('padding',ctypes.c_byte*32)]
class Input(ctypes.Structure):
 _fields_=[('type',w.DWORD),('data',InputData)]
assert ctypes.sizeof(Input)==40
u.SendInput.argtypes=[w.UINT,ctypes.POINTER(Input),ctypes.c_int];u.SendInput.restype=w.UINT
u.IsWindow.argtypes=[w.HWND];u.IsWindow.restype=w.BOOL
g=ctypes.WinDLL('gdi32',use_last_error=True)
u.GetClientRect.argtypes=[w.HWND,ctypes.POINTER(w.RECT)];u.GetClientRect.restype=w.BOOL
u.GetDC.argtypes=[w.HWND];u.GetDC.restype=w.HDC
u.ReleaseDC.argtypes=[w.HWND,w.HDC]
g.CreateCompatibleDC.argtypes=[w.HDC];g.CreateCompatibleDC.restype=w.HDC
g.CreateDIBSection.argtypes=[w.HDC,ctypes.c_void_p,w.UINT,ctypes.POINTER(ctypes.c_void_p),w.HANDLE,w.DWORD];g.CreateDIBSection.restype=w.HBITMAP
g.SelectObject.argtypes=[w.HDC,w.HANDLE];g.SelectObject.restype=w.HANDLE
g.BitBlt.argtypes=[w.HDC,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int,w.HDC,ctypes.c_int,ctypes.c_int,w.DWORD];g.BitBlt.restype=w.BOOL
g.DeleteObject.argtypes=[w.HANDLE];g.DeleteDC.argtypes=[w.HDC]
def capture(window,path):
 import struct
 r=w.RECT();assert u.GetClientRect(window,ctypes.byref(r));width,height=r.right,r.bottom
 assert width>0 and height>0
 dc=u.GetDC(window);mem=g.CreateCompatibleDC(dc);pixels=ctypes.c_void_p()
 header=ctypes.create_string_buffer(struct.pack('<IiiHHIIiiII',40,width,-height,1,32,0,width*height*4,0,0,0,0))
 bitmap=g.CreateDIBSection(dc,header,0,ctypes.byref(pixels),None,0);assert bitmap
 old=g.SelectObject(mem,bitmap)
 try:
  assert g.BitBlt(mem,0,0,width,height,dc,0,0,0x00CC0020)
  raw=ctypes.string_at(pixels,width*height*4)
  assert QImage(raw,width,height,width*4,QImage.Format.Format_RGB32).save(str(path))
 finally:
  g.SelectObject(mem,old);g.DeleteObject(bitmap);g.DeleteDC(mem);u.ReleaseDC(window,dc)
u.IsWindowVisible.argtypes=[w.HWND];u.IsWindowVisible.restype=w.BOOL
u.GetWindowTextW.argtypes=[w.HWND,w.LPWSTR,ctypes.c_int]
callback_type=ctypes.WINFUNCTYPE(w.BOOL,w.HWND,w.LPARAM)
u.EnumWindows.argtypes=[callback_type,w.LPARAM];u.EnumWindows.restype=w.BOOL
def find_window():
 found=[]
 @callback_type
 def inspect(hwnd,param):
  title=ctypes.create_unicode_buffer(512);u.GetWindowTextW(hwnd,title,512)
  if title.value==a.title and u.IsWindowVisible(hwnd):
   r=w.RECT()
   if u.GetClientRect(hwnd,ctypes.byref(r)) and r.right>0 and r.bottom>0:found.append((r.right*r.bottom,hwnd))
  return True
 u.EnumWindows(inspect,0)
 return max(found)[1] if found else None
assert not find_window(),'Another product window is already open' 
app=QGuiApplication([]);proc=subprocess.Popen([str(a.exe.resolve())],cwd=a.exe.resolve().parent)
start=time.monotonic();window=None;result={'exe':str(a.exe),'launcher_pid':proc.pid,'keys':[]}
try:
 while not window:
  app.processEvents();window=find_window()
  if proc.poll() is not None:raise RuntimeError(f'Launcher exited before window: {proc.returncode}')
  if time.monotonic()-start>60:raise TimeoutError('No product window')
  time.sleep(.02)
 result['window_delay']=time.monotonic()-start;start=time.monotonic();next_capture=3
 keys=[tuple(map(int,line.split())) for line in a.keys.read_text().splitlines()] if a.keys else []
 while time.monotonic()-start<a.seconds:
  elapsed=time.monotonic()-start;app.processEvents()
  if proc.poll() is not None:raise RuntimeError(f'Product exited during test: {proc.returncode}')
  current=find_window()
  if current:window=current
  if not u.IsWindow(window):
   time.sleep(.02);continue
  if u.IsIconic(window) or not u.IsWindowVisible(window):u.ShowWindow(window,9)
  while keys and elapsed*1000>=keys[0][0]:
   u.SetForegroundWindow(window)
   ms,key,down=keys.pop(0);flags=1|(u.MapVirtualKeyW(key,0)<<16)|((1<<24) if 0x21<=key<=0x28 else 0)|(0 if down else 3<<30)
   if a.real_keys:
    assert u.GetForegroundWindow()==window,'Game must have foreground before real keyboard injection'
    event=Input(type=1);event.data.keyboard=Keyboard(0,u.MapVirtualKeyW(key,0),8|(1 if 0x21<=key<=0x28 else 0)|(0 if down else 2),0,0)
    assert u.SendInput(1,ctypes.byref(event),ctypes.sizeof(event))==1
   elif not u.PostMessageW(window,0x100 if down else 0x101,key,flags):raise ctypes.WinError(ctypes.get_last_error())
   result['keys'].append([round(elapsed,3),key,down])
  if elapsed>=next_capture:
   capture(window,a.capture/f'window-{int(elapsed):03d}.png')
   next_capture+=5
  time.sleep(.01)
 assert not keys,('Undelivered scheduled input',keys)
 if not u.PostMessageW(window,0x10,0,0):raise ctypes.WinError(ctypes.get_last_error())
 result['close_requested']=True
 result['returncode']=proc.wait(timeout=20)
 assert result['returncode']==0,result
 print('PASS: shipped launcher, actual product window, ordinary input, clean exit',flush=True)
finally:
 result['elapsed']=time.monotonic()-start
 if proc.poll() is None:
  result['forced_cleanup']=True
  if window and u.IsWindow(window):u.PostMessageW(window,0x10,0,0)
  try:proc.wait(timeout=5)
  except subprocess.TimeoutExpired:
   subprocess.run(['taskkill','/PID',str(proc.pid),'/T','/F'],check=False);proc.wait()
 result['returncode']=proc.returncode
 (a.capture/'result.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
 print(json.dumps(result),flush=True)
