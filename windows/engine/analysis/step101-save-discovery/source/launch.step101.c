#include <stdint.h>
extern void donald_crt70_install(void);
extern void donald_crt71_install(void);
extern void donald_crt72_install(void);
extern void donald_crt73_install(void);
extern void donald_crt74_install(void);
extern void donald_crt75_install(void);
extern void donald_crt76_install(void);
extern void donald_crt77_install(void);
extern void donald_crt78_install(void);
extern void donald_crt79_install(void);
extern void donald_crt80_install(void);
extern void donald_crt81_install(void);
extern void donald_crt82_install(void);
extern void donald_crt83_install(void);
extern void donald_crt84_install(void);
extern void donald_crt85_install(void);
extern void donald_crt86_install(void);
extern void donald_crt87_install(void);
extern void donald_crt89_install(void);
extern void donald_crt91_install(void);
extern void donald_crt92_install(void);
extern void donald_crt95_install(void);
extern void donald_crt99_install(void);
extern void donald_crt38_install(void);
#include <stdint.h>
extern void donald_crt37_install(void);
#include <stdint.h>
extern void donald_crt36_install(void);
#include <stdint.h>
extern void donald_crt35_install(void);
#include <stdint.h>
extern void donald_crt34_install(void);
#include <stdlib.h>
extern void donald_cd_install(void);
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include "host.h"
#include "win32hle.h"
#include "../../step99-save-load/../step71-floor/crt-audit.inc"

/*
 * MSVCRT: void __cdecl __set_app_type(int type)
 *
 * Funkcja wybiera typ aplikacji w runtime MSVC.
 * Na razie zapisujemy argument diagnostycznie.
 *
 * To __cdecl: zdejmujemy adres powrotu,
 * a argument usuwa oryginalny kod wywolujacy.
 */
static void donald_set_app_type(void) {
    fprintf(stderr,
            "[DONALD] __set_app_type(%u)\n",
            A32(0));

    RETV(0);
}


/* Zmienne CRT przechowywane w pamieci goscia. */
static uint32_t *donald_fmode = NULL;
static uint32_t *donald_commode = NULL;

static void donald_p_fmode(void) {
    if (!donald_fmode) {
        donald_fmode = hle_heap_alloc(4, 1);
        if (!donald_fmode)
            hle_fatal("Brak pamieci dla _fmode");

        *donald_fmode = 0x4000u; /* _O_TEXT */
        fprintf(stderr, "[DONALD] _fmode zainicjalizowany\n");
    }
    RETP(donald_fmode, 0);
}

static void donald_p_commode(void) {
    if (!donald_commode) {
        donald_commode = hle_heap_alloc(4, 1);
        if (!donald_commode)
            hle_fatal("Brak pamieci dla _commode");

        *donald_commode = 0;
        fprintf(stderr, "[DONALD] _commode zainicjalizowany\n");
    }
    RETP(donald_commode, 0);
}


/* DONALD_CONTROLFP_SHIM
 * MSVCRT _controlfp, wariant x87 dla 32-bitowego goscia.
 * Konwersja bitow MSVCRT <-> slowo sterujace x87.
 */
static unsigned int donald_fp_to_msvc(uint16_t cw) {
    unsigned int v = 0;

    if (cw & 0x0001u) v |= 0x00000010u; /* invalid */
    if (cw & 0x0002u) v |= 0x00080000u; /* denormal */
    if (cw & 0x0004u) v |= 0x00000008u; /* div zero */
    if (cw & 0x0008u) v |= 0x00000004u; /* overflow */
    if (cw & 0x0010u) v |= 0x00000002u; /* underflow */
    if (cw & 0x0020u) v |= 0x00000001u; /* inexact */

    v |= ((unsigned int)(cw & 0x0C00u) >> 2);

    switch (cw & 0x0300u) {
        case 0x0000u: v |= 0x00020000u; break; /* 24 bit */
        case 0x0200u: v |= 0x00010000u; break; /* 53 bit */
        case 0x0300u: break;                   /* 64 bit */
    }

    if (cw & 0x1000u) v |= 0x00040000u;

    return v;
}

