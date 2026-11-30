#define RECOMP_GENERATED_CODE
#include "recomp_types.h"
#include "recomp_funcs.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
static uint32_t c7_pool_size(uint32_t old) {
    const uint32_t extra=32u*1024u*1024u;
    if(old>UINT32_MAX-extra) abort();
    uint32_t size=old+extra;
    fprintf(stderr,"[108C7] POOL0 original=%u expanded=%u\n",old,size);
    return size;
}
static void c7_check_scaler(void) {
    uint32_t w=MEM32(esp+4), h=MEM32(esp+8);
    if(w>8192 || h>8192) { fprintf(stderr,"[108C7] SCALER invalid dimensions %ux%u\n",w,h); abort(); }
    if(w>2048 || h>2048) {
        static int once;
        if(!once++) fprintf(stderr,"[108C7] SCALER %ux%u tables=8192+8192\n",w,h);
    }
}
void sub_0045EF70(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x0045EF70u);

L_0045EF70:
    eax = MEM32(esp + 0x4); /* 0x0045EF70: mov eax, dword ptr [esp + 4] */
    PUSH32(esp, 0); /* 0x0045EF74: push 0 */
    PUSH32(esp, 1); /* 0x0045EF76: push 1 */
    PUSH32(esp, 0x000186A0u); /* 0x0045EF78: push 0x186a0 */
    eax = c7_pool_size(eax);
    PUSH32(esp, eax); /* 0x0045EF7D: push eax */
    SET_LO8(eax, MEM8(0x4A6294)); /* 0x0045EF7E: mov al, byte ptr [0x4a6294] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    ecx = 0; /* 0x0045EF83: xor ecx, ecx */
    _cf = 0;
    _flag_k = FK_TEST;
    SET_LO8(ecx, LO8(eax)); /* 0x0045EF85: mov cl, al */
    edx = MEM32(ecx * 4 + 0x5B8C00); /* 0x0045EF87: mov edx, dword ptr [ecx*4 + 0x5b8c00] */
    PUSH32(esp, edx); /* 0x0045EF8E: push edx */
    PUSH32(esp, eax); /* 0x0045EF8F: push eax */
    PUSH32(esp, 0); /* 0x0045EF90: push 0 */
    RECOMP_CALL(sub_00443420); /* 0x0045EF92: call 0x443420 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x1Cu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x1Cu; /* 0x0045EF97: add esp, 0x1c */
    _flag_k = FK_ADD;
    MEM8(0x5C4088) = (uint8_t)(0); /* 0x0045EF9A: mov byte ptr [0x5c4088], 0 */
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x0045EFA1: ret  */

}

void sub_0045EFF0(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x0045EFF0u);

L_0045EFF0:
    SET_LO8(eax, MEM8(0x5C4088)); /* 0x0045EFF0: mov al, byte ptr [0x5c4088] */
    SET_LO8(ecx, MEM8(0x4A6294)); /* 0x0045EFF5: mov cl, byte ptr [0x4a6294] */
    PUSH32(esp, esi); /* 0x0045EFFB: push esi */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    esi = 0; /* 0x0045EFFC: xor esi, esi */
    _cf = 0;
    _flag_k = FK_TEST;
    PUSH32(esp, edi); /* 0x0045EFFE: push edi */
    PUSH32(esp, esi); /* 0x0045EFFF: push esi */
    PUSH32(esp, eax); /* 0x0045F000: push eax */
    PUSH32(esp, ecx); /* 0x0045F001: push ecx */
    RECOMP_CALL(sub_00444360); /* 0x0045F002: call 0x444360 */
    RECOMP_FLAGS_IN();
    SET_LO8(eax, MEM8(0x565E60)); /* 0x0045F007: mov al, byte ptr [0x565e60] */
    edi = MEM32(esp + 0x18); /* 0x0045F00C: mov edi, dword ptr [esp + 0x18] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0045F010: add esp, 0xc */
    _flag_k = FK_ADD;
    /* test LO8(eax), LO8(eax) */ /* 0x0045F013: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_NZ(_flag_a, _flag_b)) goto L_0045F027; /* 0x0045F015: jne 0x45f027 */

