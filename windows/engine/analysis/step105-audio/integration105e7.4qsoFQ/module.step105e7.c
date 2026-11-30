#ifndef _WIN32
#define DPC_HOST_ABSOLUTE(p) ((p)&&(p)[0]=='/')
#endif
/*
 * module.c - modules and their resources: LoadLibraryA, GetModuleHandleA,
 * GetModuleFileNameA, GetProcAddress, FindResourceA and friends, LoadStringA,
 * and the current directory.
 *
 * Three kinds of module:
 *   - the main image, mapped by the host at its base (hle_module_add);
 *   - a DLL file the guest loads, mapped wherever there is room and
 *     relocated (resource DLLs: its code, if any, is not lifted and is never
 *     run);
 *   - a system DLL (kernel32, ddraw, ...), which has no image: its handle is a
 *     pseudo-module whose GetProcAddress answers from the shim registry.
 */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include "win32hle.h"
#include "pe_loader.h"

#define ERROR_MOD_NOT_FOUND       126u
#define ERROR_PROC_NOT_FOUND      127u
#define ERROR_RESOURCE_NOT_FOUND 1814u

#define MAX_MODULES 32
static struct {
    char     guest[260];          /* full guest path, C:\...\name.dll */
    char     base_name[64];       /* lower case, for matching */
    uint32_t base, rsrc, rsrc_size;
    int      system, refs;
} g_mod[MAX_MODULES];
static int g_nmod;
static int g_main = -1;

static const char *const g_system[] = {
    "kernel32", "user32", "gdi32", "advapi32", "shell32", "ole32", "oleaut32", "winmm",
    "wsock32", "ws2_32", "ddraw", "dsound", "dinput", "version", "comctl32", "comdlg32",
    "ntdll", "msvcrt", "imm32", "mpr", "rpcrt4", "uuid", "dplayx", "d3dim",
};

static void base_of(const char *path, char *out, size_t n) {
    const char *b = path + strlen(path);
    while (b > path && b[-1] != '\\' && b[-1] != '/' && b[-1] != ':') b--;
    size_t k = 0;
    for (; b[k] && k + 1 < n; k++) out[k] = (char)(b[k] >= 'A' && b[k] <= 'Z' ? b[k] + 32 : b[k]);
    out[k] = 0;
    if (!strchr(out, '.') && k + 4 < n) strcat(out, ".dll");
}

static int find_mod(uint32_t h) {
    if (!h && g_main >= 0) return g_main;
    for (int i = 0; i < g_nmod; i++) if (g_mod[i].base == h) return i;
    return -1;
}
static int find_by_name(const char *name) {
    char b[64];
    base_of(name, b, sizeof b);
    for (int i = 0; i < g_nmod; i++) if (!strcmp(g_mod[i].base_name, b)) return i;
    return -1;
}

int hle_module_add(const char *guest_path, uint32_t base, uint32_t rsrc_rva, uint32_t rsrc_size, int main_image) {
    if (g_nmod >= MAX_MODULES) return -1;
    int i = g_nmod++;
    snprintf(g_mod[i].guest, sizeof g_mod[i].guest, "%s", guest_path);
    base_of(guest_path, g_mod[i].base_name, sizeof g_mod[i].base_name);
    g_mod[i].base = base, g_mod[i].rsrc = rsrc_rva, g_mod[i].rsrc_size = rsrc_size, g_mod[i].refs = 1;
    if (main_image) g_main = i;
    return i;
}

/* Older hosts set only the main image's path. */
void hle_set_module_path(const char *real) {
    char g[260];
    hle_guest_path(real, g, sizeof g);
    if (g_main >= 0) snprintf(g_mod[g_main].guest, sizeof g_mod[g_main].guest, "%s", g);
    else hle_module_add(g, 0x00400000u, 0, 0, 1);
}

static uint32_t system_module(const char *name) {
    char b[64];
    base_of(name, b, sizeof b);
    char *dot = strrchr(b, '.');
    if (dot && strcmp(dot, ".dll")) return 0;
    if (dot) *dot = 0;
    for (size_t k = 0; k < sizeof g_system / sizeof *g_system; k++)
        if (!strcmp(b, g_system[k])) {
            int i = find_by_name(name);
            if (i < 0) {
                i = hle_module_add(name, 0x7E000000u + 0x10000u * (uint32_t)k, 0, 0, 0);
                if (i < 0) return 0;
                g_mod[i].system = 1;
            }
            return g_mod[i].base;
        }
    return 0;
}

static void k_GetModuleHandleA(void) {
    const char *name = ASTR(0);
    if (!name) RET(g_main >= 0 ? g_mod[g_main].base : 0x00400000u, 1);
    int i = find_by_name(name);
    if (i >= 0) RET(g_mod[i].base, 1);
    uint32_t s = system_module(name);
    if (!s) hle_set_last_error(ERROR_MOD_NOT_FOUND);
    RET(s, 1);
}

static void k_GetModuleFileNameA(void) {                 /* (hModule, buf, size) */
    int i = find_mod(A32(0));
    char *buf = ASTR(1);
    uint32_t size = A32(2);
    char sys[300];
    const char *p = i < 0 ? NULL : g_mod[i].system ? (snprintf(sys, sizeof sys, "C:\\WINDOWS\\SYSTEM32\\%s", g_mod[i].base_name), sys)
                                                   : g_mod[i].guest;
    if (!p) { hle_set_last_error(ERROR_MOD_NOT_FOUND); RET(0, 3); }
    uint32_t n = (uint32_t)strlen(p);
    if (!buf || !size) RET(0, 3);
    if (n >= size) n = size - 1;
    memcpy(buf, p, n), buf[n] = 0;
    RET(n, 3);
}

