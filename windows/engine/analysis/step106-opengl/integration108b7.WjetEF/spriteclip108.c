#define RECOMP_GENERATED_CODE
#include "recomp_types.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
static int clip108b7_enabled(void) {
    static int state = -1;
    if (state < 0) { const char *v = getenv("DONALD_SPRITECLIPFIX"); state = !v || strcmp(v,"0") != 0; }
    return state;
}
extern void sub_100012F0(void);
extern void sub_10001300(void);
extern void sub_10001360(void);
extern void sub_10001580(void);
extern void sub_10006420(void);
void sub_100015E0(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x105015E0u);

L_100015E0:
    PUSH32(esp, ebx); /* 0x100015E0: push ebx */
    PUSH32(esp, ebp); /* 0x100015E1: push ebp */
    PUSH32(esp, esi); /* 0x100015E2: push esi */
    PUSH32(esp, edi); /* 0x100015E3: push edi */
    edi = MEM32(esp + 0x1C); /* 0x100015E4: mov edi, dword ptr [esp + 0x1c] */
    /* test MEM8(edi + 0x2D40C), 2 */ /* 0x100015E8: test byte ptr [edi + 0x2d40c], 2 */
    _flag_a = (uint32_t)(MEM8(edi + 0x2D40C)) << 24; _flag_b = (uint32_t)(2) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_10001600; /* 0x100015EF: je 0x10001600 */

L_100015F1:
    eax = MEM32(0x1050F1F0); /* 0x100015F1: mov eax, dword ptr [0x1000f1f0] */
    PUSH32(esp, 0); /* 0x100015F6: push 0 */
    PUSH32(esp, 0xEu); /* 0x100015F8: push 0xe */
    PUSH32(esp, eax); /* 0x100015FA: push eax */
    ecx = MEM32(eax); /* 0x100015FB: mov ecx, dword ptr [eax] */
    RECOMP_ICALL(MEM32(ecx + 0x58)); /* 0x100015FD: call dword ptr [ecx + 0x58] */
    RECOMP_FLAGS_IN();

L_10001600:
    RECOMP_CALL(sub_100012F0); /* 0x10001600: call 0x100012f0 */
    RECOMP_FLAGS_IN();
    esi = MEM32(esp + 0x14); /* 0x10001605: mov esi, dword ptr [esp + 0x14] */
    fp_push(*(float*)&MEM32(esi + 0x4)); /* 0x10001609: fld dword ptr [esi + 4] */
    _fpu_cmp = FPU_CMP(_st[0], (double)*(float*)ADDR(esi + 0x14)); /* 0x1000160C: fcomp dword ptr [esi + 0x14] */
    fp_pop();
    eax = (eax & 0xFFFF0000u) | ((_fpu_cmp >= 0x10000) ? (uint32_t)(_fpu_cmp & 0x4700) : _fpu_cmp == 2 ? 0x4500u : _fpu_cmp < 0 ? 0x0100u : _fpu_cmp == 0 ? 0x4000u : 0x0000u); /* 0x1000160F: fnstsw ax */
    /* test HI8(eax), 0x40u */ /* 0x10001611: test ah, 0x40 */
    _flag_a = (uint32_t)(HI8(eax)) << 24; _flag_b = (uint32_t)(0x40u) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_100019DA; /* 0x10001614: je 0x100019da */

L_1000161A:
    RECOMP_CALL(sub_10001580); /* 0x1000161A: call 0x10001580 */
    RECOMP_FLAGS_IN();
    SET_LO8(eax, MEM8(edi + 0x2D40C)); /* 0x1000161F: mov al, byte ptr [edi + 0x2d40c] */
    ecx = MEM32(0x1050F87C); /* 0x10001625: mov ecx, dword ptr [0x1000f87c] */
    /* test LO8(eax), 4 */ /* 0x1000162B: test al, 4 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(4) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_100016E8; /* 0x1000162D: je 0x100016e8 */

