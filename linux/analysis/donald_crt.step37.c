#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "win32hle.h"

/* int __cdecl _stricmp(const char *a, const char *b)
 * Kompatybilnosc z klasycznymi sciezkami i nazwami bibliotek ASCII.
 * Microsoft CRT stosuje case folding zalezne od locale/codepage dla
 * rozszerzonej strony kodowej; tutaj na razie odwzorowujemy ASCII.
 * Funkcja cdecl: to KOD GRY zdejmuje dwa argumenty ze stosu.
 */
static unsigned char donald_fold_ascii(unsigned char c) {
    return c >= (unsigned char)'A' && c <= (unsigned char)'Z'
           ? (unsigned char)(c + ('a' - 'A')) : c;
}
static void donald_crt_stricmp(void) {
    const uint32_t a_va = A32(0);
    const uint32_t b_va = A32(1);
    if (!a_va || !b_va)
        hle_fatal("Donald _stricmp: NULL arg a=%08X b=%08X guest=%08X",
                  a_va, b_va, g_cur_func);
    const unsigned char *a = (const unsigned char *)APTR(0);
    const unsigned char *b = (const unsigned char *)APTR(1);
    const unsigned char *pa = a, *pb = b;
    while (donald_fold_ascii(*pa) == donald_fold_ascii(*pb) && *pa && *pb) {
        pa++;
        pb++;
    }
    const int result = (int)donald_fold_ascii(*pa) - (int)donald_fold_ascii(*pb);
    static unsigned logged;
    if (logged++ < 32u)
        fprintf(stderr, "[DONALD CRT] _stricmp(a=%08X \"%.80s\", b=%08X \"%.80s\") -> %d\n",
                a_va, (const char *)a, b_va, (const char *)b, result);
    RET((uint32_t)(int32_t)result, 0); /* __cdecl; caller cleans up arguments */
}

static const win32hle_shim donald_crt37_shims[] = {
    { "_stricmp", donald_crt_stricmp },
    { NULL, NULL }
};
void donald_crt37_install(void) {
    win32hle_register(donald_crt37_shims);
    uint32_t va = hle_resolve("_stricmp");
    if (!va || !hle_name(va) || strcmp(hle_name(va), "_stricmp"))
        hle_fatal("Donald: failed to register _stricmp");
    fprintf(stderr, "[DONALD CRT] _stricmp zarejestrowany: %08X (cdecl, ASCII fold)\n", va);
}