/* Step105E7: private rebased images; not the original on-disk DLLs. */
static const struct { uint32_t base, ordinal; const char *name; uint32_t va; } audio105_exports[] = {
    {0x30000000u, 1u, "_SND_fn_bCanFreeDataSample@0", 0x3000A110u},
    {0x30000000u, 2u, "_SND_fn_bCanSetupTargetSxd@0", 0x3000BD60u},
    {0x30000000u, 3u, "_SND_fn_bCheckVersionResourceSxd@4", 0x3000B270u},
    {0x30000000u, 4u, "_SND_fn_bDoTransitionWithFadeSxd2@12", 0x3000BB90u},
    {0x30000000u, 5u, "_SND_fn_bDoTransitionWithFadeSxd@8", 0x3000BB30u},
    {0x30000000u, 6u, "_SND_fn_bGetDolbySample@0", 0x30009260u},
    {0x30000000u, 7u, "_SND_fn_bGetReverseStereoSxd@0", 0x3000B320u},
    {0x30000000u, 8u, "_SND_fn_bGetStereoSxd@0", 0x3000B2F0u},
    {0x30000000u, 9u, "_SND_fn_bIsResLoadedSxd@4", 0x3000B100u},
    {0x30000000u, 10u, "_SND_fn_bIsResourceLoopingSxd@4", 0x3000B150u},
    {0x30000000u, 11u, "_SND_fn_bLoadResBinarySxd@12", 0x3000AFE0u},
    {0x30000000u, 12u, "_SND_fn_bLoadResScriptSxd@8", 0x3000AF40u},
    {0x30000000u, 13u, "_SND_fn_bSetNextTransitionSxd@8", 0x3000BAD0u},
    {0x30000000u, 14u, "_SND_fn_bSetParamSxd@8", 0x3000AC60u},
    {0x30000000u, 15u, "_SND_fn_bSetParamTransitionSxd@8", 0x3000BA40u},
    {0x30000000u, 16u, "_SND_fn_bSetResourceStaticVolumeSxd@8", 0x3000C2D0u},
    {0x30000000u, 17u, "_SND_fn_bTestInitBnkSxd@4", 0x3000BDA0u},
    {0x30000000u, 18u, "_SND_fn_bTestInitSxd@0", 0x3000B450u},
    {0x30000000u, 19u, "_SND_fn_bTestIsPlayingSxd@4", 0x3000AD10u},
    {0x30000000u, 20u, "_SND_fn_eGetMainFormatSxd@0", 0x3000C290u},
    {0x30000000u, 21u, "_SND_fn_iInitBnkSxd@4", 0x3000BD90u},
    {0x30000000u, 22u, "_SND_fn_iInitSxd@4", 0x3000B330u},
    {0x30000000u, 23u, "_SND_fn_lCreateMicroSxd@4", 0x3000B4C0u},
    {0x30000000u, 24u, "_SND_fn_lCreateNewBufferExSxd@16", 0x3000B860u},
    {0x30000000u, 25u, "_SND_fn_lCreateNewBufferSxd@28", 0x3000B6B0u},
    {0x30000000u, 26u, "_SND_fn_lGetNbVoiceOptimumSxd@0", 0x3000C2C0u},
    {0x30000000u, 27u, "_SND_fn_lGetNbVoiceWishedSxd@0", 0x3000C2B0u},
    {0x30000000u, 28u, "_SND_fn_lGetPosBufferExSxd@4", 0x3000B8E0u},
    {0x30000000u, 29u, "_SND_fn_lPlaySxd@20", 0x3000AB00u},
    {0x30000000u, 30u, "_SND_fn_lPlayTransitionExSxd@20", 0x3000B960u},
    {0x30000000u, 31u, "_SND_fn_lPlayTransitionSxd@16", 0x3000B950u},
    {0x30000000u, 32u, "_SND_fn_lPushBufferExSxd@8", 0x3000B920u},
    {0x30000000u, 33u, "_SND_fn_pvGetPtrBufferSxd@4", 0x3000B7F0u},
    {0x30000000u, 34u, "_SND_fn_rGetLengthSxd@4", 0x3000B200u},
    {0x30000000u, 35u, "_SND_fn_rGetNormeSxd@4", 0x3000A920u},
    {0x30000000u, 36u, "_SND_fn_rGetPosBufferSxd@4", 0x3000B820u},
    {0x30000000u, 37u, "_SND_fn_rGetPosSxd@4", 0x3000B190u},
    {0x30000000u, 38u, "_SND_fn_ucGetSoundVolumeSxd@0", 0x3000B2D0u},
    {0x30000000u, 39u, "_SND_fn_vConvertResDiskToMemSxd@12", 0x3000AF10u},
    {0x30000000u, 40u, "_SND_fn_vDeleteBufferSxd@4", 0x3000B760u},
    {0x30000000u, 41u, "_SND_fn_vDesInitAllBnkSxd@0", 0x3000BDC0u},
    {0x30000000u, 42u, "_SND_fn_vDesInitBnkSxd@4", 0x3000BDB0u},
    {0x30000000u, 43u, "_SND_fn_vDesInitSxd@0", 0x3000B460u},
    {0x30000000u, 44u, "_SND_fn_vDestroyMicroSxd@4", 0x3000B640u},
    {0x30000000u, 45u, "_SND_fn_vForceReleaseDriverSxd@0", 0x3000BD10u},
    {0x30000000u, 46u, "_SND_fn_vForceRestoreDriverSxd@0", 0x3000BD20u},
    {0x30000000u, 47u, "_SND_fn_vGetTargetLabelSxd@8", 0x3000BD30u},
    {0x30000000u, 48u, "_SND_fn_vParam3Dto2D@8", 0x3000A650u},
    {0x30000000u, 49u, "_SND_fn_vPauseBufferSxd@4", 0x3000B790u},
    {0x30000000u, 50u, "_SND_fn_vPauseSxd@4", 0x3000AE30u},
    {0x30000000u, 51u, "_SND_fn_vPauseTransitionSxd@4", 0x3000BC50u},
    {0x30000000u, 52u, "_SND_fn_vReleaseDriverSxd@0", 0x3000BCF0u},
    {0x30000000u, 53u, "_SND_fn_vRemoveCallbackSxd@4", 0x3000ABF0u},
    {0x30000000u, 54u, "_SND_fn_vRestoreDriverSxd@0", 0x3000BD00u},
    {0x30000000u, 55u, "_SND_fn_vResumeBufferSxd@4", 0x3000B7C0u},
    {0x30000000u, 56u, "_SND_fn_vResumeSxd@4", 0x3000AEA0u},
    {0x30000000u, 57u, "_SND_fn_vResumeTransitionSxd@4", 0x3000BCA0u},
    {0x30000000u, 58u, "_SND_fn_vSetDefaultRollOffSxd@4", 0x3000BDD0u},
    {0x30000000u, 59u, "_SND_fn_vSetDolbySample@4", 0x30009250u},
    {0x30000000u, 60u, "_SND_fn_vSetDopplerFactorSxd@4", 0x3000B4B0u},
    {0x30000000u, 61u, "_SND_fn_vSetEffectSxd@4", 0x3000B4A0u},
    {0x30000000u, 62u, "_SND_fn_vSetMicroParamSxd@8", 0x3000B5A0u},
    {0x30000000u, 63u, "_SND_fn_vSetNbVoiceWishedSxd@8", 0x3000C250u},
    {0x30000000u, 64u, "_SND_fn_vSetParamBufferSxd@8", 0x3000B730u},
    {0x30000000u, 65u, "_SND_fn_vSetReverseStereoSxd@4", 0x3000B300u},
    {0x30000000u, 66u, "_SND_fn_vSetSoundVolumeSxd@4", 0x3000B2C0u},
    {0x30000000u, 67u, "_SND_fn_vSetStereoSxd@4", 0x3000B2E0u},
    {0x30000000u, 68u, "_SND_fn_vSetupTargetSxd@0", 0x3000BD50u},
    {0x30000000u, 69u, "_SND_fn_vStopSxd@4", 0x3000AD90u},
    {0x30000000u, 70u, "_SND_fn_vStopTransitionSxd@4", 0x3000BC00u},
    {0x30000000u, 71u, "_SND_fn_vSynchroSxd@0", 0x3000BD70u},
    {0x30000000u, 72u, "_SND_fn_vUnLoadResSxd@4", 0x3000B0A0u},
    {0x31000000u, 1u, "_SND_fn_bCanFreeDataADPCM@0", 0x31005900u},
    {0x31000000u, 2u, "_SND_fn_bCanSetupTargetSxdADPCM@0", 0x31005900u},
    {0x31000000u, 3u, "_SND_fn_bCheckVersionResourceSxdADPCM@4", 0x31005990u},
    {0x31000000u, 4u, "_SND_fn_bDoTransitionWithFadeSxdADPCM2@12", 0x310058B0u},
    {0x31000000u, 5u, "_SND_fn_bDoTransitionWithFadeSxdADPCM@8", 0x31005890u},
    {0x31000000u, 6u, "_SND_fn_bGetReverseStereoSxdADPCM@0", 0x31005600u},
    {0x31000000u, 7u, "_SND_fn_bGetStereoSxdADPCM@0", 0x31005650u},
    {0x31000000u, 8u, "_SND_fn_bIsLibActiveSxdADPCM@0", 0x31002FE0u},
    {0x31000000u, 9u, "_SND_fn_bIsResLoadedSxdADPCM@4", 0x310057E0u},
    {0x31000000u, 10u, "_SND_fn_bIsResourceLoopingSxdADPCM@4", 0x310055B0u},
    {0x31000000u, 11u, "_SND_fn_bLoadResBinaryAndConvertToWAVSxdADPCM@12", 0x310057B0u},
    {0x31000000u, 12u, "_SND_fn_bLoadResBinarySxdADPCM@12", 0x31005770u},
    {0x31000000u, 13u, "_SND_fn_bLoadResScriptAndConvertToWAVSxdADPCM@8", 0x31005790u},
    {0x31000000u, 14u, "_SND_fn_bLoadResScriptSxdADPCM@8", 0x31005750u},
    {0x31000000u, 15u, "_SND_fn_bSetNextTransitionSxdADPCM@8", 0x31005870u},
    {0x31000000u, 16u, "_SND_fn_bSetParamSxdADPCM@8", 0x31005540u},
    {0x31000000u, 17u, "_SND_fn_bSetParamTransitionSxdADPCM@8", 0x31005840u},
    {0x31000000u, 18u, "_SND_fn_bSetResourceStaticVolumeSxdADPCM@8", 0x310059B0u},
    {0x31000000u, 19u, "_SND_fn_bTestInitSxdADPCM@0", 0x31005650u},
    {0x31000000u, 20u, "_SND_fn_bTestIsPlayingSxdADPCM@4", 0x31005570u},
    {0x31000000u, 21u, "_SND_fn_iInitSxdADPCM@4", 0x31005610u},
    {0x31000000u, 22u, "_SND_fn_lCreateNewBufferExSxdADPCM@16", 0x31005940u},
    {0x31000000u, 23u, "_SND_fn_lCreateNewBufferSxdADPCM@28", 0x31005680u},
    {0x31000000u, 24u, "_SND_fn_lGetNbVoiceWishedSxdADPCM@0", 0x310059A0u},
    {0x31000000u, 25u, "_SND_fn_lGetPosBufferExSxdADPCM@4", 0x31005740u},
    {0x31000000u, 26u, "_SND_fn_lPlaySxdADPCM@20", 0x310054E0u},
    {0x31000000u, 27u, "_SND_fn_lPlayTransitionSxdADPCM@20", 0x310057F0u},
    {0x31000000u, 28u, "_SND_fn_lPushBufferExSxdADPCM@8", 0x31005970u},
    {0x31000000u, 29u, "_SND_fn_pvGetPtrBufferSxdADPCM@4", 0x310057E0u},
    {0x31000000u, 30u, "_SND_fn_rGetLengthSxdADPCM@4", 0x310055D0u},
    {0x31000000u, 31u, "_SND_fn_rGetPosBufferSxdADPCM@4", 0x31005740u},
    {0x31000000u, 32u, "_SND_fn_rGetPosSxdADPCM@4", 0x310055C0u},
    {0x31000000u, 33u, "_SND_fn_ucGetSoundVolumeSxdADPCM@0", 0x310055E0u},
    {0x31000000u, 34u, "_SND_fn_vCreateMicroSxdADPCM@8", 0x31005670u},
    {0x31000000u, 35u, "_SND_fn_vDeleteBufferSxdADPCM@4", 0x31005710u},
    {0x31000000u, 36u, "_SND_fn_vDesInitSxdADPCM@0", 0x31005660u},
    {0x31000000u, 37u, "_SND_fn_vDestroyMicroSxdADPCM@4", 0x31003F00u},
    {0x31000000u, 38u, "_SND_fn_vGetTargetLabelSxdADPCM@8", 0x31005920u},
    {0x31000000u, 39u, "_SND_fn_vPauseBufferSxdADPCM@4", 0x31005720u},
    {0x31000000u, 40u, "_SND_fn_vPauseSxdADPCM@4", 0x31005590u},
    {0x31000000u, 41u, "_SND_fn_vPauseTransitionSxdADPCM@4", 0x310058E0u},
    {0x31000000u, 42u, "_SND_fn_vReleaseDriverSxdADPCM@0", 0x31005910u},
    {0x31000000u, 43u, "_SND_fn_vRemoveCallbackSxdADPCM@4", 0x31005530u},
    {0x31000000u, 44u, "_SND_fn_vRestoreDriverSxdADPCM@0", 0x31005910u},
    {0x31000000u, 45u, "_SND_fn_vResumeBufferSxdADPCM@4", 0x31005730u},
    {0x31000000u, 46u, "_SND_fn_vResumeSxdADPCM@4", 0x310055A0u},
    {0x31000000u, 47u, "_SND_fn_vResumeTransitionSxdADPCM@4", 0x310058F0u},
    {0x31000000u, 48u, "_SND_fn_vSetDefaultRollOffSxdADPCM@4", 0x31003F00u},
    {0x31000000u, 49u, "_SND_fn_vSetEffectSxdADPCM@4", 0x31005710u},
    {0x31000000u, 50u, "_SND_fn_vSetMicroParamSxdADPCM@8", 0x31005670u},
    {0x31000000u, 51u, "_SND_fn_vSetParamBufferSxdADPCM@8", 0x310056E0u},
    {0x31000000u, 52u, "_SND_fn_vSetReverseStereoSxdADPCM@4", 0x310055F0u},
    {0x31000000u, 53u, "_SND_fn_vSetSoundVolumeSxdADPCM@4", 0x31005710u},
    {0x31000000u, 54u, "_SND_fn_vSetStereoSxdADPCM@4", 0x31005710u},
    {0x31000000u, 55u, "_SND_fn_vSetupTargetSxdADPCM@0", 0x31005910u},
    {0x31000000u, 56u, "_SND_fn_vStopSxdADPCM@4", 0x31005580u},
    {0x31000000u, 57u, "_SND_fn_vStopTransitionSxdADPCM@4", 0x310058D0u},
    {0x31000000u, 58u, "_SND_fn_vSynchroSxdADPCM@0", 0x31005910u},
    {0x31000000u, 59u, "_SND_fn_vUnLoadResSxdADPCM@4", 0x310057D0u},
    {0x00400000u, 1u, "SND_PrintUsedStaticMemory", 0x0049AE40u},
    {0x00400000u, 10u, "SND_fn_bInitDataLoadSnd", 0x0040AB40u},
    {0x00400000u, 2u, "_SND_fn_bCanSetOptions@0", 0x0040AB40u},
    {0x00400000u, 3u, "_SND_fn_bEndLoadBanks@0", 0x00455310u},
    {0x00400000u, 4u, "_SND_fn_bEnterCriticalSectionForDriverThreadSnd@0", 0x00455FE0u},
    {0x00400000u, 5u, "_SND_fn_bGetCurrentDirectory@8", 0x00455A30u},
    {0x00400000u, 6u, "_SND_fn_bGetOneDataDirectory@12", 0x00455710u},
    {0x00400000u, 7u, "_SND_fn_bGetOptions@16", 0x0045A770u},
    {0x00400000u, 8u, "_SND_fn_bInitBank2@8", 0x00455290u},
    {0x00400000u, 9u, "_SND_fn_bInitBank@4", 0x00455280u},
    {0x00400000u, 11u, "_SND_fn_bIsDataDirectory@4", 0x004557C0u},
    {0x00400000u, 12u, "_SND_fn_bLoadBinaryBank@4", 0x00455440u},
    {0x00400000u, 13u, "_SND_fn_bLoadDataInMem@16", 0x00455AD0u},
    {0x00400000u, 14u, "_SND_fn_bLoadDataInMemAndSwap@20", 0x00455A50u},
    {0x00400000u, 15u, "_SND_fn_bSetCurrentDirectory@4", 0x00455A20u},
    {0x00400000u, 16u, "_SND_fn_bStartLoadBanks2@4", 0x00455220u},
    {0x00400000u, 17u, "_SND_fn_bStartLoadBanks@0", 0x00455210u},
    {0x00400000u, 18u, "_SND_fn_bTestSnd_MMX@0", 0x0045C840u},
    {0x00400000u, 19u, "_SND_fn_bTestSnd_Pentium@0", 0x0045C820u},
    {0x00400000u, 20u, "_SND_fn_bTestSnd_Win32@0", 0x0045C950u},
    {0x00400000u, 21u, "_SND_fn_bTestSnd_WinMM@4", 0x0045C880u},
    {0x00400000u, 22u, "_SND_fn_bTestSnd_WinNT@0", 0x0045C990u},
    {0x00400000u, 23u, "_SND_fn_bTryToEnterCriticalSectionThreadSnd@0", 0x00455E20u},
    {0x00400000u, 24u, "_SND_fn_bUnLoadBinaryBank@4", 0x004554C0u},
    {0x00400000u, 25u, "_SND_fn_czGetResNameFromEdId@4", 0x00456140u},
    {0x00400000u, 26u, "_SND_fn_dwFileSndLength@4", 0x00455AF0u},
    {0x00400000u, 27u, "_SND_fn_dwReadFileSnd@12", 0x00455C10u},
    {0x00400000u, 28u, "_SND_fn_dwSeekFileSnd@12", 0x00455C80u},
    {0x00400000u, 29u, "_SND_fn_dwWriteFileSnd@12", 0x00455C50u},
    {0x00400000u, 30u, "_SND_fn_hOpenFileReadSnd@4", 0x00455B00u},
    {0x00400000u, 31u, "_SND_fn_iErreurInit@4", 0x00452860u},
    {0x00400000u, 32u, "_SND_fn_iGetIdDataDirectory@4", 0x00455760u},
    {0x00400000u, 33u, "_SND_fn_iGetNumberOfBanks@0", 0x004550F0u},
    {0x00400000u, 34u, "_SND_fn_iGetNumberOfDataDirectory@0", 0x00455750u},
    {0x00400000u, 35u, "_SND_fn_iGetNumberOfEventInBank@4", 0x00455100u},
    {0x00400000u, 36u, "_SND_fn_pGetBinEvent@4", 0x00455180u},
    {0x00400000u, 37u, "_SND_fn_pGetBinRes@4", 0x004551C0u},
    {0x00400000u, 38u, "_SND_fn_pvMallocSnd@4", 0x0049AFA0u},
    {0x00400000u, 39u, "_SND_fn_pvMallocSndEx@8", 0x0049B040u},
    {0x00400000u, 40u, "_SND_fn_pvReAllocSnd@8", 0x0049B0E0u},
    {0x00400000u, 41u, "_SND_fn_pvReAllocSndEx@12", 0x0049B180u},
    {0x00400000u, 42u, "_SND_fn_rAbsRealSnd@4", 0x00459B50u},
    {0x00400000u, 43u, "_SND_fn_rDivRealRealSnd@8", 0x00459B30u},
    {0x00400000u, 44u, "_SND_fn_rDopplerPitch@16", 0x0045B1C0u},
    {0x00400000u, 45u, "_SND_fn_rGetDopplerFactor@0", 0x0045B290u},
    {0x00400000u, 46u, "_SND_fn_rMulRealRealQuickSnd@8", 0x00459AF0u},
    {0x00400000u, 47u, "_SND_fn_rMulRealRealSnd@8", 0x00459A20u},
    {0x00400000u, 48u, "_SND_fn_rNormeVectorSnd@4", 0x0045C620u},
    {0x00400000u, 49u, "_SND_fn_rPseudoNormeRealSnd@12", 0x00459B60u},
    {0x00400000u, 50u, "_SND_fn_rPseudoNormeVectorSnd@4", 0x0045C680u},
    {0x00400000u, 51u, "_SND_fn_rPseudoScalaireNormeVectorSnd@8", 0x0045C700u},
    {0x00400000u, 52u, "_SND_fn_rScalaireVectorSnd@8", 0x0045C6C0u},
    {0x00400000u, 53u, "_SND_fn_rSqrtRealSnd@4", 0x00459B10u},
    {0x00400000u, 54u, "_SND_fn_rtSndRealToSndRealTwin@8", 0x00459BC0u},
    {0x00400000u, 55u, "_SND_fn_szGetSoftDirectory@0", 0x00455610u},
    {0x00400000u, 56u, "_SND_fn_ucDistanceToVolume@4", 0x0045B0D0u},
    {0x00400000u, 57u, "_SND_fn_ucDistanceToVolumeEx@8", 0x0045B120u},
    {0x00400000u, 58u, "_SND_fn_ucPositionToDolby@12", 0x0045B370u},
    {0x00400000u, 59u, "_SND_fn_ucPositionToPan@16", 0x0045B2B0u},
    {0x00400000u, 60u, "_SND_fn_vAddDataDirectory@4", 0x00455620u},
    {0x00400000u, 61u, "_SND_fn_vCloseFileSnd@4", 0x00455CA0u},
    {0x00400000u, 62u, "_SND_fn_vDesInitBankSnd@0", 0x00455140u},
    {0x00400000u, 63u, "_SND_fn_vDesInitErrorSnd@0", 0x0049AE40u},
    {0x00400000u, 64u, "_SND_fn_vDesInitMallocSnd@0", 0x0049AF20u},
    {0x00400000u, 65u, "_SND_fn_vDesInitThreadSnd@0", 0x00455CF0u},
    {0x00400000u, 66u, "_SND_fn_vDisplayError@8", 0x004525C0u},
    {0x00400000u, 67u, "_SND_fn_vDisplayErrorEx@12", 0x00452620u},
    {0x00400000u, 68u, "_SND_fn_vEnterCriticalSectionForErrorDisplay@0", 0x00455F90u},
    {0x00400000u, 69u, "_SND_fn_vEnterCriticalSectionThreadSnd_@0", 0x00455D80u},
    {0x00400000u, 70u, "_SND_fn_vFreeSnd@4", 0x0049B230u},
    {0x00400000u, 71u, "_SND_fn_vFreeSndEx@8", 0x0049B2D0u},
    {0x00400000u, 72u, "_SND_fn_vGetDefaultRollOff@4", 0x0045B0B0u},
    {0x00400000u, 73u, "_SND_fn_vGetHModuleAdpcm@0", 0x00459C40u},
    {0x00400000u, 74u, "_SND_fn_vGetHModuleCd@0", 0x00459C30u},
    {0x00400000u, 75u, "_SND_fn_vGetHModuleDbg@0", 0x00459C00u},
    {0x00400000u, 76u, "_SND_fn_vGetHModuleMpeg@0", 0x00459C10u},
    {0x00400000u, 77u, "_SND_fn_vGetHModuleRecord@0", 0x00459C50u},
    {0x00400000u, 78u, "_SND_fn_vGetHModuleWav@0", 0x00459C20u},
    {0x00400000u, 79u, "_SND_fn_vInitBankSnd@4", 0x00455120u},
    {0x00400000u, 80u, "_SND_fn_vInitErrorSnd@4", 0x00452640u},
    {0x00400000u, 81u, "_SND_fn_vInitMallocSnd@0", 0x0049AE50u},
    {0x00400000u, 82u, "_SND_fn_vInitThreadSnd@0", 0x00455CB0u},
    {0x00400000u, 83u, "_SND_fn_vMouchardThreadsnd@8", 0x00455D20u},
    {0x00400000u, 84u, "_SND_fn_vProduitVectorSnd@12", 0x0045C740u},
    {0x00400000u, 85u, "_SND_fn_vPurgeDataDirectory@0", 0x00455700u},
    {0x00400000u, 86u, "_SND_fn_vQuitCriticalSectionForErrorDisplay@0", 0x00455FC0u},
    {0x00400000u, 87u, "_SND_fn_vQuitCriticalSectionThreadSnd@0", 0x00455ED0u},
    {0x00400000u, 88u, "_SND_fn_vRemoveDataDirectory@4", 0x00455690u},
    {0x00400000u, 89u, "_SND_fn_vResizeMemoryBlockSnd@8", 0x0049B370u},
    {0x00400000u, 90u, "_SND_fn_vResolveFileName@8", 0x004557E0u},
    {0x00400000u, 91u, "_SND_fn_vSetDefaultRollOff@4", 0x0045B090u},
    {0x00400000u, 92u, "_SND_fn_vSetDopplerFactor@4", 0x0045B260u},
    {0x00400000u, 93u, "_SND_fn_vSetOptions@12", 0x0045A7F0u},
    {0x00400000u, 94u, "_SND_fn_vSetResNameCallback@4", 0x00456130u},
    {0x00400000u, 95u, "_SND_fn_vSetSoftDirectory@4", 0x004555E0u},
    {0x00400000u, 96u, "_SND_fn_vSndRealTwinToSndReal@12", 0x00459B90u},
    {0x00400000u, 97u, "_SND_fn_vWaitForValueThreadSnd@8", 0x00455EF0u},
    {0x00400000u, 98u, "__snd_assert@12", 0x00452710u},
    {0x00400000u, 99u, "_dbgSND_fn_bGetAskedTheme@8", 0x004560B0u},
    {0x00400000u, 100u, "_dbgSND_fn_bGetThemePosition@12", 0x004560D0u},
    {0x00400000u, 101u, "_dbgSND_fn_bSetResourceStaticVolume@8", 0x00456160u},
    {0x00400000u, 102u, "_dbgSND_fn_lGetSizeOfSoundParam@4", 0x00456110u},
    {0x00400000u, 103u, "_dbgSND_fn_rGetDopplerFactor@0", 0x00456190u},
    {0x00400000u, 104u, "_dbgSND_fn_vGetInfoForObjectSound@16", 0x004560F0u},
    {0x00400000u, 105u, "_dbgSND_fn_vSendRequestSound@4", 0x004561A0u},
    {0x00400000u, 110u, "_snd_erreur_init@4", 0x004527F0u},
    {0x00400000u, 106u, "g_a_stSndBlocksInfo", 0x005C2920u},
    {0x00400000u, 107u, "g_ucSndModuleId", 0x004A457Cu},
    {0x00400000u, 108u, "gcSimulateNotU64", 0x0056730Cu},
    {0x00400000u, 109u, "gcSimulateRelease", 0x004A8A6Cu},
};
static uint32_t audio105_export(uint32_t base, uint32_t key) {
    const char *name=key>=65536u ? (const char*)hle_ptr(key) : NULL;
    for (size_t j=0; j<sizeof audio105_exports/sizeof audio105_exports[0]; ++j)
        if (audio105_exports[j].base==base &&
            (name ? !strcmp(name,audio105_exports[j].name) : key==audio105_exports[j].ordinal))
            return audio105_exports[j].va;
    return 0;
}
static uint32_t audio105_resolve(const char *name) {
    uint32_t va=hle_resolve(name);
    if (!va) {
        fprintf(stderr,"[105E7] IMPORT STUB %s\n",name);
        va=hle_resolve_or_stub(name);
    }
    return va;
}