static void donald_controlfp(void) {
    unsigned int newval = A32(0);
    unsigned int requested_mask = A32(1);

    /* _controlfp nie zmienia maski wyjatku denormalnego.
     * DN/SSE nie sa jeszcze emulowane przez ten shim.
     */
    unsigned int mask = requested_mask & 0x0007031Fu;

    unsigned int current = donald_fp_to_msvc(g_fpu_cw);
    unsigned int result =
        (current & ~mask) | (newval & mask);

    uint16_t cw = g_fpu_cw;

    if (mask & 0x00000010u)
        cw = (cw & ~0x0001u) |
             ((result & 0x00000010u) ? 0x0001u : 0);

    if (mask & 0x00000008u)
        cw = (cw & ~0x0004u) |
             ((result & 0x00000008u) ? 0x0004u : 0);

    if (mask & 0x00000004u)
        cw = (cw & ~0x0008u) |
             ((result & 0x00000004u) ? 0x0008u : 0);

    if (mask & 0x00000002u)
        cw = (cw & ~0x0010u) |
             ((result & 0x00000002u) ? 0x0010u : 0);

    if (mask & 0x00000001u)
        cw = (cw & ~0x0020u) |
             ((result & 0x00000001u) ? 0x0020u : 0);

    if (mask & 0x00000300u)
        cw = (cw & ~0x0C00u) |
             (uint16_t)((result & 0x00000300u) << 2);

    if (mask & 0x00030000u) {
        unsigned int precision = result & 0x00030000u;

        if (precision == 0x00030000u)
            hle_fatal("_controlfp: invalid precision mode");

        uint16_t pc =
            precision == 0x00020000u ? 0x0000u :
            precision == 0x00010000u ? 0x0200u :
                                        0x0300u;

        cw = (cw & ~0x0300u) | pc;
    }

    if (mask & 0x00040000u)
        cw = (cw & ~0x1000u) |
             ((result & 0x00040000u) ? 0x1000u : 0);

    g_fpu_cw = cw;

    fprintf(stderr,
        "[DONALD] _controlfp(new=0x%08X, mask=0x%08X) "
        "-> result=0x%08X, x87=0x%04X\n",
        newval, requested_mask,
        donald_fp_to_msvc(cw), (unsigned int)cw);

    /* __cdecl: tylko adres powrotu;
     * argumenty usuwa kod gry.
     */
    RET(donald_fp_to_msvc(cw), 0);
}


/* DONALD_INITTERM_SHIM
 * MSVCRT: void __cdecl _initterm(_PVFV *first, _PVFV *last)
 *
 * Wywoluje niezerowe konstruktory z tablicy [first, last).
 */
static void donald_initterm(void) {
    const uint32_t first = A32(0), last = A32(1);
    const int valid_exe = first >= 0x00400000u && last <= 0x005C9000u;
    const int valid_gli = first >= 0x10500000u && last <= 0x1052B000u;
    fprintf(stderr, "[DONALD CRT49] _initterm(first=0x%08X, last=0x%08X, image=%s)\n",
            first, last, valid_exe ? "Donald.exe" : valid_gli ? "GliDX6vf.dll" : "INVALID");
    if (!(valid_exe || valid_gli) || last < first || ((first | last) & 3u) ||
        last - first > 0x4000u)
        hle_fatal("_initterm49: invalid table 0x%08X..0x%08X", first, last);
    int called = 0;
    for (uint32_t addr = first; addr < last; addr += 4u) {
        const uint32_t initializer = MEM32(addr);
        if (!initializer) continue;
        if (!recomp_lookup(initializer))
            hle_fatal("_initterm49: unlifted constructor 0x%08X at slot 0x%08X", initializer, addr);
        fprintf(stderr, "[DONALD CRT49] constructor slot=%08X target=%08X\n", addr, initializer);
        hle_call_guest(initializer, 0, NULL);
        ++called;
    }
    fprintf(stderr, "[DONALD CRT49] _initterm finished: %d constructors\n", called);
    RET(0u, 0);  /* MSVCRT cdecl: pop return address, caller pops 2 arguments */
}


