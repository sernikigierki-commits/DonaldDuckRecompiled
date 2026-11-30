#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "win32hle.h"
#include "recomp_types.h"

/*
 * DonaldPCRecomp - MSVCRT x87 Intrinsic Shims
 *
 * _CIpow, _CIacos: MSVC x87 intrinsic functions.
 * In x86 MSVC:
 *   _CIpow takes operands on x87 stack: ST(0)=y (exponent), ST(1)=x (base).
 *   Arguments are popped from x87 stack (depth reduced by 2).
 *   Result x^y is pushed onto x87 stack (depth increased by 1).
 *   Net change to x87 stack: depth decreases by 1.
 *   Takes NO arguments on CPU stack; pops return address via RET(g_eax, 0) (g_esp += 4).
 *   Integer registers (eax, ebx, ecx, edx, esi, edi, ebp) are preserved.
 *
 *   _CIacos takes operand on x87 stack: ST(0)=x.
 *   Result acos(x) pushed into ST(0) (depth unchanged: 1 popped, 1 pushed).
 *   Takes NO arguments on CPU stack; pops return address via RET(g_eax, 0).
 */

#define X87_POP()   fp_pop_impl(g_st, &g_fp_top)
#define X87_PUSH(v) fp_push_impl(g_st, &g_fp_top, (v))

void donald_crt_CIpow(void) {
    double y = X87_POP();
    double x = X87_POP();
    double res = pow(x, y);
    X87_PUSH(res);

    static unsigned logged = 0;
    if (logged++ < 32) {
        fprintf(stderr, "[DONALD CRT] _CIpow(x=%f, y=%f) -> %f (top=%d)\n",
                x, y, res, g_fp_top);
    }
    RET(g_eax, 0);
}

void donald_crt_CIacos(void) {
    double x = X87_POP();
    double res = acos(x);
    X87_PUSH(res);

    static unsigned logged = 0;
    if (logged++ < 32) {
        fprintf(stderr, "[DONALD CRT] _CIacos(x=%f) -> %f (top=%d)\n",
                x, res, g_fp_top);
    }
    RET(g_eax, 0);
}

static const win32hle_shim donald_crt70_shims[] = {
    { "_CIpow",  donald_crt_CIpow },
    { "_CIacos", donald_crt_CIacos },
    { NULL, NULL }
};

void donald_crt70_install(void) {
    win32hle_register(donald_crt70_shims);
    const uint32_t va_pow = hle_resolve("_CIpow");
    if (!va_pow || !hle_name(va_pow) || strcmp(hle_name(va_pow), "_CIpow"))
        hle_fatal("Donald: failed to register _CIpow");
    const uint32_t va_acos = hle_resolve("_CIacos");
    fprintf(stderr, "[DONALD CRT] _CIpow zarejestrowany: %08X, _CIacos: %08X\n",
            va_pow, va_acos ? va_acos : 0);
}