static void k_LoadLibraryA(void) {
    const char *name = ASTR(0);
    if (!name) { hle_set_last_error(ERROR_MOD_NOT_FOUND); RET(0, 1); }
    int i = find_by_name(name);
    if (i >= 0) { g_mod[i].refs++; RET(g_mod[i].base, 1); }
    uint32_t s = system_module(name);
    if (s) RET(s, 1);
    char host[1024];
    int found = hle_host_path(name, host, sizeof host);
    if (!found && g_main >= 0) {                         /* the exe's own directory */
        char g[600];
        const char *bs = strrchr(g_mod[g_main].guest, '\\');
        snprintf(g, sizeof g, "%.*s\\%s", bs ? (int)(bs - g_mod[g_main].guest) : 0, g_mod[g_main].guest, name);
        found = hle_host_path(g, host, sizeof host);
    }
    pe_image img;
    char audio_name[64];
    base_of(name,audio_name,sizeof audio_name);
    if (!strcmp(audio_name,"wavmwbvr.dll") || !strcmp(audio_name,"apmmxbvr.dll"))
        hle_fatal("[105E7] unexpected unlifted MMX module: %s",audio_name);
    uint32_t audio_base=0, audio_entry=0, audio_span=0;
    const char *audio_file=NULL;
    if (!strcmp(audio_name,"wavpwbvr.dll")) {
        audio_base=0x30000000u; audio_entry=0x3000D710u; audio_span=0x2D000u; audio_file="WAVPWBVR.DLL";
    } else if (!strcmp(audio_name,"apmp5bvr.dll")) {
        audio_base=0x31000000u; audio_entry=0x31006180u; audio_span=0xEE000u; audio_file="APMP5BVR.DLL";
    }
    char audio_path[4096];
    if (audio_base) {
        const char *root=getenv("DONALD_AUDIO105_ROOT");
        if (!root || !DPC_HOST_ABSOLUTE(root) || snprintf(audio_path,sizeof audio_path,"%s/%s",root,audio_file)>=(int)sizeof audio_path)
            hle_fatal("[105E7] missing audio module root");
        fprintf(stderr,"[105E7] MAP %s expected=%08X\n",audio_file,audio_base);
    }
    if (!found || (audio_base ? recomp_pe_map(audio_path,&img) : recomp_pe_map_any(host,&img)) != 0) {
        if (audio_base) hle_fatal("[105E7] fixed audio mapping failed: %s",audio_file);
        fprintf(stderr, "[module] LoadLibraryA(\"%s\"): not found\n", name);
        hle_set_last_error(ERROR_MOD_NOT_FOUND);
        RET(0, 1);
    }
    char g[600];
    hle_guest_path(host, g, sizeof g);
    if (hle_module_add(g, img.base, img.resource_rva, img.resource_size, 0)<0)
        hle_fatal("[105E7] module table full");
    if (audio_base) {
        if (img.base!=audio_base || img.entry!=audio_entry || img.span!=audio_span)
            hle_fatal("[105E7] unexpected audio image base/entry/span");
        int unresolved=recomp_pe_bind(&img,audio105_resolve);
        fprintf(stderr,"[105E7] BIND %s unresolved=%d\n",audio_file,unresolved);
        if (unresolved) hle_fatal("[105E7] unresolved audio IAT");
        const uint32_t args[3]={img.base,1u,0u};
        fprintf(stderr,"[105E7] DLLMAIN BEGIN %s %08X\n",audio_file,img.entry);
        uint32_t ok=hle_call_guest(img.entry,3,args);
        fprintf(stderr,"[105E7] DLLMAIN END %s result=%u\n",audio_file,ok);
        if (!ok) hle_fatal("[105E7] audio DLL initialization failed: %s",audio_file);
        RET(img.base,1);
    }
    char dn44[64];
    base_of(name, dn44, sizeof dn44);
    if (!strcmp(dn44, "glidx6vf.dll")) {
        if (img.base != 0x10500000u)
            hle_fatal("Donald renderer: DLL unexpectedly mapped at %08X (expected 10500000)", img.base);
        int unresolved44 = recomp_pe_bind(&img, hle_resolve_or_stub);
        /* Step47: _adjust_fdiv is MSVCRT DATA, not a callable import.
           DLL code dereferences its IAT slot, so a synthetic shim VA crashes.
           The main EXE already allocated the shared data at 0x10000010. */
        {
            const uint32_t rva47 = 0x000280E0u;
            uint32_t old47 = MEM32(img.base + rva47);
            uint32_t shim47 = hle_resolve("_adjust_fdiv");
            if (!shim47 || old47 != shim47)
                hle_fatal("Donald GLI _adjust_fdiv unexpected import: IAT RVA=%08X old=%08X shim=%08X", rva47, old47, shim47);
            MEM32(img.base + rva47) = 0x10000010u;
            fprintf(stderr, "[DONALD GLI47] _adjust_fdiv DATA: slot=%08X, %08X -> %08X\n",
                    img.base + rva47, old47, MEM32(img.base + rva47));
        }
        fprintf(stderr, "[DONALD GLI] MAPPED base=%08X entry=%08X; unresolved after permissive bind=%d (some imports may be stubs)\n",
                img.base, img.entry, unresolved44);
        const char *dm = getenv("DONALD_RENDERER_DLLMAIN");
        if (!dm || strcmp(dm, "0")) {
            const uint32_t dll_args[3] = {img.base, 1u, 0u};
            fprintf(stderr, "[DONALD GLI] DllMain PROCESS_ATTACH -> %08X\n", img.entry);
            uint32_t ok = hle_call_guest(img.entry, 3, dll_args);
            fprintf(stderr, "[DONALD GLI] DllMain returned %u\n", ok);
            if (!ok) { hle_set_last_error(1114u /* ERROR_DLL_INIT_FAILED */); RET(0,1); }
        } else {
            fprintf(stderr, "[DONALD GLI] DllMain skipped by DONALD_RENDERER_DLLMAIN=0\n");
        }
    }
    fprintf(stderr, "[module] LoadLibraryA(\"%s\") -> 0x%08X (its code is not run)\n", name, img.base);
    RET(img.base, 1);
}
static void k_FreeLibrary(void) { int i = find_mod(A32(0)); if (i >= 0 && g_mod[i].refs > 1) g_mod[i].refs--; RET(1, 1); }