/* DONALD_GETMAINARGS_SHIM
 * MSVCRT: int __cdecl __getmainargs(
 *   int *argc, char ***argv, char ***envp,
 *   int wildcard, _startupinfo *info)
 *
 * Wersja diagnostyczna: Donald.exe bez dodatkowych
 * argumentow, z pustym srodowiskiem.
 */
static uint32_t donald_argv_va = 0;
static uint32_t donald_env_va = 0;

static void donald_getmainargs(void) {
    uint32_t argc_out = A32(0);
    uint32_t argv_out = A32(1);
    uint32_t env_out  = A32(2);
    uint32_t wildcard = A32(3);

    if (!argc_out || !argv_out || !env_out)
        hle_fatal("__getmainargs: pusty wskaznik wyjsciowy");

    if (!donald_argv_va) {
        uint32_t name_va = hle_guest_strdup("Donald.exe");

        void *argv_mem = hle_alloc(8);
        void *env_mem  = hle_alloc(4);

        if (!name_va || !argv_mem || !env_mem)
            hle_fatal("__getmainargs: brak pamieci");

        donald_argv_va = hle_va(argv_mem);
        donald_env_va  = hle_va(env_mem);

        MEM32(donald_argv_va) = name_va;
        MEM32(donald_argv_va + 4) = 0;
        MEM32(donald_env_va) = 0;
    }

    MEM32(argc_out) = 1;
    MEM32(argv_out) = donald_argv_va;
    MEM32(env_out)  = donald_env_va;

    fprintf(stderr,
        "[DONALD] __getmainargs: argc=1, "
        "argv=0x%08X, envp=0x%08X, wildcard=%u\n",
        donald_argv_va, donald_env_va, wildcard);

    /* __cdecl: usuwamy tylko adres powrotu.
     * Kod gry sam zwolni 5 argumentow.
     */
    RET(0, 0);
}


/* DONALD_ACMDLN_SHIM
 * MSVCRT: char ** __cdecl __p__acmdln(void)
 *
 * Zwraca adres zmiennej zawierajacej
 * wskaznik do wiersza polecen.
 */
static uint32_t *donald_acmdln_slot = NULL;

static void donald_p_acmdln(void) {
    if (!donald_acmdln_slot) {
        uint32_t text_va = hle_guest_strdup("Donald.exe");

        donald_acmdln_slot = hle_heap_alloc(4, 1);

        if (!text_va || !donald_acmdln_slot)
            hle_fatal("__p__acmdln: brak pamieci");

        *donald_acmdln_slot = text_va;

        fprintf(stderr,
            "[DONALD] _acmdln: tekst=0x%08X, slot=0x%08X\n",
            text_va, hle_va(donald_acmdln_slot));
    }

    /* Zwracamy adres zmiennej char*,
       a nie adres samego tekstu. */
    RETP(donald_acmdln_slot, 0);
}


/* DONALD_ACCESS_SHIM
 * MSVCRT: int __cdecl _access(const char *path, int mode)
 *
 * mode:
 * 0 - sprawdzenie istnienia
 * 2 - prawo zapisu
 * 4 - prawo odczytu
 * 6 - odczyt i zapis
 */
static void donald_access(void) {
    const char *guest = ASTR(0);
    uint32_t mode = A32(1);

    char host[1024] = {0};
    int result = -1;

    if (guest && !(mode & ~6u)) {
        int exists =
            hle_host_path(guest, host, sizeof host);

        if (exists) {
            int posix_mode =
                (mode == 0) ? F_OK : (int)mode;

            if (access(host, posix_mode) == 0)
                result = 0;
        }
    }

    static unsigned int calls = 0;

    if (calls++ < 40) {
        fprintf(stderr,
            "[DONALD] _access(\"%s\", %u) "
            "-> %d [host: %s]\n",
            guest ? guest : "(NULL)",
            mode,
            result,
            host[0] ? host : "(brak mapowania)");
    }

    /* __cdecl - argumenty sprzata kod gry. */
    RET((uint32_t)result, 0);
}