L_10001633:
    fp_push(*(float*)&MEM32(ecx + 0x2D3B0)); /* 0x10001633: fld dword ptr [ecx + 0x2d3b0] */
    _fpu_cmp = FPU_CMP(_st[0], (double)*(float*)ADDR(0x1050C010)); /* 0x10001639: fcomp dword ptr [0x1000c010] */
    fp_pop();
    eax = (eax & 0xFFFF0000u) | ((_fpu_cmp >= 0x10000) ? (uint32_t)(_fpu_cmp & 0x4700) : _fpu_cmp == 2 ? 0x4500u : _fpu_cmp < 0 ? 0x0100u : _fpu_cmp == 0 ? 0x4000u : 0x0000u); /* 0x1000163F: fnstsw ax */
    /* test HI8(eax), 0x41u */ /* 0x10001641: test ah, 0x41 */
    _flag_a = (uint32_t)(HI8(eax)) << 24; _flag_b = (uint32_t)(0x41u) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_10001670; /* 0x10001644: je 0x10001670 */

L_10001646:
    MEM32(0x1050DF50) = 0; /* 0x10001646: mov dword ptr [0x1000df50], 0 */
    MEM32(0x1050DFE0) = 0; /* 0x10001650: mov dword ptr [0x1000dfe0], 0 */
    MEM32(0x1050DFB8) = 0x44200000u; /* 0x1000165A: mov dword ptr [0x1000dfb8], 0x44200000 */
    MEM32(0x1050DFD4) = 0x43F00000u; /* 0x10001664: mov dword ptr [0x1000dfd4], 0x43f00000 */
    goto L_100016E8; /* 0x1000166E: jmp 0x100016e8 */

L_10001670:
    fp_push(*(float*)&MEM32(ecx + 0x2D3B0)); /* 0x10001670: fld dword ptr [ecx + 0x2d3b0] */
    _fpu_cmp = FPU_CMP(_st[0], (double)*(float*)ADDR(0x1050C01C)); /* 0x10001676: fcomp dword ptr [0x1000c01c] */
    fp_pop();
    eax = (eax & 0xFFFF0000u) | ((_fpu_cmp >= 0x10000) ? (uint32_t)(_fpu_cmp & 0x4700) : _fpu_cmp == 2 ? 0x4500u : _fpu_cmp < 0 ? 0x0100u : _fpu_cmp == 0 ? 0x4000u : 0x0000u); /* 0x1000167C: fnstsw ax */
    /* test HI8(eax), 0x41u */ /* 0x1000167E: test ah, 0x41 */
    _flag_a = (uint32_t)(HI8(eax)) << 24; _flag_b = (uint32_t)(0x41u) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_100016AD; /* 0x10001681: je 0x100016ad */

L_10001683:
    MEM32(0x1050DF50) = 0; /* 0x10001683: mov dword ptr [0x1000df50], 0 */
    MEM32(0x1050DFE0) = 0; /* 0x1000168D: mov dword ptr [0x1000dfe0], 0 */
    MEM32(0x1050DFB8) = 0x44480000u; /* 0x10001697: mov dword ptr [0x1000dfb8], 0x44480000 */
    MEM32(0x1050DFD4) = 0x44160000u; /* 0x100016A1: mov dword ptr [0x1000dfd4], 0x44160000 */
    goto L_100016E8; /* 0x100016AB: jmp 0x100016e8 */

L_100016AD:
    fp_push(*(float*)&MEM32(ecx + 0x2D3B0)); /* 0x100016AD: fld dword ptr [ecx + 0x2d3b0] */
    _fpu_cmp = FPU_CMP(_st[0], (double)*(float*)ADDR(0x1050C01C)); /* 0x100016B3: fcomp dword ptr [0x1000c01c] */
    fp_pop();
    eax = (eax & 0xFFFF0000u) | ((_fpu_cmp >= 0x10000) ? (uint32_t)(_fpu_cmp & 0x4700) : _fpu_cmp == 2 ? 0x4500u : _fpu_cmp < 0 ? 0x0100u : _fpu_cmp == 0 ? 0x4000u : 0x0000u); /* 0x100016B9: fnstsw ax */
    /* test HI8(eax), 0x41u */ /* 0x100016BB: test ah, 0x41 */
    _flag_a = (uint32_t)(HI8(eax)) << 24; _flag_b = (uint32_t)(0x41u) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_NZ(_flag_a, _flag_b)) goto L_100016E8; /* 0x100016BE: jne 0x100016e8 */

L_100016C0:
    MEM32(0x1050DF50) = 0; /* 0x100016C0: mov dword ptr [0x1000df50], 0 */
    MEM32(0x1050DFE0) = 0; /* 0x100016CA: mov dword ptr [0x1000dfe0], 0 */
    MEM32(0x1050DFB8) = 0x44800000u; /* 0x100016D4: mov dword ptr [0x1000dfb8], 0x44800000 */
    MEM32(0x1050DFD4) = 0x44400000u; /* 0x100016DE: mov dword ptr [0x1000dfd4], 0x44400000 */

