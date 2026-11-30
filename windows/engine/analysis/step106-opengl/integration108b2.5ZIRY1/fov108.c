#define RECOMP_GENERATED_CODE
#include "recomp_types.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
/* Based on lukek19/CPAGameFixes, Donald/dllmain.cpp, FOVMidHook.
   Same formula; read actual selected engine mode, not host window size. */
static float fov108(float fov) {
    const char *off=getenv("DONALD_WIDESCREEN");
    if(off && !strcmp(off,"0")) return fov;
    unsigned n=MEM32(0x4A95F0), m=MEM32(0x5B2258);
    if(n==0 || n>23 || m>=n) return fov;
    unsigned w=MEM32(0x5B2264+16*m), h=MEM32(0x5B2268+16*m);
    if(w<320 || w>7680 || h<200 || h>4320) return fov;
    float scale=(float)w/(float)h/(4.0f/3.0f);
    if(fabsf(scale-1.0f)<0.00001f || !isfinite(fov)) return fov;
    float corrected=2.0f*atanf(tanf(fov/2.0f)*scale);
    static unsigned lastw=0,lasth=0;
    if(w!=lastw || h!=lasth){
        fprintf(stderr,"[108B2] FOV mode=%u %ux%u scale=%.6f original=%.6f corrected=%.6f rad\n",m,w,h,scale,fov,corrected);
        lastw=w;lasth=h;
    }
    return corrected;
}
void sub_00423600(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x00423600u);

L_00423600:
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esp = esp - 0xCu; /* 0x00423600: sub esp, 0xc */
    _flag_k = FK_CMP;
    ecx = MEM32(esp + 0x14); /* 0x00423603: mov ecx, dword ptr [esp + 0x14] */
    eax = MEM32(ecx + 0xC); /* 0x00423607: mov eax, dword ptr [ecx + 0xc] */
    MEM32(esp + 0x4) = eax; /* 0x0042360A: mov dword ptr [esp + 4], eax */
    eax = MEM32(ecx + 0x8); /* 0x0042360E: mov eax, dword ptr [ecx + 8] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    edx = 0; /* 0x00423611: xor edx, edx */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x8) = edx; /* 0x00423613: mov dword ptr [esp + 8], edx */
    fp_push_i64((int64_t)MEM64(esp + 0x4)); /* 0x00423617: fild qword ptr [esp + 4] */
    PUSH32(esp, ebx); /* 0x0042361B: push ebx */
    PUSH32(esp, esi); /* 0x0042361C: push esi */
    esi = MEM32(esp + 0x18); /* 0x0042361D: mov esi, dword ptr [esp + 0x18] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x1C) = _v; } /* 0x00423621: fstp dword ptr [esp + 0x1c] */
    MEM32(esp + 0xC) = eax; /* 0x00423625: mov dword ptr [esp + 0xc], eax */
    fp_push(*(float*)&MEM32(esi + 0x8)); /* 0x00423629: fld dword ptr [esi + 8] */
    eax = MEM32(esp + 0x20); /* 0x0042362C: mov eax, dword ptr [esp + 0x20] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x1C); /* 0x00423630: fmul dword ptr [esp + 0x1c] */
    MEM32(esp + 0x10) = edx; /* 0x00423634: mov dword ptr [esp + 0x10], edx */
    PUSH32(esp, edi); /* 0x00423638: push edi */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0xC) = _v; } /* 0x00423639: fstp dword ptr [esp + 0xc] */
    fp_push_i64((int64_t)MEM64(esp + 0x10)); /* 0x0042363D: fild qword ptr [esp + 0x10] */
    edi = MEM32(eax + 0x8); /* 0x00423641: mov edi, dword ptr [eax + 8] */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(0xFFFFFF9Cu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    edi = edi + 0xFFFFFF9Cu; /* 0x00423644: add edi, -0x64 */
    _flag_k = FK_ADD;
    /* cmp edi, 3 */ /* 0x00423647: cmp edi, 3 */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(3);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x1C) = _v; } /* 0x0042364A: fstp dword ptr [esp + 0x1c] */
    fp_push(*(float*)&MEM32(esi + 0xC)); /* 0x0042364E: fld dword ptr [esi + 0xc] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x1C); /* 0x00423651: fmul dword ptr [esp + 0x1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x10) = _v; } /* 0x00423655: fstp dword ptr [esp + 0x10] */
    fp_push(*(float*)&MEM32(esp + 0x20)); /* 0x00423659: fld dword ptr [esp + 0x20] */
    _st[0] *= (double)*(float*)ADDR(0x49F1EC); /* 0x0042365D: fmul dword ptr [0x49f1ec] */
    _st[0] = _st[0] + (double)(int32_t)MEM32(ecx + 0x58); /* 0x00423663: fiadd dword ptr [ecx + 0x58] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x84) = _v; } /* 0x00423666: fstp dword ptr [eax + 0x84] */
    fp_push(*(float*)&MEM32(esp + 0x1C)); /* 0x0042366C: fld dword ptr [esp + 0x1c] */
    _st[0] *= (double)*(float*)ADDR(0x49F1EC); /* 0x00423670: fmul dword ptr [0x49f1ec] */
    _st[0] = _st[0] + (double)(int32_t)MEM32(ecx + 0x5C); /* 0x00423676: fiadd dword ptr [ecx + 0x5c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x88) = _v; } /* 0x00423679: fstp dword ptr [eax + 0x88] */
    if (CMP_A(_flag_a, _flag_b)) goto L_00423B89; /* 0x0042367F: ja 0x423b89 */

L_00423685:
    { uint32_t _jt = MEM32(edi * 4 + 0x423B90); /* 0x00423685: jmp dword ptr [edi*4 + 0x423b90] */
    switch (_jt) {
    case 0x0042368Cu: goto L_0042368C;
    case 0x00423759u: goto L_00423759;
    case 0x00423855u: goto L_00423855;
    case 0x00423A58u: goto L_00423A58;
    default: RECOMP_ITAIL(_jt); return;
    } }

