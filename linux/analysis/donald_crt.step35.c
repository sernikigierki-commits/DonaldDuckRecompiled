#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "win32hle.h"

/* int __cdecl sprintf(char *dst, const char *fmt, ...)
 * A32(0) = guest dst, A32(1) = guest fmt.
 * Variadic arguments start at guest g_esp+12 (retaddr, dst, fmt, ...).
 * hle_guest_format converts guest %s addresses and x86 vararg words.
 * Return with RET(n, 0) because __cdecl caller, NOT shim, pops args.
 */
static void donald_crt_sprintf(void) {
    const uint32_t dst_va = A32(0), fmt_va = A32(1);
    if (!dst_va || !fmt_va)
        hle_fatal("Donald sprintf: null dst=%08X fmt=%08X, guest=%08X",
                  dst_va, fmt_va, g_cur_func);

    /* No buffer size exists in sprintf's ABI. Use a deliberately bounded
     * intermediate buffer, refuse truncation rather than generate a wrong
     * filename or silently continue. Actual memory write is n+1 bytes. */
    char result[4096];
    int n = hle_guest_format(result, sizeof result, ASTR(1), g_esp + 12u);
    if (n < 0 || n >= (int)sizeof(result)-1)
        hle_fatal("Donald sprintf: output exceeded %zu bytes (fmt VA=%08X)",
                  sizeof(result)-1u, fmt_va);
    memcpy(APTR(0), result, (size_t)n + 1u);

    static unsigned log_count;
    if (log_count++ < 16u)
        fprintf(stderr,
                "[DONALD CRT] sprintf(dst=%08X fmt=%08X args=%08X) -> len=%d text=\"%.*s\"\n",
                dst_va, fmt_va, g_esp + 12u, n, 140, result);
    RET((uint32_t)n, 0);  /* CDECL: pop return address only */
}

static const win32hle_shim donald_crt35_shims[] = {
    { "sprintf", donald_crt_sprintf },
    { NULL, NULL }
};

void donald_crt35_install(void) {
    win32hle_register(donald_crt35_shims);
    const uint32_t va = hle_resolve("sprintf");
    if (!va || !hle_name(va) || strcmp(hle_name(va), "sprintf"))
        hle_fatal("Donald: failed to register sprintf shim");
    fprintf(stderr, "[DONALD CRT] sprintf zarejestrowany: %08X (cdecl; hle_guest_format)\n", va);
}
