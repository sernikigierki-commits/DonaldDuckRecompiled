
#define RECOMP_GENERATED_CODE
#include "recomp_types.h"
#include "recomp_funcs.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
static uint32_t loc103l7_selection(uint32_t requested);
static void persist119u(void);
static void r114_apply_ini(uint32_t buffer);
extern uint32_t res108_label(uint32_t,uint32_t);



/* 114H: build the new archive pair before publishing it. Native CRT/allocator only. */
extern void sub_00496CB0(void);
extern void sub_00496F40(void);
extern void sub_00428130(void);
static int h114_begin(void);
static uint32_t h114_storage(void);
static void h114_commit(void);
static void h114_abort(void);
static int h114_reload_pending;
#define H114_SYNC(ok) do { \
  int hplan=h114_begin(); \
  if(hplan<0){(ok)=0;} \
  if(hplan==1){ \
    uint32_t hs=h114_storage(); \
    if(!hs){h114_abort();(ok)=0;} else { \
      uint32_t ha=eax,hb=ebx,hc=ecx,hd=edx,hsi=esi,hdi=edi,hbp=ebp,hsp=esp; \
      uint32_t hfa=_flag_a,hfb=_flag_b,hfk=_flag_k,hcf=_cf; int hdf=_df,hfc=_fpu_cmp; \
      uint32_t ht=0,hv=0,hot=MEM32(0x4A964Cu),hov=MEM32(0x565E84u); \
      PUSH32(esp,hs); RECOMP_CALL(sub_00496CB0); RECOMP_FLAGS_IN(); esp+=4; ht=eax; \
      if(ht){PUSH32(esp,hs+32u); RECOMP_CALL(sub_00496CB0); RECOMP_FLAGS_IN(); esp+=4; hv=eax;} \
      if(ht&&hv){ \
        MEM32(0x4A964Cu)=ht; MEM32(0x565E84u)=hv; h114_commit(); \
        h114_reload_pending=1; \
        fprintf(stderr,"[114H] CNT_COMMIT old=%08x/%08x new=%08x/%08x\n",hot,hov,ht,hv); \
      }else{ \
        hot=ht; hov=hv; h114_abort(); (ok)=0; \
        fprintf(stderr,"[114H] CNT_ROLLBACK\n"); \
      } \
      if(hot){MEM32(hs+64u)=hot;PUSH32(esp,hs+64u);RECOMP_CALL(sub_00496F40);RECOMP_FLAGS_IN();esp+=4;} \
      if(hov){MEM32(hs+68u)=hov;PUSH32(esp,hs+68u);RECOMP_CALL(sub_00496F40);RECOMP_FLAGS_IN();esp+=4;} \
      eax=ha;ebx=hb;ecx=hc;edx=hd;esi=hsi;edi=hdi;ebp=hbp;esp=hsp; \
      _flag_a=hfa;_flag_b=hfb;_flag_k=hfk;_cf=hcf;_df=hdf;_fpu_cmp=hfc; \
    } \
  } \
}while(0)
/* Use the engine's own ReloadTextures entry, not an SDL restart. */
#define H114_RELOAD() do { \
 if(h114_reload_pending){ \
  uint32_t ha=eax,hb=ebx,hc=ecx,hd=edx,hsi=esi,hdi=edi,hbp=ebp,hsp=esp; \
  uint32_t hfa=_flag_a,hfb=_flag_b,hfk=_flag_k,hcf=_cf;int hdf=_df,hfc=_fpu_cmp; \
  h114_reload_pending=0; \
  fprintf(stderr,"[114H] RELOAD_TEXTURES_BEGIN\n"); \
  RECOMP_CALL(sub_00428130); RECOMP_FLAGS_IN(); \
  fprintf(stderr,"[114H] RELOAD_TEXTURES_END\n"); \
  eax=ha;ebx=hb;ecx=hc;edx=hd;esi=hsi;edi=hdi;ebp=hbp;esp=hsp; \
  _flag_a=hfa;_flag_b=hfb;_flag_k=hfk;_cf=hcf;_df=hdf;_fpu_cmp=hfc; \
 } \
}while(0)

static int h114_old_choice(void);
static unsigned h114_revert(int);
void sub_00403A20(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x00403A20u);

L_00403A20:
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x490u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esp = esp - 0x490u; /* 0x00403A20: sub esp, 0x490 */
    _flag_k = FK_CMP;
    PUSH32(esp, ebx); /* 0x00403A26: push ebx */
    PUSH32(esp, ebp); /* 0x00403A27: push ebp */
    PUSH32(esp, esi); /* 0x00403A28: push esi */
    PUSH32(esp, edi); /* 0x00403A29: push edi */
    RECOMP_CALL(sub_0044BE30); /* 0x00403A2A: call 0x44be30 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    edi = 0; /* 0x00403A2F: xor edi, edi */
    _cf = 0;
    _flag_k = FK_TEST;
    PUSH32(esp, edi); /* 0x00403A31: push edi */
    RECOMP_CALL(sub_00406F90); /* 0x00403A32: call 0x406f90 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00403A37: add esp, 4 */
    _flag_k = FK_ADD;
    MEM8(0x5B1C88) = (uint8_t)(0); /* 0x00403A3A: mov byte ptr [0x5b1c88], 0 */
    PUSH32(esp, edi); /* 0x00403A41: push edi */
    PUSH32(esp, edi); /* 0x00403A42: push edi */
    RECOMP_CALL(sub_00401350); /* 0x00403A43: call 0x401350 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00403A48: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, eax); /* 0x00403A4B: push eax */
    RECOMP_CALL(sub_004220E0); /* 0x00403A4C: call 0x4220e0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00403A51: add esp, 8 */
    _flag_k = FK_ADD;
    MEM32(0x4A9648) = edi; /* 0x00403A54: mov dword ptr [0x4a9648], edi */
    MEM8(0x567298) = (uint8_t)(0); /* 0x00403A5A: mov byte ptr [0x567298], 0 */
    RECOMP_CALL(sub_004505C0); /* 0x00403A61: call 0x4505c0 */
    RECOMP_FLAGS_IN();
    /* cmp LO8(eax), 1 */ /* 0x00403A66: cmp al, 1 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(1) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_00403A88; /* 0x00403A68: jne 0x403a88 */

L_00403A6A:
    PUSH32(esp, 2); /* 0x00403A6A: push 2 */
    RECOMP_CALL(sub_00450940); /* 0x00403A6C: call 0x450940 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00403A71: add esp, 4 */
    _flag_k = FK_ADD;
    MEM32(0x562428) = 2; /* 0x00403A74: mov dword ptr [0x562428], 2 */
    PUSH32(esp, 1); /* 0x00403A7E: push 1 */
    RECOMP_CALL(sub_00451A10); /* 0x00403A80: call 0x451a10 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00403A85: add esp, 4 */
    _flag_k = FK_ADD;

L_00403A88:
    RECOMP_CALL(sub_004505C0); /* 0x00403A88: call 0x4505c0 */
    RECOMP_FLAGS_IN();
    /* cmp LO8(eax), 1 */ /* 0x00403A8D: cmp al, 1 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(1) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_00403AB3; /* 0x00403A8F: jne 0x403ab3 */

L_00403A91:
    PUSH32(esp, 1); /* 0x00403A91: push 1 */
    RECOMP_CALL(sub_00451A10); /* 0x00403A93: call 0x451a10 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00403A98: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, 0xFFFFu); /* 0x00403A9B: push 0xffff */
    RECOMP_CALL(sub_00451A10); /* 0x00403AA0: call 0x451a10 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00403AA5: add esp, 4 */
    _flag_k = FK_ADD;
    RECOMP_CALL(sub_004505E0); /* 0x00403AA8: call 0x4505e0 */
    RECOMP_FLAGS_IN();
    MEM32(0x562428) = edi; /* 0x00403AAD: mov dword ptr [0x562428], edi */

L_00403AB3:
    { int h_ok=1; H114_SYNC(h_ok); if(!h_ok)fprintf(stderr,"[114H] LEVEL_SWITCH_FAILED\n"); }
    H114_RELOAD();
    RECOMP_CALL(sub_004050D0); /* 0x00403AB3: call 0x4050d0 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x00403AB8: push eax */
    RECOMP_CALL(sub_004050D0); /* 0x00403AB9: call 0x4050d0 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x00403ABE: push eax */
    RECOMP_CALL(sub_00496140); /* 0x00403ABF: call 0x496140 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x00403AC4: push eax */
    eax = esp + 0x2C; /* 0x00403AC5: lea eax, [esp + 0x2c] */
    PUSH32(esp, 0x004A13DCu); /* 0x00403AC9: push 0x4a13dc */
    PUSH32(esp, eax); /* 0x00403ACE: push eax */
    RECOMP_CALL(sub_004610AE); /* 0x00403ACF: call 0x4610ae */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00403AD4: add esp, 0x14 */
    _flag_k = FK_ADD;
    ecx = esp + 0x20; /* 0x00403AD7: lea ecx, [esp + 0x20] */
    PUSH32(esp, ecx); /* 0x00403ADB: push ecx */
    RECOMP_CALL(sub_00424160); /* 0x00403ADC: call 0x424160 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00403AE1: add esp, 4 */
    _flag_k = FK_ADD;
    RECOMP_CALL(sub_004050D0); /* 0x00403AE4: call 0x4050d0 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x00403AE9: push eax */
    RECOMP_CALL(sub_004050D0); /* 0x00403AEA: call 0x4050d0 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x00403AEF: push eax */
    RECOMP_CALL(sub_00496140); /* 0x00403AF0: call 0x496140 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x00403AF5: push eax */
    edx = esp + 0x2A4; /* 0x00403AF6: lea edx, [esp + 0x2a4] */
    PUSH32(esp, 0x004A13CCu); /* 0x00403AFD: push 0x4a13cc */
    PUSH32(esp, edx); /* 0x00403B02: push edx */
    RECOMP_CALL(sub_004610AE); /* 0x00403B03: call 0x4610ae */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00403B08: add esp, 0x14 */
    _flag_k = FK_ADD;
    RECOMP_CALL(sub_004505A0); /* 0x00403B0B: call 0x4505a0 */
    RECOMP_FLAGS_IN();
    /* cmp LO8(eax), 1 */ /* 0x00403B10: cmp al, 1 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(1) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_00404686; /* 0x00403B12: jne 0x404686 */

L_00403B18:
    RECOMP_CALL(sub_004050D0); /* 0x00403B18: call 0x4050d0 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x00403B1D: push eax */
    RECOMP_CALL(sub_0044ECC0); /* 0x00403B1E: call 0x44ecc0 */
    RECOMP_FLAGS_IN();
    SET_LO16(ecx, MEM16(0x5AE376)); /* 0x00403B23: mov cx, word ptr [0x5ae376] */
    SET_LO16(edx, MEM16(0x5AE374)); /* 0x00403B2A: mov dx, word ptr [0x5ae374] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00403B31: add esp, 4 */
    _flag_k = FK_ADD;
    SET_LO8(ebx, LO8(eax)); /* 0x00403B34: mov bl, al */
    eax = esp + 0x14; /* 0x00403B36: lea eax, [esp + 0x14] */
    MEM8(esp + 0x11) = (uint8_t)(LO8(ebx)); /* 0x00403B3A: mov byte ptr [esp + 0x11], bl */
    PUSH32(esp, eax); /* 0x00403B3E: push eax */
    PUSH32(esp, ecx); /* 0x00403B3F: push ecx */
    PUSH32(esp, edx); /* 0x00403B40: push edx */
    RECOMP_CALL(sub_00423270); /* 0x00403B41: call 0x423270 */
    RECOMP_FLAGS_IN();
    eax = MEM32(esp + 0x20); /* 0x00403B46: mov eax, dword ptr [esp + 0x20] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00403B4A: add esp, 0xc */
    _flag_k = FK_ADD;
    /* cmp eax, edi */ /* 0x00403B4D: cmp eax, edi */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_NE(_flag_a, _flag_b)) goto L_00403B93; /* 0x00403B4F: jne 0x403b93 */

L_00403B51:
    eax = esp + 0x14; /* 0x00403B51: lea eax, [esp + 0x14] */
    PUSH32(esp, 0x67u); /* 0x00403B55: push 0x67 */
    PUSH32(esp, eax); /* 0x00403B57: push eax */
    RECOMP_CALL(sub_004232A0); /* 0x00403B58: call 0x4232a0 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(esp + 0x1C); /* 0x00403B5D: mov ecx, dword ptr [esp + 0x1c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00403B61: add esp, 8 */
    _flag_k = FK_ADD;
    PUSH32(esp, 0x3F400000u); /* 0x00403B64: push 0x3f400000 */
    PUSH32(esp, 0x3FC00000u); /* 0x00403B69: push 0x3fc00000 */
    PUSH32(esp, ecx); /* 0x00403B6E: push ecx */
    RECOMP_CALL(sub_004231B0); /* 0x00403B6F: call 0x4231b0 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x20); /* 0x00403B74: mov edx, dword ptr [esp + 0x20] */
    SET_LO16(eax, MEM16(0x5AE376)); /* 0x00403B78: mov ax, word ptr [0x5ae376] */
    SET_LO16(ecx, MEM16(0x5AE374)); /* 0x00403B7E: mov cx, word ptr [0x5ae374] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00403B85: add esp, 0xc */
    _flag_k = FK_ADD;
    PUSH32(esp, edx); /* 0x00403B88: push edx */
    PUSH32(esp, eax); /* 0x00403B89: push eax */
    PUSH32(esp, ecx); /* 0x00403B8A: push ecx */
    RECOMP_CALL(sub_00423220); /* 0x00403B8B: call 0x423220 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00403B90: add esp, 0xc */
    _flag_k = FK_ADD;

L_00403B93:
    RECOMP_CALL(sub_0044E500); /* 0x00403B93: call 0x44e500 */
    RECOMP_FLAGS_IN();
    MEM32(0x5BF704) = edi; /* 0x00403B98: mov dword ptr [0x5bf704], edi */
    RECOMP_CALL(sub_004505B0); /* 0x00403B9E: call 0x4505b0 */
    RECOMP_FLAGS_IN();
    /* test LO8(eax), LO8(eax) */ /* 0x00403BA3: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_00403C5E; /* 0x00403BA5: je 0x403c5e */

