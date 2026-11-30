/* HLE host paths are UTF-8. Windows' narrow getenv uses the ANSI codepage,
 * including before wmain (several original HLE constructors read paths).
 * Read the native wide environment on every call. Intern returned values for
 * process lifetime so concurrent readers and retained getenv pointers remain
 * valid even when the environment changes. No guest string encoding is changed.
 */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
struct env_value { struct env_value *next; char text[]; };
static struct env_value *values;
static SRWLOCK lock=SRWLOCK_INIT;
char *dpc_getenv_utf8(const char *name){
 if(!name||!*name||strchr(name,'=')){errno=EINVAL;return NULL;}
 int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,name,-1,NULL,0);
 if(!n){errno=EINVAL;return NULL;}
 wchar_t *key=malloc((size_t)n*sizeof *key);if(!key)return NULL;
 MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,name,-1,key,n);
 wchar_t *wide=NULL;DWORD capacity=0,got;
 for(;;){
  SetLastError(ERROR_SUCCESS);got=GetEnvironmentVariableW(key,wide,capacity);
  if(!got&&GetLastError()!=ERROR_SUCCESS){free(key);free(wide);return NULL;}
  if(got<capacity)break;
  capacity=got?got:1;wchar_t *larger=realloc(wide,(size_t)capacity*sizeof *wide);
  if(!larger){free(key);free(wide);return NULL;}wide=larger;
 }
 free(key);wide[got]=0;
 n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,wide,-1,NULL,0,NULL,NULL);
 if(!n){free(wide);errno=EILSEQ;return NULL;}
 struct env_value *v=malloc(sizeof *v+(size_t)n);if(!v){free(wide);return NULL;}
 WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,wide,-1,v->text,n,NULL,NULL);free(wide);
 AcquireSRWLockExclusive(&lock);
 for(struct env_value *old=values;old;old=old->next)if(!strcmp(old->text,v->text)){
  ReleaseSRWLockExclusive(&lock);free(v);return old->text;
 }
 v->next=values;values=v;ReleaseSRWLockExclusive(&lock);return v->text;
}
#endif
