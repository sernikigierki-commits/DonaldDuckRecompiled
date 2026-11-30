#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "win32hle.h"

/* MSVCRT double __cdecl floor(double), NOT an x87 _CI intrinsic.
 * GliDX6vf.dll 0x1050777D stores/pops its operand to [esp]; the call at
 * 0x10507780 pushes a return slot. At entry the double is at [g_esp+4].
 * 0x1050778D removes the eight argument bytes; 0x10507790 pops ST(0).
 * Use memcpy: the x86 argument need only be four-byte aligned.
 * Existing x87 entries and integer registers remain intact; depth grows by 1.
 */
void donald_crt_floor(void) {
    double x;
    memcpy(&x, hle_ptr(g_esp + 4u), sizeof x);
    /* Keep libm's rounding-mode-independent semantics. GCC's default inline
     * expansion can turn +0 into -0 when the host uses FE_DOWNWARD. */
    double (*volatile host_floor)(double) = floor;
    const double result = host_floor(x);
    const int old_top = g_fp_top;
    fp_push_impl(g_st, &g_fp_top, result);
    static unsigned logged;
    if (logged++ < 32u)
        fprintf(stderr,
                "[DONALD CRT71] floor guest=%08X x=%.17g result=%.17g "
                "esp=%08X->%08X x87_depth=%d->%d\n",
                g_cur_func, x, result, g_esp, g_esp + 4u,
                old_top, g_fp_top);
    RET(g_eax, 0); /* cdecl: only the synthetic return slot */
}

static const win32hle_shim donald_crt71_shims[] = {
    { "floor", donald_crt_floor },
    { NULL, NULL }
};

void donald_crt71_install(void) {
    win32hle_register(donald_crt71_shims);
    const uint32_t va = hle_resolve("floor");
    if (!va || !hle_name(va) || strcmp(hle_name(va), "floor"))
        hle_fatal("Donald: failed to register floor");
    fprintf(stderr, "[DONALD CRT71] floor registered=%08X (cdecl double -> x87)\n", va);
}
