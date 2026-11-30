#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "win32hle.h"

/* sscanf(string, format, ...): MSVCRT x86 __cdecl.
 * Guest pointers are 32-bit VAs, whereas Linux host uses LP64 pointers.
 * Normalize length modifiers before delegating to host sscanf:
 *   Win32 long = 32 bit -> host default int
 *   Win32 I64 / long long = 64 bit -> host ll
 *   Win32 pointer = 32 bit -> host unsigned int (%x)
 *   float via %f = 32 bit; double via %lf = 64 bit.
 * The caller owns stack cleanup: RET(count, 0).
 * Unknown conversions abort rather than corrupt guest memory silently.
 */
static void fmt_add(char *dst, size_t *used, size_t cap, char c) {
    if (*used + 1 >= cap) hle_fatal("Donald sscanf: format too long");
    dst[(*used)++] = c;
    dst[*used] = 0;
}
static void fmt_str(char *dst, size_t *used, size_t cap, const char *src) {
    while (*src) fmt_add(dst, used, cap, *src++);
}
static int parse_guest_scanfmt(const char *fmt, char *hostfmt,
                               uint32_t *dest, unsigned *argc) {
    const size_t cap = 1024;
    size_t k = 0;
    unsigned ac = 0;
    hostfmt[0] = 0;
    while (*fmt) {
        if (*fmt != '%') { fmt_add(hostfmt, &k, cap, *fmt++); continue; }
        fmt++;
        if (*fmt == '%') { fmt_str(hostfmt, &k, cap, "%%"); fmt++; continue; }
        fmt_add(hostfmt, &k, cap, '%');
        int suppress = 0;
        if (*fmt == '*') { suppress = 1; fmt_add(hostfmt, &k, cap, *fmt++); }
        int width = 0;
        const char *width_start = fmt;
        while (*fmt >= '0' && *fmt <= '9') {
            width = width * 10 + (*fmt - '0');
            if (width > 100000) hle_fatal("Donald sscanf: field width too large");
            fmt++;
        }
        int have_width = fmt != width_start;
        if (have_width) {
            while (width_start < fmt) fmt_add(hostfmt, &k, cap, *width_start++);
        }
        /* Windows CRT accepts I32/I64. LP64 host long differs from Win32. */
        enum { DEF, SHORT, CHAR, LONG32, LONG64, DOUBLE, LONG_DOUBLE } len = DEF;
        if (!strncmp(fmt, "I64", 3)) { len = LONG64; fmt += 3; }
        else if (!strncmp(fmt, "I32", 3)) { len = LONG32; fmt += 3; }
        else if (!strncmp(fmt, "hh", 2)) { len = CHAR; fmt += 2; }
        else if (!strncmp(fmt, "ll", 2)) { len = LONG64; fmt += 2; }
        else if (*fmt == 'h') { len = SHORT; fmt++; }
        else if (*fmt == 'l') { len = LONG32; fmt++; }
        else if (*fmt == 'L') { len = LONG_DOUBLE; fmt++; }
        if (!*fmt) hle_fatal("Donald sscanf: incomplete format");
        char conv = *fmt++;
        int strlike = conv == 's' || conv == 'c' || conv == '[';
        if (len == LONG_DOUBLE) hle_fatal("Donald sscanf: unsupported long double");
        if (conv == 's' || conv == '[') {
            if (len != DEF && len != CHAR && len != SHORT)
                hle_fatal("Donald sscanf: wide strings unsupported");
            /* An unbounded %s/%[...] on x86 can overflow arbitrary guest buffers.
             * Limit only unbounded formats to 255 bytes until capacity is known. */
            if (!have_width) fmt_str(hostfmt, &k, cap, "255");
        } else if (conv == 'c') {
            if (len != DEF && len != CHAR && len != SHORT)
                hle_fatal("Donald sscanf: wide chars unsupported");
            if (width > 255) hle_fatal("Donald sscanf: oversized %%c");
        } else if (strchr("diuoxXnp", conv)) {
            if (len == CHAR) fmt_str(hostfmt, &k, cap, "hh");
            else if (len == SHORT) fmt_add(hostfmt, &k, cap, 'h');
            else if (len == LONG64) fmt_str(hostfmt, &k, cap, "ll");
            /* 'l' deliberately discarded, since Win32 long is 32-bit. */
            if (conv == 'p') {
                if (len != DEF) hle_fatal("Donald sscanf: unsupported %%p length");
                conv = 'x'; /* 32-bit guest pointer, not 64-bit host pointer */
            }
        } else if (strchr("aAeEfFgG", conv)) {
            if (len == LONG32) fmt_add(hostfmt, &k, cap, 'l'); /* Win32 %lf = double */
            else if (len != DEF && len != SHORT)
                hle_fatal("Donald sscanf: unsupported floating length");
        } else if (!strlike) {
            hle_fatal("Donald sscanf: unsupported conversion %%%c", conv);
        }
        fmt_add(hostfmt, &k, cap, conv);
        if (conv == '[') {
            if (*fmt == '^') fmt_add(hostfmt, &k, cap, *fmt++);
            if (*fmt == ']') fmt_add(hostfmt, &k, cap, *fmt++);
            while (*fmt && *fmt != ']') fmt_add(hostfmt, &k, cap, *fmt++);
            if (*fmt != ']') hle_fatal("Donald sscanf: unterminated scanset");
            fmt_add(hostfmt, &k, cap, *fmt++);
        }
        if (!suppress) {
            if (ac >= 16) hle_fatal("Donald sscanf: too many guest destinations (>16)");
            dest[ac] = MEM32(g_esp + 12u + (uint32_t)ac * 4u);
            ++ac;
        }
    }
    *argc = ac;
    return 0;
}

static void donald_crt_sscanf(void) {
    const uint32_t src_va = A32(0), fmt_va = A32(1);
    if (!src_va || !fmt_va)
        hle_fatal("Donald sscanf: null string or format, %08X/%08X", src_va, fmt_va);
    const char *src = ASTR(0), *fmt = ASTR(1);
    char hostfmt[1024];
    uint32_t gp[16] = {0};
    unsigned n = 0;
    parse_guest_scanfmt(fmt, hostfmt, gp, &n);
    void *v[16] = {0};
    for (unsigned i = 0; i < n; ++i) {
        if (!gp[i]) hle_fatal("Donald sscanf: NULL output #%u for %.120s", i, fmt);
        v[i] = hle_ptr(gp[i]);
    }
    static unsigned logged = 0;
    if (logged++ < 40)
        fprintf(stderr, "[DONALD CRT] sscanf(input=%08X \"%.120s\", fmt=%08X \"%.100s\", hostfmt=\"%.100s\", outputs=%u)\n",
                src_va, src, fmt_va, fmt, hostfmt, n);
    int r = sscanf(src, hostfmt,
                   v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7],
                   v[8], v[9], v[10], v[11], v[12], v[13], v[14], v[15]);
    if (logged <= 40)
        fprintf(stderr, "[DONALD CRT] sscanf -> matched=%d\n", r);
    RET((uint32_t)(int32_t)r, 0);
}
static const win32hle_shim donald_crt38_shims[] = {
    { "sscanf", donald_crt_sscanf },
    { NULL, NULL }
};
void donald_crt38_install(void) {
    win32hle_register(donald_crt38_shims);
    const uint32_t va = hle_resolve("sscanf");
    if (!va || !hle_name(va) || strcmp(hle_name(va), "sscanf"))
        hle_fatal("Donald: failed to register sscanf");
    fprintf(stderr, "[DONALD CRT] sscanf zarejestrowany: %08X (cdecl, x86 guest args)\n", va);
}
