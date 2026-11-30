#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "win32hle.h"

/* MSVC x86 _ftol: ST(0) -> signed int64 in EDX:EAX, popping ST(0).
 * The CRT temporarily sets RC=chop for FISTP qword, then restores the CW.
 * Passing the effective CW to the existing helper gives the same conversion
 * without mutating guest/host rounding state. No CPU-stack arguments.
 * Original thunks: EXE 004612B0 -> [005C5624], GLI 1050B760 -> [105280C8].
 * See ftol-original-calls.asm and Microsoft's /QIfist documentation.
 *
 * The runtime models x87 with doubles and an exact FILD integer shadow, not
 * full 80-bit registers/status/exception delivery. For masked invalid inputs
 * return the FISTP qword integer-indefinite value. Stop explicitly if this
 * operation would require an unmasked guest exception; never fake a result.
 */
void donald_crt_ftol(void) {
    if (g_fp_top <= 0)
        hle_fatal("Donald _ftol: empty emulated x87 stack guest=%08X", g_cur_func);
    const double x = g_st[0];
    const int64_t shadow = g_st_i64[0];
    const uint16_t cw = g_fpu_cw;
    const int old_top = g_fp_top;
    /* Same shadow-validity rule as fp_st0_to_i64. Check BEFORE the range:
     * an exact FILD INT64_MAX is represented as +2^63 in the double lane. */
    const int exact = x == (double)shadow;
    const int invalid = !exact && !(x >= -0x1p63 && x < 0x1p63);
    if (invalid && !(cw & 0x0001u))
        hle_fatal("Donald _ftol: unmasked x87 invalid conversion unsupported x=%g cw=%04X", x, cw);
    if (!invalid && !exact && !(cw & 0x0020u) && trunc(x) != x)
        hle_fatal("Donald _ftol: unmasked x87 precision exception unsupported x=%g cw=%04X", x, cw);
    /* Guarded helper: its internal float->int64 cast must never see NaN,
     * infinity or an out-of-range value (undefined behaviour in C). */
    const int64_t q = invalid ? INT64_MIN :
        fp_st0_to_i64(x, shadow, (uint16_t)(cw | 0x0C00u));
    (void)fp_pop_impl(g_st, &g_fp_top);
    const uint64_t bits = (uint64_t)q;
    g_edx = (uint32_t)(bits >> 32);
    static unsigned logged;
    if (logged++ < 32u)
        fprintf(stderr,
                "[DONALD CRT72] _ftol guest=%08X x=%.17g result=%" PRId64
                " edx:eax=%08X:%08X cw=%04X x87_depth=%d->%d esp=%08X->%08X%s\n",
                g_cur_func, x, q, g_edx, (uint32_t)bits, cw,
                old_top, g_fp_top, g_esp, g_esp + 4u,
                invalid ? " integer-indefinite" : "");
    RET((uint32_t)bits, 0);
}

static const win32hle_shim donald_crt72_shims[] = {
    { "_ftol", donald_crt_ftol },
    { NULL, NULL }
};

void donald_crt72_install(void) {
    win32hle_register(donald_crt72_shims);
    const uint32_t va = hle_resolve("_ftol");
    if (!va || !hle_name(va) || strcmp(hle_name(va), "_ftol"))
        hle_fatal("Donald: failed to register _ftol");
    fprintf(stderr, "[DONALD CRT72] _ftol registered=%08X (ST0 -> EDX:EAX; chop; pop)\n", va);
}