L_00403BAB:
    SET_LO8(edx, MEM8(0x5AEEC2)); /* 0x00403BAB: mov dl, byte ptr [0x5aeec2] */
    SET_LO8(eax, MEM8(0x5BF630)); /* 0x00403BB1: mov al, byte ptr [0x5bf630] */
    _flag_a = (uint32_t)(LO8(edx)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    SET_LO8(edx, LO8(edx) - LO8(eax)); /* 0x00403BB6: sub dl, al */
    _flag_k = FK_NARROW(FK_CMP, 24);
    SET_LO8(eax, MEM8(0x5BF631)); /* 0x00403BB8: mov al, byte ptr [0x5bf631] */
    SET_LO8(ecx, 4); /* 0x00403BBD: mov cl, 4 */
    _flag_a = (uint32_t)(LO8(edx)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    SET_LO8(edx, LO8(edx) - LO8(eax)); /* 0x00403BBF: sub dl, al */
    _flag_k = FK_NARROW(FK_CMP, 24);
    _flag_a = (uint32_t)(LO8(ecx)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    SET_LO8(ecx, LO8(ecx) - LO8(eax)); /* 0x00403BC1: sub cl, al */
    _flag_k = FK_NARROW(FK_CMP, 24);
    MEM8(0x5BF630) = (uint8_t)(LO8(edx)); /* 0x00403BC3: mov byte ptr [0x5bf630], dl */
    MEM8(0x5BF631) = (uint8_t)(LO8(ecx)); /* 0x00403BC9: mov byte ptr [0x5bf631], cl */
    ecx = MEM32(0x5BEB30); /* 0x00403BCF: mov ecx, dword ptr [0x5beb30] */
    _flag_a = (uint32_t)((ecx ^ 0x075BD924u)); _flag_b = (uint32_t)((ecx ^ 0x075BD924u));
    ecx = ecx ^ 0x075BD924u; /* 0x00403BD5: xor ecx, 0x75bd924 */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = ecx; /* 0x00403BDB: mov eax, ecx */
    if (3u) _cf = (((eax) >> 29) & 1u); /* 0x00403BDD: shl eax, 3 */
    if (3u) { _flag_a = recomp_flags_pack((eax << 3u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 3u; /* 0x00403BDD: shl eax, 3 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    eax = eax - ecx; /* 0x00403BE0: sub eax, ecx */
    _flag_k = FK_CMP;
    eax = eax + eax * 4; /* 0x00403BE2: lea eax, [eax + eax*4] */
    eax = eax + eax * 4; /* 0x00403BE5: lea eax, [eax + eax*4] */
    if (4u) _cf = (((eax) >> 28) & 1u); /* 0x00403BE8: shl eax, 4 */
    if (4u) { _flag_a = recomp_flags_pack((eax << 4u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 4u; /* 0x00403BE8: shl eax, 4 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    eax = eax + ecx; /* 0x00403BEB: add eax, ecx */
    _flag_k = FK_ADD;
    edx = eax + eax * 2; /* 0x00403BED: lea edx, [eax + eax*2] */
    eax = 0x834E0B5Fu; /* 0x00403BF0: mov eax, 0x834e0b5f */
    esi = ecx + edx * 2; /* 0x00403BF5: lea esi, [ecx + edx*2] */
    { int64_t _r = (int64_t)(int32_t)eax * (int32_t)(ecx); /* 0x00403BF8: imul ecx */
      eax = (uint32_t)_r; edx = (uint32_t)(_r >> 32); uint32_t _ov = _r != (int32_t)_r;
      _flag_k = FK_EFLAGS; _flag_a = _ov ? 0x801u : 0u; _flag_b = 0; _cf = _ov; }
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    edx = edx + ecx; /* 0x00403BFA: add edx, ecx */
    _flag_k = FK_ADD;
    if (16u) _cf = (((edx) >> 15) & 1u); /* 0x00403BFC: sar edx, 0x10 */
    if (16u) { _flag_a = recomp_flags_pack(((uint32_t)((int32_t)edx >> 16u)), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    edx = (uint32_t)((int32_t)edx >> 16u);
    eax = edx; /* 0x00403BFF: mov eax, edx */
    if (31u) _cf = (((eax) >> 30) & 1u); /* 0x00403C01: shr eax, 0x1f */
    if (31u) { _flag_a = recomp_flags_pack((eax >> 31u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax >> 31u; /* 0x00403C01: shr eax, 0x1f */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    edx = edx + eax; /* 0x00403C04: add edx, eax */
    _flag_k = FK_ADD;
    ecx = edx; /* 0x00403C06: mov ecx, edx */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(ecx);
    _cf = (ecx) != 0;
    ecx = (uint32_t)(-(int32_t)ecx); /* 0x00403C08: neg ecx */
    _flag_k = FK_CMP;
    if (31u) _cf = (((ecx) >> 1) & 1u); /* 0x00403C0A: shl ecx, 0x1f */
    if (31u) { _flag_a = recomp_flags_pack((ecx << 31u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx << 31u; /* 0x00403C0A: shl ecx, 0x1f */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - edx; /* 0x00403C0D: sub ecx, edx */
    _flag_k = FK_CMP;
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esi = esi - ecx; /* 0x00403C0F: sub esi, ecx */
    _flag_k = FK_CMP;
    MEM32(0x5BEB30) = esi; /* 0x00403C11: mov dword ptr [0x5beb30], esi */
    if (/* sub result */ CMP_NS(_flag_a, _flag_b)) goto L_00403C25; /* 0x00403C17: jns 0x403c25 */

L_00403C19:
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(0x7FFFFFFFu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + 0x7FFFFFFFu; /* 0x00403C19: add esi, 0x7fffffff */
    _flag_k = FK_ADD;
    MEM32(0x5BEB30) = esi; /* 0x00403C1F: mov dword ptr [0x5beb30], esi */

L_00403C25:
    eax = esi; /* 0x00403C25: mov eax, esi */
    ecx = 5; /* 0x00403C27: mov ecx, 5 */
    edx = ((int32_t)eax < 0) ? 0xFFFFFFFFu : 0; /* 0x00403C2C: cdq  */
    { int64_t _dividend = ((int64_t)(int32_t)edx << 32) | eax; int32_t _dv = (int32_t)ecx; /* 0x00403C2D: idiv ecx */
      if (_dv && !(_dv == -1 && _dividend == INT64_MIN)) { eax = (uint32_t)((int32_t)(_dividend / _dv)); edx = (uint32_t)((int32_t)(_dividend % _dv)); }
      else { eax = 0; edx = 0; } }
    SET_LO8(eax, MEM8(0x5BF632)); /* 0x00403C2F: mov al, byte ptr [0x5bf632] */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(1);
    edx = edx + 1; /* 0x00403C34: inc edx */
    _flag_k = FK_INC;
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(edx)) << 24;
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    SET_LO8(eax, LO8(eax) + LO8(edx)); /* 0x00403C35: add al, dl */
    _flag_k = FK_NARROW(FK_ADD, 24);
    MEM8(0x5BF632) = (uint8_t)(LO8(eax)); /* 0x00403C37: mov byte ptr [0x5bf632], al */
    eax = MEM32(0x562318); /* 0x00403C3C: mov eax, dword ptr [0x562318] */
    /* cmp eax, edi */ /* 0x00403C41: cmp eax, edi */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00403C4E; /* 0x00403C43: je 0x403c4e */

L_00403C45:
    PUSH32(esp, eax); /* 0x00403C45: push eax */
    RECOMP_CALL(sub_0044EEC0); /* 0x00403C46: call 0x44eec0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00403C4B: add esp, 4 */
    _flag_k = FK_ADD;

L_00403C4E:
    MEM32(0x562318) = edi; /* 0x00403C4E: mov dword ptr [0x562318], edi */
    RECOMP_CALL(sub_0044ED20); /* 0x00403C54: call 0x44ed20 */
    RECOMP_FLAGS_IN();
    MEM32(0x562318) = eax; /* 0x00403C59: mov dword ptr [0x562318], eax */

L_00403C5E:
    edx = esp + 0x298; /* 0x00403C5E: lea edx, [esp + 0x298] */
    MEM8(0x5BF630) = (uint8_t)(LO8(ebx)); /* 0x00403C65: mov byte ptr [0x5bf630], bl */
    PUSH32(esp, edx); /* 0x00403C6B: push edx */
    MEM8(0x5BF631) = (uint8_t)(0); /* 0x00403C6C: mov byte ptr [0x5bf631], 0 */
    RECOMP_CALL(sub_0044E5D0); /* 0x00403C73: call 0x44e5d0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00403C78: add esp, 4 */
    _flag_k = FK_ADD;
    RECOMP_CALL(sub_004505B0); /* 0x00403C7B: call 0x4505b0 */
    RECOMP_FLAGS_IN();
    /* test LO8(eax), LO8(eax) */ /* 0x00403C80: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_00403D3B; /* 0x00403C82: je 0x403d3b */

L_00403C88:
    SET_LO8(ecx, MEM8(0x5AEEC2)); /* 0x00403C88: mov cl, byte ptr [0x5aeec2] */
    SET_LO8(eax, MEM8(0x5BF630)); /* 0x00403C8E: mov al, byte ptr [0x5bf630] */
    _flag_a = (uint32_t)(LO8(ecx)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    SET_LO8(ecx, LO8(ecx) - LO8(eax)); /* 0x00403C93: sub cl, al */
    _flag_k = FK_NARROW(FK_CMP, 24);
    SET_LO8(eax, MEM8(0x5BF631)); /* 0x00403C95: mov al, byte ptr [0x5bf631] */
    _flag_a = (uint32_t)(LO8(ecx)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    SET_LO8(ecx, LO8(ecx) - LO8(eax)); /* 0x00403C9A: sub cl, al */
    _flag_k = FK_NARROW(FK_CMP, 24);
    SET_LO8(edx, 4); /* 0x00403C9C: mov dl, 4 */
    MEM8(0x5BF630) = (uint8_t)(LO8(ecx)); /* 0x00403C9E: mov byte ptr [0x5bf630], cl */
    ecx = MEM32(0x5BEB30); /* 0x00403CA4: mov ecx, dword ptr [0x5beb30] */
    _flag_a = (uint32_t)((ecx ^ 0x075BD924u)); _flag_b = (uint32_t)((ecx ^ 0x075BD924u));
    ecx = ecx ^ 0x075BD924u; /* 0x00403CAA: xor ecx, 0x75bd924 */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(LO8(edx)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    SET_LO8(edx, LO8(edx) - LO8(eax)); /* 0x00403CB0: sub dl, al */
    _flag_k = FK_NARROW(FK_CMP, 24);
    eax = ecx; /* 0x00403CB2: mov eax, ecx */
    MEM8(0x5BF631) = (uint8_t)(LO8(edx)); /* 0x00403CB4: mov byte ptr [0x5bf631], dl */
    if (3u) _cf = (((eax) >> 29) & 1u); /* 0x00403CBA: shl eax, 3 */
    if (3u) { _flag_a = recomp_flags_pack((eax << 3u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 3u; /* 0x00403CBA: shl eax, 3 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    eax = eax - ecx; /* 0x00403CBD: sub eax, ecx */
    _flag_k = FK_CMP;
    eax = eax + eax * 4; /* 0x00403CBF: lea eax, [eax + eax*4] */
    eax = eax + eax * 4; /* 0x00403CC2: lea eax, [eax + eax*4] */
    if (4u) _cf = (((eax) >> 28) & 1u); /* 0x00403CC5: shl eax, 4 */
    if (4u) { _flag_a = recomp_flags_pack((eax << 4u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 4u; /* 0x00403CC5: shl eax, 4 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    eax = eax + ecx; /* 0x00403CC8: add eax, ecx */
    _flag_k = FK_ADD;
    eax = eax + eax * 2; /* 0x00403CCA: lea eax, [eax + eax*2] */
    esi = ecx + eax * 2; /* 0x00403CCD: lea esi, [ecx + eax*2] */
    eax = 0x834E0B5Fu; /* 0x00403CD0: mov eax, 0x834e0b5f */
    { int64_t _r = (int64_t)(int32_t)eax * (int32_t)(ecx); /* 0x00403CD5: imul ecx */
      eax = (uint32_t)_r; edx = (uint32_t)(_r >> 32); uint32_t _ov = _r != (int32_t)_r;
      _flag_k = FK_EFLAGS; _flag_a = _ov ? 0x801u : 0u; _flag_b = 0; _cf = _ov; }
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    edx = edx + ecx; /* 0x00403CD7: add edx, ecx */
    _flag_k = FK_ADD;
    if (16u) _cf = (((edx) >> 15) & 1u); /* 0x00403CD9: sar edx, 0x10 */
    if (16u) { _flag_a = recomp_flags_pack(((uint32_t)((int32_t)edx >> 16u)), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    edx = (uint32_t)((int32_t)edx >> 16u);
    ecx = edx; /* 0x00403CDC: mov ecx, edx */
    if (31u) _cf = (((ecx) >> 30) & 1u); /* 0x00403CDE: shr ecx, 0x1f */
    if (31u) { _flag_a = recomp_flags_pack((ecx >> 31u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 31u; /* 0x00403CDE: shr ecx, 0x1f */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    edx = edx + ecx; /* 0x00403CE1: add edx, ecx */
    _flag_k = FK_ADD;
    eax = edx; /* 0x00403CE3: mov eax, edx */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(eax);
    _cf = (eax) != 0;
    eax = (uint32_t)(-(int32_t)eax); /* 0x00403CE5: neg eax */
    _flag_k = FK_CMP;
    if (31u) _cf = (((eax) >> 1) & 1u); /* 0x00403CE7: shl eax, 0x1f */
    if (31u) { _flag_a = recomp_flags_pack((eax << 31u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 31u; /* 0x00403CE7: shl eax, 0x1f */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    eax = eax - edx; /* 0x00403CEA: sub eax, edx */
    _flag_k = FK_CMP;
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esi = esi - eax; /* 0x00403CEC: sub esi, eax */
    _flag_k = FK_CMP;
    MEM32(0x5BEB30) = esi; /* 0x00403CEE: mov dword ptr [0x5beb30], esi */
    if (/* sub result */ CMP_NS(_flag_a, _flag_b)) goto L_00403D02; /* 0x00403CF4: jns 0x403d02 */

L_00403CF6:
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(0x7FFFFFFFu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + 0x7FFFFFFFu; /* 0x00403CF6: add esi, 0x7fffffff */
    _flag_k = FK_ADD;
    MEM32(0x5BEB30) = esi; /* 0x00403CFC: mov dword ptr [0x5beb30], esi */

L_00403D02:
    eax = esi; /* 0x00403D02: mov eax, esi */
    ecx = 5; /* 0x00403D04: mov ecx, 5 */
    edx = ((int32_t)eax < 0) ? 0xFFFFFFFFu : 0; /* 0x00403D09: cdq  */
    { int64_t _dividend = ((int64_t)(int32_t)edx << 32) | eax; int32_t _dv = (int32_t)ecx; /* 0x00403D0A: idiv ecx */
      if (_dv && !(_dv == -1 && _dividend == INT64_MIN)) { eax = (uint32_t)((int32_t)(_dividend / _dv)); edx = (uint32_t)((int32_t)(_dividend % _dv)); }
      else { eax = 0; edx = 0; } }
    SET_LO8(eax, MEM8(0x5BF632)); /* 0x00403D0C: mov al, byte ptr [0x5bf632] */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(1);
    edx = edx + 1; /* 0x00403D11: inc edx */
    _flag_k = FK_INC;
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(edx)) << 24;
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    SET_LO8(eax, LO8(eax) + LO8(edx)); /* 0x00403D12: add al, dl */
    _flag_k = FK_NARROW(FK_ADD, 24);
    MEM8(0x5BF632) = (uint8_t)(LO8(eax)); /* 0x00403D14: mov byte ptr [0x5bf632], al */
    eax = MEM32(0x562318); /* 0x00403D19: mov eax, dword ptr [0x562318] */
    /* cmp eax, edi */ /* 0x00403D1E: cmp eax, edi */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00403D2B; /* 0x00403D20: je 0x403d2b */

L_00403D22:
    PUSH32(esp, eax); /* 0x00403D22: push eax */
    RECOMP_CALL(sub_0044EEC0); /* 0x00403D23: call 0x44eec0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00403D28: add esp, 4 */
    _flag_k = FK_ADD;

L_00403D2B:
    MEM32(0x562318) = edi; /* 0x00403D2B: mov dword ptr [0x562318], edi */
    RECOMP_CALL(sub_0044ED20); /* 0x00403D31: call 0x44ed20 */
    RECOMP_FLAGS_IN();
    MEM32(0x562318) = eax; /* 0x00403D36: mov dword ptr [0x562318], eax */

L_00403D3B:
    MEM8(0x5BF630) = (uint8_t)(LO8(ebx)); /* 0x00403D3B: mov byte ptr [0x5bf630], bl */
    MEM8(0x5BF631) = (uint8_t)(1); /* 0x00403D41: mov byte ptr [0x5bf631], 1 */
    RECOMP_CALL(sub_004050D0); /* 0x00403D48: call 0x4050d0 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x00403D4D: push eax */
    RECOMP_CALL(sub_004050D0); /* 0x00403D4E: call 0x4050d0 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x00403D53: push eax */
    RECOMP_CALL(sub_00496140); /* 0x00403D54: call 0x496140 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x00403D59: push eax */
    edx = esp + 0x2C; /* 0x00403D5A: lea edx, [esp + 0x2c] */
    PUSH32(esp, 0x004A13BCu); /* 0x00403D5E: push 0x4a13bc */
    PUSH32(esp, edx); /* 0x00403D63: push edx */
    RECOMP_CALL(sub_004610AE); /* 0x00403D64: call 0x4610ae */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x00403D69: add esp, 0x14 */
    _flag_k = FK_ADD;
    eax = esp + 0x20; /* 0x00403D6C: lea eax, [esp + 0x20] */
    PUSH32(esp, eax); /* 0x00403D70: push eax */
    RECOMP_CALL(sub_0044DE40); /* 0x00403D71: call 0x44de40 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00403D76: add esp, 4 */
    _flag_k = FK_ADD;
    RECOMP_CALL(sub_0044E0A0); /* 0x00403D79: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    ebx = 0; /* 0x00403D7E: xor ebx, ebx */
    _cf = 0;
    _flag_k = FK_TEST;
    /* cmp eax, edi */ /* 0x00403D80: cmp eax, edi */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(edi);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(0x5622C0) = eax; /* 0x00403D82: mov dword ptr [0x5622c0], eax */
    if (CMP_BE(_flag_a, _flag_b)) goto L_00403E4F; /* 0x00403D87: jbe 0x403e4f */

L_00403D8D:
    ebp = 0x005622C4u; /* 0x00403D8D: mov ebp, 0x5622c4 */

L_00403D92:
    RECOMP_CALL(sub_0044E0A0); /* 0x00403D92: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(ebp) = eax; /* 0x00403D97: mov dword ptr [ebp], eax */
    ecx = MEM32(eax + 0x4); /* 0x00403D9A: mov ecx, dword ptr [eax + 4] */
    PUSH32(esp, ecx); /* 0x00403D9D: push ecx */
    RECOMP_CALL(sub_00414210); /* 0x00403D9E: call 0x414210 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00403DA3: add esp, 4 */
    _flag_k = FK_ADD;
    /* test eax, eax */ /* 0x00403DA6: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00403E3E; /* 0x00403DA8: je 0x403e3e */

L_00403DAE:
    RECOMP_CALL(sub_0044E0A0); /* 0x00403DAE: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    esi = eax; /* 0x00403DB3: mov esi, eax */
    /* cmp MEM32(esi), 2 */ /* 0x00403DB5: cmp dword ptr [esi], 2 */
    _flag_a = (uint32_t)(MEM32(esi)); _flag_b = (uint32_t)(2);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00403DBE; /* 0x00403DB8: je 0x403dbe */

L_00403DBA:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    edi = 0; /* 0x00403DBA: xor edi, edi */
    _cf = 0;
    _flag_k = FK_TEST;
    goto L_00403DC1; /* 0x00403DBC: jmp 0x403dc1 */

L_00403DBE:
    edi = MEM32(esi + 0x4); /* 0x00403DBE: mov edi, dword ptr [esi + 4] */

L_00403DC1:
    edx = MEM32(edi + 0x4); /* 0x00403DC1: mov edx, dword ptr [edi + 4] */
    PUSH32(esp, esi); /* 0x00403DC4: push esi */
    PUSH32(esp, edx); /* 0x00403DC5: push edx */
    RECOMP_CALL(sub_00414220); /* 0x00403DC6: call 0x414220 */
    RECOMP_FLAGS_IN();
    MEM32(ebp) = edi; /* 0x00403DCB: mov dword ptr [ebp], edi */
    eax = MEM32(edi); /* 0x00403DCE: mov eax, dword ptr [edi] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00403DD0: add esp, 8 */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0x18u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    eax = eax + 0x18u; /* 0x00403DD3: add eax, 0x18 */
    _flag_k = FK_ADD;
    PUSH32(esp, 0x58u); /* 0x00403DD6: push 0x58 */
    PUSH32(esp, eax); /* 0x00403DD8: push eax */
    RECOMP_CALL(sub_0044E190); /* 0x00403DD9: call 0x44e190 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00403DDE: add esp, 8 */
    _flag_k = FK_ADD;
    RECOMP_CALL(sub_0044E0A0); /* 0x00403DE1: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    ecx = esp + 0x18; /* 0x00403DE6: lea ecx, [esp + 0x18] */
    PUSH32(esp, 4); /* 0x00403DEA: push 4 */
    PUSH32(esp, ecx); /* 0x00403DEC: push ecx */
    MEM32(esi + 0x30) = eax; /* 0x00403DED: mov dword ptr [esi + 0x30], eax */
    RECOMP_CALL(sub_0044E190); /* 0x00403DF0: call 0x44e190 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00403DF5: add esp, 8 */
    _flag_k = FK_ADD;
    RECOMP_CALL(sub_0044E0A0); /* 0x00403DF8: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(esi + 0x14) = eax; /* 0x00403DFD: mov dword ptr [esi + 0x14], eax */
    RECOMP_CALL(sub_0044E0A0); /* 0x00403E00: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(esi + 0x18) = eax; /* 0x00403E05: mov dword ptr [esi + 0x18], eax */
    RECOMP_CALL(sub_0044E0A0); /* 0x00403E08: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(esi + 0x1C) = eax; /* 0x00403E0D: mov dword ptr [esi + 0x1c], eax */
    edx = MEM32(esp + 0x18); /* 0x00403E10: mov edx, dword ptr [esp + 0x18] */
    MEM32(esi + 0x38) = edx; /* 0x00403E14: mov dword ptr [esi + 0x38], edx */
    SET_LO8(eax, MEM8(0x4A8E84)); /* 0x00403E17: mov al, byte ptr [0x4a8e84] */
    /* test LO8(eax), LO8(eax) */ /* 0x00403E1C: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_NZ(_flag_a, _flag_b)) goto L_00403E29; /* 0x00403E1E: jne 0x403e29 */

L_00403E20:
    edi = MEM32(edi + 0x4); /* 0x00403E20: mov edi, dword ptr [edi + 4] */
    _flag_a = (uint32_t)(MEM8(edi + 0x29)) << 24; _flag_b = (uint32_t)(0xF7u) << 24;
    MEM8(edi + 0x29) = (uint8_t)(MEM8(edi + 0x29) & 0xF7u); /* 0x00403E23: and byte ptr [edi + 0x29], 0xf7 */
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    goto L_00403E3E; /* 0x00403E27: jmp 0x403e3e */

L_00403E29:
    eax = MEM32(esi + 0x4); /* 0x00403E29: mov eax, dword ptr [esi + 4] */
    ecx = MEM32(eax + 0x8); /* 0x00403E2C: mov ecx, dword ptr [eax + 8] */
    /* test ecx, ecx */ /* 0x00403E2F: test ecx, ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(ecx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00403E3E; /* 0x00403E31: je 0x403e3e */

L_00403E33:
    PUSH32(esp, 0); /* 0x00403E33: push 0 */
    PUSH32(esp, edi); /* 0x00403E35: push edi */
    RECOMP_CALL(sub_00413A60); /* 0x00403E36: call 0x413a60 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00403E3B: add esp, 8 */
    _flag_k = FK_ADD;

L_00403E3E:
    eax = MEM32(0x5622C0); /* 0x00403E3E: mov eax, dword ptr [0x5622c0] */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(1);
    ebx = ebx + 1; /* 0x00403E43: inc ebx */
    _flag_k = FK_INC;
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    ebp = ebp + 4; /* 0x00403E44: add ebp, 4 */
    _flag_k = FK_ADD;
    /* cmp ebx, eax */ /* 0x00403E47: cmp ebx, eax */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_B(_flag_a, _flag_b)) goto L_00403D92; /* 0x00403E49: jb 0x403d92 */

L_00403E4F:
    MEM8(0x4A8E84) = (uint8_t)(1); /* 0x00403E4F: mov byte ptr [0x4a8e84], 1 */
    RECOMP_CALL(sub_0044E0A0); /* 0x00403E56: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(0x5AF2E8) = eax; /* 0x00403E5B: mov dword ptr [0x5af2e8], eax */
    RECOMP_CALL(sub_0044E0A0); /* 0x00403E60: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(0x5AEEF0) = eax; /* 0x00403E65: mov dword ptr [0x5aeef0], eax */
    RECOMP_CALL(sub_0044E0A0); /* 0x00403E6A: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(0x5AEEE4) = eax; /* 0x00403E6F: mov dword ptr [0x5aeee4], eax */
    RECOMP_CALL(sub_0044E0A0); /* 0x00403E74: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(0x5AEEE0) = eax; /* 0x00403E79: mov dword ptr [0x5aeee0], eax */
    MEM32(0x4A8E78) = eax; /* 0x00403E7E: mov dword ptr [0x4a8e78], eax */
    RECOMP_CALL(sub_0044E0A0); /* 0x00403E83: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, 0x20u); /* 0x00403E88: push 0x20 */
    PUSH32(esp, 0x004A8EC8u); /* 0x00403E8A: push 0x4a8ec8 */
    MEM32(0x5ACE40) = eax; /* 0x00403E8F: mov dword ptr [0x5ace40], eax */
    MEM32(0x4A8EE4) = 0; /* 0x00403E94: mov dword ptr [0x4a8ee4], 0 */
    RECOMP_CALL(sub_0044E190); /* 0x00403E9E: call 0x44e190 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00403EA3: add esp, 8 */
    _flag_k = FK_ADD;
    RECOMP_CALL(sub_0044E0A0); /* 0x00403EA6: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(0x4A8ECC) = eax; /* 0x00403EAB: mov dword ptr [0x4a8ecc], eax */
    RECOMP_CALL(sub_0044E0A0); /* 0x00403EB0: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(0x4A8ED0) = eax; /* 0x00403EB5: mov dword ptr [0x4a8ed0], eax */
    RECOMP_CALL(sub_0044E0A0); /* 0x00403EBA: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(0x5622B0); /* 0x00403EBF: mov ecx, dword ptr [0x5622b0] */
    /* test ecx, ecx */ /* 0x00403EC5: test ecx, ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(ecx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00403ED8; /* 0x00403EC7: je 0x403ed8 */

L_00403EC9:
    /* test eax, eax */ /* 0x00403EC9: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    MEM32(ecx) = eax; /* 0x00403ECB: mov dword ptr [ecx], eax */
    if (TEST_Z(_flag_a, _flag_b)) goto L_00403ED8; /* 0x00403ECD: je 0x403ed8 */

L_00403ECF:
    ecx = MEM32(0x5622B0); /* 0x00403ECF: mov ecx, dword ptr [0x5622b0] */
    MEM32(eax + 0x4) = ecx; /* 0x00403ED5: mov dword ptr [eax + 4], ecx */

L_00403ED8:
    eax = MEM32(0x4A8ED0); /* 0x00403ED8: mov eax, dword ptr [0x4a8ed0] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    ecx = 0; /* 0x00403EDD: xor ecx, ecx */
    _cf = 0;
    _flag_k = FK_TEST;
    /* test eax, eax */ /* 0x00403EDF: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00403EF6; /* 0x00403EE1: je 0x403ef6 */

L_00403EE3:
    edx = 0x004A8ECCu; /* 0x00403EE3: mov edx, 0x4a8ecc */

L_00403EE8:
    MEM32(eax) = ecx; /* 0x00403EE8: mov dword ptr [eax], ecx */
    MEM32(eax + 0x8) = edx; /* 0x00403EEA: mov dword ptr [eax + 8], edx */
    ecx = eax; /* 0x00403EED: mov ecx, eax */
    eax = MEM32(eax + 0x4); /* 0x00403EEF: mov eax, dword ptr [eax + 4] */
    /* test eax, eax */ /* 0x00403EF2: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_00403EE8; /* 0x00403EF4: jne 0x403ee8 */

L_00403EF6:
    RECOMP_CALL(sub_0044E0A0); /* 0x00403EF6: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(0x5622B4); /* 0x00403EFB: mov ecx, dword ptr [0x5622b4] */
    /* test ecx, ecx */ /* 0x00403F01: test ecx, ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(ecx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00403F0C; /* 0x00403F03: je 0x403f0c */

L_00403F05:
    /* test eax, eax */ /* 0x00403F05: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00403F0C; /* 0x00403F07: je 0x403f0c */

L_00403F09:
    MEM32(eax + 0x4) = ecx; /* 0x00403F09: mov dword ptr [eax + 4], ecx */

L_00403F0C:
    RECOMP_CALL(sub_0044E0A0); /* 0x00403F0C: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(0x5622B8); /* 0x00403F11: mov ecx, dword ptr [0x5622b8] */
    /* test ecx, ecx */ /* 0x00403F17: test ecx, ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(ecx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00403F22; /* 0x00403F19: je 0x403f22 */

L_00403F1B:
    /* test eax, eax */ /* 0x00403F1B: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00403F22; /* 0x00403F1D: je 0x403f22 */

L_00403F1F:
    MEM32(eax + 0x4) = ecx; /* 0x00403F1F: mov dword ptr [eax + 4], ecx */

L_00403F22:
    RECOMP_CALL(sub_0044E0A0); /* 0x00403F22: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(0x5622BC); /* 0x00403F27: mov ecx, dword ptr [0x5622bc] */
    /* test ecx, ecx */ /* 0x00403F2D: test ecx, ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(ecx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00403F38; /* 0x00403F2F: je 0x403f38 */

L_00403F31:
    /* test eax, eax */ /* 0x00403F31: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00403F38; /* 0x00403F33: je 0x403f38 */

L_00403F35:
    MEM32(eax + 0x4) = ecx; /* 0x00403F35: mov dword ptr [eax + 4], ecx */

L_00403F38:
    esi = 0x005AF300u; /* 0x00403F38: mov esi, 0x5af300 */
    PUSH32(esp, 0x24u); /* 0x00403F3D: push 0x24 */
    PUSH32(esp, esi); /* 0x00403F3F: push esi */
    RECOMP_CALL(sub_0044E190); /* 0x00403F40: call 0x44e190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(0x5AF304); /* 0x00403F45: mov eax, dword ptr [0x5af304] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00403F4A: add esp, 8 */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    ecx = 0; /* 0x00403F4D: xor ecx, ecx */
    _cf = 0;
    _flag_k = FK_TEST;
    /* test eax, eax */ /* 0x00403F4F: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00403F61; /* 0x00403F51: je 0x403f61 */

L_00403F53:
    MEM32(eax) = ecx; /* 0x00403F53: mov dword ptr [eax], ecx */
    MEM32(eax + 0x8) = esi; /* 0x00403F55: mov dword ptr [eax + 8], esi */
    ecx = eax; /* 0x00403F58: mov ecx, eax */
    eax = MEM32(eax + 0x4); /* 0x00403F5A: mov eax, dword ptr [eax + 4] */
    /* test eax, eax */ /* 0x00403F5D: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_00403F53; /* 0x00403F5F: jne 0x403f53 */

L_00403F61:
    eax = MEM32(0x5AF310); /* 0x00403F61: mov eax, dword ptr [0x5af310] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    ecx = 0; /* 0x00403F66: xor ecx, ecx */
    _cf = 0;
    _flag_k = FK_TEST;
    /* test eax, eax */ /* 0x00403F68: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00403F7F; /* 0x00403F6A: je 0x403f7f */

L_00403F6C:
    edx = 0x005AF30Cu; /* 0x00403F6C: mov edx, 0x5af30c */

L_00403F71:
    MEM32(eax) = ecx; /* 0x00403F71: mov dword ptr [eax], ecx */
    MEM32(eax + 0x8) = edx; /* 0x00403F73: mov dword ptr [eax + 8], edx */
    ecx = eax; /* 0x00403F76: mov ecx, eax */
    eax = MEM32(eax + 0x4); /* 0x00403F78: mov eax, dword ptr [eax + 4] */
    /* test eax, eax */ /* 0x00403F7B: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_00403F71; /* 0x00403F7D: jne 0x403f71 */

L_00403F7F:
    eax = MEM32(0x5AF31C); /* 0x00403F7F: mov eax, dword ptr [0x5af31c] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    ecx = 0; /* 0x00403F84: xor ecx, ecx */
    _cf = 0;
    _flag_k = FK_TEST;
    /* test eax, eax */ /* 0x00403F86: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00403F9D; /* 0x00403F88: je 0x403f9d */

L_00403F8A:
    edx = 0x005AF318u; /* 0x00403F8A: mov edx, 0x5af318 */

L_00403F8F:
    MEM32(eax) = ecx; /* 0x00403F8F: mov dword ptr [eax], ecx */
    MEM32(eax + 0x8) = edx; /* 0x00403F91: mov dword ptr [eax + 8], edx */
    ecx = eax; /* 0x00403F94: mov ecx, eax */
    eax = MEM32(eax + 0x4); /* 0x00403F96: mov eax, dword ptr [eax + 4] */
    /* test eax, eax */ /* 0x00403F99: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_00403F8F; /* 0x00403F9B: jne 0x403f8f */

L_00403F9D:
    edi = 0x005AE2DDu; /* 0x00403F9D: mov edi, 0x5ae2dd */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x00403FA2: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00403FA5: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    edx = esp + 0x124; /* 0x00403FA7: lea edx, [esp + 0x124] */
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00403FAE: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00403FB0: not ecx */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ecx; /* 0x00403FB2: sub edi, ecx */
    _flag_k = FK_CMP;
    ebp = MEM32(0x5AE4A8); /* 0x00403FB4: mov ebp, dword ptr [0x5ae4a8] */
    eax = ecx; /* 0x00403FBA: mov eax, ecx */
    esi = edi; /* 0x00403FBC: mov esi, edi */
    edi = edx; /* 0x00403FBE: mov edi, edx */
    edx = esp + 0x39C; /* 0x00403FC0: lea edx, [esp + 0x39c] */
    if (2u) _cf = (((ecx) >> 1) & 1u); /* 0x00403FC7: shr ecx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ecx >> 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 2u; /* 0x00403FC7: shr ecx, 2 */
    { uint32_t _b = ecx * 4u; /* 0x00403FCA: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    ecx = eax; /* 0x00403FCC: mov ecx, eax */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00403FCE: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    ecx = ecx & 3; /* 0x00403FD0: and ecx, 3 */
    _cf = 0;
    _flag_k = FK_TEST;
    SET_LO8(ebx, MEM8(0x5AE2A0)); /* 0x00403FD3: mov bl, byte ptr [0x5ae2a0] */
    { uint32_t _b = ecx * 1u; /* 0x00403FD9: rep movsb byte ptr es:[edi], byte ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 1u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    edi = 0x005AE2BFu; /* 0x00403FDB: mov edi, 0x5ae2bf */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x00403FE0: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00403FE3: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00403FE5: not ecx */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ecx; /* 0x00403FE7: sub edi, ecx */
    _flag_k = FK_CMP;
    PUSH32(esp, 0xC34u); /* 0x00403FE9: push 0xc34 */
    eax = ecx; /* 0x00403FEE: mov eax, ecx */
    esi = edi; /* 0x00403FF0: mov esi, edi */
    edi = edx; /* 0x00403FF2: mov edi, edx */
    SET_LO8(edx, MEM8(0x5AEEC4)); /* 0x00403FF4: mov dl, byte ptr [0x5aeec4] */
    if (2u) _cf = (((ecx) >> 1) & 1u); /* 0x00403FFA: shr ecx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ecx >> 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 2u; /* 0x00403FFA: shr ecx, 2 */
    { uint32_t _b = ecx * 4u; /* 0x00403FFD: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    ecx = eax; /* 0x00403FFF: mov ecx, eax */
    SET_LO8(eax, MEM8(0x5AEEC5)); /* 0x00404001: mov al, byte ptr [0x5aeec5] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    ecx = ecx & 3; /* 0x00404006: and ecx, 3 */
    _cf = 0;
    _flag_k = FK_TEST;
    MEM8(esp + 0x16) = (uint8_t)(LO8(edx)); /* 0x00404009: mov byte ptr [esp + 0x16], dl */
    { uint32_t _b = ecx * 1u; /* 0x0040400D: rep movsb byte ptr es:[edi], byte ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 1u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    ecx = MEM32(0x5AE3EC); /* 0x0040400F: mov ecx, dword ptr [0x5ae3ec] */
    esi = 0x005AE304u; /* 0x00404015: mov esi, 0x5ae304 */
    MEM32(esp + 0x20) = ecx; /* 0x0040401A: mov dword ptr [esp + 0x20], ecx */
    ecx = MEM32(0x5AE45C); /* 0x0040401E: mov ecx, dword ptr [0x5ae45c] */
    edi = esp + 0x22C; /* 0x00404024: lea edi, [esp + 0x22c] */
    PUSH32(esp, 0x005AE2A0u); /* 0x0040402B: push 0x5ae2a0 */
    edx = MEM32(ecx + 0x4); /* 0x00404030: mov edx, dword ptr [ecx + 4] */
    ecx = 0x1Cu; /* 0x00404033: mov ecx, 0x1c */
    { uint32_t _b = ecx * 4u; /* 0x00404038: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    esi = MEM32(0x5AE3FC); /* 0x0040403A: mov esi, dword ptr [0x5ae3fc] */
    edi = MEM32(0x5AE400); /* 0x00404040: mov edi, dword ptr [0x5ae400] */
    MEM8(esp + 0x1B) = (uint8_t)(LO8(eax)); /* 0x00404046: mov byte ptr [esp + 0x1b], al */
    MEM32(esp + 0x20) = edx; /* 0x0040404A: mov dword ptr [esp + 0x20], edx */
    RECOMP_CALL(sub_0044E190); /* 0x0040404E: call 0x44e190 */
    RECOMP_FLAGS_IN();
    eax = MEM32(0x5AE46C); /* 0x00404053: mov eax, dword ptr [0x5ae46c] */
    ecx = MEM32(esp + 0x20); /* 0x00404058: mov ecx, dword ptr [esp + 0x20] */
    MEM32(0x5AE400) = edi; /* 0x0040405C: mov dword ptr [0x5ae400], edi */
    MEM32(0x5AE464) = eax; /* 0x00404062: mov dword ptr [0x5ae464], eax */
    MEM32(0x5AE468) = ecx; /* 0x00404067: mov dword ptr [0x5ae468], ecx */
    edi = esp + 0x12C; /* 0x0040406D: lea edi, [esp + 0x12c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x00404074: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00404077: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x00404079: add esp, 8 */
    _flag_k = FK_ADD;
    MEM32(0x5AE3FC) = esi; /* 0x0040407C: mov dword ptr [0x5ae3fc], esi */
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x00404082: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x00404084: not ecx */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ecx; /* 0x00404086: sub edi, ecx */
    _flag_k = FK_CMP;
    MEM32(0x5AE45C) = 0x005AE464u; /* 0x00404088: mov dword ptr [0x5ae45c], 0x5ae464 */
    edx = ecx; /* 0x00404092: mov edx, ecx */
    esi = edi; /* 0x00404094: mov esi, edi */
    edi = 0x005AE2DDu; /* 0x00404096: mov edi, 0x5ae2dd */
    if (2u) _cf = (((ecx) >> 1) & 1u); /* 0x0040409B: shr ecx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ecx >> 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 2u; /* 0x0040409B: shr ecx, 2 */
    { uint32_t _b = ecx * 4u; /* 0x0040409E: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    ecx = edx; /* 0x004040A0: mov ecx, edx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    ecx = ecx & 3; /* 0x004040A2: and ecx, 3 */
    _cf = 0;
    _flag_k = FK_TEST;
    { uint32_t _b = ecx * 1u; /* 0x004040A5: rep movsb byte ptr es:[edi], byte ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 1u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    edi = esp + 0x39C; /* 0x004040A7: lea edi, [esp + 0x39c] */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x004040AE: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x004040B1: repne scasb al, byte ptr es:[edi] */
    ecx = ~ecx; /* 0x004040B3: not ecx */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edi = edi - ecx; /* 0x004040B5: sub edi, ecx */
    _flag_k = FK_CMP;
    eax = ecx; /* 0x004040B7: mov eax, ecx */
    esi = edi; /* 0x004040B9: mov esi, edi */
    edi = 0x005AE2BFu; /* 0x004040BB: mov edi, 0x5ae2bf */
    if (2u) _cf = (((ecx) >> 1) & 1u); /* 0x004040C0: shr ecx, 2 */
    if (2u) { _flag_a = recomp_flags_pack((ecx >> 2u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 2u; /* 0x004040C0: shr ecx, 2 */
    { uint32_t _b = ecx * 4u; /* 0x004040C3: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    ecx = eax; /* 0x004040C5: mov ecx, eax */
    SET_LO8(edx, MEM8(esp + 0x13)); /* 0x004040C7: mov dl, byte ptr [esp + 0x13] */
    eax = MEM32(esp + 0x1C); /* 0x004040CB: mov eax, dword ptr [esp + 0x1c] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    ecx = ecx & 3; /* 0x004040CF: and ecx, 3 */
    _cf = 0;
    _flag_k = FK_TEST;
    { uint32_t _b = ecx * 1u; /* 0x004040D2: rep movsb byte ptr es:[edi], byte ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 1u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    SET_LO8(ecx, MEM8(esp + 0x12)); /* 0x004040D4: mov cl, byte ptr [esp + 0x12] */
    esi = esp + 0x228; /* 0x004040D8: lea esi, [esp + 0x228] */
    MEM8(0x5AEEC4) = (uint8_t)(LO8(ecx)); /* 0x004040DF: mov byte ptr [0x5aeec4], cl */
    ecx = 0x1Cu; /* 0x004040E5: mov ecx, 0x1c */
    edi = 0x005AE304u; /* 0x004040EA: mov edi, 0x5ae304 */
    MEM8(0x5AEEC5) = (uint8_t)(LO8(edx)); /* 0x004040EF: mov byte ptr [0x5aeec5], dl */
    MEM32(0x5AE3EC) = eax; /* 0x004040F5: mov dword ptr [0x5ae3ec], eax */
    { uint32_t _b = ecx * 4u; /* 0x004040FA: rep movsd dword ptr es:[edi], dword ptr [esi] */ recomp_rep_movs(edi, esi, ecx, 4u, _df); if (_df > 0) { esi += _b; edi += _b; } else { esi -= _b; edi -= _b; } ecx = 0; }
    eax = MEM32(0x5AE484); /* 0x004040FC: mov eax, dword ptr [0x5ae484] */
    MEM32(0x5AE4A8) = ebp; /* 0x00404101: mov dword ptr [0x5ae4a8], ebp */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    ebp = 0; /* 0x00404107: xor ebp, ebp */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    ecx = 0; /* 0x00404109: xor ecx, ecx */
    _cf = 0;
    _flag_k = FK_TEST;
    /* cmp eax, ebp */ /* 0x0040410B: cmp eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ebp);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM8(0x5AE2A0) = (uint8_t)(LO8(ebx)); /* 0x0040410D: mov byte ptr [0x5ae2a0], bl */
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00404128; /* 0x00404113: je 0x404128 */

L_00404115:
    edx = 0x005AE480u; /* 0x00404115: mov edx, 0x5ae480 */

L_0040411A:
    MEM32(eax) = ecx; /* 0x0040411A: mov dword ptr [eax], ecx */
    MEM32(eax + 0x8) = edx; /* 0x0040411C: mov dword ptr [eax + 8], edx */
    ecx = eax; /* 0x0040411F: mov ecx, eax */
    eax = MEM32(eax + 0x4); /* 0x00404121: mov eax, dword ptr [eax + 4] */
    /* cmp eax, ebp */ /* 0x00404124: cmp eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ebp);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_NE(_flag_a, _flag_b)) goto L_0040411A; /* 0x00404126: jne 0x40411a */

L_00404128:
    RECOMP_CALL(sub_0044E0A0); /* 0x00404128: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(0x5AE298) = eax; /* 0x0040412D: mov dword ptr [0x5ae298], eax */
    RECOMP_CALL(sub_0044E0A0); /* 0x00404132: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(0x5AE498) = eax; /* 0x00404137: mov dword ptr [0x5ae498], eax */
    MEM32(0x5AE49C) = ebp; /* 0x0040413C: mov dword ptr [0x5ae49c], ebp */
    RECOMP_CALL(sub_0044E0A0); /* 0x00404142: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(0x5ACE44) = eax; /* 0x00404147: mov dword ptr [0x5ace44], eax */
    RECOMP_CALL(sub_0044E0A0); /* 0x0040414C: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(0x5B4AA0) = eax; /* 0x00404151: mov dword ptr [0x5b4aa0], eax */
    RECOMP_CALL(sub_0044E0A0); /* 0x00404156: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(0x5BF510) = eax; /* 0x0040415B: mov dword ptr [0x5bf510], eax */
    RECOMP_CALL(sub_0044E0A0); /* 0x00404160: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(0x5BF5E0) = eax; /* 0x00404165: mov dword ptr [0x5bf5e0], eax */
    RECOMP_CALL(sub_0044E0A0); /* 0x0040416A: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(0x5BF518) = eax; /* 0x0040416F: mov dword ptr [0x5bf518], eax */
    RECOMP_CALL(sub_0044E0A0); /* 0x00404174: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(0x5BF5E4) = eax; /* 0x00404179: mov dword ptr [0x5bf5e4], eax */
    RECOMP_CALL(sub_0044E0A0); /* 0x0040417E: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(0x5A819C) = eax; /* 0x00404183: mov dword ptr [0x5a819c], eax */
    edi = 0x005BF520u; /* 0x00404188: mov edi, 0x5bf520 */
    esi = 0x005BF560u; /* 0x0040418D: mov esi, 0x5bf560 */

L_00404192:
    RECOMP_CALL(sub_0044E0A0); /* 0x00404192: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM16(esi) = (uint16_t)(LO16(eax)); /* 0x00404197: mov word ptr [esi], ax */
    RECOMP_CALL(sub_0044E0A0); /* 0x0040419A: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(edi) = eax; /* 0x0040419F: mov dword ptr [edi], eax */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(2);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + 2; /* 0x004041A1: add esi, 2 */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    edi = edi + 4; /* 0x004041A4: add edi, 4 */
    _flag_k = FK_ADD;
    /* cmp esi, 0x005BF574u */ /* 0x004041A7: cmp esi, 0x5bf574 */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(0x005BF574u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_B(_flag_a, _flag_b)) goto L_00404192; /* 0x004041AD: jb 0x404192 */

L_004041AF:
    RECOMP_CALL(sub_0044E0A0); /* 0x004041AF: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, 0x10u); /* 0x004041B4: push 0x10 */
    PUSH32(esp, 0xCu); /* 0x004041B6: push 0xc */
    PUSH32(esp, 0x004A8EF0u); /* 0x004041B8: push 0x4a8ef0 */
    RECOMP_CALL(sub_0044E270); /* 0x004041BD: call 0x44e270 */
    RECOMP_FLAGS_IN();
    eax = MEM32(0x4A8EFC); /* 0x004041C2: mov eax, dword ptr [0x4a8efc] */
    ecx = MEM32(0x4A8EF4); /* 0x004041C7: mov ecx, dword ptr [0x4a8ef4] */
    edx = eax; /* 0x004041CD: mov edx, eax */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004041CF: add esp, 0xc */
    _flag_k = FK_ADD;
    if (3u) _cf = (((edx) >> 29) & 1u); /* 0x004041D2: shl edx, 3 */
    if (3u) { _flag_a = recomp_flags_pack((edx << 3u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    edx = edx << 3u; /* 0x004041D2: shl edx, 3 */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - eax; /* 0x004041D5: sub ecx, eax */
    _flag_k = FK_CMP;
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edx = edx - eax; /* 0x004041D7: sub edx, eax */
    _flag_k = FK_CMP;
    eax = MEM32(0x5AD958); /* 0x004041D9: mov eax, dword ptr [0x5ad958] */
    PUSH32(esp, 0x38u); /* 0x004041DE: push 0x38 */
    PUSH32(esp, ecx); /* 0x004041E0: push ecx */
    ecx = eax + edx * 8; /* 0x004041E1: lea ecx, [eax + edx*8] */
    PUSH32(esp, ecx); /* 0x004041E4: push ecx */
    RECOMP_CALL(sub_0044E270); /* 0x004041E5: call 0x44e270 */
    RECOMP_FLAGS_IN();
    eax = MEM32(0x4A8F0C); /* 0x004041EA: mov eax, dword ptr [0x4a8f0c] */
    edx = MEM32(0x4A8F04); /* 0x004041EF: mov edx, dword ptr [0x4a8f04] */
    ecx = MEM32(0x5AD974); /* 0x004041F5: mov ecx, dword ptr [0x5ad974] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004041FB: add esp, 0xc */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edx = edx - eax; /* 0x004041FE: sub edx, eax */
    _flag_k = FK_CMP;
    eax = eax + eax * 2; /* 0x00404200: lea eax, [eax + eax*2] */
    PUSH32(esp, 0xCu); /* 0x00404203: push 0xc */
    PUSH32(esp, edx); /* 0x00404205: push edx */
    edx = ecx + eax * 4; /* 0x00404206: lea edx, [ecx + eax*4] */
    PUSH32(esp, edx); /* 0x00404209: push edx */
    RECOMP_CALL(sub_0044E270); /* 0x0040420A: call 0x44e270 */
    RECOMP_FLAGS_IN();
    eax = MEM32(0x4A8F1C); /* 0x0040420F: mov eax, dword ptr [0x4a8f1c] */
    ecx = MEM32(0x4A8F14); /* 0x00404214: mov ecx, dword ptr [0x4a8f14] */
    edx = MEM32(0x5AD980); /* 0x0040421A: mov edx, dword ptr [0x5ad980] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00404220: add esp, 0xc */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - eax; /* 0x00404223: sub ecx, eax */
    _flag_k = FK_CMP;
    PUSH32(esp, 8); /* 0x00404225: push 8 */
    eax = edx + eax * 8; /* 0x00404227: lea eax, [edx + eax*8] */
    PUSH32(esp, ecx); /* 0x0040422A: push ecx */
    PUSH32(esp, eax); /* 0x0040422B: push eax */
    RECOMP_CALL(sub_0044E270); /* 0x0040422C: call 0x44e270 */
    RECOMP_FLAGS_IN();
    eax = MEM32(0x4A8F2C); /* 0x00404231: mov eax, dword ptr [0x4a8f2c] */
    ecx = MEM32(0x4A8F24); /* 0x00404236: mov ecx, dword ptr [0x4a8f24] */
    edx = MEM32(0x5AD964); /* 0x0040423C: mov edx, dword ptr [0x5ad964] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00404242: add esp, 0xc */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - eax; /* 0x00404245: sub ecx, eax */
    _flag_k = FK_CMP;
    PUSH32(esp, 4); /* 0x00404247: push 4 */
    eax = edx + eax * 4; /* 0x00404249: lea eax, [edx + eax*4] */
    PUSH32(esp, ecx); /* 0x0040424C: push ecx */
    PUSH32(esp, eax); /* 0x0040424D: push eax */
    RECOMP_CALL(sub_0044E270); /* 0x0040424E: call 0x44e270 */
    RECOMP_FLAGS_IN();
    eax = MEM32(0x4A8F3C); /* 0x00404253: mov eax, dword ptr [0x4a8f3c] */
    ecx = MEM32(0x4A8F34); /* 0x00404258: mov ecx, dword ptr [0x4a8f34] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0040425E: add esp, 0xc */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - eax; /* 0x00404261: sub ecx, eax */
    _flag_k = FK_CMP;
    edx = eax + eax * 2; /* 0x00404263: lea edx, [eax + eax*2] */
    eax = MEM32(0x5AD97C); /* 0x00404266: mov eax, dword ptr [0x5ad97c] */
    PUSH32(esp, 6); /* 0x0040426B: push 6 */
    PUSH32(esp, ecx); /* 0x0040426D: push ecx */
    ecx = eax + edx * 2; /* 0x0040426E: lea ecx, [eax + edx*2] */
    PUSH32(esp, ecx); /* 0x00404271: push ecx */
    RECOMP_CALL(sub_0044E270); /* 0x00404272: call 0x44e270 */
    RECOMP_FLAGS_IN();
    eax = MEM32(0x4A8F4C); /* 0x00404277: mov eax, dword ptr [0x4a8f4c] */
    edx = MEM32(0x4A8F44); /* 0x0040427C: mov edx, dword ptr [0x4a8f44] */
    ecx = MEM32(0x5AD970); /* 0x00404282: mov ecx, dword ptr [0x5ad970] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00404288: add esp, 0xc */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edx = edx - eax; /* 0x0040428B: sub edx, eax */
    _flag_k = FK_CMP;
    eax = eax + eax * 4; /* 0x0040428D: lea eax, [eax + eax*4] */
    PUSH32(esp, 0xAu); /* 0x00404290: push 0xa */
    PUSH32(esp, edx); /* 0x00404292: push edx */
    edx = ecx + eax * 2; /* 0x00404293: lea edx, [ecx + eax*2] */
    PUSH32(esp, edx); /* 0x00404296: push edx */
    RECOMP_CALL(sub_0044E270); /* 0x00404297: call 0x44e270 */
    RECOMP_FLAGS_IN();
    eax = MEM32(0x4A8F5C); /* 0x0040429C: mov eax, dword ptr [0x4a8f5c] */
    ecx = MEM32(0x4A8F54); /* 0x004042A1: mov ecx, dword ptr [0x4a8f54] */
    edx = MEM32(0x5AD95C); /* 0x004042A7: mov edx, dword ptr [0x5ad95c] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004042AD: add esp, 0xc */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - eax; /* 0x004042B0: sub ecx, eax */
    _flag_k = FK_CMP;
    if (4u) _cf = (((eax) >> 28) & 1u); /* 0x004042B2: shl eax, 4 */
    if (4u) { _flag_a = recomp_flags_pack((eax << 4u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 4u; /* 0x004042B2: shl eax, 4 */
    PUSH32(esp, 0x10u); /* 0x004042B5: push 0x10 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    eax = eax + edx; /* 0x004042B7: add eax, edx */
    _flag_k = FK_ADD;
    PUSH32(esp, ecx); /* 0x004042B9: push ecx */
    PUSH32(esp, eax); /* 0x004042BA: push eax */
    RECOMP_CALL(sub_0044E270); /* 0x004042BB: call 0x44e270 */
    RECOMP_FLAGS_IN();
    eax = MEM32(0x4A8F6C); /* 0x004042C0: mov eax, dword ptr [0x4a8f6c] */
    edx = MEM32(0x4A8F64); /* 0x004042C5: mov edx, dword ptr [0x4a8f64] */
    ecx = MEM32(0x5AD960); /* 0x004042CB: mov ecx, dword ptr [0x5ad960] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004042D1: add esp, 0xc */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edx = edx - eax; /* 0x004042D4: sub edx, eax */
    _flag_k = FK_CMP;
    PUSH32(esp, 2); /* 0x004042D6: push 2 */
    PUSH32(esp, edx); /* 0x004042D8: push edx */
    edx = ecx + eax * 2; /* 0x004042D9: lea edx, [ecx + eax*2] */
    PUSH32(esp, edx); /* 0x004042DC: push edx */
    RECOMP_CALL(sub_0044E270); /* 0x004042DD: call 0x44e270 */
    RECOMP_FLAGS_IN();
    eax = MEM32(0x4A8F7C); /* 0x004042E2: mov eax, dword ptr [0x4a8f7c] */
    ecx = MEM32(0x4A8F74); /* 0x004042E7: mov ecx, dword ptr [0x4a8f74] */
    edx = MEM32(0x5AD954); /* 0x004042ED: mov edx, dword ptr [0x5ad954] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004042F3: add esp, 0xc */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - eax; /* 0x004042F6: sub ecx, eax */
    _flag_k = FK_CMP;
    PUSH32(esp, 4); /* 0x004042F8: push 4 */
    eax = edx + eax * 4; /* 0x004042FA: lea eax, [edx + eax*4] */
    PUSH32(esp, ecx); /* 0x004042FD: push ecx */
    PUSH32(esp, eax); /* 0x004042FE: push eax */
    RECOMP_CALL(sub_0044E270); /* 0x004042FF: call 0x44e270 */
    RECOMP_FLAGS_IN();
    eax = MEM32(0x4A8F8C); /* 0x00404304: mov eax, dword ptr [0x4a8f8c] */
    ecx = MEM32(0x4A8F84); /* 0x00404309: mov ecx, dword ptr [0x4a8f84] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0040430F: add esp, 0xc */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - eax; /* 0x00404312: sub ecx, eax */
    _flag_k = FK_CMP;
    edx = eax + eax * 8; /* 0x00404314: lea edx, [eax + eax*8] */
    eax = MEM32(0x5AD96C); /* 0x00404317: mov eax, dword ptr [0x5ad96c] */
    PUSH32(esp, 0x24u); /* 0x0040431C: push 0x24 */
    PUSH32(esp, ecx); /* 0x0040431E: push ecx */
    ecx = eax + edx * 4; /* 0x0040431F: lea ecx, [eax + edx*4] */
    PUSH32(esp, ecx); /* 0x00404322: push ecx */
    RECOMP_CALL(sub_0044E270); /* 0x00404323: call 0x44e270 */
    RECOMP_FLAGS_IN();
    eax = MEM32(0x4A8F9C); /* 0x00404328: mov eax, dword ptr [0x4a8f9c] */
    edx = MEM32(0x4A8F94); /* 0x0040432D: mov edx, dword ptr [0x4a8f94] */
    ecx = MEM32(0x5AD978); /* 0x00404333: mov ecx, dword ptr [0x5ad978] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00404339: add esp, 0xc */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    edx = edx - eax; /* 0x0040433C: sub edx, eax */
    _flag_k = FK_CMP;
    eax = eax + eax * 2; /* 0x0040433E: lea eax, [eax + eax*2] */
    PUSH32(esp, 0xCu); /* 0x00404341: push 0xc */
    PUSH32(esp, edx); /* 0x00404343: push edx */
    edx = ecx + eax * 4; /* 0x00404344: lea edx, [ecx + eax*4] */
    PUSH32(esp, edx); /* 0x00404347: push edx */
    RECOMP_CALL(sub_0044E240); /* 0x00404348: call 0x44e240 */
    RECOMP_FLAGS_IN();
    eax = MEM32(0x4A8FAC); /* 0x0040434D: mov eax, dword ptr [0x4a8fac] */
    ecx = MEM32(0x4A8FA4); /* 0x00404352: mov ecx, dword ptr [0x4a8fa4] */
    edx = MEM32(0x5AD968); /* 0x00404358: mov edx, dword ptr [0x5ad968] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0040435E: add esp, 0xc */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - eax; /* 0x00404361: sub ecx, eax */
    _flag_k = FK_CMP;
    PUSH32(esp, 8); /* 0x00404363: push 8 */
    eax = edx + eax * 8; /* 0x00404365: lea eax, [edx + eax*8] */
    PUSH32(esp, ecx); /* 0x00404368: push ecx */
    PUSH32(esp, eax); /* 0x00404369: push eax */
    RECOMP_CALL(sub_0044E270); /* 0x0040436A: call 0x44e270 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0040436F: add esp, 0xc */
    _flag_k = FK_ADD;
    RECOMP_CALL(sub_0044E0A0); /* 0x00404372: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(0x4A9648) = eax; /* 0x00404377: mov dword ptr [0x4a9648], eax */
    RECOMP_CALL(sub_0044E0A0); /* 0x0040437C: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM32(0x4A9618) = eax; /* 0x00404381: mov dword ptr [0x4a9618], eax */
    ecx = MEM32(eax + 0x14); /* 0x00404386: mov ecx, dword ptr [eax + 0x14] */
    edx = MEM32(ecx); /* 0x00404389: mov edx, dword ptr [ecx] */
    MEM32(0x4A961C) = edx; /* 0x0040438B: mov dword ptr [0x4a961c], edx */
    RECOMP_CALL(sub_0044E0A0); /* 0x00404391: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    MEM8(0x4A8E7C) = (uint8_t)(LO8(eax)); /* 0x00404396: mov byte ptr [0x4a8e7c], al */
    RECOMP_CALL(sub_0044E0A0); /* 0x0040439B: call 0x44e0a0 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x004043A0: push eax */
    MEM32(0x5AF2EC) = eax; /* 0x004043A1: mov dword ptr [0x5af2ec], eax */
    RECOMP_CALL(sub_00455180); /* 0x004043A6: call 0x455180 */
    RECOMP_FLAGS_IN();
    MEM32(0x5AF2EC) = eax; /* 0x004043AB: mov dword ptr [0x5af2ec], eax */
    RECOMP_CALL(sub_0044DFA0); /* 0x004043B0: call 0x44dfa0 */
    RECOMP_FLAGS_IN();
    SET_LO8(ebx, MEM8(esp + 0x11)); /* 0x004043B5: mov bl, byte ptr [esp + 0x11] */
    MEM32(0x5AE474) = ebp; /* 0x004043B9: mov dword ptr [0x5ae474], ebp */
    MEM32(0x5AE478) = ebp; /* 0x004043BF: mov dword ptr [0x5ae478], ebp */
    MEM32(0x5AE47C) = ebp; /* 0x004043C5: mov dword ptr [0x5ae47c], ebp */
    MEM8(0x5BF630) = (uint8_t)(LO8(ebx)); /* 0x004043CB: mov byte ptr [0x5bf630], bl */
    MEM8(0x5BF631) = (uint8_t)(3); /* 0x004043D1: mov byte ptr [0x5bf631], 3 */
    RECOMP_CALL(sub_00405400); /* 0x004043D8: call 0x405400 */
    RECOMP_FLAGS_IN();
    RECOMP_CALL(sub_004222E0); /* 0x004043DD: call 0x4222e0 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, 1); /* 0x004043E2: push 1 */
    RECOMP_CALL(sub_00460BE0); /* 0x004043E4: call 0x460be0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004043E9: add esp, 4 */
    _flag_k = FK_ADD;
    RECOMP_CALL(sub_004505B0); /* 0x004043EC: call 0x4505b0 */
    RECOMP_FLAGS_IN();
    /* test LO8(eax), LO8(eax) */ /* 0x004043F1: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_004044AC; /* 0x004043F3: je 0x4044ac */

L_004043F9:
    SET_LO8(ecx, MEM8(0x5AEEC2)); /* 0x004043F9: mov cl, byte ptr [0x5aeec2] */
    SET_LO8(eax, MEM8(0x5BF630)); /* 0x004043FF: mov al, byte ptr [0x5bf630] */
    _flag_a = (uint32_t)(LO8(ecx)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    SET_LO8(ecx, LO8(ecx) - LO8(eax)); /* 0x00404404: sub cl, al */
    _flag_k = FK_NARROW(FK_CMP, 24);
    SET_LO8(eax, MEM8(0x5BF631)); /* 0x00404406: mov al, byte ptr [0x5bf631] */
    _flag_a = (uint32_t)(LO8(ecx)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    SET_LO8(ecx, LO8(ecx) - LO8(eax)); /* 0x0040440B: sub cl, al */
    _flag_k = FK_NARROW(FK_CMP, 24);
    SET_LO8(edx, 4); /* 0x0040440D: mov dl, 4 */
    MEM8(0x5BF630) = (uint8_t)(LO8(ecx)); /* 0x0040440F: mov byte ptr [0x5bf630], cl */
    ecx = MEM32(0x5BEB30); /* 0x00404415: mov ecx, dword ptr [0x5beb30] */
    _flag_a = (uint32_t)((ecx ^ 0x075BD924u)); _flag_b = (uint32_t)((ecx ^ 0x075BD924u));
    ecx = ecx ^ 0x075BD924u; /* 0x0040441B: xor ecx, 0x75bd924 */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(LO8(edx)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    SET_LO8(edx, LO8(edx) - LO8(eax)); /* 0x00404421: sub dl, al */
    _flag_k = FK_NARROW(FK_CMP, 24);
    eax = ecx; /* 0x00404423: mov eax, ecx */
    MEM8(0x5BF631) = (uint8_t)(LO8(edx)); /* 0x00404425: mov byte ptr [0x5bf631], dl */
    if (3u) _cf = (((eax) >> 29) & 1u); /* 0x0040442B: shl eax, 3 */
    if (3u) { _flag_a = recomp_flags_pack((eax << 3u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 3u; /* 0x0040442B: shl eax, 3 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    eax = eax - ecx; /* 0x0040442E: sub eax, ecx */
    _flag_k = FK_CMP;
    eax = eax + eax * 4; /* 0x00404430: lea eax, [eax + eax*4] */
    eax = eax + eax * 4; /* 0x00404433: lea eax, [eax + eax*4] */
    if (4u) _cf = (((eax) >> 28) & 1u); /* 0x00404436: shl eax, 4 */
    if (4u) { _flag_a = recomp_flags_pack((eax << 4u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 4u; /* 0x00404436: shl eax, 4 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    eax = eax + ecx; /* 0x00404439: add eax, ecx */
    _flag_k = FK_ADD;
    eax = eax + eax * 2; /* 0x0040443B: lea eax, [eax + eax*2] */
    esi = ecx + eax * 2; /* 0x0040443E: lea esi, [ecx + eax*2] */
    eax = 0x834E0B5Fu; /* 0x00404441: mov eax, 0x834e0b5f */
    { int64_t _r = (int64_t)(int32_t)eax * (int32_t)(ecx); /* 0x00404446: imul ecx */
      eax = (uint32_t)_r; edx = (uint32_t)(_r >> 32); uint32_t _ov = _r != (int32_t)_r;
      _flag_k = FK_EFLAGS; _flag_a = _ov ? 0x801u : 0u; _flag_b = 0; _cf = _ov; }
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    edx = edx + ecx; /* 0x00404448: add edx, ecx */
    _flag_k = FK_ADD;
    if (16u) _cf = (((edx) >> 15) & 1u); /* 0x0040444A: sar edx, 0x10 */
    if (16u) { _flag_a = recomp_flags_pack(((uint32_t)((int32_t)edx >> 16u)), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    edx = (uint32_t)((int32_t)edx >> 16u);
    ecx = edx; /* 0x0040444D: mov ecx, edx */
    if (31u) _cf = (((ecx) >> 30) & 1u); /* 0x0040444F: shr ecx, 0x1f */
    if (31u) { _flag_a = recomp_flags_pack((ecx >> 31u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx >> 31u; /* 0x0040444F: shr ecx, 0x1f */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    edx = edx + ecx; /* 0x00404452: add edx, ecx */
    _flag_k = FK_ADD;
    eax = edx; /* 0x00404454: mov eax, edx */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(eax);
    _cf = (eax) != 0;
    eax = (uint32_t)(-(int32_t)eax); /* 0x00404456: neg eax */
    _flag_k = FK_CMP;
    if (31u) _cf = (((eax) >> 1) & 1u); /* 0x00404458: shl eax, 0x1f */
    if (31u) { _flag_a = recomp_flags_pack((eax << 31u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 31u; /* 0x00404458: shl eax, 0x1f */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    eax = eax - edx; /* 0x0040445B: sub eax, edx */
    _flag_k = FK_CMP;
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esi = esi - eax; /* 0x0040445D: sub esi, eax */
    _flag_k = FK_CMP;
    MEM32(0x5BEB30) = esi; /* 0x0040445F: mov dword ptr [0x5beb30], esi */
    if (/* sub result */ CMP_NS(_flag_a, _flag_b)) goto L_00404473; /* 0x00404465: jns 0x404473 */

L_00404467:
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(0x7FFFFFFFu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + 0x7FFFFFFFu; /* 0x00404467: add esi, 0x7fffffff */
    _flag_k = FK_ADD;
    MEM32(0x5BEB30) = esi; /* 0x0040446D: mov dword ptr [0x5beb30], esi */

L_00404473:
    eax = esi; /* 0x00404473: mov eax, esi */
    ecx = 5; /* 0x00404475: mov ecx, 5 */
    edx = ((int32_t)eax < 0) ? 0xFFFFFFFFu : 0; /* 0x0040447A: cdq  */
    { int64_t _dividend = ((int64_t)(int32_t)edx << 32) | eax; int32_t _dv = (int32_t)ecx; /* 0x0040447B: idiv ecx */
      if (_dv && !(_dv == -1 && _dividend == INT64_MIN)) { eax = (uint32_t)((int32_t)(_dividend / _dv)); edx = (uint32_t)((int32_t)(_dividend % _dv)); }
      else { eax = 0; edx = 0; } }
    SET_LO8(eax, MEM8(0x5BF632)); /* 0x0040447D: mov al, byte ptr [0x5bf632] */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(1);
    edx = edx + 1; /* 0x00404482: inc edx */
    _flag_k = FK_INC;
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(edx)) << 24;
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    SET_LO8(eax, LO8(eax) + LO8(edx)); /* 0x00404483: add al, dl */
    _flag_k = FK_NARROW(FK_ADD, 24);
    MEM8(0x5BF632) = (uint8_t)(LO8(eax)); /* 0x00404485: mov byte ptr [0x5bf632], al */
    eax = MEM32(0x562318); /* 0x0040448A: mov eax, dword ptr [0x562318] */
    /* cmp eax, ebp */ /* 0x0040448F: cmp eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ebp);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_0040449C; /* 0x00404491: je 0x40449c */

L_00404493:
    PUSH32(esp, eax); /* 0x00404493: push eax */
    RECOMP_CALL(sub_0044EEC0); /* 0x00404494: call 0x44eec0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00404499: add esp, 4 */
    _flag_k = FK_ADD;

L_0040449C:
    MEM32(0x562318) = ebp; /* 0x0040449C: mov dword ptr [0x562318], ebp */
    RECOMP_CALL(sub_0044ED20); /* 0x004044A2: call 0x44ed20 */
    RECOMP_FLAGS_IN();
    MEM32(0x562318) = eax; /* 0x004044A7: mov dword ptr [0x562318], eax */

L_004044AC:
    MEM8(0x5BF630) = (uint8_t)(LO8(ebx)); /* 0x004044AC: mov byte ptr [0x5bf630], bl */
    MEM8(0x5BF631) = (uint8_t)(2); /* 0x004044B2: mov byte ptr [0x5bf631], 2 */
    RECOMP_CALL(sub_004050D0); /* 0x004044B9: call 0x4050d0 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x004044BE: push eax */
    RECOMP_CALL(sub_004050D0); /* 0x004044BF: call 0x4050d0 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x004044C4: push eax */
    RECOMP_CALL(sub_00496140); /* 0x004044C5: call 0x496140 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x004044CA: push eax */
    edx = esp + 0x2C; /* 0x004044CB: lea edx, [esp + 0x2c] */
    PUSH32(esp, 0x004A13ACu); /* 0x004044CF: push 0x4a13ac */
    PUSH32(esp, edx); /* 0x004044D4: push edx */
    RECOMP_CALL(sub_004610AE); /* 0x004044D5: call 0x4610ae */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x004044DA: add esp, 0x14 */
    _flag_k = FK_ADD;
    eax = esp + 0x20; /* 0x004044DD: lea eax, [esp + 0x20] */
    PUSH32(esp, eax); /* 0x004044E1: push eax */
    RECOMP_CALL(sub_0044E2C0); /* 0x004044E2: call 0x44e2c0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004044E7: add esp, 4 */
    _flag_k = FK_ADD;
    ecx = esp + 0x20; /* 0x004044EA: lea ecx, [esp + 0x20] */
    PUSH32(esp, ecx); /* 0x004044EE: push ecx */
    RECOMP_CALL(sub_0044E3D0); /* 0x004044EF: call 0x44e3d0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004044F4: add esp, 4 */
    _flag_k = FK_ADD;
    RECOMP_CALL(sub_004505B0); /* 0x004044F7: call 0x4505b0 */
    RECOMP_FLAGS_IN();
    /* test LO8(eax), LO8(eax) */ /* 0x004044FC: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_004045BA; /* 0x004044FE: je 0x4045ba */

L_00404504:
    SET_LO8(eax, MEM8(0x5BF631)); /* 0x00404504: mov al, byte ptr [0x5bf631] */
    SET_LO8(edx, MEM8(0x5AEEC2)); /* 0x00404509: mov dl, byte ptr [0x5aeec2] */
    SET_LO8(ebx, MEM8(0x5BF630)); /* 0x0040450F: mov bl, byte ptr [0x5bf630] */
    SET_LO8(ecx, 4); /* 0x00404515: mov cl, 4 */
    _flag_a = (uint32_t)(LO8(ecx)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    SET_LO8(ecx, LO8(ecx) - LO8(eax)); /* 0x00404517: sub cl, al */
    _flag_k = FK_NARROW(FK_CMP, 24);
    _flag_a = (uint32_t)(LO8(edx)) << 24; _flag_b = (uint32_t)(LO8(ebx)) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    SET_LO8(edx, LO8(edx) - LO8(ebx)); /* 0x00404519: sub dl, bl */
    _flag_k = FK_NARROW(FK_CMP, 24);
    MEM8(0x5BF631) = (uint8_t)(LO8(ecx)); /* 0x0040451B: mov byte ptr [0x5bf631], cl */
    ecx = MEM32(0x5BEB30); /* 0x00404521: mov ecx, dword ptr [0x5beb30] */
    _flag_a = (uint32_t)((ecx ^ 0x075BD924u)); _flag_b = (uint32_t)((ecx ^ 0x075BD924u));
    ecx = ecx ^ 0x075BD924u; /* 0x00404527: xor ecx, 0x75bd924 */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(LO8(edx)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    SET_LO8(edx, LO8(edx) - LO8(eax)); /* 0x0040452D: sub dl, al */
    _flag_k = FK_NARROW(FK_CMP, 24);
    eax = ecx; /* 0x0040452F: mov eax, ecx */
    MEM8(0x5BF630) = (uint8_t)(LO8(edx)); /* 0x00404531: mov byte ptr [0x5bf630], dl */
    if (3u) _cf = (((eax) >> 29) & 1u); /* 0x00404537: shl eax, 3 */
    if (3u) { _flag_a = recomp_flags_pack((eax << 3u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 3u; /* 0x00404537: shl eax, 3 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    eax = eax - ecx; /* 0x0040453A: sub eax, ecx */
    _flag_k = FK_CMP;
    eax = eax + eax * 4; /* 0x0040453C: lea eax, [eax + eax*4] */
    eax = eax + eax * 4; /* 0x0040453F: lea eax, [eax + eax*4] */
    if (4u) _cf = (((eax) >> 28) & 1u); /* 0x00404542: shl eax, 4 */
    if (4u) { _flag_a = recomp_flags_pack((eax << 4u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 4u; /* 0x00404542: shl eax, 4 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    eax = eax + ecx; /* 0x00404545: add eax, ecx */
    _flag_k = FK_ADD;
    edx = eax + eax * 2; /* 0x00404547: lea edx, [eax + eax*2] */
    eax = 0x834E0B5Fu; /* 0x0040454A: mov eax, 0x834e0b5f */
    esi = ecx + edx * 2; /* 0x0040454F: lea esi, [ecx + edx*2] */
    { int64_t _r = (int64_t)(int32_t)eax * (int32_t)(ecx); /* 0x00404552: imul ecx */
      eax = (uint32_t)_r; edx = (uint32_t)(_r >> 32); uint32_t _ov = _r != (int32_t)_r;
      _flag_k = FK_EFLAGS; _flag_a = _ov ? 0x801u : 0u; _flag_b = 0; _cf = _ov; }
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    edx = edx + ecx; /* 0x00404554: add edx, ecx */
    _flag_k = FK_ADD;
    if (16u) _cf = (((edx) >> 15) & 1u); /* 0x00404556: sar edx, 0x10 */
    if (16u) { _flag_a = recomp_flags_pack(((uint32_t)((int32_t)edx >> 16u)), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    edx = (uint32_t)((int32_t)edx >> 16u);
    eax = edx; /* 0x00404559: mov eax, edx */
    if (31u) _cf = (((eax) >> 30) & 1u); /* 0x0040455B: shr eax, 0x1f */
    if (31u) { _flag_a = recomp_flags_pack((eax >> 31u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax >> 31u; /* 0x0040455B: shr eax, 0x1f */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    edx = edx + eax; /* 0x0040455E: add edx, eax */
    _flag_k = FK_ADD;
    ecx = edx; /* 0x00404560: mov ecx, edx */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(ecx);
    _cf = (ecx) != 0;
    ecx = (uint32_t)(-(int32_t)ecx); /* 0x00404562: neg ecx */
    _flag_k = FK_CMP;
    if (31u) _cf = (((ecx) >> 1) & 1u); /* 0x00404564: shl ecx, 0x1f */
    if (31u) { _flag_a = recomp_flags_pack((ecx << 31u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx << 31u; /* 0x00404564: shl ecx, 0x1f */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - edx; /* 0x00404567: sub ecx, edx */
    _flag_k = FK_CMP;
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esi = esi - ecx; /* 0x00404569: sub esi, ecx */
    _flag_k = FK_CMP;
    MEM32(0x5BEB30) = esi; /* 0x0040456B: mov dword ptr [0x5beb30], esi */
    if (/* sub result */ CMP_NS(_flag_a, _flag_b)) goto L_0040457F; /* 0x00404571: jns 0x40457f */

L_00404573:
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(0x7FFFFFFFu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + 0x7FFFFFFFu; /* 0x00404573: add esi, 0x7fffffff */
    _flag_k = FK_ADD;
    MEM32(0x5BEB30) = esi; /* 0x00404579: mov dword ptr [0x5beb30], esi */

L_0040457F:
    eax = esi; /* 0x0040457F: mov eax, esi */
    ecx = 5; /* 0x00404581: mov ecx, 5 */
    edx = ((int32_t)eax < 0) ? 0xFFFFFFFFu : 0; /* 0x00404586: cdq  */
    { int64_t _dividend = ((int64_t)(int32_t)edx << 32) | eax; int32_t _dv = (int32_t)ecx; /* 0x00404587: idiv ecx */
      if (_dv && !(_dv == -1 && _dividend == INT64_MIN)) { eax = (uint32_t)((int32_t)(_dividend / _dv)); edx = (uint32_t)((int32_t)(_dividend % _dv)); }
      else { eax = 0; edx = 0; } }
    SET_LO8(ebx, MEM8(0x5BF632)); /* 0x00404589: mov bl, byte ptr [0x5bf632] */
    eax = MEM32(0x562318); /* 0x0040458F: mov eax, dword ptr [0x562318] */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(1);
    edx = edx + 1; /* 0x00404594: inc edx */
    _flag_k = FK_INC;
    _flag_a = (uint32_t)(LO8(ebx)) << 24; _flag_b = (uint32_t)(LO8(edx)) << 24;
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    SET_LO8(ebx, LO8(ebx) + LO8(edx)); /* 0x00404595: add bl, dl */
    _flag_k = FK_NARROW(FK_ADD, 24);
    /* cmp eax, ebp */ /* 0x00404597: cmp eax, ebp */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ebp);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM8(0x5BF632) = (uint8_t)(LO8(ebx)); /* 0x00404599: mov byte ptr [0x5bf632], bl */
    if (CMP_EQ(_flag_a, _flag_b)) goto L_004045AA; /* 0x0040459F: je 0x4045aa */

L_004045A1:
    PUSH32(esp, eax); /* 0x004045A1: push eax */
    RECOMP_CALL(sub_0044EEC0); /* 0x004045A2: call 0x44eec0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004045A7: add esp, 4 */
    _flag_k = FK_ADD;

L_004045AA:
    MEM32(0x562318) = ebp; /* 0x004045AA: mov dword ptr [0x562318], ebp */
    RECOMP_CALL(sub_0044ED20); /* 0x004045B0: call 0x44ed20 */
    RECOMP_FLAGS_IN();
    MEM32(0x562318) = eax; /* 0x004045B5: mov dword ptr [0x562318], eax */

L_004045BA:
    PUSH32(esp, 4); /* 0x004045BA: push 4 */
    RECOMP_CALL(sub_00450590); /* 0x004045BC: call 0x450590 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004045C1: add esp, 4 */
    _flag_k = FK_ADD;
    RECOMP_CALL(sub_00404910); /* 0x004045C4: call 0x404910 */
    RECOMP_FLAGS_IN();
    RECOMP_CALL(sub_00406A90); /* 0x004045C9: call 0x406a90 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, 1); /* 0x004045CE: push 1 */
    RECOMP_CALL(sub_00460BE0); /* 0x004045D0: call 0x460be0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004045D5: add esp, 4 */
    _flag_k = FK_ADD;
    RECOMP_CALL(sub_0040C0F0); /* 0x004045D8: call 0x40c0f0 */
    RECOMP_FLAGS_IN();
    ecx = MEM32(0x5BEB30); /* 0x004045DD: mov ecx, dword ptr [0x5beb30] */
    _flag_a = (uint32_t)((ecx ^ 0x075BD924u)); _flag_b = (uint32_t)((ecx ^ 0x075BD924u));
    ecx = ecx ^ 0x075BD924u; /* 0x004045E3: xor ecx, 0x75bd924 */
    _cf = 0;
    _flag_k = FK_TEST;
    eax = ecx; /* 0x004045E9: mov eax, ecx */
    if (3u) _cf = (((eax) >> 29) & 1u); /* 0x004045EB: shl eax, 3 */
    if (3u) { _flag_a = recomp_flags_pack((eax << 3u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 3u; /* 0x004045EB: shl eax, 3 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    eax = eax - ecx; /* 0x004045EE: sub eax, ecx */
    _flag_k = FK_CMP;
    eax = eax + eax * 4; /* 0x004045F0: lea eax, [eax + eax*4] */
    eax = eax + eax * 4; /* 0x004045F3: lea eax, [eax + eax*4] */
    if (4u) _cf = (((eax) >> 28) & 1u); /* 0x004045F6: shl eax, 4 */
    if (4u) { _flag_a = recomp_flags_pack((eax << 4u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax << 4u; /* 0x004045F6: shl eax, 4 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    eax = eax + ecx; /* 0x004045F9: add eax, ecx */
    _flag_k = FK_ADD;
    edx = eax + eax * 2; /* 0x004045FB: lea edx, [eax + eax*2] */
    eax = 0x834E0B5Fu; /* 0x004045FE: mov eax, 0x834e0b5f */
    esi = ecx + edx * 2; /* 0x00404603: lea esi, [ecx + edx*2] */
    { int64_t _r = (int64_t)(int32_t)eax * (int32_t)(ecx); /* 0x00404606: imul ecx */
      eax = (uint32_t)_r; edx = (uint32_t)(_r >> 32); uint32_t _ov = _r != (int32_t)_r;
      _flag_k = FK_EFLAGS; _flag_a = _ov ? 0x801u : 0u; _flag_b = 0; _cf = _ov; }
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    edx = edx + ecx; /* 0x00404608: add edx, ecx */
    _flag_k = FK_ADD;
    if (16u) _cf = (((edx) >> 15) & 1u); /* 0x0040460A: sar edx, 0x10 */
    if (16u) { _flag_a = recomp_flags_pack(((uint32_t)((int32_t)edx >> 16u)), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    edx = (uint32_t)((int32_t)edx >> 16u);
    eax = edx; /* 0x0040460D: mov eax, edx */
    if (31u) _cf = (((eax) >> 30) & 1u); /* 0x0040460F: shr eax, 0x1f */
    if (31u) { _flag_a = recomp_flags_pack((eax >> 31u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    eax = eax >> 31u; /* 0x0040460F: shr eax, 0x1f */
    _flag_a = (uint32_t)(edx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    edx = edx + eax; /* 0x00404612: add edx, eax */
    _flag_k = FK_ADD;
    ecx = edx; /* 0x00404614: mov ecx, edx */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(ecx);
    _cf = (ecx) != 0;
    ecx = (uint32_t)(-(int32_t)ecx); /* 0x00404616: neg ecx */
    _flag_k = FK_CMP;
    if (31u) _cf = (((ecx) >> 1) & 1u); /* 0x00404618: shl ecx, 0x1f */
    if (31u) { _flag_a = recomp_flags_pack((ecx << 31u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx << 31u; /* 0x00404618: shl ecx, 0x1f */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - edx; /* 0x0040461B: sub ecx, edx */
    _flag_k = FK_CMP;
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(ecx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esi = esi - ecx; /* 0x0040461D: sub esi, ecx */
    _flag_k = FK_CMP;
    MEM32(0x5BEB30) = esi; /* 0x0040461F: mov dword ptr [0x5beb30], esi */
    if (/* sub result */ CMP_NS(_flag_a, _flag_b)) goto L_00404633; /* 0x00404625: jns 0x404633 */

L_00404627:
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(0x7FFFFFFFu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + 0x7FFFFFFFu; /* 0x00404627: add esi, 0x7fffffff */
    _flag_k = FK_ADD;
    MEM32(0x5BEB30) = esi; /* 0x0040462D: mov dword ptr [0x5beb30], esi */

L_00404633:
    MEM32(0x5BF704) = esi; /* 0x00404633: mov dword ptr [0x5bf704], esi */
    RECOMP_CALL(sub_00403440); /* 0x00404639: call 0x403440 */
    RECOMP_FLAGS_IN();
    /* cmp MEM8(0x5AE2A0), 5 */ /* 0x0040463E: cmp byte ptr [0x5ae2a0], 5 */
    _flag_a = (uint32_t)(MEM8(0x5AE2A0)) << 24; _flag_b = (uint32_t)(5) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_0040467C; /* 0x00404645: jne 0x40467c */

L_00404647:
    _flag_a = (uint32_t)(0) << 24; _flag_b = (uint32_t)(0) << 24;
    SET_LO8(ebx, 0); /* 0x00404647: xor bl, bl */
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    RECOMP_CALL(sub_00410F90); /* 0x00404649: call 0x410f90 */
    RECOMP_FLAGS_IN();
    /* test LO8(eax), LO8(eax) */ /* 0x0040464E: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_0040465E; /* 0x00404650: je 0x40465e */

L_00404652:
    PUSH32(esp, 8); /* 0x00404652: push 8 */
    RECOMP_CALL(sub_0044AF00); /* 0x00404654: call 0x44af00 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00404659: add esp, 4 */
    _flag_k = FK_ADD;
    SET_LO8(ebx, 1); /* 0x0040465C: mov bl, 1 */

L_0040465E:
    RECOMP_CALL(sub_00410F50); /* 0x0040465E: call 0x410f50 */
    RECOMP_FLAGS_IN();
    /* test LO8(eax), LO8(eax) */ /* 0x00404663: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_00404673; /* 0x00404665: je 0x404673 */

L_00404667:
    PUSH32(esp, 4); /* 0x00404667: push 4 */
    RECOMP_CALL(sub_0044AF00); /* 0x00404669: call 0x44af00 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0040466E: add esp, 4 */
    _flag_k = FK_ADD;
    SET_LO8(ebx, 1); /* 0x00404671: mov bl, 1 */

L_00404673:
    /* test LO8(ebx), LO8(ebx) */ /* 0x00404673: test bl, bl */
    _flag_a = (uint32_t)(LO8(ebx)) << 24; _flag_b = (uint32_t)(LO8(ebx)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_0040467C; /* 0x00404675: je 0x40467c */

L_00404677:
    RECOMP_CALL(sub_00406AE0); /* 0x00404677: call 0x406ae0 */
    RECOMP_FLAGS_IN();

L_0040467C:
    PUSH32(esp, 1); /* 0x0040467C: push 1 */
    RECOMP_CALL(sub_00450590); /* 0x0040467E: call 0x450590 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00404683: add esp, 4 */
    _flag_k = FK_ADD;

L_00404686:
    SET_LO8(eax, MEM8(0x5AE2A0)); /* 0x00404686: mov al, byte ptr [0x5ae2a0] */
    /* cmp LO8(eax), 5 */ /* 0x0040468B: cmp al, 5 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(5) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00404693; /* 0x0040468D: je 0x404693 */

L_0040468F:
    /* cmp LO8(eax), 3 */ /* 0x0040468F: cmp al, 3 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(3) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_004046C9; /* 0x00404691: jne 0x4046c9 */

L_00404693:
    SET_LO8(eax, MEM8(0x4A8E7C)); /* 0x00404693: mov al, byte ptr [0x4a8e7c] */
    /* test LO8(eax), LO8(eax) */ /* 0x00404698: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_004046C9; /* 0x0040469A: je 0x4046c9 */

L_0040469C:
    edx = MEM32(0x5AF2EC); /* 0x0040469C: mov edx, dword ptr [0x5af2ec] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    esi = 0; /* 0x004046A2: xor esi, esi */
    _cf = 0;
    _flag_k = FK_TEST;
    PUSH32(esp, esi); /* 0x004046A4: push esi */
    PUSH32(esp, edx); /* 0x004046A5: push edx */
    RECOMP_CALL(sub_0040AD50); /* 0x004046A6: call 0x40ad50 */
    RECOMP_FLAGS_IN();
    eax = MEM32(0x5AF2EC); /* 0x004046AB: mov eax, dword ptr [0x5af2ec] */
    ecx = MEM32(0x5ACE68); /* 0x004046B0: mov ecx, dword ptr [0x5ace68] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x004046B6: add esp, 8 */
    _flag_k = FK_ADD;
    PUSH32(esp, esi); /* 0x004046B9: push esi */
    PUSH32(esp, esi); /* 0x004046BA: push esi */
    PUSH32(esp, eax); /* 0x004046BB: push eax */
    PUSH32(esp, ecx); /* 0x004046BC: push ecx */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x004046BD: push -1 */
    RECOMP_CALL(sub_00453E90); /* 0x004046BF: call 0x453e90 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x004046C4: add esp, 0x14 */
    _flag_k = FK_ADD;
    goto L_004046CB; /* 0x004046C7: jmp 0x4046cb */

L_004046C9:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    esi = 0; /* 0x004046C9: xor esi, esi */
    _cf = 0;
    _flag_k = FK_TEST;

L_004046CB:
    PUSH32(esp, 0x005AEED8u); /* 0x004046CB: push 0x5aeed8 */
    RECOMP_CALL(sub_00412B60); /* 0x004046D0: call 0x412b60 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004046D5: add esp, 4 */
    _flag_k = FK_ADD;
    RECOMP_CALL(sub_0042F080); /* 0x004046D8: call 0x42f080 */
    RECOMP_FLAGS_IN();
    RECOMP_CALL(sub_0040FC30); /* 0x004046DD: call 0x40fc30 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, 1); /* 0x004046E2: push 1 */
    MEM32(0x4A133C) = esi; /* 0x004046E4: mov dword ptr [0x4a133c], esi */
    RECOMP_CALL(sub_00460BE0); /* 0x004046EA: call 0x460be0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004046EF: add esp, 4 */
    _flag_k = FK_ADD;
    RECOMP_CALL(sub_00460180); /* 0x004046F2: call 0x460180 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, 0x005C4320u); /* 0x004046F7: push 0x5c4320 */
    RECOMP_CALL(sub_00461070); /* 0x004046FC: call 0x461070 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00404701: add esp, 4 */
    _flag_k = FK_ADD;
    MEM8(0x4A9614) = (uint8_t)(0); /* 0x00404704: mov byte ptr [0x4a9614], 0 */
    RECOMP_CALL(sub_004251A0); /* 0x0040470B: call 0x4251a0 */
    RECOMP_FLAGS_IN();
    RECOMP_CALL(sub_0042F110); /* 0x00404710: call 0x42f110 */
    RECOMP_FLAGS_IN();
    RECOMP_CALL(sub_0042F700); /* 0x00404715: call 0x42f700 */
    RECOMP_FLAGS_IN();
    RECOMP_CALL(sub_0042F700); /* 0x0040471A: call 0x42f700 */
    RECOMP_FLAGS_IN();
    MEM32(0x5AEED4) = esi; /* 0x0040471F: mov dword ptr [0x5aeed4], esi */
    MEM32(0x5AEEE8) = esi; /* 0x00404725: mov dword ptr [0x5aeee8], esi */
    RECOMP_CALL(sub_00462D30); /* 0x0040472B: call 0x462d30 */
    RECOMP_FLAGS_IN();
    edx = esp + 0x124; /* 0x00404730: lea edx, [esp + 0x124] */
    MEM8(esp + 0x124) = (uint8_t)(0); /* 0x00404737: mov byte ptr [esp + 0x124], 0 */
    PUSH32(esp, edx); /* 0x0040473F: push edx */
    PUSH32(esp, 0x104u); /* 0x00404740: push 0x104 */
    PUSH32(esp, 0x004A13A0u); /* 0x00404745: push 0x4a13a0 */
    PUSH32(esp, 0x004A1158u); /* 0x0040474A: push 0x4a1158 */
    RECOMP_CALL(sub_00405C60); /* 0x0040474F: call 0x405c60 */
    RECOMP_FLAGS_IN();
    SET_LO8(eax, MEM8(0x5AEEC9)); /* 0x00404754: mov al, byte ptr [0x5aeec9] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x00404759: add esp, 0x10 */
    r114_apply_ini(esp+0x124u);
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    ebx = 0; /* 0x0040475C: xor ebx, ebx */
    _cf = 0;
    _flag_k = FK_TEST;
    /* test LO8(eax), LO8(eax) */ /* 0x0040475E: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    MEM8(0x5AEEC8) = (uint8_t)(LO8(ebx)); /* 0x00404760: mov byte ptr [0x5aeec8], bl */
    if (TEST_Z(_flag_a, _flag_b)) goto L_004047AA; /* 0x00404766: jbe 0x4047aa */

L_00404768:
    eax = MEM32(0x5AE4A4); /* 0x00404768: mov eax, dword ptr [0x5ae4a4] */
    ecx = esp + 0x124; /* 0x0040476D: lea ecx, [esp + 0x124] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(esi);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    eax = eax + esi; /* 0x00404774: add eax, esi */
    _flag_k = FK_ADD;
    PUSH32(esp, eax); /* 0x00404776: push eax */
    PUSH32(esp, ecx); /* 0x00404777: push ecx */
    RECOMP_CALL(sub_00461358); /* 0x00404778: call 0x461358 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x0040477D: add esp, 8 */
    _flag_k = FK_ADD;
    /* test eax, eax */ /* 0x00404780: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_004047A4; /* 0x00404782: je 0x4047a4 */

L_00404784:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    edx = 0; /* 0x00404784: xor edx, edx */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(1);
    ebx = ebx + 1; /* 0x00404786: inc ebx */
    _flag_k = FK_INC;
    SET_LO8(edx, MEM8(0x5AEEC9)); /* 0x00404787: mov dl, byte ptr [0x5aeec9] */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(0x28u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + 0x28u; /* 0x0040478D: add esi, 0x28 */
    _flag_k = FK_ADD;
    /* cmp ebx, edx */ /* 0x00404790: cmp ebx, edx */
    _flag_a = (uint32_t)(ebx); _flag_b = (uint32_t)(edx);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_L(_flag_a, _flag_b)) goto L_00404768; /* 0x00404792: jl 0x404768 */

L_00404794:
    RECOMP_CALL(sub_00421850); /* 0x00404794: call 0x421850 */
    RECOMP_FLAGS_IN();
    edi = POP32_VAL(esp); /* 0x00404799: pop edi */
    esi = POP32_VAL(esp); /* 0x0040479A: pop esi */
    ebp = POP32_VAL(esp); /* 0x0040479B: pop ebp */
    ebx = POP32_VAL(esp); /* 0x0040479C: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x490u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x490u; /* 0x0040479D: add esp, 0x490 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004047A3: ret  */

L_004047A4:
    MEM8(0x5AEEC8) = (uint8_t)LO8(ebx);
    fprintf(stderr, "[LOC103A] Selected LanguageID=%u\n",
            (unsigned)MEM8(0x5AEEC8));
    /* nop */ /* 0x004047A4: nop  */
    /* nop */ /* 0x004047A5: nop  */
    /* nop */ /* 0x004047A6: nop  */
    /* nop */ /* 0x004047A7: nop  */
    /* nop */ /* 0x004047A8: nop  */
    /* nop */ /* 0x004047A9: nop  */
    ;

L_004047AA:
    RECOMP_CALL(sub_00421850); /* 0x004047AA: call 0x421850 */
    RECOMP_FLAGS_IN();
    edi = POP32_VAL(esp); /* 0x004047AF: pop edi */
    esi = POP32_VAL(esp); /* 0x004047B0: pop esi */
    ebp = POP32_VAL(esp); /* 0x004047B1: pop ebp */
    ebx = POP32_VAL(esp); /* 0x004047B2: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x490u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x490u; /* 0x004047B3: add esp, 0x490 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004047B9: ret  */

}

void sub_0046CF10(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x0046CF10u);

L_0046CF10:
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esp = esp - 0x14u; /* 0x0046CF10: sub esp, 0x14 */
    _flag_k = FK_CMP;
    eax = MEM32(esp + 0x1C); /* 0x0046CF13: mov eax, dword ptr [esp + 0x1c] */
    PUSH32(esp, ebx); /* 0x0046CF17: push ebx */
    PUSH32(esp, ebp); /* 0x0046CF18: push ebp */
    PUSH32(esp, esi); /* 0x0046CF19: push esi */
    ebp = MEM32(eax + (-0x8)); /* 0x0046CF1A: mov ebp, dword ptr [eax - 8] */
    ecx = esp + 0x10; /* 0x0046CF1D: lea ecx, [esp + 0x10] */
    PUSH32(esp, edi); /* 0x0046CF21: push edi */
    edi = MEM32(esp + 0x28); /* 0x0046CF22: mov edi, dword ptr [esp + 0x28] */
    PUSH32(esp, ecx); /* 0x0046CF26: push ecx */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    esi = 0; /* 0x0046CF27: xor esi, esi */
    _cf = 0;
    _flag_k = FK_TEST;
    PUSH32(esp, eax); /* 0x0046CF29: push eax */
    PUSH32(esp, edi); /* 0x0046CF2A: push edi */
    MEM32(esp + 0x38) = esi; /* 0x0046CF2B: mov dword ptr [esp + 0x38], esi */
    RECOMP_CALL(sub_00484520); /* 0x0046CF2F: call 0x484520 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0046CF34: add esp, 0xc */
    _flag_k = FK_ADD;
    /* cmp ebp, 0xF2u */ /* 0x0046CF37: cmp ebp, 0xf2 */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(0xF2u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    ebx = eax; /* 0x0046CF3D: mov ebx, eax */
    if (CMP_EQ(_flag_a, _flag_b)) goto L_0046CF79; /* 0x0046CF3F: je 0x46cf79 */

L_0046CF41:
    edx = esp + 0x14; /* 0x0046CF41: lea edx, [esp + 0x14] */
    PUSH32(esp, edx); /* 0x0046CF45: push edx */
    RECOMP_CALL(sub_00486360); /* 0x0046CF46: call 0x486360 */
    RECOMP_FLAGS_IN();
    esi = eax; /* 0x0046CF4B: mov esi, eax */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0046CF4D: add esp, 4 */
    _flag_k = FK_ADD;
    /* test esi, esi */ /* 0x0046CF50: test esi, esi */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(esi);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_0046CF68; /* 0x0046CF52: je 0x46cf68 */

L_0046CF54:
    edi = esi; /* 0x0046CF54: mov edi, esi */
    _flag_a = (uint32_t)((ecx | 0xFFFFFFFFu)); _flag_b = (uint32_t)((ecx | 0xFFFFFFFFu));
    ecx = ecx | 0xFFFFFFFFu; /* 0x0046CF56: or ecx, 0xffffffff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0046CF59: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    if (ecx) { uint32_t _a = 0, _b = 0; while (ecx) { _a = LO8(eax); _b = MEM8(edi); edi += _df; ecx--; if (_a == _b) break; } _flag_a = _a; _flag_b = _b; _cf = (uint32_t)CMP_B(_a, _b); _flag_k = FK_CMP; } /* 0x0046CF5B: repne scasb al, byte ptr es:[edi] */
    edi = MEM32(esp + 0x28); /* 0x0046CF5D: mov edi, dword ptr [esp + 0x28] */
    ecx = ~ecx; /* 0x0046CF61: not ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx - 1; /* 0x0046CF63: dec ecx */
    _flag_k = FK_DEC;
    MEM32(esp + 0x2C) = ecx; /* 0x0046CF64: mov dword ptr [esp + 0x2c], ecx */

L_0046CF68:
    eax = esp + 0x14; /* 0x0046CF68: lea eax, [esp + 0x14] */
    PUSH32(esp, eax); /* 0x0046CF6C: push eax */
    PUSH32(esp, ebx); /* 0x0046CF6D: push ebx */
    PUSH32(esp, edi); /* 0x0046CF6E: push edi */
    RECOMP_CALL(sub_00484520); /* 0x0046CF6F: call 0x484520 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0046CF74: add esp, 0xc */
    _flag_k = FK_ADD;
    ebx = eax; /* 0x0046CF77: mov ebx, eax */

L_0046CF79:
    eax = MEM32(esp + 0x14); /* 0x0046CF79: mov eax, dword ptr [esp + 0x14] */
    ecx = ebp + (-0xEF); /* 0x0046CF7D: lea ecx, [ebp - 0xef] */
    /* cmp ecx, 3 */ /* 0x0046CF83: cmp ecx, 3 */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(esp + 0x28) = eax; /* 0x0046CF86: mov dword ptr [esp + 0x28], eax */
    if (CMP_A(_flag_a, _flag_b)) goto L_0046D04A; /* 0x0046CF8A: ja 0x46d04a */

L_0046CF90:
    { uint32_t _jt = MEM32(ecx * 4 + 0x46D054); /* 0x0046CF90: jmp dword ptr [ecx*4 + 0x46d054] */
    switch (_jt) {
    case 0x0046CF97u: goto L_0046CF97;
    case 0x0046CFCAu: goto L_0046CFCA;
    case 0x0046D024u: goto L_0046D024;
    default: RECOMP_ITAIL(_jt); return;
    } }

L_0046CF97:
    edx = MEM32(0x5AE4A4); /* 0x0046CF97: mov edx, dword ptr [0x5ae4a4] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);

    {
        int previous=h114_old_choice();
        uint32_t requested = loc103l7_selection(eax);
        int h_ok=1; H114_SYNC(h_ok); if(!h_ok)requested=h114_revert(previous);
        unsigned active = MEM8(0x5AEEC8);
        unsigned count = MEM8(0x5AEEC9);

        fprintf(stderr,
            "[LOC103E] SETTER requested=%u active=%u count=%u\n",
            requested, active, count);

        if (count > 0 && requested < count) {
            
            MEM8(0x5AEEC8) = (uint8_t)requested;
            eax = requested;
            H114_RELOAD();
            if(h_ok)persist119u();

            fprintf(stderr,
                "[LOC103F] LANGUAGE CHANGED %u -> %u\n",
                active, requested);

        } else {
            eax = active < count ? active : 0;
        }

        fprintf(stderr,
            "[LOC103E] SAVING LANGUAGE=%u\n", eax);
    }

    _cf = 0;
    _flag_k = FK_TEST;
    /* nop */ /* 0x0046CF9F: nop  */
    /* nop */ /* 0x0046CFA0: nop  */
    /* nop */ /* 0x0046CFA1: nop  */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x0046CFA2: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    ecx = eax + eax * 4; /* 0x0046CFA7: lea ecx, [eax + eax*4] */
    eax = edx + ecx * 8; /* 0x0046CFAA: lea eax, [edx + ecx*8] */
    PUSH32(esp, eax); /* 0x0046CFAD: push eax */
    PUSH32(esp, 0x004A13A0u); /* 0x0046CFAE: push 0x4a13a0 */
    PUSH32(esp, 0x004A1158u); /* 0x0046CFB3: push 0x4a1158 */
    RECOMP_CALL(sub_00405CE0); /* 0x0046CFB8: call 0x405ce0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0046CFBD: add esp, 0xc */
    _flag_k = FK_ADD;
    eax = ebx; /* 0x0046CFC0: mov eax, ebx */
    edi = POP32_VAL(esp); /* 0x0046CFC2: pop edi */
    esi = POP32_VAL(esp); /* 0x0046CFC3: pop esi */
    ebp = POP32_VAL(esp); /* 0x0046CFC4: pop ebp */
    ebx = POP32_VAL(esp); /* 0x0046CFC5: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x0046CFC6: add esp, 0x14 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x0046CFC9: ret  */

L_0046CFCA:
    /* test LO16(eax), LO16(eax) */ /* 0x0046CFCA: test ax, ax */
    _flag_a = (uint32_t)(LO16(eax)) << 16; _flag_b = (uint32_t)(LO16(eax)) << 16;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 16);
    if (TEST_S(_flag_a, _flag_b)) goto L_0046D04A; /* 0x0046CFCD: jl 0x46d04a */

L_0046CFCF:
    /* cmp LO16(eax), MEM16(esp + 0x2C) */ /* 0x0046CFCF: cmp ax, word ptr [esp + 0x2c] */
    _flag_a = (uint32_t)(LO16(eax)) << 16; _flag_b = (uint32_t)(MEM16(esp + 0x2C)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    if (CMP_GE(_flag_a, _flag_b)) goto L_0046D04A; /* 0x0046CFD4: jge 0x46d04a */

L_0046CFD6:
    ecx = esp + 0x14; /* 0x0046CFD6: lea ecx, [esp + 0x14] */
    PUSH32(esp, ecx); /* 0x0046CFDA: push ecx */
    PUSH32(esp, ebx); /* 0x0046CFDB: push ebx */
    PUSH32(esp, edi); /* 0x0046CFDC: push edi */
    RECOMP_CALL(sub_00484520); /* 0x0046CFDD: call 0x484520 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esp + 0x20); /* 0x0046CFE2: mov edx, dword ptr [esp + 0x20] */
    ebx = eax; /* 0x0046CFE6: mov ebx, eax */
    eax = (int32_t)(int16_t)MEM16(esp + 0x34); /* 0x0046CFE8: movsx eax, word ptr [esp + 0x34] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0046CFED: add esp, 0xc */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + eax; /* 0x0046CFF0: add esi, eax */
    _flag_k = FK_ADD;
    /* cmp ebp, 0xEFu */ /* 0x0046CFF2: cmp ebp, 0xef */
    _flag_a = (uint32_t)(ebp); _flag_b = (uint32_t)(0xEFu);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(esp + 0x10) = edx; /* 0x0046CFF8: mov dword ptr [esp + 0x10], edx */
    if (CMP_NE(_flag_a, _flag_b)) goto L_0046D014; /* 0x0046CFFC: jne 0x46d014 */

L_0046CFFE:
    ecx = (int32_t)(int16_t)MEM16(esp + 0x2C); /* 0x0046CFFE: movsx ecx, word ptr [esp + 0x2c] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - eax; /* 0x0046D003: sub ecx, eax */
    _flag_k = FK_CMP;
    edx = esi + 0x1; /* 0x0046D005: lea edx, [esi + 1] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(1);
    ecx = ecx + 1; /* 0x0046D008: inc ecx */
    _flag_k = FK_INC;
    PUSH32(esp, ecx); /* 0x0046D009: push ecx */
    PUSH32(esp, esi); /* 0x0046D00A: push esi */
    PUSH32(esp, edx); /* 0x0046D00B: push edx */
    RECOMP_CALL(sub_00461328); /* 0x0046D00C: call 0x461328 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0046D011: add esp, 0xc */
    _flag_k = FK_ADD;

L_0046D014:
    SET_LO8(eax, MEM8(esp + 0x10)); /* 0x0046D014: mov al, byte ptr [esp + 0x10] */
    MEM8(esi) = (uint8_t)(LO8(eax)); /* 0x0046D018: mov byte ptr [esi], al */
    eax = ebx; /* 0x0046D01A: mov eax, ebx */
    edi = POP32_VAL(esp); /* 0x0046D01C: pop edi */
    esi = POP32_VAL(esp); /* 0x0046D01D: pop esi */
    ebp = POP32_VAL(esp); /* 0x0046D01E: pop ebp */
    ebx = POP32_VAL(esp); /* 0x0046D01F: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x0046D020: add esp, 0x14 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x0046D023: ret  */

L_0046D024:
    /* test LO16(eax), LO16(eax) */ /* 0x0046D024: test ax, ax */
    _flag_a = (uint32_t)(LO16(eax)) << 16; _flag_b = (uint32_t)(LO16(eax)) << 16;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 16);
    if (TEST_S(_flag_a, _flag_b)) goto L_0046D04A; /* 0x0046D027: jl 0x46d04a */

L_0046D029:
    ecx = MEM32(esp + 0x2C); /* 0x0046D029: mov ecx, dword ptr [esp + 0x2c] */
    /* cmp LO16(eax), LO16(ecx) */ /* 0x0046D02D: cmp ax, cx */
    _flag_a = (uint32_t)(LO16(eax)) << 16; _flag_b = (uint32_t)(LO16(ecx)) << 16;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 16);
    if (CMP_GE(_flag_a, _flag_b)) goto L_0046D04A; /* 0x0046D030: jge 0x46d04a */

L_0046D032:
    eax = (int32_t)(int16_t)LO16(eax); /* 0x0046D032: movsx eax, ax */
    ecx = (int32_t)(int16_t)LO16(ecx); /* 0x0046D035: movsx ecx, cx */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esi = esi + eax; /* 0x0046D038: add esi, eax */
    _flag_k = FK_ADD;
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - eax; /* 0x0046D03A: sub ecx, eax */
    _flag_k = FK_CMP;
    PUSH32(esp, ecx); /* 0x0046D03C: push ecx */
    edx = esi + 0x1; /* 0x0046D03D: lea edx, [esi + 1] */
    PUSH32(esp, edx); /* 0x0046D040: push edx */
    PUSH32(esp, esi); /* 0x0046D041: push esi */
    RECOMP_CALL(sub_00461328); /* 0x0046D042: call 0x461328 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0046D047: add esp, 0xc */
    _flag_k = FK_ADD;

L_0046D04A:
    edi = POP32_VAL(esp); /* 0x0046D04A: pop edi */
    esi = POP32_VAL(esp); /* 0x0046D04B: pop esi */
    eax = ebx; /* 0x0046D04C: mov eax, ebx */
    ebp = POP32_VAL(esp); /* 0x0046D04E: pop ebp */
    ebx = POP32_VAL(esp); /* 0x0046D04F: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x0046D050: add esp, 0x14 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x0046D053: ret  */

}

void sub_0046CF97(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x0046CF97u);

L_0046CF97:
    edx = MEM32(0x5AE4A4); /* 0x0046CF97: mov edx, dword ptr [0x5ae4a4] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);

    {
        int previous=h114_old_choice();
        uint32_t requested = loc103l7_selection(eax);
        int h_ok=1; H114_SYNC(h_ok); if(!h_ok)requested=h114_revert(previous);
        unsigned active = MEM8(0x5AEEC8);
        unsigned count = MEM8(0x5AEEC9);

        fprintf(stderr,
            "[LOC103E] SETTER requested=%u active=%u count=%u\n",
            requested, active, count);

        if (count > 0 && requested < count) {
            
            MEM8(0x5AEEC8) = (uint8_t)requested;
            eax = requested;
            H114_RELOAD();
            if(h_ok)persist119u();

            fprintf(stderr,
                "[LOC103F] LANGUAGE CHANGED %u -> %u\n",
                active, requested);

        } else {
            eax = active < count ? active : 0;
        }

        fprintf(stderr,
            "[LOC103E] SAVING LANGUAGE=%u\n", eax);
    }

    _cf = 0;
    _flag_k = FK_TEST;
    /* nop */ /* 0x0046CF9F: nop  */
    /* nop */ /* 0x0046CFA0: nop  */
    /* nop */ /* 0x0046CFA1: nop  */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x0046CFA2: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    ecx = eax + eax * 4; /* 0x0046CFA7: lea ecx, [eax + eax*4] */
    eax = edx + ecx * 8; /* 0x0046CFAA: lea eax, [edx + ecx*8] */
    PUSH32(esp, eax); /* 0x0046CFAD: push eax */
    PUSH32(esp, 0x004A13A0u); /* 0x0046CFAE: push 0x4a13a0 */
    PUSH32(esp, 0x004A1158u); /* 0x0046CFB3: push 0x4a1158 */
    RECOMP_CALL(sub_00405CE0); /* 0x0046CFB8: call 0x405ce0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0046CFBD: add esp, 0xc */
    _flag_k = FK_ADD;
    eax = ebx; /* 0x0046CFC0: mov eax, ebx */
    edi = POP32_VAL(esp); /* 0x0046CFC2: pop edi */
    esi = POP32_VAL(esp); /* 0x0046CFC3: pop esi */
    ebp = POP32_VAL(esp); /* 0x0046CFC4: pop ebp */
    ebx = POP32_VAL(esp); /* 0x0046CFC5: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x14u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x14u; /* 0x0046CFC6: add esp, 0x14 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x0046CFC9: ret  */

}

void sub_00498640(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x00498640u);

L_00498640:
    eax = MEM32(esp + 0x4); /* 0x00498640: mov eax, dword ptr [esp + 4] */

    if (eax == 0xffffffffu) {
        eax = 0;
        _flag_a = 0;
        _flag_b = 0;
        _cf = 0;
        _flag_k = FK_TEST;
        RECOMP_FLAGS_OUT();
        esp += 4;
        return;
    }

    RECOMP_ITAIL(0x0049864Cu);
    return;
}


void sub_0042F860(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x0042F860u);

L_0042F860:
    eax = MEM32(esp + 0x4); /* 0x0042F860: mov eax, dword ptr [esp + 4] */
    /* test eax, eax */ /* 0x0042F864: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_0042F875; /* 0x0042F866: je 0x42f875 */

L_0042F868:
    ecx = MEM32(eax + 0xC); /* 0x0042F868: mov ecx, dword ptr [eax + 0xc] */
    /* test ecx, ecx */ /* 0x0042F86B: test ecx, ecx */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(ecx);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_LE(_flag_a, _flag_b)) goto L_0042F875; /* 0x0042F86D: jle 0x42f875 */

L_0042F86F:
    eax = 1; /* 0x0042F86F: mov eax, 1 */
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x0042F874: ret */

L_0042F875:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x0042F875: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x0042F877: ret  */

}


static void loc103b_trace(uint32_t id, uint32_t ptr)
{
    static uint32_t seen[256][64];
    static unsigned char used[256][64];

    if (id < 20000 || id >= 20064)
        return;

    unsigned lang = MEM8(0x5AEEC8);
    unsigned count = MEM8(0x5AEEC9);
    unsigned idx = id - 20000;

    if (used[lang][idx] && seen[lang][idx] == ptr)
        return;

    used[lang][idx] = 1;
    seen[lang][idx] = ptr;

    fprintf(stderr,
        "[LOC103B] ID=%u LANG=%u COUNT=%u "
        "META=%08X TEXT=%08X PTR=%08X VALUE=\"",
        id, lang, count,
        MEM32(0x5AE4A4),
        MEM32(0x5AD94C),
        ptr);

    if (ptr) {
        for (unsigned i = 0; i < 40; i++) {
            unsigned c = MEM8(ptr + i);

            if (!c)
                break;

            if (c >= 32 && c < 127)
                fputc(c, stderr);
            else
                fprintf(stderr, "\\x%02X", c);
        }
    }

    fprintf(stderr, "\"\n");
}


static int loc103c_equals(uint32_t ptr, const char *str)
{
    if (!ptr)
        return 0;

    for (unsigned i = 0; i < 32; i++) {
        unsigned a = MEM8(ptr + i);
        unsigned b = (unsigned char)str[i];

        if (a != b)
            return 0;

        if (!a)
            return 1;
    }

    return 0;
}


static uint32_t loc103l6_labels[20];

static void loc103l6_record(uint32_t id, uint32_t ptr)
{
    if (id < 20022 || id > 20041 || !ptr)
        return;

    unsigned slot = id - 20022;

    if (loc103l6_labels[slot] != ptr) {
        loc103l6_labels[slot] = ptr;

        fprintf(stderr,
            "[LOC103L6] LABEL ID=%u PTR=%08X\n",
            id, ptr);
    }
}


#include <SDL2/SDL_scancode.h>

extern int (*hle_screen_key_hook)(int, int);


/* 114F: immutable bank, process-lifetime guest strings, original menu renderer. */
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
extern uint32_t res108_alloc(unsigned);
extern int (*hle_screen_key_hook)(int,int);
static int loc103l7_armed,loc103l7_owned[4];
static int (*loc103l7_previous_hook)(int,int);
static uint32_t loc103l7_slot(unsigned i){return 0x0058E760u+28u*i;}
static const char *const f114_codes[14]={"en","pl","fr","es","it","de","nl","sv","da","no","fi","pt","ru","cs"};
static const unsigned f114_ids[14]={0,0,1,2,3,4,9,5,6,7,8,0,0,0};
static const char *const f114_names[3][5]={{"ENGLISH","POLSKI","FRANCAIS","Espa\361ol","Italiano"},{"Deutsch","Nederlands","Svenska","Dansk","Norsk"},{"Suomi","Portugu\352s","Russian","Cestina",""}};
static uint32_t f114_ptrs[14][940];
static int f114_active=0,f114_status=0;
#include <stdatomic.h>
static atomic_int g114_choice=-1;
#include <time.h>
static unsigned mask119i;
static atomic_int missing119i=-1;
static atomic_ullong until119i;
static unsigned long long now119i(void){
 struct timespec ts;if(clock_gettime(CLOCK_MONOTONIC,&ts))return 0;
 return (unsigned long long)ts.tv_sec*1000+ts.tv_nsec/1000000;
}
int region119i_notice(void){
 unsigned long long until=atomic_load(&until119i);
 return until&&now119i()<until?atomic_load(&missing119i):-1;
}
static int available119i(unsigned i){return i<14&&(mask119i&(1u<<i));}
static const char *const iso119i[14]={"UK / USA","POLISH","UK / USA","UK / USA","UK / USA","UK / USA","NORDIC","NORDIC","NORDIC","NORDIC","NORDIC","BRAZILIAN","RUSSIAN FARGUS + UK/USA","CZECH"};
const char *region119i_iso(unsigned i){return i<14?iso119i[i]:"UNKNOWN";}
const char *region119i_code(unsigned i){return i<14?f114_codes[i]:"?";}

int region114g_choice(void){
 return atomic_load_explicit(&g114_choice,memory_order_acquire);
}

static uint32_t f114_u32(const unsigned char *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static int f114_load(void){
 if(f114_status)return f114_status>0;
 f114_status=-1;
 const char *path=getenv("DONALD_114F_BANK"),*code=getenv("DONALD_114F_LANGUAGE");
 if(!path)return 0;
 FILE *f=fopen(path,"rb");if(!f)goto fail;
 if(fseek(f,0,SEEK_END)){fclose(f);goto fail;}
 long n=ftell(f);if(n<52893||n>2097152||fseek(f,0,SEEK_SET)){fclose(f);goto fail;}
 unsigned char *b=malloc((size_t)n);if(!b){fclose(f);goto fail;}
 size_t got=fread(b,1,(size_t)n,f);fclose(f);
 if(got!=(size_t)n||memcmp(b,"D114TXT1",8)||f114_u32(b+8)!=1||f114_u32(b+12)!=14||f114_u32(b+16)!=730||f114_u32(b+20)!=210||f114_u32(b+24)!=52892||b[52892])goto bad;
 size_t pool=(size_t)n-52892,total=0;
 for(unsigned i=0;i<14;i++){
  unsigned char *r=b+28+3776*i;
  if(memcmp(r,f114_codes[i],2)||r[2]||r[3]||f114_u32(r+12)!=f114_ids[i])goto bad;
  for(unsigned j=0;j<940;j++){
   uint32_t off=f114_u32(r+16+4*j);if(!off)continue;
   if(off>=pool)goto bad;
   unsigned char *p=b+52892+off,*end=memchr(p,0,pool-off);if(!end||end-p>8192)goto bad;
   total+=(size_t)(end-p)+1;if(total>2097152)goto bad;
  }
 }
 if(!total)goto bad;
 uint32_t va=res108_alloc((unsigned)total);if(!va||va>UINT32_MAX-total)goto bad;
 size_t cursor=0;
 for(unsigned i=0;i<14;i++)for(unsigned j=0;j<940;j++){
  uint32_t off=f114_u32(b+28+3776*i+16+4*j);if(!off)continue;
  const char *p=(const char*)b+52892+off;size_t len=strlen(p)+1;
  if(len>1)mask119i|=1u<<i;
  f114_ptrs[i][j]=va+(uint32_t)cursor;memcpy((void*)ADDR(f114_ptrs[i][j]),p,len);cursor+=len;
 }
 free(b);if(code)for(int i=0;i<14;i++)if(!strcmp(code,f114_codes[i]))f114_active=i;
 /* A manifest may restrict populated text slots; it can never enable an empty one. */
 const char *limit119i=getenv("DONALD_119I_MASK");
 if(limit119i&&*limit119i){char *end;unsigned long v=strtoul(limit119i,&end,10);if(*end||v>16383u||!v)goto fail;mask119i&=(unsigned)v;}
 if(!mask119i)goto fail;
 if(!available119i(f114_active)){
  for(unsigned i=0;i<14;i++)if(available119i(i)){f114_active=i;break;}
 }
 fprintf(stderr,"[119I] AVAILABLE_MASK=%u active=%s\n",mask119i,f114_codes[f114_active]);
 atomic_store_explicit(&g114_choice,f114_active,memory_order_release);
 f114_status=1;fprintf(stderr,"[114F] BANK_READY languages=14 guest_bytes=%zu active=%s\n",total,f114_codes[f114_active]);return 1;
 bad:free(b);
 fail:fprintf(stderr,"[114F] BANK_REJECTED; native text fallback\n");return 0;
}
static uint32_t f114_lookup(uint32_t id,uint32_t old){
 if(!f114_load()||!old)return old;
 /* Common IDs other than GO are engine names/selector labels; preserve native values. */
 unsigned j=(id>0&&id<730)?id:id==20009?739:940;
 if(j>=940||!f114_ptrs[f114_active][j])return old;
 static unsigned char seen[14][940];uint32_t ptr=f114_ptrs[f114_active][j];
 if(!seen[f114_active][j]&&(id==96||id==98||id==20009)){seen[f114_active][j]=1;fprintf(stderr,"[114F] TEXT code=%s id=%u value=%s\n",f114_codes[f114_active],id,(const char*)ADDR(ptr));}
 return ptr;
}
static void r114_apply_ini(uint32_t buffer){
 if(!f114_load())return;
 unsigned id=f114_ids[f114_active],count=MEM8(0x5AEEC9);uint32_t table=MEM32(0x5AE4A4);
 if(id>=count||!table)return;
 const char *name=(const char*)ADDR(table+40u*id);size_t len=strnlen(name,40);if(!len||len==40)return;
 memcpy((void*)ADDR(buffer),name,len+1);
}
/* 114J: the pause script uses formatted IDs 20032..20041; the main
 * script uses plain IDs 20022..20031. Detect either from native text writes.
 * Slots are discovered from the actual five consecutive writes, not assumed. */
static int j114_style=-1;
static unsigned j114_base;
static unsigned j118_row;
static uint32_t j114_pages[2][3][5];
static uint32_t j114_seq[50];
static unsigned j114_serial;
static unsigned j114_write_serial[50];
static int loc103l7_current_page(void){
 if(!loc103l7_armed||j114_style<0||j114_base>45)return -1;
 for(int p=0;p<3;p++){int ok=1;for(unsigned i=0;i<5;i++)if(!j114_pages[j114_style][p][i]||MEM32(loc103l7_slot(j114_base+i))!=j114_pages[j114_style][p][i]){ok=0;break;}if(ok)return p;}return -1;
}
static void r114_page(int p){
 if(p==2)j118_row=0;
 for(unsigned i=0;i<5;i++)MEM32(loc103l7_slot(j114_base+i))=j114_pages[j114_style][p][i];
 fprintf(stderr,"[114J] NATIVE_PAGE=%d context=%s base=%u\n",p+1,j114_style?"pause":"main",j114_base);
}
int region114_nav(int sc,int down){
 int key=sc==SDL_SCANCODE_LEFT?0:sc==SDL_SCANCODE_RIGHT?1:sc==SDL_SCANCODE_UP?2:sc==SDL_SCANCODE_DOWN?3:-1;
 if(down&&region119i_notice()>=0&&(key>=0||sc==SDL_SCANCODE_RETURN||sc==SDL_SCANCODE_KP_ENTER||sc==SDL_SCANCODE_ESCAPE||sc==SDL_SCANCODE_B||sc==SDL_SCANCODE_V||sc==SDL_SCANCODE_SPACE))return 1;
 if(key<0||f114_status!=1)return 0;
 if(loc103l7_owned[key]){if(!down)loc103l7_owned[key]=0;return 1;}
 if(!down)return 0;
 int p=loc103l7_current_page();if(p<0)return 0;
 if(key>=2){
  if(p!=2)return 0;
  loc103l7_owned[key]=1;
  j118_row=(j118_row+(key==2?3u:1u))%4u;
  fprintf(stderr,"[118H] PAGE3_ROW=%u context=%s\n",j118_row,j114_style?"pause":"main");return 1;
 }
 loc103l7_owned[key]=1;r114_page((p+(key?1:2))%3);return 1;
}
/* Draw single visible row using the original engine font; no SDL overlay.
 * Do not change the native script's cursor or the slot pointers. */
extern void native113d_original_text(void);
int region115d_draw_single(void){
 if(loc103l7_current_page()!=2)return 0;
 unsigned char alpha=0;
 for(unsigned i=0;i<5;i++){unsigned char a=MEM8(loc103l7_slot(j114_base+i)+0x10);if(a>alpha)alpha=a;}
 if(!alpha)return 0;
 unsigned char old10[5],old13[5],old18[5];
 for(unsigned i=0;i<5;i++){
  uint32_t row=loc103l7_slot(j114_base+i);
  old10[i]=MEM8(row+0x10);old13[i]=MEM8(row+0x13);old18[i]=MEM8(row+0x18);
  MEM8(row+0x10)=i<4?alpha:0;
  MEM8(row+0x13)=(old13[i]&~0x10)|(i==j118_row?0x10:0);
  MEM8(row+0x18)=i==j118_row?3:0;
 }
 native113d_original_text();
 for(unsigned i=0;i<5;i++){
  uint32_t row=loc103l7_slot(j114_base+i);
  MEM8(row+0x10)=old10[i];MEM8(row+0x13)=old13[i];MEM8(row+0x18)=old18[i];
 }
 return 1;
}
static int loc103l7_key(int sc,int down){if(region114_nav(sc,down))return 1;return loc103l7_previous_hook?loc103l7_previous_hook(sc,down):0;}
static int loc103l7_prepare(int style,unsigned base){
 static uint32_t storage;static int installed;
 if(!f114_load())return 0;
 if(!storage){storage=res108_alloc(30*32);if(!storage)return 0;}
 /* Refresh names for the active font. Fargus repurposes accented Latin slots. */
 for(unsigned k=0;k<2;k++)for(unsigned p=0;p<3;p++)for(unsigned i=0;i<5;i++){
  uint32_t va=storage+(k*15+p*5+i)*32;const char *name=f114_names[p][i];
  if(f114_active==12){if(p==0&&i==3)name="Espanol";if(p==2&&i==1)name="Portugues";if(p==2&&i==2)name="P\351CCK\345\346";}
  if(f114_active==13){if(p==0&&i==3)name="Espanol";if(p==2&&i==1)name="Portugues";}
  if(p==2&&i==3&&f114_active==13)name="\350E\346TINA";
  snprintf((char*)ADDR(va),32,"%s%s%s",k?"/c:":"",5*p+i<14&&!available119i(5*p+i)?"X ":"",name);j114_pages[k][p][i]=va;
 }
 if(!installed){loc103l7_previous_hook=hle_screen_key_hook;hle_screen_key_hook=loc103l7_key;installed=1;}
 j114_style=style;j114_base=base;loc103l7_armed=1;
 fprintf(stderr,"[114J] NATIVE_SELECTOR_READY context=%s base=%u\n",style?"pause":"main",base);
 r114_page(0);return 1;
}
static void persist119u(void){
 const char *path=getenv("DONALD_119U_CURRENT");if(!path||!*path||f114_active<0||f114_active>=14)return;
 char tmp[4096];int n=snprintf(tmp,sizeof tmp,"%s.tmp",path);if(n<0||(size_t)n>=sizeof tmp)return;
 FILE *f=fopen(tmp,"wb");if(!f)return;
 int ok=fprintf(f,"%s\n",f114_codes[f114_active])>=0;int rc=fclose(f);
 if(ok&&!rc&&rename(tmp,path)==0)fprintf(stderr,"[119W] LIVE_COMMIT %s restart=0\n",f114_codes[f114_active]);
}
static uint32_t loc103l7_selection(uint32_t requested){
 int p=loc103l7_current_page(),style=j114_style;loc103l7_armed=0;
 if(!f114_load())return requested;
 /* Original scripts also issue a setter before opening a selector (often 0).
  * Do not let that change the engine ID while our bank and region stay active. */
 if(p<0||requested>=10){fprintf(stderr,"[114J] SETTER_KEEP requested=%u active=%s\n",requested,f114_codes[f114_active]);return f114_ids[f114_active];}
 /* Native row may have been 1..4 when entering page 3. Only Suomi is selectable. */
 unsigned choice=p==2?10u+j118_row:5u*(unsigned)p+requested%5u;
 if(choice>=14){fprintf(stderr,"[114J] EMPTY_SLOT ignored\n");return f114_ids[f114_active];}
 if(!available119i(choice)){
  atomic_store(&missing119i,(int)choice);atomic_store(&until119i,now119i()+5000);
  fprintf(stderr,"[119I] LANGUAGE_LOCKED code=%s required_iso=%s active=%s\n",f114_codes[choice],region119i_iso(choice),f114_codes[f114_active]);
  return f114_ids[f114_active];
 }
 if(f114_ids[choice]>=MEM8(0x5AEEC9))return f114_ids[f114_active];
 f114_active=(int)choice;
 atomic_store_explicit(&g114_choice,(int)choice,memory_order_release);
 fprintf(stderr,"[114G] LIVE_LANGUAGE=%s region_switch_requested=1\n",f114_codes[choice]);
 fprintf(stderr,"[114F] LANGUAGE_SELECTED=%s engine_id=%u restart=0 context=%s\n",f114_codes[choice],f114_ids[choice],style?"pause":"main");
 return f114_ids[choice];
}
static void loc103l6_text(void){
 uint32_t slot=MEM32(esp+4),ptr=MEM32(esp+12);
 if(slot>=50||!f114_load())return;
 if(loc103l7_armed&&slot>=j114_base&&slot<j114_base+5&&ptr!=MEM32(loc103l7_slot(slot)))loc103l7_armed=0;
}
static void j114_after_text(unsigned slot){
 if(slot>=50||f114_status!=1)return;
 j114_seq[slot]=MEM32(loc103l7_slot(slot));j114_write_serial[slot]=++j114_serial;
 if(slot<4)return;
 unsigned base=slot-4;
 /* Require a fresh, ordered five-row group. Prevent stale slots in the game
  * or old menu from being interpreted as a new language selector. */
 for(unsigned i=0;i<5;i++)if(j114_write_serial[base+i]!=j114_serial-4+i)return;
 for(int style=0;style<2;style++){
  int match=1;
  for(unsigned i=0;i<5;i++){
   uint32_t q=MEM32(loc103l7_slot(base+i));unsigned k=10u*(unsigned)style+i;
   if(!q||q!=j114_seq[base+i]||(q!=loc103l6_labels[k]&&q!=loc103l6_labels[k+5])){match=0;break;}
  }
  if(match){loc103l7_prepare(style,base);return;}
 }
}



/* Region IDs: 0=UK, 1=PL, 2=Nordic. UK/Nordic share both CNT archives. */
static atomic_int h114_region=-1;
static int h114_target=-1;
static uint32_t h114_scratch;
static int h114_region_of(int choice){return choice==13?5:choice==12?4:choice==11?3:choice==1?1:choice>=6?2:0;}
static int h114_boot_region(void){const char *c=getenv("DONALD_114H_BOOT");return c&&!strcmp(c,"cs")?5:c&&!strcmp(c,"ru")?4:c&&!strcmp(c,"pt")?3:c&&!strcmp(c,"pl")?1:c&&!strcmp(c,"nordic")?2:0;}
int region114h_asset_region(void){int r=atomic_load_explicit(&h114_region,memory_order_acquire);return r<0?h114_boot_region():r;}
/* Only the game thread sets this during synchronous native CNT opens. */
static _Thread_local int h114_open_region=-1;
int region114h_archive_region(void){return h114_open_region<0?region114h_asset_region():h114_open_region;}
static int h114_begin(void){
 int current=region114h_asset_region(),desired=h114_region_of(region114g_choice());
 if(region114g_choice()<0||desired==current)return 0;
 h114_target=desired;
 if(getenv("DONALD_119V_SHARED_CNT")&&!strcmp(getenv("DONALD_119V_SHARED_CNT"),"1")&&(current==0||current==2)&&(desired==0||desired==2)){atomic_store_explicit(&h114_region,desired,memory_order_release);h114_target=-1;fprintf(stderr,"[114H] REGION_COMMIT %d -> %d shared_cnt=1\n",current,desired);return 0;}
 if(!MEM32(0x4A964Cu)||!MEM32(0x565E84u)){h114_target=-1;fprintf(stderr,"[114H] CNT_NOT_READY\n");return -1;}
 h114_open_region=desired;fprintf(stderr,"[114H] CNT_PREPARE %d -> %d\n",current,desired);return 1;
}
static uint32_t h114_storage(void){
 if(!h114_scratch){h114_scratch=res108_alloc(72);if(h114_scratch){memset((void*)ADDR(h114_scratch),0,72);memcpy((void*)ADDR(h114_scratch),"Data\\Textures.cnt",18);memcpy((void*)ADDR(h114_scratch+32),"Data\\Vignette.cnt",18);}}
 return h114_scratch;
}
static void h114_commit(void){atomic_store_explicit(&h114_region,h114_target,memory_order_release);fprintf(stderr,"[114H] REGION_COMMIT region=%d\n",h114_target);h114_target=-1;h114_open_region=-1;}
static void h114_abort(void){h114_target=-1;h114_open_region=-1;}
static int h114_old_choice(void){return f114_active;}
static unsigned h114_revert(int old){f114_active=old;atomic_store_explicit(&g114_choice,old,memory_order_release);return f114_ids[old];}

static uint32_t loc103c_label(uint32_t id, uint32_t ptr)
{
    static int previous = -1;
    static unsigned char reported[10];

    unsigned lang = MEM8(0x5AEEC8);
    unsigned count = MEM8(0x5AEEC9);

    if ((int)lang != previous) {
        fprintf(stderr,
            "[LOC103C] ACTIVE LANGUAGE=%u COUNT=%u\n",
            lang, count);

        previous = lang;
    }

    if (count != 10 || id < 20022 || id > 20031)
        return ptr;

    unsigned slot = id - 20022;

    /* Polish remains the default language. */
    if (slot == 0)
        return ptr;

    static const char *names[10] = {
        "ENGLISH",
        "FRANCAIS",
        "Espa\xf1ol",
        "Italiano",
        "Deutsch",
        "Svenska",
        "Dansk",
        "Norsk",
        "Suomi",
        "Nederlands"
    };

    if (!loc103c_equals(ptr, "POLSKI"))
        return ptr;

    uint32_t common = MEM32(0x5AD950);

    if (!common)
        return ptr;

    uint32_t table = MEM32(common);

    if (!table)
        return ptr;

    unsigned target_id = id + 10;

    uint32_t target = MEM32(
        table + (target_id - 20000) * 4
    );

    if (!target)
        return ptr;

    /* Verify the original string and its formatting prefix. */
    if (MEM8(target) != '/' ||
        MEM8(target + 1) != 'c' ||
        MEM8(target + 2) != ':' ||
        !loc103c_equals(target + 3, names[slot])) {

        if (!reported[slot]) {
            fprintf(stderr,
                "[LOC103C] REJECTED ID=%u TARGET=%u\n",
                id, target_id);

            reported[slot] = 1;
        }

        return ptr;
    }

    if (!reported[slot]) {
        fprintf(stderr,
            "[LOC103C] LABEL %u -> %u (%s)\n",
            id, target_id, names[slot]);

        reported[slot] = 1;
    }

    return target + 3;
}



static void loc103g_string(uint32_t ptr)
{
    if (!ptr) {
        fprintf(stderr, "(NULL)");
        return;
    }

    for (unsigned i = 0; i < 48; i++) {
        unsigned c = MEM8(ptr + i);

        if (!c)
            break;

        if (c >= 32 && c < 127)
            fputc(c, stderr);
        else
            fprintf(stderr, "\\x%02X", c);
    }
}

static void loc103g_audit(uint32_t id, uint32_t result)
{
    static int dumped = 0;

    if (dumped || id != 96)
        return;

    unsigned count = MEM8(0x5AEEC9);
    unsigned active = MEM8(0x5AEEC8);

    uint32_t table = MEM32(0x5AD94C);

    if (count != 10 || !table)
        return;

    dumped = 1;

    fprintf(stderr,
        "[LOC103G] ROOT=%08X ACTIVE=%u COUNT=%u RESULT=%08X\n",
        table, active, count, result);

    for (unsigned i = 0; i < count; i++) {

        uint32_t entry = table + i * 8;
        uint32_t ptr = MEM32(entry);
        uint32_t extra = MEM32(entry + 4);

        fprintf(stderr,
            "[LOC103G] LANG=%u TABLE=%08X EXTRA=%08X\n",
            i, ptr, extra);

        if (!ptr)
            continue;

        uint32_t text = MEM32(ptr + id * 4);

        fprintf(stderr,
            "[LOC103G] LANG=%u ID=%u PTR=%08X VALUE=\"",
            i, id, text);

        loc103g_string(text);

        fprintf(stderr, "\"\n");
    }

    /*
     * Check whether decoded SNA strings are still
     * present in their original relative positions.
     */

    uint32_t common = MEM32(0x5AD950);

    if (!common)
        return;

    uint32_t common_table = MEM32(common);

    if (!common_table)
        return;

    uint32_t anchor = MEM32(common_table + 22 * 4);

    uint32_t polish_table = MEM32(table);

    if (!polish_table)
        return;

    uint32_t polish = MEM32(polish_table + 96 * 4);

    if (polish < 0x703544u || anchor < 0x7137A8u)
        return;

    uint32_t base = polish - 0x703544u;

    fprintf(stderr,
        "[LOC103G] SNA BASE=%08X COMMON_BASE=%08X\n",
        base, anchor - 0x7137A8u);

    if (base != anchor - 0x7137A8u)
        return;

    static const uint32_t offsets[10] = {
        0x703544,
        0x704EA4,
        0x7069B0,
        0x708358,
        0x709CFC,
        0x70B6F0,
        0x70D048,
        0x70E99C,
        0x7102EC,
        0x711C48
    };

    for (unsigned i = 0; i < 10; i++) {

        uint32_t ptr = base + offsets[i];

        if (ptr < polish || ptr + 48 > anchor)
            continue;

        fprintf(stderr,
            "[LOC103G] RAW LANG=%u PTR=%08X VALUE=\"",
            i, ptr);

        loc103g_string(ptr);

        fprintf(stderr, "\"\n");
    }
}

static void loc103e_trace(uint32_t id, uint32_t ptr)
{
    loc103g_audit(id, ptr);

    static unsigned char seen[10][24000];
    static unsigned printed[10];

    unsigned lang = MEM8(0x5AEEC8);

    if (lang >= 10 || id >= 24000)
        return;

    if (seen[lang][id] || printed[lang] >= 200)
        return;

    seen[lang][id] = 1;
    printed[lang]++;

    fprintf(stderr,
        "[LOC103E] TEXT LANG=%u ID=%u PTR=%08X VALUE=\"",
        lang, id, ptr);

    if (ptr) {
        for (unsigned i = 0; i < 80; i++) {
            unsigned c = MEM8(ptr + i);

            if (!c)
                break;

            if (c >= 32 && c < 127)
                fputc(c, stderr);
            else
                fprintf(stderr, "\\x%02X", c);
        }
    }

    fprintf(stderr, "\"\n");
}

void sub_0049864C(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x0049864Cu);

L_0049864C: ;
    uint32_t loc_id = eax;
    /* cmp eax, 0x4E20u */ /* 0x0049864C: cmp eax, 0x4e20 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0x4E20u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_GE(_flag_a, _flag_b)) goto L_0049866C; /* 0x00498651: jge 0x49866c */

L_00498653:
    ecx = MEM32(0x5AEEC8); /* 0x00498653: mov ecx, dword ptr [0x5aeec8] */
    edx = MEM32(0x5AD94C); /* 0x00498659: mov edx, dword ptr [0x5ad94c] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(0xFFu);
    ecx = ecx & 0xFFu; /* 0x0049865F: and ecx, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    ecx = MEM32(edx + ecx * 8); /* 0x00498665: mov ecx, dword ptr [edx + ecx*8] */
    eax = MEM32(ecx + eax * 4); /* 0x00498668: mov eax, dword ptr [ecx + eax*4] */
    eax = f114_lookup(loc_id, eax);
    loc103e_trace(loc_id, eax);
    eax = res108_label(loc_id, eax);
    eax = loc103c_label(loc_id, eax);
    loc103l6_record(loc_id, eax);
    loc103b_trace(loc_id, eax);
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x0049866B: ret  */

L_0049866C:
    edx = MEM32(0x5AD950); /* 0x0049866C: mov edx, dword ptr [0x5ad950] */
    ecx = MEM32(edx); /* 0x00498672: mov ecx, dword ptr [edx] */
    eax = MEM32(ecx + eax * 4 + (-0x13880)); /* 0x00498674: mov eax, dword ptr [ecx + eax*4 - 0x13880] */
    eax = f114_lookup(loc_id, eax);
    loc103e_trace(loc_id, eax);
    eax = loc103c_label(loc_id, eax);
    loc103l6_record(loc_id, eax);
    loc103b_trace(loc_id, eax);
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x0049867B: ret  */

}


void sub_00468FE0(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x00468FE0u);
    loc103l6_text();

L_00468FE0:
    eax = MEM32(esp + 0x4); /* 0x00468FE0: mov eax, dword ptr [esp + 4] */
    /* cmp eax, 0x32u */ /* 0x00468FE4: cmp eax, 0x32 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0x32u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_GE(_flag_a, _flag_b)) goto L_0046902B; /* 0x00468FE7: jge 0x46902b */

L_00468FE9:
    ecx = eax; /* 0x00468FE9: mov ecx, eax */
    edx = MEM32(esp + 0xC); /* 0x00468FEB: mov edx, dword ptr [esp + 0xc] */
    fp_push(*(float*)&MEM32(esp + 0x10)); /* 0x00468FEF: fld dword ptr [esp + 0x10] */
    if (3u) _cf = (((ecx) >> 29) & 1u); /* 0x00468FF3: shl ecx, 3 */
    if (3u) { _flag_a = recomp_flags_pack((ecx << 3u), _cf, 0, 0); _flag_b = 0; _flag_k = FK_EFLAGS; }
    ecx = ecx << 3u; /* 0x00468FF3: shl ecx, 3 */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    ecx = ecx - eax; /* 0x00468FF6: sub ecx, eax */
    _flag_k = FK_CMP;
    PUSH32(esp, esi); /* 0x00468FF8: push esi */
    esi = ecx * 4 + 0x58E760; /* 0x00468FF9: lea esi, [ecx*4 + 0x58e760] */
    MEM32(esi) = edx; /* 0x00469000: mov dword ptr [esi], edx */
    RECOMP_CALL(sub_004612B0); /* 0x00469002: call 0x4612b0 */
    RECOMP_FLAGS_IN();
    MEM8(esi + 0x10) = (uint8_t)(LO8(eax)); /* 0x00469007: mov byte ptr [esi + 0x10], al */
    eax = MEM32(esp + 0xC); /* 0x0046900A: mov eax, dword ptr [esp + 0xc] */
    _flag_a = (uint32_t)(0) << 24; _flag_b = (uint32_t)(0) << 24;
    SET_LO8(ecx, 0); /* 0x0046900E: xor cl, cl */
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    MEM8(esi + 0x11) = (uint8_t)(LO8(ecx)); /* 0x00469010: mov byte ptr [esi + 0x11], cl */
    edx = MEM32(eax); /* 0x00469013: mov edx, dword ptr [eax] */
    MEM32(esi + 0x4) = edx; /* 0x00469015: mov dword ptr [esi + 4], edx */
    edx = MEM32(eax + 0x4); /* 0x00469018: mov edx, dword ptr [eax + 4] */
    MEM32(esi + 0x8) = edx; /* 0x0046901B: mov dword ptr [esi + 8], edx */
    eax = MEM32(eax + 0x8); /* 0x0046901E: mov eax, dword ptr [eax + 8] */
    MEM32(esi + 0xC) = eax; /* 0x00469021: mov dword ptr [esi + 0xc], eax */
    MEM8(esi + 0x12) = (uint8_t)(LO8(ecx)); /* 0x00469024: mov byte ptr [esi + 0x12], cl */
    MEM8(esi + 0x13) = (uint8_t)(LO8(ecx)); /* 0x00469027: mov byte ptr [esi + 0x13], cl */
    j114_after_text((esi-0x58E760u)/28u);
    esi = POP32_VAL(esp); /* 0x0046902A: pop esi */

L_0046902B:
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x0046902B: ret  */

}