L_0042368C:
    ecx = MEM32(eax + 0x64); /* 0x0042368C: mov ecx, dword ptr [eax + 0x64] */
    fp_push(*(float*)&MEM32(eax + 0x64)); /* 0x0042368F: fld dword ptr [eax + 0x64] */
    MEM32(eax + 0x68) = ecx; /* 0x00423692: mov dword ptr [eax + 0x68], ecx */
    MEM32(eax + 0x74) = edx; /* 0x00423695: mov dword ptr [eax + 0x74], edx */
    fp_push(*(float*)&MEM32(esi + 0x8)); /* 0x00423698: fld dword ptr [esi + 8] */
    _st[0] *= _st[1]; /* 0x0042369B: fmul st(1) */
    _st[0] = (double)*(float*)ADDR(0x49F1F0) / _st[0]; /* 0x0042369D: fdivr dword ptr [0x49f1f0] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x24) = _v; } /* 0x004236A3: fstp dword ptr [esp + 0x24] */
    ecx = MEM32(esp + 0x24); /* 0x004236A7: mov ecx, dword ptr [esp + 0x24] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(0x80000000u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ecx = ecx + 0x80000000u; /* 0x004236AB: add ecx, 0x80000000 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x24) = ecx; /* 0x004236B1: mov dword ptr [esp + 0x24], ecx */
    fp_push(*(float*)&MEM32(esp + 0x24)); /* 0x004236B5: fld dword ptr [esp + 0x24] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x78) = _v; } /* 0x004236B9: fstp dword ptr [eax + 0x78] */
    fp_push(*(float*)&MEM32(esi + 0xC)); /* 0x004236BC: fld dword ptr [esi + 0xc] */
    MEM32(eax + 0xC0) = edx; /* 0x004236BF: mov dword ptr [eax + 0xc0], edx */
    _st[0] *= _st[1]; /* 0x004236C5: fmul st(1) */
    MEM32(eax + 0xD0) = edx; /* 0x004236C7: mov dword ptr [eax + 0xd0], edx */
    MEM32(eax + 0xA0) = edx; /* 0x004236CD: mov dword ptr [eax + 0xa0], edx */
    _st[0] = (double)*(float*)ADDR(0x49F1F0) / _st[0]; /* 0x004236D3: fdivr dword ptr [0x49f1f0] */
    MEM32(eax + 0xB0) = edx; /* 0x004236D9: mov dword ptr [eax + 0xb0], edx */
    MEM32(eax + 0x9C) = edx; /* 0x004236DF: mov dword ptr [eax + 0x9c], edx */
    MEM32(eax + 0xAC) = edx; /* 0x004236E5: mov dword ptr [eax + 0xac], edx */
    MEM32(eax + 0xC8) = edx; /* 0x004236EB: mov dword ptr [eax + 0xc8], edx */
    MEM32(eax + 0xB8) = edx; /* 0x004236F1: mov dword ptr [eax + 0xb8], edx */
    edx = 0xBF800000u; /* 0x004236F7: mov edx, 0xbf800000 */
    MEM32(eax + 0x98) = edx; /* 0x004236FC: mov dword ptr [eax + 0x98], edx */
    MEM32(eax + 0xBC) = edx; /* 0x00423702: mov dword ptr [eax + 0xbc], edx */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0xC) = _v; } /* 0x00423708: fstp dword ptr [esp + 0xc] */
    ecx = MEM32(esp + 0xC); /* 0x0042370C: mov ecx, dword ptr [esp + 0xc] */
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x00423710: fstp st(0) */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(0x80000000u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ecx = ecx + 0x80000000u; /* 0x00423712: add ecx, 0x80000000 */
    _flag_k = FK_ADD;
    MEM32(esp + 0xC) = ecx; /* 0x00423718: mov dword ptr [esp + 0xc], ecx */
    fp_push(*(float*)&MEM32(esp + 0xC)); /* 0x0042371C: fld dword ptr [esp + 0xc] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x7C) = _v; } /* 0x00423720: fstp dword ptr [eax + 0x7c] */
    fp_push(*(float*)&MEM32(esp + 0x24)); /* 0x00423723: fld dword ptr [esp + 0x24] */
    ecx = 0x3F800000u; /* 0x00423727: mov ecx, 0x3f800000 */
    _st[0] = (double)*(float*)ADDR(esp + 0x20) / _st[0]; /* 0x0042372C: fdivr dword ptr [esp + 0x20] */
    MEM32(eax + 0xA8) = ecx; /* 0x00423730: mov dword ptr [eax + 0xa8], ecx */
    MEM32(eax + 0xCC) = ecx; /* 0x00423736: mov dword ptr [eax + 0xcc], ecx */
    _st[0] = -_st[0]; /* 0x0042373C: fchs  */
    _st[0] *= (double)*(float*)ADDR(0x49F1EC); /* 0x0042373E: fmul dword ptr [0x49f1ec] */
    { float _v = (float)_st[0]; *(float*)ADDR(eax + 0xB4) = _v; } /* 0x00423744: fst dword ptr [eax + 0xb4] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xA4) = _v; } /* 0x0042374A: fstp dword ptr [eax + 0xa4] */
    fp_push(*(float*)&MEM32(esp + 0xC)); /* 0x00423750: fld dword ptr [esp + 0xc] */
    goto L_00423836; /* 0x00423754: jmp 0x423836 */

L_00423759:
    fp_push(*(float*)&MEM32(eax + 0x64)); /* 0x00423759: fld dword ptr [eax + 0x64] */
    MEM32(eax + 0x74) = edx; /* 0x0042375C: mov dword ptr [eax + 0x74], edx */
    edi = MEM32(ecx + 0xC); /* 0x0042375F: mov edi, dword ptr [ecx + 0xc] */
    MEM32(esp + 0x10) = edi; /* 0x00423762: mov dword ptr [esp + 0x10], edi */
    MEM32(esp + 0x14) = edx; /* 0x00423766: mov dword ptr [esp + 0x14], edx */
    fp_push_i64((int64_t)MEM64(esp + 0x10)); /* 0x0042376A: fild qword ptr [esp + 0x10] */
    MEM32(esp + 0x14) = edx; /* 0x0042376E: mov dword ptr [esp + 0x14], edx */
    { double _v = fp_pop(); _st[0] *= _v; } /* 0x00423772: fmulp st(1) */
    _st[0] *= (double)*(float*)ADDR(esi + 0x8); /* 0x00423774: fmul dword ptr [esi + 8] */
    _st[0] = (double)*(float*)ADDR(esp + 0x20) / _st[0]; /* 0x00423777: fdivr dword ptr [esp + 0x20] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x24) = _v; } /* 0x0042377B: fstp dword ptr [esp + 0x24] */
    edi = MEM32(esp + 0x24); /* 0x0042377F: mov edi, dword ptr [esp + 0x24] */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(0x80000000u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    edi = edi + 0x80000000u; /* 0x00423783: add edi, 0x80000000 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x24) = edi; /* 0x00423789: mov dword ptr [esp + 0x24], edi */
    fp_push(*(float*)&MEM32(esp + 0x24)); /* 0x0042378D: fld dword ptr [esp + 0x24] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x78) = _v; } /* 0x00423791: fstp dword ptr [eax + 0x78] */
    fp_push(*(float*)&MEM32(eax + 0x68)); /* 0x00423794: fld dword ptr [eax + 0x68] */
    ecx = MEM32(ecx + 0x8); /* 0x00423797: mov ecx, dword ptr [ecx + 8] */
    MEM32(esp + 0x10) = ecx; /* 0x0042379A: mov dword ptr [esp + 0x10], ecx */
    fp_push_i64((int64_t)MEM64(esp + 0x10)); /* 0x0042379E: fild qword ptr [esp + 0x10] */
    { double _v = fp_pop(); _st[0] *= _v; } /* 0x004237A2: fmulp st(1) */
    _st[0] *= (double)*(float*)ADDR(esi + 0xC); /* 0x004237A4: fmul dword ptr [esi + 0xc] */
    MEM32(eax + 0xC0) = edx; /* 0x004237A7: mov dword ptr [eax + 0xc0], edx */
    MEM32(eax + 0xD0) = edx; /* 0x004237AD: mov dword ptr [eax + 0xd0], edx */
    _st[0] = (double)*(float*)ADDR(esp + 0x1C) / _st[0]; /* 0x004237B3: fdivr dword ptr [esp + 0x1c] */
    MEM32(eax + 0xA0) = edx; /* 0x004237B7: mov dword ptr [eax + 0xa0], edx */
    MEM32(eax + 0xB0) = edx; /* 0x004237BD: mov dword ptr [eax + 0xb0], edx */
    MEM32(eax + 0x9C) = edx; /* 0x004237C3: mov dword ptr [eax + 0x9c], edx */
    MEM32(eax + 0xAC) = edx; /* 0x004237C9: mov dword ptr [eax + 0xac], edx */
    MEM32(eax + 0xC8) = edx; /* 0x004237CF: mov dword ptr [eax + 0xc8], edx */
    MEM32(eax + 0xB8) = edx; /* 0x004237D5: mov dword ptr [eax + 0xb8], edx */
    edx = 0xBF800000u; /* 0x004237DB: mov edx, 0xbf800000 */
    MEM32(eax + 0x98) = edx; /* 0x004237E0: mov dword ptr [eax + 0x98], edx */
    MEM32(eax + 0xBC) = edx; /* 0x004237E6: mov dword ptr [eax + 0xbc], edx */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0xC) = _v; } /* 0x004237EC: fstp dword ptr [esp + 0xc] */
    ecx = MEM32(esp + 0xC); /* 0x004237F0: mov ecx, dword ptr [esp + 0xc] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(0x80000000u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ecx = ecx + 0x80000000u; /* 0x004237F4: add ecx, 0x80000000 */
    _flag_k = FK_ADD;
    MEM32(esp + 0xC) = ecx; /* 0x004237FA: mov dword ptr [esp + 0xc], ecx */
    fp_push(*(float*)&MEM32(esp + 0xC)); /* 0x004237FE: fld dword ptr [esp + 0xc] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x7C) = _v; } /* 0x00423802: fstp dword ptr [eax + 0x7c] */
    fp_push(*(float*)&MEM32(esp + 0x24)); /* 0x00423805: fld dword ptr [esp + 0x24] */
    ecx = 0x3F800000u; /* 0x00423809: mov ecx, 0x3f800000 */
    _st[0] = (double)*(float*)ADDR(esp + 0x20) / _st[0]; /* 0x0042380E: fdivr dword ptr [esp + 0x20] */
    MEM32(eax + 0xA8) = ecx; /* 0x00423812: mov dword ptr [eax + 0xa8], ecx */
    MEM32(eax + 0xCC) = ecx; /* 0x00423818: mov dword ptr [eax + 0xcc], ecx */
    _st[0] = -_st[0]; /* 0x0042381E: fchs  */
    _st[0] *= (double)*(float*)ADDR(0x49F1EC); /* 0x00423820: fmul dword ptr [0x49f1ec] */
    { float _v = (float)_st[0]; *(float*)ADDR(eax + 0xB4) = _v; } /* 0x00423826: fst dword ptr [eax + 0xb4] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xA4) = _v; } /* 0x0042382C: fstp dword ptr [eax + 0xa4] */
    fp_push(*(float*)&MEM32(esp + 0xC)); /* 0x00423832: fld dword ptr [esp + 0xc] */

