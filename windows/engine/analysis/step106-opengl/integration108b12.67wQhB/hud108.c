#define RECOMP_GENERATED_CODE
#include "recomp_types.h"
#include "recomp_funcs.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
/* Native adaptation of the HUD formulas in lukek19/CPAGameFixes,
   Donald/dllmain.cpp. Keep all changes in lifted code, not PE .rdata. */
static int hud108_on(const char *name, int def) {
    const char *v=getenv(name); return v ? strcmp(v,"0")!=0 : def;
}
static float hud108_scale(void) {
    if(!hud108_on("DONALD_WIDESCREEN",1) || !hud108_on("DONALD_HUDFIX",1)) return 1.0f;
    unsigned n=MEM32(0x4A95F0), m=MEM32(0x5B2258);
    if(!n || n>23 || m>=n) return 1.0f;
    unsigned w=MEM32(0x5B2264+16*m),h=MEM32(0x5B2268+16*m);
    if(w<320 || w>7680 || h<200 || h>4320) return 1.0f;
    return ((float)w/(float)h)/(4.0f/3.0f);
}
static void hud108_arg(uint32_t address, float center) {
    const char *switch_name = center == 50.0f ? "DONALD_HUDSPRITE" : "DONALD_HUDVERTEX";
    if (!hud108_on(switch_name, 1)) return;
    float scale=hud108_scale();
    if(fabsf(scale-1.0f)<0.00001f) return;
    float old; memcpy(&old,(const void*)ADDR(address),4);
    if(!isfinite(old)) return;
    float val=(old-center)/scale+center;

    if(center==0.5f && hud108_on("DONALD_HUBHIDE",1)) {
        float y;
        memcpy(&y,(const void*)ADDR(address+4u),4);
        if(fabsf(old+0.05f)<0.0001f && fabsf(y+0.05f)<0.0001f) {
            val=-0.25f;
            static _Thread_local int reported;
            if(!reported) {
                reported=1;
                fprintf(stderr,"[108B12] Hidden anchor x=%.6f y=%.6f -> x=%.6f\n",old,y,val);
            }
        }
    }

    memcpy((void*)ADDR(address),&val,4);
    static int once50=0,once05=0; int *once=center==50.0f?&once50:&once05;
    if(!*once){ *once=1; fprintf(stderr,"[108B3] HUD center=%.1f scale=%.6f old=%.6f new=%.6f\n",center,scale,old,val); }
}
static float hud108_width(float original, int optional) {
    if(optional ? !hud108_on("DONALD_TEXTFIX",0) : !hud108_on("DONALD_HUDWIDTH",1)) return original;
    float scale=hud108_scale();
    if(fabsf(scale-1.0f)<0.00001f) return original;
    static int once[2]={0,0};
    if(!once[optional]){once[optional]=1;fprintf(stderr,"[108B3] WIDTH optional=%d scale=%.6f\n",optional,scale);}
    return original/scale;
}
void sub_00423490(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x00423490u);

L_00423490:
    hud108_arg(esp + 0xCu, 0.5f);
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xD4u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esp = esp - 0xD4u; /* 0x00423490: sub esp, 0xd4 */
    _flag_k = FK_CMP;
    eax = MEM32(esp + 0xD8); /* 0x00423496: mov eax, dword ptr [esp + 0xd8] */
    ecx = MEM32(eax + 0xC); /* 0x0042349D: mov ecx, dword ptr [eax + 0xc] */
    MEM32(esp) = ecx; /* 0x004234A0: mov dword ptr [esp], ecx */
    ecx = MEM32(eax + 0x8); /* 0x004234A4: mov ecx, dword ptr [eax + 8] */
    eax = MEM32(eax + 0x68); /* 0x004234A7: mov eax, dword ptr [eax + 0x68] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    edx = 0; /* 0x004234AA: xor edx, edx */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x4) = edx; /* 0x004234AC: mov dword ptr [esp + 4], edx */
    fp_push_i64((int64_t)MEM64(esp)); /* 0x004234B0: fild qword ptr [esp] */
    MEM32(esp) = ecx; /* 0x004234B4: mov dword ptr [esp], ecx */
    MEM32(esp + 0x4) = edx; /* 0x004234B8: mov dword ptr [esp + 4], edx */
    _st[0] *= (double)*(float*)ADDR(esp + 0xE0); /* 0x004234BC: fmul dword ptr [esp + 0xe0] */
    ecx = MEM32(eax); /* 0x004234C3: mov ecx, dword ptr [eax] */
    eax = MEM32(ecx + 0x8); /* 0x004234C5: mov eax, dword ptr [ecx + 8] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFFFFF9Cu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    eax = eax + 0xFFFFFF9Cu; /* 0x004234C8: add eax, -0x64 */
    _flag_k = FK_ADD;
    /* cmp eax, 3 */ /* 0x004234CB: cmp eax, 3 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(3);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x18) = _v; } /* 0x004234CE: fstp dword ptr [esp + 0x18] */
    fp_push_i64((int64_t)MEM64(esp)); /* 0x004234D2: fild qword ptr [esp] */
    _st[0] *= (double)*(float*)ADDR(esp + 0xE4); /* 0x004234D6: fmul dword ptr [esp + 0xe4] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x1C) = _v; } /* 0x004234DD: fstp dword ptr [esp + 0x1c] */
    if (CMP_A(_flag_a, _flag_b)) goto L_004235DA; /* 0x004234E1: ja 0x4235da */

L_004234E7:
    { uint32_t _jt = MEM32(eax * 4 + 0x4235F0); /* 0x004234E7: jmp dword ptr [eax*4 + 0x4235f0] */
    switch (_jt) {
    case 0x004234EEu: goto L_004234EE;
    case 0x004234F6u: goto L_004234F6;
    default: RECOMP_ITAIL(_jt); return;
    } }

L_004234EE:
    fp_push(*(float*)&MEM32(0x49F1DC)); /* 0x004234EE: fld dword ptr [0x49f1dc] */
    goto L_004234F9; /* 0x004234F4: jmp 0x4234f9 */

L_004234F6:
    fp_push(*(float*)&MEM32(ecx + 0x74)); /* 0x004234F6: fld dword ptr [ecx + 0x74] */

L_004234F9:
    fp_push(*(float*)&MEM32(esp + 0xE8)); /* 0x004234F9: fld dword ptr [esp + 0xe8] */
    eax = MEM32(ecx + 0x88); /* 0x00423500: mov eax, dword ptr [ecx + 0x88] */
    _fpu_cmp = FPU_CMP(_st[0], *(double*)ADDR(0x49F1E0)); /* 0x00423506: fcomp qword ptr [0x49f1e0] */
    fp_pop();
    edx = MEM32(ecx + 0x84); /* 0x0042350C: mov edx, dword ptr [ecx + 0x84] */
    MEM32(esp + 0x10) = eax; /* 0x00423512: mov dword ptr [esp + 0x10], eax */
    MEM32(esp + 0xC) = edx; /* 0x00423516: mov dword ptr [esp + 0xc], edx */
    eax = (eax & 0xFFFF0000u) | ((_fpu_cmp >= 0x10000) ? (uint32_t)(_fpu_cmp & 0x4700) : _fpu_cmp == 2 ? 0x4500u : _fpu_cmp < 0 ? 0x0100u : _fpu_cmp == 0 ? 0x4000u : 0x0000u); /* 0x0042351A: fnstsw ax */
    /* test HI8(eax), 0x40u */ /* 0x0042351C: test ah, 0x40 */
    _flag_a = (uint32_t)(HI8(eax)) << 24; _flag_b = (uint32_t)(0x40u) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_NZ(_flag_a, _flag_b)) goto L_0042356B; /* 0x0042351F: jne 0x42356b */

L_00423521:
    fp_push(*(float*)&MEM32(esp + 0x18)); /* 0x00423521: fld dword ptr [esp + 0x18] */
    _st[0] -= (double)*(float*)ADDR(esp + 0xC); /* 0x00423525: fsub dword ptr [esp + 0xc] */
    _st[0] /= (double)*(float*)ADDR(ecx + 0x78); /* 0x00423529: fdiv dword ptr [ecx + 0x78] */
    _st[0] /= (double)*(float*)ADDR(esp + 0xE8); /* 0x0042352C: fdiv dword ptr [esp + 0xe8] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x00423533: fstp dword ptr [esp] */
    fp_push(*(float*)&MEM32(esp + 0x1C)); /* 0x00423537: fld dword ptr [esp + 0x1c] */
    _st[0] -= (double)*(float*)ADDR(esp + 0x10); /* 0x0042353B: fsub dword ptr [esp + 0x10] */
    _st[0] /= (double)*(float*)ADDR(ecx + 0x7C); /* 0x0042353F: fdiv dword ptr [ecx + 0x7c] */
    _st[0] /= (double)*(float*)ADDR(esp + 0xE8); /* 0x00423542: fdiv dword ptr [esp + 0xe8] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x4) = _v; } /* 0x00423549: fstp dword ptr [esp + 4] */
    fp_push(*(float*)&MEM32(esp + 0xE8)); /* 0x0042354D: fld dword ptr [esp + 0xe8] */
    _st[0] -= (double)*(float*)ADDR(0x49F1E8); /* 0x00423554: fsub dword ptr [0x49f1e8] */
    _st[0] /= (double)*(float*)ADDR(esp + 0xE8); /* 0x0042355A: fdiv dword ptr [esp + 0xe8] */
    _st[0] *= _st[1]; /* 0x00423561: fmul st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x8) = _v; } /* 0x00423563: fstp dword ptr [esp + 8] */
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x00423567: fstp st(0) */
    goto L_00423593; /* 0x00423569: jmp 0x423593 */

L_0042356B:
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x0042356B: fstp st(0) */
    fp_push(*(float*)&MEM32(esp + 0x18)); /* 0x0042356D: fld dword ptr [esp + 0x18] */
    _st[0] -= (double)*(float*)ADDR(esp + 0xC); /* 0x00423571: fsub dword ptr [esp + 0xc] */
    _st[0] /= (double)*(float*)ADDR(ecx + 0x78); /* 0x00423575: fdiv dword ptr [ecx + 0x78] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x00423578: fstp dword ptr [esp] */
    fp_push(*(float*)&MEM32(esp + 0x1C)); /* 0x0042357C: fld dword ptr [esp + 0x1c] */
    _st[0] -= (double)*(float*)ADDR(esp + 0x10); /* 0x00423580: fsub dword ptr [esp + 0x10] */
    _st[0] /= (double)*(float*)ADDR(ecx + 0x7C); /* 0x00423584: fdiv dword ptr [ecx + 0x7c] */
    MEM32(esp + 0x8) = 0; /* 0x00423587: mov dword ptr [esp + 8], 0 */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x4) = _v; } /* 0x0042358F: fstp dword ptr [esp + 4] */

L_00423593:
    edx = esp + 0x24; /* 0x00423593: lea edx, [esp + 0x24] */
    PUSH32(esp, edx); /* 0x00423597: push edx */
    PUSH32(esp, ecx); /* 0x00423598: push ecx */
    RECOMP_CALL(sub_00423170); /* 0x00423599: call 0x423170 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x0042359E: add esp, 8 */
    _flag_k = FK_ADD;
    eax = esp + 0x24; /* 0x004235A1: lea eax, [esp + 0x24] */
    PUSH32(esp, eax); /* 0x004235A5: push eax */
    ecx = esp + 0x80; /* 0x004235A6: lea ecx, [esp + 0x80] */
    PUSH32(esp, ecx); /* 0x004235AD: push ecx */
    RECOMP_CALL(sub_00445DA0); /* 0x004235AE: call 0x445da0 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(esp + 0xE4); /* 0x004235B3: mov ecx, dword ptr [esp + 0xe4] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x004235BA: add esp, 8 */
    _flag_k = FK_ADD;
    edx = esp; /* 0x004235BD: lea edx, [esp] */
    PUSH32(esp, edx); /* 0x004235C1: push edx */
    eax = esp + 0x80; /* 0x004235C2: lea eax, [esp + 0x80] */
    PUSH32(esp, eax); /* 0x004235C9: push eax */
    PUSH32(esp, ecx); /* 0x004235CA: push ecx */
    RECOMP_CALL(sub_00445840); /* 0x004235CB: call 0x445840 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004235D0: add esp, 0xc */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xD4u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xD4u; /* 0x004235D3: add esp, 0xd4 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004235D9: ret  */

L_004235DA:
    eax = MEM32(esp + 0xDC); /* 0x004235DA: mov eax, dword ptr [esp + 0xdc] */
    MEM32(eax + 0x8) = edx; /* 0x004235E1: mov dword ptr [eax + 8], edx */
    MEM32(eax + 0x4) = edx; /* 0x004235E4: mov dword ptr [eax + 4], edx */
    MEM32(eax) = edx; /* 0x004235E7: mov dword ptr [eax], edx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xD4u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xD4u; /* 0x004235E9: add esp, 0xd4 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004235EF: ret  */

}

void sub_0042B060(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x0042B060u);

L_0042B060:
    hud108_arg(esp + 0x8u, 50.0f);
    hud108_arg(esp + 0x10u, 50.0f);
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x48u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esp = esp - 0x48u; /* 0x0042B060: sub esp, 0x48 */
    _flag_k = FK_CMP;
    eax = MEM32(esp + 0x4C); /* 0x0042B063: mov eax, dword ptr [esp + 0x4c] */
    ecx = MEM32(eax + 0xC); /* 0x0042B067: mov ecx, dword ptr [eax + 0xc] */
    edx = MEM32(eax + 0x8); /* 0x0042B06A: mov edx, dword ptr [eax + 8] */
    MEM32(esp) = ecx; /* 0x0042B06D: mov dword ptr [esp], ecx */
    MEM32(esp + 0x4) = 0; /* 0x0042B071: mov dword ptr [esp + 4], 0 */
    fp_push_i64((int64_t)MEM64(esp)); /* 0x0042B079: fild qword ptr [esp] */
    MEM32(esp) = edx; /* 0x0042B07D: mov dword ptr [esp], edx */
    MEM32(esp + 0x4) = 0; /* 0x0042B081: mov dword ptr [esp + 4], 0 */
    MEM32(esp + 0x10) = 0x3F800000u; /* 0x0042B089: mov dword ptr [esp + 0x10], 0x3f800000 */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x4C) = _v; } /* 0x0042B091: fstp dword ptr [esp + 0x4c] */
    MEM32(esp + 0x20) = 0x3F800000u; /* 0x0042B095: mov dword ptr [esp + 0x20], 0x3f800000 */
    fp_push(*(float*)&MEM32(esp + 0x50)); /* 0x0042B09D: fld dword ptr [esp + 0x50] */
    MEM32(esp + 0x30) = 0x3F800000u; /* 0x0042B0A1: mov dword ptr [esp + 0x30], 0x3f800000 */
    _st[0] *= (double)*(float*)ADDR(0x49F3B4); /* 0x0042B0A9: fmul dword ptr [0x49f3b4] */
    MEM32(esp + 0x40) = 0x3F800000u; /* 0x0042B0AF: mov dword ptr [esp + 0x40], 0x3f800000 */
    _st[0] *= (double)*(float*)ADDR(esp + 0x4C); /* 0x0042B0B7: fmul dword ptr [esp + 0x4c] */
    fp_push(*(float*)&MEM32(esp + 0x58)); /* 0x0042B0BB: fld dword ptr [esp + 0x58] */
    _st[0] *= (double)*(float*)ADDR(0x49F3B4); /* 0x0042B0BF: fmul dword ptr [0x49f3b4] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x4C); /* 0x0042B0C5: fmul dword ptr [esp + 0x4c] */
    { float _v = (float)_st[0]; *(float*)ADDR(esp + 0x50) = _v; } /* 0x0042B0C9: fst dword ptr [esp + 0x50] */
    fp_push_i64((int64_t)MEM64(esp)); /* 0x0042B0CD: fild qword ptr [esp] */
    ecx = MEM32(esp + 0x50); /* 0x0042B0D1: mov ecx, dword ptr [esp + 0x50] */
    fp_push(*(float*)&MEM32(esp + 0x54)); /* 0x0042B0D5: fld dword ptr [esp + 0x54] */
    MEM32(esp + 0x38) = ecx; /* 0x0042B0D9: mov dword ptr [esp + 0x38], ecx */
    _st[0] *= (double)*(float*)ADDR(0x49F3B4); /* 0x0042B0DD: fmul dword ptr [0x49f3b4] */
    ecx = MEM32(esp + 0x60); /* 0x0042B0E3: mov ecx, dword ptr [esp + 0x60] */
    _st[0] *= _st[1]; /* 0x0042B0E7: fmul st(1) */
    fp_push(*(float*)&MEM32(esp + 0x5C)); /* 0x0042B0E9: fld dword ptr [esp + 0x5c] */
    _st[0] *= (double)*(float*)ADDR(0x49F3B4); /* 0x0042B0ED: fmul dword ptr [0x49f3b4] */
    _st[0] *= _st[2]; /* 0x0042B0F3: fmul st(2) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x4C) = _v; } /* 0x0042B0F5: fstp dword ptr [esp + 0x4c] */
    eax = MEM32(esp + 0x4C); /* 0x0042B0F9: mov eax, dword ptr [esp + 0x4c] */
    fp_xch(2); /* 0x0042B0FD: fxch st(2) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x8) = _v; } /* 0x0042B0FF: fstp dword ptr [esp + 8] */
    MEM32(esp + 0x2C) = eax; /* 0x0042B103: mov dword ptr [esp + 0x2c], eax */
    fp_xch(1); /* 0x0042B107: fxch st(1) */
    edx = eax; /* 0x0042B109: mov edx, eax */
    eax = MEM32(0x5B221C); /* 0x0042B10B: mov eax, dword ptr [0x5b221c] */
    { float _v = (float)_st[0]; *(float*)ADDR(esp + 0xC) = _v; } /* 0x0042B110: fst dword ptr [esp + 0xc] */
    fp_push(_st[2]); /* 0x0042B114: fld st(2) */
    MEM32(esp + 0x3C) = edx; /* 0x0042B116: mov dword ptr [esp + 0x3c], edx */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x18) = _v; } /* 0x0042B11A: fstp dword ptr [esp + 0x18] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x1C) = _v; } /* 0x0042B11E: fstp dword ptr [esp + 0x1c] */
    { _st[0] = _st[0]; g_st_i64[0] = g_st_i64[0]; fp_pop(); } /* 0x0042B122: fstp st(0) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x28) = _v; } /* 0x0042B124: fstp dword ptr [esp + 0x28] */
    MEM32(eax + 0x2D3B8) = ecx; /* 0x0042B128: mov dword ptr [eax + 0x2d3b8], ecx */
    edx = MEM32(0x5B221C); /* 0x0042B12E: mov edx, dword ptr [0x5b221c] */
    ecx = MEM32(edx + 0x2D3B8); /* 0x0042B134: mov ecx, dword ptr [edx + 0x2d3b8] */
    eax = 0xFFFFFBF7u; /* 0x0042B13A: mov eax, 0xfffffbf7 */
    MEM32(ecx) = eax; /* 0x0042B13F: mov dword ptr [ecx], eax */
    edx = MEM32(0x5B221C); /* 0x0042B141: mov edx, dword ptr [0x5b221c] */
    MEM32(edx + 0xC) = eax; /* 0x0042B147: mov dword ptr [edx + 0xc], eax */
    ecx = MEM32(0x5B221C); /* 0x0042B14A: mov ecx, dword ptr [0x5b221c] */
    MEM32(ecx + 0x10) = eax; /* 0x0042B150: mov dword ptr [ecx + 0x10], eax */
    edx = MEM32(0x5B221C); /* 0x0042B153: mov edx, dword ptr [0x5b221c] */
    PUSH32(esp, edx); /* 0x0042B159: push edx */
    RECOMP_CALL(sub_004245F0); /* 0x0042B15A: call 0x4245f0 */
    RECOMP_FLAGS_IN();
    eax = MEM32(0x5B221C); /* 0x0042B15F: mov eax, dword ptr [0x5b221c] */
    MEM32(eax + 0x2D3F8) = 1; /* 0x0042B164: mov dword ptr [eax + 0x2d3f8], 1 */
    SET_LO8(eax, MEM8(0x4A9674)); /* 0x0042B16E: mov al, byte ptr [0x4a9674] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0042B173: add esp, 4 */
    _flag_k = FK_ADD;
    /* test LO8(eax), LO8(eax) */ /* 0x0042B176: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_0042B1B3; /* 0x0042B178: je 0x42b1b3 */

L_0042B17A:
    eax = MEM32(0x5B221C); /* 0x0042B17A: mov eax, dword ptr [0x5b221c] */
    _flag_a = (uint32_t)(MEM32(eax + 0x2D3D4)); _flag_b = (uint32_t)(0xFF000000u);
    MEM32(eax + 0x2D3D4) = MEM32(eax + 0x2D3D4) & 0xFF000000u; /* 0x0042B17F: and dword ptr [eax + 0x2d3d4], 0xff000000 */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = MEM32(0x5B221C); /* 0x0042B189: mov eax, dword ptr [0x5b221c] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    edx = 0; /* 0x0042B18E: xor edx, edx */
    _cf = 0;
    _flag_k = FK_TEST;
    SET_LO8(edx, MEM8(0x5B1669)); /* 0x0042B190: mov dl, byte ptr [0x5b1669] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    ecx = 0; /* 0x0042B196: xor ecx, ecx */
    _cf = 0;
    _flag_k = FK_TEST;
    SET_HI8(ecx, MEM8(0x5B1668)); /* 0x0042B198: mov ch, byte ptr [0x5b1668] */
    _flag_a = (uint32_t)((ecx | edx)); _flag_b = (uint32_t)((ecx | edx));
    ecx = ecx | edx; /* 0x0042B19E: or ecx, edx */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    edx = 0; /* 0x0042B1A0: xor edx, edx */
    _cf = 0;
    _flag_k = FK_TEST;
    SET_LO8(edx, MEM8(0x5B166A)); /* 0x0042B1A2: mov dl, byte ptr [0x5b166a] */
    if (8u) _cf = (((ecx) >> 24) & 1u); /* 0x0042B1A8: shl ecx, 8 */
    if (8u) { _flag_a = recomp_flags_pack((ecx << 8u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx << 8u; /* 0x0042B1A8: shl ecx, 8 */
    _flag_a = (uint32_t)((ecx | edx)); _flag_b = (uint32_t)((ecx | edx));
    ecx = ecx | edx; /* 0x0042B1AB: or ecx, edx */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)((MEM32(eax + 0x2D3D4) | ecx)); _flag_b = (uint32_t)((MEM32(eax + 0x2D3D4) | ecx));
    MEM32(eax + 0x2D3D4) = MEM32(eax + 0x2D3D4) | ecx; /* 0x0042B1AD: or dword ptr [eax + 0x2d3d4], ecx */
    _cf = 0;
    _flag_k = FK_TEST;

L_0042B1B3:
    eax = MEM32(0x5B221C); /* 0x0042B1B3: mov eax, dword ptr [0x5b221c] */
    ecx = MEM32(0x4A2A1C); /* 0x0042B1B8: mov ecx, dword ptr [0x4a2a1c] */
    PUSH32(esp, eax); /* 0x0042B1BE: push eax */
    PUSH32(esp, ecx); /* 0x0042B1BF: push ecx */
    edx = esp + 0x10; /* 0x0042B1C0: lea edx, [esp + 0x10] */
    PUSH32(esp, edx); /* 0x0042B1C4: push edx */
    RECOMP_ICALL(MEM32(0x5B2470)); /* 0x0042B1C5: call dword ptr [0x5b2470] */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0042B1CB: add esp, 0xc */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x48u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x48u; /* 0x0042B1CE: add esp, 0x48 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x0042B1D1: ret  */

}

void sub_00474720(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x00474720u);

L_00474720:
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x28u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esp = esp - 0x28u; /* 0x00474720: sub esp, 0x28 */
    _flag_k = FK_CMP;
    eax = esp + 0x30; /* 0x00474723: lea eax, [esp + 0x30] */
    PUSH32(esp, ebx); /* 0x00474727: push ebx */
    ebx = MEM32(esp + 0x34); /* 0x00474728: mov ebx, dword ptr [esp + 0x34] */
    PUSH32(esp, ebp); /* 0x0047472C: push ebp */
    PUSH32(esp, esi); /* 0x0047472D: push esi */
    esi = MEM32(esp + 0x38); /* 0x0047472E: mov esi, dword ptr [esp + 0x38] */
    PUSH32(esp, edi); /* 0x00474732: push edi */
    edi = MEM32(ebx + (-0x8)); /* 0x00474733: mov edi, dword ptr [ebx - 8] */
    PUSH32(esp, eax); /* 0x00474736: push eax */
    PUSH32(esp, esi); /* 0x00474737: push esi */
    PUSH32(esp, edi); /* 0x00474738: push edi */
    RECOMP_CALL(sub_00486010); /* 0x00474739: call 0x486010 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0047473E: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, eax); /* 0x00474741: push eax */
    RECOMP_CALL(sub_00485F40); /* 0x00474742: call 0x485f40 */
    RECOMP_FLAGS_IN();
    eax = edi + (-0x19A); /* 0x00474747: lea eax, [edi - 0x19a] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0047474D: add esp, 0xc */
    _flag_k = FK_ADD;
    /* cmp eax, 4 */ /* 0x00474750: cmp eax, 4 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_A(_flag_a, _flag_b)) goto L_004749A6; /* 0x00474753: ja 0x4749a6 */

L_00474759:
    { uint32_t _jt = MEM32(eax * 4 + 0x4749BC); /* 0x00474759: jmp dword ptr [eax*4 + 0x4749bc] */
    switch (_jt) {
    case 0x00474760u: goto L_00474760;
    case 0x004747BCu: goto L_004747BC;
    case 0x004748CBu: goto L_004748CB;
    case 0x0047497Eu: goto L_0047497E;
    case 0x004749A6u: goto L_004749A6;
    default: RECOMP_ITAIL(_jt); return;
    } }

L_00474760:
    ecx = MEM32(esp + 0x40); /* 0x00474760: mov ecx, dword ptr [esp + 0x40] */
    PUSH32(esp, ecx); /* 0x00474764: push ecx */
    RECOMP_CALL(sub_0045CD80); /* 0x00474765: call 0x45cd80 */
    RECOMP_FLAGS_IN();
    eax = MEM32(0x5AE498); /* 0x0047476A: mov eax, dword ptr [0x5ae498] */
    edx = MEM32(esp + 0x44); /* 0x0047476F: mov edx, dword ptr [esp + 0x44] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00474773: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = MEM32(eax + 0x4); /* 0x00474776: mov ecx, dword ptr [eax + 4] */
    esi = MEM32(edx + 0x4); /* 0x00474779: mov esi, dword ptr [edx + 4] */
    edx = MEM32(ecx + 0x20); /* 0x0047477C: mov edx, dword ptr [ecx + 0x20] */
    PUSH32(esp, edx); /* 0x0047477F: push edx */
    RECOMP_CALL(sub_004457C0); /* 0x00474780: call 0x4457c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00474785: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, eax); /* 0x00474788: push eax */
    eax = MEM32(esi + 0x20); /* 0x00474789: mov eax, dword ptr [esi + 0x20] */
    PUSH32(esp, eax); /* 0x0047478C: push eax */
    RECOMP_CALL(sub_0044CD70); /* 0x0047478D: call 0x44cd70 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x48); /* 0x00474792: mov eax, dword ptr [esp + 0x48] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00474796: add esp, 8 */
    _flag_k = FK_ADD;
    ecx = MEM32(eax + 0x4); /* 0x00474799: mov ecx, dword ptr [eax + 4] */
    PUSH32(esp, eax); /* 0x0047479C: push eax */
    edx = MEM32(ecx + 0x20); /* 0x0047479D: mov edx, dword ptr [ecx + 0x20] */
    PUSH32(esp, edx); /* 0x004747A0: push edx */
    RECOMP_CALL(sub_004457C0); /* 0x004747A1: call 0x4457c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004747A6: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, eax); /* 0x004747A9: push eax */
    RECOMP_CALL(sub_00413280); /* 0x004747AA: call 0x413280 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x004747AF: add esp, 8 */
    _flag_k = FK_ADD;
    eax = ebx; /* 0x004747B2: mov eax, ebx */
    edi = POP32_VAL(esp); /* 0x004747B4: pop edi */
    esi = POP32_VAL(esp); /* 0x004747B5: pop esi */
    ebp = POP32_VAL(esp); /* 0x004747B6: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004747B7: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x28u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x28u; /* 0x004747B8: add esp, 0x28 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004747BB: ret  */

L_004747BC:
    eax = MEM32(esp + 0x40); /* 0x004747BC: mov eax, dword ptr [esp + 0x40] */
    PUSH32(esp, eax); /* 0x004747C0: push eax */
    ecx = MEM32(eax + 0x4); /* 0x004747C1: mov ecx, dword ptr [eax + 4] */
    ebp = MEM32(ecx + 0x8); /* 0x004747C4: mov ebp, dword ptr [ecx + 8] */
    RECOMP_CALL(sub_0045CD40); /* 0x004747C7: call 0x45cd40 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x44); /* 0x004747CC: mov edx, dword ptr [esp + 0x44] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004747D0: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, edx); /* 0x004747D3: push edx */
    RECOMP_CALL(sub_00413350); /* 0x004747D4: call 0x413350 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x44); /* 0x004747D9: mov eax, dword ptr [esp + 0x44] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004747DD: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x28; /* 0x004747E0: lea ecx, [esp + 0x28] */
    edi = MEM32(eax + 0x24); /* 0x004747E4: mov edi, dword ptr [eax + 0x24] */
    PUSH32(esp, ecx); /* 0x004747E7: push ecx */
    PUSH32(esp, ebx); /* 0x004747E8: push ebx */
    PUSH32(esp, esi); /* 0x004747E9: push esi */
    RECOMP_CALL(sub_00484520); /* 0x004747EA: call 0x484520 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x34); /* 0x004747EF: mov edx, dword ptr [esp + 0x34] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004747F3: add esp, 0xc */
    _flag_k = FK_ADD;
    ecx = esp + 0x28; /* 0x004747F6: lea ecx, [esp + 0x28] */
    MEM32(esp + 0x10) = edx; /* 0x004747FA: mov dword ptr [esp + 0x10], edx */
    PUSH32(esp, ecx); /* 0x004747FE: push ecx */
    PUSH32(esp, eax); /* 0x004747FF: push eax */
    PUSH32(esp, esi); /* 0x00474800: push esi */
    RECOMP_CALL(sub_00484520); /* 0x00474801: call 0x484520 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x34); /* 0x00474806: mov edx, dword ptr [esp + 0x34] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0047480A: add esp, 0xc */
    _flag_k = FK_ADD;
    ecx = esp + 0x28; /* 0x0047480D: lea ecx, [esp + 0x28] */
    MEM32(esp + 0x3C) = edx; /* 0x00474811: mov dword ptr [esp + 0x3c], edx */
    PUSH32(esp, ecx); /* 0x00474815: push ecx */
    PUSH32(esp, eax); /* 0x00474816: push eax */
    PUSH32(esp, esi); /* 0x00474817: push esi */
    RECOMP_CALL(sub_00484520); /* 0x00474818: call 0x484520 */
    RECOMP_FLAGS_IN();
    fp_push((double)(int32_t)MEM32(esp + 0x34)); /* 0x0047481D: fild dword ptr [esp + 0x34] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00474821: add esp, 0xc */
    _flag_k = FK_ADD;
    edx = esp + 0x1C; /* 0x00474824: lea edx, [esp + 0x1c] */
    esi = eax; /* 0x00474828: mov esi, eax */
    _st[0] *= (double)*(float*)ADDR(0x49FA1C); /* 0x0047482A: fmul dword ptr [0x49fa1c] */
    PUSH32(esp, ecx); /* 0x00474830: push ecx */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x00474831: fstp dword ptr [esp] */
    fp_push((double)(int32_t)MEM32(esp + 0x40)); /* 0x00474834: fild dword ptr [esp + 0x40] */
    PUSH32(esp, ecx); /* 0x00474838: push ecx */
    _st[0] *= (double)*(float*)ADDR(0x49FA1C); /* 0x00474839: fmul dword ptr [0x49fa1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x0047483F: fstp dword ptr [esp] */
    fp_push((double)(int32_t)MEM32(esp + 0x18)); /* 0x00474842: fild dword ptr [esp + 0x18] */
    PUSH32(esp, ecx); /* 0x00474846: push ecx */
    _st[0] *= (double)*(float*)ADDR(0x49FA1C); /* 0x00474847: fmul dword ptr [0x49fa1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x0047484D: fstp dword ptr [esp] */
    PUSH32(esp, edx); /* 0x00474850: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x00474851: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x00474856: call 0x423490 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x0047485B: add esp, 0x14 */
    _flag_k = FK_ADD;
    eax = esp + 0x1C; /* 0x0047485E: lea eax, [esp + 0x1c] */
    PUSH32(esp, eax); /* 0x00474862: push eax */
    PUSH32(esp, edi); /* 0x00474863: push edi */
    RECOMP_CALL(sub_004475D0); /* 0x00474864: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    MEM32(edi) = 4; /* 0x00474869: mov dword ptr [edi], 4 */
    ecx = MEM32(0x5AE400); /* 0x0047486F: mov ecx, dword ptr [0x5ae400] */
    MEM32(esp + 0x18) = ecx; /* 0x00474875: mov dword ptr [esp + 0x18], ecx */
    MEM32(esp + 0x1C) = 0; /* 0x00474879: mov dword ptr [esp + 0x1c], 0 */
    fp_push_i64((int64_t)MEM64(esp + 0x18)); /* 0x00474881: fild qword ptr [esp + 0x18] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00474885: add esp, 8 */
    _flag_k = FK_ADD;
    /* test ebp, ebp */ /* 0x00474888: test ebp, ebp */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(ebp);
    _cf = 0;
    _flag_k = FK_TEST;
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA20), 0); /* 0x0047488A: fmul dword ptr [0x49fa20] */
    { float _v = (float)_st[0]; *(float*)ADDR(edi + 0x34) = _v; } /* 0x00474890: fst dword ptr [edi + 0x34] */
    { float _v = (float)fp_pop(); *(float*)ADDR(edi + 0x54) = _v; } /* 0x00474893: fstp dword ptr [edi + 0x54] */
    if (TEST_Z(_flag_a, _flag_b)) goto L_004748B4; /* 0x00474896: je 0x4748b4 */

L_00474898:
    PUSH32(esp, ebp); /* 0x00474898: push ebp */
    RECOMP_CALL(sub_004457C0); /* 0x00474899: call 0x4457c0 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(esp + 0x44); /* 0x0047489E: mov ecx, dword ptr [esp + 0x44] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004748A2: add esp, 4 */
    _flag_k = FK_ADD;
    edx = esp + 0x1C; /* 0x004748A5: lea edx, [esp + 0x1c] */
    PUSH32(esp, edx); /* 0x004748A9: push edx */
    PUSH32(esp, ecx); /* 0x004748AA: push ecx */
    PUSH32(esp, eax); /* 0x004748AB: push eax */
    RECOMP_CALL(sub_00433D90); /* 0x004748AC: call 0x433d90 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004748B1: add esp, 0xc */
    _flag_k = FK_ADD;

L_004748B4:
    edx = MEM32(esp + 0x40); /* 0x004748B4: mov edx, dword ptr [esp + 0x40] */
    PUSH32(esp, edx); /* 0x004748B8: push edx */
    RECOMP_CALL(sub_0045D3C0); /* 0x004748B9: call 0x45d3c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004748BE: add esp, 4 */
    _flag_k = FK_ADD;
    eax = esi; /* 0x004748C1: mov eax, esi */
    edi = POP32_VAL(esp); /* 0x004748C3: pop edi */
    esi = POP32_VAL(esp); /* 0x004748C4: pop esi */
    ebp = POP32_VAL(esp); /* 0x004748C5: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004748C6: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x28u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x28u; /* 0x004748C7: add esp, 0x28 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004748CA: ret  */

L_004748CB:
    eax = MEM32(esp + 0x40); /* 0x004748CB: mov eax, dword ptr [esp + 0x40] */
    PUSH32(esp, eax); /* 0x004748CF: push eax */
    ecx = MEM32(eax + 0x4); /* 0x004748D0: mov ecx, dword ptr [eax + 4] */
    edi = MEM32(ecx + 0x8); /* 0x004748D3: mov edi, dword ptr [ecx + 8] */
    RECOMP_CALL(sub_0045CD40); /* 0x004748D6: call 0x45cd40 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x44); /* 0x004748DB: mov edx, dword ptr [esp + 0x44] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004748DF: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, edx); /* 0x004748E2: push edx */
    RECOMP_CALL(sub_00413350); /* 0x004748E3: call 0x413350 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x44); /* 0x004748E8: mov eax, dword ptr [esp + 0x44] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004748EC: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x28; /* 0x004748EF: lea ecx, [esp + 0x28] */
    ebp = MEM32(eax + 0x24); /* 0x004748F3: mov ebp, dword ptr [eax + 0x24] */
    PUSH32(esp, ecx); /* 0x004748F6: push ecx */
    PUSH32(esp, ebx); /* 0x004748F7: push ebx */
    PUSH32(esp, esi); /* 0x004748F8: push esi */
    RECOMP_CALL(sub_00484520); /* 0x004748F9: call 0x484520 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x34); /* 0x004748FE: mov edx, dword ptr [esp + 0x34] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00474902: add esp, 0xc */
    _flag_k = FK_ADD;
    ecx = esp + 0x28; /* 0x00474905: lea ecx, [esp + 0x28] */
    MEM32(esp + 0x10) = edx; /* 0x00474909: mov dword ptr [esp + 0x10], edx */
    PUSH32(esp, ecx); /* 0x0047490D: push ecx */
    PUSH32(esp, eax); /* 0x0047490E: push eax */
    PUSH32(esp, esi); /* 0x0047490F: push esi */
    RECOMP_CALL(sub_00484520); /* 0x00474910: call 0x484520 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x34); /* 0x00474915: mov edx, dword ptr [esp + 0x34] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00474919: add esp, 0xc */
    _flag_k = FK_ADD;
    ecx = esp + 0x28; /* 0x0047491C: lea ecx, [esp + 0x28] */
    MEM32(esp + 0x14) = edx; /* 0x00474920: mov dword ptr [esp + 0x14], edx */
    PUSH32(esp, ecx); /* 0x00474924: push ecx */
    PUSH32(esp, eax); /* 0x00474925: push eax */
    PUSH32(esp, esi); /* 0x00474926: push esi */
    RECOMP_CALL(sub_00484520); /* 0x00474927: call 0x484520 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x34); /* 0x0047492C: mov edx, dword ptr [esp + 0x34] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00474930: add esp, 0xc */
    _flag_k = FK_ADD;
    esi = eax; /* 0x00474933: mov esi, eax */
    eax = esp + 0x10; /* 0x00474935: lea eax, [esp + 0x10] */
    PUSH32(esp, eax); /* 0x00474939: push eax */
    PUSH32(esp, ebp); /* 0x0047493A: push ebp */
    MEM32(esp + 0x20) = edx; /* 0x0047493B: mov dword ptr [esp + 0x20], edx */
    RECOMP_CALL(sub_004475D0); /* 0x0047493F: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00474944: add esp, 8 */
    _flag_k = FK_ADD;
    /* test edi, edi */ /* 0x00474947: test edi, edi */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(edi);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00474967; /* 0x00474949: je 0x474967 */

L_0047494B:
    PUSH32(esp, edi); /* 0x0047494B: push edi */
    RECOMP_CALL(sub_004457C0); /* 0x0047494C: call 0x4457c0 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x44); /* 0x00474951: mov edx, dword ptr [esp + 0x44] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00474955: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x10; /* 0x00474958: lea ecx, [esp + 0x10] */
    PUSH32(esp, ecx); /* 0x0047495C: push ecx */
    PUSH32(esp, edx); /* 0x0047495D: push edx */
    PUSH32(esp, eax); /* 0x0047495E: push eax */
    RECOMP_CALL(sub_00433D90); /* 0x0047495F: call 0x433d90 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00474964: add esp, 0xc */
    _flag_k = FK_ADD;

L_00474967:
    eax = MEM32(esp + 0x40); /* 0x00474967: mov eax, dword ptr [esp + 0x40] */
    PUSH32(esp, eax); /* 0x0047496B: push eax */
    RECOMP_CALL(sub_0045D3C0); /* 0x0047496C: call 0x45d3c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00474971: add esp, 4 */
    _flag_k = FK_ADD;
    eax = esi; /* 0x00474974: mov eax, esi */
    edi = POP32_VAL(esp); /* 0x00474976: pop edi */
    esi = POP32_VAL(esp); /* 0x00474977: pop esi */
    ebp = POP32_VAL(esp); /* 0x00474978: pop ebp */
    ebx = POP32_VAL(esp); /* 0x00474979: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x28u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x28u; /* 0x0047497A: add esp, 0x28 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x0047497D: ret  */

L_0047497E:
    ecx = esp + 0x28; /* 0x0047497E: lea ecx, [esp + 0x28] */
    PUSH32(esp, ecx); /* 0x00474982: push ecx */
    PUSH32(esp, ebx); /* 0x00474983: push ebx */
    PUSH32(esp, esi); /* 0x00474984: push esi */
    RECOMP_CALL(sub_00484520); /* 0x00474985: call 0x484520 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x34); /* 0x0047498A: mov edx, dword ptr [esp + 0x34] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0047498E: add esp, 0xc */
    _flag_k = FK_ADD;
    esi = eax; /* 0x00474991: mov esi, eax */
    PUSH32(esp, edx); /* 0x00474993: push edx */
    RECOMP_CALL(sub_0045CDF0); /* 0x00474994: call 0x45cdf0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00474999: add esp, 4 */
    _flag_k = FK_ADD;
    eax = esi; /* 0x0047499C: mov eax, esi */
    edi = POP32_VAL(esp); /* 0x0047499E: pop edi */
    esi = POP32_VAL(esp); /* 0x0047499F: pop esi */
    ebp = POP32_VAL(esp); /* 0x004749A0: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004749A1: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x28u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x28u; /* 0x004749A2: add esp, 0x28 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004749A5: ret  */

L_004749A6:
    PUSH32(esp, 0); /* 0x004749A6: push 0 */
    PUSH32(esp, 0x27u); /* 0x004749A8: push 0x27 */
    RECOMP_CALL(sub_00484940); /* 0x004749AA: call 0x484940 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x004749AF: add esp, 8 */
    _flag_k = FK_ADD;
    eax = ebx; /* 0x004749B2: mov eax, ebx */
    edi = POP32_VAL(esp); /* 0x004749B4: pop edi */
    esi = POP32_VAL(esp); /* 0x004749B5: pop esi */
    ebp = POP32_VAL(esp); /* 0x004749B6: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004749B7: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x28u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x28u; /* 0x004749B8: add esp, 0x28 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004749BB: ret  */

}

void sub_004747BC(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x004747BCu);

L_004747BC:
    eax = MEM32(esp + 0x40); /* 0x004747BC: mov eax, dword ptr [esp + 0x40] */
    PUSH32(esp, eax); /* 0x004747C0: push eax */
    ecx = MEM32(eax + 0x4); /* 0x004747C1: mov ecx, dword ptr [eax + 4] */
    ebp = MEM32(ecx + 0x8); /* 0x004747C4: mov ebp, dword ptr [ecx + 8] */
    RECOMP_CALL(sub_0045CD40); /* 0x004747C7: call 0x45cd40 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x44); /* 0x004747CC: mov edx, dword ptr [esp + 0x44] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004747D0: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, edx); /* 0x004747D3: push edx */
    RECOMP_CALL(sub_00413350); /* 0x004747D4: call 0x413350 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x44); /* 0x004747D9: mov eax, dword ptr [esp + 0x44] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004747DD: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x28; /* 0x004747E0: lea ecx, [esp + 0x28] */
    edi = MEM32(eax + 0x24); /* 0x004747E4: mov edi, dword ptr [eax + 0x24] */
    PUSH32(esp, ecx); /* 0x004747E7: push ecx */
    PUSH32(esp, ebx); /* 0x004747E8: push ebx */
    PUSH32(esp, esi); /* 0x004747E9: push esi */
    RECOMP_CALL(sub_00484520); /* 0x004747EA: call 0x484520 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x34); /* 0x004747EF: mov edx, dword ptr [esp + 0x34] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004747F3: add esp, 0xc */
    _flag_k = FK_ADD;
    ecx = esp + 0x28; /* 0x004747F6: lea ecx, [esp + 0x28] */
    MEM32(esp + 0x10) = edx; /* 0x004747FA: mov dword ptr [esp + 0x10], edx */
    PUSH32(esp, ecx); /* 0x004747FE: push ecx */
    PUSH32(esp, eax); /* 0x004747FF: push eax */
    PUSH32(esp, esi); /* 0x00474800: push esi */
    RECOMP_CALL(sub_00484520); /* 0x00474801: call 0x484520 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x34); /* 0x00474806: mov edx, dword ptr [esp + 0x34] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0047480A: add esp, 0xc */
    _flag_k = FK_ADD;
    ecx = esp + 0x28; /* 0x0047480D: lea ecx, [esp + 0x28] */
    MEM32(esp + 0x3C) = edx; /* 0x00474811: mov dword ptr [esp + 0x3c], edx */
    PUSH32(esp, ecx); /* 0x00474815: push ecx */
    PUSH32(esp, eax); /* 0x00474816: push eax */
    PUSH32(esp, esi); /* 0x00474817: push esi */
    RECOMP_CALL(sub_00484520); /* 0x00474818: call 0x484520 */
    RECOMP_FLAGS_IN();
    fp_push((double)(int32_t)MEM32(esp + 0x34)); /* 0x0047481D: fild dword ptr [esp + 0x34] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00474821: add esp, 0xc */
    _flag_k = FK_ADD;
    edx = esp + 0x1C; /* 0x00474824: lea edx, [esp + 0x1c] */
    esi = eax; /* 0x00474828: mov esi, eax */
    _st[0] *= (double)*(float*)ADDR(0x49FA1C); /* 0x0047482A: fmul dword ptr [0x49fa1c] */
    PUSH32(esp, ecx); /* 0x00474830: push ecx */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x00474831: fstp dword ptr [esp] */
    fp_push((double)(int32_t)MEM32(esp + 0x40)); /* 0x00474834: fild dword ptr [esp + 0x40] */
    PUSH32(esp, ecx); /* 0x00474838: push ecx */
    _st[0] *= (double)*(float*)ADDR(0x49FA1C); /* 0x00474839: fmul dword ptr [0x49fa1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x0047483F: fstp dword ptr [esp] */
    fp_push((double)(int32_t)MEM32(esp + 0x18)); /* 0x00474842: fild dword ptr [esp + 0x18] */
    PUSH32(esp, ecx); /* 0x00474846: push ecx */
    _st[0] *= (double)*(float*)ADDR(0x49FA1C); /* 0x00474847: fmul dword ptr [0x49fa1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x0047484D: fstp dword ptr [esp] */
    PUSH32(esp, edx); /* 0x00474850: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x00474851: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x00474856: call 0x423490 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x0047485B: add esp, 0x14 */
    _flag_k = FK_ADD;
    eax = esp + 0x1C; /* 0x0047485E: lea eax, [esp + 0x1c] */
    PUSH32(esp, eax); /* 0x00474862: push eax */
    PUSH32(esp, edi); /* 0x00474863: push edi */
    RECOMP_CALL(sub_004475D0); /* 0x00474864: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    MEM32(edi) = 4; /* 0x00474869: mov dword ptr [edi], 4 */
    ecx = MEM32(0x5AE400); /* 0x0047486F: mov ecx, dword ptr [0x5ae400] */
    MEM32(esp + 0x18) = ecx; /* 0x00474875: mov dword ptr [esp + 0x18], ecx */
    MEM32(esp + 0x1C) = 0; /* 0x00474879: mov dword ptr [esp + 0x1c], 0 */
    fp_push_i64((int64_t)MEM64(esp + 0x18)); /* 0x00474881: fild qword ptr [esp + 0x18] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00474885: add esp, 8 */
    _flag_k = FK_ADD;
    /* test ebp, ebp */ /* 0x00474888: test ebp, ebp */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(ebp);
    _cf = 0;
    _flag_k = FK_TEST;
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA20), 0); /* 0x0047488A: fmul dword ptr [0x49fa20] */
    { float _v = (float)_st[0]; *(float*)ADDR(edi + 0x34) = _v; } /* 0x00474890: fst dword ptr [edi + 0x34] */
    { float _v = (float)fp_pop(); *(float*)ADDR(edi + 0x54) = _v; } /* 0x00474893: fstp dword ptr [edi + 0x54] */
    if (TEST_Z(_flag_a, _flag_b)) goto L_004748B4; /* 0x00474896: je 0x4748b4 */

L_00474898:
    PUSH32(esp, ebp); /* 0x00474898: push ebp */
    RECOMP_CALL(sub_004457C0); /* 0x00474899: call 0x4457c0 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(esp + 0x44); /* 0x0047489E: mov ecx, dword ptr [esp + 0x44] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004748A2: add esp, 4 */
    _flag_k = FK_ADD;
    edx = esp + 0x1C; /* 0x004748A5: lea edx, [esp + 0x1c] */
    PUSH32(esp, edx); /* 0x004748A9: push edx */
    PUSH32(esp, ecx); /* 0x004748AA: push ecx */
    PUSH32(esp, eax); /* 0x004748AB: push eax */
    RECOMP_CALL(sub_00433D90); /* 0x004748AC: call 0x433d90 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004748B1: add esp, 0xc */
    _flag_k = FK_ADD;

L_004748B4:
    edx = MEM32(esp + 0x40); /* 0x004748B4: mov edx, dword ptr [esp + 0x40] */
    PUSH32(esp, edx); /* 0x004748B8: push edx */
    RECOMP_CALL(sub_0045D3C0); /* 0x004748B9: call 0x45d3c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004748BE: add esp, 4 */
    _flag_k = FK_ADD;
    eax = esi; /* 0x004748C1: mov eax, esi */
    edi = POP32_VAL(esp); /* 0x004748C3: pop edi */
    esi = POP32_VAL(esp); /* 0x004748C4: pop esi */
    ebp = POP32_VAL(esp); /* 0x004748C5: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004748C6: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x28u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x28u; /* 0x004748C7: add esp, 0x28 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004748CA: ret  */

}

void sub_00474E50(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x00474E50u);

L_00474E50:
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x24u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esp = esp - 0x24u; /* 0x00474E50: sub esp, 0x24 */
    _flag_k = FK_CMP;
    ecx = MEM32(esp + 0x2C); /* 0x00474E53: mov ecx, dword ptr [esp + 0x2c] */
    PUSH32(esp, ebx); /* 0x00474E57: push ebx */
    PUSH32(esp, esi); /* 0x00474E58: push esi */
    eax = esp + 0x1C; /* 0x00474E59: lea eax, [esp + 0x1c] */
    PUSH32(esp, edi); /* 0x00474E5D: push edi */
    edi = MEM32(esp + 0x34); /* 0x00474E5E: mov edi, dword ptr [esp + 0x34] */
    PUSH32(esp, eax); /* 0x00474E62: push eax */
    PUSH32(esp, ecx); /* 0x00474E63: push ecx */
    PUSH32(esp, edi); /* 0x00474E64: push edi */
    RECOMP_CALL(sub_00484520); /* 0x00474E65: call 0x484520 */
    RECOMP_FLAGS_IN();
    esi = MEM32(esp + 0x2C); /* 0x00474E6A: mov esi, dword ptr [esp + 0x2c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00474E6E: add esp, 0xc */
    _flag_k = FK_ADD;
    ebx = eax; /* 0x00474E71: mov ebx, eax */
    PUSH32(esp, esi); /* 0x00474E73: push esi */
    RECOMP_CALL(sub_0045CD40); /* 0x00474E74: call 0x45cd40 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00474E79: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, esi); /* 0x00474E7C: push esi */
    RECOMP_CALL(sub_00413350); /* 0x00474E7D: call 0x413350 */
    RECOMP_FLAGS_IN();
    esi = MEM32(esi + 0x20); /* 0x00474E82: mov esi, dword ptr [esi + 0x20] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00474E85: add esp, 4 */
    _flag_k = FK_ADD;
    edx = esp + 0x20; /* 0x00474E88: lea edx, [esp + 0x20] */
    PUSH32(esp, edx); /* 0x00474E8C: push edx */
    PUSH32(esp, ebx); /* 0x00474E8D: push ebx */
    PUSH32(esp, edi); /* 0x00474E8E: push edi */
    RECOMP_CALL(sub_00484520); /* 0x00474E8F: call 0x484520 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(esp + 0x2C); /* 0x00474E94: mov ecx, dword ptr [esp + 0x2c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00474E98: add esp, 0xc */
    _flag_k = FK_ADD;
    edx = esp + 0x20; /* 0x00474E9B: lea edx, [esp + 0x20] */
    MEM32(esp + 0x34) = ecx; /* 0x00474E9F: mov dword ptr [esp + 0x34], ecx */
    PUSH32(esp, edx); /* 0x00474EA3: push edx */
    PUSH32(esp, eax); /* 0x00474EA4: push eax */
    PUSH32(esp, edi); /* 0x00474EA5: push edi */
    RECOMP_CALL(sub_00484520); /* 0x00474EA6: call 0x484520 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(esp + 0x2C); /* 0x00474EAB: mov ecx, dword ptr [esp + 0x2c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00474EAF: add esp, 0xc */
    _flag_k = FK_ADD;
    edx = esp + 0x20; /* 0x00474EB2: lea edx, [esp + 0x20] */
    MEM32(esp + 0x38) = ecx; /* 0x00474EB6: mov dword ptr [esp + 0x38], ecx */
    PUSH32(esp, edx); /* 0x00474EBA: push edx */
    PUSH32(esp, eax); /* 0x00474EBB: push eax */
    PUSH32(esp, edi); /* 0x00474EBC: push edi */
    RECOMP_CALL(sub_00484520); /* 0x00474EBD: call 0x484520 */
    RECOMP_FLAGS_IN();
    fp_push((double)(int32_t)MEM32(esp + 0x2C)); /* 0x00474EC2: fild dword ptr [esp + 0x2c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00474EC6: add esp, 0xc */
    _flag_k = FK_ADD;
    edi = eax; /* 0x00474EC9: mov edi, eax */
    eax = esp + 0x14; /* 0x00474ECB: lea eax, [esp + 0x14] */
    _st[0] *= (double)*(float*)ADDR(0x49FA1C); /* 0x00474ECF: fmul dword ptr [0x49fa1c] */
    PUSH32(esp, ecx); /* 0x00474ED5: push ecx */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x00474ED6: fstp dword ptr [esp] */
    fp_push((double)(int32_t)MEM32(esp + 0x3C)); /* 0x00474ED9: fild dword ptr [esp + 0x3c] */
    PUSH32(esp, ecx); /* 0x00474EDD: push ecx */
    _st[0] *= (double)*(float*)ADDR(0x49FA18); /* 0x00474EDE: fmul dword ptr [0x49fa18] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x00474EE4: fstp dword ptr [esp] */
    fp_push((double)(int32_t)MEM32(esp + 0x3C)); /* 0x00474EE7: fild dword ptr [esp + 0x3c] */
    PUSH32(esp, ecx); /* 0x00474EEB: push ecx */
    _st[0] *= (double)*(float*)ADDR(0x49FA18); /* 0x00474EEC: fmul dword ptr [0x49fa18] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x00474EF2: fstp dword ptr [esp] */
    PUSH32(esp, eax); /* 0x00474EF5: push eax */
    PUSH32(esp, 0x005AE3F4u); /* 0x00474EF6: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x00474EFB: call 0x423490 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00474F00: add esp, 0x14 */
    _flag_k = FK_ADD;
    ecx = esp + 0x14; /* 0x00474F03: lea ecx, [esp + 0x14] */
    PUSH32(esp, ecx); /* 0x00474F07: push ecx */
    PUSH32(esp, esi); /* 0x00474F08: push esi */
    RECOMP_CALL(sub_004475D0); /* 0x00474F09: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    MEM32(esi) = 4; /* 0x00474F0E: mov dword ptr [esi], 4 */
    edx = MEM32(0x5AE400); /* 0x00474F14: mov edx, dword ptr [0x5ae400] */
    MEM32(esp + 0x14) = edx; /* 0x00474F1A: mov dword ptr [esp + 0x14], edx */
    MEM32(esp + 0x18) = 0; /* 0x00474F1E: mov dword ptr [esp + 0x18], 0 */
    fp_push_i64((int64_t)MEM64(esp + 0x14)); /* 0x00474F26: fild qword ptr [esp + 0x14] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00474F2A: add esp, 8 */
    _flag_k = FK_ADD;
    eax = edi; /* 0x00474F2D: mov eax, edi */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA20), 0); /* 0x00474F2F: fmul dword ptr [0x49fa20] */
    edi = POP32_VAL(esp); /* 0x00474F35: pop edi */
    { float _v = (float)_st[0]; *(float*)ADDR(esi + 0x34) = _v; } /* 0x00474F36: fst dword ptr [esi + 0x34] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esi + 0x54) = _v; } /* 0x00474F39: fstp dword ptr [esi + 0x54] */
    esi = POP32_VAL(esp); /* 0x00474F3C: pop esi */
    ebx = POP32_VAL(esp); /* 0x00474F3D: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x24u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x24u; /* 0x00474F3E: add esp, 0x24 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x00474F41: ret  */

}

void sub_00478E60(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x00478E60u);

L_00478E60:
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x350u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esp = esp - 0x350u; /* 0x00478E60: sub esp, 0x350 */
    _flag_k = FK_CMP;
    eax = MEM32(esp + 0x358); /* 0x00478E66: mov eax, dword ptr [esp + 0x358] */
    PUSH32(esp, ebx); /* 0x00478E6D: push ebx */
    PUSH32(esp, ebp); /* 0x00478E6E: push ebp */
    PUSH32(esp, esi); /* 0x00478E6F: push esi */
    esi = MEM32(esp + 0x360); /* 0x00478E70: mov esi, dword ptr [esp + 0x360] */
    SET_LO8(ecx, MEM8(eax)); /* 0x00478E77: mov cl, byte ptr [eax] */
    edx = esp + 0x28; /* 0x00478E79: lea edx, [esp + 0x28] */
    PUSH32(esp, edi); /* 0x00478E7D: push edi */
    PUSH32(esp, edx); /* 0x00478E7E: push edx */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    ebx = 0; /* 0x00478E7F: xor ebx, ebx */
    _cf = 0;
    _flag_k = FK_TEST;
    PUSH32(esp, eax); /* 0x00478E81: push eax */
    PUSH32(esp, esi); /* 0x00478E82: push esi */
    MEM32(esp + 0x2C) = ebx; /* 0x00478E83: mov dword ptr [esp + 0x2c], ebx */
    MEM8(esp + 0x30) = (uint8_t)(LO8(ebx)); /* 0x00478E87: mov byte ptr [esp + 0x30], bl */
    MEM32(esp + 0x20) = ebx; /* 0x00478E8B: mov dword ptr [esp + 0x20], ebx */
    MEM8(esp + 0x28) = (uint8_t)(1); /* 0x00478E8F: mov byte ptr [esp + 0x28], 1 */
    MEM8(esp + 0x48) = (uint8_t)(LO8(ecx)); /* 0x00478E94: mov byte ptr [esp + 0x48], cl */
    RECOMP_CALL(sub_00484520); /* 0x00478E98: call 0x484520 */
    RECOMP_FLAGS_IN();
    edi = eax; /* 0x00478E9D: mov edi, eax */
    eax = MEM32(esp + 0x38); /* 0x00478E9F: mov eax, dword ptr [esp + 0x38] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00478EA3: add esp, 0xc */
    _flag_k = FK_ADD;
    /* cmp eax, ebx */ /* 0x00478EA6: cmp eax, ebx */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ebx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00478EBC; /* 0x00478EA8: je 0x478ebc */

L_00478EAA:
    eax = MEM32(eax + 0x4); /* 0x00478EAA: mov eax, dword ptr [eax + 4] */
    PUSH32(esp, eax); /* 0x00478EAD: push eax */
    RECOMP_CALL(sub_00414210); /* 0x00478EAE: call 0x414210 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00478EB3: add esp, 4 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x28) = eax; /* 0x00478EB6: mov dword ptr [esp + 0x28], eax */
    goto L_00478EC0; /* 0x00478EBA: jmp 0x478ec0 */

L_00478EBC:
    MEM32(esp + 0x28) = ebx; /* 0x00478EBC: mov dword ptr [esp + 0x28], ebx */

L_00478EC0:
    ecx = esp + 0x2C; /* 0x00478EC0: lea ecx, [esp + 0x2c] */
    PUSH32(esp, ecx); /* 0x00478EC4: push ecx */
    PUSH32(esp, edi); /* 0x00478EC5: push edi */
    PUSH32(esp, esi); /* 0x00478EC6: push esi */
    RECOMP_CALL(sub_00484520); /* 0x00478EC7: call 0x484520 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x38); /* 0x00478ECC: mov edx, dword ptr [esp + 0x38] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00478ED0: add esp, 0xc */
    _flag_k = FK_ADD;
    ecx = esp + 0x2C; /* 0x00478ED3: lea ecx, [esp + 0x2c] */
    MEM32(esp + 0x18) = edx; /* 0x00478ED7: mov dword ptr [esp + 0x18], edx */
    PUSH32(esp, ecx); /* 0x00478EDB: push ecx */
    PUSH32(esp, eax); /* 0x00478EDC: push eax */
    PUSH32(esp, esi); /* 0x00478EDD: push esi */
    RECOMP_CALL(sub_00484520); /* 0x00478EDE: call 0x484520 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(esp + 0x38)); /* 0x00478EE3: fld dword ptr [esp + 0x38] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00478EE7: add esp, 0xc */
    _flag_k = FK_ADD;
    edi = eax; /* 0x00478EEA: mov edi, eax */
    RECOMP_CALL(sub_004612B0); /* 0x00478EEC: call 0x4612b0 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(esp + 0x30)); /* 0x00478EF1: fld dword ptr [esp + 0x30] */
    MEM32(esp + 0x58) = eax; /* 0x00478EF5: mov dword ptr [esp + 0x58], eax */
    RECOMP_CALL(sub_004612B0); /* 0x00478EF9: call 0x4612b0 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(esp + 0x34)); /* 0x00478EFE: fld dword ptr [esp + 0x34] */
    MEM32(esp + 0x68) = eax; /* 0x00478F02: mov dword ptr [esp + 0x68], eax */
    RECOMP_CALL(sub_004612B0); /* 0x00478F06: call 0x4612b0 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x2C); /* 0x00478F0B: mov edx, dword ptr [esp + 0x2c] */
    ecx = MEM32(esp + 0x34); /* 0x00478F0F: mov ecx, dword ptr [esp + 0x34] */
    MEM32(esp + 0x4C) = edx; /* 0x00478F13: mov dword ptr [esp + 0x4c], edx */
    edx = esp + 0x2C; /* 0x00478F17: lea edx, [esp + 0x2c] */
    MEM32(esp + 0x60) = eax; /* 0x00478F1B: mov dword ptr [esp + 0x60], eax */
    eax = MEM32(esp + 0x30); /* 0x00478F1F: mov eax, dword ptr [esp + 0x30] */
    PUSH32(esp, edx); /* 0x00478F23: push edx */
    PUSH32(esp, edi); /* 0x00478F24: push edi */
    PUSH32(esp, esi); /* 0x00478F25: push esi */
    MEM32(esp + 0x68) = eax; /* 0x00478F26: mov dword ptr [esp + 0x68], eax */
    MEM32(esp + 0x5C) = ecx; /* 0x00478F2A: mov dword ptr [esp + 0x5c], ecx */
    RECOMP_CALL(sub_00484520); /* 0x00478F2E: call 0x484520 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00478F33: add esp, 0xc */
    _flag_k = FK_ADD;
    esi = eax; /* 0x00478F36: mov esi, eax */
    eax = esp + 0x2C; /* 0x00478F38: lea eax, [esp + 0x2c] */
    MEM32(esp + 0x368) = esi; /* 0x00478F3C: mov dword ptr [esp + 0x368], esi */
    PUSH32(esp, eax); /* 0x00478F43: push eax */
    RECOMP_CALL(sub_00486360); /* 0x00478F44: call 0x486360 */
    RECOMP_FLAGS_IN();
    ebp = eax; /* 0x00478F49: mov ebp, eax */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00478F4B: add esp, 4 */
    _flag_k = FK_ADD;
    /* cmp ebp, ebx */ /* 0x00478F4E: cmp ebp, ebx */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(ebx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_NE(_flag_a, _flag_b)) goto L_00478F57; /* 0x00478F50: jne 0x478f57 */

L_00478F52:
    ebp = 0x004A6414u; /* 0x00478F52: mov ebp, 0x4a6414 */

L_00478F57:
    /* cmp MEM8(ebp), 0x2Fu */ /* 0x00478F57: cmp byte ptr [ebp], 0x2f */
    _flag_a = (uint32_t)(MEM8(ebp)) << 24; _flag_b = (uint32_t)(0x2Fu) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_00478FB9; /* 0x00478F5B: jne 0x478fb9 */

L_00478F5D:
    /* cmp MEM8(ebp + 0x1), 0x2Du */ /* 0x00478F5D: cmp byte ptr [ebp + 1], 0x2d */
    _flag_a = (uint32_t)(MEM8(ebp + 0x1)) << 24; _flag_b = (uint32_t)(0x2Du) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_00478FB9; /* 0x00478F61: jne 0x478fb9 */

L_00478F63:
    eax = (int32_t)(int8_t)MEM8(ebp + 0x2); /* 0x00478F63: movsx eax, byte ptr [ebp + 2] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFFFFFA9u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    eax = eax + 0xFFFFFFA9u; /* 0x00478F67: add eax, -0x57 */
    _flag_k = FK_ADD;
    /* cmp eax, 0x23u */ /* 0x00478F6A: cmp eax, 0x23 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0x23u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_A(_flag_a, _flag_b)) goto L_00478F95; /* 0x00478F6D: ja 0x478f95 */

L_00478F6F:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    ecx = 0; /* 0x00478F6F: xor ecx, ecx */
    _cf = 0;
    _flag_k = FK_TEST;
    SET_LO8(ecx, MEM8(eax + 0x47970C)); /* 0x00478F71: mov cl, byte ptr [eax + 0x47970c] */
    { uint32_t _jt = MEM32(ecx * 4 + 0x4796F8); /* 0x00478F77: jmp dword ptr [ecx*4 + 0x4796f8] */
    switch (_jt) {
    case 0x00478F7Eu: goto L_00478F7E;
    case 0x00478F89u: goto L_00478F89;
    case 0x00478F95u: goto L_00478F95;
    case 0x00479025u: goto L_00479025;
    case 0x0047908Au: goto L_0047908A;
    case 0x004790F7u: goto L_004790F7;
    default: RECOMP_ITAIL(_jt); return;
    } }

L_00478F7E:
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(3);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ebp = ebp + 3; /* 0x00478F7E: add ebp, 3 */
    _flag_k = FK_ADD;
    PUSH32(esp, ebp); /* 0x00478F81: push ebp */
    RECOMP_CALL(sub_0040A2B0); /* 0x00478F82: call 0x40a2b0 */
    RECOMP_FLAGS_IN();
    goto L_00478F92; /* 0x00478F87: jmp 0x478f92 */

L_00478F89:
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(3);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ebp = ebp + 3; /* 0x00478F89: add ebp, 3 */
    _flag_k = FK_ADD;
    PUSH32(esp, ebp); /* 0x00478F8C: push ebp */
    RECOMP_CALL(sub_0040A340); /* 0x00478F8D: call 0x40a340 */
    RECOMP_FLAGS_IN();

L_00478F92:
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00478F92: add esp, 4 */
    _flag_k = FK_ADD;

L_00478F95:
    eax = MEM32(esp + 0x36C); /* 0x00478F95: mov eax, dword ptr [esp + 0x36c] */
    PUSH32(esp, esi); /* 0x00478F9C: push esi */
    MEM32(eax) = ebx; /* 0x00478F9D: mov dword ptr [eax], ebx */
    MEM32(eax + 0xC) = 6; /* 0x00478F9F: mov dword ptr [eax + 0xc], 6 */
    RECOMP_CALL(sub_00484340); /* 0x00478FA6: call 0x484340 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00478FAB: add esp, 4 */
    _flag_k = FK_ADD;
    edi = POP32_VAL(esp); /* 0x00478FAE: pop edi */
    esi = POP32_VAL(esp); /* 0x00478FAF: pop esi */
    ebp = POP32_VAL(esp); /* 0x00478FB0: pop ebp */
    ebx = POP32_VAL(esp); /* 0x00478FB1: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x350u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x350u; /* 0x00478FB2: add esp, 0x350 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x00478FB8: ret  */

L_00478FB9:
    edi = ebp; /* 0x00478FB9: mov edi, ebp */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x00478FBB: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00478FBE: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    edx = esp + 0x108; /* 0x00478FC0: lea edx, [esp + 0x108] */
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00478FC7: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00478FC9: not ecx */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ecx; /* 0x00478FCB: sub edi, ecx */
    _flag_k = FK_CMP;
    ebx = esp + 0x108; /* 0x00478FCD: lea ebx, [esp + 0x108] */
    eax = ecx; /* 0x00478FD4: mov eax, ecx */
    esi = edi; /* 0x00478FD6: mov esi, edi */
    edi = edx; /* 0x00478FD8: mov edi, edx */
    if (2u) _cf = (((ecx) >> 1) & 1u); /* 0x00478FDA: shr ecx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ecx >> 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 2u; /* 0x00478FDA: shr ecx, 2 */
    { uint32_t _b = ecx * 4u; /* 0x00478FDD: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    ecx = eax; /* 0x00478FDF: mov ecx, eax */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    ecx = ecx & 3; /* 0x00478FE1: and ecx, 3 */
    _cf = 0;
    _flag_k = FK_TEST;
    { uint32_t _b = ecx * 1u; /* 0x00478FE4: rep movsb byte ptr es:[edi], byte ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 1u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    /* cmp MEM8(ebp), 0 */ /* 0x00478FE6: cmp byte ptr [ebp], 0 */
    _flag_a = (uint32_t)(MEM8(ebp)) << 24; _flag_b = (uint32_t)(0) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00479106; /* 0x00478FEA: je 0x479106 */

L_00478FF0:
    SET_LO8(ecx, MEM8(ebp)); /* 0x00478FF0: mov cl, byte ptr [ebp] */
    /* cmp LO8(ecx), 0x2Fu */ /* 0x00478FF3: cmp cl, 0x2f */
    _flag_a = (uint32_t)(LO8(ecx)) << 24; _flag_b = (uint32_t)(0x2Fu) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004790F7; /* 0x00478FF6: jne 0x4790f7 */

L_00478FFC:
    /* cmp MEM8(ebp + 0x1), 0x25u */ /* 0x00478FFC: cmp byte ptr [ebp + 1], 0x25 */
    _flag_a = (uint32_t)(MEM8(ebp + 0x1)) << 24; _flag_b = (uint32_t)(0x25u) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004790F7; /* 0x00479000: jne 0x4790f7 */

L_00479006:
    eax = (int32_t)(int8_t)MEM8(ebp + 0x2); /* 0x00479006: movsx eax, byte ptr [ebp + 2] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFFFFFBAu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    eax = eax + 0xFFFFFFBAu; /* 0x0047900A: add eax, -0x46 */
    _flag_k = FK_ADD;
    /* cmp eax, 0x23u */ /* 0x0047900D: cmp eax, 0x23 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0x23u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_A(_flag_a, _flag_b)) goto L_004790F7; /* 0x00479010: ja 0x4790f7 */

L_00479016:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    edx = 0; /* 0x00479016: xor edx, edx */
    _cf = 0;
    _flag_k = FK_TEST;
    SET_LO8(edx, MEM8(eax + 0x479744)); /* 0x00479018: mov dl, byte ptr [eax + 0x479744] */
    { uint32_t _jt = MEM32(edx * 4 + 0x479730); /* 0x0047901E: jmp dword ptr [edx*4 + 0x479730] */
    switch (_jt) {
    case 0x00478F7Eu: goto L_00478F7E;
    case 0x00478F89u: goto L_00478F89;
    case 0x00478F95u: goto L_00478F95;
    case 0x00479025u: goto L_00479025;
    case 0x0047908Au: goto L_0047908A;
    case 0x004790F7u: goto L_004790F7;
    default: RECOMP_ITAIL(_jt); return;
    } }

L_00479025:
    eax = ebp + 0x3; /* 0x00479025: lea eax, [ebp + 3] */
    PUSH32(esp, eax); /* 0x00479028: push eax */
    RECOMP_CALL(sub_004610A8); /* 0x00479029: call 0x4610a8 */
    RECOMP_FLAGS_IN();
    edx = MEM32(eax * 4 + 0x596D00); /* 0x0047902E: mov edx, dword ptr [eax*4 + 0x596d00] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479035: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x6C; /* 0x00479038: lea ecx, [esp + 0x6c] */
    PUSH32(esp, 0xAu); /* 0x0047903C: push 0xa */
    PUSH32(esp, ecx); /* 0x0047903E: push ecx */
    PUSH32(esp, edx); /* 0x0047903F: push edx */
    RECOMP_CALL(sub_0049B3A0); /* 0x00479040: call 0x49b3a0 */
    RECOMP_FLAGS_IN();
    edi = esp + 0x78; /* 0x00479045: lea edi, [esp + 0x78] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x00479049: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047904C: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0047904E: add esp, 0xc */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479051: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479053: not ecx */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ecx; /* 0x00479055: sub edi, ecx */
    _flag_k = FK_CMP;
    eax = ecx; /* 0x00479057: mov eax, ecx */
    esi = edi; /* 0x00479059: mov esi, edi */
    edi = ebx; /* 0x0047905B: mov edi, ebx */
    if (2u) _cf = (((ecx) >> 1) & 1u); /* 0x0047905D: shr ecx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ecx >> 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 2u; /* 0x0047905D: shr ecx, 2 */
    { uint32_t _b = ecx * 4u; /* 0x00479060: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    ecx = eax; /* 0x00479062: mov ecx, eax */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479064: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    ecx = ecx & 3; /* 0x00479066: and ecx, 3 */
    _cf = 0;
    _flag_k = FK_TEST;
    { uint32_t _b = ecx * 1u; /* 0x00479069: rep movsb byte ptr es:[edi], byte ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 1u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    edi = esp + 0x6C; /* 0x0047906B: lea edi, [esp + 0x6c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047906F: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479072: repne scasb al, byte ptr es:[edi] */
    SET_LO8(eax, MEM8(ebp)); /* 0x00479074: mov al, byte ptr [ebp] */
    ecx = ~ecx; /* 0x00479077: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479079: dec ecx */
    _flag_k = FK_DEC;
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ebx = ebx + ecx; /* 0x0047907A: add ebx, ecx */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x3Au */ /* 0x0047907C: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004790FA; /* 0x0047907E: je 0x4790fa */

L_00479080:
    SET_LO8(eax, MEM8(ebp + 0x1)); /* 0x00479080: mov al, byte ptr [ebp + 1] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(1);
    ebp = ebp + 1; /* 0x00479083: inc ebp */
    _flag_k = FK_INC;
    /* cmp LO8(eax), 0x3Au */ /* 0x00479084: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_00479080; /* 0x00479086: jne 0x479080 */

L_00479088:
    goto L_004790FA; /* 0x00479088: jmp 0x4790fa */

L_0047908A:
    ecx = ebp + 0x3; /* 0x0047908A: lea ecx, [ebp + 3] */
    PUSH32(esp, ecx); /* 0x0047908D: push ecx */
    RECOMP_CALL(sub_004610A8); /* 0x0047908E: call 0x4610a8 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(eax * 4 + 0x596BE0)); /* 0x00479093: fld dword ptr [eax*4 + 0x596be0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0047909A: add esp, 4 */
    _flag_k = FK_ADD;
    edx = esp + 0x6C; /* 0x0047909D: lea edx, [esp + 0x6c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esp = esp - 8; /* 0x004790A1: sub esp, 8 */
    _flag_k = FK_CMP;
    { double _v = fp_pop(); *(double*)ADDR(esp) = _v; } /* 0x004790A4: fstp qword ptr [esp] */
    PUSH32(esp, 0x004A640Cu); /* 0x004790A7: push 0x4a640c */
    PUSH32(esp, edx); /* 0x004790AC: push edx */
    RECOMP_CALL(sub_004610AE); /* 0x004790AD: call 0x4610ae */
    RECOMP_FLAGS_IN();
    edi = esp + 0x7C; /* 0x004790B2: lea edi, [esp + 0x7c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x004790B6: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004790B9: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004790BB: add esp, 0x10 */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x004790BE: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x004790C0: not ecx */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ecx; /* 0x004790C2: sub edi, ecx */
    _flag_k = FK_CMP;
    eax = ecx; /* 0x004790C4: mov eax, ecx */
    esi = edi; /* 0x004790C6: mov esi, edi */
    edi = ebx; /* 0x004790C8: mov edi, ebx */
    if (2u) _cf = (((ecx) >> 1) & 1u); /* 0x004790CA: shr ecx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ecx >> 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 2u; /* 0x004790CA: shr ecx, 2 */
    { uint32_t _b = ecx * 4u; /* 0x004790CD: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    ecx = eax; /* 0x004790CF: mov ecx, eax */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004790D1: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    ecx = ecx & 3; /* 0x004790D3: and ecx, 3 */
    _cf = 0;
    _flag_k = FK_TEST;
    { uint32_t _b = ecx * 1u; /* 0x004790D6: rep movsb byte ptr es:[edi], byte ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 1u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    edi = esp + 0x6C; /* 0x004790D8: lea edi, [esp + 0x6c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x004790DC: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x004790DF: repne scasb al, byte ptr es:[edi] */
    SET_LO8(eax, MEM8(ebp)); /* 0x004790E1: mov al, byte ptr [ebp] */
    ecx = ~ecx; /* 0x004790E4: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x004790E6: dec ecx */
    _flag_k = FK_DEC;
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ebx = ebx + ecx; /* 0x004790E7: add ebx, ecx */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x3Au */ /* 0x004790E9: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004790FA; /* 0x004790EB: je 0x4790fa */

L_004790ED:
    SET_LO8(eax, MEM8(ebp + 0x1)); /* 0x004790ED: mov al, byte ptr [ebp + 1] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(1);
    ebp = ebp + 1; /* 0x004790F0: inc ebp */
    _flag_k = FK_INC;
    /* cmp LO8(eax), 0x3Au */ /* 0x004790F1: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004790ED; /* 0x004790F3: jne 0x4790ed */

L_004790F5:
    goto L_004790FA; /* 0x004790F5: jmp 0x4790fa */

L_004790F7:
    MEM8(ebx) = (uint8_t)(LO8(ecx)); /* 0x004790F7: mov byte ptr [ebx], cl */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(1);
    ebx = ebx + 1; /* 0x004790F9: inc ebx */
    _flag_k = FK_INC;

L_004790FA:
    SET_LO8(eax, MEM8(ebp + 0x1)); /* 0x004790FA: mov al, byte ptr [ebp + 1] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(1);
    ebp = ebp + 1; /* 0x004790FD: inc ebp */
    _flag_k = FK_INC;
    /* test LO8(eax), LO8(eax) */ /* 0x004790FE: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_NZ(_flag_a, _flag_b)) goto L_00478FF0; /* 0x00479100: jne 0x478ff0 */

L_00479106:
    eax = MEM32(esp + 0x368); /* 0x00479106: mov eax, dword ptr [esp + 0x368] */
    edx = esp + 0x2C; /* 0x0047910D: lea edx, [esp + 0x2c] */
    MEM8(ebx) = (uint8_t)(0); /* 0x00479111: mov byte ptr [ebx], 0 */
    PUSH32(esp, edx); /* 0x00479114: push edx */
    SET_LO8(ecx, MEM8(eax)); /* 0x00479115: mov cl, byte ptr [eax] */
    PUSH32(esp, eax); /* 0x00479117: push eax */
    eax = MEM32(esp + 0x36C); /* 0x00479118: mov eax, dword ptr [esp + 0x36c] */
    MEM8(esp + 0x6C) = (uint8_t)(LO8(ecx)); /* 0x0047911F: mov byte ptr [esp + 0x6c], cl */
    PUSH32(esp, eax); /* 0x00479123: push eax */
    RECOMP_CALL(sub_00484520); /* 0x00479124: call 0x484520 */
    RECOMP_FLAGS_IN();
    esi = MEM32(esp + 0x34); /* 0x00479129: mov esi, dword ptr [esp + 0x34] */
    edx = MEM32(esp + 0x38); /* 0x0047912D: mov edx, dword ptr [esp + 0x38] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00479131: add esp, 0xc */
    _flag_k = FK_ADD;
    MEM32(esp + 0x368) = eax; /* 0x00479134: mov dword ptr [esp + 0x368], eax */
    /* test esi, esi */ /* 0x0047913B: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x10) = edx; /* 0x0047913D: mov dword ptr [esp + 0x10], edx */
    if (TEST_Z(_flag_a, _flag_b)) goto L_004791BE; /* 0x00479141: je 0x4791be */

L_00479143:
    PUSH32(esp, esi); /* 0x00479143: push esi */
    RECOMP_CALL(sub_0040A1B0); /* 0x00479144: call 0x40a1b0 */
    RECOMP_FLAGS_IN();
    MEM8(esp + 0x28) = (uint8_t)(LO8(eax)); /* 0x00479149: mov byte ptr [esp + 0x28], al */
    edi = esp + 0x10C; /* 0x0047914D: lea edi, [esp + 0x10c] */
    ebp = MEM32(esp + 0x28); /* 0x00479154: mov ebp, dword ptr [esp + 0x28] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479158: add esp, 4 */
    _flag_k = FK_ADD;
    eax = ebp; /* 0x0047915B: mov eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x0047915D: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = eax + eax * 4; /* 0x00479162: lea eax, [eax + eax*4] */
    if (2u) _cf = (((eax) >> 30) & 1u); /* 0x00479165: shl eax, 2 */
    if (2u) { _flag_a = recomp_flags_pack((eax << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 2u; /* 0x00479165: shl eax, 2 */
    SET_LO8(ecx, MEM8(eax + 0x5AD4A0)); /* 0x00479168: mov cl, byte ptr [eax + 0x5ad4a0] */
    SET_LO16(edx, MEM16(eax + 0x5AD4B0)); /* 0x0047916E: mov dx, word ptr [eax + 0x5ad4b0] */
    ebx = MEM32(eax + 0x5AD4AC); /* 0x00479175: mov ebx, dword ptr [eax + 0x5ad4ac] */
    MEM8(esp + 0x1C) = (uint8_t)(LO8(ecx)); /* 0x0047917B: mov byte ptr [esp + 0x1c], cl */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047917F: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479182: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479184: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479186: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479188: dec ecx */
    _flag_k = FK_DEC;
    MEM32(esp + 0x14) = edx; /* 0x00479189: mov dword ptr [esp + 0x14], edx */
    /* cmp LO16(edx), LO16(ecx) */ /* 0x0047918D: cmp dx, cx */
    _flag_a = (uint32_t)(LO16(edx)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    MEM32(esp + 0x20) = ebx; /* 0x00479190: mov dword ptr [esp + 0x20], ebx */
    if (CMP_L(_flag_a, _flag_b)) goto L_004791B8; /* 0x00479194: jl 0x4791b8 */

L_00479196:
    eax = MEM32(esp + 0x36C); /* 0x00479196: mov eax, dword ptr [esp + 0x36c] */
    MEM32(eax) = ebx; /* 0x0047919D: mov dword ptr [eax], ebx */
    MEM32(eax + 0xC) = 6; /* 0x0047919F: mov dword ptr [eax + 0xc], 6 */
    eax = MEM32(esp + 0x368); /* 0x004791A6: mov eax, dword ptr [esp + 0x368] */
    edi = POP32_VAL(esp); /* 0x004791AD: pop edi */
    esi = POP32_VAL(esp); /* 0x004791AE: pop esi */
    ebp = POP32_VAL(esp); /* 0x004791AF: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004791B0: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x350u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x350u; /* 0x004791B1: add esp, 0x350 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004791B7: ret  */

L_004791B8:
    edx = MEM32(esp + 0x10); /* 0x004791B8: mov edx, dword ptr [esp + 0x10] */
    goto L_004791C2; /* 0x004791BC: jmp 0x4791c2 */

L_004791BE:
    ebp = MEM32(esp + 0x24); /* 0x004791BE: mov ebp, dword ptr [esp + 0x24] */

L_004791C2:
    /* test esi, esi */ /* 0x004791C2: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004794F6; /* 0x004791C4: jne 0x4794f6 */

L_004791CA:
    esi = MEM32(esp + 0x18); /* 0x004791CA: mov esi, dword ptr [esp + 0x18] */
    MEM32(esp + 0x40) = 0x3F800000u; /* 0x004791CE: mov dword ptr [esp + 0x40], 0x3f800000 */
    /* test esi, esi */ /* 0x004791D6: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x44) = 0x3F800000u; /* 0x004791D8: mov dword ptr [esp + 0x44], 0x3f800000 */
    MEM32(esp + 0x48) = 0x3F800000u; /* 0x004791E0: mov dword ptr [esp + 0x48], 0x3f800000 */
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047963C; /* 0x004791E8: je 0x47963c */

L_004791EE:
    PUSH32(esp, esi); /* 0x004791EE: push esi */
    RECOMP_CALL(sub_0040C4A0); /* 0x004791EF: call 0x40c4a0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004791F4: add esp, 4 */
    _flag_k = FK_ADD;
    /* test LO8(eax), LO8(eax) */ /* 0x004791F7: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_00479638; /* 0x004791F9: je 0x479638 */

L_004791FF:
    edx = MEM32(esi + 0x4); /* 0x004791FF: mov edx, dword ptr [esi + 4] */
    eax = esp + 0xB0; /* 0x00479202: lea eax, [esp + 0xb0] */
    PUSH32(esp, eax); /* 0x00479209: push eax */
    esi = MEM32(edx + 0x4); /* 0x0047920A: mov esi, dword ptr [edx + 4] */
    RECOMP_CALL(sub_00445820); /* 0x0047920D: call 0x445820 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479212: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x40; /* 0x00479215: lea ecx, [esp + 0x40] */
    edx = esp + 0xB0; /* 0x00479219: lea edx, [esp + 0xb0] */
    PUSH32(esp, ecx); /* 0x00479220: push ecx */
    PUSH32(esp, edx); /* 0x00479221: push edx */
    RECOMP_CALL(sub_004475D0); /* 0x00479222: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(esp + 0x36C); /* 0x00479227: mov ecx, dword ptr [esp + 0x36c] */
    edx = MEM32(0x5AEEF0); /* 0x0047922E: mov edx, dword ptr [0x5aeef0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00479234: add esp, 8 */
    _flag_k = FK_ADD;
    eax = esp + 0xB0; /* 0x00479237: lea eax, [esp + 0xb0] */
    PUSH32(esp, eax); /* 0x0047923E: push eax */
    PUSH32(esp, 0); /* 0x0047923F: push 0 */
    PUSH32(esp, ecx); /* 0x00479241: push ecx */
    PUSH32(esp, edx); /* 0x00479242: push edx */
    PUSH32(esp, esi); /* 0x00479243: push esi */
    RECOMP_CALL(sub_0040C4E0); /* 0x00479244: call 0x40c4e0 */
    RECOMP_FLAGS_IN();
    esi = eax; /* 0x00479249: mov esi, eax */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x0047924B: add esp, 0x14 */
    _flag_k = FK_ADD;
    /* test esi, esi */ /* 0x0047924E: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00479638; /* 0x00479250: je 0x479638 */

L_00479256:
    eax = MEM32(esi + 0x4); /* 0x00479256: mov eax, dword ptr [esi + 4] */
    ebp = MEM32(esp + 0x10); /* 0x00479259: mov ebp, dword ptr [esp + 0x10] */
    ecx = MEM32(eax); /* 0x0047925D: mov ecx, dword ptr [eax] */
    MEM8(ecx + 0x8E) = (uint8_t)(1); /* 0x0047925F: mov byte ptr [ecx + 0x8e], 1 */
    RECOMP_CALL(sub_0040A1E0); /* 0x00479266: call 0x40a1e0 */
    RECOMP_FLAGS_IN();
    MEM8(esp + 0x24) = (uint8_t)(LO8(eax)); /* 0x0047926B: mov byte ptr [esp + 0x24], al */
    ecx = MEM32(0x5AE30C); /* 0x0047926F: mov ecx, dword ptr [0x5ae30c] */
    eax = MEM32(esp + 0x24); /* 0x00479275: mov eax, dword ptr [esp + 0x24] */
    edx = MEM32(esp + 0x10); /* 0x00479279: mov edx, dword ptr [esp + 0x10] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x0047927D: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    ebx = eax + eax * 4; /* 0x00479282: lea ebx, [eax + eax*4] */
    MEM32(eax * 4 + 0x5ACFA0) = esi; /* 0x00479285: mov dword ptr [eax*4 + 0x5acfa0], esi */
    if (2u) _cf = (((ebx) >> 30) & 1u); /* 0x0047928C: shl ebx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ebx << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ebx = ebx << 2u; /* 0x0047928C: shl ebx, 2 */
    MEM32(ebx + 0x5AD4A8) = ecx; /* 0x0047928F: mov dword ptr [ebx + 0x5ad4a8], ecx */
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x00479295: mov dword ptr [ebx + 0x5ad4a4], edx */
    /* cmp MEM32(esi), 2 */ /* 0x0047929B: cmp dword ptr [esi], 2 */
    _flag_a = (uint32_t)(MEM32(esi)); _flag_b = (uint32_t)(2);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004792A4; /* 0x0047929E: je 0x4792a4 */

L_004792A0:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004792A0: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    goto L_004792A7; /* 0x004792A2: jmp 0x4792a7 */

L_004792A4:
    eax = MEM32(esi + 0x4); /* 0x004792A4: mov eax, dword ptr [esi + 4] */

L_004792A7:
    ecx = MEM32(esp + 0x364); /* 0x004792A7: mov ecx, dword ptr [esp + 0x364] */
    MEM32(esp + 0x2C) = eax; /* 0x004792AE: mov dword ptr [esp + 0x2c], eax */
    eax = esp + 0x2C; /* 0x004792B2: lea eax, [esp + 0x2c] */
    MEM32(esp + 0x38) = 0xBu; /* 0x004792B6: mov dword ptr [esp + 0x38], 0xb */
    edx = MEM32(ecx + 0x4); /* 0x004792BE: mov edx, dword ptr [ecx + 4] */
    PUSH32(esp, eax); /* 0x004792C1: push eax */
    eax = MEM32(edx + 0xC); /* 0x004792C2: mov eax, dword ptr [edx + 0xc] */
    edx = MEM32(esp + 0x40); /* 0x004792C5: mov edx, dword ptr [esp + 0x40] */
    ecx = MEM32(eax); /* 0x004792C9: mov ecx, dword ptr [eax] */
    PUSH32(esp, ecx); /* 0x004792CB: push ecx */
    PUSH32(esp, 0); /* 0x004792CC: push 0 */
    PUSH32(esp, edx); /* 0x004792CE: push edx */
    RECOMP_CALL(sub_00485190); /* 0x004792CF: call 0x485190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x20); /* 0x004792D4: mov eax, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004792D8: add esp, 0x10 */
    _flag_k = FK_ADD;
    /* test eax, eax */ /* 0x004792DB: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_0047932E; /* 0x004792DD: jne 0x47932e */

L_004792DF:
    eax = esp + 0x10; /* 0x004792DF: lea eax, [esp + 0x10] */
    ecx = esp + 0x14; /* 0x004792E3: lea ecx, [esp + 0x14] */
    PUSH32(esp, eax); /* 0x004792E7: push eax */
    edx = esp + 0x20; /* 0x004792E8: lea edx, [esp + 0x20] */
    PUSH32(esp, ecx); /* 0x004792EC: push ecx */
    PUSH32(esp, edx); /* 0x004792ED: push edx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004792EE: push -1 */
    eax = esp + 0x118; /* 0x004792F0: lea eax, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004792F7: push 0 */
    PUSH32(esp, eax); /* 0x004792F9: push eax */
    ecx = esp + 0x98; /* 0x004792FA: lea ecx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479301: push esi */
    PUSH32(esp, ecx); /* 0x00479302: push ecx */
    MEM32(esp + 0x34) = 0xFFFFFFFFu; /* 0x00479303: mov dword ptr [esp + 0x34], 0xffffffff */
    RECOMP_CALL(sub_00409EB0); /* 0x0047930B: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    MEM32(esp + 0x40) = eax; /* 0x00479310: mov dword ptr [esp + 0x40], eax */
    edi = esp + 0x128; /* 0x00479314: lea edi, [esp + 0x128] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047931B: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047931E: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479320: add esp, 0x20 */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479323: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479325: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479327: dec ecx */
    _flag_k = FK_DEC;
    MEM32(esp + 0x14) = ecx; /* 0x00479328: mov dword ptr [esp + 0x14], ecx */
    goto L_0047935E; /* 0x0047932C: jmp 0x47935e */

L_0047932E:
    edx = esp + 0x10; /* 0x0047932E: lea edx, [esp + 0x10] */
    eax = esp + 0x14; /* 0x00479332: lea eax, [esp + 0x14] */
    PUSH32(esp, edx); /* 0x00479336: push edx */
    ecx = esp + 0x20; /* 0x00479337: lea ecx, [esp + 0x20] */
    PUSH32(esp, eax); /* 0x0047933B: push eax */
    PUSH32(esp, ecx); /* 0x0047933C: push ecx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x0047933D: push -1 */
    edx = esp + 0x118; /* 0x0047933F: lea edx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x00479346: push 0 */
    PUSH32(esp, edx); /* 0x00479348: push edx */
    eax = esp + 0x98; /* 0x00479349: lea eax, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479350: push esi */
    PUSH32(esp, eax); /* 0x00479351: push eax */
    RECOMP_CALL(sub_00409EB0); /* 0x00479352: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479357: add esp, 0x20 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = eax; /* 0x0047935A: mov dword ptr [esp + 0x20], eax */

L_0047935E:
    eax = MEM32(esp + 0x10); /* 0x0047935E: mov eax, dword ptr [esp + 0x10] */
    /* cmp eax, ebp */ /* 0x00479362: cmp eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ebp);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00479378; /* 0x00479364: je 0x479378 */

L_00479366:
    /* test eax, eax */ /* 0x00479366: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_00479372; /* 0x00479368: jge 0x479372 */

L_0047936A:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(eax);
    _cf = (eax) != 0;
    eax = (uint32_t)(-(int32_t)eax); /* 0x0047936A: neg eax */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = eax; /* 0x0047936C: mov dword ptr [esp + 0x10], eax */
    goto L_00479378; /* 0x00479370: jmp 0x479378 */

L_00479372:
    MEM32(ebx + 0x5AD4A4) = eax; /* 0x00479372: mov dword ptr [ebx + 0x5ad4a4], eax */

L_00479378:
    ecx = esp + 0x80; /* 0x00479378: lea ecx, [esp + 0x80] */
    edx = esp + 0x108; /* 0x0047937F: lea edx, [esp + 0x108] */
    PUSH32(esp, ecx); /* 0x00479386: push ecx */
    PUSH32(esp, edx); /* 0x00479387: push edx */
    RECOMP_CALL(sub_004096B0); /* 0x00479388: call 0x4096b0 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esi + 0x4); /* 0x0047938D: mov eax, dword ptr [esi + 4] */
    edi = MEM32(esi + 0x24); /* 0x00479390: mov edi, dword ptr [esi + 0x24] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00479393: add esp, 8 */
    _flag_k = FK_ADD;
    ebx = MEM32(eax + 0x8); /* 0x00479396: mov ebx, dword ptr [eax + 8] */
    SET_LO8(eax, MEM8(0x4A63A4)); /* 0x00479399: mov al, byte ptr [0x4a63a4] */
    /* test LO8(eax), LO8(eax) */ /* 0x0047939E: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047948C; /* 0x004793A0: je 0x47948c */

L_004793A6:
    ecx = MEM32(0x5AE400); /* 0x004793A6: mov ecx, dword ptr [0x5ae400] */
    edx = MEM32(0x5AE3FC); /* 0x004793AC: mov edx, dword ptr [0x5ae3fc] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004793B2: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x50) = ecx; /* 0x004793B4: mov dword ptr [esp + 0x50], ecx */
    MEM32(esp + 0x54) = eax; /* 0x004793B8: mov dword ptr [esp + 0x54], eax */
    PUSH32(esp, esi); /* 0x004793BC: push esi */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793BD: fild qword ptr [esp + 0x54] */
    MEM32(esp + 0x54) = edx; /* 0x004793C1: mov dword ptr [esp + 0x54], edx */
    MEM32(esp + 0x58) = eax; /* 0x004793C5: mov dword ptr [esp + 0x58], eax */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793C9: fild qword ptr [esp + 0x54] */
    fp_xch(1); /* 0x004793CD: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA6C), 1); /* 0x004793CF: fmul dword ptr [0x49fa6c] */
    fp_xch(1); /* 0x004793D5: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA70), 1); /* 0x004793D7: fmul dword ptr [0x49fa70] */
    fp_xch(1); /* 0x004793DD: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x1C) = _v; } /* 0x004793DF: fstp dword ptr [esp + 0x1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x50) = _v; } /* 0x004793E3: fstp dword ptr [esp + 0x50] */
    RECOMP_CALL(sub_0045CD40); /* 0x004793E7: call 0x45cd40 */
    RECOMP_FLAGS_IN();
    fp_push((double)(int32_t)MEM32(esp + 0x64)); /* 0x004793EC: fild dword ptr [esp + 0x64] */
    fp_push((double)(int32_t)MEM32(esp + 0x6C)); /* 0x004793F0: fild dword ptr [esp + 0x6c] */
    SET_LO8(eax, MEM8(esp + 0xB0)); /* 0x004793F4: mov al, byte ptr [esp + 0xb0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004793FB: add esp, 4 */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x63u */ /* 0x004793FE: cmp al, 0x63 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x63u) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479400: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x00479406: fxch st(1) */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479408: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x0047940E: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x3C) = _v; } /* 0x00479410: fstp dword ptr [esp + 0x3c] */
    ecx = MEM32(esp + 0x3C); /* 0x00479414: mov ecx, dword ptr [esp + 0x3c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x28) = _v; } /* 0x00479418: fstp dword ptr [esp + 0x28] */
    eax = MEM32(esp + 0x28); /* 0x0047941C: mov eax, dword ptr [esp + 0x28] */
    PUSH32(esp, eax); /* 0x00479420: push eax */
    PUSH32(esp, ecx); /* 0x00479421: push ecx */
    if (CMP_NE(_flag_a, _flag_b)) goto L_00479456; /* 0x00479422: jne 0x479456 */

L_00479424:
    edx = esp + 0x48; /* 0x00479424: lea edx, [esp + 0x48] */
    PUSH32(esp, 0x3F000000u); /* 0x00479428: push 0x3f000000 */
    PUSH32(esp, edx); /* 0x0047942D: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x0047942E: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x00479433: call 0x423490 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(esp + 0x94)); /* 0x00479438: fld dword ptr [esp + 0x94] */
    _st[0] *= (double)*(float*)ADDR(0x49FA64); /* 0x0047943F: fmul dword ptr [0x49fa64] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479445: add esp, 0x14 */
    _flag_k = FK_ADD;
    _st[0] = (double)*(float*)ADDR(esp + 0x40) - _st[0]; /* 0x00479448: fsubr dword ptr [esp + 0x40] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x18); /* 0x0047944C: fmul dword ptr [esp + 0x18] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x40) = _v; } /* 0x00479450: fstp dword ptr [esp + 0x40] */
    goto L_00479476; /* 0x00479454: jmp 0x479476 */

L_00479456:
    fp_push((double)(int32_t)MEM32(esp + 0x60)); /* 0x00479456: fild dword ptr [esp + 0x60] */
    PUSH32(esp, ecx); /* 0x0047945A: push ecx */
    edx = esp + 0x4C; /* 0x0047945B: lea edx, [esp + 0x4c] */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x0047945F: fmul dword ptr [0x49fa74] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x00479465: fstp dword ptr [esp] */
    PUSH32(esp, edx); /* 0x00479468: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x00479469: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x0047946E: call 0x423490 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479473: add esp, 0x14 */
    _flag_k = FK_ADD;

L_00479476:
    eax = MEM32(esp + 0x18); /* 0x00479476: mov eax, dword ptr [esp + 0x18] */
    ecx = MEM32(esp + 0x4C); /* 0x0047947A: mov ecx, dword ptr [esp + 0x4c] */
    MEM32(edi) = 4; /* 0x0047947E: mov dword ptr [edi], 4 */
    MEM32(edi + 0x34) = eax; /* 0x00479484: mov dword ptr [edi + 0x34], eax */
    MEM32(edi + 0x54) = ecx; /* 0x00479487: mov dword ptr [edi + 0x54], ecx */
    goto L_004794AD; /* 0x0047948A: jmp 0x4794ad */

L_0047948C:
    PUSH32(esp, esi); /* 0x0047948C: push esi */
    RECOMP_CALL(sub_0045CD80); /* 0x0047948D: call 0x45cd80 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x50); /* 0x00479492: mov edx, dword ptr [esp + 0x50] */
    eax = MEM32(esp + 0x60); /* 0x00479496: mov eax, dword ptr [esp + 0x60] */
    ecx = MEM32(esp + 0x54); /* 0x0047949A: mov ecx, dword ptr [esp + 0x54] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0047949E: add esp, 4 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x40) = edx; /* 0x004794A1: mov dword ptr [esp + 0x40], edx */
    MEM32(esp + 0x44) = eax; /* 0x004794A5: mov dword ptr [esp + 0x44], eax */
    MEM32(esp + 0x48) = ecx; /* 0x004794A9: mov dword ptr [esp + 0x48], ecx */

L_004794AD:
    edx = esp + 0x40; /* 0x004794AD: lea edx, [esp + 0x40] */
    PUSH32(esp, edx); /* 0x004794B1: push edx */
    PUSH32(esp, edi); /* 0x004794B2: push edi */
    RECOMP_CALL(sub_004475D0); /* 0x004794B3: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x004794B8: add esp, 8 */
    _flag_k = FK_ADD;
    /* test ebx, ebx */ /* 0x004794BB: test ebx, ebx */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ebx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_004794D7; /* 0x004794BD: je 0x4794d7 */

L_004794BF:
    PUSH32(esp, ebx); /* 0x004794BF: push ebx */
    RECOMP_CALL(sub_004457C0); /* 0x004794C0: call 0x4457c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794C5: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x40; /* 0x004794C8: lea ecx, [esp + 0x40] */
    PUSH32(esp, ecx); /* 0x004794CC: push ecx */
    PUSH32(esp, esi); /* 0x004794CD: push esi */
    PUSH32(esp, eax); /* 0x004794CE: push eax */
    RECOMP_CALL(sub_00433D90); /* 0x004794CF: call 0x433d90 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004794D4: add esp, 0xc */
    _flag_k = FK_ADD;

L_004794D7:
    PUSH32(esp, esi); /* 0x004794D7: push esi */
    RECOMP_CALL(sub_0045D3C0); /* 0x004794D8: call 0x45d3c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794DD: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, esi); /* 0x004794E0: push esi */
    RECOMP_CALL(sub_00410560); /* 0x004794E1: call 0x410560 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x14); /* 0x004794E6: mov edx, dword ptr [esp + 0x14] */
    ebp = MEM32(esp + 0x28); /* 0x004794EA: mov ebp, dword ptr [esp + 0x28] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794EE: add esp, 4 */
    _flag_k = FK_ADD;
    goto L_0047963C; /* 0x004794F1: jmp 0x47963c */

L_004794F6:
    eax = ebp; /* 0x004794F6: mov eax, ebp */
    ecx = MEM32(0x5AE30C); /* 0x004794F8: mov ecx, dword ptr [0x5ae30c] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x004794FE: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    ebx = eax + eax * 4; /* 0x00479503: lea ebx, [eax + eax*4] */
    if (2u) _cf = (((ebx) >> 30) & 1u); /* 0x00479506: shl ebx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ebx << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ebx = ebx << 2u; /* 0x00479506: shl ebx, 2 */
    edi = MEM32(ebx + 0x5AD4A8); /* 0x00479509: mov edi, dword ptr [ebx + 0x5ad4a8] */
    SET_LO8(eax, MEM8(ebx + 0x5AD4A0)); /* 0x0047950F: mov al, byte ptr [ebx + 0x5ad4a0] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - edi; /* 0x00479515: sub ecx, edi */
    _flag_k = FK_CMP;
    MEM8(esp + 0x1C) = (uint8_t)(LO8(eax)); /* 0x00479517: mov byte ptr [esp + 0x1c], al */
    /* cmp ecx, edx */ /* 0x0047951B: cmp ecx, edx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_B(_flag_a, _flag_b)) goto L_004795D6; /* 0x0047951D: jb 0x4795d6 */

L_00479523:
    edi = MEM32(ebx + 0x5AD4A4); /* 0x00479523: mov edi, dword ptr [ebx + 0x5ad4a4] */
    edx = edi; /* 0x00479529: mov edx, edi */
    MEM32(esp + 0x18) = edi; /* 0x0047952B: mov dword ptr [esp + 0x18], edi */
    /* test edi, edi */ /* 0x0047952F: test edi, edi */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(edi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x10) = edx; /* 0x00479531: mov dword ptr [esp + 0x10], edx */
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004796BF; /* 0x00479535: jne 0x4796bf */

L_0047953B:
    edi = esp + 0x108; /* 0x0047953B: lea edi, [esp + 0x108] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x00479542: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479545: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479547: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479549: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x0047954B: dec ecx */
    _flag_k = FK_DEC;
    /* cmp MEM16(esp + 0x14), LO16(ecx) */ /* 0x0047954C: cmp word ptr [esp + 0x14], cx */
    _flag_a = (uint32_t)(MEM16(esp + 0x14)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    if (CMP_GE(_flag_a, _flag_b)) goto L_004795A3; /* 0x00479551: jge 0x4795a3 */

L_00479553:
    /* test edx, edx */ /* 0x00479553: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004795A3; /* 0x00479555: jne 0x4795a3 */

L_00479557:
    edx = esp + 0x10; /* 0x00479557: lea edx, [esp + 0x10] */
    eax = esp + 0x14; /* 0x0047955B: lea eax, [esp + 0x14] */
    PUSH32(esp, edx); /* 0x0047955F: push edx */
    ecx = esp + 0x20; /* 0x00479560: lea ecx, [esp + 0x20] */
    PUSH32(esp, eax); /* 0x00479564: push eax */
    PUSH32(esp, ecx); /* 0x00479565: push ecx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x00479566: push -1 */
    edx = esp + 0x118; /* 0x00479568: lea edx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x0047956F: push 0 */
    PUSH32(esp, edx); /* 0x00479571: push edx */
    eax = esp + 0x98; /* 0x00479572: lea eax, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479579: push esi */
    PUSH32(esp, eax); /* 0x0047957A: push eax */
    RECOMP_CALL(sub_00409EB0); /* 0x0047957B: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    MEM32(esp + 0x40) = eax; /* 0x00479580: mov dword ptr [esp + 0x40], eax */
    edi = esp + 0x128; /* 0x00479584: lea edi, [esp + 0x128] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047958B: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047958E: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479590: add esp, 0x20 */
    _flag_k = FK_ADD;
    edx = MEM32(esp + 0x10); /* 0x00479593: mov edx, dword ptr [esp + 0x10] */
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479597: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479599: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x0047959B: dec ecx */
    _flag_k = FK_DEC;
    /* cmp MEM16(esp + 0x14), LO16(ecx) */ /* 0x0047959C: cmp word ptr [esp + 0x14], cx */
    _flag_a = (uint32_t)(MEM16(esp + 0x14)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    if (CMP_L(_flag_a, _flag_b)) goto L_00479553; /* 0x004795A1: jl 0x479553 */

L_004795A3:
    edi = MEM32(esp + 0x18); /* 0x004795A3: mov edi, dword ptr [esp + 0x18] */

L_004795A7:
    eax = MEM32(0x5AE30C); /* 0x004795A7: mov eax, dword ptr [0x5ae30c] */
    /* cmp edx, edi */ /* 0x004795AC: cmp edx, edi */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795AE: mov dword ptr [ebx + 0x5ad4a8], eax */
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004795CE; /* 0x004795B4: je 0x4795ce */

L_004795B6:
    /* test edx, edx */ /* 0x004795B6: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_004795C8; /* 0x004795B8: jge 0x4795c8 */

L_004795BA:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(edx);
    _cf = (edx) != 0;
    edx = (uint32_t)(-(int32_t)edx); /* 0x004795BA: neg edx */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = edx; /* 0x004795BC: mov dword ptr [esp + 0x10], edx */
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795C0: mov dword ptr [ebx + 0x5ad4a8], eax */
    goto L_0047963C; /* 0x004795C6: jmp 0x47963c */

L_004795C8:
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x004795C8: mov dword ptr [ebx + 0x5ad4a4], edx */

L_004795CE:
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795CE: mov dword ptr [ebx + 0x5ad4a8], eax */
    goto L_0047963C; /* 0x004795D4: jmp 0x47963c */

L_004795D6:
    eax = MEM32(esp + 0x20); /* 0x004795D6: mov eax, dword ptr [esp + 0x20] */
    /* test eax, eax */ /* 0x004795DA: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047963C; /* 0x004795DC: je 0x47963c */

L_004795DE:
    edi = MEM32(ebx + 0x5AD4A4); /* 0x004795DE: mov edi, dword ptr [ebx + 0x5ad4a4] */
    eax = esp + 0x18; /* 0x004795E4: lea eax, [esp + 0x18] */
    ecx = esp + 0x14; /* 0x004795E8: lea ecx, [esp + 0x14] */
    PUSH32(esp, eax); /* 0x004795EC: push eax */
    edx = esp + 0x20; /* 0x004795ED: lea edx, [esp + 0x20] */
    PUSH32(esp, ecx); /* 0x004795F1: push ecx */
    PUSH32(esp, edx); /* 0x004795F2: push edx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004795F3: push -1 */
    eax = esp + 0x118; /* 0x004795F5: lea eax, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004795FC: push 0 */
    PUSH32(esp, eax); /* 0x004795FE: push eax */
    ecx = esp + 0x98; /* 0x004795FF: lea ecx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479606: push esi */
    PUSH32(esp, ecx); /* 0x00479607: push ecx */
    MEM32(esp + 0x38) = edi; /* 0x00479608: mov dword ptr [esp + 0x38], edi */
    RECOMP_CALL(sub_00409EB0); /* 0x0047960C: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x38); /* 0x00479611: mov edx, dword ptr [esp + 0x38] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479615: add esp, 0x20 */
    _flag_k = FK_ADD;
    /* cmp edx, edi */ /* 0x00479618: cmp edx, edi */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(esp + 0x20) = eax; /* 0x0047961A: mov dword ptr [esp + 0x20], eax */
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00479638; /* 0x0047961E: je 0x479638 */

L_00479620:
    /* test edx, edx */ /* 0x00479620: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_0047962C; /* 0x00479622: jge 0x47962c */

L_00479624:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(edx);
    _cf = (edx) != 0;
    edx = (uint32_t)(-(int32_t)edx); /* 0x00479624: neg edx */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = edx; /* 0x00479626: mov dword ptr [esp + 0x10], edx */
    goto L_0047963C; /* 0x0047962A: jmp 0x47963c */

L_0047962C:
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x0047962C: mov dword ptr [ebx + 0x5ad4a4], edx */
    MEM32(esp + 0x10) = edx; /* 0x00479632: mov dword ptr [esp + 0x10], edx */
    goto L_0047963C; /* 0x00479636: jmp 0x47963c */

L_00479638:
    edx = MEM32(esp + 0x10); /* 0x00479638: mov edx, dword ptr [esp + 0x10] */

L_0047963C:
    ecx = MEM32(esp + 0x1C); /* 0x0047963C: mov ecx, dword ptr [esp + 0x1c] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(0xFFu);
    ebp = ebp & 0xFFu; /* 0x00479640: and ebp, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = ebp; /* 0x00479646: mov eax, ebp */
    edi = MEM32(esp + 0x20); /* 0x00479648: mov edi, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(0xFFu);
    ecx = ecx & 0xFFu; /* 0x0047964C: and ecx, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x2C) = edx; /* 0x00479652: mov dword ptr [esp + 0x2c], edx */
    eax = eax + eax * 4; /* 0x00479656: lea eax, [eax + eax*4] */
    esi = 6; /* 0x00479659: mov esi, 6 */
    if (2u) _cf = (((eax) >> 30) & 1u); /* 0x0047965E: shl eax, 2 */
    if (2u) { _flag_a = recomp_flags_pack((eax << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 2u; /* 0x0047965E: shl eax, 2 */
    edx = esp + 0x2C; /* 0x00479661: lea edx, [esp + 0x2c] */
    MEM32(esp + 0x38) = esi; /* 0x00479665: mov dword ptr [esp + 0x38], esi */
    MEM32(eax + 0x5AD4A0) = ecx; /* 0x00479669: mov dword ptr [eax + 0x5ad4a0], ecx */
    SET_LO16(ecx, MEM16(esp + 0x14)); /* 0x0047966F: mov cx, word ptr [esp + 0x14] */
    MEM32(eax + 0x5AD4AC) = edi; /* 0x00479674: mov dword ptr [eax + 0x5ad4ac], edi */
    MEM16(eax + 0x5AD4B0) = (uint16_t)(LO16(ecx)); /* 0x0047967A: mov word ptr [eax + 0x5ad4b0], cx */
    eax = MEM32(esp + 0x364); /* 0x00479681: mov eax, dword ptr [esp + 0x364] */
    PUSH32(esp, edx); /* 0x00479688: push edx */
    ecx = MEM32(eax + 0x4); /* 0x00479689: mov ecx, dword ptr [eax + 4] */
    edx = MEM32(ecx + 0xC); /* 0x0047968C: mov edx, dword ptr [ecx + 0xc] */
    ecx = MEM32(esp + 0x68); /* 0x0047968F: mov ecx, dword ptr [esp + 0x68] */
    eax = MEM32(edx); /* 0x00479693: mov eax, dword ptr [edx] */
    PUSH32(esp, eax); /* 0x00479695: push eax */
    PUSH32(esp, 0); /* 0x00479696: push 0 */
    PUSH32(esp, ecx); /* 0x00479698: push ecx */
    RECOMP_CALL(sub_00485190); /* 0x00479699: call 0x485190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x37C); /* 0x0047969E: mov eax, dword ptr [esp + 0x37c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004796A5: add esp, 0x10 */
    _flag_k = FK_ADD;
    MEM32(eax) = edi; /* 0x004796A8: mov dword ptr [eax], edi */
    MEM32(eax + 0xC) = esi; /* 0x004796AA: mov dword ptr [eax + 0xc], esi */
    eax = MEM32(esp + 0x368); /* 0x004796AD: mov eax, dword ptr [esp + 0x368] */
    edi = POP32_VAL(esp); /* 0x004796B4: pop edi */
    esi = POP32_VAL(esp); /* 0x004796B5: pop esi */
    ebp = POP32_VAL(esp); /* 0x004796B6: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004796B7: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x350u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x350u; /* 0x004796B8: add esp, 0x350 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004796BE: ret  */

L_004796BF:
    ecx = esp + 0x10; /* 0x004796BF: lea ecx, [esp + 0x10] */
    edx = esp + 0x14; /* 0x004796C3: lea edx, [esp + 0x14] */
    PUSH32(esp, ecx); /* 0x004796C7: push ecx */
    eax = esp + 0x20; /* 0x004796C8: lea eax, [esp + 0x20] */
    PUSH32(esp, edx); /* 0x004796CC: push edx */
    PUSH32(esp, eax); /* 0x004796CD: push eax */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004796CE: push -1 */
    ecx = esp + 0x118; /* 0x004796D0: lea ecx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004796D7: push 0 */
    PUSH32(esp, ecx); /* 0x004796D9: push ecx */
    edx = esp + 0x98; /* 0x004796DA: lea edx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x004796E1: push esi */
    PUSH32(esp, edx); /* 0x004796E2: push edx */
    RECOMP_CALL(sub_00409EB0); /* 0x004796E3: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x30); /* 0x004796E8: mov edx, dword ptr [esp + 0x30] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x004796EC: add esp, 0x20 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = eax; /* 0x004796EF: mov dword ptr [esp + 0x20], eax */
    goto L_004795A7; /* 0x004796F3: jmp 0x4795a7 */

}

void sub_00478FF0(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x00478FF0u);

L_00478FF0:
    SET_LO8(ecx, MEM8(ebp)); /* 0x00478FF0: mov cl, byte ptr [ebp] */
    /* cmp LO8(ecx), 0x2Fu */ /* 0x00478FF3: cmp cl, 0x2f */
    _flag_a = (uint32_t)(LO8(ecx)) << 24; _flag_b = (uint32_t)(0x2Fu) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004790F7; /* 0x00478FF6: jne 0x4790f7 */

L_00478FFC:
    /* cmp MEM8(ebp + 0x1), 0x25u */ /* 0x00478FFC: cmp byte ptr [ebp + 1], 0x25 */
    _flag_a = (uint32_t)(MEM8(ebp + 0x1)) << 24; _flag_b = (uint32_t)(0x25u) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004790F7; /* 0x00479000: jne 0x4790f7 */

L_00479006:
    eax = (int32_t)(int8_t)MEM8(ebp + 0x2); /* 0x00479006: movsx eax, byte ptr [ebp + 2] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFFFFFBAu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    eax = eax + 0xFFFFFFBAu; /* 0x0047900A: add eax, -0x46 */
    _flag_k = FK_ADD;
    /* cmp eax, 0x23u */ /* 0x0047900D: cmp eax, 0x23 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0x23u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_A(_flag_a, _flag_b)) goto L_004790F7; /* 0x00479010: ja 0x4790f7 */

L_00479016:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    edx = 0; /* 0x00479016: xor edx, edx */
    _cf = 0;
    _flag_k = FK_TEST;
    SET_LO8(edx, MEM8(eax + 0x479744)); /* 0x00479018: mov dl, byte ptr [eax + 0x479744] */
    { uint32_t _jt = MEM32(edx * 4 + 0x479730); /* 0x0047901E: jmp dword ptr [edx*4 + 0x479730] */
    switch (_jt) {
    case 0x00479025u: goto L_00479025;
    case 0x0047908Au: goto L_0047908A;
    case 0x004790F7u: goto L_004790F7;
    default: RECOMP_ITAIL(_jt); return;
    } }

L_00479025:
    eax = ebp + 0x3; /* 0x00479025: lea eax, [ebp + 3] */
    PUSH32(esp, eax); /* 0x00479028: push eax */
    RECOMP_CALL(sub_004610A8); /* 0x00479029: call 0x4610a8 */
    RECOMP_FLAGS_IN();
    edx = MEM32(eax * 4 + 0x596D00); /* 0x0047902E: mov edx, dword ptr [eax*4 + 0x596d00] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479035: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x6C; /* 0x00479038: lea ecx, [esp + 0x6c] */
    PUSH32(esp, 0xAu); /* 0x0047903C: push 0xa */
    PUSH32(esp, ecx); /* 0x0047903E: push ecx */
    PUSH32(esp, edx); /* 0x0047903F: push edx */
    RECOMP_CALL(sub_0049B3A0); /* 0x00479040: call 0x49b3a0 */
    RECOMP_FLAGS_IN();
    edi = esp + 0x78; /* 0x00479045: lea edi, [esp + 0x78] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x00479049: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047904C: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0047904E: add esp, 0xc */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479051: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479053: not ecx */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ecx; /* 0x00479055: sub edi, ecx */
    _flag_k = FK_CMP;
    eax = ecx; /* 0x00479057: mov eax, ecx */
    esi = edi; /* 0x00479059: mov esi, edi */
    edi = ebx; /* 0x0047905B: mov edi, ebx */
    if (2u) _cf = (((ecx) >> 1) & 1u); /* 0x0047905D: shr ecx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ecx >> 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 2u; /* 0x0047905D: shr ecx, 2 */
    { uint32_t _b = ecx * 4u; /* 0x00479060: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    ecx = eax; /* 0x00479062: mov ecx, eax */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479064: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    ecx = ecx & 3; /* 0x00479066: and ecx, 3 */
    _cf = 0;
    _flag_k = FK_TEST;
    { uint32_t _b = ecx * 1u; /* 0x00479069: rep movsb byte ptr es:[edi], byte ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 1u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    edi = esp + 0x6C; /* 0x0047906B: lea edi, [esp + 0x6c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047906F: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479072: repne scasb al, byte ptr es:[edi] */
    SET_LO8(eax, MEM8(ebp)); /* 0x00479074: mov al, byte ptr [ebp] */
    ecx = ~ecx; /* 0x00479077: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479079: dec ecx */
    _flag_k = FK_DEC;
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ebx = ebx + ecx; /* 0x0047907A: add ebx, ecx */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x3Au */ /* 0x0047907C: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004790FA; /* 0x0047907E: je 0x4790fa */

L_00479080:
    SET_LO8(eax, MEM8(ebp + 0x1)); /* 0x00479080: mov al, byte ptr [ebp + 1] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(1);
    ebp = ebp + 1; /* 0x00479083: inc ebp */
    _flag_k = FK_INC;
    /* cmp LO8(eax), 0x3Au */ /* 0x00479084: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_00479080; /* 0x00479086: jne 0x479080 */

L_00479088:
    goto L_004790FA; /* 0x00479088: jmp 0x4790fa */

L_0047908A:
    ecx = ebp + 0x3; /* 0x0047908A: lea ecx, [ebp + 3] */
    PUSH32(esp, ecx); /* 0x0047908D: push ecx */
    RECOMP_CALL(sub_004610A8); /* 0x0047908E: call 0x4610a8 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(eax * 4 + 0x596BE0)); /* 0x00479093: fld dword ptr [eax*4 + 0x596be0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0047909A: add esp, 4 */
    _flag_k = FK_ADD;
    edx = esp + 0x6C; /* 0x0047909D: lea edx, [esp + 0x6c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esp = esp - 8; /* 0x004790A1: sub esp, 8 */
    _flag_k = FK_CMP;
    { double _v = fp_pop(); *(double*)ADDR(esp) = _v; } /* 0x004790A4: fstp qword ptr [esp] */
    PUSH32(esp, 0x004A640Cu); /* 0x004790A7: push 0x4a640c */
    PUSH32(esp, edx); /* 0x004790AC: push edx */
    RECOMP_CALL(sub_004610AE); /* 0x004790AD: call 0x4610ae */
    RECOMP_FLAGS_IN();
    edi = esp + 0x7C; /* 0x004790B2: lea edi, [esp + 0x7c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x004790B6: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004790B9: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004790BB: add esp, 0x10 */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x004790BE: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x004790C0: not ecx */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ecx; /* 0x004790C2: sub edi, ecx */
    _flag_k = FK_CMP;
    eax = ecx; /* 0x004790C4: mov eax, ecx */
    esi = edi; /* 0x004790C6: mov esi, edi */
    edi = ebx; /* 0x004790C8: mov edi, ebx */
    if (2u) _cf = (((ecx) >> 1) & 1u); /* 0x004790CA: shr ecx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ecx >> 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 2u; /* 0x004790CA: shr ecx, 2 */
    { uint32_t _b = ecx * 4u; /* 0x004790CD: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    ecx = eax; /* 0x004790CF: mov ecx, eax */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004790D1: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    ecx = ecx & 3; /* 0x004790D3: and ecx, 3 */
    _cf = 0;
    _flag_k = FK_TEST;
    { uint32_t _b = ecx * 1u; /* 0x004790D6: rep movsb byte ptr es:[edi], byte ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 1u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    edi = esp + 0x6C; /* 0x004790D8: lea edi, [esp + 0x6c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x004790DC: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x004790DF: repne scasb al, byte ptr es:[edi] */
    SET_LO8(eax, MEM8(ebp)); /* 0x004790E1: mov al, byte ptr [ebp] */
    ecx = ~ecx; /* 0x004790E4: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x004790E6: dec ecx */
    _flag_k = FK_DEC;
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ebx = ebx + ecx; /* 0x004790E7: add ebx, ecx */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x3Au */ /* 0x004790E9: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004790FA; /* 0x004790EB: je 0x4790fa */

L_004790ED:
    SET_LO8(eax, MEM8(ebp + 0x1)); /* 0x004790ED: mov al, byte ptr [ebp + 1] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(1);
    ebp = ebp + 1; /* 0x004790F0: inc ebp */
    _flag_k = FK_INC;
    /* cmp LO8(eax), 0x3Au */ /* 0x004790F1: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004790ED; /* 0x004790F3: jne 0x4790ed */

L_004790F5:
    goto L_004790FA; /* 0x004790F5: jmp 0x4790fa */

L_004790F7:
    MEM8(ebx) = (uint8_t)(LO8(ecx)); /* 0x004790F7: mov byte ptr [ebx], cl */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(1);
    ebx = ebx + 1; /* 0x004790F9: inc ebx */
    _flag_k = FK_INC;

L_004790FA:
    SET_LO8(eax, MEM8(ebp + 0x1)); /* 0x004790FA: mov al, byte ptr [ebp + 1] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(1);
    ebp = ebp + 1; /* 0x004790FD: inc ebp */
    _flag_k = FK_INC;
    /* test LO8(eax), LO8(eax) */ /* 0x004790FE: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_NZ(_flag_a, _flag_b)) goto L_00478FF0; /* 0x00479100: jne 0x478ff0 */

L_00479106:
    eax = MEM32(esp + 0x368); /* 0x00479106: mov eax, dword ptr [esp + 0x368] */
    edx = esp + 0x2C; /* 0x0047910D: lea edx, [esp + 0x2c] */
    MEM8(ebx) = (uint8_t)(0); /* 0x00479111: mov byte ptr [ebx], 0 */
    PUSH32(esp, edx); /* 0x00479114: push edx */
    SET_LO8(ecx, MEM8(eax)); /* 0x00479115: mov cl, byte ptr [eax] */
    PUSH32(esp, eax); /* 0x00479117: push eax */
    eax = MEM32(esp + 0x36C); /* 0x00479118: mov eax, dword ptr [esp + 0x36c] */
    MEM8(esp + 0x6C) = (uint8_t)(LO8(ecx)); /* 0x0047911F: mov byte ptr [esp + 0x6c], cl */
    PUSH32(esp, eax); /* 0x00479123: push eax */
    RECOMP_CALL(sub_00484520); /* 0x00479124: call 0x484520 */
    RECOMP_FLAGS_IN();
    esi = MEM32(esp + 0x34); /* 0x00479129: mov esi, dword ptr [esp + 0x34] */
    edx = MEM32(esp + 0x38); /* 0x0047912D: mov edx, dword ptr [esp + 0x38] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00479131: add esp, 0xc */
    _flag_k = FK_ADD;
    MEM32(esp + 0x368) = eax; /* 0x00479134: mov dword ptr [esp + 0x368], eax */
    /* test esi, esi */ /* 0x0047913B: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x10) = edx; /* 0x0047913D: mov dword ptr [esp + 0x10], edx */
    if (TEST_Z(_flag_a, _flag_b)) goto L_004791BE; /* 0x00479141: je 0x4791be */

L_00479143:
    PUSH32(esp, esi); /* 0x00479143: push esi */
    RECOMP_CALL(sub_0040A1B0); /* 0x00479144: call 0x40a1b0 */
    RECOMP_FLAGS_IN();
    MEM8(esp + 0x28) = (uint8_t)(LO8(eax)); /* 0x00479149: mov byte ptr [esp + 0x28], al */
    edi = esp + 0x10C; /* 0x0047914D: lea edi, [esp + 0x10c] */
    ebp = MEM32(esp + 0x28); /* 0x00479154: mov ebp, dword ptr [esp + 0x28] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479158: add esp, 4 */
    _flag_k = FK_ADD;
    eax = ebp; /* 0x0047915B: mov eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x0047915D: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = eax + eax * 4; /* 0x00479162: lea eax, [eax + eax*4] */
    if (2u) _cf = (((eax) >> 30) & 1u); /* 0x00479165: shl eax, 2 */
    if (2u) { _flag_a = recomp_flags_pack((eax << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 2u; /* 0x00479165: shl eax, 2 */
    SET_LO8(ecx, MEM8(eax + 0x5AD4A0)); /* 0x00479168: mov cl, byte ptr [eax + 0x5ad4a0] */
    SET_LO16(edx, MEM16(eax + 0x5AD4B0)); /* 0x0047916E: mov dx, word ptr [eax + 0x5ad4b0] */
    ebx = MEM32(eax + 0x5AD4AC); /* 0x00479175: mov ebx, dword ptr [eax + 0x5ad4ac] */
    MEM8(esp + 0x1C) = (uint8_t)(LO8(ecx)); /* 0x0047917B: mov byte ptr [esp + 0x1c], cl */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047917F: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479182: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479184: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479186: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479188: dec ecx */
    _flag_k = FK_DEC;
    MEM32(esp + 0x14) = edx; /* 0x00479189: mov dword ptr [esp + 0x14], edx */
    /* cmp LO16(edx), LO16(ecx) */ /* 0x0047918D: cmp dx, cx */
    _flag_a = (uint32_t)(LO16(edx)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    MEM32(esp + 0x20) = ebx; /* 0x00479190: mov dword ptr [esp + 0x20], ebx */
    if (CMP_L(_flag_a, _flag_b)) goto L_004791B8; /* 0x00479194: jl 0x4791b8 */

L_00479196:
    eax = MEM32(esp + 0x36C); /* 0x00479196: mov eax, dword ptr [esp + 0x36c] */
    MEM32(eax) = ebx; /* 0x0047919D: mov dword ptr [eax], ebx */
    MEM32(eax + 0xC) = 6; /* 0x0047919F: mov dword ptr [eax + 0xc], 6 */
    eax = MEM32(esp + 0x368); /* 0x004791A6: mov eax, dword ptr [esp + 0x368] */
    edi = POP32_VAL(esp); /* 0x004791AD: pop edi */
    esi = POP32_VAL(esp); /* 0x004791AE: pop esi */
    ebp = POP32_VAL(esp); /* 0x004791AF: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004791B0: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x350u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x350u; /* 0x004791B1: add esp, 0x350 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004791B7: ret  */

L_004791B8:
    edx = MEM32(esp + 0x10); /* 0x004791B8: mov edx, dword ptr [esp + 0x10] */
    goto L_004791C2; /* 0x004791BC: jmp 0x4791c2 */

L_004791BE:
    ebp = MEM32(esp + 0x24); /* 0x004791BE: mov ebp, dword ptr [esp + 0x24] */

L_004791C2:
    /* test esi, esi */ /* 0x004791C2: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004794F6; /* 0x004791C4: jne 0x4794f6 */

L_004791CA:
    esi = MEM32(esp + 0x18); /* 0x004791CA: mov esi, dword ptr [esp + 0x18] */
    MEM32(esp + 0x40) = 0x3F800000u; /* 0x004791CE: mov dword ptr [esp + 0x40], 0x3f800000 */
    /* test esi, esi */ /* 0x004791D6: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x44) = 0x3F800000u; /* 0x004791D8: mov dword ptr [esp + 0x44], 0x3f800000 */
    MEM32(esp + 0x48) = 0x3F800000u; /* 0x004791E0: mov dword ptr [esp + 0x48], 0x3f800000 */
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047963C; /* 0x004791E8: je 0x47963c */

L_004791EE:
    PUSH32(esp, esi); /* 0x004791EE: push esi */
    RECOMP_CALL(sub_0040C4A0); /* 0x004791EF: call 0x40c4a0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004791F4: add esp, 4 */
    _flag_k = FK_ADD;
    /* test LO8(eax), LO8(eax) */ /* 0x004791F7: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_00479638; /* 0x004791F9: je 0x479638 */

L_004791FF:
    edx = MEM32(esi + 0x4); /* 0x004791FF: mov edx, dword ptr [esi + 4] */
    eax = esp + 0xB0; /* 0x00479202: lea eax, [esp + 0xb0] */
    PUSH32(esp, eax); /* 0x00479209: push eax */
    esi = MEM32(edx + 0x4); /* 0x0047920A: mov esi, dword ptr [edx + 4] */
    RECOMP_CALL(sub_00445820); /* 0x0047920D: call 0x445820 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479212: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x40; /* 0x00479215: lea ecx, [esp + 0x40] */
    edx = esp + 0xB0; /* 0x00479219: lea edx, [esp + 0xb0] */
    PUSH32(esp, ecx); /* 0x00479220: push ecx */
    PUSH32(esp, edx); /* 0x00479221: push edx */
    RECOMP_CALL(sub_004475D0); /* 0x00479222: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(esp + 0x36C); /* 0x00479227: mov ecx, dword ptr [esp + 0x36c] */
    edx = MEM32(0x5AEEF0); /* 0x0047922E: mov edx, dword ptr [0x5aeef0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00479234: add esp, 8 */
    _flag_k = FK_ADD;
    eax = esp + 0xB0; /* 0x00479237: lea eax, [esp + 0xb0] */
    PUSH32(esp, eax); /* 0x0047923E: push eax */
    PUSH32(esp, 0); /* 0x0047923F: push 0 */
    PUSH32(esp, ecx); /* 0x00479241: push ecx */
    PUSH32(esp, edx); /* 0x00479242: push edx */
    PUSH32(esp, esi); /* 0x00479243: push esi */
    RECOMP_CALL(sub_0040C4E0); /* 0x00479244: call 0x40c4e0 */
    RECOMP_FLAGS_IN();
    esi = eax; /* 0x00479249: mov esi, eax */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x0047924B: add esp, 0x14 */
    _flag_k = FK_ADD;
    /* test esi, esi */ /* 0x0047924E: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00479638; /* 0x00479250: je 0x479638 */

L_00479256:
    eax = MEM32(esi + 0x4); /* 0x00479256: mov eax, dword ptr [esi + 4] */
    ebp = MEM32(esp + 0x10); /* 0x00479259: mov ebp, dword ptr [esp + 0x10] */
    ecx = MEM32(eax); /* 0x0047925D: mov ecx, dword ptr [eax] */
    MEM8(ecx + 0x8E) = (uint8_t)(1); /* 0x0047925F: mov byte ptr [ecx + 0x8e], 1 */
    RECOMP_CALL(sub_0040A1E0); /* 0x00479266: call 0x40a1e0 */
    RECOMP_FLAGS_IN();
    MEM8(esp + 0x24) = (uint8_t)(LO8(eax)); /* 0x0047926B: mov byte ptr [esp + 0x24], al */
    ecx = MEM32(0x5AE30C); /* 0x0047926F: mov ecx, dword ptr [0x5ae30c] */
    eax = MEM32(esp + 0x24); /* 0x00479275: mov eax, dword ptr [esp + 0x24] */
    edx = MEM32(esp + 0x10); /* 0x00479279: mov edx, dword ptr [esp + 0x10] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x0047927D: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    ebx = eax + eax * 4; /* 0x00479282: lea ebx, [eax + eax*4] */
    MEM32(eax * 4 + 0x5ACFA0) = esi; /* 0x00479285: mov dword ptr [eax*4 + 0x5acfa0], esi */
    if (2u) _cf = (((ebx) >> 30) & 1u); /* 0x0047928C: shl ebx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ebx << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ebx = ebx << 2u; /* 0x0047928C: shl ebx, 2 */
    MEM32(ebx + 0x5AD4A8) = ecx; /* 0x0047928F: mov dword ptr [ebx + 0x5ad4a8], ecx */
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x00479295: mov dword ptr [ebx + 0x5ad4a4], edx */
    /* cmp MEM32(esi), 2 */ /* 0x0047929B: cmp dword ptr [esi], 2 */
    _flag_a = (uint32_t)(MEM32(esi)); _flag_b = (uint32_t)(2);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004792A4; /* 0x0047929E: je 0x4792a4 */

L_004792A0:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004792A0: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    goto L_004792A7; /* 0x004792A2: jmp 0x4792a7 */

L_004792A4:
    eax = MEM32(esi + 0x4); /* 0x004792A4: mov eax, dword ptr [esi + 4] */

L_004792A7:
    ecx = MEM32(esp + 0x364); /* 0x004792A7: mov ecx, dword ptr [esp + 0x364] */
    MEM32(esp + 0x2C) = eax; /* 0x004792AE: mov dword ptr [esp + 0x2c], eax */
    eax = esp + 0x2C; /* 0x004792B2: lea eax, [esp + 0x2c] */
    MEM32(esp + 0x38) = 0xBu; /* 0x004792B6: mov dword ptr [esp + 0x38], 0xb */
    edx = MEM32(ecx + 0x4); /* 0x004792BE: mov edx, dword ptr [ecx + 4] */
    PUSH32(esp, eax); /* 0x004792C1: push eax */
    eax = MEM32(edx + 0xC); /* 0x004792C2: mov eax, dword ptr [edx + 0xc] */
    edx = MEM32(esp + 0x40); /* 0x004792C5: mov edx, dword ptr [esp + 0x40] */
    ecx = MEM32(eax); /* 0x004792C9: mov ecx, dword ptr [eax] */
    PUSH32(esp, ecx); /* 0x004792CB: push ecx */
    PUSH32(esp, 0); /* 0x004792CC: push 0 */
    PUSH32(esp, edx); /* 0x004792CE: push edx */
    RECOMP_CALL(sub_00485190); /* 0x004792CF: call 0x485190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x20); /* 0x004792D4: mov eax, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004792D8: add esp, 0x10 */
    _flag_k = FK_ADD;
    /* test eax, eax */ /* 0x004792DB: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_0047932E; /* 0x004792DD: jne 0x47932e */

L_004792DF:
    eax = esp + 0x10; /* 0x004792DF: lea eax, [esp + 0x10] */
    ecx = esp + 0x14; /* 0x004792E3: lea ecx, [esp + 0x14] */
    PUSH32(esp, eax); /* 0x004792E7: push eax */
    edx = esp + 0x20; /* 0x004792E8: lea edx, [esp + 0x20] */
    PUSH32(esp, ecx); /* 0x004792EC: push ecx */
    PUSH32(esp, edx); /* 0x004792ED: push edx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004792EE: push -1 */
    eax = esp + 0x118; /* 0x004792F0: lea eax, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004792F7: push 0 */
    PUSH32(esp, eax); /* 0x004792F9: push eax */
    ecx = esp + 0x98; /* 0x004792FA: lea ecx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479301: push esi */
    PUSH32(esp, ecx); /* 0x00479302: push ecx */
    MEM32(esp + 0x34) = 0xFFFFFFFFu; /* 0x00479303: mov dword ptr [esp + 0x34], 0xffffffff */
    RECOMP_CALL(sub_00409EB0); /* 0x0047930B: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    MEM32(esp + 0x40) = eax; /* 0x00479310: mov dword ptr [esp + 0x40], eax */
    edi = esp + 0x128; /* 0x00479314: lea edi, [esp + 0x128] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047931B: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047931E: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479320: add esp, 0x20 */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479323: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479325: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479327: dec ecx */
    _flag_k = FK_DEC;
    MEM32(esp + 0x14) = ecx; /* 0x00479328: mov dword ptr [esp + 0x14], ecx */
    goto L_0047935E; /* 0x0047932C: jmp 0x47935e */

L_0047932E:
    edx = esp + 0x10; /* 0x0047932E: lea edx, [esp + 0x10] */
    eax = esp + 0x14; /* 0x00479332: lea eax, [esp + 0x14] */
    PUSH32(esp, edx); /* 0x00479336: push edx */
    ecx = esp + 0x20; /* 0x00479337: lea ecx, [esp + 0x20] */
    PUSH32(esp, eax); /* 0x0047933B: push eax */
    PUSH32(esp, ecx); /* 0x0047933C: push ecx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x0047933D: push -1 */
    edx = esp + 0x118; /* 0x0047933F: lea edx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x00479346: push 0 */
    PUSH32(esp, edx); /* 0x00479348: push edx */
    eax = esp + 0x98; /* 0x00479349: lea eax, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479350: push esi */
    PUSH32(esp, eax); /* 0x00479351: push eax */
    RECOMP_CALL(sub_00409EB0); /* 0x00479352: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479357: add esp, 0x20 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = eax; /* 0x0047935A: mov dword ptr [esp + 0x20], eax */

L_0047935E:
    eax = MEM32(esp + 0x10); /* 0x0047935E: mov eax, dword ptr [esp + 0x10] */
    /* cmp eax, ebp */ /* 0x00479362: cmp eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ebp);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00479378; /* 0x00479364: je 0x479378 */

L_00479366:
    /* test eax, eax */ /* 0x00479366: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_00479372; /* 0x00479368: jge 0x479372 */

L_0047936A:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(eax);
    _cf = (eax) != 0;
    eax = (uint32_t)(-(int32_t)eax); /* 0x0047936A: neg eax */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = eax; /* 0x0047936C: mov dword ptr [esp + 0x10], eax */
    goto L_00479378; /* 0x00479370: jmp 0x479378 */

L_00479372:
    MEM32(ebx + 0x5AD4A4) = eax; /* 0x00479372: mov dword ptr [ebx + 0x5ad4a4], eax */

L_00479378:
    ecx = esp + 0x80; /* 0x00479378: lea ecx, [esp + 0x80] */
    edx = esp + 0x108; /* 0x0047937F: lea edx, [esp + 0x108] */
    PUSH32(esp, ecx); /* 0x00479386: push ecx */
    PUSH32(esp, edx); /* 0x00479387: push edx */
    RECOMP_CALL(sub_004096B0); /* 0x00479388: call 0x4096b0 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esi + 0x4); /* 0x0047938D: mov eax, dword ptr [esi + 4] */
    edi = MEM32(esi + 0x24); /* 0x00479390: mov edi, dword ptr [esi + 0x24] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00479393: add esp, 8 */
    _flag_k = FK_ADD;
    ebx = MEM32(eax + 0x8); /* 0x00479396: mov ebx, dword ptr [eax + 8] */
    SET_LO8(eax, MEM8(0x4A63A4)); /* 0x00479399: mov al, byte ptr [0x4a63a4] */
    /* test LO8(eax), LO8(eax) */ /* 0x0047939E: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047948C; /* 0x004793A0: je 0x47948c */

L_004793A6:
    ecx = MEM32(0x5AE400); /* 0x004793A6: mov ecx, dword ptr [0x5ae400] */
    edx = MEM32(0x5AE3FC); /* 0x004793AC: mov edx, dword ptr [0x5ae3fc] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004793B2: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x50) = ecx; /* 0x004793B4: mov dword ptr [esp + 0x50], ecx */
    MEM32(esp + 0x54) = eax; /* 0x004793B8: mov dword ptr [esp + 0x54], eax */
    PUSH32(esp, esi); /* 0x004793BC: push esi */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793BD: fild qword ptr [esp + 0x54] */
    MEM32(esp + 0x54) = edx; /* 0x004793C1: mov dword ptr [esp + 0x54], edx */
    MEM32(esp + 0x58) = eax; /* 0x004793C5: mov dword ptr [esp + 0x58], eax */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793C9: fild qword ptr [esp + 0x54] */
    fp_xch(1); /* 0x004793CD: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA6C), 1); /* 0x004793CF: fmul dword ptr [0x49fa6c] */
    fp_xch(1); /* 0x004793D5: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA70), 1); /* 0x004793D7: fmul dword ptr [0x49fa70] */
    fp_xch(1); /* 0x004793DD: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x1C) = _v; } /* 0x004793DF: fstp dword ptr [esp + 0x1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x50) = _v; } /* 0x004793E3: fstp dword ptr [esp + 0x50] */
    RECOMP_CALL(sub_0045CD40); /* 0x004793E7: call 0x45cd40 */
    RECOMP_FLAGS_IN();
    fp_push((double)(int32_t)MEM32(esp + 0x64)); /* 0x004793EC: fild dword ptr [esp + 0x64] */
    fp_push((double)(int32_t)MEM32(esp + 0x6C)); /* 0x004793F0: fild dword ptr [esp + 0x6c] */
    SET_LO8(eax, MEM8(esp + 0xB0)); /* 0x004793F4: mov al, byte ptr [esp + 0xb0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004793FB: add esp, 4 */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x63u */ /* 0x004793FE: cmp al, 0x63 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x63u) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479400: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x00479406: fxch st(1) */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479408: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x0047940E: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x3C) = _v; } /* 0x00479410: fstp dword ptr [esp + 0x3c] */
    ecx = MEM32(esp + 0x3C); /* 0x00479414: mov ecx, dword ptr [esp + 0x3c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x28) = _v; } /* 0x00479418: fstp dword ptr [esp + 0x28] */
    eax = MEM32(esp + 0x28); /* 0x0047941C: mov eax, dword ptr [esp + 0x28] */
    PUSH32(esp, eax); /* 0x00479420: push eax */
    PUSH32(esp, ecx); /* 0x00479421: push ecx */
    if (CMP_NE(_flag_a, _flag_b)) goto L_00479456; /* 0x00479422: jne 0x479456 */

L_00479424:
    edx = esp + 0x48; /* 0x00479424: lea edx, [esp + 0x48] */
    PUSH32(esp, 0x3F000000u); /* 0x00479428: push 0x3f000000 */
    PUSH32(esp, edx); /* 0x0047942D: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x0047942E: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x00479433: call 0x423490 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(esp + 0x94)); /* 0x00479438: fld dword ptr [esp + 0x94] */
    _st[0] *= (double)*(float*)ADDR(0x49FA64); /* 0x0047943F: fmul dword ptr [0x49fa64] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479445: add esp, 0x14 */
    _flag_k = FK_ADD;
    _st[0] = (double)*(float*)ADDR(esp + 0x40) - _st[0]; /* 0x00479448: fsubr dword ptr [esp + 0x40] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x18); /* 0x0047944C: fmul dword ptr [esp + 0x18] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x40) = _v; } /* 0x00479450: fstp dword ptr [esp + 0x40] */
    goto L_00479476; /* 0x00479454: jmp 0x479476 */

L_00479456:
    fp_push((double)(int32_t)MEM32(esp + 0x60)); /* 0x00479456: fild dword ptr [esp + 0x60] */
    PUSH32(esp, ecx); /* 0x0047945A: push ecx */
    edx = esp + 0x4C; /* 0x0047945B: lea edx, [esp + 0x4c] */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x0047945F: fmul dword ptr [0x49fa74] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x00479465: fstp dword ptr [esp] */
    PUSH32(esp, edx); /* 0x00479468: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x00479469: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x0047946E: call 0x423490 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479473: add esp, 0x14 */
    _flag_k = FK_ADD;

L_00479476:
    eax = MEM32(esp + 0x18); /* 0x00479476: mov eax, dword ptr [esp + 0x18] */
    ecx = MEM32(esp + 0x4C); /* 0x0047947A: mov ecx, dword ptr [esp + 0x4c] */
    MEM32(edi) = 4; /* 0x0047947E: mov dword ptr [edi], 4 */
    MEM32(edi + 0x34) = eax; /* 0x00479484: mov dword ptr [edi + 0x34], eax */
    MEM32(edi + 0x54) = ecx; /* 0x00479487: mov dword ptr [edi + 0x54], ecx */
    goto L_004794AD; /* 0x0047948A: jmp 0x4794ad */

L_0047948C:
    PUSH32(esp, esi); /* 0x0047948C: push esi */
    RECOMP_CALL(sub_0045CD80); /* 0x0047948D: call 0x45cd80 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x50); /* 0x00479492: mov edx, dword ptr [esp + 0x50] */
    eax = MEM32(esp + 0x60); /* 0x00479496: mov eax, dword ptr [esp + 0x60] */
    ecx = MEM32(esp + 0x54); /* 0x0047949A: mov ecx, dword ptr [esp + 0x54] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0047949E: add esp, 4 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x40) = edx; /* 0x004794A1: mov dword ptr [esp + 0x40], edx */
    MEM32(esp + 0x44) = eax; /* 0x004794A5: mov dword ptr [esp + 0x44], eax */
    MEM32(esp + 0x48) = ecx; /* 0x004794A9: mov dword ptr [esp + 0x48], ecx */

L_004794AD:
    edx = esp + 0x40; /* 0x004794AD: lea edx, [esp + 0x40] */
    PUSH32(esp, edx); /* 0x004794B1: push edx */
    PUSH32(esp, edi); /* 0x004794B2: push edi */
    RECOMP_CALL(sub_004475D0); /* 0x004794B3: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x004794B8: add esp, 8 */
    _flag_k = FK_ADD;
    /* test ebx, ebx */ /* 0x004794BB: test ebx, ebx */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ebx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_004794D7; /* 0x004794BD: je 0x4794d7 */

L_004794BF:
    PUSH32(esp, ebx); /* 0x004794BF: push ebx */
    RECOMP_CALL(sub_004457C0); /* 0x004794C0: call 0x4457c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794C5: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x40; /* 0x004794C8: lea ecx, [esp + 0x40] */
    PUSH32(esp, ecx); /* 0x004794CC: push ecx */
    PUSH32(esp, esi); /* 0x004794CD: push esi */
    PUSH32(esp, eax); /* 0x004794CE: push eax */
    RECOMP_CALL(sub_00433D90); /* 0x004794CF: call 0x433d90 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004794D4: add esp, 0xc */
    _flag_k = FK_ADD;

L_004794D7:
    PUSH32(esp, esi); /* 0x004794D7: push esi */
    RECOMP_CALL(sub_0045D3C0); /* 0x004794D8: call 0x45d3c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794DD: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, esi); /* 0x004794E0: push esi */
    RECOMP_CALL(sub_00410560); /* 0x004794E1: call 0x410560 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x14); /* 0x004794E6: mov edx, dword ptr [esp + 0x14] */
    ebp = MEM32(esp + 0x28); /* 0x004794EA: mov ebp, dword ptr [esp + 0x28] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794EE: add esp, 4 */
    _flag_k = FK_ADD;
    goto L_0047963C; /* 0x004794F1: jmp 0x47963c */

L_004794F6:
    eax = ebp; /* 0x004794F6: mov eax, ebp */
    ecx = MEM32(0x5AE30C); /* 0x004794F8: mov ecx, dword ptr [0x5ae30c] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x004794FE: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    ebx = eax + eax * 4; /* 0x00479503: lea ebx, [eax + eax*4] */
    if (2u) _cf = (((ebx) >> 30) & 1u); /* 0x00479506: shl ebx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ebx << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ebx = ebx << 2u; /* 0x00479506: shl ebx, 2 */
    edi = MEM32(ebx + 0x5AD4A8); /* 0x00479509: mov edi, dword ptr [ebx + 0x5ad4a8] */
    SET_LO8(eax, MEM8(ebx + 0x5AD4A0)); /* 0x0047950F: mov al, byte ptr [ebx + 0x5ad4a0] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - edi; /* 0x00479515: sub ecx, edi */
    _flag_k = FK_CMP;
    MEM8(esp + 0x1C) = (uint8_t)(LO8(eax)); /* 0x00479517: mov byte ptr [esp + 0x1c], al */
    /* cmp ecx, edx */ /* 0x0047951B: cmp ecx, edx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_B(_flag_a, _flag_b)) goto L_004795D6; /* 0x0047951D: jb 0x4795d6 */

L_00479523:
    edi = MEM32(ebx + 0x5AD4A4); /* 0x00479523: mov edi, dword ptr [ebx + 0x5ad4a4] */
    edx = edi; /* 0x00479529: mov edx, edi */
    MEM32(esp + 0x18) = edi; /* 0x0047952B: mov dword ptr [esp + 0x18], edi */
    /* test edi, edi */ /* 0x0047952F: test edi, edi */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(edi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x10) = edx; /* 0x00479531: mov dword ptr [esp + 0x10], edx */
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004796BF; /* 0x00479535: jne 0x4796bf */

L_0047953B:
    edi = esp + 0x108; /* 0x0047953B: lea edi, [esp + 0x108] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x00479542: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479545: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479547: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479549: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x0047954B: dec ecx */
    _flag_k = FK_DEC;
    /* cmp MEM16(esp + 0x14), LO16(ecx) */ /* 0x0047954C: cmp word ptr [esp + 0x14], cx */
    _flag_a = (uint32_t)(MEM16(esp + 0x14)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    if (CMP_GE(_flag_a, _flag_b)) goto L_004795A3; /* 0x00479551: jge 0x4795a3 */

L_00479553:
    /* test edx, edx */ /* 0x00479553: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004795A3; /* 0x00479555: jne 0x4795a3 */

L_00479557:
    edx = esp + 0x10; /* 0x00479557: lea edx, [esp + 0x10] */
    eax = esp + 0x14; /* 0x0047955B: lea eax, [esp + 0x14] */
    PUSH32(esp, edx); /* 0x0047955F: push edx */
    ecx = esp + 0x20; /* 0x00479560: lea ecx, [esp + 0x20] */
    PUSH32(esp, eax); /* 0x00479564: push eax */
    PUSH32(esp, ecx); /* 0x00479565: push ecx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x00479566: push -1 */
    edx = esp + 0x118; /* 0x00479568: lea edx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x0047956F: push 0 */
    PUSH32(esp, edx); /* 0x00479571: push edx */
    eax = esp + 0x98; /* 0x00479572: lea eax, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479579: push esi */
    PUSH32(esp, eax); /* 0x0047957A: push eax */
    RECOMP_CALL(sub_00409EB0); /* 0x0047957B: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    MEM32(esp + 0x40) = eax; /* 0x00479580: mov dword ptr [esp + 0x40], eax */
    edi = esp + 0x128; /* 0x00479584: lea edi, [esp + 0x128] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047958B: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047958E: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479590: add esp, 0x20 */
    _flag_k = FK_ADD;
    edx = MEM32(esp + 0x10); /* 0x00479593: mov edx, dword ptr [esp + 0x10] */
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479597: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479599: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x0047959B: dec ecx */
    _flag_k = FK_DEC;
    /* cmp MEM16(esp + 0x14), LO16(ecx) */ /* 0x0047959C: cmp word ptr [esp + 0x14], cx */
    _flag_a = (uint32_t)(MEM16(esp + 0x14)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    if (CMP_L(_flag_a, _flag_b)) goto L_00479553; /* 0x004795A1: jl 0x479553 */

L_004795A3:
    edi = MEM32(esp + 0x18); /* 0x004795A3: mov edi, dword ptr [esp + 0x18] */

L_004795A7:
    eax = MEM32(0x5AE30C); /* 0x004795A7: mov eax, dword ptr [0x5ae30c] */
    /* cmp edx, edi */ /* 0x004795AC: cmp edx, edi */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795AE: mov dword ptr [ebx + 0x5ad4a8], eax */
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004795CE; /* 0x004795B4: je 0x4795ce */

L_004795B6:
    /* test edx, edx */ /* 0x004795B6: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_004795C8; /* 0x004795B8: jge 0x4795c8 */

L_004795BA:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(edx);
    _cf = (edx) != 0;
    edx = (uint32_t)(-(int32_t)edx); /* 0x004795BA: neg edx */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = edx; /* 0x004795BC: mov dword ptr [esp + 0x10], edx */
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795C0: mov dword ptr [ebx + 0x5ad4a8], eax */
    goto L_0047963C; /* 0x004795C6: jmp 0x47963c */

L_004795C8:
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x004795C8: mov dword ptr [ebx + 0x5ad4a4], edx */

L_004795CE:
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795CE: mov dword ptr [ebx + 0x5ad4a8], eax */
    goto L_0047963C; /* 0x004795D4: jmp 0x47963c */

L_004795D6:
    eax = MEM32(esp + 0x20); /* 0x004795D6: mov eax, dword ptr [esp + 0x20] */
    /* test eax, eax */ /* 0x004795DA: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047963C; /* 0x004795DC: je 0x47963c */

L_004795DE:
    edi = MEM32(ebx + 0x5AD4A4); /* 0x004795DE: mov edi, dword ptr [ebx + 0x5ad4a4] */
    eax = esp + 0x18; /* 0x004795E4: lea eax, [esp + 0x18] */
    ecx = esp + 0x14; /* 0x004795E8: lea ecx, [esp + 0x14] */
    PUSH32(esp, eax); /* 0x004795EC: push eax */
    edx = esp + 0x20; /* 0x004795ED: lea edx, [esp + 0x20] */
    PUSH32(esp, ecx); /* 0x004795F1: push ecx */
    PUSH32(esp, edx); /* 0x004795F2: push edx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004795F3: push -1 */
    eax = esp + 0x118; /* 0x004795F5: lea eax, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004795FC: push 0 */
    PUSH32(esp, eax); /* 0x004795FE: push eax */
    ecx = esp + 0x98; /* 0x004795FF: lea ecx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479606: push esi */
    PUSH32(esp, ecx); /* 0x00479607: push ecx */
    MEM32(esp + 0x38) = edi; /* 0x00479608: mov dword ptr [esp + 0x38], edi */
    RECOMP_CALL(sub_00409EB0); /* 0x0047960C: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x38); /* 0x00479611: mov edx, dword ptr [esp + 0x38] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479615: add esp, 0x20 */
    _flag_k = FK_ADD;
    /* cmp edx, edi */ /* 0x00479618: cmp edx, edi */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(esp + 0x20) = eax; /* 0x0047961A: mov dword ptr [esp + 0x20], eax */
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00479638; /* 0x0047961E: je 0x479638 */

L_00479620:
    /* test edx, edx */ /* 0x00479620: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_0047962C; /* 0x00479622: jge 0x47962c */

L_00479624:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(edx);
    _cf = (edx) != 0;
    edx = (uint32_t)(-(int32_t)edx); /* 0x00479624: neg edx */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = edx; /* 0x00479626: mov dword ptr [esp + 0x10], edx */
    goto L_0047963C; /* 0x0047962A: jmp 0x47963c */

L_0047962C:
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x0047962C: mov dword ptr [ebx + 0x5ad4a4], edx */
    MEM32(esp + 0x10) = edx; /* 0x00479632: mov dword ptr [esp + 0x10], edx */
    goto L_0047963C; /* 0x00479636: jmp 0x47963c */

L_00479638:
    edx = MEM32(esp + 0x10); /* 0x00479638: mov edx, dword ptr [esp + 0x10] */

L_0047963C:
    ecx = MEM32(esp + 0x1C); /* 0x0047963C: mov ecx, dword ptr [esp + 0x1c] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(0xFFu);
    ebp = ebp & 0xFFu; /* 0x00479640: and ebp, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = ebp; /* 0x00479646: mov eax, ebp */
    edi = MEM32(esp + 0x20); /* 0x00479648: mov edi, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(0xFFu);
    ecx = ecx & 0xFFu; /* 0x0047964C: and ecx, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x2C) = edx; /* 0x00479652: mov dword ptr [esp + 0x2c], edx */
    eax = eax + eax * 4; /* 0x00479656: lea eax, [eax + eax*4] */
    esi = 6; /* 0x00479659: mov esi, 6 */
    if (2u) _cf = (((eax) >> 30) & 1u); /* 0x0047965E: shl eax, 2 */
    if (2u) { _flag_a = recomp_flags_pack((eax << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 2u; /* 0x0047965E: shl eax, 2 */
    edx = esp + 0x2C; /* 0x00479661: lea edx, [esp + 0x2c] */
    MEM32(esp + 0x38) = esi; /* 0x00479665: mov dword ptr [esp + 0x38], esi */
    MEM32(eax + 0x5AD4A0) = ecx; /* 0x00479669: mov dword ptr [eax + 0x5ad4a0], ecx */
    SET_LO16(ecx, MEM16(esp + 0x14)); /* 0x0047966F: mov cx, word ptr [esp + 0x14] */
    MEM32(eax + 0x5AD4AC) = edi; /* 0x00479674: mov dword ptr [eax + 0x5ad4ac], edi */
    MEM16(eax + 0x5AD4B0) = (uint16_t)(LO16(ecx)); /* 0x0047967A: mov word ptr [eax + 0x5ad4b0], cx */
    eax = MEM32(esp + 0x364); /* 0x00479681: mov eax, dword ptr [esp + 0x364] */
    PUSH32(esp, edx); /* 0x00479688: push edx */
    ecx = MEM32(eax + 0x4); /* 0x00479689: mov ecx, dword ptr [eax + 4] */
    edx = MEM32(ecx + 0xC); /* 0x0047968C: mov edx, dword ptr [ecx + 0xc] */
    ecx = MEM32(esp + 0x68); /* 0x0047968F: mov ecx, dword ptr [esp + 0x68] */
    eax = MEM32(edx); /* 0x00479693: mov eax, dword ptr [edx] */
    PUSH32(esp, eax); /* 0x00479695: push eax */
    PUSH32(esp, 0); /* 0x00479696: push 0 */
    PUSH32(esp, ecx); /* 0x00479698: push ecx */
    RECOMP_CALL(sub_00485190); /* 0x00479699: call 0x485190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x37C); /* 0x0047969E: mov eax, dword ptr [esp + 0x37c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004796A5: add esp, 0x10 */
    _flag_k = FK_ADD;
    MEM32(eax) = edi; /* 0x004796A8: mov dword ptr [eax], edi */
    MEM32(eax + 0xC) = esi; /* 0x004796AA: mov dword ptr [eax + 0xc], esi */
    eax = MEM32(esp + 0x368); /* 0x004796AD: mov eax, dword ptr [esp + 0x368] */
    edi = POP32_VAL(esp); /* 0x004796B4: pop edi */
    esi = POP32_VAL(esp); /* 0x004796B5: pop esi */
    ebp = POP32_VAL(esp); /* 0x004796B6: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004796B7: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x350u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x350u; /* 0x004796B8: add esp, 0x350 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004796BE: ret  */

L_004796BF:
    ecx = esp + 0x10; /* 0x004796BF: lea ecx, [esp + 0x10] */
    edx = esp + 0x14; /* 0x004796C3: lea edx, [esp + 0x14] */
    PUSH32(esp, ecx); /* 0x004796C7: push ecx */
    eax = esp + 0x20; /* 0x004796C8: lea eax, [esp + 0x20] */
    PUSH32(esp, edx); /* 0x004796CC: push edx */
    PUSH32(esp, eax); /* 0x004796CD: push eax */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004796CE: push -1 */
    ecx = esp + 0x118; /* 0x004796D0: lea ecx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004796D7: push 0 */
    PUSH32(esp, ecx); /* 0x004796D9: push ecx */
    edx = esp + 0x98; /* 0x004796DA: lea edx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x004796E1: push esi */
    PUSH32(esp, edx); /* 0x004796E2: push edx */
    RECOMP_CALL(sub_00409EB0); /* 0x004796E3: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x30); /* 0x004796E8: mov edx, dword ptr [esp + 0x30] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x004796EC: add esp, 0x20 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = eax; /* 0x004796EF: mov dword ptr [esp + 0x20], eax */
    goto L_004795A7; /* 0x004796F3: jmp 0x4795a7 */

}

void sub_00479025(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x00479025u);

    goto L_00479025;

L_00478FF0:
    SET_LO8(ecx, MEM8(ebp)); /* 0x00478FF0: mov cl, byte ptr [ebp] */
    /* cmp LO8(ecx), 0x2Fu */ /* 0x00478FF3: cmp cl, 0x2f */
    _flag_a = (uint32_t)(LO8(ecx)) << 24; _flag_b = (uint32_t)(0x2Fu) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004790F7; /* 0x00478FF6: jne 0x4790f7 */

L_00478FFC:
    /* cmp MEM8(ebp + 0x1), 0x25u */ /* 0x00478FFC: cmp byte ptr [ebp + 1], 0x25 */
    _flag_a = (uint32_t)(MEM8(ebp + 0x1)) << 24; _flag_b = (uint32_t)(0x25u) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004790F7; /* 0x00479000: jne 0x4790f7 */

L_00479006:
    eax = (int32_t)(int8_t)MEM8(ebp + 0x2); /* 0x00479006: movsx eax, byte ptr [ebp + 2] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFFFFFBAu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    eax = eax + 0xFFFFFFBAu; /* 0x0047900A: add eax, -0x46 */
    _flag_k = FK_ADD;
    /* cmp eax, 0x23u */ /* 0x0047900D: cmp eax, 0x23 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0x23u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_A(_flag_a, _flag_b)) goto L_004790F7; /* 0x00479010: ja 0x4790f7 */

L_00479016:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    edx = 0; /* 0x00479016: xor edx, edx */
    _cf = 0;
    _flag_k = FK_TEST;
    SET_LO8(edx, MEM8(eax + 0x479744)); /* 0x00479018: mov dl, byte ptr [eax + 0x479744] */
    { uint32_t _jt = MEM32(edx * 4 + 0x479730); /* 0x0047901E: jmp dword ptr [edx*4 + 0x479730] */
    switch (_jt) {
    case 0x00479025u: goto L_00479025;
    case 0x0047908Au: goto L_0047908A;
    case 0x004790F7u: goto L_004790F7;
    default: RECOMP_ITAIL(_jt); return;
    } }

L_00479025:
    eax = ebp + 0x3; /* 0x00479025: lea eax, [ebp + 3] */
    PUSH32(esp, eax); /* 0x00479028: push eax */
    RECOMP_CALL(sub_004610A8); /* 0x00479029: call 0x4610a8 */
    RECOMP_FLAGS_IN();
    edx = MEM32(eax * 4 + 0x596D00); /* 0x0047902E: mov edx, dword ptr [eax*4 + 0x596d00] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479035: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x6C; /* 0x00479038: lea ecx, [esp + 0x6c] */
    PUSH32(esp, 0xAu); /* 0x0047903C: push 0xa */
    PUSH32(esp, ecx); /* 0x0047903E: push ecx */
    PUSH32(esp, edx); /* 0x0047903F: push edx */
    RECOMP_CALL(sub_0049B3A0); /* 0x00479040: call 0x49b3a0 */
    RECOMP_FLAGS_IN();
    edi = esp + 0x78; /* 0x00479045: lea edi, [esp + 0x78] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x00479049: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047904C: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0047904E: add esp, 0xc */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479051: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479053: not ecx */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ecx; /* 0x00479055: sub edi, ecx */
    _flag_k = FK_CMP;
    eax = ecx; /* 0x00479057: mov eax, ecx */
    esi = edi; /* 0x00479059: mov esi, edi */
    edi = ebx; /* 0x0047905B: mov edi, ebx */
    if (2u) _cf = (((ecx) >> 1) & 1u); /* 0x0047905D: shr ecx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ecx >> 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 2u; /* 0x0047905D: shr ecx, 2 */
    { uint32_t _b = ecx * 4u; /* 0x00479060: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    ecx = eax; /* 0x00479062: mov ecx, eax */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479064: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    ecx = ecx & 3; /* 0x00479066: and ecx, 3 */
    _cf = 0;
    _flag_k = FK_TEST;
    { uint32_t _b = ecx * 1u; /* 0x00479069: rep movsb byte ptr es:[edi], byte ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 1u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    edi = esp + 0x6C; /* 0x0047906B: lea edi, [esp + 0x6c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047906F: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479072: repne scasb al, byte ptr es:[edi] */
    SET_LO8(eax, MEM8(ebp)); /* 0x00479074: mov al, byte ptr [ebp] */
    ecx = ~ecx; /* 0x00479077: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479079: dec ecx */
    _flag_k = FK_DEC;
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ebx = ebx + ecx; /* 0x0047907A: add ebx, ecx */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x3Au */ /* 0x0047907C: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004790FA; /* 0x0047907E: je 0x4790fa */

L_00479080:
    SET_LO8(eax, MEM8(ebp + 0x1)); /* 0x00479080: mov al, byte ptr [ebp + 1] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(1);
    ebp = ebp + 1; /* 0x00479083: inc ebp */
    _flag_k = FK_INC;
    /* cmp LO8(eax), 0x3Au */ /* 0x00479084: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_00479080; /* 0x00479086: jne 0x479080 */

L_00479088:
    goto L_004790FA; /* 0x00479088: jmp 0x4790fa */

L_0047908A:
    ecx = ebp + 0x3; /* 0x0047908A: lea ecx, [ebp + 3] */
    PUSH32(esp, ecx); /* 0x0047908D: push ecx */
    RECOMP_CALL(sub_004610A8); /* 0x0047908E: call 0x4610a8 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(eax * 4 + 0x596BE0)); /* 0x00479093: fld dword ptr [eax*4 + 0x596be0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0047909A: add esp, 4 */
    _flag_k = FK_ADD;
    edx = esp + 0x6C; /* 0x0047909D: lea edx, [esp + 0x6c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esp = esp - 8; /* 0x004790A1: sub esp, 8 */
    _flag_k = FK_CMP;
    { double _v = fp_pop(); *(double*)ADDR(esp) = _v; } /* 0x004790A4: fstp qword ptr [esp] */
    PUSH32(esp, 0x004A640Cu); /* 0x004790A7: push 0x4a640c */
    PUSH32(esp, edx); /* 0x004790AC: push edx */
    RECOMP_CALL(sub_004610AE); /* 0x004790AD: call 0x4610ae */
    RECOMP_FLAGS_IN();
    edi = esp + 0x7C; /* 0x004790B2: lea edi, [esp + 0x7c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x004790B6: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004790B9: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004790BB: add esp, 0x10 */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x004790BE: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x004790C0: not ecx */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ecx; /* 0x004790C2: sub edi, ecx */
    _flag_k = FK_CMP;
    eax = ecx; /* 0x004790C4: mov eax, ecx */
    esi = edi; /* 0x004790C6: mov esi, edi */
    edi = ebx; /* 0x004790C8: mov edi, ebx */
    if (2u) _cf = (((ecx) >> 1) & 1u); /* 0x004790CA: shr ecx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ecx >> 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 2u; /* 0x004790CA: shr ecx, 2 */
    { uint32_t _b = ecx * 4u; /* 0x004790CD: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    ecx = eax; /* 0x004790CF: mov ecx, eax */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004790D1: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    ecx = ecx & 3; /* 0x004790D3: and ecx, 3 */
    _cf = 0;
    _flag_k = FK_TEST;
    { uint32_t _b = ecx * 1u; /* 0x004790D6: rep movsb byte ptr es:[edi], byte ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 1u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    edi = esp + 0x6C; /* 0x004790D8: lea edi, [esp + 0x6c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x004790DC: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x004790DF: repne scasb al, byte ptr es:[edi] */
    SET_LO8(eax, MEM8(ebp)); /* 0x004790E1: mov al, byte ptr [ebp] */
    ecx = ~ecx; /* 0x004790E4: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x004790E6: dec ecx */
    _flag_k = FK_DEC;
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ebx = ebx + ecx; /* 0x004790E7: add ebx, ecx */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x3Au */ /* 0x004790E9: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004790FA; /* 0x004790EB: je 0x4790fa */

L_004790ED:
    SET_LO8(eax, MEM8(ebp + 0x1)); /* 0x004790ED: mov al, byte ptr [ebp + 1] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(1);
    ebp = ebp + 1; /* 0x004790F0: inc ebp */
    _flag_k = FK_INC;
    /* cmp LO8(eax), 0x3Au */ /* 0x004790F1: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004790ED; /* 0x004790F3: jne 0x4790ed */

L_004790F5:
    goto L_004790FA; /* 0x004790F5: jmp 0x4790fa */

L_004790F7:
    MEM8(ebx) = (uint8_t)(LO8(ecx)); /* 0x004790F7: mov byte ptr [ebx], cl */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(1);
    ebx = ebx + 1; /* 0x004790F9: inc ebx */
    _flag_k = FK_INC;

L_004790FA:
    SET_LO8(eax, MEM8(ebp + 0x1)); /* 0x004790FA: mov al, byte ptr [ebp + 1] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(1);
    ebp = ebp + 1; /* 0x004790FD: inc ebp */
    _flag_k = FK_INC;
    /* test LO8(eax), LO8(eax) */ /* 0x004790FE: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_NZ(_flag_a, _flag_b)) goto L_00478FF0; /* 0x00479100: jne 0x478ff0 */

L_00479106:
    eax = MEM32(esp + 0x368); /* 0x00479106: mov eax, dword ptr [esp + 0x368] */
    edx = esp + 0x2C; /* 0x0047910D: lea edx, [esp + 0x2c] */
    MEM8(ebx) = (uint8_t)(0); /* 0x00479111: mov byte ptr [ebx], 0 */
    PUSH32(esp, edx); /* 0x00479114: push edx */
    SET_LO8(ecx, MEM8(eax)); /* 0x00479115: mov cl, byte ptr [eax] */
    PUSH32(esp, eax); /* 0x00479117: push eax */
    eax = MEM32(esp + 0x36C); /* 0x00479118: mov eax, dword ptr [esp + 0x36c] */
    MEM8(esp + 0x6C) = (uint8_t)(LO8(ecx)); /* 0x0047911F: mov byte ptr [esp + 0x6c], cl */
    PUSH32(esp, eax); /* 0x00479123: push eax */
    RECOMP_CALL(sub_00484520); /* 0x00479124: call 0x484520 */
    RECOMP_FLAGS_IN();
    esi = MEM32(esp + 0x34); /* 0x00479129: mov esi, dword ptr [esp + 0x34] */
    edx = MEM32(esp + 0x38); /* 0x0047912D: mov edx, dword ptr [esp + 0x38] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00479131: add esp, 0xc */
    _flag_k = FK_ADD;
    MEM32(esp + 0x368) = eax; /* 0x00479134: mov dword ptr [esp + 0x368], eax */
    /* test esi, esi */ /* 0x0047913B: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x10) = edx; /* 0x0047913D: mov dword ptr [esp + 0x10], edx */
    if (TEST_Z(_flag_a, _flag_b)) goto L_004791BE; /* 0x00479141: je 0x4791be */

L_00479143:
    PUSH32(esp, esi); /* 0x00479143: push esi */
    RECOMP_CALL(sub_0040A1B0); /* 0x00479144: call 0x40a1b0 */
    RECOMP_FLAGS_IN();
    MEM8(esp + 0x28) = (uint8_t)(LO8(eax)); /* 0x00479149: mov byte ptr [esp + 0x28], al */
    edi = esp + 0x10C; /* 0x0047914D: lea edi, [esp + 0x10c] */
    ebp = MEM32(esp + 0x28); /* 0x00479154: mov ebp, dword ptr [esp + 0x28] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479158: add esp, 4 */
    _flag_k = FK_ADD;
    eax = ebp; /* 0x0047915B: mov eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x0047915D: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = eax + eax * 4; /* 0x00479162: lea eax, [eax + eax*4] */
    if (2u) _cf = (((eax) >> 30) & 1u); /* 0x00479165: shl eax, 2 */
    if (2u) { _flag_a = recomp_flags_pack((eax << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 2u; /* 0x00479165: shl eax, 2 */
    SET_LO8(ecx, MEM8(eax + 0x5AD4A0)); /* 0x00479168: mov cl, byte ptr [eax + 0x5ad4a0] */
    SET_LO16(edx, MEM16(eax + 0x5AD4B0)); /* 0x0047916E: mov dx, word ptr [eax + 0x5ad4b0] */
    ebx = MEM32(eax + 0x5AD4AC); /* 0x00479175: mov ebx, dword ptr [eax + 0x5ad4ac] */
    MEM8(esp + 0x1C) = (uint8_t)(LO8(ecx)); /* 0x0047917B: mov byte ptr [esp + 0x1c], cl */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047917F: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479182: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479184: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479186: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479188: dec ecx */
    _flag_k = FK_DEC;
    MEM32(esp + 0x14) = edx; /* 0x00479189: mov dword ptr [esp + 0x14], edx */
    /* cmp LO16(edx), LO16(ecx) */ /* 0x0047918D: cmp dx, cx */
    _flag_a = (uint32_t)(LO16(edx)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    MEM32(esp + 0x20) = ebx; /* 0x00479190: mov dword ptr [esp + 0x20], ebx */
    if (CMP_L(_flag_a, _flag_b)) goto L_004791B8; /* 0x00479194: jl 0x4791b8 */

L_00479196:
    eax = MEM32(esp + 0x36C); /* 0x00479196: mov eax, dword ptr [esp + 0x36c] */
    MEM32(eax) = ebx; /* 0x0047919D: mov dword ptr [eax], ebx */
    MEM32(eax + 0xC) = 6; /* 0x0047919F: mov dword ptr [eax + 0xc], 6 */
    eax = MEM32(esp + 0x368); /* 0x004791A6: mov eax, dword ptr [esp + 0x368] */
    edi = POP32_VAL(esp); /* 0x004791AD: pop edi */
    esi = POP32_VAL(esp); /* 0x004791AE: pop esi */
    ebp = POP32_VAL(esp); /* 0x004791AF: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004791B0: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x350u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x350u; /* 0x004791B1: add esp, 0x350 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004791B7: ret  */

L_004791B8:
    edx = MEM32(esp + 0x10); /* 0x004791B8: mov edx, dword ptr [esp + 0x10] */
    goto L_004791C2; /* 0x004791BC: jmp 0x4791c2 */

L_004791BE:
    ebp = MEM32(esp + 0x24); /* 0x004791BE: mov ebp, dword ptr [esp + 0x24] */

L_004791C2:
    /* test esi, esi */ /* 0x004791C2: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004794F6; /* 0x004791C4: jne 0x4794f6 */

L_004791CA:
    esi = MEM32(esp + 0x18); /* 0x004791CA: mov esi, dword ptr [esp + 0x18] */
    MEM32(esp + 0x40) = 0x3F800000u; /* 0x004791CE: mov dword ptr [esp + 0x40], 0x3f800000 */
    /* test esi, esi */ /* 0x004791D6: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x44) = 0x3F800000u; /* 0x004791D8: mov dword ptr [esp + 0x44], 0x3f800000 */
    MEM32(esp + 0x48) = 0x3F800000u; /* 0x004791E0: mov dword ptr [esp + 0x48], 0x3f800000 */
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047963C; /* 0x004791E8: je 0x47963c */

L_004791EE:
    PUSH32(esp, esi); /* 0x004791EE: push esi */
    RECOMP_CALL(sub_0040C4A0); /* 0x004791EF: call 0x40c4a0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004791F4: add esp, 4 */
    _flag_k = FK_ADD;
    /* test LO8(eax), LO8(eax) */ /* 0x004791F7: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_00479638; /* 0x004791F9: je 0x479638 */

L_004791FF:
    edx = MEM32(esi + 0x4); /* 0x004791FF: mov edx, dword ptr [esi + 4] */
    eax = esp + 0xB0; /* 0x00479202: lea eax, [esp + 0xb0] */
    PUSH32(esp, eax); /* 0x00479209: push eax */
    esi = MEM32(edx + 0x4); /* 0x0047920A: mov esi, dword ptr [edx + 4] */
    RECOMP_CALL(sub_00445820); /* 0x0047920D: call 0x445820 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479212: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x40; /* 0x00479215: lea ecx, [esp + 0x40] */
    edx = esp + 0xB0; /* 0x00479219: lea edx, [esp + 0xb0] */
    PUSH32(esp, ecx); /* 0x00479220: push ecx */
    PUSH32(esp, edx); /* 0x00479221: push edx */
    RECOMP_CALL(sub_004475D0); /* 0x00479222: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(esp + 0x36C); /* 0x00479227: mov ecx, dword ptr [esp + 0x36c] */
    edx = MEM32(0x5AEEF0); /* 0x0047922E: mov edx, dword ptr [0x5aeef0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00479234: add esp, 8 */
    _flag_k = FK_ADD;
    eax = esp + 0xB0; /* 0x00479237: lea eax, [esp + 0xb0] */
    PUSH32(esp, eax); /* 0x0047923E: push eax */
    PUSH32(esp, 0); /* 0x0047923F: push 0 */
    PUSH32(esp, ecx); /* 0x00479241: push ecx */
    PUSH32(esp, edx); /* 0x00479242: push edx */
    PUSH32(esp, esi); /* 0x00479243: push esi */
    RECOMP_CALL(sub_0040C4E0); /* 0x00479244: call 0x40c4e0 */
    RECOMP_FLAGS_IN();
    esi = eax; /* 0x00479249: mov esi, eax */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x0047924B: add esp, 0x14 */
    _flag_k = FK_ADD;
    /* test esi, esi */ /* 0x0047924E: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00479638; /* 0x00479250: je 0x479638 */

L_00479256:
    eax = MEM32(esi + 0x4); /* 0x00479256: mov eax, dword ptr [esi + 4] */
    ebp = MEM32(esp + 0x10); /* 0x00479259: mov ebp, dword ptr [esp + 0x10] */
    ecx = MEM32(eax); /* 0x0047925D: mov ecx, dword ptr [eax] */
    MEM8(ecx + 0x8E) = (uint8_t)(1); /* 0x0047925F: mov byte ptr [ecx + 0x8e], 1 */
    RECOMP_CALL(sub_0040A1E0); /* 0x00479266: call 0x40a1e0 */
    RECOMP_FLAGS_IN();
    MEM8(esp + 0x24) = (uint8_t)(LO8(eax)); /* 0x0047926B: mov byte ptr [esp + 0x24], al */
    ecx = MEM32(0x5AE30C); /* 0x0047926F: mov ecx, dword ptr [0x5ae30c] */
    eax = MEM32(esp + 0x24); /* 0x00479275: mov eax, dword ptr [esp + 0x24] */
    edx = MEM32(esp + 0x10); /* 0x00479279: mov edx, dword ptr [esp + 0x10] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x0047927D: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    ebx = eax + eax * 4; /* 0x00479282: lea ebx, [eax + eax*4] */
    MEM32(eax * 4 + 0x5ACFA0) = esi; /* 0x00479285: mov dword ptr [eax*4 + 0x5acfa0], esi */
    if (2u) _cf = (((ebx) >> 30) & 1u); /* 0x0047928C: shl ebx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ebx << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ebx = ebx << 2u; /* 0x0047928C: shl ebx, 2 */
    MEM32(ebx + 0x5AD4A8) = ecx; /* 0x0047928F: mov dword ptr [ebx + 0x5ad4a8], ecx */
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x00479295: mov dword ptr [ebx + 0x5ad4a4], edx */
    /* cmp MEM32(esi), 2 */ /* 0x0047929B: cmp dword ptr [esi], 2 */
    _flag_a = (uint32_t)(MEM32(esi)); _flag_b = (uint32_t)(2);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004792A4; /* 0x0047929E: je 0x4792a4 */

L_004792A0:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004792A0: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    goto L_004792A7; /* 0x004792A2: jmp 0x4792a7 */

L_004792A4:
    eax = MEM32(esi + 0x4); /* 0x004792A4: mov eax, dword ptr [esi + 4] */

L_004792A7:
    ecx = MEM32(esp + 0x364); /* 0x004792A7: mov ecx, dword ptr [esp + 0x364] */
    MEM32(esp + 0x2C) = eax; /* 0x004792AE: mov dword ptr [esp + 0x2c], eax */
    eax = esp + 0x2C; /* 0x004792B2: lea eax, [esp + 0x2c] */
    MEM32(esp + 0x38) = 0xBu; /* 0x004792B6: mov dword ptr [esp + 0x38], 0xb */
    edx = MEM32(ecx + 0x4); /* 0x004792BE: mov edx, dword ptr [ecx + 4] */
    PUSH32(esp, eax); /* 0x004792C1: push eax */
    eax = MEM32(edx + 0xC); /* 0x004792C2: mov eax, dword ptr [edx + 0xc] */
    edx = MEM32(esp + 0x40); /* 0x004792C5: mov edx, dword ptr [esp + 0x40] */
    ecx = MEM32(eax); /* 0x004792C9: mov ecx, dword ptr [eax] */
    PUSH32(esp, ecx); /* 0x004792CB: push ecx */
    PUSH32(esp, 0); /* 0x004792CC: push 0 */
    PUSH32(esp, edx); /* 0x004792CE: push edx */
    RECOMP_CALL(sub_00485190); /* 0x004792CF: call 0x485190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x20); /* 0x004792D4: mov eax, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004792D8: add esp, 0x10 */
    _flag_k = FK_ADD;
    /* test eax, eax */ /* 0x004792DB: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_0047932E; /* 0x004792DD: jne 0x47932e */

L_004792DF:
    eax = esp + 0x10; /* 0x004792DF: lea eax, [esp + 0x10] */
    ecx = esp + 0x14; /* 0x004792E3: lea ecx, [esp + 0x14] */
    PUSH32(esp, eax); /* 0x004792E7: push eax */
    edx = esp + 0x20; /* 0x004792E8: lea edx, [esp + 0x20] */
    PUSH32(esp, ecx); /* 0x004792EC: push ecx */
    PUSH32(esp, edx); /* 0x004792ED: push edx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004792EE: push -1 */
    eax = esp + 0x118; /* 0x004792F0: lea eax, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004792F7: push 0 */
    PUSH32(esp, eax); /* 0x004792F9: push eax */
    ecx = esp + 0x98; /* 0x004792FA: lea ecx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479301: push esi */
    PUSH32(esp, ecx); /* 0x00479302: push ecx */
    MEM32(esp + 0x34) = 0xFFFFFFFFu; /* 0x00479303: mov dword ptr [esp + 0x34], 0xffffffff */
    RECOMP_CALL(sub_00409EB0); /* 0x0047930B: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    MEM32(esp + 0x40) = eax; /* 0x00479310: mov dword ptr [esp + 0x40], eax */
    edi = esp + 0x128; /* 0x00479314: lea edi, [esp + 0x128] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047931B: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047931E: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479320: add esp, 0x20 */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479323: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479325: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479327: dec ecx */
    _flag_k = FK_DEC;
    MEM32(esp + 0x14) = ecx; /* 0x00479328: mov dword ptr [esp + 0x14], ecx */
    goto L_0047935E; /* 0x0047932C: jmp 0x47935e */

L_0047932E:
    edx = esp + 0x10; /* 0x0047932E: lea edx, [esp + 0x10] */
    eax = esp + 0x14; /* 0x00479332: lea eax, [esp + 0x14] */
    PUSH32(esp, edx); /* 0x00479336: push edx */
    ecx = esp + 0x20; /* 0x00479337: lea ecx, [esp + 0x20] */
    PUSH32(esp, eax); /* 0x0047933B: push eax */
    PUSH32(esp, ecx); /* 0x0047933C: push ecx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x0047933D: push -1 */
    edx = esp + 0x118; /* 0x0047933F: lea edx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x00479346: push 0 */
    PUSH32(esp, edx); /* 0x00479348: push edx */
    eax = esp + 0x98; /* 0x00479349: lea eax, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479350: push esi */
    PUSH32(esp, eax); /* 0x00479351: push eax */
    RECOMP_CALL(sub_00409EB0); /* 0x00479352: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479357: add esp, 0x20 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = eax; /* 0x0047935A: mov dword ptr [esp + 0x20], eax */

L_0047935E:
    eax = MEM32(esp + 0x10); /* 0x0047935E: mov eax, dword ptr [esp + 0x10] */
    /* cmp eax, ebp */ /* 0x00479362: cmp eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ebp);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00479378; /* 0x00479364: je 0x479378 */

L_00479366:
    /* test eax, eax */ /* 0x00479366: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_00479372; /* 0x00479368: jge 0x479372 */

L_0047936A:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(eax);
    _cf = (eax) != 0;
    eax = (uint32_t)(-(int32_t)eax); /* 0x0047936A: neg eax */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = eax; /* 0x0047936C: mov dword ptr [esp + 0x10], eax */
    goto L_00479378; /* 0x00479370: jmp 0x479378 */

L_00479372:
    MEM32(ebx + 0x5AD4A4) = eax; /* 0x00479372: mov dword ptr [ebx + 0x5ad4a4], eax */

L_00479378:
    ecx = esp + 0x80; /* 0x00479378: lea ecx, [esp + 0x80] */
    edx = esp + 0x108; /* 0x0047937F: lea edx, [esp + 0x108] */
    PUSH32(esp, ecx); /* 0x00479386: push ecx */
    PUSH32(esp, edx); /* 0x00479387: push edx */
    RECOMP_CALL(sub_004096B0); /* 0x00479388: call 0x4096b0 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esi + 0x4); /* 0x0047938D: mov eax, dword ptr [esi + 4] */
    edi = MEM32(esi + 0x24); /* 0x00479390: mov edi, dword ptr [esi + 0x24] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00479393: add esp, 8 */
    _flag_k = FK_ADD;
    ebx = MEM32(eax + 0x8); /* 0x00479396: mov ebx, dword ptr [eax + 8] */
    SET_LO8(eax, MEM8(0x4A63A4)); /* 0x00479399: mov al, byte ptr [0x4a63a4] */
    /* test LO8(eax), LO8(eax) */ /* 0x0047939E: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047948C; /* 0x004793A0: je 0x47948c */

L_004793A6:
    ecx = MEM32(0x5AE400); /* 0x004793A6: mov ecx, dword ptr [0x5ae400] */
    edx = MEM32(0x5AE3FC); /* 0x004793AC: mov edx, dword ptr [0x5ae3fc] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004793B2: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x50) = ecx; /* 0x004793B4: mov dword ptr [esp + 0x50], ecx */
    MEM32(esp + 0x54) = eax; /* 0x004793B8: mov dword ptr [esp + 0x54], eax */
    PUSH32(esp, esi); /* 0x004793BC: push esi */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793BD: fild qword ptr [esp + 0x54] */
    MEM32(esp + 0x54) = edx; /* 0x004793C1: mov dword ptr [esp + 0x54], edx */
    MEM32(esp + 0x58) = eax; /* 0x004793C5: mov dword ptr [esp + 0x58], eax */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793C9: fild qword ptr [esp + 0x54] */
    fp_xch(1); /* 0x004793CD: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA6C), 1); /* 0x004793CF: fmul dword ptr [0x49fa6c] */
    fp_xch(1); /* 0x004793D5: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA70), 1); /* 0x004793D7: fmul dword ptr [0x49fa70] */
    fp_xch(1); /* 0x004793DD: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x1C) = _v; } /* 0x004793DF: fstp dword ptr [esp + 0x1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x50) = _v; } /* 0x004793E3: fstp dword ptr [esp + 0x50] */
    RECOMP_CALL(sub_0045CD40); /* 0x004793E7: call 0x45cd40 */
    RECOMP_FLAGS_IN();
    fp_push((double)(int32_t)MEM32(esp + 0x64)); /* 0x004793EC: fild dword ptr [esp + 0x64] */
    fp_push((double)(int32_t)MEM32(esp + 0x6C)); /* 0x004793F0: fild dword ptr [esp + 0x6c] */
    SET_LO8(eax, MEM8(esp + 0xB0)); /* 0x004793F4: mov al, byte ptr [esp + 0xb0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004793FB: add esp, 4 */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x63u */ /* 0x004793FE: cmp al, 0x63 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x63u) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479400: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x00479406: fxch st(1) */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479408: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x0047940E: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x3C) = _v; } /* 0x00479410: fstp dword ptr [esp + 0x3c] */
    ecx = MEM32(esp + 0x3C); /* 0x00479414: mov ecx, dword ptr [esp + 0x3c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x28) = _v; } /* 0x00479418: fstp dword ptr [esp + 0x28] */
    eax = MEM32(esp + 0x28); /* 0x0047941C: mov eax, dword ptr [esp + 0x28] */
    PUSH32(esp, eax); /* 0x00479420: push eax */
    PUSH32(esp, ecx); /* 0x00479421: push ecx */
    if (CMP_NE(_flag_a, _flag_b)) goto L_00479456; /* 0x00479422: jne 0x479456 */

L_00479424:
    edx = esp + 0x48; /* 0x00479424: lea edx, [esp + 0x48] */
    PUSH32(esp, 0x3F000000u); /* 0x00479428: push 0x3f000000 */
    PUSH32(esp, edx); /* 0x0047942D: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x0047942E: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x00479433: call 0x423490 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(esp + 0x94)); /* 0x00479438: fld dword ptr [esp + 0x94] */
    _st[0] *= (double)*(float*)ADDR(0x49FA64); /* 0x0047943F: fmul dword ptr [0x49fa64] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479445: add esp, 0x14 */
    _flag_k = FK_ADD;
    _st[0] = (double)*(float*)ADDR(esp + 0x40) - _st[0]; /* 0x00479448: fsubr dword ptr [esp + 0x40] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x18); /* 0x0047944C: fmul dword ptr [esp + 0x18] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x40) = _v; } /* 0x00479450: fstp dword ptr [esp + 0x40] */
    goto L_00479476; /* 0x00479454: jmp 0x479476 */

L_00479456:
    fp_push((double)(int32_t)MEM32(esp + 0x60)); /* 0x00479456: fild dword ptr [esp + 0x60] */
    PUSH32(esp, ecx); /* 0x0047945A: push ecx */
    edx = esp + 0x4C; /* 0x0047945B: lea edx, [esp + 0x4c] */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x0047945F: fmul dword ptr [0x49fa74] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x00479465: fstp dword ptr [esp] */
    PUSH32(esp, edx); /* 0x00479468: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x00479469: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x0047946E: call 0x423490 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479473: add esp, 0x14 */
    _flag_k = FK_ADD;

L_00479476:
    eax = MEM32(esp + 0x18); /* 0x00479476: mov eax, dword ptr [esp + 0x18] */
    ecx = MEM32(esp + 0x4C); /* 0x0047947A: mov ecx, dword ptr [esp + 0x4c] */
    MEM32(edi) = 4; /* 0x0047947E: mov dword ptr [edi], 4 */
    MEM32(edi + 0x34) = eax; /* 0x00479484: mov dword ptr [edi + 0x34], eax */
    MEM32(edi + 0x54) = ecx; /* 0x00479487: mov dword ptr [edi + 0x54], ecx */
    goto L_004794AD; /* 0x0047948A: jmp 0x4794ad */

L_0047948C:
    PUSH32(esp, esi); /* 0x0047948C: push esi */
    RECOMP_CALL(sub_0045CD80); /* 0x0047948D: call 0x45cd80 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x50); /* 0x00479492: mov edx, dword ptr [esp + 0x50] */
    eax = MEM32(esp + 0x60); /* 0x00479496: mov eax, dword ptr [esp + 0x60] */
    ecx = MEM32(esp + 0x54); /* 0x0047949A: mov ecx, dword ptr [esp + 0x54] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0047949E: add esp, 4 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x40) = edx; /* 0x004794A1: mov dword ptr [esp + 0x40], edx */
    MEM32(esp + 0x44) = eax; /* 0x004794A5: mov dword ptr [esp + 0x44], eax */
    MEM32(esp + 0x48) = ecx; /* 0x004794A9: mov dword ptr [esp + 0x48], ecx */

L_004794AD:
    edx = esp + 0x40; /* 0x004794AD: lea edx, [esp + 0x40] */
    PUSH32(esp, edx); /* 0x004794B1: push edx */
    PUSH32(esp, edi); /* 0x004794B2: push edi */
    RECOMP_CALL(sub_004475D0); /* 0x004794B3: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x004794B8: add esp, 8 */
    _flag_k = FK_ADD;
    /* test ebx, ebx */ /* 0x004794BB: test ebx, ebx */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ebx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_004794D7; /* 0x004794BD: je 0x4794d7 */

L_004794BF:
    PUSH32(esp, ebx); /* 0x004794BF: push ebx */
    RECOMP_CALL(sub_004457C0); /* 0x004794C0: call 0x4457c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794C5: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x40; /* 0x004794C8: lea ecx, [esp + 0x40] */
    PUSH32(esp, ecx); /* 0x004794CC: push ecx */
    PUSH32(esp, esi); /* 0x004794CD: push esi */
    PUSH32(esp, eax); /* 0x004794CE: push eax */
    RECOMP_CALL(sub_00433D90); /* 0x004794CF: call 0x433d90 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004794D4: add esp, 0xc */
    _flag_k = FK_ADD;

L_004794D7:
    PUSH32(esp, esi); /* 0x004794D7: push esi */
    RECOMP_CALL(sub_0045D3C0); /* 0x004794D8: call 0x45d3c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794DD: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, esi); /* 0x004794E0: push esi */
    RECOMP_CALL(sub_00410560); /* 0x004794E1: call 0x410560 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x14); /* 0x004794E6: mov edx, dword ptr [esp + 0x14] */
    ebp = MEM32(esp + 0x28); /* 0x004794EA: mov ebp, dword ptr [esp + 0x28] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794EE: add esp, 4 */
    _flag_k = FK_ADD;
    goto L_0047963C; /* 0x004794F1: jmp 0x47963c */

L_004794F6:
    eax = ebp; /* 0x004794F6: mov eax, ebp */
    ecx = MEM32(0x5AE30C); /* 0x004794F8: mov ecx, dword ptr [0x5ae30c] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x004794FE: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    ebx = eax + eax * 4; /* 0x00479503: lea ebx, [eax + eax*4] */
    if (2u) _cf = (((ebx) >> 30) & 1u); /* 0x00479506: shl ebx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ebx << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ebx = ebx << 2u; /* 0x00479506: shl ebx, 2 */
    edi = MEM32(ebx + 0x5AD4A8); /* 0x00479509: mov edi, dword ptr [ebx + 0x5ad4a8] */
    SET_LO8(eax, MEM8(ebx + 0x5AD4A0)); /* 0x0047950F: mov al, byte ptr [ebx + 0x5ad4a0] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - edi; /* 0x00479515: sub ecx, edi */
    _flag_k = FK_CMP;
    MEM8(esp + 0x1C) = (uint8_t)(LO8(eax)); /* 0x00479517: mov byte ptr [esp + 0x1c], al */
    /* cmp ecx, edx */ /* 0x0047951B: cmp ecx, edx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_B(_flag_a, _flag_b)) goto L_004795D6; /* 0x0047951D: jb 0x4795d6 */

L_00479523:
    edi = MEM32(ebx + 0x5AD4A4); /* 0x00479523: mov edi, dword ptr [ebx + 0x5ad4a4] */
    edx = edi; /* 0x00479529: mov edx, edi */
    MEM32(esp + 0x18) = edi; /* 0x0047952B: mov dword ptr [esp + 0x18], edi */
    /* test edi, edi */ /* 0x0047952F: test edi, edi */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(edi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x10) = edx; /* 0x00479531: mov dword ptr [esp + 0x10], edx */
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004796BF; /* 0x00479535: jne 0x4796bf */

L_0047953B:
    edi = esp + 0x108; /* 0x0047953B: lea edi, [esp + 0x108] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x00479542: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479545: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479547: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479549: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x0047954B: dec ecx */
    _flag_k = FK_DEC;
    /* cmp MEM16(esp + 0x14), LO16(ecx) */ /* 0x0047954C: cmp word ptr [esp + 0x14], cx */
    _flag_a = (uint32_t)(MEM16(esp + 0x14)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    if (CMP_GE(_flag_a, _flag_b)) goto L_004795A3; /* 0x00479551: jge 0x4795a3 */

L_00479553:
    /* test edx, edx */ /* 0x00479553: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004795A3; /* 0x00479555: jne 0x4795a3 */

L_00479557:
    edx = esp + 0x10; /* 0x00479557: lea edx, [esp + 0x10] */
    eax = esp + 0x14; /* 0x0047955B: lea eax, [esp + 0x14] */
    PUSH32(esp, edx); /* 0x0047955F: push edx */
    ecx = esp + 0x20; /* 0x00479560: lea ecx, [esp + 0x20] */
    PUSH32(esp, eax); /* 0x00479564: push eax */
    PUSH32(esp, ecx); /* 0x00479565: push ecx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x00479566: push -1 */
    edx = esp + 0x118; /* 0x00479568: lea edx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x0047956F: push 0 */
    PUSH32(esp, edx); /* 0x00479571: push edx */
    eax = esp + 0x98; /* 0x00479572: lea eax, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479579: push esi */
    PUSH32(esp, eax); /* 0x0047957A: push eax */
    RECOMP_CALL(sub_00409EB0); /* 0x0047957B: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    MEM32(esp + 0x40) = eax; /* 0x00479580: mov dword ptr [esp + 0x40], eax */
    edi = esp + 0x128; /* 0x00479584: lea edi, [esp + 0x128] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047958B: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047958E: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479590: add esp, 0x20 */
    _flag_k = FK_ADD;
    edx = MEM32(esp + 0x10); /* 0x00479593: mov edx, dword ptr [esp + 0x10] */
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479597: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479599: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x0047959B: dec ecx */
    _flag_k = FK_DEC;
    /* cmp MEM16(esp + 0x14), LO16(ecx) */ /* 0x0047959C: cmp word ptr [esp + 0x14], cx */
    _flag_a = (uint32_t)(MEM16(esp + 0x14)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    if (CMP_L(_flag_a, _flag_b)) goto L_00479553; /* 0x004795A1: jl 0x479553 */

L_004795A3:
    edi = MEM32(esp + 0x18); /* 0x004795A3: mov edi, dword ptr [esp + 0x18] */

L_004795A7:
    eax = MEM32(0x5AE30C); /* 0x004795A7: mov eax, dword ptr [0x5ae30c] */
    /* cmp edx, edi */ /* 0x004795AC: cmp edx, edi */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795AE: mov dword ptr [ebx + 0x5ad4a8], eax */
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004795CE; /* 0x004795B4: je 0x4795ce */

L_004795B6:
    /* test edx, edx */ /* 0x004795B6: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_004795C8; /* 0x004795B8: jge 0x4795c8 */

L_004795BA:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(edx);
    _cf = (edx) != 0;
    edx = (uint32_t)(-(int32_t)edx); /* 0x004795BA: neg edx */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = edx; /* 0x004795BC: mov dword ptr [esp + 0x10], edx */
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795C0: mov dword ptr [ebx + 0x5ad4a8], eax */
    goto L_0047963C; /* 0x004795C6: jmp 0x47963c */

L_004795C8:
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x004795C8: mov dword ptr [ebx + 0x5ad4a4], edx */

L_004795CE:
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795CE: mov dword ptr [ebx + 0x5ad4a8], eax */
    goto L_0047963C; /* 0x004795D4: jmp 0x47963c */

L_004795D6:
    eax = MEM32(esp + 0x20); /* 0x004795D6: mov eax, dword ptr [esp + 0x20] */
    /* test eax, eax */ /* 0x004795DA: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047963C; /* 0x004795DC: je 0x47963c */

L_004795DE:
    edi = MEM32(ebx + 0x5AD4A4); /* 0x004795DE: mov edi, dword ptr [ebx + 0x5ad4a4] */
    eax = esp + 0x18; /* 0x004795E4: lea eax, [esp + 0x18] */
    ecx = esp + 0x14; /* 0x004795E8: lea ecx, [esp + 0x14] */
    PUSH32(esp, eax); /* 0x004795EC: push eax */
    edx = esp + 0x20; /* 0x004795ED: lea edx, [esp + 0x20] */
    PUSH32(esp, ecx); /* 0x004795F1: push ecx */
    PUSH32(esp, edx); /* 0x004795F2: push edx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004795F3: push -1 */
    eax = esp + 0x118; /* 0x004795F5: lea eax, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004795FC: push 0 */
    PUSH32(esp, eax); /* 0x004795FE: push eax */
    ecx = esp + 0x98; /* 0x004795FF: lea ecx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479606: push esi */
    PUSH32(esp, ecx); /* 0x00479607: push ecx */
    MEM32(esp + 0x38) = edi; /* 0x00479608: mov dword ptr [esp + 0x38], edi */
    RECOMP_CALL(sub_00409EB0); /* 0x0047960C: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x38); /* 0x00479611: mov edx, dword ptr [esp + 0x38] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479615: add esp, 0x20 */
    _flag_k = FK_ADD;
    /* cmp edx, edi */ /* 0x00479618: cmp edx, edi */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(esp + 0x20) = eax; /* 0x0047961A: mov dword ptr [esp + 0x20], eax */
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00479638; /* 0x0047961E: je 0x479638 */

L_00479620:
    /* test edx, edx */ /* 0x00479620: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_0047962C; /* 0x00479622: jge 0x47962c */

L_00479624:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(edx);
    _cf = (edx) != 0;
    edx = (uint32_t)(-(int32_t)edx); /* 0x00479624: neg edx */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = edx; /* 0x00479626: mov dword ptr [esp + 0x10], edx */
    goto L_0047963C; /* 0x0047962A: jmp 0x47963c */

L_0047962C:
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x0047962C: mov dword ptr [ebx + 0x5ad4a4], edx */
    MEM32(esp + 0x10) = edx; /* 0x00479632: mov dword ptr [esp + 0x10], edx */
    goto L_0047963C; /* 0x00479636: jmp 0x47963c */

L_00479638:
    edx = MEM32(esp + 0x10); /* 0x00479638: mov edx, dword ptr [esp + 0x10] */

L_0047963C:
    ecx = MEM32(esp + 0x1C); /* 0x0047963C: mov ecx, dword ptr [esp + 0x1c] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(0xFFu);
    ebp = ebp & 0xFFu; /* 0x00479640: and ebp, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = ebp; /* 0x00479646: mov eax, ebp */
    edi = MEM32(esp + 0x20); /* 0x00479648: mov edi, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(0xFFu);
    ecx = ecx & 0xFFu; /* 0x0047964C: and ecx, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x2C) = edx; /* 0x00479652: mov dword ptr [esp + 0x2c], edx */
    eax = eax + eax * 4; /* 0x00479656: lea eax, [eax + eax*4] */
    esi = 6; /* 0x00479659: mov esi, 6 */
    if (2u) _cf = (((eax) >> 30) & 1u); /* 0x0047965E: shl eax, 2 */
    if (2u) { _flag_a = recomp_flags_pack((eax << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 2u; /* 0x0047965E: shl eax, 2 */
    edx = esp + 0x2C; /* 0x00479661: lea edx, [esp + 0x2c] */
    MEM32(esp + 0x38) = esi; /* 0x00479665: mov dword ptr [esp + 0x38], esi */
    MEM32(eax + 0x5AD4A0) = ecx; /* 0x00479669: mov dword ptr [eax + 0x5ad4a0], ecx */
    SET_LO16(ecx, MEM16(esp + 0x14)); /* 0x0047966F: mov cx, word ptr [esp + 0x14] */
    MEM32(eax + 0x5AD4AC) = edi; /* 0x00479674: mov dword ptr [eax + 0x5ad4ac], edi */
    MEM16(eax + 0x5AD4B0) = (uint16_t)(LO16(ecx)); /* 0x0047967A: mov word ptr [eax + 0x5ad4b0], cx */
    eax = MEM32(esp + 0x364); /* 0x00479681: mov eax, dword ptr [esp + 0x364] */
    PUSH32(esp, edx); /* 0x00479688: push edx */
    ecx = MEM32(eax + 0x4); /* 0x00479689: mov ecx, dword ptr [eax + 4] */
    edx = MEM32(ecx + 0xC); /* 0x0047968C: mov edx, dword ptr [ecx + 0xc] */
    ecx = MEM32(esp + 0x68); /* 0x0047968F: mov ecx, dword ptr [esp + 0x68] */
    eax = MEM32(edx); /* 0x00479693: mov eax, dword ptr [edx] */
    PUSH32(esp, eax); /* 0x00479695: push eax */
    PUSH32(esp, 0); /* 0x00479696: push 0 */
    PUSH32(esp, ecx); /* 0x00479698: push ecx */
    RECOMP_CALL(sub_00485190); /* 0x00479699: call 0x485190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x37C); /* 0x0047969E: mov eax, dword ptr [esp + 0x37c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004796A5: add esp, 0x10 */
    _flag_k = FK_ADD;
    MEM32(eax) = edi; /* 0x004796A8: mov dword ptr [eax], edi */
    MEM32(eax + 0xC) = esi; /* 0x004796AA: mov dword ptr [eax + 0xc], esi */
    eax = MEM32(esp + 0x368); /* 0x004796AD: mov eax, dword ptr [esp + 0x368] */
    edi = POP32_VAL(esp); /* 0x004796B4: pop edi */
    esi = POP32_VAL(esp); /* 0x004796B5: pop esi */
    ebp = POP32_VAL(esp); /* 0x004796B6: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004796B7: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x350u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x350u; /* 0x004796B8: add esp, 0x350 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004796BE: ret  */

L_004796BF:
    ecx = esp + 0x10; /* 0x004796BF: lea ecx, [esp + 0x10] */
    edx = esp + 0x14; /* 0x004796C3: lea edx, [esp + 0x14] */
    PUSH32(esp, ecx); /* 0x004796C7: push ecx */
    eax = esp + 0x20; /* 0x004796C8: lea eax, [esp + 0x20] */
    PUSH32(esp, edx); /* 0x004796CC: push edx */
    PUSH32(esp, eax); /* 0x004796CD: push eax */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004796CE: push -1 */
    ecx = esp + 0x118; /* 0x004796D0: lea ecx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004796D7: push 0 */
    PUSH32(esp, ecx); /* 0x004796D9: push ecx */
    edx = esp + 0x98; /* 0x004796DA: lea edx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x004796E1: push esi */
    PUSH32(esp, edx); /* 0x004796E2: push edx */
    RECOMP_CALL(sub_00409EB0); /* 0x004796E3: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x30); /* 0x004796E8: mov edx, dword ptr [esp + 0x30] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x004796EC: add esp, 0x20 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = eax; /* 0x004796EF: mov dword ptr [esp + 0x20], eax */
    goto L_004795A7; /* 0x004796F3: jmp 0x4795a7 */

}

void sub_0047908A(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x0047908Au);

    goto L_0047908A;

L_00478FF0:
    SET_LO8(ecx, MEM8(ebp)); /* 0x00478FF0: mov cl, byte ptr [ebp] */
    /* cmp LO8(ecx), 0x2Fu */ /* 0x00478FF3: cmp cl, 0x2f */
    _flag_a = (uint32_t)(LO8(ecx)) << 24; _flag_b = (uint32_t)(0x2Fu) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004790F7; /* 0x00478FF6: jne 0x4790f7 */

L_00478FFC:
    /* cmp MEM8(ebp + 0x1), 0x25u */ /* 0x00478FFC: cmp byte ptr [ebp + 1], 0x25 */
    _flag_a = (uint32_t)(MEM8(ebp + 0x1)) << 24; _flag_b = (uint32_t)(0x25u) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004790F7; /* 0x00479000: jne 0x4790f7 */

L_00479006:
    eax = (int32_t)(int8_t)MEM8(ebp + 0x2); /* 0x00479006: movsx eax, byte ptr [ebp + 2] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFFFFFBAu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    eax = eax + 0xFFFFFFBAu; /* 0x0047900A: add eax, -0x46 */
    _flag_k = FK_ADD;
    /* cmp eax, 0x23u */ /* 0x0047900D: cmp eax, 0x23 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0x23u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_A(_flag_a, _flag_b)) goto L_004790F7; /* 0x00479010: ja 0x4790f7 */

L_00479016:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    edx = 0; /* 0x00479016: xor edx, edx */
    _cf = 0;
    _flag_k = FK_TEST;
    SET_LO8(edx, MEM8(eax + 0x479744)); /* 0x00479018: mov dl, byte ptr [eax + 0x479744] */
    { uint32_t _jt = MEM32(edx * 4 + 0x479730); /* 0x0047901E: jmp dword ptr [edx*4 + 0x479730] */
    switch (_jt) {
    case 0x00479025u: goto L_00479025;
    case 0x0047908Au: goto L_0047908A;
    case 0x004790F7u: goto L_004790F7;
    default: RECOMP_ITAIL(_jt); return;
    } }

L_00479025:
    eax = ebp + 0x3; /* 0x00479025: lea eax, [ebp + 3] */
    PUSH32(esp, eax); /* 0x00479028: push eax */
    RECOMP_CALL(sub_004610A8); /* 0x00479029: call 0x4610a8 */
    RECOMP_FLAGS_IN();
    edx = MEM32(eax * 4 + 0x596D00); /* 0x0047902E: mov edx, dword ptr [eax*4 + 0x596d00] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479035: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x6C; /* 0x00479038: lea ecx, [esp + 0x6c] */
    PUSH32(esp, 0xAu); /* 0x0047903C: push 0xa */
    PUSH32(esp, ecx); /* 0x0047903E: push ecx */
    PUSH32(esp, edx); /* 0x0047903F: push edx */
    RECOMP_CALL(sub_0049B3A0); /* 0x00479040: call 0x49b3a0 */
    RECOMP_FLAGS_IN();
    edi = esp + 0x78; /* 0x00479045: lea edi, [esp + 0x78] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x00479049: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047904C: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0047904E: add esp, 0xc */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479051: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479053: not ecx */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ecx; /* 0x00479055: sub edi, ecx */
    _flag_k = FK_CMP;
    eax = ecx; /* 0x00479057: mov eax, ecx */
    esi = edi; /* 0x00479059: mov esi, edi */
    edi = ebx; /* 0x0047905B: mov edi, ebx */
    if (2u) _cf = (((ecx) >> 1) & 1u); /* 0x0047905D: shr ecx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ecx >> 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 2u; /* 0x0047905D: shr ecx, 2 */
    { uint32_t _b = ecx * 4u; /* 0x00479060: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    ecx = eax; /* 0x00479062: mov ecx, eax */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479064: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    ecx = ecx & 3; /* 0x00479066: and ecx, 3 */
    _cf = 0;
    _flag_k = FK_TEST;
    { uint32_t _b = ecx * 1u; /* 0x00479069: rep movsb byte ptr es:[edi], byte ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 1u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    edi = esp + 0x6C; /* 0x0047906B: lea edi, [esp + 0x6c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047906F: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479072: repne scasb al, byte ptr es:[edi] */
    SET_LO8(eax, MEM8(ebp)); /* 0x00479074: mov al, byte ptr [ebp] */
    ecx = ~ecx; /* 0x00479077: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479079: dec ecx */
    _flag_k = FK_DEC;
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ebx = ebx + ecx; /* 0x0047907A: add ebx, ecx */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x3Au */ /* 0x0047907C: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004790FA; /* 0x0047907E: je 0x4790fa */

L_00479080:
    SET_LO8(eax, MEM8(ebp + 0x1)); /* 0x00479080: mov al, byte ptr [ebp + 1] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(1);
    ebp = ebp + 1; /* 0x00479083: inc ebp */
    _flag_k = FK_INC;
    /* cmp LO8(eax), 0x3Au */ /* 0x00479084: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_00479080; /* 0x00479086: jne 0x479080 */

L_00479088:
    goto L_004790FA; /* 0x00479088: jmp 0x4790fa */

L_0047908A:
    ecx = ebp + 0x3; /* 0x0047908A: lea ecx, [ebp + 3] */
    PUSH32(esp, ecx); /* 0x0047908D: push ecx */
    RECOMP_CALL(sub_004610A8); /* 0x0047908E: call 0x4610a8 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(eax * 4 + 0x596BE0)); /* 0x00479093: fld dword ptr [eax*4 + 0x596be0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0047909A: add esp, 4 */
    _flag_k = FK_ADD;
    edx = esp + 0x6C; /* 0x0047909D: lea edx, [esp + 0x6c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esp = esp - 8; /* 0x004790A1: sub esp, 8 */
    _flag_k = FK_CMP;
    { double _v = fp_pop(); *(double*)ADDR(esp) = _v; } /* 0x004790A4: fstp qword ptr [esp] */
    PUSH32(esp, 0x004A640Cu); /* 0x004790A7: push 0x4a640c */
    PUSH32(esp, edx); /* 0x004790AC: push edx */
    RECOMP_CALL(sub_004610AE); /* 0x004790AD: call 0x4610ae */
    RECOMP_FLAGS_IN();
    edi = esp + 0x7C; /* 0x004790B2: lea edi, [esp + 0x7c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x004790B6: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004790B9: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004790BB: add esp, 0x10 */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x004790BE: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x004790C0: not ecx */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ecx; /* 0x004790C2: sub edi, ecx */
    _flag_k = FK_CMP;
    eax = ecx; /* 0x004790C4: mov eax, ecx */
    esi = edi; /* 0x004790C6: mov esi, edi */
    edi = ebx; /* 0x004790C8: mov edi, ebx */
    if (2u) _cf = (((ecx) >> 1) & 1u); /* 0x004790CA: shr ecx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ecx >> 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 2u; /* 0x004790CA: shr ecx, 2 */
    { uint32_t _b = ecx * 4u; /* 0x004790CD: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    ecx = eax; /* 0x004790CF: mov ecx, eax */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004790D1: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    ecx = ecx & 3; /* 0x004790D3: and ecx, 3 */
    _cf = 0;
    _flag_k = FK_TEST;
    { uint32_t _b = ecx * 1u; /* 0x004790D6: rep movsb byte ptr es:[edi], byte ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 1u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    edi = esp + 0x6C; /* 0x004790D8: lea edi, [esp + 0x6c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x004790DC: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x004790DF: repne scasb al, byte ptr es:[edi] */
    SET_LO8(eax, MEM8(ebp)); /* 0x004790E1: mov al, byte ptr [ebp] */
    ecx = ~ecx; /* 0x004790E4: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x004790E6: dec ecx */
    _flag_k = FK_DEC;
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ebx = ebx + ecx; /* 0x004790E7: add ebx, ecx */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x3Au */ /* 0x004790E9: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004790FA; /* 0x004790EB: je 0x4790fa */

L_004790ED:
    SET_LO8(eax, MEM8(ebp + 0x1)); /* 0x004790ED: mov al, byte ptr [ebp + 1] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(1);
    ebp = ebp + 1; /* 0x004790F0: inc ebp */
    _flag_k = FK_INC;
    /* cmp LO8(eax), 0x3Au */ /* 0x004790F1: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004790ED; /* 0x004790F3: jne 0x4790ed */

L_004790F5:
    goto L_004790FA; /* 0x004790F5: jmp 0x4790fa */

L_004790F7:
    MEM8(ebx) = (uint8_t)(LO8(ecx)); /* 0x004790F7: mov byte ptr [ebx], cl */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(1);
    ebx = ebx + 1; /* 0x004790F9: inc ebx */
    _flag_k = FK_INC;

L_004790FA:
    SET_LO8(eax, MEM8(ebp + 0x1)); /* 0x004790FA: mov al, byte ptr [ebp + 1] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(1);
    ebp = ebp + 1; /* 0x004790FD: inc ebp */
    _flag_k = FK_INC;
    /* test LO8(eax), LO8(eax) */ /* 0x004790FE: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_NZ(_flag_a, _flag_b)) goto L_00478FF0; /* 0x00479100: jne 0x478ff0 */

L_00479106:
    eax = MEM32(esp + 0x368); /* 0x00479106: mov eax, dword ptr [esp + 0x368] */
    edx = esp + 0x2C; /* 0x0047910D: lea edx, [esp + 0x2c] */
    MEM8(ebx) = (uint8_t)(0); /* 0x00479111: mov byte ptr [ebx], 0 */
    PUSH32(esp, edx); /* 0x00479114: push edx */
    SET_LO8(ecx, MEM8(eax)); /* 0x00479115: mov cl, byte ptr [eax] */
    PUSH32(esp, eax); /* 0x00479117: push eax */
    eax = MEM32(esp + 0x36C); /* 0x00479118: mov eax, dword ptr [esp + 0x36c] */
    MEM8(esp + 0x6C) = (uint8_t)(LO8(ecx)); /* 0x0047911F: mov byte ptr [esp + 0x6c], cl */
    PUSH32(esp, eax); /* 0x00479123: push eax */
    RECOMP_CALL(sub_00484520); /* 0x00479124: call 0x484520 */
    RECOMP_FLAGS_IN();
    esi = MEM32(esp + 0x34); /* 0x00479129: mov esi, dword ptr [esp + 0x34] */
    edx = MEM32(esp + 0x38); /* 0x0047912D: mov edx, dword ptr [esp + 0x38] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00479131: add esp, 0xc */
    _flag_k = FK_ADD;
    MEM32(esp + 0x368) = eax; /* 0x00479134: mov dword ptr [esp + 0x368], eax */
    /* test esi, esi */ /* 0x0047913B: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x10) = edx; /* 0x0047913D: mov dword ptr [esp + 0x10], edx */
    if (TEST_Z(_flag_a, _flag_b)) goto L_004791BE; /* 0x00479141: je 0x4791be */

L_00479143:
    PUSH32(esp, esi); /* 0x00479143: push esi */
    RECOMP_CALL(sub_0040A1B0); /* 0x00479144: call 0x40a1b0 */
    RECOMP_FLAGS_IN();
    MEM8(esp + 0x28) = (uint8_t)(LO8(eax)); /* 0x00479149: mov byte ptr [esp + 0x28], al */
    edi = esp + 0x10C; /* 0x0047914D: lea edi, [esp + 0x10c] */
    ebp = MEM32(esp + 0x28); /* 0x00479154: mov ebp, dword ptr [esp + 0x28] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479158: add esp, 4 */
    _flag_k = FK_ADD;
    eax = ebp; /* 0x0047915B: mov eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x0047915D: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = eax + eax * 4; /* 0x00479162: lea eax, [eax + eax*4] */
    if (2u) _cf = (((eax) >> 30) & 1u); /* 0x00479165: shl eax, 2 */
    if (2u) { _flag_a = recomp_flags_pack((eax << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 2u; /* 0x00479165: shl eax, 2 */
    SET_LO8(ecx, MEM8(eax + 0x5AD4A0)); /* 0x00479168: mov cl, byte ptr [eax + 0x5ad4a0] */
    SET_LO16(edx, MEM16(eax + 0x5AD4B0)); /* 0x0047916E: mov dx, word ptr [eax + 0x5ad4b0] */
    ebx = MEM32(eax + 0x5AD4AC); /* 0x00479175: mov ebx, dword ptr [eax + 0x5ad4ac] */
    MEM8(esp + 0x1C) = (uint8_t)(LO8(ecx)); /* 0x0047917B: mov byte ptr [esp + 0x1c], cl */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047917F: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479182: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479184: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479186: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479188: dec ecx */
    _flag_k = FK_DEC;
    MEM32(esp + 0x14) = edx; /* 0x00479189: mov dword ptr [esp + 0x14], edx */
    /* cmp LO16(edx), LO16(ecx) */ /* 0x0047918D: cmp dx, cx */
    _flag_a = (uint32_t)(LO16(edx)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    MEM32(esp + 0x20) = ebx; /* 0x00479190: mov dword ptr [esp + 0x20], ebx */
    if (CMP_L(_flag_a, _flag_b)) goto L_004791B8; /* 0x00479194: jl 0x4791b8 */

L_00479196:
    eax = MEM32(esp + 0x36C); /* 0x00479196: mov eax, dword ptr [esp + 0x36c] */
    MEM32(eax) = ebx; /* 0x0047919D: mov dword ptr [eax], ebx */
    MEM32(eax + 0xC) = 6; /* 0x0047919F: mov dword ptr [eax + 0xc], 6 */
    eax = MEM32(esp + 0x368); /* 0x004791A6: mov eax, dword ptr [esp + 0x368] */
    edi = POP32_VAL(esp); /* 0x004791AD: pop edi */
    esi = POP32_VAL(esp); /* 0x004791AE: pop esi */
    ebp = POP32_VAL(esp); /* 0x004791AF: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004791B0: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x350u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x350u; /* 0x004791B1: add esp, 0x350 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004791B7: ret  */

L_004791B8:
    edx = MEM32(esp + 0x10); /* 0x004791B8: mov edx, dword ptr [esp + 0x10] */
    goto L_004791C2; /* 0x004791BC: jmp 0x4791c2 */

L_004791BE:
    ebp = MEM32(esp + 0x24); /* 0x004791BE: mov ebp, dword ptr [esp + 0x24] */

L_004791C2:
    /* test esi, esi */ /* 0x004791C2: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004794F6; /* 0x004791C4: jne 0x4794f6 */

L_004791CA:
    esi = MEM32(esp + 0x18); /* 0x004791CA: mov esi, dword ptr [esp + 0x18] */
    MEM32(esp + 0x40) = 0x3F800000u; /* 0x004791CE: mov dword ptr [esp + 0x40], 0x3f800000 */
    /* test esi, esi */ /* 0x004791D6: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x44) = 0x3F800000u; /* 0x004791D8: mov dword ptr [esp + 0x44], 0x3f800000 */
    MEM32(esp + 0x48) = 0x3F800000u; /* 0x004791E0: mov dword ptr [esp + 0x48], 0x3f800000 */
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047963C; /* 0x004791E8: je 0x47963c */

L_004791EE:
    PUSH32(esp, esi); /* 0x004791EE: push esi */
    RECOMP_CALL(sub_0040C4A0); /* 0x004791EF: call 0x40c4a0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004791F4: add esp, 4 */
    _flag_k = FK_ADD;
    /* test LO8(eax), LO8(eax) */ /* 0x004791F7: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_00479638; /* 0x004791F9: je 0x479638 */

L_004791FF:
    edx = MEM32(esi + 0x4); /* 0x004791FF: mov edx, dword ptr [esi + 4] */
    eax = esp + 0xB0; /* 0x00479202: lea eax, [esp + 0xb0] */
    PUSH32(esp, eax); /* 0x00479209: push eax */
    esi = MEM32(edx + 0x4); /* 0x0047920A: mov esi, dword ptr [edx + 4] */
    RECOMP_CALL(sub_00445820); /* 0x0047920D: call 0x445820 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479212: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x40; /* 0x00479215: lea ecx, [esp + 0x40] */
    edx = esp + 0xB0; /* 0x00479219: lea edx, [esp + 0xb0] */
    PUSH32(esp, ecx); /* 0x00479220: push ecx */
    PUSH32(esp, edx); /* 0x00479221: push edx */
    RECOMP_CALL(sub_004475D0); /* 0x00479222: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(esp + 0x36C); /* 0x00479227: mov ecx, dword ptr [esp + 0x36c] */
    edx = MEM32(0x5AEEF0); /* 0x0047922E: mov edx, dword ptr [0x5aeef0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00479234: add esp, 8 */
    _flag_k = FK_ADD;
    eax = esp + 0xB0; /* 0x00479237: lea eax, [esp + 0xb0] */
    PUSH32(esp, eax); /* 0x0047923E: push eax */
    PUSH32(esp, 0); /* 0x0047923F: push 0 */
    PUSH32(esp, ecx); /* 0x00479241: push ecx */
    PUSH32(esp, edx); /* 0x00479242: push edx */
    PUSH32(esp, esi); /* 0x00479243: push esi */
    RECOMP_CALL(sub_0040C4E0); /* 0x00479244: call 0x40c4e0 */
    RECOMP_FLAGS_IN();
    esi = eax; /* 0x00479249: mov esi, eax */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x0047924B: add esp, 0x14 */
    _flag_k = FK_ADD;
    /* test esi, esi */ /* 0x0047924E: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00479638; /* 0x00479250: je 0x479638 */

L_00479256:
    eax = MEM32(esi + 0x4); /* 0x00479256: mov eax, dword ptr [esi + 4] */
    ebp = MEM32(esp + 0x10); /* 0x00479259: mov ebp, dword ptr [esp + 0x10] */
    ecx = MEM32(eax); /* 0x0047925D: mov ecx, dword ptr [eax] */
    MEM8(ecx + 0x8E) = (uint8_t)(1); /* 0x0047925F: mov byte ptr [ecx + 0x8e], 1 */
    RECOMP_CALL(sub_0040A1E0); /* 0x00479266: call 0x40a1e0 */
    RECOMP_FLAGS_IN();
    MEM8(esp + 0x24) = (uint8_t)(LO8(eax)); /* 0x0047926B: mov byte ptr [esp + 0x24], al */
    ecx = MEM32(0x5AE30C); /* 0x0047926F: mov ecx, dword ptr [0x5ae30c] */
    eax = MEM32(esp + 0x24); /* 0x00479275: mov eax, dword ptr [esp + 0x24] */
    edx = MEM32(esp + 0x10); /* 0x00479279: mov edx, dword ptr [esp + 0x10] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x0047927D: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    ebx = eax + eax * 4; /* 0x00479282: lea ebx, [eax + eax*4] */
    MEM32(eax * 4 + 0x5ACFA0) = esi; /* 0x00479285: mov dword ptr [eax*4 + 0x5acfa0], esi */
    if (2u) _cf = (((ebx) >> 30) & 1u); /* 0x0047928C: shl ebx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ebx << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ebx = ebx << 2u; /* 0x0047928C: shl ebx, 2 */
    MEM32(ebx + 0x5AD4A8) = ecx; /* 0x0047928F: mov dword ptr [ebx + 0x5ad4a8], ecx */
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x00479295: mov dword ptr [ebx + 0x5ad4a4], edx */
    /* cmp MEM32(esi), 2 */ /* 0x0047929B: cmp dword ptr [esi], 2 */
    _flag_a = (uint32_t)(MEM32(esi)); _flag_b = (uint32_t)(2);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004792A4; /* 0x0047929E: je 0x4792a4 */

L_004792A0:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004792A0: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    goto L_004792A7; /* 0x004792A2: jmp 0x4792a7 */

L_004792A4:
    eax = MEM32(esi + 0x4); /* 0x004792A4: mov eax, dword ptr [esi + 4] */

L_004792A7:
    ecx = MEM32(esp + 0x364); /* 0x004792A7: mov ecx, dword ptr [esp + 0x364] */
    MEM32(esp + 0x2C) = eax; /* 0x004792AE: mov dword ptr [esp + 0x2c], eax */
    eax = esp + 0x2C; /* 0x004792B2: lea eax, [esp + 0x2c] */
    MEM32(esp + 0x38) = 0xBu; /* 0x004792B6: mov dword ptr [esp + 0x38], 0xb */
    edx = MEM32(ecx + 0x4); /* 0x004792BE: mov edx, dword ptr [ecx + 4] */
    PUSH32(esp, eax); /* 0x004792C1: push eax */
    eax = MEM32(edx + 0xC); /* 0x004792C2: mov eax, dword ptr [edx + 0xc] */
    edx = MEM32(esp + 0x40); /* 0x004792C5: mov edx, dword ptr [esp + 0x40] */
    ecx = MEM32(eax); /* 0x004792C9: mov ecx, dword ptr [eax] */
    PUSH32(esp, ecx); /* 0x004792CB: push ecx */
    PUSH32(esp, 0); /* 0x004792CC: push 0 */
    PUSH32(esp, edx); /* 0x004792CE: push edx */
    RECOMP_CALL(sub_00485190); /* 0x004792CF: call 0x485190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x20); /* 0x004792D4: mov eax, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004792D8: add esp, 0x10 */
    _flag_k = FK_ADD;
    /* test eax, eax */ /* 0x004792DB: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_0047932E; /* 0x004792DD: jne 0x47932e */

L_004792DF:
    eax = esp + 0x10; /* 0x004792DF: lea eax, [esp + 0x10] */
    ecx = esp + 0x14; /* 0x004792E3: lea ecx, [esp + 0x14] */
    PUSH32(esp, eax); /* 0x004792E7: push eax */
    edx = esp + 0x20; /* 0x004792E8: lea edx, [esp + 0x20] */
    PUSH32(esp, ecx); /* 0x004792EC: push ecx */
    PUSH32(esp, edx); /* 0x004792ED: push edx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004792EE: push -1 */
    eax = esp + 0x118; /* 0x004792F0: lea eax, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004792F7: push 0 */
    PUSH32(esp, eax); /* 0x004792F9: push eax */
    ecx = esp + 0x98; /* 0x004792FA: lea ecx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479301: push esi */
    PUSH32(esp, ecx); /* 0x00479302: push ecx */
    MEM32(esp + 0x34) = 0xFFFFFFFFu; /* 0x00479303: mov dword ptr [esp + 0x34], 0xffffffff */
    RECOMP_CALL(sub_00409EB0); /* 0x0047930B: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    MEM32(esp + 0x40) = eax; /* 0x00479310: mov dword ptr [esp + 0x40], eax */
    edi = esp + 0x128; /* 0x00479314: lea edi, [esp + 0x128] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047931B: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047931E: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479320: add esp, 0x20 */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479323: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479325: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479327: dec ecx */
    _flag_k = FK_DEC;
    MEM32(esp + 0x14) = ecx; /* 0x00479328: mov dword ptr [esp + 0x14], ecx */
    goto L_0047935E; /* 0x0047932C: jmp 0x47935e */

L_0047932E:
    edx = esp + 0x10; /* 0x0047932E: lea edx, [esp + 0x10] */
    eax = esp + 0x14; /* 0x00479332: lea eax, [esp + 0x14] */
    PUSH32(esp, edx); /* 0x00479336: push edx */
    ecx = esp + 0x20; /* 0x00479337: lea ecx, [esp + 0x20] */
    PUSH32(esp, eax); /* 0x0047933B: push eax */
    PUSH32(esp, ecx); /* 0x0047933C: push ecx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x0047933D: push -1 */
    edx = esp + 0x118; /* 0x0047933F: lea edx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x00479346: push 0 */
    PUSH32(esp, edx); /* 0x00479348: push edx */
    eax = esp + 0x98; /* 0x00479349: lea eax, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479350: push esi */
    PUSH32(esp, eax); /* 0x00479351: push eax */
    RECOMP_CALL(sub_00409EB0); /* 0x00479352: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479357: add esp, 0x20 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = eax; /* 0x0047935A: mov dword ptr [esp + 0x20], eax */

L_0047935E:
    eax = MEM32(esp + 0x10); /* 0x0047935E: mov eax, dword ptr [esp + 0x10] */
    /* cmp eax, ebp */ /* 0x00479362: cmp eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ebp);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00479378; /* 0x00479364: je 0x479378 */

L_00479366:
    /* test eax, eax */ /* 0x00479366: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_00479372; /* 0x00479368: jge 0x479372 */

L_0047936A:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(eax);
    _cf = (eax) != 0;
    eax = (uint32_t)(-(int32_t)eax); /* 0x0047936A: neg eax */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = eax; /* 0x0047936C: mov dword ptr [esp + 0x10], eax */
    goto L_00479378; /* 0x00479370: jmp 0x479378 */

L_00479372:
    MEM32(ebx + 0x5AD4A4) = eax; /* 0x00479372: mov dword ptr [ebx + 0x5ad4a4], eax */

L_00479378:
    ecx = esp + 0x80; /* 0x00479378: lea ecx, [esp + 0x80] */
    edx = esp + 0x108; /* 0x0047937F: lea edx, [esp + 0x108] */
    PUSH32(esp, ecx); /* 0x00479386: push ecx */
    PUSH32(esp, edx); /* 0x00479387: push edx */
    RECOMP_CALL(sub_004096B0); /* 0x00479388: call 0x4096b0 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esi + 0x4); /* 0x0047938D: mov eax, dword ptr [esi + 4] */
    edi = MEM32(esi + 0x24); /* 0x00479390: mov edi, dword ptr [esi + 0x24] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00479393: add esp, 8 */
    _flag_k = FK_ADD;
    ebx = MEM32(eax + 0x8); /* 0x00479396: mov ebx, dword ptr [eax + 8] */
    SET_LO8(eax, MEM8(0x4A63A4)); /* 0x00479399: mov al, byte ptr [0x4a63a4] */
    /* test LO8(eax), LO8(eax) */ /* 0x0047939E: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047948C; /* 0x004793A0: je 0x47948c */

L_004793A6:
    ecx = MEM32(0x5AE400); /* 0x004793A6: mov ecx, dword ptr [0x5ae400] */
    edx = MEM32(0x5AE3FC); /* 0x004793AC: mov edx, dword ptr [0x5ae3fc] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004793B2: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x50) = ecx; /* 0x004793B4: mov dword ptr [esp + 0x50], ecx */
    MEM32(esp + 0x54) = eax; /* 0x004793B8: mov dword ptr [esp + 0x54], eax */
    PUSH32(esp, esi); /* 0x004793BC: push esi */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793BD: fild qword ptr [esp + 0x54] */
    MEM32(esp + 0x54) = edx; /* 0x004793C1: mov dword ptr [esp + 0x54], edx */
    MEM32(esp + 0x58) = eax; /* 0x004793C5: mov dword ptr [esp + 0x58], eax */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793C9: fild qword ptr [esp + 0x54] */
    fp_xch(1); /* 0x004793CD: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA6C), 1); /* 0x004793CF: fmul dword ptr [0x49fa6c] */
    fp_xch(1); /* 0x004793D5: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA70), 1); /* 0x004793D7: fmul dword ptr [0x49fa70] */
    fp_xch(1); /* 0x004793DD: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x1C) = _v; } /* 0x004793DF: fstp dword ptr [esp + 0x1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x50) = _v; } /* 0x004793E3: fstp dword ptr [esp + 0x50] */
    RECOMP_CALL(sub_0045CD40); /* 0x004793E7: call 0x45cd40 */
    RECOMP_FLAGS_IN();
    fp_push((double)(int32_t)MEM32(esp + 0x64)); /* 0x004793EC: fild dword ptr [esp + 0x64] */
    fp_push((double)(int32_t)MEM32(esp + 0x6C)); /* 0x004793F0: fild dword ptr [esp + 0x6c] */
    SET_LO8(eax, MEM8(esp + 0xB0)); /* 0x004793F4: mov al, byte ptr [esp + 0xb0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004793FB: add esp, 4 */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x63u */ /* 0x004793FE: cmp al, 0x63 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x63u) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479400: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x00479406: fxch st(1) */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479408: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x0047940E: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x3C) = _v; } /* 0x00479410: fstp dword ptr [esp + 0x3c] */
    ecx = MEM32(esp + 0x3C); /* 0x00479414: mov ecx, dword ptr [esp + 0x3c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x28) = _v; } /* 0x00479418: fstp dword ptr [esp + 0x28] */
    eax = MEM32(esp + 0x28); /* 0x0047941C: mov eax, dword ptr [esp + 0x28] */
    PUSH32(esp, eax); /* 0x00479420: push eax */
    PUSH32(esp, ecx); /* 0x00479421: push ecx */
    if (CMP_NE(_flag_a, _flag_b)) goto L_00479456; /* 0x00479422: jne 0x479456 */

L_00479424:
    edx = esp + 0x48; /* 0x00479424: lea edx, [esp + 0x48] */
    PUSH32(esp, 0x3F000000u); /* 0x00479428: push 0x3f000000 */
    PUSH32(esp, edx); /* 0x0047942D: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x0047942E: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x00479433: call 0x423490 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(esp + 0x94)); /* 0x00479438: fld dword ptr [esp + 0x94] */
    _st[0] *= (double)*(float*)ADDR(0x49FA64); /* 0x0047943F: fmul dword ptr [0x49fa64] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479445: add esp, 0x14 */
    _flag_k = FK_ADD;
    _st[0] = (double)*(float*)ADDR(esp + 0x40) - _st[0]; /* 0x00479448: fsubr dword ptr [esp + 0x40] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x18); /* 0x0047944C: fmul dword ptr [esp + 0x18] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x40) = _v; } /* 0x00479450: fstp dword ptr [esp + 0x40] */
    goto L_00479476; /* 0x00479454: jmp 0x479476 */

L_00479456:
    fp_push((double)(int32_t)MEM32(esp + 0x60)); /* 0x00479456: fild dword ptr [esp + 0x60] */
    PUSH32(esp, ecx); /* 0x0047945A: push ecx */
    edx = esp + 0x4C; /* 0x0047945B: lea edx, [esp + 0x4c] */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x0047945F: fmul dword ptr [0x49fa74] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x00479465: fstp dword ptr [esp] */
    PUSH32(esp, edx); /* 0x00479468: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x00479469: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x0047946E: call 0x423490 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479473: add esp, 0x14 */
    _flag_k = FK_ADD;

L_00479476:
    eax = MEM32(esp + 0x18); /* 0x00479476: mov eax, dword ptr [esp + 0x18] */
    ecx = MEM32(esp + 0x4C); /* 0x0047947A: mov ecx, dword ptr [esp + 0x4c] */
    MEM32(edi) = 4; /* 0x0047947E: mov dword ptr [edi], 4 */
    MEM32(edi + 0x34) = eax; /* 0x00479484: mov dword ptr [edi + 0x34], eax */
    MEM32(edi + 0x54) = ecx; /* 0x00479487: mov dword ptr [edi + 0x54], ecx */
    goto L_004794AD; /* 0x0047948A: jmp 0x4794ad */

L_0047948C:
    PUSH32(esp, esi); /* 0x0047948C: push esi */
    RECOMP_CALL(sub_0045CD80); /* 0x0047948D: call 0x45cd80 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x50); /* 0x00479492: mov edx, dword ptr [esp + 0x50] */
    eax = MEM32(esp + 0x60); /* 0x00479496: mov eax, dword ptr [esp + 0x60] */
    ecx = MEM32(esp + 0x54); /* 0x0047949A: mov ecx, dword ptr [esp + 0x54] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0047949E: add esp, 4 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x40) = edx; /* 0x004794A1: mov dword ptr [esp + 0x40], edx */
    MEM32(esp + 0x44) = eax; /* 0x004794A5: mov dword ptr [esp + 0x44], eax */
    MEM32(esp + 0x48) = ecx; /* 0x004794A9: mov dword ptr [esp + 0x48], ecx */

L_004794AD:
    edx = esp + 0x40; /* 0x004794AD: lea edx, [esp + 0x40] */
    PUSH32(esp, edx); /* 0x004794B1: push edx */
    PUSH32(esp, edi); /* 0x004794B2: push edi */
    RECOMP_CALL(sub_004475D0); /* 0x004794B3: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x004794B8: add esp, 8 */
    _flag_k = FK_ADD;
    /* test ebx, ebx */ /* 0x004794BB: test ebx, ebx */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ebx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_004794D7; /* 0x004794BD: je 0x4794d7 */

L_004794BF:
    PUSH32(esp, ebx); /* 0x004794BF: push ebx */
    RECOMP_CALL(sub_004457C0); /* 0x004794C0: call 0x4457c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794C5: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x40; /* 0x004794C8: lea ecx, [esp + 0x40] */
    PUSH32(esp, ecx); /* 0x004794CC: push ecx */
    PUSH32(esp, esi); /* 0x004794CD: push esi */
    PUSH32(esp, eax); /* 0x004794CE: push eax */
    RECOMP_CALL(sub_00433D90); /* 0x004794CF: call 0x433d90 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004794D4: add esp, 0xc */
    _flag_k = FK_ADD;

L_004794D7:
    PUSH32(esp, esi); /* 0x004794D7: push esi */
    RECOMP_CALL(sub_0045D3C0); /* 0x004794D8: call 0x45d3c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794DD: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, esi); /* 0x004794E0: push esi */
    RECOMP_CALL(sub_00410560); /* 0x004794E1: call 0x410560 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x14); /* 0x004794E6: mov edx, dword ptr [esp + 0x14] */
    ebp = MEM32(esp + 0x28); /* 0x004794EA: mov ebp, dword ptr [esp + 0x28] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794EE: add esp, 4 */
    _flag_k = FK_ADD;
    goto L_0047963C; /* 0x004794F1: jmp 0x47963c */

L_004794F6:
    eax = ebp; /* 0x004794F6: mov eax, ebp */
    ecx = MEM32(0x5AE30C); /* 0x004794F8: mov ecx, dword ptr [0x5ae30c] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x004794FE: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    ebx = eax + eax * 4; /* 0x00479503: lea ebx, [eax + eax*4] */
    if (2u) _cf = (((ebx) >> 30) & 1u); /* 0x00479506: shl ebx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ebx << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ebx = ebx << 2u; /* 0x00479506: shl ebx, 2 */
    edi = MEM32(ebx + 0x5AD4A8); /* 0x00479509: mov edi, dword ptr [ebx + 0x5ad4a8] */
    SET_LO8(eax, MEM8(ebx + 0x5AD4A0)); /* 0x0047950F: mov al, byte ptr [ebx + 0x5ad4a0] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - edi; /* 0x00479515: sub ecx, edi */
    _flag_k = FK_CMP;
    MEM8(esp + 0x1C) = (uint8_t)(LO8(eax)); /* 0x00479517: mov byte ptr [esp + 0x1c], al */
    /* cmp ecx, edx */ /* 0x0047951B: cmp ecx, edx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_B(_flag_a, _flag_b)) goto L_004795D6; /* 0x0047951D: jb 0x4795d6 */

L_00479523:
    edi = MEM32(ebx + 0x5AD4A4); /* 0x00479523: mov edi, dword ptr [ebx + 0x5ad4a4] */
    edx = edi; /* 0x00479529: mov edx, edi */
    MEM32(esp + 0x18) = edi; /* 0x0047952B: mov dword ptr [esp + 0x18], edi */
    /* test edi, edi */ /* 0x0047952F: test edi, edi */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(edi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x10) = edx; /* 0x00479531: mov dword ptr [esp + 0x10], edx */
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004796BF; /* 0x00479535: jne 0x4796bf */

L_0047953B:
    edi = esp + 0x108; /* 0x0047953B: lea edi, [esp + 0x108] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x00479542: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479545: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479547: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479549: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x0047954B: dec ecx */
    _flag_k = FK_DEC;
    /* cmp MEM16(esp + 0x14), LO16(ecx) */ /* 0x0047954C: cmp word ptr [esp + 0x14], cx */
    _flag_a = (uint32_t)(MEM16(esp + 0x14)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    if (CMP_GE(_flag_a, _flag_b)) goto L_004795A3; /* 0x00479551: jge 0x4795a3 */

L_00479553:
    /* test edx, edx */ /* 0x00479553: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004795A3; /* 0x00479555: jne 0x4795a3 */

L_00479557:
    edx = esp + 0x10; /* 0x00479557: lea edx, [esp + 0x10] */
    eax = esp + 0x14; /* 0x0047955B: lea eax, [esp + 0x14] */
    PUSH32(esp, edx); /* 0x0047955F: push edx */
    ecx = esp + 0x20; /* 0x00479560: lea ecx, [esp + 0x20] */
    PUSH32(esp, eax); /* 0x00479564: push eax */
    PUSH32(esp, ecx); /* 0x00479565: push ecx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x00479566: push -1 */
    edx = esp + 0x118; /* 0x00479568: lea edx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x0047956F: push 0 */
    PUSH32(esp, edx); /* 0x00479571: push edx */
    eax = esp + 0x98; /* 0x00479572: lea eax, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479579: push esi */
    PUSH32(esp, eax); /* 0x0047957A: push eax */
    RECOMP_CALL(sub_00409EB0); /* 0x0047957B: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    MEM32(esp + 0x40) = eax; /* 0x00479580: mov dword ptr [esp + 0x40], eax */
    edi = esp + 0x128; /* 0x00479584: lea edi, [esp + 0x128] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047958B: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047958E: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479590: add esp, 0x20 */
    _flag_k = FK_ADD;
    edx = MEM32(esp + 0x10); /* 0x00479593: mov edx, dword ptr [esp + 0x10] */
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479597: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479599: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x0047959B: dec ecx */
    _flag_k = FK_DEC;
    /* cmp MEM16(esp + 0x14), LO16(ecx) */ /* 0x0047959C: cmp word ptr [esp + 0x14], cx */
    _flag_a = (uint32_t)(MEM16(esp + 0x14)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    if (CMP_L(_flag_a, _flag_b)) goto L_00479553; /* 0x004795A1: jl 0x479553 */

L_004795A3:
    edi = MEM32(esp + 0x18); /* 0x004795A3: mov edi, dword ptr [esp + 0x18] */

L_004795A7:
    eax = MEM32(0x5AE30C); /* 0x004795A7: mov eax, dword ptr [0x5ae30c] */
    /* cmp edx, edi */ /* 0x004795AC: cmp edx, edi */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795AE: mov dword ptr [ebx + 0x5ad4a8], eax */
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004795CE; /* 0x004795B4: je 0x4795ce */

L_004795B6:
    /* test edx, edx */ /* 0x004795B6: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_004795C8; /* 0x004795B8: jge 0x4795c8 */

L_004795BA:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(edx);
    _cf = (edx) != 0;
    edx = (uint32_t)(-(int32_t)edx); /* 0x004795BA: neg edx */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = edx; /* 0x004795BC: mov dword ptr [esp + 0x10], edx */
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795C0: mov dword ptr [ebx + 0x5ad4a8], eax */
    goto L_0047963C; /* 0x004795C6: jmp 0x47963c */

L_004795C8:
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x004795C8: mov dword ptr [ebx + 0x5ad4a4], edx */

L_004795CE:
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795CE: mov dword ptr [ebx + 0x5ad4a8], eax */
    goto L_0047963C; /* 0x004795D4: jmp 0x47963c */

L_004795D6:
    eax = MEM32(esp + 0x20); /* 0x004795D6: mov eax, dword ptr [esp + 0x20] */
    /* test eax, eax */ /* 0x004795DA: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047963C; /* 0x004795DC: je 0x47963c */

L_004795DE:
    edi = MEM32(ebx + 0x5AD4A4); /* 0x004795DE: mov edi, dword ptr [ebx + 0x5ad4a4] */
    eax = esp + 0x18; /* 0x004795E4: lea eax, [esp + 0x18] */
    ecx = esp + 0x14; /* 0x004795E8: lea ecx, [esp + 0x14] */
    PUSH32(esp, eax); /* 0x004795EC: push eax */
    edx = esp + 0x20; /* 0x004795ED: lea edx, [esp + 0x20] */
    PUSH32(esp, ecx); /* 0x004795F1: push ecx */
    PUSH32(esp, edx); /* 0x004795F2: push edx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004795F3: push -1 */
    eax = esp + 0x118; /* 0x004795F5: lea eax, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004795FC: push 0 */
    PUSH32(esp, eax); /* 0x004795FE: push eax */
    ecx = esp + 0x98; /* 0x004795FF: lea ecx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479606: push esi */
    PUSH32(esp, ecx); /* 0x00479607: push ecx */
    MEM32(esp + 0x38) = edi; /* 0x00479608: mov dword ptr [esp + 0x38], edi */
    RECOMP_CALL(sub_00409EB0); /* 0x0047960C: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x38); /* 0x00479611: mov edx, dword ptr [esp + 0x38] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479615: add esp, 0x20 */
    _flag_k = FK_ADD;
    /* cmp edx, edi */ /* 0x00479618: cmp edx, edi */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(esp + 0x20) = eax; /* 0x0047961A: mov dword ptr [esp + 0x20], eax */
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00479638; /* 0x0047961E: je 0x479638 */

L_00479620:
    /* test edx, edx */ /* 0x00479620: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_0047962C; /* 0x00479622: jge 0x47962c */

L_00479624:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(edx);
    _cf = (edx) != 0;
    edx = (uint32_t)(-(int32_t)edx); /* 0x00479624: neg edx */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = edx; /* 0x00479626: mov dword ptr [esp + 0x10], edx */
    goto L_0047963C; /* 0x0047962A: jmp 0x47963c */

L_0047962C:
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x0047962C: mov dword ptr [ebx + 0x5ad4a4], edx */
    MEM32(esp + 0x10) = edx; /* 0x00479632: mov dword ptr [esp + 0x10], edx */
    goto L_0047963C; /* 0x00479636: jmp 0x47963c */

L_00479638:
    edx = MEM32(esp + 0x10); /* 0x00479638: mov edx, dword ptr [esp + 0x10] */

L_0047963C:
    ecx = MEM32(esp + 0x1C); /* 0x0047963C: mov ecx, dword ptr [esp + 0x1c] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(0xFFu);
    ebp = ebp & 0xFFu; /* 0x00479640: and ebp, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = ebp; /* 0x00479646: mov eax, ebp */
    edi = MEM32(esp + 0x20); /* 0x00479648: mov edi, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(0xFFu);
    ecx = ecx & 0xFFu; /* 0x0047964C: and ecx, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x2C) = edx; /* 0x00479652: mov dword ptr [esp + 0x2c], edx */
    eax = eax + eax * 4; /* 0x00479656: lea eax, [eax + eax*4] */
    esi = 6; /* 0x00479659: mov esi, 6 */
    if (2u) _cf = (((eax) >> 30) & 1u); /* 0x0047965E: shl eax, 2 */
    if (2u) { _flag_a = recomp_flags_pack((eax << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 2u; /* 0x0047965E: shl eax, 2 */
    edx = esp + 0x2C; /* 0x00479661: lea edx, [esp + 0x2c] */
    MEM32(esp + 0x38) = esi; /* 0x00479665: mov dword ptr [esp + 0x38], esi */
    MEM32(eax + 0x5AD4A0) = ecx; /* 0x00479669: mov dword ptr [eax + 0x5ad4a0], ecx */
    SET_LO16(ecx, MEM16(esp + 0x14)); /* 0x0047966F: mov cx, word ptr [esp + 0x14] */
    MEM32(eax + 0x5AD4AC) = edi; /* 0x00479674: mov dword ptr [eax + 0x5ad4ac], edi */
    MEM16(eax + 0x5AD4B0) = (uint16_t)(LO16(ecx)); /* 0x0047967A: mov word ptr [eax + 0x5ad4b0], cx */
    eax = MEM32(esp + 0x364); /* 0x00479681: mov eax, dword ptr [esp + 0x364] */
    PUSH32(esp, edx); /* 0x00479688: push edx */
    ecx = MEM32(eax + 0x4); /* 0x00479689: mov ecx, dword ptr [eax + 4] */
    edx = MEM32(ecx + 0xC); /* 0x0047968C: mov edx, dword ptr [ecx + 0xc] */
    ecx = MEM32(esp + 0x68); /* 0x0047968F: mov ecx, dword ptr [esp + 0x68] */
    eax = MEM32(edx); /* 0x00479693: mov eax, dword ptr [edx] */
    PUSH32(esp, eax); /* 0x00479695: push eax */
    PUSH32(esp, 0); /* 0x00479696: push 0 */
    PUSH32(esp, ecx); /* 0x00479698: push ecx */
    RECOMP_CALL(sub_00485190); /* 0x00479699: call 0x485190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x37C); /* 0x0047969E: mov eax, dword ptr [esp + 0x37c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004796A5: add esp, 0x10 */
    _flag_k = FK_ADD;
    MEM32(eax) = edi; /* 0x004796A8: mov dword ptr [eax], edi */
    MEM32(eax + 0xC) = esi; /* 0x004796AA: mov dword ptr [eax + 0xc], esi */
    eax = MEM32(esp + 0x368); /* 0x004796AD: mov eax, dword ptr [esp + 0x368] */
    edi = POP32_VAL(esp); /* 0x004796B4: pop edi */
    esi = POP32_VAL(esp); /* 0x004796B5: pop esi */
    ebp = POP32_VAL(esp); /* 0x004796B6: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004796B7: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x350u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x350u; /* 0x004796B8: add esp, 0x350 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004796BE: ret  */

L_004796BF:
    ecx = esp + 0x10; /* 0x004796BF: lea ecx, [esp + 0x10] */
    edx = esp + 0x14; /* 0x004796C3: lea edx, [esp + 0x14] */
    PUSH32(esp, ecx); /* 0x004796C7: push ecx */
    eax = esp + 0x20; /* 0x004796C8: lea eax, [esp + 0x20] */
    PUSH32(esp, edx); /* 0x004796CC: push edx */
    PUSH32(esp, eax); /* 0x004796CD: push eax */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004796CE: push -1 */
    ecx = esp + 0x118; /* 0x004796D0: lea ecx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004796D7: push 0 */
    PUSH32(esp, ecx); /* 0x004796D9: push ecx */
    edx = esp + 0x98; /* 0x004796DA: lea edx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x004796E1: push esi */
    PUSH32(esp, edx); /* 0x004796E2: push edx */
    RECOMP_CALL(sub_00409EB0); /* 0x004796E3: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x30); /* 0x004796E8: mov edx, dword ptr [esp + 0x30] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x004796EC: add esp, 0x20 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = eax; /* 0x004796EF: mov dword ptr [esp + 0x20], eax */
    goto L_004795A7; /* 0x004796F3: jmp 0x4795a7 */

}

void sub_004790F7(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x004790F7u);

    goto L_004790F7;

L_00478FF0:
    SET_LO8(ecx, MEM8(ebp)); /* 0x00478FF0: mov cl, byte ptr [ebp] */
    /* cmp LO8(ecx), 0x2Fu */ /* 0x00478FF3: cmp cl, 0x2f */
    _flag_a = (uint32_t)(LO8(ecx)) << 24; _flag_b = (uint32_t)(0x2Fu) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004790F7; /* 0x00478FF6: jne 0x4790f7 */

L_00478FFC:
    /* cmp MEM8(ebp + 0x1), 0x25u */ /* 0x00478FFC: cmp byte ptr [ebp + 1], 0x25 */
    _flag_a = (uint32_t)(MEM8(ebp + 0x1)) << 24; _flag_b = (uint32_t)(0x25u) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004790F7; /* 0x00479000: jne 0x4790f7 */

L_00479006:
    eax = (int32_t)(int8_t)MEM8(ebp + 0x2); /* 0x00479006: movsx eax, byte ptr [ebp + 2] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFFFFFBAu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    eax = eax + 0xFFFFFFBAu; /* 0x0047900A: add eax, -0x46 */
    _flag_k = FK_ADD;
    /* cmp eax, 0x23u */ /* 0x0047900D: cmp eax, 0x23 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0x23u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_A(_flag_a, _flag_b)) goto L_004790F7; /* 0x00479010: ja 0x4790f7 */

L_00479016:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    edx = 0; /* 0x00479016: xor edx, edx */
    _cf = 0;
    _flag_k = FK_TEST;
    SET_LO8(edx, MEM8(eax + 0x479744)); /* 0x00479018: mov dl, byte ptr [eax + 0x479744] */
    { uint32_t _jt = MEM32(edx * 4 + 0x479730); /* 0x0047901E: jmp dword ptr [edx*4 + 0x479730] */
    switch (_jt) {
    case 0x00479025u: goto L_00479025;
    case 0x0047908Au: goto L_0047908A;
    case 0x004790F7u: goto L_004790F7;
    default: RECOMP_ITAIL(_jt); return;
    } }

L_00479025:
    eax = ebp + 0x3; /* 0x00479025: lea eax, [ebp + 3] */
    PUSH32(esp, eax); /* 0x00479028: push eax */
    RECOMP_CALL(sub_004610A8); /* 0x00479029: call 0x4610a8 */
    RECOMP_FLAGS_IN();
    edx = MEM32(eax * 4 + 0x596D00); /* 0x0047902E: mov edx, dword ptr [eax*4 + 0x596d00] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479035: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x6C; /* 0x00479038: lea ecx, [esp + 0x6c] */
    PUSH32(esp, 0xAu); /* 0x0047903C: push 0xa */
    PUSH32(esp, ecx); /* 0x0047903E: push ecx */
    PUSH32(esp, edx); /* 0x0047903F: push edx */
    RECOMP_CALL(sub_0049B3A0); /* 0x00479040: call 0x49b3a0 */
    RECOMP_FLAGS_IN();
    edi = esp + 0x78; /* 0x00479045: lea edi, [esp + 0x78] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x00479049: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047904C: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0047904E: add esp, 0xc */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479051: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479053: not ecx */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ecx; /* 0x00479055: sub edi, ecx */
    _flag_k = FK_CMP;
    eax = ecx; /* 0x00479057: mov eax, ecx */
    esi = edi; /* 0x00479059: mov esi, edi */
    edi = ebx; /* 0x0047905B: mov edi, ebx */
    if (2u) _cf = (((ecx) >> 1) & 1u); /* 0x0047905D: shr ecx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ecx >> 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 2u; /* 0x0047905D: shr ecx, 2 */
    { uint32_t _b = ecx * 4u; /* 0x00479060: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    ecx = eax; /* 0x00479062: mov ecx, eax */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479064: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    ecx = ecx & 3; /* 0x00479066: and ecx, 3 */
    _cf = 0;
    _flag_k = FK_TEST;
    { uint32_t _b = ecx * 1u; /* 0x00479069: rep movsb byte ptr es:[edi], byte ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 1u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    edi = esp + 0x6C; /* 0x0047906B: lea edi, [esp + 0x6c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047906F: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479072: repne scasb al, byte ptr es:[edi] */
    SET_LO8(eax, MEM8(ebp)); /* 0x00479074: mov al, byte ptr [ebp] */
    ecx = ~ecx; /* 0x00479077: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479079: dec ecx */
    _flag_k = FK_DEC;
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ebx = ebx + ecx; /* 0x0047907A: add ebx, ecx */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x3Au */ /* 0x0047907C: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004790FA; /* 0x0047907E: je 0x4790fa */

L_00479080:
    SET_LO8(eax, MEM8(ebp + 0x1)); /* 0x00479080: mov al, byte ptr [ebp + 1] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(1);
    ebp = ebp + 1; /* 0x00479083: inc ebp */
    _flag_k = FK_INC;
    /* cmp LO8(eax), 0x3Au */ /* 0x00479084: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_00479080; /* 0x00479086: jne 0x479080 */

L_00479088:
    goto L_004790FA; /* 0x00479088: jmp 0x4790fa */

L_0047908A:
    ecx = ebp + 0x3; /* 0x0047908A: lea ecx, [ebp + 3] */
    PUSH32(esp, ecx); /* 0x0047908D: push ecx */
    RECOMP_CALL(sub_004610A8); /* 0x0047908E: call 0x4610a8 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(eax * 4 + 0x596BE0)); /* 0x00479093: fld dword ptr [eax*4 + 0x596be0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0047909A: add esp, 4 */
    _flag_k = FK_ADD;
    edx = esp + 0x6C; /* 0x0047909D: lea edx, [esp + 0x6c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esp = esp - 8; /* 0x004790A1: sub esp, 8 */
    _flag_k = FK_CMP;
    { double _v = fp_pop(); *(double*)ADDR(esp) = _v; } /* 0x004790A4: fstp qword ptr [esp] */
    PUSH32(esp, 0x004A640Cu); /* 0x004790A7: push 0x4a640c */
    PUSH32(esp, edx); /* 0x004790AC: push edx */
    RECOMP_CALL(sub_004610AE); /* 0x004790AD: call 0x4610ae */
    RECOMP_FLAGS_IN();
    edi = esp + 0x7C; /* 0x004790B2: lea edi, [esp + 0x7c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x004790B6: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004790B9: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004790BB: add esp, 0x10 */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x004790BE: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x004790C0: not ecx */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ecx; /* 0x004790C2: sub edi, ecx */
    _flag_k = FK_CMP;
    eax = ecx; /* 0x004790C4: mov eax, ecx */
    esi = edi; /* 0x004790C6: mov esi, edi */
    edi = ebx; /* 0x004790C8: mov edi, ebx */
    if (2u) _cf = (((ecx) >> 1) & 1u); /* 0x004790CA: shr ecx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ecx >> 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 2u; /* 0x004790CA: shr ecx, 2 */
    { uint32_t _b = ecx * 4u; /* 0x004790CD: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    ecx = eax; /* 0x004790CF: mov ecx, eax */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004790D1: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    ecx = ecx & 3; /* 0x004790D3: and ecx, 3 */
    _cf = 0;
    _flag_k = FK_TEST;
    { uint32_t _b = ecx * 1u; /* 0x004790D6: rep movsb byte ptr es:[edi], byte ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 1u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    edi = esp + 0x6C; /* 0x004790D8: lea edi, [esp + 0x6c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x004790DC: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x004790DF: repne scasb al, byte ptr es:[edi] */
    SET_LO8(eax, MEM8(ebp)); /* 0x004790E1: mov al, byte ptr [ebp] */
    ecx = ~ecx; /* 0x004790E4: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x004790E6: dec ecx */
    _flag_k = FK_DEC;
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ebx = ebx + ecx; /* 0x004790E7: add ebx, ecx */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x3Au */ /* 0x004790E9: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004790FA; /* 0x004790EB: je 0x4790fa */

L_004790ED:
    SET_LO8(eax, MEM8(ebp + 0x1)); /* 0x004790ED: mov al, byte ptr [ebp + 1] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(1);
    ebp = ebp + 1; /* 0x004790F0: inc ebp */
    _flag_k = FK_INC;
    /* cmp LO8(eax), 0x3Au */ /* 0x004790F1: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004790ED; /* 0x004790F3: jne 0x4790ed */

L_004790F5:
    goto L_004790FA; /* 0x004790F5: jmp 0x4790fa */

L_004790F7:
    MEM8(ebx) = (uint8_t)(LO8(ecx)); /* 0x004790F7: mov byte ptr [ebx], cl */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(1);
    ebx = ebx + 1; /* 0x004790F9: inc ebx */
    _flag_k = FK_INC;

L_004790FA:
    SET_LO8(eax, MEM8(ebp + 0x1)); /* 0x004790FA: mov al, byte ptr [ebp + 1] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(1);
    ebp = ebp + 1; /* 0x004790FD: inc ebp */
    _flag_k = FK_INC;
    /* test LO8(eax), LO8(eax) */ /* 0x004790FE: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_NZ(_flag_a, _flag_b)) goto L_00478FF0; /* 0x00479100: jne 0x478ff0 */

L_00479106:
    eax = MEM32(esp + 0x368); /* 0x00479106: mov eax, dword ptr [esp + 0x368] */
    edx = esp + 0x2C; /* 0x0047910D: lea edx, [esp + 0x2c] */
    MEM8(ebx) = (uint8_t)(0); /* 0x00479111: mov byte ptr [ebx], 0 */
    PUSH32(esp, edx); /* 0x00479114: push edx */
    SET_LO8(ecx, MEM8(eax)); /* 0x00479115: mov cl, byte ptr [eax] */
    PUSH32(esp, eax); /* 0x00479117: push eax */
    eax = MEM32(esp + 0x36C); /* 0x00479118: mov eax, dword ptr [esp + 0x36c] */
    MEM8(esp + 0x6C) = (uint8_t)(LO8(ecx)); /* 0x0047911F: mov byte ptr [esp + 0x6c], cl */
    PUSH32(esp, eax); /* 0x00479123: push eax */
    RECOMP_CALL(sub_00484520); /* 0x00479124: call 0x484520 */
    RECOMP_FLAGS_IN();
    esi = MEM32(esp + 0x34); /* 0x00479129: mov esi, dword ptr [esp + 0x34] */
    edx = MEM32(esp + 0x38); /* 0x0047912D: mov edx, dword ptr [esp + 0x38] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00479131: add esp, 0xc */
    _flag_k = FK_ADD;
    MEM32(esp + 0x368) = eax; /* 0x00479134: mov dword ptr [esp + 0x368], eax */
    /* test esi, esi */ /* 0x0047913B: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x10) = edx; /* 0x0047913D: mov dword ptr [esp + 0x10], edx */
    if (TEST_Z(_flag_a, _flag_b)) goto L_004791BE; /* 0x00479141: je 0x4791be */

L_00479143:
    PUSH32(esp, esi); /* 0x00479143: push esi */
    RECOMP_CALL(sub_0040A1B0); /* 0x00479144: call 0x40a1b0 */
    RECOMP_FLAGS_IN();
    MEM8(esp + 0x28) = (uint8_t)(LO8(eax)); /* 0x00479149: mov byte ptr [esp + 0x28], al */
    edi = esp + 0x10C; /* 0x0047914D: lea edi, [esp + 0x10c] */
    ebp = MEM32(esp + 0x28); /* 0x00479154: mov ebp, dword ptr [esp + 0x28] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479158: add esp, 4 */
    _flag_k = FK_ADD;
    eax = ebp; /* 0x0047915B: mov eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x0047915D: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = eax + eax * 4; /* 0x00479162: lea eax, [eax + eax*4] */
    if (2u) _cf = (((eax) >> 30) & 1u); /* 0x00479165: shl eax, 2 */
    if (2u) { _flag_a = recomp_flags_pack((eax << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 2u; /* 0x00479165: shl eax, 2 */
    SET_LO8(ecx, MEM8(eax + 0x5AD4A0)); /* 0x00479168: mov cl, byte ptr [eax + 0x5ad4a0] */
    SET_LO16(edx, MEM16(eax + 0x5AD4B0)); /* 0x0047916E: mov dx, word ptr [eax + 0x5ad4b0] */
    ebx = MEM32(eax + 0x5AD4AC); /* 0x00479175: mov ebx, dword ptr [eax + 0x5ad4ac] */
    MEM8(esp + 0x1C) = (uint8_t)(LO8(ecx)); /* 0x0047917B: mov byte ptr [esp + 0x1c], cl */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047917F: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479182: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479184: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479186: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479188: dec ecx */
    _flag_k = FK_DEC;
    MEM32(esp + 0x14) = edx; /* 0x00479189: mov dword ptr [esp + 0x14], edx */
    /* cmp LO16(edx), LO16(ecx) */ /* 0x0047918D: cmp dx, cx */
    _flag_a = (uint32_t)(LO16(edx)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    MEM32(esp + 0x20) = ebx; /* 0x00479190: mov dword ptr [esp + 0x20], ebx */
    if (CMP_L(_flag_a, _flag_b)) goto L_004791B8; /* 0x00479194: jl 0x4791b8 */

L_00479196:
    eax = MEM32(esp + 0x36C); /* 0x00479196: mov eax, dword ptr [esp + 0x36c] */
    MEM32(eax) = ebx; /* 0x0047919D: mov dword ptr [eax], ebx */
    MEM32(eax + 0xC) = 6; /* 0x0047919F: mov dword ptr [eax + 0xc], 6 */
    eax = MEM32(esp + 0x368); /* 0x004791A6: mov eax, dword ptr [esp + 0x368] */
    edi = POP32_VAL(esp); /* 0x004791AD: pop edi */
    esi = POP32_VAL(esp); /* 0x004791AE: pop esi */
    ebp = POP32_VAL(esp); /* 0x004791AF: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004791B0: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x350u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x350u; /* 0x004791B1: add esp, 0x350 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004791B7: ret  */

L_004791B8:
    edx = MEM32(esp + 0x10); /* 0x004791B8: mov edx, dword ptr [esp + 0x10] */
    goto L_004791C2; /* 0x004791BC: jmp 0x4791c2 */

L_004791BE:
    ebp = MEM32(esp + 0x24); /* 0x004791BE: mov ebp, dword ptr [esp + 0x24] */

L_004791C2:
    /* test esi, esi */ /* 0x004791C2: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004794F6; /* 0x004791C4: jne 0x4794f6 */

L_004791CA:
    esi = MEM32(esp + 0x18); /* 0x004791CA: mov esi, dword ptr [esp + 0x18] */
    MEM32(esp + 0x40) = 0x3F800000u; /* 0x004791CE: mov dword ptr [esp + 0x40], 0x3f800000 */
    /* test esi, esi */ /* 0x004791D6: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x44) = 0x3F800000u; /* 0x004791D8: mov dword ptr [esp + 0x44], 0x3f800000 */
    MEM32(esp + 0x48) = 0x3F800000u; /* 0x004791E0: mov dword ptr [esp + 0x48], 0x3f800000 */
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047963C; /* 0x004791E8: je 0x47963c */

L_004791EE:
    PUSH32(esp, esi); /* 0x004791EE: push esi */
    RECOMP_CALL(sub_0040C4A0); /* 0x004791EF: call 0x40c4a0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004791F4: add esp, 4 */
    _flag_k = FK_ADD;
    /* test LO8(eax), LO8(eax) */ /* 0x004791F7: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_00479638; /* 0x004791F9: je 0x479638 */

L_004791FF:
    edx = MEM32(esi + 0x4); /* 0x004791FF: mov edx, dword ptr [esi + 4] */
    eax = esp + 0xB0; /* 0x00479202: lea eax, [esp + 0xb0] */
    PUSH32(esp, eax); /* 0x00479209: push eax */
    esi = MEM32(edx + 0x4); /* 0x0047920A: mov esi, dword ptr [edx + 4] */
    RECOMP_CALL(sub_00445820); /* 0x0047920D: call 0x445820 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479212: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x40; /* 0x00479215: lea ecx, [esp + 0x40] */
    edx = esp + 0xB0; /* 0x00479219: lea edx, [esp + 0xb0] */
    PUSH32(esp, ecx); /* 0x00479220: push ecx */
    PUSH32(esp, edx); /* 0x00479221: push edx */
    RECOMP_CALL(sub_004475D0); /* 0x00479222: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(esp + 0x36C); /* 0x00479227: mov ecx, dword ptr [esp + 0x36c] */
    edx = MEM32(0x5AEEF0); /* 0x0047922E: mov edx, dword ptr [0x5aeef0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00479234: add esp, 8 */
    _flag_k = FK_ADD;
    eax = esp + 0xB0; /* 0x00479237: lea eax, [esp + 0xb0] */
    PUSH32(esp, eax); /* 0x0047923E: push eax */
    PUSH32(esp, 0); /* 0x0047923F: push 0 */
    PUSH32(esp, ecx); /* 0x00479241: push ecx */
    PUSH32(esp, edx); /* 0x00479242: push edx */
    PUSH32(esp, esi); /* 0x00479243: push esi */
    RECOMP_CALL(sub_0040C4E0); /* 0x00479244: call 0x40c4e0 */
    RECOMP_FLAGS_IN();
    esi = eax; /* 0x00479249: mov esi, eax */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x0047924B: add esp, 0x14 */
    _flag_k = FK_ADD;
    /* test esi, esi */ /* 0x0047924E: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00479638; /* 0x00479250: je 0x479638 */

L_00479256:
    eax = MEM32(esi + 0x4); /* 0x00479256: mov eax, dword ptr [esi + 4] */
    ebp = MEM32(esp + 0x10); /* 0x00479259: mov ebp, dword ptr [esp + 0x10] */
    ecx = MEM32(eax); /* 0x0047925D: mov ecx, dword ptr [eax] */
    MEM8(ecx + 0x8E) = (uint8_t)(1); /* 0x0047925F: mov byte ptr [ecx + 0x8e], 1 */
    RECOMP_CALL(sub_0040A1E0); /* 0x00479266: call 0x40a1e0 */
    RECOMP_FLAGS_IN();
    MEM8(esp + 0x24) = (uint8_t)(LO8(eax)); /* 0x0047926B: mov byte ptr [esp + 0x24], al */
    ecx = MEM32(0x5AE30C); /* 0x0047926F: mov ecx, dword ptr [0x5ae30c] */
    eax = MEM32(esp + 0x24); /* 0x00479275: mov eax, dword ptr [esp + 0x24] */
    edx = MEM32(esp + 0x10); /* 0x00479279: mov edx, dword ptr [esp + 0x10] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x0047927D: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    ebx = eax + eax * 4; /* 0x00479282: lea ebx, [eax + eax*4] */
    MEM32(eax * 4 + 0x5ACFA0) = esi; /* 0x00479285: mov dword ptr [eax*4 + 0x5acfa0], esi */
    if (2u) _cf = (((ebx) >> 30) & 1u); /* 0x0047928C: shl ebx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ebx << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ebx = ebx << 2u; /* 0x0047928C: shl ebx, 2 */
    MEM32(ebx + 0x5AD4A8) = ecx; /* 0x0047928F: mov dword ptr [ebx + 0x5ad4a8], ecx */
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x00479295: mov dword ptr [ebx + 0x5ad4a4], edx */
    /* cmp MEM32(esi), 2 */ /* 0x0047929B: cmp dword ptr [esi], 2 */
    _flag_a = (uint32_t)(MEM32(esi)); _flag_b = (uint32_t)(2);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004792A4; /* 0x0047929E: je 0x4792a4 */

L_004792A0:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004792A0: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    goto L_004792A7; /* 0x004792A2: jmp 0x4792a7 */

L_004792A4:
    eax = MEM32(esi + 0x4); /* 0x004792A4: mov eax, dword ptr [esi + 4] */

L_004792A7:
    ecx = MEM32(esp + 0x364); /* 0x004792A7: mov ecx, dword ptr [esp + 0x364] */
    MEM32(esp + 0x2C) = eax; /* 0x004792AE: mov dword ptr [esp + 0x2c], eax */
    eax = esp + 0x2C; /* 0x004792B2: lea eax, [esp + 0x2c] */
    MEM32(esp + 0x38) = 0xBu; /* 0x004792B6: mov dword ptr [esp + 0x38], 0xb */
    edx = MEM32(ecx + 0x4); /* 0x004792BE: mov edx, dword ptr [ecx + 4] */
    PUSH32(esp, eax); /* 0x004792C1: push eax */
    eax = MEM32(edx + 0xC); /* 0x004792C2: mov eax, dword ptr [edx + 0xc] */
    edx = MEM32(esp + 0x40); /* 0x004792C5: mov edx, dword ptr [esp + 0x40] */
    ecx = MEM32(eax); /* 0x004792C9: mov ecx, dword ptr [eax] */
    PUSH32(esp, ecx); /* 0x004792CB: push ecx */
    PUSH32(esp, 0); /* 0x004792CC: push 0 */
    PUSH32(esp, edx); /* 0x004792CE: push edx */
    RECOMP_CALL(sub_00485190); /* 0x004792CF: call 0x485190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x20); /* 0x004792D4: mov eax, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004792D8: add esp, 0x10 */
    _flag_k = FK_ADD;
    /* test eax, eax */ /* 0x004792DB: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_0047932E; /* 0x004792DD: jne 0x47932e */

L_004792DF:
    eax = esp + 0x10; /* 0x004792DF: lea eax, [esp + 0x10] */
    ecx = esp + 0x14; /* 0x004792E3: lea ecx, [esp + 0x14] */
    PUSH32(esp, eax); /* 0x004792E7: push eax */
    edx = esp + 0x20; /* 0x004792E8: lea edx, [esp + 0x20] */
    PUSH32(esp, ecx); /* 0x004792EC: push ecx */
    PUSH32(esp, edx); /* 0x004792ED: push edx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004792EE: push -1 */
    eax = esp + 0x118; /* 0x004792F0: lea eax, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004792F7: push 0 */
    PUSH32(esp, eax); /* 0x004792F9: push eax */
    ecx = esp + 0x98; /* 0x004792FA: lea ecx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479301: push esi */
    PUSH32(esp, ecx); /* 0x00479302: push ecx */
    MEM32(esp + 0x34) = 0xFFFFFFFFu; /* 0x00479303: mov dword ptr [esp + 0x34], 0xffffffff */
    RECOMP_CALL(sub_00409EB0); /* 0x0047930B: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    MEM32(esp + 0x40) = eax; /* 0x00479310: mov dword ptr [esp + 0x40], eax */
    edi = esp + 0x128; /* 0x00479314: lea edi, [esp + 0x128] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047931B: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047931E: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479320: add esp, 0x20 */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479323: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479325: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479327: dec ecx */
    _flag_k = FK_DEC;
    MEM32(esp + 0x14) = ecx; /* 0x00479328: mov dword ptr [esp + 0x14], ecx */
    goto L_0047935E; /* 0x0047932C: jmp 0x47935e */

L_0047932E:
    edx = esp + 0x10; /* 0x0047932E: lea edx, [esp + 0x10] */
    eax = esp + 0x14; /* 0x00479332: lea eax, [esp + 0x14] */
    PUSH32(esp, edx); /* 0x00479336: push edx */
    ecx = esp + 0x20; /* 0x00479337: lea ecx, [esp + 0x20] */
    PUSH32(esp, eax); /* 0x0047933B: push eax */
    PUSH32(esp, ecx); /* 0x0047933C: push ecx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x0047933D: push -1 */
    edx = esp + 0x118; /* 0x0047933F: lea edx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x00479346: push 0 */
    PUSH32(esp, edx); /* 0x00479348: push edx */
    eax = esp + 0x98; /* 0x00479349: lea eax, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479350: push esi */
    PUSH32(esp, eax); /* 0x00479351: push eax */
    RECOMP_CALL(sub_00409EB0); /* 0x00479352: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479357: add esp, 0x20 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = eax; /* 0x0047935A: mov dword ptr [esp + 0x20], eax */

L_0047935E:
    eax = MEM32(esp + 0x10); /* 0x0047935E: mov eax, dword ptr [esp + 0x10] */
    /* cmp eax, ebp */ /* 0x00479362: cmp eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ebp);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00479378; /* 0x00479364: je 0x479378 */

L_00479366:
    /* test eax, eax */ /* 0x00479366: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_00479372; /* 0x00479368: jge 0x479372 */

L_0047936A:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(eax);
    _cf = (eax) != 0;
    eax = (uint32_t)(-(int32_t)eax); /* 0x0047936A: neg eax */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = eax; /* 0x0047936C: mov dword ptr [esp + 0x10], eax */
    goto L_00479378; /* 0x00479370: jmp 0x479378 */

L_00479372:
    MEM32(ebx + 0x5AD4A4) = eax; /* 0x00479372: mov dword ptr [ebx + 0x5ad4a4], eax */

L_00479378:
    ecx = esp + 0x80; /* 0x00479378: lea ecx, [esp + 0x80] */
    edx = esp + 0x108; /* 0x0047937F: lea edx, [esp + 0x108] */
    PUSH32(esp, ecx); /* 0x00479386: push ecx */
    PUSH32(esp, edx); /* 0x00479387: push edx */
    RECOMP_CALL(sub_004096B0); /* 0x00479388: call 0x4096b0 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esi + 0x4); /* 0x0047938D: mov eax, dword ptr [esi + 4] */
    edi = MEM32(esi + 0x24); /* 0x00479390: mov edi, dword ptr [esi + 0x24] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00479393: add esp, 8 */
    _flag_k = FK_ADD;
    ebx = MEM32(eax + 0x8); /* 0x00479396: mov ebx, dword ptr [eax + 8] */
    SET_LO8(eax, MEM8(0x4A63A4)); /* 0x00479399: mov al, byte ptr [0x4a63a4] */
    /* test LO8(eax), LO8(eax) */ /* 0x0047939E: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047948C; /* 0x004793A0: je 0x47948c */

L_004793A6:
    ecx = MEM32(0x5AE400); /* 0x004793A6: mov ecx, dword ptr [0x5ae400] */
    edx = MEM32(0x5AE3FC); /* 0x004793AC: mov edx, dword ptr [0x5ae3fc] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004793B2: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x50) = ecx; /* 0x004793B4: mov dword ptr [esp + 0x50], ecx */
    MEM32(esp + 0x54) = eax; /* 0x004793B8: mov dword ptr [esp + 0x54], eax */
    PUSH32(esp, esi); /* 0x004793BC: push esi */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793BD: fild qword ptr [esp + 0x54] */
    MEM32(esp + 0x54) = edx; /* 0x004793C1: mov dword ptr [esp + 0x54], edx */
    MEM32(esp + 0x58) = eax; /* 0x004793C5: mov dword ptr [esp + 0x58], eax */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793C9: fild qword ptr [esp + 0x54] */
    fp_xch(1); /* 0x004793CD: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA6C), 1); /* 0x004793CF: fmul dword ptr [0x49fa6c] */
    fp_xch(1); /* 0x004793D5: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA70), 1); /* 0x004793D7: fmul dword ptr [0x49fa70] */
    fp_xch(1); /* 0x004793DD: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x1C) = _v; } /* 0x004793DF: fstp dword ptr [esp + 0x1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x50) = _v; } /* 0x004793E3: fstp dword ptr [esp + 0x50] */
    RECOMP_CALL(sub_0045CD40); /* 0x004793E7: call 0x45cd40 */
    RECOMP_FLAGS_IN();
    fp_push((double)(int32_t)MEM32(esp + 0x64)); /* 0x004793EC: fild dword ptr [esp + 0x64] */
    fp_push((double)(int32_t)MEM32(esp + 0x6C)); /* 0x004793F0: fild dword ptr [esp + 0x6c] */
    SET_LO8(eax, MEM8(esp + 0xB0)); /* 0x004793F4: mov al, byte ptr [esp + 0xb0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004793FB: add esp, 4 */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x63u */ /* 0x004793FE: cmp al, 0x63 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x63u) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479400: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x00479406: fxch st(1) */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479408: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x0047940E: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x3C) = _v; } /* 0x00479410: fstp dword ptr [esp + 0x3c] */
    ecx = MEM32(esp + 0x3C); /* 0x00479414: mov ecx, dword ptr [esp + 0x3c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x28) = _v; } /* 0x00479418: fstp dword ptr [esp + 0x28] */
    eax = MEM32(esp + 0x28); /* 0x0047941C: mov eax, dword ptr [esp + 0x28] */
    PUSH32(esp, eax); /* 0x00479420: push eax */
    PUSH32(esp, ecx); /* 0x00479421: push ecx */
    if (CMP_NE(_flag_a, _flag_b)) goto L_00479456; /* 0x00479422: jne 0x479456 */

L_00479424:
    edx = esp + 0x48; /* 0x00479424: lea edx, [esp + 0x48] */
    PUSH32(esp, 0x3F000000u); /* 0x00479428: push 0x3f000000 */
    PUSH32(esp, edx); /* 0x0047942D: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x0047942E: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x00479433: call 0x423490 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(esp + 0x94)); /* 0x00479438: fld dword ptr [esp + 0x94] */
    _st[0] *= (double)*(float*)ADDR(0x49FA64); /* 0x0047943F: fmul dword ptr [0x49fa64] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479445: add esp, 0x14 */
    _flag_k = FK_ADD;
    _st[0] = (double)*(float*)ADDR(esp + 0x40) - _st[0]; /* 0x00479448: fsubr dword ptr [esp + 0x40] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x18); /* 0x0047944C: fmul dword ptr [esp + 0x18] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x40) = _v; } /* 0x00479450: fstp dword ptr [esp + 0x40] */
    goto L_00479476; /* 0x00479454: jmp 0x479476 */

L_00479456:
    fp_push((double)(int32_t)MEM32(esp + 0x60)); /* 0x00479456: fild dword ptr [esp + 0x60] */
    PUSH32(esp, ecx); /* 0x0047945A: push ecx */
    edx = esp + 0x4C; /* 0x0047945B: lea edx, [esp + 0x4c] */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x0047945F: fmul dword ptr [0x49fa74] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x00479465: fstp dword ptr [esp] */
    PUSH32(esp, edx); /* 0x00479468: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x00479469: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x0047946E: call 0x423490 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479473: add esp, 0x14 */
    _flag_k = FK_ADD;

L_00479476:
    eax = MEM32(esp + 0x18); /* 0x00479476: mov eax, dword ptr [esp + 0x18] */
    ecx = MEM32(esp + 0x4C); /* 0x0047947A: mov ecx, dword ptr [esp + 0x4c] */
    MEM32(edi) = 4; /* 0x0047947E: mov dword ptr [edi], 4 */
    MEM32(edi + 0x34) = eax; /* 0x00479484: mov dword ptr [edi + 0x34], eax */
    MEM32(edi + 0x54) = ecx; /* 0x00479487: mov dword ptr [edi + 0x54], ecx */
    goto L_004794AD; /* 0x0047948A: jmp 0x4794ad */

L_0047948C:
    PUSH32(esp, esi); /* 0x0047948C: push esi */
    RECOMP_CALL(sub_0045CD80); /* 0x0047948D: call 0x45cd80 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x50); /* 0x00479492: mov edx, dword ptr [esp + 0x50] */
    eax = MEM32(esp + 0x60); /* 0x00479496: mov eax, dword ptr [esp + 0x60] */
    ecx = MEM32(esp + 0x54); /* 0x0047949A: mov ecx, dword ptr [esp + 0x54] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0047949E: add esp, 4 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x40) = edx; /* 0x004794A1: mov dword ptr [esp + 0x40], edx */
    MEM32(esp + 0x44) = eax; /* 0x004794A5: mov dword ptr [esp + 0x44], eax */
    MEM32(esp + 0x48) = ecx; /* 0x004794A9: mov dword ptr [esp + 0x48], ecx */

L_004794AD:
    edx = esp + 0x40; /* 0x004794AD: lea edx, [esp + 0x40] */
    PUSH32(esp, edx); /* 0x004794B1: push edx */
    PUSH32(esp, edi); /* 0x004794B2: push edi */
    RECOMP_CALL(sub_004475D0); /* 0x004794B3: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x004794B8: add esp, 8 */
    _flag_k = FK_ADD;
    /* test ebx, ebx */ /* 0x004794BB: test ebx, ebx */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ebx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_004794D7; /* 0x004794BD: je 0x4794d7 */

L_004794BF:
    PUSH32(esp, ebx); /* 0x004794BF: push ebx */
    RECOMP_CALL(sub_004457C0); /* 0x004794C0: call 0x4457c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794C5: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x40; /* 0x004794C8: lea ecx, [esp + 0x40] */
    PUSH32(esp, ecx); /* 0x004794CC: push ecx */
    PUSH32(esp, esi); /* 0x004794CD: push esi */
    PUSH32(esp, eax); /* 0x004794CE: push eax */
    RECOMP_CALL(sub_00433D90); /* 0x004794CF: call 0x433d90 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004794D4: add esp, 0xc */
    _flag_k = FK_ADD;

L_004794D7:
    PUSH32(esp, esi); /* 0x004794D7: push esi */
    RECOMP_CALL(sub_0045D3C0); /* 0x004794D8: call 0x45d3c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794DD: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, esi); /* 0x004794E0: push esi */
    RECOMP_CALL(sub_00410560); /* 0x004794E1: call 0x410560 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x14); /* 0x004794E6: mov edx, dword ptr [esp + 0x14] */
    ebp = MEM32(esp + 0x28); /* 0x004794EA: mov ebp, dword ptr [esp + 0x28] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794EE: add esp, 4 */
    _flag_k = FK_ADD;
    goto L_0047963C; /* 0x004794F1: jmp 0x47963c */

L_004794F6:
    eax = ebp; /* 0x004794F6: mov eax, ebp */
    ecx = MEM32(0x5AE30C); /* 0x004794F8: mov ecx, dword ptr [0x5ae30c] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x004794FE: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    ebx = eax + eax * 4; /* 0x00479503: lea ebx, [eax + eax*4] */
    if (2u) _cf = (((ebx) >> 30) & 1u); /* 0x00479506: shl ebx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ebx << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ebx = ebx << 2u; /* 0x00479506: shl ebx, 2 */
    edi = MEM32(ebx + 0x5AD4A8); /* 0x00479509: mov edi, dword ptr [ebx + 0x5ad4a8] */
    SET_LO8(eax, MEM8(ebx + 0x5AD4A0)); /* 0x0047950F: mov al, byte ptr [ebx + 0x5ad4a0] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - edi; /* 0x00479515: sub ecx, edi */
    _flag_k = FK_CMP;
    MEM8(esp + 0x1C) = (uint8_t)(LO8(eax)); /* 0x00479517: mov byte ptr [esp + 0x1c], al */
    /* cmp ecx, edx */ /* 0x0047951B: cmp ecx, edx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_B(_flag_a, _flag_b)) goto L_004795D6; /* 0x0047951D: jb 0x4795d6 */

L_00479523:
    edi = MEM32(ebx + 0x5AD4A4); /* 0x00479523: mov edi, dword ptr [ebx + 0x5ad4a4] */
    edx = edi; /* 0x00479529: mov edx, edi */
    MEM32(esp + 0x18) = edi; /* 0x0047952B: mov dword ptr [esp + 0x18], edi */
    /* test edi, edi */ /* 0x0047952F: test edi, edi */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(edi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x10) = edx; /* 0x00479531: mov dword ptr [esp + 0x10], edx */
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004796BF; /* 0x00479535: jne 0x4796bf */

L_0047953B:
    edi = esp + 0x108; /* 0x0047953B: lea edi, [esp + 0x108] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x00479542: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479545: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479547: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479549: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x0047954B: dec ecx */
    _flag_k = FK_DEC;
    /* cmp MEM16(esp + 0x14), LO16(ecx) */ /* 0x0047954C: cmp word ptr [esp + 0x14], cx */
    _flag_a = (uint32_t)(MEM16(esp + 0x14)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    if (CMP_GE(_flag_a, _flag_b)) goto L_004795A3; /* 0x00479551: jge 0x4795a3 */

L_00479553:
    /* test edx, edx */ /* 0x00479553: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004795A3; /* 0x00479555: jne 0x4795a3 */

L_00479557:
    edx = esp + 0x10; /* 0x00479557: lea edx, [esp + 0x10] */
    eax = esp + 0x14; /* 0x0047955B: lea eax, [esp + 0x14] */
    PUSH32(esp, edx); /* 0x0047955F: push edx */
    ecx = esp + 0x20; /* 0x00479560: lea ecx, [esp + 0x20] */
    PUSH32(esp, eax); /* 0x00479564: push eax */
    PUSH32(esp, ecx); /* 0x00479565: push ecx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x00479566: push -1 */
    edx = esp + 0x118; /* 0x00479568: lea edx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x0047956F: push 0 */
    PUSH32(esp, edx); /* 0x00479571: push edx */
    eax = esp + 0x98; /* 0x00479572: lea eax, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479579: push esi */
    PUSH32(esp, eax); /* 0x0047957A: push eax */
    RECOMP_CALL(sub_00409EB0); /* 0x0047957B: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    MEM32(esp + 0x40) = eax; /* 0x00479580: mov dword ptr [esp + 0x40], eax */
    edi = esp + 0x128; /* 0x00479584: lea edi, [esp + 0x128] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047958B: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047958E: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479590: add esp, 0x20 */
    _flag_k = FK_ADD;
    edx = MEM32(esp + 0x10); /* 0x00479593: mov edx, dword ptr [esp + 0x10] */
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479597: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479599: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x0047959B: dec ecx */
    _flag_k = FK_DEC;
    /* cmp MEM16(esp + 0x14), LO16(ecx) */ /* 0x0047959C: cmp word ptr [esp + 0x14], cx */
    _flag_a = (uint32_t)(MEM16(esp + 0x14)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    if (CMP_L(_flag_a, _flag_b)) goto L_00479553; /* 0x004795A1: jl 0x479553 */

L_004795A3:
    edi = MEM32(esp + 0x18); /* 0x004795A3: mov edi, dword ptr [esp + 0x18] */

L_004795A7:
    eax = MEM32(0x5AE30C); /* 0x004795A7: mov eax, dword ptr [0x5ae30c] */
    /* cmp edx, edi */ /* 0x004795AC: cmp edx, edi */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795AE: mov dword ptr [ebx + 0x5ad4a8], eax */
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004795CE; /* 0x004795B4: je 0x4795ce */

L_004795B6:
    /* test edx, edx */ /* 0x004795B6: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_004795C8; /* 0x004795B8: jge 0x4795c8 */

L_004795BA:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(edx);
    _cf = (edx) != 0;
    edx = (uint32_t)(-(int32_t)edx); /* 0x004795BA: neg edx */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = edx; /* 0x004795BC: mov dword ptr [esp + 0x10], edx */
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795C0: mov dword ptr [ebx + 0x5ad4a8], eax */
    goto L_0047963C; /* 0x004795C6: jmp 0x47963c */

L_004795C8:
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x004795C8: mov dword ptr [ebx + 0x5ad4a4], edx */

L_004795CE:
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795CE: mov dword ptr [ebx + 0x5ad4a8], eax */
    goto L_0047963C; /* 0x004795D4: jmp 0x47963c */

L_004795D6:
    eax = MEM32(esp + 0x20); /* 0x004795D6: mov eax, dword ptr [esp + 0x20] */
    /* test eax, eax */ /* 0x004795DA: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047963C; /* 0x004795DC: je 0x47963c */

L_004795DE:
    edi = MEM32(ebx + 0x5AD4A4); /* 0x004795DE: mov edi, dword ptr [ebx + 0x5ad4a4] */
    eax = esp + 0x18; /* 0x004795E4: lea eax, [esp + 0x18] */
    ecx = esp + 0x14; /* 0x004795E8: lea ecx, [esp + 0x14] */
    PUSH32(esp, eax); /* 0x004795EC: push eax */
    edx = esp + 0x20; /* 0x004795ED: lea edx, [esp + 0x20] */
    PUSH32(esp, ecx); /* 0x004795F1: push ecx */
    PUSH32(esp, edx); /* 0x004795F2: push edx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004795F3: push -1 */
    eax = esp + 0x118; /* 0x004795F5: lea eax, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004795FC: push 0 */
    PUSH32(esp, eax); /* 0x004795FE: push eax */
    ecx = esp + 0x98; /* 0x004795FF: lea ecx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479606: push esi */
    PUSH32(esp, ecx); /* 0x00479607: push ecx */
    MEM32(esp + 0x38) = edi; /* 0x00479608: mov dword ptr [esp + 0x38], edi */
    RECOMP_CALL(sub_00409EB0); /* 0x0047960C: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x38); /* 0x00479611: mov edx, dword ptr [esp + 0x38] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479615: add esp, 0x20 */
    _flag_k = FK_ADD;
    /* cmp edx, edi */ /* 0x00479618: cmp edx, edi */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(esp + 0x20) = eax; /* 0x0047961A: mov dword ptr [esp + 0x20], eax */
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00479638; /* 0x0047961E: je 0x479638 */

L_00479620:
    /* test edx, edx */ /* 0x00479620: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_0047962C; /* 0x00479622: jge 0x47962c */

L_00479624:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(edx);
    _cf = (edx) != 0;
    edx = (uint32_t)(-(int32_t)edx); /* 0x00479624: neg edx */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = edx; /* 0x00479626: mov dword ptr [esp + 0x10], edx */
    goto L_0047963C; /* 0x0047962A: jmp 0x47963c */

L_0047962C:
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x0047962C: mov dword ptr [ebx + 0x5ad4a4], edx */
    MEM32(esp + 0x10) = edx; /* 0x00479632: mov dword ptr [esp + 0x10], edx */
    goto L_0047963C; /* 0x00479636: jmp 0x47963c */

L_00479638:
    edx = MEM32(esp + 0x10); /* 0x00479638: mov edx, dword ptr [esp + 0x10] */

L_0047963C:
    ecx = MEM32(esp + 0x1C); /* 0x0047963C: mov ecx, dword ptr [esp + 0x1c] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(0xFFu);
    ebp = ebp & 0xFFu; /* 0x00479640: and ebp, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = ebp; /* 0x00479646: mov eax, ebp */
    edi = MEM32(esp + 0x20); /* 0x00479648: mov edi, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(0xFFu);
    ecx = ecx & 0xFFu; /* 0x0047964C: and ecx, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x2C) = edx; /* 0x00479652: mov dword ptr [esp + 0x2c], edx */
    eax = eax + eax * 4; /* 0x00479656: lea eax, [eax + eax*4] */
    esi = 6; /* 0x00479659: mov esi, 6 */
    if (2u) _cf = (((eax) >> 30) & 1u); /* 0x0047965E: shl eax, 2 */
    if (2u) { _flag_a = recomp_flags_pack((eax << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 2u; /* 0x0047965E: shl eax, 2 */
    edx = esp + 0x2C; /* 0x00479661: lea edx, [esp + 0x2c] */
    MEM32(esp + 0x38) = esi; /* 0x00479665: mov dword ptr [esp + 0x38], esi */
    MEM32(eax + 0x5AD4A0) = ecx; /* 0x00479669: mov dword ptr [eax + 0x5ad4a0], ecx */
    SET_LO16(ecx, MEM16(esp + 0x14)); /* 0x0047966F: mov cx, word ptr [esp + 0x14] */
    MEM32(eax + 0x5AD4AC) = edi; /* 0x00479674: mov dword ptr [eax + 0x5ad4ac], edi */
    MEM16(eax + 0x5AD4B0) = (uint16_t)(LO16(ecx)); /* 0x0047967A: mov word ptr [eax + 0x5ad4b0], cx */
    eax = MEM32(esp + 0x364); /* 0x00479681: mov eax, dword ptr [esp + 0x364] */
    PUSH32(esp, edx); /* 0x00479688: push edx */
    ecx = MEM32(eax + 0x4); /* 0x00479689: mov ecx, dword ptr [eax + 4] */
    edx = MEM32(ecx + 0xC); /* 0x0047968C: mov edx, dword ptr [ecx + 0xc] */
    ecx = MEM32(esp + 0x68); /* 0x0047968F: mov ecx, dword ptr [esp + 0x68] */
    eax = MEM32(edx); /* 0x00479693: mov eax, dword ptr [edx] */
    PUSH32(esp, eax); /* 0x00479695: push eax */
    PUSH32(esp, 0); /* 0x00479696: push 0 */
    PUSH32(esp, ecx); /* 0x00479698: push ecx */
    RECOMP_CALL(sub_00485190); /* 0x00479699: call 0x485190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x37C); /* 0x0047969E: mov eax, dword ptr [esp + 0x37c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004796A5: add esp, 0x10 */
    _flag_k = FK_ADD;
    MEM32(eax) = edi; /* 0x004796A8: mov dword ptr [eax], edi */
    MEM32(eax + 0xC) = esi; /* 0x004796AA: mov dword ptr [eax + 0xc], esi */
    eax = MEM32(esp + 0x368); /* 0x004796AD: mov eax, dword ptr [esp + 0x368] */
    edi = POP32_VAL(esp); /* 0x004796B4: pop edi */
    esi = POP32_VAL(esp); /* 0x004796B5: pop esi */
    ebp = POP32_VAL(esp); /* 0x004796B6: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004796B7: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x350u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x350u; /* 0x004796B8: add esp, 0x350 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004796BE: ret  */

L_004796BF:
    ecx = esp + 0x10; /* 0x004796BF: lea ecx, [esp + 0x10] */
    edx = esp + 0x14; /* 0x004796C3: lea edx, [esp + 0x14] */
    PUSH32(esp, ecx); /* 0x004796C7: push ecx */
    eax = esp + 0x20; /* 0x004796C8: lea eax, [esp + 0x20] */
    PUSH32(esp, edx); /* 0x004796CC: push edx */
    PUSH32(esp, eax); /* 0x004796CD: push eax */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004796CE: push -1 */
    ecx = esp + 0x118; /* 0x004796D0: lea ecx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004796D7: push 0 */
    PUSH32(esp, ecx); /* 0x004796D9: push ecx */
    edx = esp + 0x98; /* 0x004796DA: lea edx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x004796E1: push esi */
    PUSH32(esp, edx); /* 0x004796E2: push edx */
    RECOMP_CALL(sub_00409EB0); /* 0x004796E3: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x30); /* 0x004796E8: mov edx, dword ptr [esp + 0x30] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x004796EC: add esp, 0x20 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = eax; /* 0x004796EF: mov dword ptr [esp + 0x20], eax */
    goto L_004795A7; /* 0x004796F3: jmp 0x4795a7 */

}

void sub_004790FA(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x004790FAu);

    goto L_004790FA;

L_00478FF0:
    SET_LO8(ecx, MEM8(ebp)); /* 0x00478FF0: mov cl, byte ptr [ebp] */
    /* cmp LO8(ecx), 0x2Fu */ /* 0x00478FF3: cmp cl, 0x2f */
    _flag_a = (uint32_t)(LO8(ecx)) << 24; _flag_b = (uint32_t)(0x2Fu) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004790F7; /* 0x00478FF6: jne 0x4790f7 */

L_00478FFC:
    /* cmp MEM8(ebp + 0x1), 0x25u */ /* 0x00478FFC: cmp byte ptr [ebp + 1], 0x25 */
    _flag_a = (uint32_t)(MEM8(ebp + 0x1)) << 24; _flag_b = (uint32_t)(0x25u) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004790F7; /* 0x00479000: jne 0x4790f7 */

L_00479006:
    eax = (int32_t)(int8_t)MEM8(ebp + 0x2); /* 0x00479006: movsx eax, byte ptr [ebp + 2] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFFFFFBAu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    eax = eax + 0xFFFFFFBAu; /* 0x0047900A: add eax, -0x46 */
    _flag_k = FK_ADD;
    /* cmp eax, 0x23u */ /* 0x0047900D: cmp eax, 0x23 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0x23u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_A(_flag_a, _flag_b)) goto L_004790F7; /* 0x00479010: ja 0x4790f7 */

L_00479016:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    edx = 0; /* 0x00479016: xor edx, edx */
    _cf = 0;
    _flag_k = FK_TEST;
    SET_LO8(edx, MEM8(eax + 0x479744)); /* 0x00479018: mov dl, byte ptr [eax + 0x479744] */
    { uint32_t _jt = MEM32(edx * 4 + 0x479730); /* 0x0047901E: jmp dword ptr [edx*4 + 0x479730] */
    switch (_jt) {
    case 0x00479025u: goto L_00479025;
    case 0x0047908Au: goto L_0047908A;
    case 0x004790F7u: goto L_004790F7;
    default: RECOMP_ITAIL(_jt); return;
    } }

L_00479025:
    eax = ebp + 0x3; /* 0x00479025: lea eax, [ebp + 3] */
    PUSH32(esp, eax); /* 0x00479028: push eax */
    RECOMP_CALL(sub_004610A8); /* 0x00479029: call 0x4610a8 */
    RECOMP_FLAGS_IN();
    edx = MEM32(eax * 4 + 0x596D00); /* 0x0047902E: mov edx, dword ptr [eax*4 + 0x596d00] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479035: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x6C; /* 0x00479038: lea ecx, [esp + 0x6c] */
    PUSH32(esp, 0xAu); /* 0x0047903C: push 0xa */
    PUSH32(esp, ecx); /* 0x0047903E: push ecx */
    PUSH32(esp, edx); /* 0x0047903F: push edx */
    RECOMP_CALL(sub_0049B3A0); /* 0x00479040: call 0x49b3a0 */
    RECOMP_FLAGS_IN();
    edi = esp + 0x78; /* 0x00479045: lea edi, [esp + 0x78] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x00479049: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047904C: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0047904E: add esp, 0xc */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479051: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479053: not ecx */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ecx; /* 0x00479055: sub edi, ecx */
    _flag_k = FK_CMP;
    eax = ecx; /* 0x00479057: mov eax, ecx */
    esi = edi; /* 0x00479059: mov esi, edi */
    edi = ebx; /* 0x0047905B: mov edi, ebx */
    if (2u) _cf = (((ecx) >> 1) & 1u); /* 0x0047905D: shr ecx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ecx >> 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 2u; /* 0x0047905D: shr ecx, 2 */
    { uint32_t _b = ecx * 4u; /* 0x00479060: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    ecx = eax; /* 0x00479062: mov ecx, eax */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479064: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    ecx = ecx & 3; /* 0x00479066: and ecx, 3 */
    _cf = 0;
    _flag_k = FK_TEST;
    { uint32_t _b = ecx * 1u; /* 0x00479069: rep movsb byte ptr es:[edi], byte ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 1u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    edi = esp + 0x6C; /* 0x0047906B: lea edi, [esp + 0x6c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047906F: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479072: repne scasb al, byte ptr es:[edi] */
    SET_LO8(eax, MEM8(ebp)); /* 0x00479074: mov al, byte ptr [ebp] */
    ecx = ~ecx; /* 0x00479077: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479079: dec ecx */
    _flag_k = FK_DEC;
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ebx = ebx + ecx; /* 0x0047907A: add ebx, ecx */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x3Au */ /* 0x0047907C: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004790FA; /* 0x0047907E: je 0x4790fa */

L_00479080:
    SET_LO8(eax, MEM8(ebp + 0x1)); /* 0x00479080: mov al, byte ptr [ebp + 1] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(1);
    ebp = ebp + 1; /* 0x00479083: inc ebp */
    _flag_k = FK_INC;
    /* cmp LO8(eax), 0x3Au */ /* 0x00479084: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_00479080; /* 0x00479086: jne 0x479080 */

L_00479088:
    goto L_004790FA; /* 0x00479088: jmp 0x4790fa */

L_0047908A:
    ecx = ebp + 0x3; /* 0x0047908A: lea ecx, [ebp + 3] */
    PUSH32(esp, ecx); /* 0x0047908D: push ecx */
    RECOMP_CALL(sub_004610A8); /* 0x0047908E: call 0x4610a8 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(eax * 4 + 0x596BE0)); /* 0x00479093: fld dword ptr [eax*4 + 0x596be0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0047909A: add esp, 4 */
    _flag_k = FK_ADD;
    edx = esp + 0x6C; /* 0x0047909D: lea edx, [esp + 0x6c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esp = esp - 8; /* 0x004790A1: sub esp, 8 */
    _flag_k = FK_CMP;
    { double _v = fp_pop(); *(double*)ADDR(esp) = _v; } /* 0x004790A4: fstp qword ptr [esp] */
    PUSH32(esp, 0x004A640Cu); /* 0x004790A7: push 0x4a640c */
    PUSH32(esp, edx); /* 0x004790AC: push edx */
    RECOMP_CALL(sub_004610AE); /* 0x004790AD: call 0x4610ae */
    RECOMP_FLAGS_IN();
    edi = esp + 0x7C; /* 0x004790B2: lea edi, [esp + 0x7c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x004790B6: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004790B9: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004790BB: add esp, 0x10 */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x004790BE: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x004790C0: not ecx */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ecx; /* 0x004790C2: sub edi, ecx */
    _flag_k = FK_CMP;
    eax = ecx; /* 0x004790C4: mov eax, ecx */
    esi = edi; /* 0x004790C6: mov esi, edi */
    edi = ebx; /* 0x004790C8: mov edi, ebx */
    if (2u) _cf = (((ecx) >> 1) & 1u); /* 0x004790CA: shr ecx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ecx >> 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 2u; /* 0x004790CA: shr ecx, 2 */
    { uint32_t _b = ecx * 4u; /* 0x004790CD: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    ecx = eax; /* 0x004790CF: mov ecx, eax */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004790D1: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    ecx = ecx & 3; /* 0x004790D3: and ecx, 3 */
    _cf = 0;
    _flag_k = FK_TEST;
    { uint32_t _b = ecx * 1u; /* 0x004790D6: rep movsb byte ptr es:[edi], byte ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 1u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    edi = esp + 0x6C; /* 0x004790D8: lea edi, [esp + 0x6c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x004790DC: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x004790DF: repne scasb al, byte ptr es:[edi] */
    SET_LO8(eax, MEM8(ebp)); /* 0x004790E1: mov al, byte ptr [ebp] */
    ecx = ~ecx; /* 0x004790E4: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x004790E6: dec ecx */
    _flag_k = FK_DEC;
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ebx = ebx + ecx; /* 0x004790E7: add ebx, ecx */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x3Au */ /* 0x004790E9: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004790FA; /* 0x004790EB: je 0x4790fa */

L_004790ED:
    SET_LO8(eax, MEM8(ebp + 0x1)); /* 0x004790ED: mov al, byte ptr [ebp + 1] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(1);
    ebp = ebp + 1; /* 0x004790F0: inc ebp */
    _flag_k = FK_INC;
    /* cmp LO8(eax), 0x3Au */ /* 0x004790F1: cmp al, 0x3a */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x3Au) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004790ED; /* 0x004790F3: jne 0x4790ed */

L_004790F5:
    goto L_004790FA; /* 0x004790F5: jmp 0x4790fa */

L_004790F7:
    MEM8(ebx) = (uint8_t)(LO8(ecx)); /* 0x004790F7: mov byte ptr [ebx], cl */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(1);
    ebx = ebx + 1; /* 0x004790F9: inc ebx */
    _flag_k = FK_INC;

L_004790FA:
    SET_LO8(eax, MEM8(ebp + 0x1)); /* 0x004790FA: mov al, byte ptr [ebp + 1] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(1);
    ebp = ebp + 1; /* 0x004790FD: inc ebp */
    _flag_k = FK_INC;
    /* test LO8(eax), LO8(eax) */ /* 0x004790FE: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_NZ(_flag_a, _flag_b)) goto L_00478FF0; /* 0x00479100: jne 0x478ff0 */

L_00479106:
    eax = MEM32(esp + 0x368); /* 0x00479106: mov eax, dword ptr [esp + 0x368] */
    edx = esp + 0x2C; /* 0x0047910D: lea edx, [esp + 0x2c] */
    MEM8(ebx) = (uint8_t)(0); /* 0x00479111: mov byte ptr [ebx], 0 */
    PUSH32(esp, edx); /* 0x00479114: push edx */
    SET_LO8(ecx, MEM8(eax)); /* 0x00479115: mov cl, byte ptr [eax] */
    PUSH32(esp, eax); /* 0x00479117: push eax */
    eax = MEM32(esp + 0x36C); /* 0x00479118: mov eax, dword ptr [esp + 0x36c] */
    MEM8(esp + 0x6C) = (uint8_t)(LO8(ecx)); /* 0x0047911F: mov byte ptr [esp + 0x6c], cl */
    PUSH32(esp, eax); /* 0x00479123: push eax */
    RECOMP_CALL(sub_00484520); /* 0x00479124: call 0x484520 */
    RECOMP_FLAGS_IN();
    esi = MEM32(esp + 0x34); /* 0x00479129: mov esi, dword ptr [esp + 0x34] */
    edx = MEM32(esp + 0x38); /* 0x0047912D: mov edx, dword ptr [esp + 0x38] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00479131: add esp, 0xc */
    _flag_k = FK_ADD;
    MEM32(esp + 0x368) = eax; /* 0x00479134: mov dword ptr [esp + 0x368], eax */
    /* test esi, esi */ /* 0x0047913B: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x10) = edx; /* 0x0047913D: mov dword ptr [esp + 0x10], edx */
    if (TEST_Z(_flag_a, _flag_b)) goto L_004791BE; /* 0x00479141: je 0x4791be */

L_00479143:
    PUSH32(esp, esi); /* 0x00479143: push esi */
    RECOMP_CALL(sub_0040A1B0); /* 0x00479144: call 0x40a1b0 */
    RECOMP_FLAGS_IN();
    MEM8(esp + 0x28) = (uint8_t)(LO8(eax)); /* 0x00479149: mov byte ptr [esp + 0x28], al */
    edi = esp + 0x10C; /* 0x0047914D: lea edi, [esp + 0x10c] */
    ebp = MEM32(esp + 0x28); /* 0x00479154: mov ebp, dword ptr [esp + 0x28] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479158: add esp, 4 */
    _flag_k = FK_ADD;
    eax = ebp; /* 0x0047915B: mov eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x0047915D: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = eax + eax * 4; /* 0x00479162: lea eax, [eax + eax*4] */
    if (2u) _cf = (((eax) >> 30) & 1u); /* 0x00479165: shl eax, 2 */
    if (2u) { _flag_a = recomp_flags_pack((eax << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 2u; /* 0x00479165: shl eax, 2 */
    SET_LO8(ecx, MEM8(eax + 0x5AD4A0)); /* 0x00479168: mov cl, byte ptr [eax + 0x5ad4a0] */
    SET_LO16(edx, MEM16(eax + 0x5AD4B0)); /* 0x0047916E: mov dx, word ptr [eax + 0x5ad4b0] */
    ebx = MEM32(eax + 0x5AD4AC); /* 0x00479175: mov ebx, dword ptr [eax + 0x5ad4ac] */
    MEM8(esp + 0x1C) = (uint8_t)(LO8(ecx)); /* 0x0047917B: mov byte ptr [esp + 0x1c], cl */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047917F: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479182: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479184: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479186: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479188: dec ecx */
    _flag_k = FK_DEC;
    MEM32(esp + 0x14) = edx; /* 0x00479189: mov dword ptr [esp + 0x14], edx */
    /* cmp LO16(edx), LO16(ecx) */ /* 0x0047918D: cmp dx, cx */
    _flag_a = (uint32_t)(LO16(edx)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    MEM32(esp + 0x20) = ebx; /* 0x00479190: mov dword ptr [esp + 0x20], ebx */
    if (CMP_L(_flag_a, _flag_b)) goto L_004791B8; /* 0x00479194: jl 0x4791b8 */

L_00479196:
    eax = MEM32(esp + 0x36C); /* 0x00479196: mov eax, dword ptr [esp + 0x36c] */
    MEM32(eax) = ebx; /* 0x0047919D: mov dword ptr [eax], ebx */
    MEM32(eax + 0xC) = 6; /* 0x0047919F: mov dword ptr [eax + 0xc], 6 */
    eax = MEM32(esp + 0x368); /* 0x004791A6: mov eax, dword ptr [esp + 0x368] */
    edi = POP32_VAL(esp); /* 0x004791AD: pop edi */
    esi = POP32_VAL(esp); /* 0x004791AE: pop esi */
    ebp = POP32_VAL(esp); /* 0x004791AF: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004791B0: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x350u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x350u; /* 0x004791B1: add esp, 0x350 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004791B7: ret  */

L_004791B8:
    edx = MEM32(esp + 0x10); /* 0x004791B8: mov edx, dword ptr [esp + 0x10] */
    goto L_004791C2; /* 0x004791BC: jmp 0x4791c2 */

L_004791BE:
    ebp = MEM32(esp + 0x24); /* 0x004791BE: mov ebp, dword ptr [esp + 0x24] */

L_004791C2:
    /* test esi, esi */ /* 0x004791C2: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004794F6; /* 0x004791C4: jne 0x4794f6 */

L_004791CA:
    esi = MEM32(esp + 0x18); /* 0x004791CA: mov esi, dword ptr [esp + 0x18] */
    MEM32(esp + 0x40) = 0x3F800000u; /* 0x004791CE: mov dword ptr [esp + 0x40], 0x3f800000 */
    /* test esi, esi */ /* 0x004791D6: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x44) = 0x3F800000u; /* 0x004791D8: mov dword ptr [esp + 0x44], 0x3f800000 */
    MEM32(esp + 0x48) = 0x3F800000u; /* 0x004791E0: mov dword ptr [esp + 0x48], 0x3f800000 */
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047963C; /* 0x004791E8: je 0x47963c */

L_004791EE:
    PUSH32(esp, esi); /* 0x004791EE: push esi */
    RECOMP_CALL(sub_0040C4A0); /* 0x004791EF: call 0x40c4a0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004791F4: add esp, 4 */
    _flag_k = FK_ADD;
    /* test LO8(eax), LO8(eax) */ /* 0x004791F7: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_00479638; /* 0x004791F9: je 0x479638 */

L_004791FF:
    edx = MEM32(esi + 0x4); /* 0x004791FF: mov edx, dword ptr [esi + 4] */
    eax = esp + 0xB0; /* 0x00479202: lea eax, [esp + 0xb0] */
    PUSH32(esp, eax); /* 0x00479209: push eax */
    esi = MEM32(edx + 0x4); /* 0x0047920A: mov esi, dword ptr [edx + 4] */
    RECOMP_CALL(sub_00445820); /* 0x0047920D: call 0x445820 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479212: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x40; /* 0x00479215: lea ecx, [esp + 0x40] */
    edx = esp + 0xB0; /* 0x00479219: lea edx, [esp + 0xb0] */
    PUSH32(esp, ecx); /* 0x00479220: push ecx */
    PUSH32(esp, edx); /* 0x00479221: push edx */
    RECOMP_CALL(sub_004475D0); /* 0x00479222: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(esp + 0x36C); /* 0x00479227: mov ecx, dword ptr [esp + 0x36c] */
    edx = MEM32(0x5AEEF0); /* 0x0047922E: mov edx, dword ptr [0x5aeef0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00479234: add esp, 8 */
    _flag_k = FK_ADD;
    eax = esp + 0xB0; /* 0x00479237: lea eax, [esp + 0xb0] */
    PUSH32(esp, eax); /* 0x0047923E: push eax */
    PUSH32(esp, 0); /* 0x0047923F: push 0 */
    PUSH32(esp, ecx); /* 0x00479241: push ecx */
    PUSH32(esp, edx); /* 0x00479242: push edx */
    PUSH32(esp, esi); /* 0x00479243: push esi */
    RECOMP_CALL(sub_0040C4E0); /* 0x00479244: call 0x40c4e0 */
    RECOMP_FLAGS_IN();
    esi = eax; /* 0x00479249: mov esi, eax */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x0047924B: add esp, 0x14 */
    _flag_k = FK_ADD;
    /* test esi, esi */ /* 0x0047924E: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00479638; /* 0x00479250: je 0x479638 */

L_00479256:
    eax = MEM32(esi + 0x4); /* 0x00479256: mov eax, dword ptr [esi + 4] */
    ebp = MEM32(esp + 0x10); /* 0x00479259: mov ebp, dword ptr [esp + 0x10] */
    ecx = MEM32(eax); /* 0x0047925D: mov ecx, dword ptr [eax] */
    MEM8(ecx + 0x8E) = (uint8_t)(1); /* 0x0047925F: mov byte ptr [ecx + 0x8e], 1 */
    RECOMP_CALL(sub_0040A1E0); /* 0x00479266: call 0x40a1e0 */
    RECOMP_FLAGS_IN();
    MEM8(esp + 0x24) = (uint8_t)(LO8(eax)); /* 0x0047926B: mov byte ptr [esp + 0x24], al */
    ecx = MEM32(0x5AE30C); /* 0x0047926F: mov ecx, dword ptr [0x5ae30c] */
    eax = MEM32(esp + 0x24); /* 0x00479275: mov eax, dword ptr [esp + 0x24] */
    edx = MEM32(esp + 0x10); /* 0x00479279: mov edx, dword ptr [esp + 0x10] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x0047927D: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    ebx = eax + eax * 4; /* 0x00479282: lea ebx, [eax + eax*4] */
    MEM32(eax * 4 + 0x5ACFA0) = esi; /* 0x00479285: mov dword ptr [eax*4 + 0x5acfa0], esi */
    if (2u) _cf = (((ebx) >> 30) & 1u); /* 0x0047928C: shl ebx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ebx << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ebx = ebx << 2u; /* 0x0047928C: shl ebx, 2 */
    MEM32(ebx + 0x5AD4A8) = ecx; /* 0x0047928F: mov dword ptr [ebx + 0x5ad4a8], ecx */
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x00479295: mov dword ptr [ebx + 0x5ad4a4], edx */
    /* cmp MEM32(esi), 2 */ /* 0x0047929B: cmp dword ptr [esi], 2 */
    _flag_a = (uint32_t)(MEM32(esi)); _flag_b = (uint32_t)(2);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004792A4; /* 0x0047929E: je 0x4792a4 */

L_004792A0:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004792A0: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    goto L_004792A7; /* 0x004792A2: jmp 0x4792a7 */

L_004792A4:
    eax = MEM32(esi + 0x4); /* 0x004792A4: mov eax, dword ptr [esi + 4] */

L_004792A7:
    ecx = MEM32(esp + 0x364); /* 0x004792A7: mov ecx, dword ptr [esp + 0x364] */
    MEM32(esp + 0x2C) = eax; /* 0x004792AE: mov dword ptr [esp + 0x2c], eax */
    eax = esp + 0x2C; /* 0x004792B2: lea eax, [esp + 0x2c] */
    MEM32(esp + 0x38) = 0xBu; /* 0x004792B6: mov dword ptr [esp + 0x38], 0xb */
    edx = MEM32(ecx + 0x4); /* 0x004792BE: mov edx, dword ptr [ecx + 4] */
    PUSH32(esp, eax); /* 0x004792C1: push eax */
    eax = MEM32(edx + 0xC); /* 0x004792C2: mov eax, dword ptr [edx + 0xc] */
    edx = MEM32(esp + 0x40); /* 0x004792C5: mov edx, dword ptr [esp + 0x40] */
    ecx = MEM32(eax); /* 0x004792C9: mov ecx, dword ptr [eax] */
    PUSH32(esp, ecx); /* 0x004792CB: push ecx */
    PUSH32(esp, 0); /* 0x004792CC: push 0 */
    PUSH32(esp, edx); /* 0x004792CE: push edx */
    RECOMP_CALL(sub_00485190); /* 0x004792CF: call 0x485190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x20); /* 0x004792D4: mov eax, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004792D8: add esp, 0x10 */
    _flag_k = FK_ADD;
    /* test eax, eax */ /* 0x004792DB: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_0047932E; /* 0x004792DD: jne 0x47932e */

L_004792DF:
    eax = esp + 0x10; /* 0x004792DF: lea eax, [esp + 0x10] */
    ecx = esp + 0x14; /* 0x004792E3: lea ecx, [esp + 0x14] */
    PUSH32(esp, eax); /* 0x004792E7: push eax */
    edx = esp + 0x20; /* 0x004792E8: lea edx, [esp + 0x20] */
    PUSH32(esp, ecx); /* 0x004792EC: push ecx */
    PUSH32(esp, edx); /* 0x004792ED: push edx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004792EE: push -1 */
    eax = esp + 0x118; /* 0x004792F0: lea eax, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004792F7: push 0 */
    PUSH32(esp, eax); /* 0x004792F9: push eax */
    ecx = esp + 0x98; /* 0x004792FA: lea ecx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479301: push esi */
    PUSH32(esp, ecx); /* 0x00479302: push ecx */
    MEM32(esp + 0x34) = 0xFFFFFFFFu; /* 0x00479303: mov dword ptr [esp + 0x34], 0xffffffff */
    RECOMP_CALL(sub_00409EB0); /* 0x0047930B: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    MEM32(esp + 0x40) = eax; /* 0x00479310: mov dword ptr [esp + 0x40], eax */
    edi = esp + 0x128; /* 0x00479314: lea edi, [esp + 0x128] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047931B: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047931E: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479320: add esp, 0x20 */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479323: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479325: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479327: dec ecx */
    _flag_k = FK_DEC;
    MEM32(esp + 0x14) = ecx; /* 0x00479328: mov dword ptr [esp + 0x14], ecx */
    goto L_0047935E; /* 0x0047932C: jmp 0x47935e */

L_0047932E:
    edx = esp + 0x10; /* 0x0047932E: lea edx, [esp + 0x10] */
    eax = esp + 0x14; /* 0x00479332: lea eax, [esp + 0x14] */
    PUSH32(esp, edx); /* 0x00479336: push edx */
    ecx = esp + 0x20; /* 0x00479337: lea ecx, [esp + 0x20] */
    PUSH32(esp, eax); /* 0x0047933B: push eax */
    PUSH32(esp, ecx); /* 0x0047933C: push ecx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x0047933D: push -1 */
    edx = esp + 0x118; /* 0x0047933F: lea edx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x00479346: push 0 */
    PUSH32(esp, edx); /* 0x00479348: push edx */
    eax = esp + 0x98; /* 0x00479349: lea eax, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479350: push esi */
    PUSH32(esp, eax); /* 0x00479351: push eax */
    RECOMP_CALL(sub_00409EB0); /* 0x00479352: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479357: add esp, 0x20 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = eax; /* 0x0047935A: mov dword ptr [esp + 0x20], eax */

L_0047935E:
    eax = MEM32(esp + 0x10); /* 0x0047935E: mov eax, dword ptr [esp + 0x10] */
    /* cmp eax, ebp */ /* 0x00479362: cmp eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ebp);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00479378; /* 0x00479364: je 0x479378 */

L_00479366:
    /* test eax, eax */ /* 0x00479366: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_00479372; /* 0x00479368: jge 0x479372 */

L_0047936A:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(eax);
    _cf = (eax) != 0;
    eax = (uint32_t)(-(int32_t)eax); /* 0x0047936A: neg eax */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = eax; /* 0x0047936C: mov dword ptr [esp + 0x10], eax */
    goto L_00479378; /* 0x00479370: jmp 0x479378 */

L_00479372:
    MEM32(ebx + 0x5AD4A4) = eax; /* 0x00479372: mov dword ptr [ebx + 0x5ad4a4], eax */

L_00479378:
    ecx = esp + 0x80; /* 0x00479378: lea ecx, [esp + 0x80] */
    edx = esp + 0x108; /* 0x0047937F: lea edx, [esp + 0x108] */
    PUSH32(esp, ecx); /* 0x00479386: push ecx */
    PUSH32(esp, edx); /* 0x00479387: push edx */
    RECOMP_CALL(sub_004096B0); /* 0x00479388: call 0x4096b0 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esi + 0x4); /* 0x0047938D: mov eax, dword ptr [esi + 4] */
    edi = MEM32(esi + 0x24); /* 0x00479390: mov edi, dword ptr [esi + 0x24] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00479393: add esp, 8 */
    _flag_k = FK_ADD;
    ebx = MEM32(eax + 0x8); /* 0x00479396: mov ebx, dword ptr [eax + 8] */
    SET_LO8(eax, MEM8(0x4A63A4)); /* 0x00479399: mov al, byte ptr [0x4a63a4] */
    /* test LO8(eax), LO8(eax) */ /* 0x0047939E: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047948C; /* 0x004793A0: je 0x47948c */

L_004793A6:
    ecx = MEM32(0x5AE400); /* 0x004793A6: mov ecx, dword ptr [0x5ae400] */
    edx = MEM32(0x5AE3FC); /* 0x004793AC: mov edx, dword ptr [0x5ae3fc] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004793B2: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x50) = ecx; /* 0x004793B4: mov dword ptr [esp + 0x50], ecx */
    MEM32(esp + 0x54) = eax; /* 0x004793B8: mov dword ptr [esp + 0x54], eax */
    PUSH32(esp, esi); /* 0x004793BC: push esi */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793BD: fild qword ptr [esp + 0x54] */
    MEM32(esp + 0x54) = edx; /* 0x004793C1: mov dword ptr [esp + 0x54], edx */
    MEM32(esp + 0x58) = eax; /* 0x004793C5: mov dword ptr [esp + 0x58], eax */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793C9: fild qword ptr [esp + 0x54] */
    fp_xch(1); /* 0x004793CD: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA6C), 1); /* 0x004793CF: fmul dword ptr [0x49fa6c] */
    fp_xch(1); /* 0x004793D5: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA70), 1); /* 0x004793D7: fmul dword ptr [0x49fa70] */
    fp_xch(1); /* 0x004793DD: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x1C) = _v; } /* 0x004793DF: fstp dword ptr [esp + 0x1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x50) = _v; } /* 0x004793E3: fstp dword ptr [esp + 0x50] */
    RECOMP_CALL(sub_0045CD40); /* 0x004793E7: call 0x45cd40 */
    RECOMP_FLAGS_IN();
    fp_push((double)(int32_t)MEM32(esp + 0x64)); /* 0x004793EC: fild dword ptr [esp + 0x64] */
    fp_push((double)(int32_t)MEM32(esp + 0x6C)); /* 0x004793F0: fild dword ptr [esp + 0x6c] */
    SET_LO8(eax, MEM8(esp + 0xB0)); /* 0x004793F4: mov al, byte ptr [esp + 0xb0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004793FB: add esp, 4 */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x63u */ /* 0x004793FE: cmp al, 0x63 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x63u) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479400: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x00479406: fxch st(1) */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479408: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x0047940E: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x3C) = _v; } /* 0x00479410: fstp dword ptr [esp + 0x3c] */
    ecx = MEM32(esp + 0x3C); /* 0x00479414: mov ecx, dword ptr [esp + 0x3c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x28) = _v; } /* 0x00479418: fstp dword ptr [esp + 0x28] */
    eax = MEM32(esp + 0x28); /* 0x0047941C: mov eax, dword ptr [esp + 0x28] */
    PUSH32(esp, eax); /* 0x00479420: push eax */
    PUSH32(esp, ecx); /* 0x00479421: push ecx */
    if (CMP_NE(_flag_a, _flag_b)) goto L_00479456; /* 0x00479422: jne 0x479456 */

L_00479424:
    edx = esp + 0x48; /* 0x00479424: lea edx, [esp + 0x48] */
    PUSH32(esp, 0x3F000000u); /* 0x00479428: push 0x3f000000 */
    PUSH32(esp, edx); /* 0x0047942D: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x0047942E: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x00479433: call 0x423490 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(esp + 0x94)); /* 0x00479438: fld dword ptr [esp + 0x94] */
    _st[0] *= (double)*(float*)ADDR(0x49FA64); /* 0x0047943F: fmul dword ptr [0x49fa64] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479445: add esp, 0x14 */
    _flag_k = FK_ADD;
    _st[0] = (double)*(float*)ADDR(esp + 0x40) - _st[0]; /* 0x00479448: fsubr dword ptr [esp + 0x40] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x18); /* 0x0047944C: fmul dword ptr [esp + 0x18] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x40) = _v; } /* 0x00479450: fstp dword ptr [esp + 0x40] */
    goto L_00479476; /* 0x00479454: jmp 0x479476 */

L_00479456:
    fp_push((double)(int32_t)MEM32(esp + 0x60)); /* 0x00479456: fild dword ptr [esp + 0x60] */
    PUSH32(esp, ecx); /* 0x0047945A: push ecx */
    edx = esp + 0x4C; /* 0x0047945B: lea edx, [esp + 0x4c] */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x0047945F: fmul dword ptr [0x49fa74] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x00479465: fstp dword ptr [esp] */
    PUSH32(esp, edx); /* 0x00479468: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x00479469: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x0047946E: call 0x423490 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479473: add esp, 0x14 */
    _flag_k = FK_ADD;

L_00479476:
    eax = MEM32(esp + 0x18); /* 0x00479476: mov eax, dword ptr [esp + 0x18] */
    ecx = MEM32(esp + 0x4C); /* 0x0047947A: mov ecx, dword ptr [esp + 0x4c] */
    MEM32(edi) = 4; /* 0x0047947E: mov dword ptr [edi], 4 */
    MEM32(edi + 0x34) = eax; /* 0x00479484: mov dword ptr [edi + 0x34], eax */
    MEM32(edi + 0x54) = ecx; /* 0x00479487: mov dword ptr [edi + 0x54], ecx */
    goto L_004794AD; /* 0x0047948A: jmp 0x4794ad */

L_0047948C:
    PUSH32(esp, esi); /* 0x0047948C: push esi */
    RECOMP_CALL(sub_0045CD80); /* 0x0047948D: call 0x45cd80 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x50); /* 0x00479492: mov edx, dword ptr [esp + 0x50] */
    eax = MEM32(esp + 0x60); /* 0x00479496: mov eax, dword ptr [esp + 0x60] */
    ecx = MEM32(esp + 0x54); /* 0x0047949A: mov ecx, dword ptr [esp + 0x54] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0047949E: add esp, 4 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x40) = edx; /* 0x004794A1: mov dword ptr [esp + 0x40], edx */
    MEM32(esp + 0x44) = eax; /* 0x004794A5: mov dword ptr [esp + 0x44], eax */
    MEM32(esp + 0x48) = ecx; /* 0x004794A9: mov dword ptr [esp + 0x48], ecx */

L_004794AD:
    edx = esp + 0x40; /* 0x004794AD: lea edx, [esp + 0x40] */
    PUSH32(esp, edx); /* 0x004794B1: push edx */
    PUSH32(esp, edi); /* 0x004794B2: push edi */
    RECOMP_CALL(sub_004475D0); /* 0x004794B3: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x004794B8: add esp, 8 */
    _flag_k = FK_ADD;
    /* test ebx, ebx */ /* 0x004794BB: test ebx, ebx */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ebx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_004794D7; /* 0x004794BD: je 0x4794d7 */

L_004794BF:
    PUSH32(esp, ebx); /* 0x004794BF: push ebx */
    RECOMP_CALL(sub_004457C0); /* 0x004794C0: call 0x4457c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794C5: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x40; /* 0x004794C8: lea ecx, [esp + 0x40] */
    PUSH32(esp, ecx); /* 0x004794CC: push ecx */
    PUSH32(esp, esi); /* 0x004794CD: push esi */
    PUSH32(esp, eax); /* 0x004794CE: push eax */
    RECOMP_CALL(sub_00433D90); /* 0x004794CF: call 0x433d90 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004794D4: add esp, 0xc */
    _flag_k = FK_ADD;

L_004794D7:
    PUSH32(esp, esi); /* 0x004794D7: push esi */
    RECOMP_CALL(sub_0045D3C0); /* 0x004794D8: call 0x45d3c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794DD: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, esi); /* 0x004794E0: push esi */
    RECOMP_CALL(sub_00410560); /* 0x004794E1: call 0x410560 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x14); /* 0x004794E6: mov edx, dword ptr [esp + 0x14] */
    ebp = MEM32(esp + 0x28); /* 0x004794EA: mov ebp, dword ptr [esp + 0x28] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794EE: add esp, 4 */
    _flag_k = FK_ADD;
    goto L_0047963C; /* 0x004794F1: jmp 0x47963c */

L_004794F6:
    eax = ebp; /* 0x004794F6: mov eax, ebp */
    ecx = MEM32(0x5AE30C); /* 0x004794F8: mov ecx, dword ptr [0x5ae30c] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x004794FE: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    ebx = eax + eax * 4; /* 0x00479503: lea ebx, [eax + eax*4] */
    if (2u) _cf = (((ebx) >> 30) & 1u); /* 0x00479506: shl ebx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ebx << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ebx = ebx << 2u; /* 0x00479506: shl ebx, 2 */
    edi = MEM32(ebx + 0x5AD4A8); /* 0x00479509: mov edi, dword ptr [ebx + 0x5ad4a8] */
    SET_LO8(eax, MEM8(ebx + 0x5AD4A0)); /* 0x0047950F: mov al, byte ptr [ebx + 0x5ad4a0] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - edi; /* 0x00479515: sub ecx, edi */
    _flag_k = FK_CMP;
    MEM8(esp + 0x1C) = (uint8_t)(LO8(eax)); /* 0x00479517: mov byte ptr [esp + 0x1c], al */
    /* cmp ecx, edx */ /* 0x0047951B: cmp ecx, edx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_B(_flag_a, _flag_b)) goto L_004795D6; /* 0x0047951D: jb 0x4795d6 */

L_00479523:
    edi = MEM32(ebx + 0x5AD4A4); /* 0x00479523: mov edi, dword ptr [ebx + 0x5ad4a4] */
    edx = edi; /* 0x00479529: mov edx, edi */
    MEM32(esp + 0x18) = edi; /* 0x0047952B: mov dword ptr [esp + 0x18], edi */
    /* test edi, edi */ /* 0x0047952F: test edi, edi */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(edi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x10) = edx; /* 0x00479531: mov dword ptr [esp + 0x10], edx */
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004796BF; /* 0x00479535: jne 0x4796bf */

L_0047953B:
    edi = esp + 0x108; /* 0x0047953B: lea edi, [esp + 0x108] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x00479542: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479545: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479547: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479549: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x0047954B: dec ecx */
    _flag_k = FK_DEC;
    /* cmp MEM16(esp + 0x14), LO16(ecx) */ /* 0x0047954C: cmp word ptr [esp + 0x14], cx */
    _flag_a = (uint32_t)(MEM16(esp + 0x14)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    if (CMP_GE(_flag_a, _flag_b)) goto L_004795A3; /* 0x00479551: jge 0x4795a3 */

L_00479553:
    /* test edx, edx */ /* 0x00479553: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004795A3; /* 0x00479555: jne 0x4795a3 */

L_00479557:
    edx = esp + 0x10; /* 0x00479557: lea edx, [esp + 0x10] */
    eax = esp + 0x14; /* 0x0047955B: lea eax, [esp + 0x14] */
    PUSH32(esp, edx); /* 0x0047955F: push edx */
    ecx = esp + 0x20; /* 0x00479560: lea ecx, [esp + 0x20] */
    PUSH32(esp, eax); /* 0x00479564: push eax */
    PUSH32(esp, ecx); /* 0x00479565: push ecx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x00479566: push -1 */
    edx = esp + 0x118; /* 0x00479568: lea edx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x0047956F: push 0 */
    PUSH32(esp, edx); /* 0x00479571: push edx */
    eax = esp + 0x98; /* 0x00479572: lea eax, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479579: push esi */
    PUSH32(esp, eax); /* 0x0047957A: push eax */
    RECOMP_CALL(sub_00409EB0); /* 0x0047957B: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    MEM32(esp + 0x40) = eax; /* 0x00479580: mov dword ptr [esp + 0x40], eax */
    edi = esp + 0x128; /* 0x00479584: lea edi, [esp + 0x128] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047958B: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047958E: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479590: add esp, 0x20 */
    _flag_k = FK_ADD;
    edx = MEM32(esp + 0x10); /* 0x00479593: mov edx, dword ptr [esp + 0x10] */
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479597: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479599: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x0047959B: dec ecx */
    _flag_k = FK_DEC;
    /* cmp MEM16(esp + 0x14), LO16(ecx) */ /* 0x0047959C: cmp word ptr [esp + 0x14], cx */
    _flag_a = (uint32_t)(MEM16(esp + 0x14)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    if (CMP_L(_flag_a, _flag_b)) goto L_00479553; /* 0x004795A1: jl 0x479553 */

L_004795A3:
    edi = MEM32(esp + 0x18); /* 0x004795A3: mov edi, dword ptr [esp + 0x18] */

L_004795A7:
    eax = MEM32(0x5AE30C); /* 0x004795A7: mov eax, dword ptr [0x5ae30c] */
    /* cmp edx, edi */ /* 0x004795AC: cmp edx, edi */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795AE: mov dword ptr [ebx + 0x5ad4a8], eax */
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004795CE; /* 0x004795B4: je 0x4795ce */

L_004795B6:
    /* test edx, edx */ /* 0x004795B6: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_004795C8; /* 0x004795B8: jge 0x4795c8 */

L_004795BA:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(edx);
    _cf = (edx) != 0;
    edx = (uint32_t)(-(int32_t)edx); /* 0x004795BA: neg edx */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = edx; /* 0x004795BC: mov dword ptr [esp + 0x10], edx */
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795C0: mov dword ptr [ebx + 0x5ad4a8], eax */
    goto L_0047963C; /* 0x004795C6: jmp 0x47963c */

L_004795C8:
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x004795C8: mov dword ptr [ebx + 0x5ad4a4], edx */

L_004795CE:
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795CE: mov dword ptr [ebx + 0x5ad4a8], eax */
    goto L_0047963C; /* 0x004795D4: jmp 0x47963c */

L_004795D6:
    eax = MEM32(esp + 0x20); /* 0x004795D6: mov eax, dword ptr [esp + 0x20] */
    /* test eax, eax */ /* 0x004795DA: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047963C; /* 0x004795DC: je 0x47963c */

L_004795DE:
    edi = MEM32(ebx + 0x5AD4A4); /* 0x004795DE: mov edi, dword ptr [ebx + 0x5ad4a4] */
    eax = esp + 0x18; /* 0x004795E4: lea eax, [esp + 0x18] */
    ecx = esp + 0x14; /* 0x004795E8: lea ecx, [esp + 0x14] */
    PUSH32(esp, eax); /* 0x004795EC: push eax */
    edx = esp + 0x20; /* 0x004795ED: lea edx, [esp + 0x20] */
    PUSH32(esp, ecx); /* 0x004795F1: push ecx */
    PUSH32(esp, edx); /* 0x004795F2: push edx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004795F3: push -1 */
    eax = esp + 0x118; /* 0x004795F5: lea eax, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004795FC: push 0 */
    PUSH32(esp, eax); /* 0x004795FE: push eax */
    ecx = esp + 0x98; /* 0x004795FF: lea ecx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479606: push esi */
    PUSH32(esp, ecx); /* 0x00479607: push ecx */
    MEM32(esp + 0x38) = edi; /* 0x00479608: mov dword ptr [esp + 0x38], edi */
    RECOMP_CALL(sub_00409EB0); /* 0x0047960C: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x38); /* 0x00479611: mov edx, dword ptr [esp + 0x38] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479615: add esp, 0x20 */
    _flag_k = FK_ADD;
    /* cmp edx, edi */ /* 0x00479618: cmp edx, edi */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(esp + 0x20) = eax; /* 0x0047961A: mov dword ptr [esp + 0x20], eax */
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00479638; /* 0x0047961E: je 0x479638 */

L_00479620:
    /* test edx, edx */ /* 0x00479620: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_0047962C; /* 0x00479622: jge 0x47962c */

L_00479624:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(edx);
    _cf = (edx) != 0;
    edx = (uint32_t)(-(int32_t)edx); /* 0x00479624: neg edx */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = edx; /* 0x00479626: mov dword ptr [esp + 0x10], edx */
    goto L_0047963C; /* 0x0047962A: jmp 0x47963c */

L_0047962C:
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x0047962C: mov dword ptr [ebx + 0x5ad4a4], edx */
    MEM32(esp + 0x10) = edx; /* 0x00479632: mov dword ptr [esp + 0x10], edx */
    goto L_0047963C; /* 0x00479636: jmp 0x47963c */

L_00479638:
    edx = MEM32(esp + 0x10); /* 0x00479638: mov edx, dword ptr [esp + 0x10] */

L_0047963C:
    ecx = MEM32(esp + 0x1C); /* 0x0047963C: mov ecx, dword ptr [esp + 0x1c] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(0xFFu);
    ebp = ebp & 0xFFu; /* 0x00479640: and ebp, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = ebp; /* 0x00479646: mov eax, ebp */
    edi = MEM32(esp + 0x20); /* 0x00479648: mov edi, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(0xFFu);
    ecx = ecx & 0xFFu; /* 0x0047964C: and ecx, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x2C) = edx; /* 0x00479652: mov dword ptr [esp + 0x2c], edx */
    eax = eax + eax * 4; /* 0x00479656: lea eax, [eax + eax*4] */
    esi = 6; /* 0x00479659: mov esi, 6 */
    if (2u) _cf = (((eax) >> 30) & 1u); /* 0x0047965E: shl eax, 2 */
    if (2u) { _flag_a = recomp_flags_pack((eax << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 2u; /* 0x0047965E: shl eax, 2 */
    edx = esp + 0x2C; /* 0x00479661: lea edx, [esp + 0x2c] */
    MEM32(esp + 0x38) = esi; /* 0x00479665: mov dword ptr [esp + 0x38], esi */
    MEM32(eax + 0x5AD4A0) = ecx; /* 0x00479669: mov dword ptr [eax + 0x5ad4a0], ecx */
    SET_LO16(ecx, MEM16(esp + 0x14)); /* 0x0047966F: mov cx, word ptr [esp + 0x14] */
    MEM32(eax + 0x5AD4AC) = edi; /* 0x00479674: mov dword ptr [eax + 0x5ad4ac], edi */
    MEM16(eax + 0x5AD4B0) = (uint16_t)(LO16(ecx)); /* 0x0047967A: mov word ptr [eax + 0x5ad4b0], cx */
    eax = MEM32(esp + 0x364); /* 0x00479681: mov eax, dword ptr [esp + 0x364] */
    PUSH32(esp, edx); /* 0x00479688: push edx */
    ecx = MEM32(eax + 0x4); /* 0x00479689: mov ecx, dword ptr [eax + 4] */
    edx = MEM32(ecx + 0xC); /* 0x0047968C: mov edx, dword ptr [ecx + 0xc] */
    ecx = MEM32(esp + 0x68); /* 0x0047968F: mov ecx, dword ptr [esp + 0x68] */
    eax = MEM32(edx); /* 0x00479693: mov eax, dword ptr [edx] */
    PUSH32(esp, eax); /* 0x00479695: push eax */
    PUSH32(esp, 0); /* 0x00479696: push 0 */
    PUSH32(esp, ecx); /* 0x00479698: push ecx */
    RECOMP_CALL(sub_00485190); /* 0x00479699: call 0x485190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x37C); /* 0x0047969E: mov eax, dword ptr [esp + 0x37c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004796A5: add esp, 0x10 */
    _flag_k = FK_ADD;
    MEM32(eax) = edi; /* 0x004796A8: mov dword ptr [eax], edi */
    MEM32(eax + 0xC) = esi; /* 0x004796AA: mov dword ptr [eax + 0xc], esi */
    eax = MEM32(esp + 0x368); /* 0x004796AD: mov eax, dword ptr [esp + 0x368] */
    edi = POP32_VAL(esp); /* 0x004796B4: pop edi */
    esi = POP32_VAL(esp); /* 0x004796B5: pop esi */
    ebp = POP32_VAL(esp); /* 0x004796B6: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004796B7: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x350u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x350u; /* 0x004796B8: add esp, 0x350 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004796BE: ret  */

L_004796BF:
    ecx = esp + 0x10; /* 0x004796BF: lea ecx, [esp + 0x10] */
    edx = esp + 0x14; /* 0x004796C3: lea edx, [esp + 0x14] */
    PUSH32(esp, ecx); /* 0x004796C7: push ecx */
    eax = esp + 0x20; /* 0x004796C8: lea eax, [esp + 0x20] */
    PUSH32(esp, edx); /* 0x004796CC: push edx */
    PUSH32(esp, eax); /* 0x004796CD: push eax */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004796CE: push -1 */
    ecx = esp + 0x118; /* 0x004796D0: lea ecx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004796D7: push 0 */
    PUSH32(esp, ecx); /* 0x004796D9: push ecx */
    edx = esp + 0x98; /* 0x004796DA: lea edx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x004796E1: push esi */
    PUSH32(esp, edx); /* 0x004796E2: push edx */
    RECOMP_CALL(sub_00409EB0); /* 0x004796E3: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x30); /* 0x004796E8: mov edx, dword ptr [esp + 0x30] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x004796EC: add esp, 0x20 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = eax; /* 0x004796EF: mov dword ptr [esp + 0x20], eax */
    goto L_004795A7; /* 0x004796F3: jmp 0x4795a7 */

}

void sub_004791C2(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x004791C2u);

L_004791C2:
    /* test esi, esi */ /* 0x004791C2: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004794F6; /* 0x004791C4: jne 0x4794f6 */

L_004791CA:
    esi = MEM32(esp + 0x18); /* 0x004791CA: mov esi, dword ptr [esp + 0x18] */
    MEM32(esp + 0x40) = 0x3F800000u; /* 0x004791CE: mov dword ptr [esp + 0x40], 0x3f800000 */
    /* test esi, esi */ /* 0x004791D6: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x44) = 0x3F800000u; /* 0x004791D8: mov dword ptr [esp + 0x44], 0x3f800000 */
    MEM32(esp + 0x48) = 0x3F800000u; /* 0x004791E0: mov dword ptr [esp + 0x48], 0x3f800000 */
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047963C; /* 0x004791E8: je 0x47963c */

L_004791EE:
    PUSH32(esp, esi); /* 0x004791EE: push esi */
    RECOMP_CALL(sub_0040C4A0); /* 0x004791EF: call 0x40c4a0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004791F4: add esp, 4 */
    _flag_k = FK_ADD;
    /* test LO8(eax), LO8(eax) */ /* 0x004791F7: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_00479638; /* 0x004791F9: je 0x479638 */

L_004791FF:
    edx = MEM32(esi + 0x4); /* 0x004791FF: mov edx, dword ptr [esi + 4] */
    eax = esp + 0xB0; /* 0x00479202: lea eax, [esp + 0xb0] */
    PUSH32(esp, eax); /* 0x00479209: push eax */
    esi = MEM32(edx + 0x4); /* 0x0047920A: mov esi, dword ptr [edx + 4] */
    RECOMP_CALL(sub_00445820); /* 0x0047920D: call 0x445820 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00479212: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x40; /* 0x00479215: lea ecx, [esp + 0x40] */
    edx = esp + 0xB0; /* 0x00479219: lea edx, [esp + 0xb0] */
    PUSH32(esp, ecx); /* 0x00479220: push ecx */
    PUSH32(esp, edx); /* 0x00479221: push edx */
    RECOMP_CALL(sub_004475D0); /* 0x00479222: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(esp + 0x36C); /* 0x00479227: mov ecx, dword ptr [esp + 0x36c] */
    edx = MEM32(0x5AEEF0); /* 0x0047922E: mov edx, dword ptr [0x5aeef0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00479234: add esp, 8 */
    _flag_k = FK_ADD;
    eax = esp + 0xB0; /* 0x00479237: lea eax, [esp + 0xb0] */
    PUSH32(esp, eax); /* 0x0047923E: push eax */
    PUSH32(esp, 0); /* 0x0047923F: push 0 */
    PUSH32(esp, ecx); /* 0x00479241: push ecx */
    PUSH32(esp, edx); /* 0x00479242: push edx */
    PUSH32(esp, esi); /* 0x00479243: push esi */
    RECOMP_CALL(sub_0040C4E0); /* 0x00479244: call 0x40c4e0 */
    RECOMP_FLAGS_IN();
    esi = eax; /* 0x00479249: mov esi, eax */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x0047924B: add esp, 0x14 */
    _flag_k = FK_ADD;
    /* test esi, esi */ /* 0x0047924E: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00479638; /* 0x00479250: je 0x479638 */

L_00479256:
    eax = MEM32(esi + 0x4); /* 0x00479256: mov eax, dword ptr [esi + 4] */
    ebp = MEM32(esp + 0x10); /* 0x00479259: mov ebp, dword ptr [esp + 0x10] */
    ecx = MEM32(eax); /* 0x0047925D: mov ecx, dword ptr [eax] */
    MEM8(ecx + 0x8E) = (uint8_t)(1); /* 0x0047925F: mov byte ptr [ecx + 0x8e], 1 */
    RECOMP_CALL(sub_0040A1E0); /* 0x00479266: call 0x40a1e0 */
    RECOMP_FLAGS_IN();
    MEM8(esp + 0x24) = (uint8_t)(LO8(eax)); /* 0x0047926B: mov byte ptr [esp + 0x24], al */
    ecx = MEM32(0x5AE30C); /* 0x0047926F: mov ecx, dword ptr [0x5ae30c] */
    eax = MEM32(esp + 0x24); /* 0x00479275: mov eax, dword ptr [esp + 0x24] */
    edx = MEM32(esp + 0x10); /* 0x00479279: mov edx, dword ptr [esp + 0x10] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x0047927D: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    ebx = eax + eax * 4; /* 0x00479282: lea ebx, [eax + eax*4] */
    MEM32(eax * 4 + 0x5ACFA0) = esi; /* 0x00479285: mov dword ptr [eax*4 + 0x5acfa0], esi */
    if (2u) _cf = (((ebx) >> 30) & 1u); /* 0x0047928C: shl ebx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ebx << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ebx = ebx << 2u; /* 0x0047928C: shl ebx, 2 */
    MEM32(ebx + 0x5AD4A8) = ecx; /* 0x0047928F: mov dword ptr [ebx + 0x5ad4a8], ecx */
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x00479295: mov dword ptr [ebx + 0x5ad4a4], edx */
    /* cmp MEM32(esi), 2 */ /* 0x0047929B: cmp dword ptr [esi], 2 */
    _flag_a = (uint32_t)(MEM32(esi)); _flag_b = (uint32_t)(2);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004792A4; /* 0x0047929E: je 0x4792a4 */

L_004792A0:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004792A0: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    goto L_004792A7; /* 0x004792A2: jmp 0x4792a7 */

L_004792A4:
    eax = MEM32(esi + 0x4); /* 0x004792A4: mov eax, dword ptr [esi + 4] */

L_004792A7:
    ecx = MEM32(esp + 0x364); /* 0x004792A7: mov ecx, dword ptr [esp + 0x364] */
    MEM32(esp + 0x2C) = eax; /* 0x004792AE: mov dword ptr [esp + 0x2c], eax */
    eax = esp + 0x2C; /* 0x004792B2: lea eax, [esp + 0x2c] */
    MEM32(esp + 0x38) = 0xBu; /* 0x004792B6: mov dword ptr [esp + 0x38], 0xb */
    edx = MEM32(ecx + 0x4); /* 0x004792BE: mov edx, dword ptr [ecx + 4] */
    PUSH32(esp, eax); /* 0x004792C1: push eax */
    eax = MEM32(edx + 0xC); /* 0x004792C2: mov eax, dword ptr [edx + 0xc] */
    edx = MEM32(esp + 0x40); /* 0x004792C5: mov edx, dword ptr [esp + 0x40] */
    ecx = MEM32(eax); /* 0x004792C9: mov ecx, dword ptr [eax] */
    PUSH32(esp, ecx); /* 0x004792CB: push ecx */
    PUSH32(esp, 0); /* 0x004792CC: push 0 */
    PUSH32(esp, edx); /* 0x004792CE: push edx */
    RECOMP_CALL(sub_00485190); /* 0x004792CF: call 0x485190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x20); /* 0x004792D4: mov eax, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004792D8: add esp, 0x10 */
    _flag_k = FK_ADD;
    /* test eax, eax */ /* 0x004792DB: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_0047932E; /* 0x004792DD: jne 0x47932e */

L_004792DF:
    eax = esp + 0x10; /* 0x004792DF: lea eax, [esp + 0x10] */
    ecx = esp + 0x14; /* 0x004792E3: lea ecx, [esp + 0x14] */
    PUSH32(esp, eax); /* 0x004792E7: push eax */
    edx = esp + 0x20; /* 0x004792E8: lea edx, [esp + 0x20] */
    PUSH32(esp, ecx); /* 0x004792EC: push ecx */
    PUSH32(esp, edx); /* 0x004792ED: push edx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004792EE: push -1 */
    eax = esp + 0x118; /* 0x004792F0: lea eax, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004792F7: push 0 */
    PUSH32(esp, eax); /* 0x004792F9: push eax */
    ecx = esp + 0x98; /* 0x004792FA: lea ecx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479301: push esi */
    PUSH32(esp, ecx); /* 0x00479302: push ecx */
    MEM32(esp + 0x34) = 0xFFFFFFFFu; /* 0x00479303: mov dword ptr [esp + 0x34], 0xffffffff */
    RECOMP_CALL(sub_00409EB0); /* 0x0047930B: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    MEM32(esp + 0x40) = eax; /* 0x00479310: mov dword ptr [esp + 0x40], eax */
    edi = esp + 0x128; /* 0x00479314: lea edi, [esp + 0x128] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047931B: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047931E: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479320: add esp, 0x20 */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479323: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479325: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479327: dec ecx */
    _flag_k = FK_DEC;
    MEM32(esp + 0x14) = ecx; /* 0x00479328: mov dword ptr [esp + 0x14], ecx */
    goto L_0047935E; /* 0x0047932C: jmp 0x47935e */

L_0047932E:
    edx = esp + 0x10; /* 0x0047932E: lea edx, [esp + 0x10] */
    eax = esp + 0x14; /* 0x00479332: lea eax, [esp + 0x14] */
    PUSH32(esp, edx); /* 0x00479336: push edx */
    ecx = esp + 0x20; /* 0x00479337: lea ecx, [esp + 0x20] */
    PUSH32(esp, eax); /* 0x0047933B: push eax */
    PUSH32(esp, ecx); /* 0x0047933C: push ecx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x0047933D: push -1 */
    edx = esp + 0x118; /* 0x0047933F: lea edx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x00479346: push 0 */
    PUSH32(esp, edx); /* 0x00479348: push edx */
    eax = esp + 0x98; /* 0x00479349: lea eax, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479350: push esi */
    PUSH32(esp, eax); /* 0x00479351: push eax */
    RECOMP_CALL(sub_00409EB0); /* 0x00479352: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479357: add esp, 0x20 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = eax; /* 0x0047935A: mov dword ptr [esp + 0x20], eax */

L_0047935E:
    eax = MEM32(esp + 0x10); /* 0x0047935E: mov eax, dword ptr [esp + 0x10] */
    /* cmp eax, ebp */ /* 0x00479362: cmp eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ebp);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00479378; /* 0x00479364: je 0x479378 */

L_00479366:
    /* test eax, eax */ /* 0x00479366: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_00479372; /* 0x00479368: jge 0x479372 */

L_0047936A:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(eax);
    _cf = (eax) != 0;
    eax = (uint32_t)(-(int32_t)eax); /* 0x0047936A: neg eax */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = eax; /* 0x0047936C: mov dword ptr [esp + 0x10], eax */
    goto L_00479378; /* 0x00479370: jmp 0x479378 */

L_00479372:
    MEM32(ebx + 0x5AD4A4) = eax; /* 0x00479372: mov dword ptr [ebx + 0x5ad4a4], eax */

L_00479378:
    ecx = esp + 0x80; /* 0x00479378: lea ecx, [esp + 0x80] */
    edx = esp + 0x108; /* 0x0047937F: lea edx, [esp + 0x108] */
    PUSH32(esp, ecx); /* 0x00479386: push ecx */
    PUSH32(esp, edx); /* 0x00479387: push edx */
    RECOMP_CALL(sub_004096B0); /* 0x00479388: call 0x4096b0 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esi + 0x4); /* 0x0047938D: mov eax, dword ptr [esi + 4] */
    edi = MEM32(esi + 0x24); /* 0x00479390: mov edi, dword ptr [esi + 0x24] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00479393: add esp, 8 */
    _flag_k = FK_ADD;
    ebx = MEM32(eax + 0x8); /* 0x00479396: mov ebx, dword ptr [eax + 8] */
    SET_LO8(eax, MEM8(0x4A63A4)); /* 0x00479399: mov al, byte ptr [0x4a63a4] */
    /* test LO8(eax), LO8(eax) */ /* 0x0047939E: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047948C; /* 0x004793A0: je 0x47948c */

L_004793A6:
    ecx = MEM32(0x5AE400); /* 0x004793A6: mov ecx, dword ptr [0x5ae400] */
    edx = MEM32(0x5AE3FC); /* 0x004793AC: mov edx, dword ptr [0x5ae3fc] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004793B2: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x50) = ecx; /* 0x004793B4: mov dword ptr [esp + 0x50], ecx */
    MEM32(esp + 0x54) = eax; /* 0x004793B8: mov dword ptr [esp + 0x54], eax */
    PUSH32(esp, esi); /* 0x004793BC: push esi */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793BD: fild qword ptr [esp + 0x54] */
    MEM32(esp + 0x54) = edx; /* 0x004793C1: mov dword ptr [esp + 0x54], edx */
    MEM32(esp + 0x58) = eax; /* 0x004793C5: mov dword ptr [esp + 0x58], eax */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793C9: fild qword ptr [esp + 0x54] */
    fp_xch(1); /* 0x004793CD: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA6C), 1); /* 0x004793CF: fmul dword ptr [0x49fa6c] */
    fp_xch(1); /* 0x004793D5: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA70), 1); /* 0x004793D7: fmul dword ptr [0x49fa70] */
    fp_xch(1); /* 0x004793DD: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x1C) = _v; } /* 0x004793DF: fstp dword ptr [esp + 0x1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x50) = _v; } /* 0x004793E3: fstp dword ptr [esp + 0x50] */
    RECOMP_CALL(sub_0045CD40); /* 0x004793E7: call 0x45cd40 */
    RECOMP_FLAGS_IN();
    fp_push((double)(int32_t)MEM32(esp + 0x64)); /* 0x004793EC: fild dword ptr [esp + 0x64] */
    fp_push((double)(int32_t)MEM32(esp + 0x6C)); /* 0x004793F0: fild dword ptr [esp + 0x6c] */
    SET_LO8(eax, MEM8(esp + 0xB0)); /* 0x004793F4: mov al, byte ptr [esp + 0xb0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004793FB: add esp, 4 */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x63u */ /* 0x004793FE: cmp al, 0x63 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x63u) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479400: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x00479406: fxch st(1) */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479408: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x0047940E: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x3C) = _v; } /* 0x00479410: fstp dword ptr [esp + 0x3c] */
    ecx = MEM32(esp + 0x3C); /* 0x00479414: mov ecx, dword ptr [esp + 0x3c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x28) = _v; } /* 0x00479418: fstp dword ptr [esp + 0x28] */
    eax = MEM32(esp + 0x28); /* 0x0047941C: mov eax, dword ptr [esp + 0x28] */
    PUSH32(esp, eax); /* 0x00479420: push eax */
    PUSH32(esp, ecx); /* 0x00479421: push ecx */
    if (CMP_NE(_flag_a, _flag_b)) goto L_00479456; /* 0x00479422: jne 0x479456 */

L_00479424:
    edx = esp + 0x48; /* 0x00479424: lea edx, [esp + 0x48] */
    PUSH32(esp, 0x3F000000u); /* 0x00479428: push 0x3f000000 */
    PUSH32(esp, edx); /* 0x0047942D: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x0047942E: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x00479433: call 0x423490 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(esp + 0x94)); /* 0x00479438: fld dword ptr [esp + 0x94] */
    _st[0] *= (double)*(float*)ADDR(0x49FA64); /* 0x0047943F: fmul dword ptr [0x49fa64] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479445: add esp, 0x14 */
    _flag_k = FK_ADD;
    _st[0] = (double)*(float*)ADDR(esp + 0x40) - _st[0]; /* 0x00479448: fsubr dword ptr [esp + 0x40] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x18); /* 0x0047944C: fmul dword ptr [esp + 0x18] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x40) = _v; } /* 0x00479450: fstp dword ptr [esp + 0x40] */
    goto L_00479476; /* 0x00479454: jmp 0x479476 */

L_00479456:
    fp_push((double)(int32_t)MEM32(esp + 0x60)); /* 0x00479456: fild dword ptr [esp + 0x60] */
    PUSH32(esp, ecx); /* 0x0047945A: push ecx */
    edx = esp + 0x4C; /* 0x0047945B: lea edx, [esp + 0x4c] */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x0047945F: fmul dword ptr [0x49fa74] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x00479465: fstp dword ptr [esp] */
    PUSH32(esp, edx); /* 0x00479468: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x00479469: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x0047946E: call 0x423490 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479473: add esp, 0x14 */
    _flag_k = FK_ADD;

L_00479476:
    eax = MEM32(esp + 0x18); /* 0x00479476: mov eax, dword ptr [esp + 0x18] */
    ecx = MEM32(esp + 0x4C); /* 0x0047947A: mov ecx, dword ptr [esp + 0x4c] */
    MEM32(edi) = 4; /* 0x0047947E: mov dword ptr [edi], 4 */
    MEM32(edi + 0x34) = eax; /* 0x00479484: mov dword ptr [edi + 0x34], eax */
    MEM32(edi + 0x54) = ecx; /* 0x00479487: mov dword ptr [edi + 0x54], ecx */
    goto L_004794AD; /* 0x0047948A: jmp 0x4794ad */

L_0047948C:
    PUSH32(esp, esi); /* 0x0047948C: push esi */
    RECOMP_CALL(sub_0045CD80); /* 0x0047948D: call 0x45cd80 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x50); /* 0x00479492: mov edx, dword ptr [esp + 0x50] */
    eax = MEM32(esp + 0x60); /* 0x00479496: mov eax, dword ptr [esp + 0x60] */
    ecx = MEM32(esp + 0x54); /* 0x0047949A: mov ecx, dword ptr [esp + 0x54] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0047949E: add esp, 4 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x40) = edx; /* 0x004794A1: mov dword ptr [esp + 0x40], edx */
    MEM32(esp + 0x44) = eax; /* 0x004794A5: mov dword ptr [esp + 0x44], eax */
    MEM32(esp + 0x48) = ecx; /* 0x004794A9: mov dword ptr [esp + 0x48], ecx */

L_004794AD:
    edx = esp + 0x40; /* 0x004794AD: lea edx, [esp + 0x40] */
    PUSH32(esp, edx); /* 0x004794B1: push edx */
    PUSH32(esp, edi); /* 0x004794B2: push edi */
    RECOMP_CALL(sub_004475D0); /* 0x004794B3: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x004794B8: add esp, 8 */
    _flag_k = FK_ADD;
    /* test ebx, ebx */ /* 0x004794BB: test ebx, ebx */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ebx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_004794D7; /* 0x004794BD: je 0x4794d7 */

L_004794BF:
    PUSH32(esp, ebx); /* 0x004794BF: push ebx */
    RECOMP_CALL(sub_004457C0); /* 0x004794C0: call 0x4457c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794C5: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x40; /* 0x004794C8: lea ecx, [esp + 0x40] */
    PUSH32(esp, ecx); /* 0x004794CC: push ecx */
    PUSH32(esp, esi); /* 0x004794CD: push esi */
    PUSH32(esp, eax); /* 0x004794CE: push eax */
    RECOMP_CALL(sub_00433D90); /* 0x004794CF: call 0x433d90 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004794D4: add esp, 0xc */
    _flag_k = FK_ADD;

L_004794D7:
    PUSH32(esp, esi); /* 0x004794D7: push esi */
    RECOMP_CALL(sub_0045D3C0); /* 0x004794D8: call 0x45d3c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794DD: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, esi); /* 0x004794E0: push esi */
    RECOMP_CALL(sub_00410560); /* 0x004794E1: call 0x410560 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x14); /* 0x004794E6: mov edx, dword ptr [esp + 0x14] */
    ebp = MEM32(esp + 0x28); /* 0x004794EA: mov ebp, dword ptr [esp + 0x28] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794EE: add esp, 4 */
    _flag_k = FK_ADD;
    goto L_0047963C; /* 0x004794F1: jmp 0x47963c */

L_004794F6:
    eax = ebp; /* 0x004794F6: mov eax, ebp */
    ecx = MEM32(0x5AE30C); /* 0x004794F8: mov ecx, dword ptr [0x5ae30c] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x004794FE: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    ebx = eax + eax * 4; /* 0x00479503: lea ebx, [eax + eax*4] */
    if (2u) _cf = (((ebx) >> 30) & 1u); /* 0x00479506: shl ebx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ebx << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ebx = ebx << 2u; /* 0x00479506: shl ebx, 2 */
    edi = MEM32(ebx + 0x5AD4A8); /* 0x00479509: mov edi, dword ptr [ebx + 0x5ad4a8] */
    SET_LO8(eax, MEM8(ebx + 0x5AD4A0)); /* 0x0047950F: mov al, byte ptr [ebx + 0x5ad4a0] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - edi; /* 0x00479515: sub ecx, edi */
    _flag_k = FK_CMP;
    MEM8(esp + 0x1C) = (uint8_t)(LO8(eax)); /* 0x00479517: mov byte ptr [esp + 0x1c], al */
    /* cmp ecx, edx */ /* 0x0047951B: cmp ecx, edx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_B(_flag_a, _flag_b)) goto L_004795D6; /* 0x0047951D: jb 0x4795d6 */

L_00479523:
    edi = MEM32(ebx + 0x5AD4A4); /* 0x00479523: mov edi, dword ptr [ebx + 0x5ad4a4] */
    edx = edi; /* 0x00479529: mov edx, edi */
    MEM32(esp + 0x18) = edi; /* 0x0047952B: mov dword ptr [esp + 0x18], edi */
    /* test edi, edi */ /* 0x0047952F: test edi, edi */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(edi);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x10) = edx; /* 0x00479531: mov dword ptr [esp + 0x10], edx */
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004796BF; /* 0x00479535: jne 0x4796bf */

L_0047953B:
    edi = esp + 0x108; /* 0x0047953B: lea edi, [esp + 0x108] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x00479542: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00479545: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479547: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479549: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x0047954B: dec ecx */
    _flag_k = FK_DEC;
    /* cmp MEM16(esp + 0x14), LO16(ecx) */ /* 0x0047954C: cmp word ptr [esp + 0x14], cx */
    _flag_a = (uint32_t)(MEM16(esp + 0x14)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    if (CMP_GE(_flag_a, _flag_b)) goto L_004795A3; /* 0x00479551: jge 0x4795a3 */

L_00479553:
    /* test edx, edx */ /* 0x00479553: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004795A3; /* 0x00479555: jne 0x4795a3 */

L_00479557:
    edx = esp + 0x10; /* 0x00479557: lea edx, [esp + 0x10] */
    eax = esp + 0x14; /* 0x0047955B: lea eax, [esp + 0x14] */
    PUSH32(esp, edx); /* 0x0047955F: push edx */
    ecx = esp + 0x20; /* 0x00479560: lea ecx, [esp + 0x20] */
    PUSH32(esp, eax); /* 0x00479564: push eax */
    PUSH32(esp, ecx); /* 0x00479565: push ecx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x00479566: push -1 */
    edx = esp + 0x118; /* 0x00479568: lea edx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x0047956F: push 0 */
    PUSH32(esp, edx); /* 0x00479571: push edx */
    eax = esp + 0x98; /* 0x00479572: lea eax, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479579: push esi */
    PUSH32(esp, eax); /* 0x0047957A: push eax */
    RECOMP_CALL(sub_00409EB0); /* 0x0047957B: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    MEM32(esp + 0x40) = eax; /* 0x00479580: mov dword ptr [esp + 0x40], eax */
    edi = esp + 0x128; /* 0x00479584: lea edi, [esp + 0x128] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047958B: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047958E: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479590: add esp, 0x20 */
    _flag_k = FK_ADD;
    edx = MEM32(esp + 0x10); /* 0x00479593: mov edx, dword ptr [esp + 0x10] */
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479597: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479599: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x0047959B: dec ecx */
    _flag_k = FK_DEC;
    /* cmp MEM16(esp + 0x14), LO16(ecx) */ /* 0x0047959C: cmp word ptr [esp + 0x14], cx */
    _flag_a = (uint32_t)(MEM16(esp + 0x14)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    if (CMP_L(_flag_a, _flag_b)) goto L_00479553; /* 0x004795A1: jl 0x479553 */

L_004795A3:
    edi = MEM32(esp + 0x18); /* 0x004795A3: mov edi, dword ptr [esp + 0x18] */

L_004795A7:
    eax = MEM32(0x5AE30C); /* 0x004795A7: mov eax, dword ptr [0x5ae30c] */
    /* cmp edx, edi */ /* 0x004795AC: cmp edx, edi */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795AE: mov dword ptr [ebx + 0x5ad4a8], eax */
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004795CE; /* 0x004795B4: je 0x4795ce */

L_004795B6:
    /* test edx, edx */ /* 0x004795B6: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_004795C8; /* 0x004795B8: jge 0x4795c8 */

L_004795BA:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(edx);
    _cf = (edx) != 0;
    edx = (uint32_t)(-(int32_t)edx); /* 0x004795BA: neg edx */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = edx; /* 0x004795BC: mov dword ptr [esp + 0x10], edx */
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795C0: mov dword ptr [ebx + 0x5ad4a8], eax */
    goto L_0047963C; /* 0x004795C6: jmp 0x47963c */

L_004795C8:
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x004795C8: mov dword ptr [ebx + 0x5ad4a4], edx */

L_004795CE:
    MEM32(ebx + 0x5AD4A8) = eax; /* 0x004795CE: mov dword ptr [ebx + 0x5ad4a8], eax */
    goto L_0047963C; /* 0x004795D4: jmp 0x47963c */

L_004795D6:
    eax = MEM32(esp + 0x20); /* 0x004795D6: mov eax, dword ptr [esp + 0x20] */
    /* test eax, eax */ /* 0x004795DA: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047963C; /* 0x004795DC: je 0x47963c */

L_004795DE:
    edi = MEM32(ebx + 0x5AD4A4); /* 0x004795DE: mov edi, dword ptr [ebx + 0x5ad4a4] */
    eax = esp + 0x18; /* 0x004795E4: lea eax, [esp + 0x18] */
    ecx = esp + 0x14; /* 0x004795E8: lea ecx, [esp + 0x14] */
    PUSH32(esp, eax); /* 0x004795EC: push eax */
    edx = esp + 0x20; /* 0x004795ED: lea edx, [esp + 0x20] */
    PUSH32(esp, ecx); /* 0x004795F1: push ecx */
    PUSH32(esp, edx); /* 0x004795F2: push edx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004795F3: push -1 */
    eax = esp + 0x118; /* 0x004795F5: lea eax, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004795FC: push 0 */
    PUSH32(esp, eax); /* 0x004795FE: push eax */
    ecx = esp + 0x98; /* 0x004795FF: lea ecx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479606: push esi */
    PUSH32(esp, ecx); /* 0x00479607: push ecx */
    MEM32(esp + 0x38) = edi; /* 0x00479608: mov dword ptr [esp + 0x38], edi */
    RECOMP_CALL(sub_00409EB0); /* 0x0047960C: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x38); /* 0x00479611: mov edx, dword ptr [esp + 0x38] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479615: add esp, 0x20 */
    _flag_k = FK_ADD;
    /* cmp edx, edi */ /* 0x00479618: cmp edx, edi */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(esp + 0x20) = eax; /* 0x0047961A: mov dword ptr [esp + 0x20], eax */
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00479638; /* 0x0047961E: je 0x479638 */

L_00479620:
    /* test edx, edx */ /* 0x00479620: test edx, edx */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(edx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_0047962C; /* 0x00479622: jge 0x47962c */

L_00479624:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(edx);
    _cf = (edx) != 0;
    edx = (uint32_t)(-(int32_t)edx); /* 0x00479624: neg edx */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = edx; /* 0x00479626: mov dword ptr [esp + 0x10], edx */
    goto L_0047963C; /* 0x0047962A: jmp 0x47963c */

L_0047962C:
    MEM32(ebx + 0x5AD4A4) = edx; /* 0x0047962C: mov dword ptr [ebx + 0x5ad4a4], edx */
    MEM32(esp + 0x10) = edx; /* 0x00479632: mov dword ptr [esp + 0x10], edx */
    goto L_0047963C; /* 0x00479636: jmp 0x47963c */

L_00479638:
    edx = MEM32(esp + 0x10); /* 0x00479638: mov edx, dword ptr [esp + 0x10] */

L_0047963C:
    ecx = MEM32(esp + 0x1C); /* 0x0047963C: mov ecx, dword ptr [esp + 0x1c] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(0xFFu);
    ebp = ebp & 0xFFu; /* 0x00479640: and ebp, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = ebp; /* 0x00479646: mov eax, ebp */
    edi = MEM32(esp + 0x20); /* 0x00479648: mov edi, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(0xFFu);
    ecx = ecx & 0xFFu; /* 0x0047964C: and ecx, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x2C) = edx; /* 0x00479652: mov dword ptr [esp + 0x2c], edx */
    eax = eax + eax * 4; /* 0x00479656: lea eax, [eax + eax*4] */
    esi = 6; /* 0x00479659: mov esi, 6 */
    if (2u) _cf = (((eax) >> 30) & 1u); /* 0x0047965E: shl eax, 2 */
    if (2u) { _flag_a = recomp_flags_pack((eax << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 2u; /* 0x0047965E: shl eax, 2 */
    edx = esp + 0x2C; /* 0x00479661: lea edx, [esp + 0x2c] */
    MEM32(esp + 0x38) = esi; /* 0x00479665: mov dword ptr [esp + 0x38], esi */
    MEM32(eax + 0x5AD4A0) = ecx; /* 0x00479669: mov dword ptr [eax + 0x5ad4a0], ecx */
    SET_LO16(ecx, MEM16(esp + 0x14)); /* 0x0047966F: mov cx, word ptr [esp + 0x14] */
    MEM32(eax + 0x5AD4AC) = edi; /* 0x00479674: mov dword ptr [eax + 0x5ad4ac], edi */
    MEM16(eax + 0x5AD4B0) = (uint16_t)(LO16(ecx)); /* 0x0047967A: mov word ptr [eax + 0x5ad4b0], cx */
    eax = MEM32(esp + 0x364); /* 0x00479681: mov eax, dword ptr [esp + 0x364] */
    PUSH32(esp, edx); /* 0x00479688: push edx */
    ecx = MEM32(eax + 0x4); /* 0x00479689: mov ecx, dword ptr [eax + 4] */
    edx = MEM32(ecx + 0xC); /* 0x0047968C: mov edx, dword ptr [ecx + 0xc] */
    ecx = MEM32(esp + 0x68); /* 0x0047968F: mov ecx, dword ptr [esp + 0x68] */
    eax = MEM32(edx); /* 0x00479693: mov eax, dword ptr [edx] */
    PUSH32(esp, eax); /* 0x00479695: push eax */
    PUSH32(esp, 0); /* 0x00479696: push 0 */
    PUSH32(esp, ecx); /* 0x00479698: push ecx */
    RECOMP_CALL(sub_00485190); /* 0x00479699: call 0x485190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x37C); /* 0x0047969E: mov eax, dword ptr [esp + 0x37c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004796A5: add esp, 0x10 */
    _flag_k = FK_ADD;
    MEM32(eax) = edi; /* 0x004796A8: mov dword ptr [eax], edi */
    MEM32(eax + 0xC) = esi; /* 0x004796AA: mov dword ptr [eax + 0xc], esi */
    eax = MEM32(esp + 0x368); /* 0x004796AD: mov eax, dword ptr [esp + 0x368] */
    edi = POP32_VAL(esp); /* 0x004796B4: pop edi */
    esi = POP32_VAL(esp); /* 0x004796B5: pop esi */
    ebp = POP32_VAL(esp); /* 0x004796B6: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004796B7: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x350u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x350u; /* 0x004796B8: add esp, 0x350 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004796BE: ret  */

L_004796BF:
    ecx = esp + 0x10; /* 0x004796BF: lea ecx, [esp + 0x10] */
    edx = esp + 0x14; /* 0x004796C3: lea edx, [esp + 0x14] */
    PUSH32(esp, ecx); /* 0x004796C7: push ecx */
    eax = esp + 0x20; /* 0x004796C8: lea eax, [esp + 0x20] */
    PUSH32(esp, edx); /* 0x004796CC: push edx */
    PUSH32(esp, eax); /* 0x004796CD: push eax */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004796CE: push -1 */
    ecx = esp + 0x118; /* 0x004796D0: lea ecx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004796D7: push 0 */
    PUSH32(esp, ecx); /* 0x004796D9: push ecx */
    edx = esp + 0x98; /* 0x004796DA: lea edx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x004796E1: push esi */
    PUSH32(esp, edx); /* 0x004796E2: push edx */
    RECOMP_CALL(sub_00409EB0); /* 0x004796E3: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x30); /* 0x004796E8: mov edx, dword ptr [esp + 0x30] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x004796EC: add esp, 0x20 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = eax; /* 0x004796EF: mov dword ptr [esp + 0x20], eax */
    goto L_004795A7; /* 0x004796F3: jmp 0x4795a7 */

}

void sub_004792A7(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x004792A7u);

L_004792A7:
    ecx = MEM32(esp + 0x364); /* 0x004792A7: mov ecx, dword ptr [esp + 0x364] */
    MEM32(esp + 0x2C) = eax; /* 0x004792AE: mov dword ptr [esp + 0x2c], eax */
    eax = esp + 0x2C; /* 0x004792B2: lea eax, [esp + 0x2c] */
    MEM32(esp + 0x38) = 0xBu; /* 0x004792B6: mov dword ptr [esp + 0x38], 0xb */
    edx = MEM32(ecx + 0x4); /* 0x004792BE: mov edx, dword ptr [ecx + 4] */
    PUSH32(esp, eax); /* 0x004792C1: push eax */
    eax = MEM32(edx + 0xC); /* 0x004792C2: mov eax, dword ptr [edx + 0xc] */
    edx = MEM32(esp + 0x40); /* 0x004792C5: mov edx, dword ptr [esp + 0x40] */
    ecx = MEM32(eax); /* 0x004792C9: mov ecx, dword ptr [eax] */
    PUSH32(esp, ecx); /* 0x004792CB: push ecx */
    PUSH32(esp, 0); /* 0x004792CC: push 0 */
    PUSH32(esp, edx); /* 0x004792CE: push edx */
    RECOMP_CALL(sub_00485190); /* 0x004792CF: call 0x485190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x20); /* 0x004792D4: mov eax, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004792D8: add esp, 0x10 */
    _flag_k = FK_ADD;
    /* test eax, eax */ /* 0x004792DB: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_0047932E; /* 0x004792DD: jne 0x47932e */

L_004792DF:
    eax = esp + 0x10; /* 0x004792DF: lea eax, [esp + 0x10] */
    ecx = esp + 0x14; /* 0x004792E3: lea ecx, [esp + 0x14] */
    PUSH32(esp, eax); /* 0x004792E7: push eax */
    edx = esp + 0x20; /* 0x004792E8: lea edx, [esp + 0x20] */
    PUSH32(esp, ecx); /* 0x004792EC: push ecx */
    PUSH32(esp, edx); /* 0x004792ED: push edx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004792EE: push -1 */
    eax = esp + 0x118; /* 0x004792F0: lea eax, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x004792F7: push 0 */
    PUSH32(esp, eax); /* 0x004792F9: push eax */
    ecx = esp + 0x98; /* 0x004792FA: lea ecx, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479301: push esi */
    PUSH32(esp, ecx); /* 0x00479302: push ecx */
    MEM32(esp + 0x34) = 0xFFFFFFFFu; /* 0x00479303: mov dword ptr [esp + 0x34], 0xffffffff */
    RECOMP_CALL(sub_00409EB0); /* 0x0047930B: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    MEM32(esp + 0x40) = eax; /* 0x00479310: mov dword ptr [esp + 0x40], eax */
    edi = esp + 0x128; /* 0x00479314: lea edi, [esp + 0x128] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0047931B: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0047931E: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479320: add esp, 0x20 */
    _flag_k = FK_ADD;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00479323: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00479325: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x00479327: dec ecx */
    _flag_k = FK_DEC;
    MEM32(esp + 0x14) = ecx; /* 0x00479328: mov dword ptr [esp + 0x14], ecx */
    goto L_0047935E; /* 0x0047932C: jmp 0x47935e */

L_0047932E:
    edx = esp + 0x10; /* 0x0047932E: lea edx, [esp + 0x10] */
    eax = esp + 0x14; /* 0x00479332: lea eax, [esp + 0x14] */
    PUSH32(esp, edx); /* 0x00479336: push edx */
    ecx = esp + 0x20; /* 0x00479337: lea ecx, [esp + 0x20] */
    PUSH32(esp, eax); /* 0x0047933B: push eax */
    PUSH32(esp, ecx); /* 0x0047933C: push ecx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x0047933D: push -1 */
    edx = esp + 0x118; /* 0x0047933F: lea edx, [esp + 0x118] */
    PUSH32(esp, 0); /* 0x00479346: push 0 */
    PUSH32(esp, edx); /* 0x00479348: push edx */
    eax = esp + 0x98; /* 0x00479349: lea eax, [esp + 0x98] */
    PUSH32(esp, esi); /* 0x00479350: push esi */
    PUSH32(esp, eax); /* 0x00479351: push eax */
    RECOMP_CALL(sub_00409EB0); /* 0x00479352: call 0x409eb0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00479357: add esp, 0x20 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x20) = eax; /* 0x0047935A: mov dword ptr [esp + 0x20], eax */

L_0047935E:
    eax = MEM32(esp + 0x10); /* 0x0047935E: mov eax, dword ptr [esp + 0x10] */
    /* cmp eax, ebp */ /* 0x00479362: cmp eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ebp);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00479378; /* 0x00479364: je 0x479378 */

L_00479366:
    /* test eax, eax */ /* 0x00479366: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_00479372; /* 0x00479368: jge 0x479372 */

L_0047936A:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(eax);
    _cf = (eax) != 0;
    eax = (uint32_t)(-(int32_t)eax); /* 0x0047936A: neg eax */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = eax; /* 0x0047936C: mov dword ptr [esp + 0x10], eax */
    goto L_00479378; /* 0x00479370: jmp 0x479378 */

L_00479372:
    MEM32(ebx + 0x5AD4A4) = eax; /* 0x00479372: mov dword ptr [ebx + 0x5ad4a4], eax */

L_00479378:
    ecx = esp + 0x80; /* 0x00479378: lea ecx, [esp + 0x80] */
    edx = esp + 0x108; /* 0x0047937F: lea edx, [esp + 0x108] */
    PUSH32(esp, ecx); /* 0x00479386: push ecx */
    PUSH32(esp, edx); /* 0x00479387: push edx */
    RECOMP_CALL(sub_004096B0); /* 0x00479388: call 0x4096b0 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esi + 0x4); /* 0x0047938D: mov eax, dword ptr [esi + 4] */
    edi = MEM32(esi + 0x24); /* 0x00479390: mov edi, dword ptr [esi + 0x24] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00479393: add esp, 8 */
    _flag_k = FK_ADD;
    ebx = MEM32(eax + 0x8); /* 0x00479396: mov ebx, dword ptr [eax + 8] */
    SET_LO8(eax, MEM8(0x4A63A4)); /* 0x00479399: mov al, byte ptr [0x4a63a4] */
    /* test LO8(eax), LO8(eax) */ /* 0x0047939E: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047948C; /* 0x004793A0: je 0x47948c */

L_004793A6:
    ecx = MEM32(0x5AE400); /* 0x004793A6: mov ecx, dword ptr [0x5ae400] */
    edx = MEM32(0x5AE3FC); /* 0x004793AC: mov edx, dword ptr [0x5ae3fc] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004793B2: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x50) = ecx; /* 0x004793B4: mov dword ptr [esp + 0x50], ecx */
    MEM32(esp + 0x54) = eax; /* 0x004793B8: mov dword ptr [esp + 0x54], eax */
    PUSH32(esp, esi); /* 0x004793BC: push esi */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793BD: fild qword ptr [esp + 0x54] */
    MEM32(esp + 0x54) = edx; /* 0x004793C1: mov dword ptr [esp + 0x54], edx */
    MEM32(esp + 0x58) = eax; /* 0x004793C5: mov dword ptr [esp + 0x58], eax */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793C9: fild qword ptr [esp + 0x54] */
    fp_xch(1); /* 0x004793CD: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA6C), 1); /* 0x004793CF: fmul dword ptr [0x49fa6c] */
    fp_xch(1); /* 0x004793D5: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA70), 1); /* 0x004793D7: fmul dword ptr [0x49fa70] */
    fp_xch(1); /* 0x004793DD: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x1C) = _v; } /* 0x004793DF: fstp dword ptr [esp + 0x1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x50) = _v; } /* 0x004793E3: fstp dword ptr [esp + 0x50] */
    RECOMP_CALL(sub_0045CD40); /* 0x004793E7: call 0x45cd40 */
    RECOMP_FLAGS_IN();
    fp_push((double)(int32_t)MEM32(esp + 0x64)); /* 0x004793EC: fild dword ptr [esp + 0x64] */
    fp_push((double)(int32_t)MEM32(esp + 0x6C)); /* 0x004793F0: fild dword ptr [esp + 0x6c] */
    SET_LO8(eax, MEM8(esp + 0xB0)); /* 0x004793F4: mov al, byte ptr [esp + 0xb0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004793FB: add esp, 4 */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x63u */ /* 0x004793FE: cmp al, 0x63 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x63u) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479400: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x00479406: fxch st(1) */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479408: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x0047940E: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x3C) = _v; } /* 0x00479410: fstp dword ptr [esp + 0x3c] */
    ecx = MEM32(esp + 0x3C); /* 0x00479414: mov ecx, dword ptr [esp + 0x3c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x28) = _v; } /* 0x00479418: fstp dword ptr [esp + 0x28] */
    eax = MEM32(esp + 0x28); /* 0x0047941C: mov eax, dword ptr [esp + 0x28] */
    PUSH32(esp, eax); /* 0x00479420: push eax */
    PUSH32(esp, ecx); /* 0x00479421: push ecx */
    if (CMP_NE(_flag_a, _flag_b)) goto L_00479456; /* 0x00479422: jne 0x479456 */

L_00479424:
    edx = esp + 0x48; /* 0x00479424: lea edx, [esp + 0x48] */
    PUSH32(esp, 0x3F000000u); /* 0x00479428: push 0x3f000000 */
    PUSH32(esp, edx); /* 0x0047942D: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x0047942E: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x00479433: call 0x423490 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(esp + 0x94)); /* 0x00479438: fld dword ptr [esp + 0x94] */
    _st[0] *= (double)*(float*)ADDR(0x49FA64); /* 0x0047943F: fmul dword ptr [0x49fa64] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479445: add esp, 0x14 */
    _flag_k = FK_ADD;
    _st[0] = (double)*(float*)ADDR(esp + 0x40) - _st[0]; /* 0x00479448: fsubr dword ptr [esp + 0x40] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x18); /* 0x0047944C: fmul dword ptr [esp + 0x18] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x40) = _v; } /* 0x00479450: fstp dword ptr [esp + 0x40] */
    goto L_00479476; /* 0x00479454: jmp 0x479476 */

L_00479456:
    fp_push((double)(int32_t)MEM32(esp + 0x60)); /* 0x00479456: fild dword ptr [esp + 0x60] */
    PUSH32(esp, ecx); /* 0x0047945A: push ecx */
    edx = esp + 0x4C; /* 0x0047945B: lea edx, [esp + 0x4c] */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x0047945F: fmul dword ptr [0x49fa74] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x00479465: fstp dword ptr [esp] */
    PUSH32(esp, edx); /* 0x00479468: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x00479469: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x0047946E: call 0x423490 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479473: add esp, 0x14 */
    _flag_k = FK_ADD;

L_00479476:
    eax = MEM32(esp + 0x18); /* 0x00479476: mov eax, dword ptr [esp + 0x18] */
    ecx = MEM32(esp + 0x4C); /* 0x0047947A: mov ecx, dword ptr [esp + 0x4c] */
    MEM32(edi) = 4; /* 0x0047947E: mov dword ptr [edi], 4 */
    MEM32(edi + 0x34) = eax; /* 0x00479484: mov dword ptr [edi + 0x34], eax */
    MEM32(edi + 0x54) = ecx; /* 0x00479487: mov dword ptr [edi + 0x54], ecx */
    goto L_004794AD; /* 0x0047948A: jmp 0x4794ad */

L_0047948C:
    PUSH32(esp, esi); /* 0x0047948C: push esi */
    RECOMP_CALL(sub_0045CD80); /* 0x0047948D: call 0x45cd80 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x50); /* 0x00479492: mov edx, dword ptr [esp + 0x50] */
    eax = MEM32(esp + 0x60); /* 0x00479496: mov eax, dword ptr [esp + 0x60] */
    ecx = MEM32(esp + 0x54); /* 0x0047949A: mov ecx, dword ptr [esp + 0x54] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0047949E: add esp, 4 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x40) = edx; /* 0x004794A1: mov dword ptr [esp + 0x40], edx */
    MEM32(esp + 0x44) = eax; /* 0x004794A5: mov dword ptr [esp + 0x44], eax */
    MEM32(esp + 0x48) = ecx; /* 0x004794A9: mov dword ptr [esp + 0x48], ecx */

L_004794AD:
    edx = esp + 0x40; /* 0x004794AD: lea edx, [esp + 0x40] */
    PUSH32(esp, edx); /* 0x004794B1: push edx */
    PUSH32(esp, edi); /* 0x004794B2: push edi */
    RECOMP_CALL(sub_004475D0); /* 0x004794B3: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x004794B8: add esp, 8 */
    _flag_k = FK_ADD;
    /* test ebx, ebx */ /* 0x004794BB: test ebx, ebx */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ebx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_004794D7; /* 0x004794BD: je 0x4794d7 */

L_004794BF:
    PUSH32(esp, ebx); /* 0x004794BF: push ebx */
    RECOMP_CALL(sub_004457C0); /* 0x004794C0: call 0x4457c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794C5: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x40; /* 0x004794C8: lea ecx, [esp + 0x40] */
    PUSH32(esp, ecx); /* 0x004794CC: push ecx */
    PUSH32(esp, esi); /* 0x004794CD: push esi */
    PUSH32(esp, eax); /* 0x004794CE: push eax */
    RECOMP_CALL(sub_00433D90); /* 0x004794CF: call 0x433d90 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004794D4: add esp, 0xc */
    _flag_k = FK_ADD;

L_004794D7:
    PUSH32(esp, esi); /* 0x004794D7: push esi */
    RECOMP_CALL(sub_0045D3C0); /* 0x004794D8: call 0x45d3c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794DD: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, esi); /* 0x004794E0: push esi */
    RECOMP_CALL(sub_00410560); /* 0x004794E1: call 0x410560 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x14); /* 0x004794E6: mov edx, dword ptr [esp + 0x14] */
    ebp = MEM32(esp + 0x28); /* 0x004794EA: mov ebp, dword ptr [esp + 0x28] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794EE: add esp, 4 */
    _flag_k = FK_ADD;
    goto L_0047963C; /* 0x004794F1: jmp 0x47963c */

L_0047963C:
    ecx = MEM32(esp + 0x1C); /* 0x0047963C: mov ecx, dword ptr [esp + 0x1c] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(0xFFu);
    ebp = ebp & 0xFFu; /* 0x00479640: and ebp, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = ebp; /* 0x00479646: mov eax, ebp */
    edi = MEM32(esp + 0x20); /* 0x00479648: mov edi, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(0xFFu);
    ecx = ecx & 0xFFu; /* 0x0047964C: and ecx, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x2C) = edx; /* 0x00479652: mov dword ptr [esp + 0x2c], edx */
    eax = eax + eax * 4; /* 0x00479656: lea eax, [eax + eax*4] */
    esi = 6; /* 0x00479659: mov esi, 6 */
    if (2u) _cf = (((eax) >> 30) & 1u); /* 0x0047965E: shl eax, 2 */
    if (2u) { _flag_a = recomp_flags_pack((eax << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 2u; /* 0x0047965E: shl eax, 2 */
    edx = esp + 0x2C; /* 0x00479661: lea edx, [esp + 0x2c] */
    MEM32(esp + 0x38) = esi; /* 0x00479665: mov dword ptr [esp + 0x38], esi */
    MEM32(eax + 0x5AD4A0) = ecx; /* 0x00479669: mov dword ptr [eax + 0x5ad4a0], ecx */
    SET_LO16(ecx, MEM16(esp + 0x14)); /* 0x0047966F: mov cx, word ptr [esp + 0x14] */
    MEM32(eax + 0x5AD4AC) = edi; /* 0x00479674: mov dword ptr [eax + 0x5ad4ac], edi */
    MEM16(eax + 0x5AD4B0) = (uint16_t)(LO16(ecx)); /* 0x0047967A: mov word ptr [eax + 0x5ad4b0], cx */
    eax = MEM32(esp + 0x364); /* 0x00479681: mov eax, dword ptr [esp + 0x364] */
    PUSH32(esp, edx); /* 0x00479688: push edx */
    ecx = MEM32(eax + 0x4); /* 0x00479689: mov ecx, dword ptr [eax + 4] */
    edx = MEM32(ecx + 0xC); /* 0x0047968C: mov edx, dword ptr [ecx + 0xc] */
    ecx = MEM32(esp + 0x68); /* 0x0047968F: mov ecx, dword ptr [esp + 0x68] */
    eax = MEM32(edx); /* 0x00479693: mov eax, dword ptr [edx] */
    PUSH32(esp, eax); /* 0x00479695: push eax */
    PUSH32(esp, 0); /* 0x00479696: push 0 */
    PUSH32(esp, ecx); /* 0x00479698: push ecx */
    RECOMP_CALL(sub_00485190); /* 0x00479699: call 0x485190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x37C); /* 0x0047969E: mov eax, dword ptr [esp + 0x37c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004796A5: add esp, 0x10 */
    _flag_k = FK_ADD;
    MEM32(eax) = edi; /* 0x004796A8: mov dword ptr [eax], edi */
    MEM32(eax + 0xC) = esi; /* 0x004796AA: mov dword ptr [eax + 0xc], esi */
    eax = MEM32(esp + 0x368); /* 0x004796AD: mov eax, dword ptr [esp + 0x368] */
    edi = POP32_VAL(esp); /* 0x004796B4: pop edi */
    esi = POP32_VAL(esp); /* 0x004796B5: pop esi */
    ebp = POP32_VAL(esp); /* 0x004796B6: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004796B7: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x350u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x350u; /* 0x004796B8: add esp, 0x350 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004796BE: ret  */

}

void sub_0047935E(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x0047935Eu);

L_0047935E:
    eax = MEM32(esp + 0x10); /* 0x0047935E: mov eax, dword ptr [esp + 0x10] */
    /* cmp eax, ebp */ /* 0x00479362: cmp eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ebp);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00479378; /* 0x00479364: je 0x479378 */

L_00479366:
    /* test eax, eax */ /* 0x00479366: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NS(_flag_a, _flag_b)) goto L_00479372; /* 0x00479368: jge 0x479372 */

L_0047936A:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(eax);
    _cf = (eax) != 0;
    eax = (uint32_t)(-(int32_t)eax); /* 0x0047936A: neg eax */
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = eax; /* 0x0047936C: mov dword ptr [esp + 0x10], eax */
    goto L_00479378; /* 0x00479370: jmp 0x479378 */

L_00479372:
    MEM32(ebx + 0x5AD4A4) = eax; /* 0x00479372: mov dword ptr [ebx + 0x5ad4a4], eax */

L_00479378:
    ecx = esp + 0x80; /* 0x00479378: lea ecx, [esp + 0x80] */
    edx = esp + 0x108; /* 0x0047937F: lea edx, [esp + 0x108] */
    PUSH32(esp, ecx); /* 0x00479386: push ecx */
    PUSH32(esp, edx); /* 0x00479387: push edx */
    RECOMP_CALL(sub_004096B0); /* 0x00479388: call 0x4096b0 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esi + 0x4); /* 0x0047938D: mov eax, dword ptr [esi + 4] */
    edi = MEM32(esi + 0x24); /* 0x00479390: mov edi, dword ptr [esi + 0x24] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00479393: add esp, 8 */
    _flag_k = FK_ADD;
    ebx = MEM32(eax + 0x8); /* 0x00479396: mov ebx, dword ptr [eax + 8] */
    SET_LO8(eax, MEM8(0x4A63A4)); /* 0x00479399: mov al, byte ptr [0x4a63a4] */
    /* test LO8(eax), LO8(eax) */ /* 0x0047939E: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047948C; /* 0x004793A0: je 0x47948c */

L_004793A6:
    ecx = MEM32(0x5AE400); /* 0x004793A6: mov ecx, dword ptr [0x5ae400] */
    edx = MEM32(0x5AE3FC); /* 0x004793AC: mov edx, dword ptr [0x5ae3fc] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004793B2: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x50) = ecx; /* 0x004793B4: mov dword ptr [esp + 0x50], ecx */
    MEM32(esp + 0x54) = eax; /* 0x004793B8: mov dword ptr [esp + 0x54], eax */
    PUSH32(esp, esi); /* 0x004793BC: push esi */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793BD: fild qword ptr [esp + 0x54] */
    MEM32(esp + 0x54) = edx; /* 0x004793C1: mov dword ptr [esp + 0x54], edx */
    MEM32(esp + 0x58) = eax; /* 0x004793C5: mov dword ptr [esp + 0x58], eax */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793C9: fild qword ptr [esp + 0x54] */
    fp_xch(1); /* 0x004793CD: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA6C), 1); /* 0x004793CF: fmul dword ptr [0x49fa6c] */
    fp_xch(1); /* 0x004793D5: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA70), 1); /* 0x004793D7: fmul dword ptr [0x49fa70] */
    fp_xch(1); /* 0x004793DD: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x1C) = _v; } /* 0x004793DF: fstp dword ptr [esp + 0x1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x50) = _v; } /* 0x004793E3: fstp dword ptr [esp + 0x50] */
    RECOMP_CALL(sub_0045CD40); /* 0x004793E7: call 0x45cd40 */
    RECOMP_FLAGS_IN();
    fp_push((double)(int32_t)MEM32(esp + 0x64)); /* 0x004793EC: fild dword ptr [esp + 0x64] */
    fp_push((double)(int32_t)MEM32(esp + 0x6C)); /* 0x004793F0: fild dword ptr [esp + 0x6c] */
    SET_LO8(eax, MEM8(esp + 0xB0)); /* 0x004793F4: mov al, byte ptr [esp + 0xb0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004793FB: add esp, 4 */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x63u */ /* 0x004793FE: cmp al, 0x63 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x63u) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479400: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x00479406: fxch st(1) */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479408: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x0047940E: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x3C) = _v; } /* 0x00479410: fstp dword ptr [esp + 0x3c] */
    ecx = MEM32(esp + 0x3C); /* 0x00479414: mov ecx, dword ptr [esp + 0x3c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x28) = _v; } /* 0x00479418: fstp dword ptr [esp + 0x28] */
    eax = MEM32(esp + 0x28); /* 0x0047941C: mov eax, dword ptr [esp + 0x28] */
    PUSH32(esp, eax); /* 0x00479420: push eax */
    PUSH32(esp, ecx); /* 0x00479421: push ecx */
    if (CMP_NE(_flag_a, _flag_b)) goto L_00479456; /* 0x00479422: jne 0x479456 */

L_00479424:
    edx = esp + 0x48; /* 0x00479424: lea edx, [esp + 0x48] */
    PUSH32(esp, 0x3F000000u); /* 0x00479428: push 0x3f000000 */
    PUSH32(esp, edx); /* 0x0047942D: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x0047942E: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x00479433: call 0x423490 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(esp + 0x94)); /* 0x00479438: fld dword ptr [esp + 0x94] */
    _st[0] *= (double)*(float*)ADDR(0x49FA64); /* 0x0047943F: fmul dword ptr [0x49fa64] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479445: add esp, 0x14 */
    _flag_k = FK_ADD;
    _st[0] = (double)*(float*)ADDR(esp + 0x40) - _st[0]; /* 0x00479448: fsubr dword ptr [esp + 0x40] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x18); /* 0x0047944C: fmul dword ptr [esp + 0x18] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x40) = _v; } /* 0x00479450: fstp dword ptr [esp + 0x40] */
    goto L_00479476; /* 0x00479454: jmp 0x479476 */

L_00479456:
    fp_push((double)(int32_t)MEM32(esp + 0x60)); /* 0x00479456: fild dword ptr [esp + 0x60] */
    PUSH32(esp, ecx); /* 0x0047945A: push ecx */
    edx = esp + 0x4C; /* 0x0047945B: lea edx, [esp + 0x4c] */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x0047945F: fmul dword ptr [0x49fa74] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x00479465: fstp dword ptr [esp] */
    PUSH32(esp, edx); /* 0x00479468: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x00479469: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x0047946E: call 0x423490 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479473: add esp, 0x14 */
    _flag_k = FK_ADD;

L_00479476:
    eax = MEM32(esp + 0x18); /* 0x00479476: mov eax, dword ptr [esp + 0x18] */
    ecx = MEM32(esp + 0x4C); /* 0x0047947A: mov ecx, dword ptr [esp + 0x4c] */
    MEM32(edi) = 4; /* 0x0047947E: mov dword ptr [edi], 4 */
    MEM32(edi + 0x34) = eax; /* 0x00479484: mov dword ptr [edi + 0x34], eax */
    MEM32(edi + 0x54) = ecx; /* 0x00479487: mov dword ptr [edi + 0x54], ecx */
    goto L_004794AD; /* 0x0047948A: jmp 0x4794ad */

L_0047948C:
    PUSH32(esp, esi); /* 0x0047948C: push esi */
    RECOMP_CALL(sub_0045CD80); /* 0x0047948D: call 0x45cd80 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x50); /* 0x00479492: mov edx, dword ptr [esp + 0x50] */
    eax = MEM32(esp + 0x60); /* 0x00479496: mov eax, dword ptr [esp + 0x60] */
    ecx = MEM32(esp + 0x54); /* 0x0047949A: mov ecx, dword ptr [esp + 0x54] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0047949E: add esp, 4 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x40) = edx; /* 0x004794A1: mov dword ptr [esp + 0x40], edx */
    MEM32(esp + 0x44) = eax; /* 0x004794A5: mov dword ptr [esp + 0x44], eax */
    MEM32(esp + 0x48) = ecx; /* 0x004794A9: mov dword ptr [esp + 0x48], ecx */

L_004794AD:
    edx = esp + 0x40; /* 0x004794AD: lea edx, [esp + 0x40] */
    PUSH32(esp, edx); /* 0x004794B1: push edx */
    PUSH32(esp, edi); /* 0x004794B2: push edi */
    RECOMP_CALL(sub_004475D0); /* 0x004794B3: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x004794B8: add esp, 8 */
    _flag_k = FK_ADD;
    /* test ebx, ebx */ /* 0x004794BB: test ebx, ebx */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ebx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_004794D7; /* 0x004794BD: je 0x4794d7 */

L_004794BF:
    PUSH32(esp, ebx); /* 0x004794BF: push ebx */
    RECOMP_CALL(sub_004457C0); /* 0x004794C0: call 0x4457c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794C5: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x40; /* 0x004794C8: lea ecx, [esp + 0x40] */
    PUSH32(esp, ecx); /* 0x004794CC: push ecx */
    PUSH32(esp, esi); /* 0x004794CD: push esi */
    PUSH32(esp, eax); /* 0x004794CE: push eax */
    RECOMP_CALL(sub_00433D90); /* 0x004794CF: call 0x433d90 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004794D4: add esp, 0xc */
    _flag_k = FK_ADD;

L_004794D7:
    PUSH32(esp, esi); /* 0x004794D7: push esi */
    RECOMP_CALL(sub_0045D3C0); /* 0x004794D8: call 0x45d3c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794DD: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, esi); /* 0x004794E0: push esi */
    RECOMP_CALL(sub_00410560); /* 0x004794E1: call 0x410560 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x14); /* 0x004794E6: mov edx, dword ptr [esp + 0x14] */
    ebp = MEM32(esp + 0x28); /* 0x004794EA: mov ebp, dword ptr [esp + 0x28] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794EE: add esp, 4 */
    _flag_k = FK_ADD;
    goto L_0047963C; /* 0x004794F1: jmp 0x47963c */

L_0047963C:
    ecx = MEM32(esp + 0x1C); /* 0x0047963C: mov ecx, dword ptr [esp + 0x1c] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(0xFFu);
    ebp = ebp & 0xFFu; /* 0x00479640: and ebp, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = ebp; /* 0x00479646: mov eax, ebp */
    edi = MEM32(esp + 0x20); /* 0x00479648: mov edi, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(0xFFu);
    ecx = ecx & 0xFFu; /* 0x0047964C: and ecx, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x2C) = edx; /* 0x00479652: mov dword ptr [esp + 0x2c], edx */
    eax = eax + eax * 4; /* 0x00479656: lea eax, [eax + eax*4] */
    esi = 6; /* 0x00479659: mov esi, 6 */
    if (2u) _cf = (((eax) >> 30) & 1u); /* 0x0047965E: shl eax, 2 */
    if (2u) { _flag_a = recomp_flags_pack((eax << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 2u; /* 0x0047965E: shl eax, 2 */
    edx = esp + 0x2C; /* 0x00479661: lea edx, [esp + 0x2c] */
    MEM32(esp + 0x38) = esi; /* 0x00479665: mov dword ptr [esp + 0x38], esi */
    MEM32(eax + 0x5AD4A0) = ecx; /* 0x00479669: mov dword ptr [eax + 0x5ad4a0], ecx */
    SET_LO16(ecx, MEM16(esp + 0x14)); /* 0x0047966F: mov cx, word ptr [esp + 0x14] */
    MEM32(eax + 0x5AD4AC) = edi; /* 0x00479674: mov dword ptr [eax + 0x5ad4ac], edi */
    MEM16(eax + 0x5AD4B0) = (uint16_t)(LO16(ecx)); /* 0x0047967A: mov word ptr [eax + 0x5ad4b0], cx */
    eax = MEM32(esp + 0x364); /* 0x00479681: mov eax, dword ptr [esp + 0x364] */
    PUSH32(esp, edx); /* 0x00479688: push edx */
    ecx = MEM32(eax + 0x4); /* 0x00479689: mov ecx, dword ptr [eax + 4] */
    edx = MEM32(ecx + 0xC); /* 0x0047968C: mov edx, dword ptr [ecx + 0xc] */
    ecx = MEM32(esp + 0x68); /* 0x0047968F: mov ecx, dword ptr [esp + 0x68] */
    eax = MEM32(edx); /* 0x00479693: mov eax, dword ptr [edx] */
    PUSH32(esp, eax); /* 0x00479695: push eax */
    PUSH32(esp, 0); /* 0x00479696: push 0 */
    PUSH32(esp, ecx); /* 0x00479698: push ecx */
    RECOMP_CALL(sub_00485190); /* 0x00479699: call 0x485190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x37C); /* 0x0047969E: mov eax, dword ptr [esp + 0x37c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004796A5: add esp, 0x10 */
    _flag_k = FK_ADD;
    MEM32(eax) = edi; /* 0x004796A8: mov dword ptr [eax], edi */
    MEM32(eax + 0xC) = esi; /* 0x004796AA: mov dword ptr [eax + 0xc], esi */
    eax = MEM32(esp + 0x368); /* 0x004796AD: mov eax, dword ptr [esp + 0x368] */
    edi = POP32_VAL(esp); /* 0x004796B4: pop edi */
    esi = POP32_VAL(esp); /* 0x004796B5: pop esi */
    ebp = POP32_VAL(esp); /* 0x004796B6: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004796B7: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x350u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x350u; /* 0x004796B8: add esp, 0x350 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004796BE: ret  */

}

void sub_00479378(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x00479378u);

L_00479378:
    ecx = esp + 0x80; /* 0x00479378: lea ecx, [esp + 0x80] */
    edx = esp + 0x108; /* 0x0047937F: lea edx, [esp + 0x108] */
    PUSH32(esp, ecx); /* 0x00479386: push ecx */
    PUSH32(esp, edx); /* 0x00479387: push edx */
    RECOMP_CALL(sub_004096B0); /* 0x00479388: call 0x4096b0 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esi + 0x4); /* 0x0047938D: mov eax, dword ptr [esi + 4] */
    edi = MEM32(esi + 0x24); /* 0x00479390: mov edi, dword ptr [esi + 0x24] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00479393: add esp, 8 */
    _flag_k = FK_ADD;
    ebx = MEM32(eax + 0x8); /* 0x00479396: mov ebx, dword ptr [eax + 8] */
    SET_LO8(eax, MEM8(0x4A63A4)); /* 0x00479399: mov al, byte ptr [0x4a63a4] */
    /* test LO8(eax), LO8(eax) */ /* 0x0047939E: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_0047948C; /* 0x004793A0: je 0x47948c */

L_004793A6:
    ecx = MEM32(0x5AE400); /* 0x004793A6: mov ecx, dword ptr [0x5ae400] */
    edx = MEM32(0x5AE3FC); /* 0x004793AC: mov edx, dword ptr [0x5ae3fc] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x004793B2: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x50) = ecx; /* 0x004793B4: mov dword ptr [esp + 0x50], ecx */
    MEM32(esp + 0x54) = eax; /* 0x004793B8: mov dword ptr [esp + 0x54], eax */
    PUSH32(esp, esi); /* 0x004793BC: push esi */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793BD: fild qword ptr [esp + 0x54] */
    MEM32(esp + 0x54) = edx; /* 0x004793C1: mov dword ptr [esp + 0x54], edx */
    MEM32(esp + 0x58) = eax; /* 0x004793C5: mov dword ptr [esp + 0x58], eax */
    fp_push_i64((int64_t)MEM64(esp + 0x54)); /* 0x004793C9: fild qword ptr [esp + 0x54] */
    fp_xch(1); /* 0x004793CD: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA6C), 1); /* 0x004793CF: fmul dword ptr [0x49fa6c] */
    fp_xch(1); /* 0x004793D5: fxch st(1) */
    _st[0] *= (double)hud108_width(*(float*)ADDR(0x49FA70), 1); /* 0x004793D7: fmul dword ptr [0x49fa70] */
    fp_xch(1); /* 0x004793DD: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x1C) = _v; } /* 0x004793DF: fstp dword ptr [esp + 0x1c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x50) = _v; } /* 0x004793E3: fstp dword ptr [esp + 0x50] */
    RECOMP_CALL(sub_0045CD40); /* 0x004793E7: call 0x45cd40 */
    RECOMP_FLAGS_IN();
    fp_push((double)(int32_t)MEM32(esp + 0x64)); /* 0x004793EC: fild dword ptr [esp + 0x64] */
    fp_push((double)(int32_t)MEM32(esp + 0x6C)); /* 0x004793F0: fild dword ptr [esp + 0x6c] */
    SET_LO8(eax, MEM8(esp + 0xB0)); /* 0x004793F4: mov al, byte ptr [esp + 0xb0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004793FB: add esp, 4 */
    _flag_k = FK_ADD;
    /* cmp LO8(eax), 0x63u */ /* 0x004793FE: cmp al, 0x63 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(0x63u) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479400: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x00479406: fxch st(1) */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x00479408: fmul dword ptr [0x49fa74] */
    fp_xch(1); /* 0x0047940E: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x3C) = _v; } /* 0x00479410: fstp dword ptr [esp + 0x3c] */
    ecx = MEM32(esp + 0x3C); /* 0x00479414: mov ecx, dword ptr [esp + 0x3c] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x28) = _v; } /* 0x00479418: fstp dword ptr [esp + 0x28] */
    eax = MEM32(esp + 0x28); /* 0x0047941C: mov eax, dword ptr [esp + 0x28] */
    PUSH32(esp, eax); /* 0x00479420: push eax */
    PUSH32(esp, ecx); /* 0x00479421: push ecx */
    if (CMP_NE(_flag_a, _flag_b)) goto L_00479456; /* 0x00479422: jne 0x479456 */

L_00479424:
    edx = esp + 0x48; /* 0x00479424: lea edx, [esp + 0x48] */
    PUSH32(esp, 0x3F000000u); /* 0x00479428: push 0x3f000000 */
    PUSH32(esp, edx); /* 0x0047942D: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x0047942E: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x00479433: call 0x423490 */
    RECOMP_FLAGS_IN();
    fp_push(*(float*)&MEM32(esp + 0x94)); /* 0x00479438: fld dword ptr [esp + 0x94] */
    _st[0] *= (double)*(float*)ADDR(0x49FA64); /* 0x0047943F: fmul dword ptr [0x49fa64] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479445: add esp, 0x14 */
    _flag_k = FK_ADD;
    _st[0] = (double)*(float*)ADDR(esp + 0x40) - _st[0]; /* 0x00479448: fsubr dword ptr [esp + 0x40] */
    _st[0] *= (double)*(float*)ADDR(esp + 0x18); /* 0x0047944C: fmul dword ptr [esp + 0x18] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp + 0x40) = _v; } /* 0x00479450: fstp dword ptr [esp + 0x40] */
    goto L_00479476; /* 0x00479454: jmp 0x479476 */

L_00479456:
    fp_push((double)(int32_t)MEM32(esp + 0x60)); /* 0x00479456: fild dword ptr [esp + 0x60] */
    PUSH32(esp, ecx); /* 0x0047945A: push ecx */
    edx = esp + 0x4C; /* 0x0047945B: lea edx, [esp + 0x4c] */
    _st[0] *= (double)*(float*)ADDR(0x49FA74); /* 0x0047945F: fmul dword ptr [0x49fa74] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esp) = _v; } /* 0x00479465: fstp dword ptr [esp] */
    PUSH32(esp, edx); /* 0x00479468: push edx */
    PUSH32(esp, 0x005AE3F4u); /* 0x00479469: push 0x5ae3f4 */
    RECOMP_CALL(sub_00423490); /* 0x0047946E: call 0x423490 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00479473: add esp, 0x14 */
    _flag_k = FK_ADD;

L_00479476:
    eax = MEM32(esp + 0x18); /* 0x00479476: mov eax, dword ptr [esp + 0x18] */
    ecx = MEM32(esp + 0x4C); /* 0x0047947A: mov ecx, dword ptr [esp + 0x4c] */
    MEM32(edi) = 4; /* 0x0047947E: mov dword ptr [edi], 4 */
    MEM32(edi + 0x34) = eax; /* 0x00479484: mov dword ptr [edi + 0x34], eax */
    MEM32(edi + 0x54) = ecx; /* 0x00479487: mov dword ptr [edi + 0x54], ecx */
    goto L_004794AD; /* 0x0047948A: jmp 0x4794ad */

L_0047948C:
    PUSH32(esp, esi); /* 0x0047948C: push esi */
    RECOMP_CALL(sub_0045CD80); /* 0x0047948D: call 0x45cd80 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x50); /* 0x00479492: mov edx, dword ptr [esp + 0x50] */
    eax = MEM32(esp + 0x60); /* 0x00479496: mov eax, dword ptr [esp + 0x60] */
    ecx = MEM32(esp + 0x54); /* 0x0047949A: mov ecx, dword ptr [esp + 0x54] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0047949E: add esp, 4 */
    _flag_k = FK_ADD;
    MEM32(esp + 0x40) = edx; /* 0x004794A1: mov dword ptr [esp + 0x40], edx */
    MEM32(esp + 0x44) = eax; /* 0x004794A5: mov dword ptr [esp + 0x44], eax */
    MEM32(esp + 0x48) = ecx; /* 0x004794A9: mov dword ptr [esp + 0x48], ecx */

L_004794AD:
    edx = esp + 0x40; /* 0x004794AD: lea edx, [esp + 0x40] */
    PUSH32(esp, edx); /* 0x004794B1: push edx */
    PUSH32(esp, edi); /* 0x004794B2: push edi */
    RECOMP_CALL(sub_004475D0); /* 0x004794B3: call 0x4475d0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x004794B8: add esp, 8 */
    _flag_k = FK_ADD;
    /* test ebx, ebx */ /* 0x004794BB: test ebx, ebx */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(ebx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_004794D7; /* 0x004794BD: je 0x4794d7 */

L_004794BF:
    PUSH32(esp, ebx); /* 0x004794BF: push ebx */
    RECOMP_CALL(sub_004457C0); /* 0x004794C0: call 0x4457c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794C5: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x40; /* 0x004794C8: lea ecx, [esp + 0x40] */
    PUSH32(esp, ecx); /* 0x004794CC: push ecx */
    PUSH32(esp, esi); /* 0x004794CD: push esi */
    PUSH32(esp, eax); /* 0x004794CE: push eax */
    RECOMP_CALL(sub_00433D90); /* 0x004794CF: call 0x433d90 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004794D4: add esp, 0xc */
    _flag_k = FK_ADD;

L_004794D7:
    PUSH32(esp, esi); /* 0x004794D7: push esi */
    RECOMP_CALL(sub_0045D3C0); /* 0x004794D8: call 0x45d3c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794DD: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, esi); /* 0x004794E0: push esi */
    RECOMP_CALL(sub_00410560); /* 0x004794E1: call 0x410560 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x14); /* 0x004794E6: mov edx, dword ptr [esp + 0x14] */
    ebp = MEM32(esp + 0x28); /* 0x004794EA: mov ebp, dword ptr [esp + 0x28] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004794EE: add esp, 4 */
    _flag_k = FK_ADD;
    goto L_0047963C; /* 0x004794F1: jmp 0x47963c */

L_0047963C:
    ecx = MEM32(esp + 0x1C); /* 0x0047963C: mov ecx, dword ptr [esp + 0x1c] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(0xFFu);
    ebp = ebp & 0xFFu; /* 0x00479640: and ebp, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = ebp; /* 0x00479646: mov eax, ebp */
    edi = MEM32(esp + 0x20); /* 0x00479648: mov edi, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(0xFFu);
    ecx = ecx & 0xFFu; /* 0x0047964C: and ecx, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(esp + 0x2C) = edx; /* 0x00479652: mov dword ptr [esp + 0x2c], edx */
    eax = eax + eax * 4; /* 0x00479656: lea eax, [eax + eax*4] */
    esi = 6; /* 0x00479659: mov esi, 6 */
    if (2u) _cf = (((eax) >> 30) & 1u); /* 0x0047965E: shl eax, 2 */
    if (2u) { _flag_a = recomp_flags_pack((eax << 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 2u; /* 0x0047965E: shl eax, 2 */
    edx = esp + 0x2C; /* 0x00479661: lea edx, [esp + 0x2c] */
    MEM32(esp + 0x38) = esi; /* 0x00479665: mov dword ptr [esp + 0x38], esi */
    MEM32(eax + 0x5AD4A0) = ecx; /* 0x00479669: mov dword ptr [eax + 0x5ad4a0], ecx */
    SET_LO16(ecx, MEM16(esp + 0x14)); /* 0x0047966F: mov cx, word ptr [esp + 0x14] */
    MEM32(eax + 0x5AD4AC) = edi; /* 0x00479674: mov dword ptr [eax + 0x5ad4ac], edi */
    MEM16(eax + 0x5AD4B0) = (uint16_t)(LO16(ecx)); /* 0x0047967A: mov word ptr [eax + 0x5ad4b0], cx */
    eax = MEM32(esp + 0x364); /* 0x00479681: mov eax, dword ptr [esp + 0x364] */
    PUSH32(esp, edx); /* 0x00479688: push edx */
    ecx = MEM32(eax + 0x4); /* 0x00479689: mov ecx, dword ptr [eax + 4] */
    edx = MEM32(ecx + 0xC); /* 0x0047968C: mov edx, dword ptr [ecx + 0xc] */
    ecx = MEM32(esp + 0x68); /* 0x0047968F: mov ecx, dword ptr [esp + 0x68] */
    eax = MEM32(edx); /* 0x00479693: mov eax, dword ptr [edx] */
    PUSH32(esp, eax); /* 0x00479695: push eax */
    PUSH32(esp, 0); /* 0x00479696: push 0 */
    PUSH32(esp, ecx); /* 0x00479698: push ecx */
    RECOMP_CALL(sub_00485190); /* 0x00479699: call 0x485190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x37C); /* 0x0047969E: mov eax, dword ptr [esp + 0x37c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x004796A5: add esp, 0x10 */
    _flag_k = FK_ADD;
    MEM32(eax) = edi; /* 0x004796A8: mov dword ptr [eax], edi */
    MEM32(eax + 0xC) = esi; /* 0x004796AA: mov dword ptr [eax + 0xc], esi */
    eax = MEM32(esp + 0x368); /* 0x004796AD: mov eax, dword ptr [esp + 0x368] */
    edi = POP32_VAL(esp); /* 0x004796B4: pop edi */
    esi = POP32_VAL(esp); /* 0x004796B5: pop esi */
    ebp = POP32_VAL(esp); /* 0x004796B6: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004796B7: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x350u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x350u; /* 0x004796B8: add esp, 0x350 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004796BE: ret  */

}