L_0045F017:
    PUSH32(esp, esi); /* 0x0045F017: push esi */
    PUSH32(esp, edi); /* 0x0045F018: push edi */
    RECOMP_CALL(sub_00444120); /* 0x0045F019: call 0x444120 */
    RECOMP_FLAGS_IN();
    esi = eax; /* 0x0045F01E: mov esi, eax */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x0045F020: add esp, 8 */
    _flag_k = FK_ADD;
    /* test esi, esi */ /* 0x0045F023: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_0045F04A; /* 0x0045F025: jne 0x45f04a */

L_0045F027:
    SET_LO8(edx, MEM8(0x4A6294)); /* 0x0045F027: mov dl, byte ptr [0x4a6294] */
    PUSH32(esp, 0); /* 0x0045F02D: push 0 */
    PUSH32(esp, 0xFFu); /* 0x0045F02F: push 0xff */
    PUSH32(esp, 0xFFu); /* 0x0045F034: push 0xff */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x0045F039: push -1 */
    PUSH32(esp, 6); /* 0x0045F03B: push 6 */
    PUSH32(esp, 0); /* 0x0045F03D: push 0 */
    PUSH32(esp, edx); /* 0x0045F03F: push edx */
    PUSH32(esp, 5); /* 0x0045F040: push 5 */
    RECOMP_CALL(sub_00402AE0); /* 0x0045F042: call 0x402ae0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x0045F047: add esp, 0x20 */
    _flag_k = FK_ADD;

L_0045F04A:
    if(!esi && edi) { fprintf(stderr,"[108C7] ALLOC FAILED bytes=%u\n",(unsigned)edi); abort(); }
    ecx = edi; /* 0x0045F04A: mov ecx, edi */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0045F04C: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    edx = ecx; /* 0x0045F04E: mov edx, ecx */
    edi = esi; /* 0x0045F050: mov edi, esi */
    if (2u) _cf = (((ecx) >> 1) & 1u); /* 0x0045F052: shr ecx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ecx >> 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 2u; /* 0x0045F052: shr ecx, 2 */
    { uint32_t _n = ecx, _b = _n * 4u; /* 0x0045F055: rep stosd dword ptr es:[edi], eax */ if (_df > 0) { MEMSET32((void*)ADDR(edi), eax, _n); edi += _b; } else { MEMSET32((void*)ADDR(edi - _b + 4u), eax, _n); edi -= _b; } ecx = 0; }
    ecx = edx; /* 0x0045F057: mov ecx, edx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    ecx = ecx & 3; /* 0x0045F059: and ecx, 3 */
    _cf = 0;
    _flag_k = FK_TEST;
    { uint32_t _n = ecx, _b = _n * 1u; /* 0x0045F05C: rep stosb byte ptr es:[edi], al */ if (_df > 0) { memset((void*)ADDR(edi), LO8(eax), _n); edi += _b; } else { memset((void*)ADDR(edi - _b + 1u), LO8(eax), _n); edi -= _b; } ecx = 0; }
    eax = esi; /* 0x0045F05E: mov eax, esi */
    edi = POP32_VAL(esp); /* 0x0045F060: pop edi */
    esi = POP32_VAL(esp); /* 0x0045F061: pop esi */
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x0045F062: ret  */

}

void sub_0042CCA0(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x0042CCA0u);

L_0042CCA0:
    c7_check_scaler();
    eax = 0x10008u; /* 0x0042CCA0: mov eax, 0x4008 */
    RECOMP_CALL(sub_00461280); /* 0x0042CCA5: call 0x461280 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(esp + 0x10014); /* 0x0042CCAA: mov ecx, dword ptr [esp + 0x4014] */
    PUSH32(esp, ebx); /* 0x0042CCB1: push ebx */
    ebx = MEM32(esp + 0x10020); /* 0x0042CCB2: mov ebx, dword ptr [esp + 0x4020] */
    PUSH32(esp, ebp); /* 0x0042CCB9: push ebp */
    ebp = MEM32(esp + 0x10014); /* 0x0042CCBA: mov ebp, dword ptr [esp + 0x4014] */
    /* test ebp, ebp */ /* 0x0042CCC1: test ebp, ebp */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(ebp);
    _cf = 0;
    _flag_k = FK_TEST;
    PUSH32(esp, esi); /* 0x0042CCC3: push esi */
    PUSH32(esp, edi); /* 0x0042CCC4: push edi */
    if (TEST_LE(_flag_a, _flag_b)) goto L_0042CCE7; /* 0x0042CCC5: jle 0x42cce7 */

