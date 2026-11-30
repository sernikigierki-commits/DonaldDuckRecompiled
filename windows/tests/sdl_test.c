#include <SDL.h>
#include <SDL_opengl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char**argv){
 SDL_SetMainReady();int audio=argc>1&&!strcmp(argv[1],"--audio");
 if(SDL_Init(audio?SDL_INIT_AUDIO:SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)){fprintf(stderr,"SDL_Init: %s\n",SDL_GetError());return 1;}
 if(audio){SDL_AudioSpec want={0},got;want.freq=48000;want.format=AUDIO_S16SYS;want.channels=2;want.samples=1024;
  SDL_AudioDeviceID d=SDL_OpenAudioDevice(NULL,0,&want,&got,0);if(!d){fprintf(stderr,"audio open: %s\n",SDL_GetError());return 2;}
  short silence[4800*2]={0};if(SDL_QueueAudio(d,silence,sizeof silence)){fprintf(stderr,"queue: %s\n",SDL_GetError());return 3;}
  Uint32 before=SDL_GetQueuedAudioSize(d);SDL_PauseAudioDevice(d,0);SDL_Delay(500);Uint32 after=SDL_GetQueuedAudioSize(d);
  printf("audio_driver=%s hz=%d channels=%d queued=%u remaining=%u\n",SDL_GetCurrentAudioDriver(),got.freq,got.channels,before,after);SDL_CloseAudioDevice(d);SDL_Quit();return before&&after==0?0:4;
 }
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
 SDL_Window*w=SDL_CreateWindow("DonaldPCRecomp120 SDL/OpenGL platform TEST (not game)",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,320,240,SDL_WINDOW_OPENGL|SDL_WINDOW_SHOWN);if(!w){fprintf(stderr,"window: %s\n",SDL_GetError());return 5;}
 SDL_GLContext c=SDL_GL_CreateContext(w);if(!c){fprintf(stderr,"GL: %s\n",SDL_GetError());return 6;}
 printf("video_driver=%s GL_VENDOR=%s GL_RENDERER=%s GL_VERSION=%s controllers=%d\n",SDL_GetCurrentVideoDriver(),glGetString(GL_VENDOR),glGetString(GL_RENDERER),glGetString(GL_VERSION),SDL_NumJoysticks());
 glClearColor(.25f,.5f,.75f,1);glClear(GL_COLOR_BUFFER_BIT);unsigned char p[4]={0};glReadPixels(10,10,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);GLenum error=glGetError();printf("readback=%u,%u,%u,%u gl_error=%u\n",p[0],p[1],p[2],p[3],error);
 int ok=error==GL_NO_ERROR&&abs(p[0]-64)<=2&&abs(p[1]-128)<=2&&abs(p[2]-191)<=2;
 SDL_GL_SwapWindow(w);for(int i=0;i<20;++i){SDL_Event e;while(SDL_PollEvent(&e)){}SDL_Delay(50);}SDL_GL_DeleteContext(c);SDL_DestroyWindow(w);SDL_Quit();return ok?0:7;
}