L_100016E8:
    if (clip108b7_enabled() && (MEM8(edi + 0x2D40C) & 4u)) {
        uint32_t vp = MEM32(0x1050F87C);
        if (vp) {
            float xmax, ymax;
            uint32_t xb = MEM32(vp + 0x2D3A8), yb = MEM32(vp + 0x2D3B0);
            memcpy(&xmax, &xb, 4); memcpy(&ymax, &yb, 4);
            if (isfinite(xmax) && isfinite(ymax) && xmax > 0 && ymax > 0 &&
                xmax <= 16384 && ymax <= 16384 && (xmax > 1024 || ymax > 768)) {
                static int printed = 0;
                if (!printed) {
                    float ox, oy; uint32_t obx = MEM32(0x1050DFB8), oby = MEM32(0x1050DFD4);
                    memcpy(&ox, &obx, 4); memcpy(&oy, &oby, 4);
                    fprintf(stderr, "[108B7] Sprite bounds %.0fx%.0f -> %.0fx%.0f\n", ox, oy, xmax, ymax);
                    printed = 1;
                }
                MEM32(0x1050DF50) = MEM32(vp + 0x2D3A4);
                MEM32(0x1050DFB8) = xb;
                MEM32(0x1050DFE0) = MEM32(vp + 0x2D3AC);
                MEM32(0x1050DFD4) = yb;
            }
        }
    }

    ebx = MEM32(esi + 0x4); /* 0x100016E8: mov ebx, dword ptr [esi + 4] */
    eax = MEM32(0x1050DFD4); /* 0x100016EB: mov eax, dword ptr [0x1000dfd4] */
    /* cmp ebx, eax */ /* 0x100016F0: cmp ebx, eax */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_G(_flag_a, _flag_b)) goto L_100019E4; /* 0x100016F2: jg 0x100019e4 */

L_100016F8:
    eax = MEM32(esi + 0x24); /* 0x100016F8: mov eax, dword ptr [esi + 0x24] */
    edx = MEM32(0x1050DFE0); /* 0x100016FB: mov edx, dword ptr [0x1000dfe0] */
    /* cmp eax, edx */ /* 0x10001701: cmp eax, edx */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(esp + 0x1C) = eax; /* 0x10001703: mov dword ptr [esp + 0x1c], eax */
    if (CMP_L(_flag_a, _flag_b)) goto L_100019E4; /* 0x10001707: jl 0x100019e4 */

L_1000170D:
    eax = MEM32(esi); /* 0x1000170D: mov eax, dword ptr [esi] */
    edx = MEM32(0x1050DF50); /* 0x1000170F: mov edx, dword ptr [0x1000df50] */
    /* cmp eax, edx */ /* 0x10001715: cmp eax, edx */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_L(_flag_a, _flag_b)) goto L_100019E4; /* 0x10001717: jl 0x100019e4 */

L_1000171D:
    ebp = MEM32(esi + 0x10); /* 0x1000171D: mov ebp, dword ptr [esi + 0x10] */
    edx = MEM32(0x1050DFB8); /* 0x10001720: mov edx, dword ptr [0x1000dfb8] */
    /* cmp ebp, edx */ /* 0x10001726: cmp ebp, edx */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_G(_flag_a, _flag_b)) goto L_100019E4; /* 0x10001728: jg 0x100019e4 */

L_1000172E:
    /* cmp eax, edx */ /* 0x1000172E: cmp eax, edx */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_LE(_flag_a, _flag_b)) goto L_10001763; /* 0x10001730: jle 0x10001763 */