/* DONALD STEP44: PE GLI export RVA -> mapped guest VA. */
static const struct { const char *name; uint32_t ordinal, rva; } donald_gli_exports[] = {
    {"GLI_DRV_bBeginScene", 1u, 0x00008FF0u},
    {"GLI_DRV_bEndScene", 2u, 0x00009020u},
    {"GLI_DRV_bLockDevice", 3u, 0x0000A8C0u},
    {"GLI_DRV_bPrepareForGliWindowed", 4u, 0x0000AA50u},
    {"GLI_DRV_bUnlockDevice", 5u, 0x0000A9F0u},
    {"GLI_DRV_bWindowedModeIsOptimized", 6u, 0x0000A8A0u},
    {"GLI_DRV_fn_lGetAllDisplayConfig", 7u, 0x00008A40u},
    {"GLI_DRV_fnl_EnumModes", 8u, 0x00008550u},
    {"GLI_DRV_hChangeMode", 9u, 0x0000B700u},
    {"GLI_DRV_lGetDllInfo", 10u, 0x00006920u},
    {"GLI_DRV_lGetSizeOfTexture", 11u, 0x00009970u},
    {"GLI_DRV_lSetCommonData", 12u, 0x00006A60u},
    {"GLI_DRV_lSetCommonFct", 13u, 0x00006CC0u},
    {"GLI_DRV_vActivateGli", 14u, 0x0000AA30u},
    {"GLI_DRV_vAddBlackPolygon", 15u, 0x00008AD0u},
    {"GLI_DRV_vClearDevice", 16u, 0x0000AE70u},
    {"GLI_DRV_vClearZBufferRegion", 17u, 0x0000AED0u},
    {"GLI_DRV_vCloseDriver", 18u, 0x0000AC70u},
    {"GLI_DRV_vComputeFogEffect", 19u, 0x00008DE0u},
    {"GLI_DRV_vDoOpaqueTextureSelection", 20u, 0x00009040u},
    {"GLI_DRV_vDownLoadTextures", 21u, 0x0000A2E0u},
    {"GLI_DRV_vFlipDevice", 22u, 0x0000AC80u},
    {"GLI_DRV_vFlipDeviceWithSyncro", 23u, 0x0000AD40u},
    {"GLI_DRV_vGetStats", 24u, 0x0000AF00u},
    {"GLI_DRV_vNoBlackPolygon", 25u, 0x00008AC0u},
    {"GLI_DRV_vNonOptimizedWindowedMode", 26u, 0x0000A8B0u},
    {"GLI_DRV_vOptimizedWindowedMode", 27u, 0x0000A8B0u},
    {"GLI_DRV_vPrepareForGliFullScreen", 28u, 0x0000A980u},
    {"GLI_DRV_vReadaptDisplay", 29u, 0x0000AA90u},
    {"GLI_DRV_vSendSingleLineToClip", 30u, 0x00002000u},
    {"GLI_DRV_vSendSpriteToClip", 31u, 0x000015E0u},
    {"GLI_DRV_vSendSpriteToClipWithColors", 32u, 0x000019F0u},
    {"GLI_DRV_vSendSpriteToClipWithUV", 33u, 0x00001D00u},
    {"GLI_DRV_vSetClipWindow", 34u, 0x00001020u},
    {"GLI_DRV_vSetZClip", 35u, 0x00001000u},
    {"GLI_DRV_vUnLoadTextures", 36u, 0x0000A830u},
    {"GLI_DRV_vWrite16bBitmapToBackBuffer", 37u, 0x00009820u},
    {"GLI_DRV_xClearViewingList", 38u, 0x00001140u},
    {"GLI_DRV_xInitDriver", 39u, 0x0000AB60u},
    {"GLI_DRV_xSendElementTIToClip_TRIANGLES", 40u, 0x00002260u},
    {"GLI_DRV_xSendListToViewport", 41u, 0x000020A0u},
    {"GLI_DRV_xSendSingleTriangleToClip_TRIANGLES", 42u, 0x00006750u},
};
static uint32_t donald_gli_find_export(uint32_t key, uint32_t base) {
    const char *nm = key >= 65536u ? (const char*)hle_ptr(key) : NULL;
    for (size_t i = 0; i < sizeof donald_gli_exports / sizeof donald_gli_exports[0]; i++) {
        if ((nm && strcmp(nm,donald_gli_exports[i].name)==0) ||
            (!nm && key==donald_gli_exports[i].ordinal))
            return base + donald_gli_exports[i].rva;
    }
    return 0;
}

