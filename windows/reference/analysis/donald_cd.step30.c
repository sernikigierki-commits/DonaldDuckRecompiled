#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include "win32hle.h"

/* PCRecomp udostepnia tylko C: i Z: i zglasza dyski jako DRIVE_FIXED.
 * Dodajemy D: jako DRIVE_CDROM dla tej jednej gry i mapujemy do katalogu.
 * Odpowiadamy na wywolania poprzez prywatne nazwy shimow, aby nie
 * zaklocac oryginalnego rejestru hosta. */
static uint32_t orig_drive_type, orig_volume;
static int have_cd;
static const char *label;
static unsigned drive_calls, vol_calls;

static int drive_d(const char *r) {
    return have_cd && r && (r[0] == 'D' || r[0] == 'd') && r[1] == ':';
}
static void cd_GetLogicalDrives(void) {
    fprintf(stderr, "[DONALD CD] GetLogicalDrives -> C: D: Z:\n");
    RET((1u << 2) | (1u << 3) | (1u << 25), 0);
}
static void cd_GetLogicalDriveStringsA(void) {
    static const char roots[] = "C:\\\0D:\\\0Z:\\\0";
    uint32_t n = A32(0), out = A32(1);
    static int logged;
    if (!logged++) fprintf(stderr, "[DONALD CD] GetLogicalDriveStringsA -> C: D: Z: (cap=%u)\n", n);
    if (!out || n < sizeof roots) RET((uint32_t)sizeof roots, 2);
    memcpy(hle_ptr(out), roots, sizeof roots);
    RET((uint32_t)sizeof roots - 1u, 2);
}
static void cd_GetDriveTypeA(void) {
    const char *root = ASTR(0);
    if (drive_calls++ < 12)
        fprintf(stderr, "[DONALD CD] GetDriveTypeA(\"%s\") -> %s\n",
                root ? root : "(null)", drive_d(root) ? "5 DRIVE_CDROM" : "oryginalny HLE");
    if (drive_d(root)) RET(5u, 1);
    if (orig_drive_type) { recomp_lookup_import(orig_drive_type)(); return; }
    RET(1u, 1);
}
static void cd_GetVolumeInformationA(void) {
    const char *root = ASTR(0);
    if (vol_calls++ < 12)
        fprintf(stderr, "[DONALD CD] GetVolumeInformationA(\"%s\") -> %s\n",
                root ? root : "(null)", drive_d(root) ? label : "oryginalny HLE");
    if (!drive_d(root)) {
        if (orig_volume) { recomp_lookup_import(orig_volume)(); return; }
        RET(0u, 8);
    }
    char *name = ASTR(1), *fs = ASTR(6);
    if (name && A32(2)) snprintf(name, A32(2), "%s", label);
    if (A32(3)) MEM32(A32(3)) = 0;  /* nie znamy prawdziwego numeru seryjnego nosnika */
    if (A32(4)) MEM32(A32(4)) = 255;
    if (A32(5)) MEM32(A32(5)) = 0x00080002u; /* READ_ONLY_VOLUME, CASE_PRESERVED */
    if (fs && A32(7)) snprintf(fs, A32(7), "CDFS");
    RET(1u, 8);
}
static const win32hle_shim cd_shims[] = {
    { "donald.cd.GetLogicalDrives", cd_GetLogicalDrives },
    { "donald.cd.GetLogicalDriveStringsA", cd_GetLogicalDriveStringsA },
    { "donald.cd.GetDriveTypeA", cd_GetDriveTypeA },
    { "donald.cd.GetVolumeInformationA", cd_GetVolumeInformationA },
    { NULL, NULL }
};

/* Wywolaj po recomp_host_init(), a przed zaladowaniem Donald.exe. */
void donald_cd_install(void) {
    orig_drive_type = hle_resolve("GetDriveTypeA");
    orig_volume = hle_resolve("GetVolumeInformationA");
    const char *root = getenv("DONALD_CD_ROOT");
    label = getenv("DONALD_CD_LABEL");
    if (!label || !*label) label = "DONALD"; /* WYLACZNIE domyslna etykieta testowa */
    struct stat st;
    have_cd = root && *root && stat(root, &st) == 0 && S_ISDIR(st.st_mode);
    if (have_cd) hle_set_drive('D', root);
    win32hle_register(cd_shims);
    fprintf(stderr, "[DONALD CD] D: %s, etykieta TESTOWA=\"%s\", gotowy=%d\n",
            root ? root : "(brak)", label, have_cd);
}

/* Podmieniamy tylko dynamiczne odczyty tych 4 API. */
uint32_t donald_cd_resolve(const char *name) {
    static const char *const names[] = {
        "GetLogicalDrives", "GetLogicalDriveStringsA",
        "GetDriveTypeA", "GetVolumeInformationA"
    };
    for (size_t i=0; i<sizeof(names)/sizeof(names[0]); i++)
        if (strcmp(name, names[i]) == 0) {
            char key[64];
            snprintf(key, sizeof key, "donald.cd.%s", name);
            return hle_resolve(key);
        }
    return 0;
}