L_10001732:
    fp_push(*(float*)&MEM32(esi)); /* 0x10001732: fld dword ptr [esi] */
    fp_push(*(float*)&MEM32(ecx + 0x2D3A8)); /* 0x10001734: fld dword ptr [ecx + 0x2d3a8] */
    _st[0] -= (double)*(float*)ADDR(esi + 0x10); /* 0x1000173A: fsub dword ptr [esi + 0x10] */
    fp_xch(1); /* 0x1000173D: fxch st(1) */
    _st[0] -= (double)*(float*)ADDR(esi + 0x10); /* 0x1000173F: fsub dword ptr [esi + 0x10] */
    fp_push(*(float*)&MEM32(ecx + 0x2D3A8)); /* 0x10001742: fld dword ptr [ecx + 0x2d3a8] */
    fp_xch(1); /* 0x10001748: fxch st(1) */
    { double _v = fp_pop(); _st[1] = _st[1] / _v; } /* 0x1000174A: fdivp st(2) */
    fp_xch(1); /* 0x1000174C: fxch st(1) */
    fp_push(_st[1]); /* 0x1000174E: fld st(1) */
    fp_xch(1); /* 0x10001750: fxch st(1) */
    fp_xch(2); /* 0x10001752: fxch st(2) */
    fp_xch(1); /* 0x10001754: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esi + 0x30) = _v; } /* 0x10001756: fstp dword ptr [esi + 0x30] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esi) = _v; } /* 0x10001759: fstp dword ptr [esi] */
    ecx = MEM32(0x1050F87C); /* 0x1000175B: mov ecx, dword ptr [0x1000f87c] */
    goto L_10001769; /* 0x10001761: jmp 0x10001769 */

L_10001763:
    fp_push(*(float*)&MEM32(0x1050C000)); /* 0x10001763: fld dword ptr [0x1000c000] */

L_10001769:
    /* cmp ebp, MEM32(0x1000DF50) */ /* 0x10001769: cmp ebp, dword ptr [0x1000df50] */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(MEM32(0x1050DF50));
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_GE(_flag_a, _flag_b)) goto L_100017A3; /* 0x1000176F: jge 0x100017a3 */

L_10001771:
    fp_push(*(float*)&MEM32(ecx + 0x2D3A4)); /* 0x10001771: fld dword ptr [ecx + 0x2d3a4] */
    _st[0] -= (double)*(float*)ADDR(esi + 0x10); /* 0x10001777: fsub dword ptr [esi + 0x10] */
    fp_push(*(float*)&MEM32(esi)); /* 0x1000177A: fld dword ptr [esi] */
    _st[0] -= (double)*(float*)ADDR(esi + 0x10); /* 0x1000177C: fsub dword ptr [esi + 0x10] */
    fp_xch(1); /* 0x1000177F: fxch st(1) */
    _st[0] *= _st[2]; /* 0x10001781: fmul st(2) */
    fp_push(*(float*)&MEM32(ecx + 0x2D3A4)); /* 0x10001783: fld dword ptr [ecx + 0x2d3a4] */
    fp_xch(2); /* 0x10001789: fxch st(2) */
    { double _v = fp_pop(); _st[0] = _st[0] / _v; } /* 0x1000178B: fdivp st(1) */
    fp_push(_st[1]); /* 0x1000178D: fld st(1) */
    fp_xch(1); /* 0x1000178F: fxch st(1) */
    fp_xch(2); /* 0x10001791: fxch st(2) */
    fp_xch(1); /* 0x10001793: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esi + 0x20) = _v; } /* 0x10001795: fstp dword ptr [esi + 0x20] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esi + 0x10) = _v; } /* 0x10001798: fstp dword ptr [esi + 0x10] */
    ecx = MEM32(0x1050F87C); /* 0x1000179B: mov ecx, dword ptr [0x1000f87c] */
    goto L_100017A9; /* 0x100017A1: jmp 0x100017a9 */

L_100017A3:
    fp_push(*(float*)&MEM32(0x1050C014)); /* 0x100017A3: fld dword ptr [0x1000c014] */

L_100017A9:
    /* cmp ebx, MEM32(0x1000DFE0) */ /* 0x100017A9: cmp ebx, dword ptr [0x1000dfe0] */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(MEM32(0x1050DFE0));
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_GE(_flag_a, _flag_b)) goto L_100017E4; /* 0x100017AF: jge 0x100017e4 */