static void k_GetProcAddress(void) {                     /* (hModule, name or ordinal) */
    int i = find_mod(A32(0));
    uint32_t n = A32(1), va = 0;
    if (i >= 0 && g_mod[i].system) {
        if (n < 0x10000u) {
            char nm[96];
            snprintf(nm, sizeof nm, "%s#%u", g_mod[i].base_name, n);
            va = hle_resolve(nm);
        } else {
            va = hle_resolve((const char *)hle_ptr(n));
        }
    }
    if (i >= 0 && !strcmp(g_mod[i].base_name, "glidx6vf.dll")) {
        va = donald_gli_find_export(n, g_mod[i].base);
        if (va) fprintf(stderr, "[DONALD GLI] GetProcAddress(%s) -> 0x%08X (lifted dispatch)\n",
                        n >= 65536u ? (const char*)hle_ptr(n) : "#ordinal", va);
    }
    if (i>=0 && (i==g_main || g_mod[i].base==0x30000000u || g_mod[i].base==0x31000000u)) {
        va=audio105_export(g_mod[i].base,n);
        fprintf(stderr,"[105E7] EXPORT %s %s -> %08X\n",g_mod[i].base_name,
                n>=65536u ? (const char*)hle_ptr(n) : "#ordinal",va);
    }
    if (!va) {
        fprintf(stderr, "[module] GetProcAddress(%s, %s%s): not answered\n", i >= 0 ? g_mod[i].base_name : "?",
                n < 0x10000u ? "#" : "", n < 0x10000u ? "" : (const char *)hle_ptr(n));
        hle_set_last_error(ERROR_PROC_NOT_FOUND);
    }
    RET(va, 2);
}

