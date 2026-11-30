#include <stdint.h>
#include "host.h"
#include "win32hle.h"
uint32_t res108_alloc(unsigned bytes) { void *p=hle_heap_alloc(bytes,1); return p ? hle_va(p) : 0; }
