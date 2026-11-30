#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "win32hle.h"

/* char *__cdecl strchr(const char *s, int c)
 * A32(0) to 32-bitowy adres GOSCIA, A32(1) to poszukiwany znak.
 * Zwracamy adres GOSCIA (s + offset), a NIE 64-bitowy adres hosta.
 * Poniewaz to MSVCRT __cdecl, RET(..., 0) zdejmuje tylko retaddr.
 * strchr znajduje rowniez terminator NUL, gdy c == '\0'.
 */
static void donald_crt_strchr(void) {
    const uint32_t str_va = A32(0);
    const uint32_t c = A32(1);
    if (!str_va)
        hle_fatal("Donald strchr: null argument (guest=%08X)", g_cur_func);

    const char *s = (const char *)APTR(0);
    const char *match = strchr(s, (int)(unsigned char)c);
    const uint32_t result = match ? str_va + (uint32_t)(match - s) : 0u;

    static unsigned log_count;
    if (log_count++ < 32u)
        fprintf(stderr,
                "[DONALD CRT] strchr(str=%08X, char=0x%02X) -> %08X%s\n",
                str_va, (unsigned)(c & 0xFFu), result,
                result ? " (found)" : " (not found)");
    RET(result, 0);  /* __cdecl: caller pops its two arguments */
}

static const win32hle_shim donald_crt36_shims[] = {
    { "strchr", donald_crt_strchr },
    { NULL, NULL }
};

void donald_crt36_install(void) {
    win32hle_register(donald_crt36_shims);
    uint32_t va = hle_resolve("strchr");
    if (!va || !hle_name(va) || strcmp(hle_name(va), "strchr"))
        hle_fatal("Donald: failed to register strchr");
    fprintf(stderr, "[DONALD CRT] strchr zarejestrowany: %08X (cdecl)\n", va);
}