/* ---- resources ----
 * The resource directory is a three-level tree (type, name, language) of
 * IMAGE_RESOURCE_DIRECTORY {.., u16 named, u16 ids} + {u32 name, u32 off}
 * entries; an offset with the top bit set is a subdirectory, else an
 * IMAGE_RESOURCE_DATA_ENTRY {rva, size, codepage, 0}. An HRSRC is the data
 * entry's address. */
static int name_matches(uint32_t root, uint32_t entry_name, uint32_t want) {
    if (want < 0x10000u) return !(entry_name & 0x80000000u) && entry_name == want;
    const char *w = (const char *)hle_ptr(want);
    if (w[0] == '#') return !(entry_name & 0x80000000u) && entry_name == (uint32_t)atoi(w + 1);
    if (!(entry_name & 0x80000000u)) return 0;
    uint32_t s = root + (entry_name & 0x7FFFFFFFu);
    uint16_t len = MEM16(s);
    if (strlen(w) != len) return 0;
    for (uint16_t k = 0; k < len; k++) {
        uint16_t c = MEM16(s + 2 + 2u * k);
        if ((c < 128 ? (c | 0x20) : c) != (uint16_t)((uint8_t)w[k] | 0x20)) return 0;
    }
    return 1;
}
/* Find `want` in the directory at dir; 0 for any (the first). Returns the
 * entry's offset word. */