L_0042CCC7:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    esi = 0; /* 0x0042CCC7: xor esi, esi */
    _cf = 0;
    _flag_k = FK_TEST;
    edi = esp + 0x8018; /* 0x0042CCC9: lea edi, [esp + 0x2018] */
    MEM32(esp + 0x10) = ebp; /* 0x0042CCD0: mov dword ptr [esp + 0x10], ebp */

L_0042CCD4:
    eax = esi; /* 0x0042CCD4: mov eax, esi */
    edx = ((int32_t)eax < 0) ? 0xFFFFFFFFu : 0; /* 0x0042CCD6: cdq  */
    { int64_t _dividend = ((int64_t)(int32_t)edx << 32) | eax; int32_t _dv = (int32_t)ebp; /* 0x0042CCD7: idiv ebp */
      if (_dv && !(_dv == -1 && _dividend == INT64_MIN)) { eax = (uint32_t)((int32_t)(_dividend / _dv)); edx = (uint32_t)((int32_t)(_dividend % _dv)); }
      else { eax = 0; edx = 0; } }
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(ebx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + ebx; /* 0x0042CCD9: add esi, ebx */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    edi = edi + 4; /* 0x0042CCDB: add edi, 4 */
    _flag_k = FK_ADD;
    MEM32(edi + (-0x4)) = eax; /* 0x0042CCDE: mov dword ptr [edi - 4], eax */
    _flag_a = (uint32_t)(MEM32(esp + 0x10)); _flag_b = (uint32_t)(1);
    MEM32(esp + 0x10) = MEM32(esp + 0x10) - 1; /* 0x0042CCE1: dec dword ptr [esp + 0x10] */
    _flag_k = FK_DEC;
    if (/* dec result */ CMP_NE(_flag_a, _flag_b)) goto L_0042CCD4; /* 0x0042CCE5: jne 0x42ccd4 */

L_0042CCE7:
    eax = MEM32(esp + 0x10020); /* 0x0042CCE7: mov eax, dword ptr [esp + 0x4020] */
    /* test eax, eax */ /* 0x0042CCEE: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_LE(_flag_a, _flag_b)) goto L_0042CD8F; /* 0x0042CCF0: jle 0x42cd8f */

L_0042CCF6:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    esi = 0; /* 0x0042CCF6: xor esi, esi */
    _cf = 0;
    _flag_k = FK_TEST;
    edi = esp + 0x18; /* 0x0042CCF8: lea edi, [esp + 0x18] */
    MEM32(esp + 0x10) = eax; /* 0x0042CCFC: mov dword ptr [esp + 0x10], eax */

L_0042CD00:
    eax = esi; /* 0x0042CD00: mov eax, esi */
    edx = ((int32_t)eax < 0) ? 0xFFFFFFFFu : 0; /* 0x0042CD02: cdq  */
    { int64_t _dividend = ((int64_t)(int32_t)edx << 32) | eax; int32_t _dv = (int32_t)MEM32(esp + 0x10020); /* 0x0042CD03: idiv dword ptr [esp + 0x4020] */
      if (_dv && !(_dv == -1 && _dividend == INT64_MIN)) { eax = (uint32_t)((int32_t)(_dividend / _dv)); edx = (uint32_t)((int32_t)(_dividend % _dv)); }
      else { eax = 0; edx = 0; } }
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(MEM32(esp + 0x10030));
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + MEM32(esp + 0x10030); /* 0x0042CD0A: add esi, dword ptr [esp + 0x4030] */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    edi = edi + 4; /* 0x0042CD11: add edi, 4 */
    _flag_k = FK_ADD;
    eax = (uint32_t)((int32_t)eax * (int32_t)ebx); /* 0x0042CD14: imul eax, ebx */
    MEM32(edi + (-0x4)) = eax; /* 0x0042CD17: mov dword ptr [edi - 4], eax */
    _flag_a = (uint32_t)(MEM32(esp + 0x10)); _flag_b = (uint32_t)(1);
    MEM32(esp + 0x10) = MEM32(esp + 0x10) - 1; /* 0x0042CD1A: dec dword ptr [esp + 0x10] */
    _flag_k = FK_DEC;
    if (/* dec result */ CMP_NE(_flag_a, _flag_b)) goto L_0042CD00; /* 0x0042CD1E: jne 0x42cd00 */

L_0042CD20:
    eax = MEM32(esp + 0x10020); /* 0x0042CD20: mov eax, dword ptr [esp + 0x4020] */
    /* test eax, eax */ /* 0x0042CD27: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    ebp = MEM32(esp + 0x1001c); /* 0x0042CD29: mov ebp, dword ptr [esp + 0x401c] */
    if (TEST_LE(_flag_a, _flag_b)) goto L_0042CD8F; /* 0x0042CD30: jle 0x42cd8f */

L_0042CD32:
    edi = MEM32(esp + 0x10034); /* 0x0042CD32: mov edi, dword ptr [esp + 0x4034] */
    edx = esp + 0x18; /* 0x0042CD39: lea edx, [esp + 0x18] */
    MEM32(esp + 0x10) = edx; /* 0x0042CD3D: mov dword ptr [esp + 0x10], edx */
    MEM32(esp + 0x14) = eax; /* 0x0042CD41: mov dword ptr [esp + 0x14], eax */

L_0042CD45:
    /* test ebp, ebp */ /* 0x0042CD45: test ebp, ebp */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(ebp);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_LE(_flag_a, _flag_b)) goto L_0042CD6D; /* 0x0042CD47: jle 0x42cd6d */