static const win32hle_shim donald_crt[] = {
    { "__set_app_type", donald_set_app_type },
    { "__p__fmode", donald_p_fmode },
    { "__p__commode", donald_p_commode },
    { "_controlfp", donald_controlfp },
    { "_initterm", donald_initterm },
    { "__getmainargs", donald_getmainargs },
    { "__p__acmdln", donald_p_acmdln },
    { "_access", donald_access },
    { NULL, NULL }
};

extern const win32hle_shim donald_stdio_shims[];
extern const win32hle_shim donald_searchpath_shims[];
extern const win32hle_shim donald_heap_shims[];

int main(int argc, char **argv) {
#ifdef _WIN32
    extern void dpc_install_crash_handler(void);dpc_install_crash_handler();
#endif
    if (argc < 2) {
        fprintf(stderr, "Podaj sciezke do Donald.exe\n");
        return 1;
    }

    recomp_host_init();
    donald_cd_install();
    donald_crt34_install();
    donald_crt35_install();
    donald_crt36_install();
    donald_crt37_install();
    donald_crt38_install();
    donald_crt70_install();
    donald_crt71_install();
    donald_crt72_install();
    donald_crt73_install();
    donald_crt74_install();
    donald_crt75_install();
    donald_crt76_install();
    donald_crt77_install();
    donald_crt78_install();
    donald_crt79_install();
    donald_crt80_install();
    donald_crt81_install();
    donald_crt82_install();
    donald_crt83_install();
    donald_crt87_install(); /* first registration wins for hardened remove */
    donald_crt84_install();
    donald_crt85_install();
    donald_crt86_install();
    donald_crt89_install();
    donald_crt91_install();
    donald_crt92_install();
    donald_crt95_install();
    donald_crt99_install();
    /* DONALD_STDIO_BRIDGE */
    win32hle_register(donald_stdio_shims);
    /* DONALD_SEARCHPATH_REGISTER */
    win32hle_register(donald_searchpath_shims);
    /* DONALD_HEAP_REGISTER */
    win32hle_register(donald_heap_shims);

    const char *compat = getenv("DONALD_COMPAT_C");
    const char *original = getenv("DONALD_ORIGINAL_DIR");
    const char *overlay = getenv("DONALD_SAVE_OVERLAY");

    if (compat && *compat)
        hle_set_drive('C', compat);

    if (original && overlay) {
        hle_set_drive('D', original);
        hle_set_overlay(original, overlay);
    }

    fprintf(stderr, "[DONALD] Wirtualny dysk C: %s, D: %s\n",
            compat ? compat : "(brak)",
            original ? original : "(brak)");

    hle_set_command_line("Donald.exe");
    win32hle_register(donald_crt);
    donald_crt71_audit();

    fprintf(stderr, "[DONALD] Start diagnostyczny\n");

    int rc = recomp_host_boot_permissive(argv[1]);
    if (rc != 0) return rc;

    /* DONALD_ADJUST_FDIV_DATA_FIX
     * _adjust_fdiv to zmienna MSVCRT, a nie funkcja.
     * Poprawiamy jej wpis IAT dla tej konkretnej wersji Donald.exe.
     */
    {
        const uint32_t import_va = 0x005C55D0u;
        uint32_t old_va = MEM32(import_va);
        const char *name = hle_name(old_va);

        if (!name || strcmp(name, "_adjust_fdiv") != 0) {
            fprintf(stderr,
                    "[DONALD] Nieprawidlowy import pod 0x%08X: %s\n",
                    import_va, name ? name : "(nieznany)");
            return 3;
        }

        uint32_t *adjust = hle_heap_alloc(4, 1);
        if (!adjust) {
            fprintf(stderr, "[DONALD] Brak pamieci dla _adjust_fdiv\n");
            return 4;
        }

        *adjust = 0;

        MEM32(import_va) = hle_va(adjust);

        fprintf(stderr,
                "[DONALD] _adjust_fdiv DATA naprawiony: 0x%08X -> 0x%08X\n",
                old_va, MEM32(import_va));
    }


    fprintf(stderr, "[DONALD] Uruchamiam kod gry...\n");

    if (getenv("DONALD_VISIBLE") && hle_screen_open("DonaldPCRecomp", 0, 0) != 0)
        hle_fatal("Donald: cannot open native SDL display");
    return (int)recomp_host_run();
}
