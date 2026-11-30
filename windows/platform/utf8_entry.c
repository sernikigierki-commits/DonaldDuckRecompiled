/* Share this entrypoint with the future engine: narrow argv is always UTF8,
 * regardless of the machine's Windows ANSI codepage. */
#include <stdlib.h>
extern int dpc_main(int argc,char **argv);
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
int wmain(int argc,wchar_t**wide){
 char**argv=calloc((size_t)argc+1,sizeof*argv);if(!argv)return 125;
 for(int i=0;i<argc;++i){int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,wide[i],-1,NULL,0,NULL,NULL);if(!n){for(int j=0;j<i;++j)free(argv[j]);free(argv);return 125;}
  argv[i]=malloc((size_t)n);if(!argv[i]||!WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,wide[i],-1,argv[i],n,NULL,NULL)){for(int j=0;j<=i;++j)free(argv[j]);free(argv);return 125;}
 }
 int rc=dpc_main(argc,argv);for(int i=0;i<argc;++i)free(argv[i]);free(argv);return rc;
}
#else
int main(int argc,char**argv){return dpc_main(argc,argv);}
#endif
