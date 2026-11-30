#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "win32hle.h"

/* MSVCRT char *__cdecl strstr(const char *haystack, const char *needle).
 * WSKAZNIK ZWRACANY musi byc 32-bitowym adresem goscia, nie adresem hosta.
 * __cdecl = tylko retaddr ze stosu; caller zwalnia dwa argumenty.
 * Nie zamieniac RET(..., 0) na RET(..., 2)!
 */
static void donald_crt_strstr(void) {
    const uint32_t guest_haystack = A32(0);
    const uint32_t guest_needle = A32(1);
    const char *haystack = guest_haystack ? ASTR(0) : NULL;
    const char *needle   = guest_needle ? ASTR(1) : NULL;
    if (!haystack || !needle)
        hle_fatal("Donald strstr: null pointer haystack=%08X needle=%08X from=%08X",
                  guest_haystack, guest_needle, g_cur_func);

    const char *hit = strstr(haystack, needle);
    uint32_t guest_result = hit ? guest_haystack + (uint32_t)(hit - haystack) : 0u;
    static unsigned logged;
    if (logged++ < 10u)
        fprintf(stderr, "[DONALD CRT] strstr(haystack=%08X, needle=%08X) -> %08X\n",
                guest_haystack, guest_needle, guest_result);
    RET(guest_result, 0); /* CDECL */
}

static const win32hle_shim donald_crt34_shims[] = {
    { "strstr", donald_crt_strstr },
    { NULL, NULL }
};

/* Ta funkcja musi dzialac PRZED recomp_host_boot_permissive(). */
void donald_crt34_install(void) {
    win32hle_register(donald_crt34_shims);
    const uint32_t va = hle_resolve("strstr");
    if (!va || !hle_name(va) || strcmp(hle_name(va), "strstr"))
        hle_fatal("Donald: failed to register strstr shim");
    fprintf(stderr, "[DONALD CRT] strstr zarejestrowany: %08X (cdecl)\n", va);
}