L_100017B1:
    fp_push(*(float*)&MEM32(esi + 0x4)); /* 0x100017B1: fld dword ptr [esi + 4] */
    fp_push(*(float*)&MEM32(ecx + 0x2D3AC)); /* 0x100017B4: fld dword ptr [ecx + 0x2d3ac] */
    _st[0] -= (double)*(float*)ADDR(esi + 0x24); /* 0x100017BA: fsub dword ptr [esi + 0x24] */
    fp_xch(1); /* 0x100017BD: fxch st(1) */
    _st[0] -= (double)*(float*)ADDR(esi + 0x24); /* 0x100017BF: fsub dword ptr [esi + 0x24] */
    fp_push(*(float*)&MEM32(ecx + 0x2D3AC)); /* 0x100017C2: fld dword ptr [ecx + 0x2d3ac] */
    fp_xch(1); /* 0x100017C8: fxch st(1) */
    { double _v = fp_pop(); _st[1] = _st[1] / _v; } /* 0x100017CA: fdivp st(2) */
    fp_xch(1); /* 0x100017CC: fxch st(1) */
    fp_push(_st[1]); /* 0x100017CE: fld st(1) */
    fp_xch(1); /* 0x100017D0: fxch st(1) */
    fp_xch(2); /* 0x100017D2: fxch st(2) */
    fp_xch(1); /* 0x100017D4: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esi + 0x14) = _v; } /* 0x100017D6: fstp dword ptr [esi + 0x14] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esi + 0x4) = _v; } /* 0x100017D9: fstp dword ptr [esi + 4] */
    ecx = MEM32(0x1050F87C); /* 0x100017DC: mov ecx, dword ptr [0x1000f87c] */
    goto L_100017EA; /* 0x100017E2: jmp 0x100017ea */

L_100017E4:
    fp_push(*(float*)&MEM32(0x1050C000)); /* 0x100017E4: fld dword ptr [0x1000c000] */

L_100017EA:
    edx = MEM32(0x1050DFD4); /* 0x100017EA: mov edx, dword ptr [0x1000dfd4] */
    eax = MEM32(esp + 0x1C); /* 0x100017F0: mov eax, dword ptr [esp + 0x1c] */
    /* cmp eax, edx */ /* 0x100017F4: cmp eax, edx */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_LE(_flag_a, _flag_b)) goto L_10001825; /* 0x100017F6: jle 0x10001825 */

L_100017F8:
    fp_push(*(float*)&MEM32(ecx + 0x2D3B0)); /* 0x100017F8: fld dword ptr [ecx + 0x2d3b0] */
    _st[0] -= (double)*(float*)ADDR(esi + 0x24); /* 0x100017FE: fsub dword ptr [esi + 0x24] */
    fp_push(*(float*)&MEM32(esi + 0x4)); /* 0x10001801: fld dword ptr [esi + 4] */
    _st[0] -= (double)*(float*)ADDR(esi + 0x24); /* 0x10001804: fsub dword ptr [esi + 0x24] */
    fp_xch(1); /* 0x10001807: fxch st(1) */
    _st[0] *= _st[2]; /* 0x10001809: fmul st(2) */
    fp_push(*(float*)&MEM32(ecx + 0x2D3B0)); /* 0x1000180B: fld dword ptr [ecx + 0x2d3b0] */
    fp_xch(2); /* 0x10001811: fxch st(2) */
    { double _v = fp_pop(); _st[0] = _st[0] / _v; } /* 0x10001813: fdivp st(1) */
    fp_push(_st[1]); /* 0x10001815: fld st(1) */
    fp_xch(1); /* 0x10001817: fxch st(1) */
    fp_xch(2); /* 0x10001819: fxch st(2) */
    fp_xch(1); /* 0x1000181B: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(esi + 0x34) = _v; } /* 0x1000181D: fstp dword ptr [esi + 0x34] */
    { float _v = (float)fp_pop(); *(float*)ADDR(esi + 0x24) = _v; } /* 0x10001820: fstp dword ptr [esi + 0x24] */
    goto L_1000182B; /* 0x10001823: jmp 0x1000182b */

L_10001825:
    fp_push(*(float*)&MEM32(0x1050C014)); /* 0x10001825: fld dword ptr [0x1000c014] */

