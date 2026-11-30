/* Isolated existing ftol fixture never installs imports. Fail if it tries. */
#include "win32hle.h"
#include <stdlib.h>
int win32hle_register(const win32hle_shim*s){(void)s;abort();}
uint32_t hle_resolve(const char*s){(void)s;abort();}
const char*hle_name(uint32_t a){(void)a;abort();}