L_00423836:
    _st[0] = (double)*(float*)ADDR(esp + 0x1C) / _st[0]; /* 0x00423836: fdivr dword ptr [esp + 0x1c] */
    _st[0] = -_st[0]; /* 0x0042383A: fchs  */
    _st[0] *= (double)*(float*)ADDR(0x49F1EC); /* 0x0042383C: fmul dword ptr [0x49f1ec] */
    { float _v = (float)_st[0]; *(float*)ADDR(eax + 0xC4) = _v; } /* 0x00423842: fst dword ptr [eax + 0xc4] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xD4) = _v; } /* 0x00423848: fstp dword ptr [eax + 0xd4] */
    edi = POP32_VAL(esp); /* 0x0042384E: pop edi */
    esi = POP32_VAL(esp); /* 0x0042384F: pop esi */
    ebx = POP32_VAL(esp); /* 0x00423850: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00423851: add esp, 0xc */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x00423854: ret  */

L_00423855:
    fp_push(fov108(*(float*)&MEM32(eax + 0x64))); /* 0x00423855: native Hor+ */
    edi = MEM32(ecx + 0xC); /* 0x00423858: mov edi, dword ptr [ecx + 0xc] */
    _st[0] *= (double)*(float*)ADDR(0x49F1EC); /* 0x0042385B: fmul dword ptr [0x49f1ec] */
    MEM32(esp + 0x10) = edi; /* 0x00423861: mov dword ptr [esp + 0x10], edi */
    MEM32(esp + 0x14) = edx; /* 0x00423865: mov dword ptr [esp + 0x14], edx */
    if (fabs(_st[0]) >= 9223372036854775808.0 && !isinf(_st[0])) _fpu_cmp = 0x10400; else { _st[0] = tan(_st[0]); fp_push(1.0); _fpu_cmp = 1; } /* 0x00423869: fptan  */
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x0042386B: fstp st(0) */
    fp_push(*(float*)&MEM32(esi + 0x8)); /* 0x0042386D: fld dword ptr [esi + 8] */
    fp_push_i64((int64_t)MEM64(esp + 0x10)); /* 0x00423870: fild qword ptr [esp + 0x10] */
    MEM32(esp + 0x14) = edx; /* 0x00423874: mov dword ptr [esp + 0x14], edx */
    { double _v = fp_pop(); _st[0] *= _v; } /* 0x00423878: fmulp st(1) */
    _st[0] *= (double)*(float*)ADDR(0x49F1EC); /* 0x0042387A: fmul dword ptr [0x49f1ec] */
    fp_push(*(double*)ADDR(0x49F1F8)); /* 0x00423880: fld qword ptr [0x49f1f8] */
    _st[0] /= _st[2]; /* 0x00423886: fdiv st(2) */
    fp_xch(1); /* 0x00423888: fxch st(1) */
    fp_xch(1); /* 0x0042388A: fxch st(1) */
    { double _v = fp_pop(); _st[0] *= _v; } /* 0x0042388C: fmulp st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x74) = _v; } /* 0x0042388E: fstp dword ptr [eax + 0x74] */
    fp_push(*(float*)&MEM32(esi + 0x8)); /* 0x00423891: fld dword ptr [esi + 8] */
    _st[0] = (double)*(float*)ADDR(0x49F1F0) / _st[0]; /* 0x00423894: fdivr dword ptr [0x49f1f0] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x24) = _v; } /* 0x0042389A: fstp dword ptr [esp + 0x24] */
    esi = MEM32(esp + 0x24); /* 0x0042389E: mov esi, dword ptr [esp + 0x24] */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(0x80000000u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + 0x80000000u; /* 0x004238A2: add esi, 0x80000000 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x24) = esi; /* 0x004238A8: mov dword ptr [esp + 0x24], esi */
    esi = MEM32(ecx + 0xC); /* 0x004238AC: mov esi, dword ptr [ecx + 0xc] */
    MEM32(esp + 0x10) = esi; /* 0x004238AF: mov dword ptr [esp + 0x10], esi */
    fp_push_i64((int64_t)MEM64(esp + 0x10)); /* 0x004238B3: fild qword ptr [esp + 0x10] */
    _st[0] = (double)*(float*)ADDR(esp + 0x20) / _st[0]; /* 0x004238B7: fdivr dword ptr [esp + 0x20] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x24); /* 0x004238BB: fmul dword ptr [esp + 0x24] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x78) = _v; } /* 0x004238BF: fstp dword ptr [eax + 0x78] */
    fp_push(*(float*)&MEM32(eax + 0x68)); /* 0x004238C2: fld dword ptr [eax + 0x68] */
    _st[0] *= (double)*(float*)ADDR(0x49F1EC); /* 0x004238C5: fmul dword ptr [0x49f1ec] */
    if (fabs(_st[0]) >= 9223372036854775808.0 && !isinf(_st[0])) _fpu_cmp = 0x10400; else { _st[0] = tan(_st[0]); fp_push(1.0); _fpu_cmp = 1; } /* 0x004238CB: fptan  */
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x004238CD: fstp st(0) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x24) = _v; } /* 0x004238CF: fstp dword ptr [esp + 0x24] */
    fp_push(*(float*)&MEM32(eax + 0x74)); /* 0x004238D3: fld dword ptr [eax + 0x74] */
    _st[0] += _st[0]; /* 0x004238D6: fadd st(0), st(0) */
    _st[0] *= (double)*(float*)ADDR(esp + 0x24); /* 0x004238D8: fmul dword ptr [esp + 0x24] */
    _st[0] = (double)*(float*)ADDR(esp + 0x1C) / _st[0]; /* 0x004238DC: fdivr dword ptr [esp + 0x1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x20) = _v; } /* 0x004238E0: fstp dword ptr [esp + 0x20] */
    esi = MEM32(esp + 0x20); /* 0x004238E4: mov esi, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(0x80000000u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + 0x80000000u; /* 0x004238E8: add esi, 0x80000000 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = esi; /* 0x004238EE: mov dword ptr [esp + 0x20], esi */
    fp_push(*(float*)&MEM32(esp + 0x20)); /* 0x004238F2: fld dword ptr [esp + 0x20] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x7C) = _v; } /* 0x004238F6: fstp dword ptr [eax + 0x7c] */
    esi = MEM32(ecx + 0xC); /* 0x004238F9: mov esi, dword ptr [ecx + 0xc] */
    edi = MEM32(ecx + 0x44); /* 0x004238FC: mov edi, dword ptr [ecx + 0x44] */
    ebx = MEM32(ecx + 0x58); /* 0x004238FF: mov ebx, dword ptr [ecx + 0x58] */
    if (1u) _cf = (((esi) >> 0) & 1u); /* 0x00423902: shr esi, 1 */
    if (1u) { _flag_a = recomp_flags_pack((esi >> 1u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    esi = esi >> 1u; /* 0x00423902: shr esi, 1 */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ebx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ebx; /* 0x00423904: sub edi, ebx */
    _flag_k = FK_CMP;
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(esi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - esi; /* 0x00423906: sub edi, esi */
    _flag_k = FK_CMP;
    MEM32(esp + 0x20) = edi; /* 0x00423908: mov dword ptr [esp + 0x20], edi */
    fp_push((double)(int32_t)MEM32(esp + 0x20)); /* 0x0042390C: fild dword ptr [esp + 0x20] */
    MEM32(esp + 0x10) = esi; /* 0x00423910: mov dword ptr [esp + 0x10], esi */
    MEM32(esp + 0x14) = edx; /* 0x00423914: mov dword ptr [esp + 0x14], edx */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x20) = _v; } /* 0x00423918: fstp dword ptr [esp + 0x20] */
    MEM32(eax + 0x9C) = edx; /* 0x0042391C: mov dword ptr [eax + 0x9c], edx */
    fp_push_i64((int64_t)MEM64(esp + 0x10)); /* 0x00423922: fild qword ptr [esp + 0x10] */
    MEM32(esp + 0x14) = edx; /* 0x00423926: mov dword ptr [esp + 0x14], edx */
    fp_xch(1); /* 0x0042392A: fxch st(1) */
    { double _v = fp_pop(); _st[0] = _st[0] / _v; } /* 0x0042392C: fdivp st(1) */
    fp_push(_st[0]); /* 0x0042392E: fld st(0) */
    _st[0] *= _st[1]; /* 0x00423930: fmul st(1) */
    fp_push(*(float*)&MEM32(esp + 0x20)); /* 0x00423932: fld dword ptr [esp + 0x20] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x20); /* 0x00423936: fmul dword ptr [esp + 0x20] */
    _st[0] += _st[1]; /* 0x0042393A: fadd st(1) */
    _st[0] = sqrt(_st[0]); /* 0x0042393C: fsqrt  */
    _st[0] = (double)*(float*)ADDR(0x49F1F0) / _st[0]; /* 0x0042393E: fdivr dword ptr [0x49f1f0] */
    fp_push(_st[0]); /* 0x00423944: fld st(0) */
    _st[0] *= _st[3]; /* 0x00423946: fmul st(3) */
    _st[0] = -_st[0]; /* 0x00423948: fchs  */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x98) = _v; } /* 0x0042394A: fstp dword ptr [eax + 0x98] */
    fp_push(*(float*)&MEM32(esp + 0x20)); /* 0x00423950: fld dword ptr [esp + 0x20] */
    _st[0] *= _st[1]; /* 0x00423954: fmul st(1) */
    _st[0] = -_st[0]; /* 0x00423956: fchs  */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xA0) = _v; } /* 0x00423958: fstp dword ptr [eax + 0xa0] */
    esi = MEM32(ecx + 0xC); /* 0x0042395E: mov esi, dword ptr [ecx + 0xc] */
    edi = MEM32(ecx + 0x40); /* 0x00423961: mov edi, dword ptr [ecx + 0x40] */
    ebx = MEM32(ecx + 0x5C); /* 0x00423964: mov ebx, dword ptr [ecx + 0x5c] */
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x00423967: fstp st(0) */
    if (1u) _cf = (((esi) >> 0) & 1u); /* 0x00423969: shr esi, 1 */
    if (1u) { _flag_a = recomp_flags_pack((esi >> 1u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    esi = esi >> 1u; /* 0x00423969: shr esi, 1 */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esi = esi - edi; /* 0x0042396B: sub esi, edi */
    _flag_k = FK_CMP;
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(ebx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + ebx; /* 0x0042396D: add esi, ebx */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = esi; /* 0x0042396F: mov dword ptr [esp + 0x20], esi */
    fp_push((double)(int32_t)MEM32(esp + 0x20)); /* 0x00423973: fild dword ptr [esp + 0x20] */
    MEM32(eax + 0xAC) = edx; /* 0x00423977: mov dword ptr [eax + 0xac], edx */
    { float _v = (float)_st[0]; *(float*)ADDR(esp + 0x20) = _v; } /* 0x0042397D: fst dword ptr [esp + 0x20] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x20); /* 0x00423981: fmul dword ptr [esp + 0x20] */
    { double _v = fp_pop(); _st[0] += _v; } /* 0x00423985: faddp st(1) */
    _st[0] = sqrt(_st[0]); /* 0x00423987: fsqrt  */
    _st[0] = (double)*(float*)ADDR(0x49F1F0) / _st[0]; /* 0x00423989: fdivr dword ptr [0x49f1f0] */
    { float _v = (float)_st[0]; *(float*)ADDR(esp + 0x1C) = _v; } /* 0x0042398F: fst dword ptr [esp + 0x1c] */
    _st[0] *= _st[1]; /* 0x00423993: fmul st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xA8) = _v; } /* 0x00423995: fstp dword ptr [eax + 0xa8] */
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x0042399B: fstp st(0) */
    fp_push(*(float*)&MEM32(esp + 0x20)); /* 0x0042399D: fld dword ptr [esp + 0x20] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x1C); /* 0x004239A1: fmul dword ptr [esp + 0x1c] */
    _st[0] = -_st[0]; /* 0x004239A5: fchs  */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xB0) = _v; } /* 0x004239A7: fstp dword ptr [eax + 0xb0] */
    esi = MEM32(ecx + 0x8); /* 0x004239AD: mov esi, dword ptr [ecx + 8] */
    edi = MEM32(ecx + 0x3C); /* 0x004239B0: mov edi, dword ptr [ecx + 0x3c] */
    ebx = MEM32(ecx + 0x5C); /* 0x004239B3: mov ebx, dword ptr [ecx + 0x5c] */
    if (1u) _cf = (((esi) >> 0) & 1u); /* 0x004239B6: shr esi, 1 */
    if (1u) { _flag_a = recomp_flags_pack((esi >> 1u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    esi = esi >> 1u; /* 0x004239B6: shr esi, 1 */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ebx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ebx; /* 0x004239B8: sub edi, ebx */
    _flag_k = FK_CMP;
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(esi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - esi; /* 0x004239BA: sub edi, esi */
    _flag_k = FK_CMP;
    MEM32(esp + 0x20) = edi; /* 0x004239BC: mov dword ptr [esp + 0x20], edi */
    fp_push((double)(int32_t)MEM32(esp + 0x20)); /* 0x004239C0: fild dword ptr [esp + 0x20] */
    MEM32(esp + 0x10) = esi; /* 0x004239C4: mov dword ptr [esp + 0x10], esi */
    fp_push_i64((int64_t)MEM64(esp + 0x10)); /* 0x004239C8: fild qword ptr [esp + 0x10] */
    MEM32(eax + 0xC8) = edx; /* 0x004239CC: mov dword ptr [eax + 0xc8], edx */
    _st[0] /= (double)*(float*)ADDR(esp + 0x24); /* 0x004239D2: fdiv dword ptr [esp + 0x24] */
    { float _v = (float)_st[0]; *(float*)ADDR(esp + 0x20) = _v; } /* 0x004239D6: fst dword ptr [esp + 0x20] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x20); /* 0x004239DA: fmul dword ptr [esp + 0x20] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x1C) = _v; } /* 0x004239DE: fstp dword ptr [esp + 0x1c] */
    fp_push(_st[0]); /* 0x004239E2: fld st(0) */
    _st[0] *= _st[1]; /* 0x004239E4: fmul st(1) */
    _st[0] += (double)*(float*)ADDR(esp + 0x1C); /* 0x004239E6: fadd dword ptr [esp + 0x1c] */
    _st[0] = sqrt(_st[0]); /* 0x004239EA: fsqrt  */
    _st[0] = (double)*(float*)ADDR(0x49F1F0) / _st[0]; /* 0x004239EC: fdivr dword ptr [0x49f1f0] */
    fp_push(_st[0]); /* 0x004239F2: fld st(0) */
    _st[0] *= (double)*(float*)ADDR(esp + 0x20); /* 0x004239F4: fmul dword ptr [esp + 0x20] */
    _st[0] = -_st[0]; /* 0x004239F8: fchs  */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xCC) = _v; } /* 0x004239FA: fstp dword ptr [eax + 0xcc] */
    fp_xch(1); /* 0x00423A00: fxch st(1) */
    _st[0] *= _st[1]; /* 0x00423A02: fmul st(1) */
    _st[0] = -_st[0]; /* 0x00423A04: fchs  */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xD0) = _v; } /* 0x00423A06: fstp dword ptr [eax + 0xd0] */
    esi = MEM32(ecx + 0x8); /* 0x00423A0C: mov esi, dword ptr [ecx + 8] */
    edi = MEM32(ecx + 0x38); /* 0x00423A0F: mov edi, dword ptr [ecx + 0x38] */
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x00423A12: fstp st(0) */
    if (1u) _cf = (((esi) >> 0) & 1u); /* 0x00423A14: shr esi, 1 */
    if (1u) { _flag_a = recomp_flags_pack((esi >> 1u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    esi = esi >> 1u; /* 0x00423A14: shr esi, 1 */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esi = esi - edi; /* 0x00423A16: sub esi, edi */
    _flag_k = FK_CMP;
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(MEM32(ecx + 0x5C));
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + MEM32(ecx + 0x5C); /* 0x00423A18: add esi, dword ptr [ecx + 0x5c] */
    _flag_k = FK_ADD;
    MEM32(esp + 0x24) = esi; /* 0x00423A1B: mov dword ptr [esp + 0x24], esi */
    fp_push((double)(int32_t)MEM32(esp + 0x24)); /* 0x00423A1F: fild dword ptr [esp + 0x24] */
    MEM32(eax + 0xB8) = edx; /* 0x00423A23: mov dword ptr [eax + 0xb8], edx */
    fp_push(_st[0]); /* 0x00423A29: fld st(0) */
    _st[0] *= _st[1]; /* 0x00423A2B: fmul st(1) */
    _st[0] += (double)*(float*)ADDR(esp + 0x1C); /* 0x00423A2D: fadd dword ptr [esp + 0x1c] */
    _st[0] = sqrt(_st[0]); /* 0x00423A31: fsqrt  */
    _st[0] = (double)*(float*)ADDR(0x49F1F0) / _st[0]; /* 0x00423A33: fdivr dword ptr [0x49f1f0] */
    fp_push(_st[0]); /* 0x00423A39: fld st(0) */
    _st[0] *= (double)*(float*)ADDR(esp + 0x20); /* 0x00423A3B: fmul dword ptr [esp + 0x20] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xBC) = _v; } /* 0x00423A3F: fstp dword ptr [eax + 0xbc] */
    fp_xch(1); /* 0x00423A45: fxch st(1) */
    _st[0] *= _st[1]; /* 0x00423A47: fmul st(1) */
    _st[0] = -_st[0]; /* 0x00423A49: fchs  */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xC0) = _v; } /* 0x00423A4B: fstp dword ptr [eax + 0xc0] */
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x00423A51: fstp st(0) */
    goto L_00423B71; /* 0x00423A53: jmp 0x423b71 */

L_00423A58:
    fp_push(*(float*)&MEM32(eax + 0x64)); /* 0x00423A58: fld dword ptr [eax + 0x64] */
    _st[0] *= (double)*(float*)ADDR(0x49F1EC); /* 0x00423A5B: fmul dword ptr [0x49f1ec] */
    fp_push(_st[0]); /* 0x00423A61: fld st(0) */
    if (fabs(_st[0]) >= 9223372036854775808.0 && !isinf(_st[0])) _fpu_cmp = 0x10400; else { _st[0] = tan(_st[0]); fp_push(1.0); _fpu_cmp = 1; } /* 0x00423A63: fptan  */
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x00423A65: fstp st(0) */
    _st[0] = *(double*)ADDR(0x49F1F8) / _st[0]; /* 0x00423A67: fdivr qword ptr [0x49f1f8] */
    fp_push(*(float*)&MEM32(esp + 0xC)); /* 0x00423A6D: fld dword ptr [esp + 0xc] */
    _st[0] *= (double)*(float*)ADDR(0x49F1EC); /* 0x00423A71: fmul dword ptr [0x49f1ec] */
    { double _v = fp_pop(); _st[0] *= _v; } /* 0x00423A77: fmulp st(1) */
    { float _v = (float)_st[0]; *(float*)ADDR(eax + 0x74) = _v; } /* 0x00423A79: fst dword ptr [eax + 0x74] */
    _st[0] += _st[0]; /* 0x00423A7C: fadd st(0), st(0) */
    _st[0] = (double)*(float*)ADDR(esp + 0x10) / _st[0]; /* 0x00423A7E: fdivr dword ptr [esp + 0x10] */
    fp_push(1.0); /* 0x00423A82: fld1  */
    { double _x = fp_pop(); _st[0] = atan2(_st[0], _x); } /* 0x00423A84: fpatan  */
    _st[0] += _st[0]; /* 0x00423A86: fadd st(0), st(0) */
    { float _v = (float)_st[0]; *(float*)ADDR(esp + 0x1C) = _v; } /* 0x00423A88: fst dword ptr [esp + 0x1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x68) = _v; } /* 0x00423A8C: fstp dword ptr [eax + 0x68] */
    fp_push(*(float*)&MEM32(esi + 0x8)); /* 0x00423A8F: fld dword ptr [esi + 8] */
    _st[0] = (double)*(float*)ADDR(0x49F1F0) / _st[0]; /* 0x00423A92: fdivr dword ptr [0x49f1f0] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x20) = _v; } /* 0x00423A98: fstp dword ptr [esp + 0x20] */
    ecx = MEM32(esp + 0x20); /* 0x00423A9C: mov ecx, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(0x80000000u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ecx = ecx + 0x80000000u; /* 0x00423AA0: add ecx, 0x80000000 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = ecx; /* 0x00423AA6: mov dword ptr [esp + 0x20], ecx */
    fp_push(*(float*)&MEM32(esp + 0x20)); /* 0x00423AAA: fld dword ptr [esp + 0x20] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x78) = _v; } /* 0x00423AAE: fstp dword ptr [eax + 0x78] */
    fp_push(*(float*)&MEM32(esi + 0xC)); /* 0x00423AB1: fld dword ptr [esi + 0xc] */
    MEM32(eax + 0x9C) = edx; /* 0x00423AB4: mov dword ptr [eax + 0x9c], edx */
    _st[0] = (double)*(float*)ADDR(0x49F1F0) / _st[0]; /* 0x00423ABA: fdivr dword ptr [0x49f1f0] */
    MEM32(eax + 0xAC) = edx; /* 0x00423AC0: mov dword ptr [eax + 0xac], edx */
    MEM32(eax + 0xB8) = edx; /* 0x00423AC6: mov dword ptr [eax + 0xb8], edx */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x20) = _v; } /* 0x00423ACC: fstp dword ptr [esp + 0x20] */
    ecx = MEM32(esp + 0x20); /* 0x00423AD0: mov ecx, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(0x80000000u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ecx = ecx + 0x80000000u; /* 0x00423AD4: add ecx, 0x80000000 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = ecx; /* 0x00423ADA: mov dword ptr [esp + 0x20], ecx */
    fp_push(*(float*)&MEM32(esp + 0x20)); /* 0x00423ADE: fld dword ptr [esp + 0x20] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x7C) = _v; } /* 0x00423AE2: fstp dword ptr [eax + 0x7c] */
    fp_push(_st[0]); /* 0x00423AE5: fld st(0) */
    if (fabs(_st[0]) >= 9223372036854775808.0 && !isinf(_st[0])) _fpu_cmp = 0x10400; else { _st[0] = sin(_st[0]); _fpu_cmp = 1; } /* 0x00423AE7: fsin  */
    _st[0] = -_st[0]; /* 0x00423AE9: fchs  */
    { float _v = (float)_st[0]; *(float*)ADDR(eax + 0xA0) = _v; } /* 0x00423AEB: fst dword ptr [eax + 0xa0] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xB0) = _v; } /* 0x00423AF1: fstp dword ptr [eax + 0xb0] */
    if (fabs(_st[0]) >= 9223372036854775808.0 && !isinf(_st[0])) _fpu_cmp = 0x10400; else { _st[0] = cos(_st[0]); _fpu_cmp = 1; } /* 0x00423AF7: fcos  */
    _st[0] = -_st[0]; /* 0x00423AF9: fchs  */
    { float _v = (float)_st[0]; *(float*)ADDR(eax + 0x98) = _v; } /* 0x00423AFB: fst dword ptr [eax + 0x98] */
    _st[0] = -_st[0]; /* 0x00423B01: fchs  */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xA8) = _v; } /* 0x00423B03: fstp dword ptr [eax + 0xa8] */
    fp_push(*(float*)&MEM32(esp + 0x1C)); /* 0x00423B09: fld dword ptr [esp + 0x1c] */
    _st[0] *= (double)*(float*)ADDR(0x49F204); /* 0x00423B0D: fmul dword ptr [0x49f204] */
    fp_push(_st[0]); /* 0x00423B13: fld st(0) */
    if (fabs(_st[0]) >= 9223372036854775808.0 && !isinf(_st[0])) _fpu_cmp = 0x10400; else { _st[0] = sin(_st[0]); _fpu_cmp = 1; } /* 0x00423B15: fsin  */
    _st[0] = -_st[0]; /* 0x00423B17: fchs  */
    { float _v = (float)_st[0]; *(float*)ADDR(esp + 0x1C) = _v; } /* 0x00423B19: fst dword ptr [esp + 0x1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xC0) = _v; } /* 0x00423B1D: fstp dword ptr [eax + 0xc0] */
    if (fabs(_st[0]) >= 9223372036854775808.0 && !isinf(_st[0])) _fpu_cmp = 0x10400; else { _st[0] = cos(_st[0]); _fpu_cmp = 1; } /* 0x00423B23: fcos  */
    { float _v = (float)_st[0]; *(float*)ADDR(eax + 0xBC) = _v; } /* 0x00423B25: fst dword ptr [eax + 0xbc] */
    _st[0] = -_st[0]; /* 0x00423B2B: fchs  */
    fp_push(_st[0]); /* 0x00423B2D: fld st(0) */
    fp_push(*(float*)&MEM32(esp + 0x1C)); /* 0x00423B2F: fld dword ptr [esp + 0x1c] */
    fp_push(_st[1]); /* 0x00423B33: fld st(1) */
    { double _v = fp_pop(); _st[1] *= _v; } /* 0x00423B35: fmulp st(2) */
    fp_push(_st[0]); /* 0x00423B37: fld st(0) */
    _st[0] *= _st[1]; /* 0x00423B39: fmul st(1) */
    MEM32(eax + 0xC8) = edx; /* 0x00423B3B: mov dword ptr [eax + 0xc8], edx */
    { double _v = fp_pop(); _st[1] += _v; } /* 0x00423B41: faddp st(2) */
    fp_xch(1); /* 0x00423B43: fxch st(1) */
    _st[0] = sqrt(_st[0]); /* 0x00423B45: fsqrt  */
    fp_xch(1); /* 0x00423B47: fxch st(1) */
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x00423B49: fstp st(0) */
    _st[0] = (double)*(float*)ADDR(0x49F1F0) / _st[0]; /* 0x00423B4B: fdivr dword ptr [0x49f1f0] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x20) = _v; } /* 0x00423B51: fstp dword ptr [esp + 0x20] */
    fp_push(*(float*)&MEM32(esp + 0x20)); /* 0x00423B55: fld dword ptr [esp + 0x20] */
    _st[0] *= _st[1]; /* 0x00423B59: fmul st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xCC) = _v; } /* 0x00423B5B: fstp dword ptr [eax + 0xcc] */
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x00423B61: fstp st(0) */
    fp_push(*(float*)&MEM32(esp + 0x20)); /* 0x00423B63: fld dword ptr [esp + 0x20] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x1C); /* 0x00423B67: fmul dword ptr [esp + 0x1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xD0) = _v; } /* 0x00423B6B: fstp dword ptr [eax + 0xd0] */