L_1000182B:
    ecx = MEM32(0x1050D020); /* 0x1000182B: mov ecx, dword ptr [0x1000d020] */
    eax = MEM32(esi); /* 0x10001831: mov eax, dword ptr [esi] */
    fp_push(*(float*)&MEM32(esp + 0x18)); /* 0x10001833: fld dword ptr [esp + 0x18] */
    MEM32(ecx) = eax; /* 0x10001837: mov dword ptr [ecx], eax */
    eax = MEM32(0x1050D020); /* 0x10001839: mov eax, dword ptr [0x1000d020] */
    edx = MEM32(esi + 0x4); /* 0x1000183E: mov edx, dword ptr [esi + 4] */
    MEM32(eax + 0x4) = edx; /* 0x10001841: mov dword ptr [eax + 4], edx */
    edx = MEM32(0x1050D020); /* 0x10001844: mov edx, dword ptr [0x1000d020] */
    ecx = MEM32(esi + 0x10); /* 0x1000184A: mov ecx, dword ptr [esi + 0x10] */
    MEM32(edx + 0x20) = ecx; /* 0x1000184D: mov dword ptr [edx + 0x20], ecx */
    ecx = MEM32(0x1050D020); /* 0x10001850: mov ecx, dword ptr [0x1000d020] */
    eax = MEM32(esi + 0x14); /* 0x10001856: mov eax, dword ptr [esi + 0x14] */
    MEM32(ecx + 0x24) = eax; /* 0x10001859: mov dword ptr [ecx + 0x24], eax */
    eax = MEM32(0x1050D020); /* 0x1000185C: mov eax, dword ptr [0x1000d020] */
    edx = MEM32(esi + 0x20); /* 0x10001861: mov edx, dword ptr [esi + 0x20] */
    MEM32(eax + 0x40) = edx; /* 0x10001864: mov dword ptr [eax + 0x40], edx */
    edx = MEM32(0x1050D020); /* 0x10001867: mov edx, dword ptr [0x1000d020] */
    ecx = MEM32(esi + 0x24); /* 0x1000186D: mov ecx, dword ptr [esi + 0x24] */
    MEM32(edx + 0x44) = ecx; /* 0x10001870: mov dword ptr [edx + 0x44], ecx */
    ecx = MEM32(0x1050D020); /* 0x10001873: mov ecx, dword ptr [0x1000d020] */
    eax = MEM32(esi + 0x30); /* 0x10001879: mov eax, dword ptr [esi + 0x30] */
    MEM32(ecx + 0x60) = eax; /* 0x1000187C: mov dword ptr [ecx + 0x60], eax */
    eax = MEM32(0x1050D020); /* 0x1000187F: mov eax, dword ptr [0x1000d020] */
    edx = MEM32(esi + 0x34); /* 0x10001884: mov edx, dword ptr [esi + 0x34] */
    MEM32(eax + 0x64) = edx; /* 0x10001887: mov dword ptr [eax + 0x64], edx */
    ecx = MEM32(0x1050D020); /* 0x1000188A: mov ecx, dword ptr [0x1000d020] */
    { float _v = (float)fp_pop(); *(float*)ADDR(ecx + 0xC) = _v; } /* 0x10001890: fstp dword ptr [ecx + 0xc] */
    fp_push(*(float*)&MEM32(esp + 0x18)); /* 0x10001893: fld dword ptr [esp + 0x18] */
    edx = MEM32(0x1050D020); /* 0x10001897: mov edx, dword ptr [0x1000d020] */
    { float _v = (float)fp_pop(); *(float*)ADDR(edx + 0x8) = _v; } /* 0x1000189D: fstp dword ptr [edx + 8] */
    fp_push(*(float*)&MEM32(esp + 0x18)); /* 0x100018A0: fld dword ptr [esp + 0x18] */
    eax = MEM32(0x1050D020); /* 0x100018A4: mov eax, dword ptr [0x1000d020] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x2C) = _v; } /* 0x100018A9: fstp dword ptr [eax + 0x2c] */
    fp_push(*(float*)&MEM32(esp + 0x18)); /* 0x100018AC: fld dword ptr [esp + 0x18] */
    ecx = MEM32(0x1050D020); /* 0x100018B0: mov ecx, dword ptr [0x1000d020] */
    { float _v = (float)fp_pop(); *(float*)ADDR(ecx + 0x28) = _v; } /* 0x100018B6: fstp dword ptr [ecx + 0x28] */
    fp_push(*(float*)&MEM32(esp + 0x18)); /* 0x100018B9: fld dword ptr [esp + 0x18] */
    edx = MEM32(0x1050D020); /* 0x100018BD: mov edx, dword ptr [0x1000d020] */
    { float _v = (float)fp_pop(); *(float*)ADDR(edx + 0x4C) = _v; } /* 0x100018C3: fstp dword ptr [edx + 0x4c] */
    fp_push(*(float*)&MEM32(esp + 0x18)); /* 0x100018C6: fld dword ptr [esp + 0x18] */
    eax = MEM32(0x1050D020); /* 0x100018CA: mov eax, dword ptr [0x1000d020] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x48) = _v; } /* 0x100018CF: fstp dword ptr [eax + 0x48] */
    fp_push(*(float*)&MEM32(esp + 0x18)); /* 0x100018D2: fld dword ptr [esp + 0x18] */
    ecx = MEM32(0x1050D020); /* 0x100018D6: mov ecx, dword ptr [0x1000d020] */
    { float _v = (float)fp_pop(); *(float*)ADDR(ecx + 0x6C) = _v; } /* 0x100018DC: fstp dword ptr [ecx + 0x6c] */
    fp_push(*(float*)&MEM32(esp + 0x18)); /* 0x100018DF: fld dword ptr [esp + 0x18] */
    edx = MEM32(0x1050D020); /* 0x100018E3: mov edx, dword ptr [0x1000d020] */
    { float _v = (float)fp_pop(); *(float*)ADDR(edx + 0x68) = _v; } /* 0x100018E9: fstp dword ptr [edx + 0x68] */
    ecx = MEM32(0x1050D020); /* 0x100018EC: mov ecx, dword ptr [0x1000d020] */
    eax = MEM32(edi + 0x2D3D4); /* 0x100018F2: mov eax, dword ptr [edi + 0x2d3d4] */
    MEM32(ecx + 0x10) = eax; /* 0x100018F8: mov dword ptr [ecx + 0x10], eax */
    eax = MEM32(0x1050D020); /* 0x100018FB: mov eax, dword ptr [0x1000d020] */
    edx = MEM32(edi + 0x2D3D4); /* 0x10001900: mov edx, dword ptr [edi + 0x2d3d4] */
    MEM32(eax + 0x30) = edx; /* 0x10001906: mov dword ptr [eax + 0x30], edx */
    edx = MEM32(0x1050D020); /* 0x10001909: mov edx, dword ptr [0x1000d020] */
    ecx = MEM32(edi + 0x2D3D4); /* 0x1000190F: mov ecx, dword ptr [edi + 0x2d3d4] */
    MEM32(edx + 0x50) = ecx; /* 0x10001915: mov dword ptr [edx + 0x50], ecx */
    ecx = MEM32(0x1050D020); /* 0x10001918: mov ecx, dword ptr [0x1000d020] */
    eax = MEM32(edi + 0x2D3D4); /* 0x1000191E: mov eax, dword ptr [edi + 0x2d3d4] */
    MEM32(ecx + 0x70) = eax; /* 0x10001924: mov dword ptr [ecx + 0x70], eax */
    eax = MEM32(edi + 0x2D3F8); /* 0x10001927: mov eax, dword ptr [edi + 0x2d3f8] */
    /* test eax, eax */ /* 0x1000192D: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    eax = 0xFF000000u; /* 0x1000192F: mov eax, 0xff000000 */
    if (TEST_NZ(_flag_a, _flag_b)) goto L_1000193C; /* 0x10001934: jne 0x1000193c */