static uint32_t dir_lookup(uint32_t root, uint32_t dir, uint32_t want, int any) {
    uint32_t n = (uint32_t)MEM16(dir + 12) + MEM16(dir + 14);
    for (uint32_t k = 0; k < n; k++) {
        uint32_t e = dir + 16 + 8 * k;
        if (any || name_matches(root, MEM32(e), want)) return MEM32(e + 4);
    }
    return 0xFFFFFFFFu;
}
/* The main image is registered before it is mapped (hle_set_module_path runs
 * first), so its resource directory is filled in lazily here, on the first
 * lookup, from the now-mapped PE's DataDirectory[2]. Without this an EXE's own
 * resources (MFC's strings, dialogs, menus) are invisible and MFC aborts. */
static void ensure_rsrc(int m) {
    if (m < 0 || g_mod[m].rsrc || !g_mod[m].base) return;
    uint32_t base = g_mod[m].base;
    if (MEM16(base) != 0x5A4D) return;                   /* 'MZ' */
    uint32_t nt = base + MEM32(base + 0x3C);
    if (MEM32(nt) != 0x00004550u || MEM16(nt + 24) != 0x10B) return;   /* 'PE\0\0', PE32 */
    uint32_t dd = nt + 24 + 0x70;                        /* optional header + DataDirectory[2] (resource) */
    g_mod[m].rsrc = MEM32(dd), g_mod[m].rsrc_size = MEM32(dd + 4);
}
static uint32_t find_resource(int m, uint32_t name, uint32_t type) {
    ensure_rsrc(m);
    if (m < 0 || !g_mod[m].rsrc) return 0;
    uint32_t root = g_mod[m].base + g_mod[m].rsrc;
    uint32_t t = dir_lookup(root, root, type, 0);
    if (t == 0xFFFFFFFFu || !(t & 0x80000000u)) return 0;
    uint32_t nm = dir_lookup(root, root + (t & 0x7FFFFFFFu), name, 0);
    if (nm == 0xFFFFFFFFu || !(nm & 0x80000000u)) return 0;
    uint32_t lang = dir_lookup(root, root + (nm & 0x7FFFFFFFu), 0, 1);
    if (lang == 0xFFFFFFFFu || (lang & 0x80000000u)) return 0;
    return root + lang;
}