L_0042CD49:
    eax = MEM32(esp + 0x10); /* 0x0042CD49: mov eax, dword ptr [esp + 0x10] */
    esi = MEM32(eax); /* 0x0042CD4D: mov esi, dword ptr [eax] */
    eax = esp + 0x8018; /* 0x0042CD4F: lea eax, [esp + 0x2018] */
    edx = ebp; /* 0x0042CD56: mov edx, ebp */

L_0042CD58:
    ebx = esi; /* 0x0042CD58: mov ebx, esi */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(MEM32(eax));
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ebx = ebx + MEM32(eax); /* 0x0042CD5A: add ebx, dword ptr [eax] */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(2);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ecx = ecx + 2; /* 0x0042CD5C: add ecx, 2 */
    _flag_k = FK_ADD;
    SET_LO16(ebx, MEM16(edi + ebx * 2)); /* 0x0042CD5F: mov bx, word ptr [edi + ebx*2] */
    MEM16(ecx + (-0x2)) = (uint16_t)(LO16(ebx)); /* 0x0042CD63: mov word ptr [ecx - 2], bx */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    eax = eax + 4; /* 0x0042CD67: add eax, 4 */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(1);
    edx = edx - 1; /* 0x0042CD6A: dec edx */
    _flag_k = FK_DEC;
    if (/* dec result */ CMP_NE(_flag_a, _flag_b)) goto L_0042CD58; /* 0x0042CD6B: jne 0x42cd58 */

L_0042CD6D:
    edx = MEM32(esp + 0x10028); /* 0x0042CD6D: mov edx, dword ptr [esp + 0x4028] */
    eax = MEM32(esp + 0x14); /* 0x0042CD74: mov eax, dword ptr [esp + 0x14] */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(ebp);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edx = edx - ebp; /* 0x0042CD78: sub edx, ebp */
    _flag_k = FK_CMP;
    ecx = ecx + edx * 2; /* 0x0042CD7A: lea ecx, [ecx + edx*2] */
    edx = MEM32(esp + 0x10); /* 0x0042CD7D: mov edx, dword ptr [esp + 0x10] */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    edx = edx + 4; /* 0x0042CD81: add edx, 4 */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(1);
    eax = eax - 1; /* 0x0042CD84: dec eax */
    _flag_k = FK_DEC;
    MEM32(esp + 0x10) = edx; /* 0x0042CD85: mov dword ptr [esp + 0x10], edx */
    MEM32(esp + 0x14) = eax; /* 0x0042CD89: mov dword ptr [esp + 0x14], eax */
    if (/* dec result */ CMP_NE(_flag_a, _flag_b)) goto L_0042CD45; /* 0x0042CD8D: jne 0x42cd45 */

L_0042CD8F:
    edi = POP32_VAL(esp); /* 0x0042CD8F: pop edi */
    esi = POP32_VAL(esp); /* 0x0042CD90: pop esi */
    ebp = POP32_VAL(esp); /* 0x0042CD91: pop ebp */
    ebx = POP32_VAL(esp); /* 0x0042CD92: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10008u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10008u; /* 0x0042CD93: add esp, 0x4008 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x0042CD99: ret  */

}