L_00423B71:
    MEM32(eax + 0xC4) = edx; /* 0x00423B71: mov dword ptr [eax + 0xc4], edx */
    MEM32(eax + 0xD4) = edx; /* 0x00423B77: mov dword ptr [eax + 0xd4], edx */
    MEM32(eax + 0xB4) = edx; /* 0x00423B7D: mov dword ptr [eax + 0xb4], edx */
    MEM32(eax + 0xA4) = edx; /* 0x00423B83: mov dword ptr [eax + 0xa4], edx */

L_00423B89:
    edi = POP32_VAL(esp); /* 0x00423B89: pop edi */
    esi = POP32_VAL(esp); /* 0x00423B8A: pop esi */
    ebx = POP32_VAL(esp); /* 0x00423B8B: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00423B8C: add esp, 0xc */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x00423B8F: ret  */

}

void sub_00423855(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x00423855u);

L_00423855:
    fp_push(fov108(*(float*)&MEM32(eax + 0x64))); /* 0x00423855: native Hor+ */
    edi = MEM32(ecx + 0xC); /* 0x00423858: mov edi, dword ptr [ecx + 0xc] */
    _st[0] *= (double)*(float*)ADDR(0x49F1EC); /* 0x0042385B: fmul dword ptr [0x49f1ec] */
    MEM32(esp + 0x10) = edi; /* 0x00423861: mov dword ptr [esp + 0x10], edi */
    MEM32(esp + 0x14) = edx; /* 0x00423865: mov dword ptr [esp + 0x14], edx */
    if (fabs(_st[0]) >= 9223372036854775808.0 && !isinf(_st[0])) _fpu_cmp = 0x10400; else { _st[0] = tan(_st[0]); fp_push(1.0); _fpu_cmp = 1; } /* 0x00423869: fptan  */
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x0042386B: fstp st(0) */
    fp_push(*(float*)&MEM32(esi + 0x8)); /* 0x0042386D: fld dword ptr [esi + 8] */
    fp_push_i64((int64_t)MEM64(esp + 0x10)); /* 0x00423870: fild qword ptr [esp + 0x10] */
    MEM32(esp + 0x14) = edx; /* 0x00423874: mov dword ptr [esp + 0x14], edx */
    { double _v = fp_pop(); _st[0] *= _v; } /* 0x00423878: fmulp st(1) */
    _st[0] *= (double)*(float*)ADDR(0x49F1EC); /* 0x0042387A: fmul dword ptr [0x49f1ec] */
    fp_push(*(double*)ADDR(0x49F1F8)); /* 0x00423880: fld qword ptr [0x49f1f8] */
    _st[0] /= _st[2]; /* 0x00423886: fdiv st(2) */
    fp_xch(1); /* 0x00423888: fxch st(1) */
    fp_xch(1); /* 0x0042388A: fxch st(1) */
    { double _v = fp_pop(); _st[0] *= _v; } /* 0x0042388C: fmulp st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x74) = _v; } /* 0x0042388E: fstp dword ptr [eax + 0x74] */
    fp_push(*(float*)&MEM32(esi + 0x8)); /* 0x00423891: fld dword ptr [esi + 8] */
    _st[0] = (double)*(float*)ADDR(0x49F1F0) / _st[0]; /* 0x00423894: fdivr dword ptr [0x49f1f0] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x24) = _v; } /* 0x0042389A: fstp dword ptr [esp + 0x24] */
    esi = MEM32(esp + 0x24); /* 0x0042389E: mov esi, dword ptr [esp + 0x24] */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(0x80000000u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + 0x80000000u; /* 0x004238A2: add esi, 0x80000000 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x24) = esi; /* 0x004238A8: mov dword ptr [esp + 0x24], esi */
    esi = MEM32(ecx + 0xC); /* 0x004238AC: mov esi, dword ptr [ecx + 0xc] */
    MEM32(esp + 0x10) = esi; /* 0x004238AF: mov dword ptr [esp + 0x10], esi */
    fp_push_i64((int64_t)MEM64(esp + 0x10)); /* 0x004238B3: fild qword ptr [esp + 0x10] */
    _st[0] = (double)*(float*)ADDR(esp + 0x20) / _st[0]; /* 0x004238B7: fdivr dword ptr [esp + 0x20] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x24); /* 0x004238BB: fmul dword ptr [esp + 0x24] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x78) = _v; } /* 0x004238BF: fstp dword ptr [eax + 0x78] */
    fp_push(*(float*)&MEM32(eax + 0x68)); /* 0x004238C2: fld dword ptr [eax + 0x68] */
    _st[0] *= (double)*(float*)ADDR(0x49F1EC); /* 0x004238C5: fmul dword ptr [0x49f1ec] */
    if (fabs(_st[0]) >= 9223372036854775808.0 && !isinf(_st[0])) _fpu_cmp = 0x10400; else { _st[0] = tan(_st[0]); fp_push(1.0); _fpu_cmp = 1; } /* 0x004238CB: fptan  */
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x004238CD: fstp st(0) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x24) = _v; } /* 0x004238CF: fstp dword ptr [esp + 0x24] */
    fp_push(*(float*)&MEM32(eax + 0x74)); /* 0x004238D3: fld dword ptr [eax + 0x74] */
    _st[0] += _st[0]; /* 0x004238D6: fadd st(0), st(0) */
    _st[0] *= (double)*(float*)ADDR(esp + 0x24); /* 0x004238D8: fmul dword ptr [esp + 0x24] */
    _st[0] = (double)*(float*)ADDR(esp + 0x1C) / _st[0]; /* 0x004238DC: fdivr dword ptr [esp + 0x1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x20) = _v; } /* 0x004238E0: fstp dword ptr [esp + 0x20] */
    esi = MEM32(esp + 0x20); /* 0x004238E4: mov esi, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(0x80000000u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + 0x80000000u; /* 0x004238E8: add esi, 0x80000000 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = esi; /* 0x004238EE: mov dword ptr [esp + 0x20], esi */
    fp_push(*(float*)&MEM32(esp + 0x20)); /* 0x004238F2: fld dword ptr [esp + 0x20] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x7C) = _v; } /* 0x004238F6: fstp dword ptr [eax + 0x7c] */
    esi = MEM32(ecx + 0xC); /* 0x004238F9: mov esi, dword ptr [ecx + 0xc] */
    edi = MEM32(ecx + 0x44); /* 0x004238FC: mov edi, dword ptr [ecx + 0x44] */
    ebx = MEM32(ecx + 0x58); /* 0x004238FF: mov ebx, dword ptr [ecx + 0x58] */
    if (1u) _cf = (((esi) >> 0) & 1u); /* 0x00423902: shr esi, 1 */
    if (1u) { _flag_a = recomp_flags_pack((esi >> 1u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    esi = esi >> 1u; /* 0x00423902: shr esi, 1 */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ebx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ebx; /* 0x00423904: sub edi, ebx */
    _flag_k = FK_CMP;
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(esi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - esi; /* 0x00423906: sub edi, esi */
    _flag_k = FK_CMP;
    MEM32(esp + 0x20) = edi; /* 0x00423908: mov dword ptr [esp + 0x20], edi */
    fp_push((double)(int32_t)MEM32(esp + 0x20)); /* 0x0042390C: fild dword ptr [esp + 0x20] */
    MEM32(esp + 0x10) = esi; /* 0x00423910: mov dword ptr [esp + 0x10], esi */
    MEM32(esp + 0x14) = edx; /* 0x00423914: mov dword ptr [esp + 0x14], edx */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x20) = _v; } /* 0x00423918: fstp dword ptr [esp + 0x20] */
    MEM32(eax + 0x9C) = edx; /* 0x0042391C: mov dword ptr [eax + 0x9c], edx */
    fp_push_i64((int64_t)MEM64(esp + 0x10)); /* 0x00423922: fild qword ptr [esp + 0x10] */
    MEM32(esp + 0x14) = edx; /* 0x00423926: mov dword ptr [esp + 0x14], edx */
    fp_xch(1); /* 0x0042392A: fxch st(1) */
    { double _v = fp_pop(); _st[0] = _st[0] / _v; } /* 0x0042392C: fdivp st(1) */
    fp_push(_st[0]); /* 0x0042392E: fld st(0) */
    _st[0] *= _st[1]; /* 0x00423930: fmul st(1) */
    fp_push(*(float*)&MEM32(esp + 0x20)); /* 0x00423932: fld dword ptr [esp + 0x20] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x20); /* 0x00423936: fmul dword ptr [esp + 0x20] */
    _st[0] += _st[1]; /* 0x0042393A: fadd st(1) */
    _st[0] = sqrt(_st[0]); /* 0x0042393C: fsqrt  */
    _st[0] = (double)*(float*)ADDR(0x49F1F0) / _st[0]; /* 0x0042393E: fdivr dword ptr [0x49f1f0] */
    fp_push(_st[0]); /* 0x00423944: fld st(0) */
    _st[0] *= _st[3]; /* 0x00423946: fmul st(3) */
    _st[0] = -_st[0]; /* 0x00423948: fchs  */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x98) = _v; } /* 0x0042394A: fstp dword ptr [eax + 0x98] */
    fp_push(*(float*)&MEM32(esp + 0x20)); /* 0x00423950: fld dword ptr [esp + 0x20] */
    _st[0] *= _st[1]; /* 0x00423954: fmul st(1) */
    _st[0] = -_st[0]; /* 0x00423956: fchs  */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xA0) = _v; } /* 0x00423958: fstp dword ptr [eax + 0xa0] */
    esi = MEM32(ecx + 0xC); /* 0x0042395E: mov esi, dword ptr [ecx + 0xc] */
    edi = MEM32(ecx + 0x40); /* 0x00423961: mov edi, dword ptr [ecx + 0x40] */
    ebx = MEM32(ecx + 0x5C); /* 0x00423964: mov ebx, dword ptr [ecx + 0x5c] */
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x00423967: fstp st(0) */
    if (1u) _cf = (((esi) >> 0) & 1u); /* 0x00423969: shr esi, 1 */
    if (1u) { _flag_a = recomp_flags_pack((esi >> 1u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    esi = esi >> 1u; /* 0x00423969: shr esi, 1 */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esi = esi - edi; /* 0x0042396B: sub esi, edi */
    _flag_k = FK_CMP;
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(ebx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + ebx; /* 0x0042396D: add esi, ebx */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = esi; /* 0x0042396F: mov dword ptr [esp + 0x20], esi */
    fp_push((double)(int32_t)MEM32(esp + 0x20)); /* 0x00423973: fild dword ptr [esp + 0x20] */
    MEM32(eax + 0xAC) = edx; /* 0x00423977: mov dword ptr [eax + 0xac], edx */
    { float _v = (float)_st[0]; *(float*)ADDR(esp + 0x20) = _v; } /* 0x0042397D: fst dword ptr [esp + 0x20] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x20); /* 0x00423981: fmul dword ptr [esp + 0x20] */
    { double _v = fp_pop(); _st[0] += _v; } /* 0x00423985: faddp st(1) */
    _st[0] = sqrt(_st[0]); /* 0x00423987: fsqrt  */
    _st[0] = (double)*(float*)ADDR(0x49F1F0) / _st[0]; /* 0x00423989: fdivr dword ptr [0x49f1f0] */
    { float _v = (float)_st[0]; *(float*)ADDR(esp + 0x1C) = _v; } /* 0x0042398F: fst dword ptr [esp + 0x1c] */
    _st[0] *= _st[1]; /* 0x00423993: fmul st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xA8) = _v; } /* 0x00423995: fstp dword ptr [eax + 0xa8] */
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x0042399B: fstp st(0) */
    fp_push(*(float*)&MEM32(esp + 0x20)); /* 0x0042399D: fld dword ptr [esp + 0x20] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x1C); /* 0x004239A1: fmul dword ptr [esp + 0x1c] */
    _st[0] = -_st[0]; /* 0x004239A5: fchs  */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xB0) = _v; } /* 0x004239A7: fstp dword ptr [eax + 0xb0] */
    esi = MEM32(ecx + 0x8); /* 0x004239AD: mov esi, dword ptr [ecx + 8] */
    edi = MEM32(ecx + 0x3C); /* 0x004239B0: mov edi, dword ptr [ecx + 0x3c] */
    ebx = MEM32(ecx + 0x5C); /* 0x004239B3: mov ebx, dword ptr [ecx + 0x5c] */
    if (1u) _cf = (((esi) >> 0) & 1u); /* 0x004239B6: shr esi, 1 */
    if (1u) { _flag_a = recomp_flags_pack((esi >> 1u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    esi = esi >> 1u; /* 0x004239B6: shr esi, 1 */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ebx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ebx; /* 0x004239B8: sub edi, ebx */
    _flag_k = FK_CMP;
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(esi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - esi; /* 0x004239BA: sub edi, esi */
    _flag_k = FK_CMP;
    MEM32(esp + 0x20) = edi; /* 0x004239BC: mov dword ptr [esp + 0x20], edi */
    fp_push((double)(int32_t)MEM32(esp + 0x20)); /* 0x004239C0: fild dword ptr [esp + 0x20] */
    MEM32(esp + 0x10) = esi; /* 0x004239C4: mov dword ptr [esp + 0x10], esi */
    fp_push_i64((int64_t)MEM64(esp + 0x10)); /* 0x004239C8: fild qword ptr [esp + 0x10] */
    MEM32(eax + 0xC8) = edx; /* 0x004239CC: mov dword ptr [eax + 0xc8], edx */
    _st[0] /= (double)*(float*)ADDR(esp + 0x24); /* 0x004239D2: fdiv dword ptr [esp + 0x24] */
    { float _v = (float)_st[0]; *(float*)ADDR(esp + 0x20) = _v; } /* 0x004239D6: fst dword ptr [esp + 0x20] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x20); /* 0x004239DA: fmul dword ptr [esp + 0x20] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x1C) = _v; } /* 0x004239DE: fstp dword ptr [esp + 0x1c] */
    fp_push(_st[0]); /* 0x004239E2: fld st(0) */
    _st[0] *= _st[1]; /* 0x004239E4: fmul st(1) */
    _st[0] += (double)*(float*)ADDR(esp + 0x1C); /* 0x004239E6: fadd dword ptr [esp + 0x1c] */
    _st[0] = sqrt(_st[0]); /* 0x004239EA: fsqrt  */
    _st[0] = (double)*(float*)ADDR(0x49F1F0) / _st[0]; /* 0x004239EC: fdivr dword ptr [0x49f1f0] */
    fp_push(_st[0]); /* 0x004239F2: fld st(0) */
    _st[0] *= (double)*(float*)ADDR(esp + 0x20); /* 0x004239F4: fmul dword ptr [esp + 0x20] */
    _st[0] = -_st[0]; /* 0x004239F8: fchs  */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xCC) = _v; } /* 0x004239FA: fstp dword ptr [eax + 0xcc] */
    fp_xch(1); /* 0x00423A00: fxch st(1) */
    _st[0] *= _st[1]; /* 0x00423A02: fmul st(1) */
    _st[0] = -_st[0]; /* 0x00423A04: fchs  */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xD0) = _v; } /* 0x00423A06: fstp dword ptr [eax + 0xd0] */
    esi = MEM32(ecx + 0x8); /* 0x00423A0C: mov esi, dword ptr [ecx + 8] */
    edi = MEM32(ecx + 0x38); /* 0x00423A0F: mov edi, dword ptr [ecx + 0x38] */
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x00423A12: fstp st(0) */
    if (1u) _cf = (((esi) >> 0) & 1u); /* 0x00423A14: shr esi, 1 */
    if (1u) { _flag_a = recomp_flags_pack((esi >> 1u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    esi = esi >> 1u; /* 0x00423A14: shr esi, 1 */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esi = esi - edi; /* 0x00423A16: sub esi, edi */
    _flag_k = FK_CMP;
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(MEM32(ecx + 0x5C));
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + MEM32(ecx + 0x5C); /* 0x00423A18: add esi, dword ptr [ecx + 0x5c] */
    _flag_k = FK_ADD;
    MEM32(esp + 0x24) = esi; /* 0x00423A1B: mov dword ptr [esp + 0x24], esi */
    fp_push((double)(int32_t)MEM32(esp + 0x24)); /* 0x00423A1F: fild dword ptr [esp + 0x24] */
    MEM32(eax + 0xB8) = edx; /* 0x00423A23: mov dword ptr [eax + 0xb8], edx */
    fp_push(_st[0]); /* 0x00423A29: fld st(0) */
    _st[0] *= _st[1]; /* 0x00423A2B: fmul st(1) */
    _st[0] += (double)*(float*)ADDR(esp + 0x1C); /* 0x00423A2D: fadd dword ptr [esp + 0x1c] */
    _st[0] = sqrt(_st[0]); /* 0x00423A31: fsqrt  */
    _st[0] = (double)*(float*)ADDR(0x49F1F0) / _st[0]; /* 0x00423A33: fdivr dword ptr [0x49f1f0] */
    fp_push(_st[0]); /* 0x00423A39: fld st(0) */
    _st[0] *= (double)*(float*)ADDR(esp + 0x20); /* 0x00423A3B: fmul dword ptr [esp + 0x20] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xBC) = _v; } /* 0x00423A3F: fstp dword ptr [eax + 0xbc] */
    fp_xch(1); /* 0x00423A45: fxch st(1) */
    _st[0] *= _st[1]; /* 0x00423A47: fmul st(1) */
    _st[0] = -_st[0]; /* 0x00423A49: fchs  */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0xC0) = _v; } /* 0x00423A4B: fstp dword ptr [eax + 0xc0] */
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x00423A51: fstp st(0) */
    goto L_00423B71; /* 0x00423A53: jmp 0x423b71 */

L_00423B71:
    MEM32(eax + 0xC4) = edx; /* 0x00423B71: mov dword ptr [eax + 0xc4], edx */
    MEM32(eax + 0xD4) = edx; /* 0x00423B77: mov dword ptr [eax + 0xd4], edx */
    MEM32(eax + 0xB4) = edx; /* 0x00423B7D: mov dword ptr [eax + 0xb4], edx */
    MEM32(eax + 0xA4) = edx; /* 0x00423B83: mov dword ptr [eax + 0xa4], edx */
    edi = POP32_VAL(esp); /* 0x00423B89: pop edi */
    esi = POP32_VAL(esp); /* 0x00423B8A: pop esi */
    ebx = POP32_VAL(esp); /* 0x00423B8B: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00423B8C: add esp, 0xc */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x00423B8F: ret  */

}