uint32_t hle_find_resource(uint32_t hmod, uint32_t name, uint32_t type) {
    return find_resource(find_mod(hmod), name, type);
}
uint32_t hle_resource_data(uint32_t hmod, uint32_t hrsrc, uint32_t *size) {
    int m = find_mod(hmod);
    if (!hrsrc) return 0;
    if (m < 0) {                                          /* a NULL/odd module: find the owner */
        for (int i = 0; i < g_nmod && m < 0; i++)
            if (g_mod[i].rsrc && hrsrc >= g_mod[i].base + g_mod[i].rsrc && hrsrc < g_mod[i].base + g_mod[i].rsrc + g_mod[i].rsrc_size) m = i;
        if (m < 0) return 0;
    }
    if (size) *size = MEM32(hrsrc + 4);
    return g_mod[m].base + MEM32(hrsrc);
}

/* The last dialog template looked up, so a dialog made from its bytes
 * (CreateDialogIndirectParamA) can still be named by its resource ID. A game
 * may copy the template first (to edit its styles), so this is the last one
 * found, not one at the template's address. */
static uint32_t g_last_dialog_id, g_last_dialog_rsrc;
uint32_t hle_dialog_resource_id(uint32_t tmpl) {
    (void)tmpl;
    return g_last_dialog_rsrc ? g_last_dialog_id : 0;
}
static void k_FindResourceA(void) {                      /* (hModule, name, type) */
    uint32_t r = hle_find_resource(A32(0), A32(1), A32(2));
    if (r && A32(2) == 5 && A32(1) < 0x10000u) g_last_dialog_id = A32(1), g_last_dialog_rsrc = r;
    if (!r) hle_set_last_error(ERROR_RESOURCE_NOT_FOUND);
    RET(r, 3);
}
static void k_LoadResource(void)   { RET(hle_resource_data(A32(0), A32(1), NULL), 2); }
static void k_LockResource(void)   { RET(A32(0), 1); }
static void k_FreeResource(void)   { RET(0, 1); }
static void k_SizeofResource(void) { uint32_t n = 0; hle_resource_data(A32(0), A32(1), &n); RET(n, 2); }

/* LoadStringA(hInstance, id, buf, n): string tables are blocks of 16 counted
 * UTF-16 strings, block id/16 + 1. */
int hle_load_string(uint32_t hmod, uint32_t id, char *buf, int n) {
    uint32_t r = hle_find_resource(hmod, id / 16 + 1, 6);
    uint32_t size = 0, p = r ? hle_resource_data(hmod, r, &size) : 0;
    if (!p || !buf || n <= 0) { if (buf && n > 0) buf[0] = 0; return 0; }
    for (uint32_t k = 0; k < id % 16; k++) p += 2 + 2u * MEM16(p);
    int len = MEM16(p), k = 0;
    for (; k < len && k < n - 1; k++) {
        uint16_t c = MEM16(p + 2 + 2u * (uint32_t)k);
        buf[k] = (char)(c < 256 ? c : '?');
    }
    buf[k] = 0;
    return k;
}
static void k_LoadStringA(void) { RET((uint32_t)hle_load_string(A32(0), A32(1), ASTR(2), (int)A32(3)), 4); }

/* ---- the current directory, as the guest sees it ---- */
static void k_GetCurrentDirectoryA(void) {               /* (size, buf) */
    char cwd[1024], g[1024];
    if (!getcwd(cwd, sizeof cwd)) cwd[0] = 0;
    hle_guest_path(cwd, g, sizeof g);
    uint32_t n = (uint32_t)strlen(g), size = A32(0);
    char *buf = ASTR(1);
    if (!buf || n + 1 > size) RET(n + 1, 2);
    memcpy(buf, g, n + 1);
    RET(n, 2);
}
static void k_SetCurrentDirectoryA(void) {
    char host[1024];
    if (hle_host_path(ASTR(0), host, sizeof host) && chdir(host) == 0) RET(1, 1);
    hle_set_last_error(3u);                               /* ERROR_PATH_NOT_FOUND */
    RET(0, 1);
}

const win32hle_shim win32hle_module[] = {
    { "GetModuleHandleA",     k_GetModuleHandleA },
    { "GetModuleFileNameA",   k_GetModuleFileNameA },
    { "LoadLibraryA",         k_LoadLibraryA },
    { "FreeLibrary",          k_FreeLibrary },
    { "GetProcAddress",       k_GetProcAddress },
    { "FindResourceA",        k_FindResourceA },
    { "LoadResource",         k_LoadResource },
    { "LockResource",         k_LockResource },
    { "FreeResource",         k_FreeResource },
    { "SizeofResource",       k_SizeofResource },
    { "LoadStringA",          k_LoadStringA },
    { "GetCurrentDirectoryA", k_GetCurrentDirectoryA },
    { "SetCurrentDirectoryA", k_SetCurrentDirectoryA },
    { 0, 0 }
};