L_10001936:
    eax = MEM32(edi + 0x2D3D8); /* 0x10001936: mov eax, dword ptr [edi + 0x2d3d8] */

L_1000193C:
    edx = MEM32(0x1050D020); /* 0x1000193C: mov edx, dword ptr [0x1000d020] */
    fp_push(_st[3]); /* 0x10001942: fld st(3) */
    MEM32(edx + 0x14) = eax; /* 0x10001944: mov dword ptr [edx + 0x14], eax */
    ecx = MEM32(0x1050D020); /* 0x10001947: mov ecx, dword ptr [0x1000d020] */
    MEM32(ecx + 0x34) = eax; /* 0x1000194D: mov dword ptr [ecx + 0x34], eax */
    edx = MEM32(0x1050D020); /* 0x10001950: mov edx, dword ptr [0x1000d020] */
    MEM32(edx + 0x54) = eax; /* 0x10001956: mov dword ptr [edx + 0x54], eax */
    ecx = MEM32(0x1050D020); /* 0x10001959: mov ecx, dword ptr [0x1000d020] */
    MEM32(ecx + 0x74) = eax; /* 0x1000195F: mov dword ptr [ecx + 0x74], eax */
    edx = MEM32(0x1050D020); /* 0x10001962: mov edx, dword ptr [0x1000d020] */
    { float _v = (float)fp_pop(); *(float*)ADDR(edx + 0x18) = _v; } /* 0x10001968: fstp dword ptr [edx + 0x18] */
    eax = MEM32(0x1050D020); /* 0x1000196B: mov eax, dword ptr [0x1000d020] */
    fp_push(_st[1]); /* 0x10001970: fld st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x1C) = _v; } /* 0x10001972: fstp dword ptr [eax + 0x1c] */
    ecx = MEM32(0x1050D020); /* 0x10001975: mov ecx, dword ptr [0x1000d020] */
    fp_push(_st[2]); /* 0x1000197B: fld st(2) */
    { float _v = (float)fp_pop(); *(float*)ADDR(ecx + 0x38) = _v; } /* 0x1000197D: fstp dword ptr [ecx + 0x38] */
    edx = MEM32(0x1050D020); /* 0x10001980: mov edx, dword ptr [0x1000d020] */
    fp_xch(1); /* 0x10001986: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(edx + 0x3C) = _v; } /* 0x10001988: fstp dword ptr [edx + 0x3c] */
    eax = MEM32(0x1050D020); /* 0x1000198B: mov eax, dword ptr [0x1000d020] */
    fp_xch(1); /* 0x10001990: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x58) = _v; } /* 0x10001992: fstp dword ptr [eax + 0x58] */
    ecx = MEM32(0x1050D020); /* 0x10001995: mov ecx, dword ptr [0x1000d020] */
    fp_push(_st[0]); /* 0x1000199B: fld st(0) */
    { float _v = (float)fp_pop(); *(float*)ADDR(ecx + 0x5C) = _v; } /* 0x1000199D: fstp dword ptr [ecx + 0x5c] */
    edx = MEM32(0x1050D020); /* 0x100019A0: mov edx, dword ptr [0x1000d020] */
    fp_xch(1); /* 0x100019A6: fxch st(1) */
    { float _v = (float)fp_pop(); *(float*)ADDR(edx + 0x78) = _v; } /* 0x100019A8: fstp dword ptr [edx + 0x78] */
    eax = MEM32(0x1050D020); /* 0x100019AB: mov eax, dword ptr [0x1000d020] */
    { float _v = (float)fp_pop(); *(float*)ADDR(eax + 0x7C) = _v; } /* 0x100019B0: fstp dword ptr [eax + 0x7c] */
    RECOMP_CALL(sub_10001360); /* 0x100019B3: call 0x10001360 */
    RECOMP_FLAGS_IN();
    RECOMP_CALL(sub_10001300); /* 0x100019B8: call 0x10001300 */
    RECOMP_FLAGS_IN();
    /* test MEM8(edi + 0x2D40C), 2 */ /* 0x100019BD: test byte ptr [edi + 0x2d40c], 2 */
    _flag_a = (uint32_t)(MEM8(edi + 0x2D40C)) << 24; _flag_b = (uint32_t)(2) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_100019E4; /* 0x100019C4: je 0x100019e4 */

L_100019C6:
    eax = MEM32(0x1050F1F0); /* 0x100019C6: mov eax, dword ptr [0x1000f1f0] */
    PUSH32(esp, 1); /* 0x100019CB: push 1 */
    PUSH32(esp, 0xEu); /* 0x100019CD: push 0xe */
    PUSH32(esp, eax); /* 0x100019CF: push eax */
    ecx = MEM32(eax); /* 0x100019D0: mov ecx, dword ptr [eax] */
    RECOMP_ICALL(MEM32(ecx + 0x58)); /* 0x100019D2: call dword ptr [ecx + 0x58] */
    RECOMP_FLAGS_IN();
    edi = POP32_VAL(esp); /* 0x100019D5: pop edi */
    esi = POP32_VAL(esp); /* 0x100019D6: pop esi */
    ebp = POP32_VAL(esp); /* 0x100019D7: pop ebp */
    ebx = POP32_VAL(esp); /* 0x100019D8: pop ebx */
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x100019D9: ret  */

L_100019DA:
    PUSH32(esp, edi); /* 0x100019DA: push edi */
    PUSH32(esp, esi); /* 0x100019DB: push esi */
    RECOMP_CALL(sub_10006420); /* 0x100019DC: call 0x10006420 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x100019E1: add esp, 8 */
    _flag_k = FK_ADD;

L_100019E4:
    edi = POP32_VAL(esp); /* 0x100019E4: pop edi */
    esi = POP32_VAL(esp); /* 0x100019E5: pop esi */
    ebp = POP32_VAL(esp); /* 0x100019E6: pop ebp */
    ebx = POP32_VAL(esp); /* 0x100019E7: pop ebx */
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x100019E8: ret  */

}
