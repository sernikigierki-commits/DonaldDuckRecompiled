#define RECOMP_GENERATED_CODE
#include "recomp_types.h"
#include "recomp_funcs.h"
#include "autosave121_policy.h"
#include "dpc_fs.h"
#include "dpc_platform.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <errno.h>
#ifndef _WIN32
#include <strings.h>
#endif
static _Thread_local uint32_t autosave_slot121d;
extern int autosave121h_enabled(void);
extern void autosave121h_notice(int);
static int enabled121d(void) { return autosave121h_enabled(); }
static int guest121_valid(uint32_t va,size_t n) {
    return va && n && (uint64_t)va+n<=0x100000000ull && dpc_access((const void *)ADDR(va),n,0);
}
static void select121d(uint32_t slot, int ok) {
    uint32_t max=0;
    if(guest121_valid(0x4A941Cu,4)) max=MEM32(0x4A941C);
    autosave_slot121d=ok?autosave121_normalize_slot(slot,max):0;
    fprintf(stderr,"[121D] SELECT slot=%u ok=%d max=%u\n",autosave_slot121d,ok,max);
}
#define LIMIT121G 65536u
struct snapshot121g { size_t n; unsigned char bytes[LIMIT121G]; int ok; };
static _Thread_local struct snapshot121g before121g, after121g;
/* Fail closed: read only the exact regular native save below the allowed
 * overlay root. The Windows host helper canonicalises the root, rejects
 * traversal/reparse escapes and checks the file did not change while read. */
static void read121g_inner(struct snapshot121g *s, const char *root) {
    s->ok=0; s->n=0;
    if(!root || !*root) return;
    size_t n=0;
    if(dpc_save_snapshot(root,"Data/SaveGame/HiddenSlot/General.sav",
                         s->bytes,LIMIT121G,&n)==0 && n<=LIMIT121G) {
        s->n=n; s->ok=1;
    }
}
static void read121g(struct snapshot121g *s,const char *root) {
    int saved=errno; read121g_inner(s,root); errno=saved;
}
/* -1 = unavailable, 0 = exact same bytes, 1 = different native serialized data. */
static int compare121g(const struct snapshot121g *a,const struct snapshot121g *b) {
    if(!a->ok || !b->ok) return -1;
    return a->n!=b->n || memcmp(a->bytes,b->bytes,a->n)!=0;
}


void sub_004010F0(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    int a121_general_ok=0;
    RECOMP_ENTER(0x004010F0u);

L_004010F0:
    goto L_00404C70; /* 0x004010F0: jmp 0x404c70 */

L_00403330:
    RECOMP_CALL(sub_00405B40); /* 0x00403330: call 0x405b40 */
    RECOMP_FLAGS_IN();
    RECOMP_CALL(sub_00408320); /* 0x00403335: call 0x408320 */
    RECOMP_FLAGS_IN();
    RECOMP_CALL(sub_004054A0); /* 0x0040333A: call 0x4054a0 */
    RECOMP_FLAGS_IN();
    RECOMP_CALL(sub_004222C0); /* 0x0040333F: call 0x4222c0 */
    RECOMP_FLAGS_IN();
    RECOMP_CALL(sub_004505A0); /* 0x00403344: call 0x4505a0 */
    RECOMP_FLAGS_IN();
    /* cmp LO8(eax), 1 */ /* 0x00403349: cmp al, 1 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(1) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_00403354; /* 0x0040334B: jne 0x403354 */

L_0040334D:
    RECOMP_CALL(sub_0042F000); /* 0x0040334D: call 0x42f000 */
    RECOMP_FLAGS_IN();
    goto L_00403359; /* 0x00403352: jmp 0x403359 */

L_00403354:
    RECOMP_CALL(sub_0042F000); /* 0x00403354: call 0x42f000 */
    RECOMP_FLAGS_IN();

L_00403359:
    RECOMP_CALL(sub_004505A0); /* 0x00403359: call 0x4505a0 */
    RECOMP_FLAGS_IN();
    /* cmp LO8(eax), 2 */ /* 0x0040335E: cmp al, 2 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(2) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_NE(_flag_a, _flag_b)) goto L_00403367; /* 0x00403360: jne 0x403367 */

L_00403362:
    RECOMP_CALL(sub_00405B40); /* 0x00403362: call 0x405b40 */
    RECOMP_FLAGS_IN();

L_00403367:
    RECOMP_CALL(sub_00460130); /* 0x00403367: call 0x460130 */
    RECOMP_FLAGS_IN();
    RECOMP_CALL(sub_00453BA0); /* 0x0040336C: call 0x453ba0 */
    RECOMP_FLAGS_IN();
    RECOMP_CALL(sub_0049AE40); /* 0x00403371: call 0x49ae40 */
    RECOMP_FLAGS_IN();
    RECOMP_CALL(sub_004505A0); /* 0x00403376: call 0x4505a0 */
    RECOMP_FLAGS_IN();
    /* cmp LO8(eax), 1 */ /* 0x0040337B: cmp al, 1 */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(1) << 24;
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_NARROW(FK_CMP, 24);
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00403384; /* 0x0040337D: je 0x403384 */

L_0040337F:
    RECOMP_CALL(sub_00408150); /* 0x0040337F: call 0x408150 */
    RECOMP_FLAGS_IN();

L_00403384:
    RECOMP_CALL(sub_0049AE40); /* 0x00403384: call 0x49ae40 */
    RECOMP_FLAGS_IN();
    goto L_00407F30; /* 0x00403389: jmp 0x407f30 */

L_00404C70:
    eax = MEM32(0x5AE2A0); /* 0x00404C70: mov eax, dword ptr [0x5ae2a0] */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFu);
    eax = eax & 0xFFu; /* 0x00404C75: and eax, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(2);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    eax = eax - 2; /* 0x00404C7A: sub eax, 2 */
    _flag_k = FK_CMP;
    if (/* sub result */ CMP_EQ(_flag_a, _flag_b)) goto L_00404D04; /* 0x00404C7D: je 0x404d04 */

L_00404C83:
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    eax = eax - 4; /* 0x00404C83: sub eax, 4 */
    _flag_k = FK_CMP;
    if (/* sub result */ CMP_EQ(_flag_a, _flag_b)) goto L_00404CCA; /* 0x00404C86: je 0x404cca */

L_00404C88:
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(2);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    eax = eax - 2; /* 0x00404C88: sub eax, 2 */
    _flag_k = FK_CMP;
    if (/* sub result */ CMP_EQ(_flag_a, _flag_b)) goto L_00404CBA; /* 0x00404C8B: je 0x404cba */

L_00404C8D:
    PUSH32(esp, 0); /* 0x00404C8D: push 0 */
    RECOMP_CALL(sub_004029E0); /* 0x00404C8F: call 0x4029e0 */
    RECOMP_FLAGS_IN();
    SET_LO8(eax, MEM8(0x4A16B0)); /* 0x00404C94: mov al, byte ptr [0x4a16b0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00404C99: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, 0); /* 0x00404C9C: push 0 */
    PUSH32(esp, 0xFFu); /* 0x00404C9E: push 0xff */
    PUSH32(esp, 0xFFu); /* 0x00404CA3: push 0xff */
    PUSH32(esp, 0xFFFFFFFFu); /* 0x00404CA8: push -1 */
    PUSH32(esp, 0x12u); /* 0x00404CAA: push 0x12 */
    PUSH32(esp, 0); /* 0x00404CAC: push 0 */
    PUSH32(esp, eax); /* 0x00404CAE: push eax */
    PUSH32(esp, 0x30u); /* 0x00404CAF: push 0x30 */
    RECOMP_CALL(sub_00402AE0); /* 0x00404CB1: call 0x402ae0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00404CB6: add esp, 0x20 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x00404CB9: ret  */

L_00404CBA:
    RECOMP_CALL(sub_00403570); /* 0x00404CBA: call 0x403570 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, 7); /* 0x00404CBF: push 7 */
    RECOMP_CALL(sub_00404F20); /* 0x00404CC1: call 0x404f20 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00404CC6: add esp, 4 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x00404CC9: ret  */

L_00404CCA:
    SET_LO8(eax, MEM8(0x4A1B0C)); /* 0x00404CCA: mov al, byte ptr [0x4a1b0c] */
    /* test LO8(eax), LO8(eax) */ /* 0x00404CCF: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_00404CDF; /* 0x00404CD1: je 0x404cdf */

L_00404CD3:
    if(enabled121d()) read121g(&before121g,getenv("DONALD_SAVE_OVERLAY"));
    RECOMP_CALL(sub_00410EA0); /* 0x00404CD3: call 0x410ea0 */
    RECOMP_FLAGS_IN();
    a121_general_ok=LO8(eax)!=0;
    RECOMP_CALL(sub_00410EE0); /* 0x00404CD8: call 0x410ee0 */
    RECOMP_FLAGS_IN();

    /* 121I: use the native selected-slot variable, not a cached dispatch result.
       Native command 0x5e reads 0x5AD924; native load/new-game write it.
       Never invent a slot if the native value is zero, invalid or out of range. */
    uint32_t a121_native_slot=0, a121_max_slot=0;
    int a121_slot_memory=guest121_valid(0x5AD924u,4) && guest121_valid(0x4A941Cu,4);
    if(a121_slot_memory) { a121_native_slot=MEM32(0x5AD924u); a121_max_slot=MEM32(0x4A941Cu); }
    if(enabled121d()) fprintf(stderr,"[121I] SLOT native=%u max=%u cached=%u memory=%d\n",a121_native_slot,a121_max_slot,autosave_slot121d,a121_slot_memory);
    autosave_slot121d=a121_slot_memory?autosave121_normalize_slot(a121_native_slot,a121_max_slot):0;
    /* Only on the native level transition, after both serializers succeed. */
    if (enabled121d() && a121_general_ok && LO8(eax) && autosave_slot121d &&
        autosave_slot121d <= MEM32(0x4A941C)) {
        char a121_level[64]; unsigned a121_n=0;
        if(guest121_valid(0x005AE2A1u,sizeof a121_level)) {
            for(;a121_n<sizeof(a121_level)-1;a121_n++) {
                unsigned char c=MEM8(0x005AE2A1u+a121_n);
                a121_level[a121_n]=(char)c; if(!c) break;
            }
        }
        a121_level[a121_n]=0;
        if(a121_n && a121_n<sizeof(a121_level)-1 &&
           strcasecmp(a121_level,"Menu") && strcasecmp(a121_level,"MapMonde")) {
            read121g(&after121g,getenv("DONALD_SAVE_OVERLAY"));
            int a121_changed=compare121g(&before121g,&after121g);
            fprintf(stderr,"[121G] PROGRESS slot=%u level=%s before=%zu after=%zu changed=%d\n",autosave_slot121d,a121_level,before121g.n,after121g.n,a121_changed);
            if(a121_changed==1) {
            uint32_t sa=eax,sb=ebx,sc=ecx,sd=edx,ssi=esi,sdi=edi,sbp=ebp,ssp=esp;
            uint32_t sfa=_flag_a,sfb=_flag_b,sfk=_flag_k,scf=_cf;
            int sdf=_df,sfc=_fpu_cmp;
            fprintf(stderr,"[121D] AUTOSAVE_BEGIN slot=%u level=%s\n",autosave_slot121d,a121_level);
            autosave121h_notice(1);
            PUSH32(esp,autosave_slot121d);
            RECOMP_CALL(sub_004113B0);
            RECOMP_FLAGS_IN(); esp+=4;
            int a121_ok=LO8(eax)!=0;
            autosave121h_notice(a121_ok?2:3);
            fprintf(stderr,"[121D] AUTOSAVE_%s slot=%u level=%s\n",a121_ok?"COMMIT":"FAILED",autosave_slot121d,a121_level);
            eax=sa;ebx=sb;ecx=sc;edx=sd;esi=ssi;edi=sdi;ebp=sbp;esp=ssp;
            _flag_a=sfa;_flag_b=sfb;_flag_k=sfk;_cf=scf;_df=sdf;_fpu_cmp=sfc;
            RECOMP_FLAGS_OUT();
            } else fprintf(stderr,"[121G] SKIP slot=%u reason=%s\n",autosave_slot121d,a121_changed==0?"UNCHANGED":"SNAPSHOT_UNAVAILABLE");
        }
    } else if(enabled121d()) fprintf(stderr,"[121D] SKIP slot=%u general=%d level=%u\n",autosave_slot121d,a121_general_ok,LO8(eax));

    goto L_00404CE6; /* 0x00404CDD: jmp 0x404ce6 */

L_00404CDF:
    MEM8(0x4A1B0C) = (uint8_t)(1); /* 0x00404CDF: mov byte ptr [0x4a1b0c], 1 */

L_00404CE6:
    RECOMP_CALL(sub_004047C0); /* 0x00404CE6: call 0x4047c0 */
    RECOMP_FLAGS_IN();
    RECOMP_CALL(sub_00405120); /* 0x00404CEB: call 0x405120 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x00404CF0: push eax */
    RECOMP_CALL(sub_00405030); /* 0x00404CF1: call 0x405030 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00404CF6: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, 5); /* 0x00404CF9: push 5 */
    RECOMP_CALL(sub_00404F20); /* 0x00404CFB: call 0x404f20 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00404D00: add esp, 4 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x00404D03: ret  */

L_00404D04:
    RECOMP_CALL(sub_004047C0); /* 0x00404D04: call 0x4047c0 */
    RECOMP_FLAGS_IN();
    goto L_00403330; /* 0x00404D09: jmp 0x403330 */

L_00407F30:
    goto L_00419E90; /* 0x00407F30: jmp 0x419e90 */

L_00419E90:
    SET_LO8(eax, MEM8(0x4A18E4)); /* 0x00419E90: mov al, byte ptr [0x4a18e4] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    ecx = 0; /* 0x00419E95: xor ecx, ecx */
    _cf = 0;
    _flag_k = FK_TEST;
    SET_LO8(ecx, LO8(eax)); /* 0x00419E97: mov cl, al */
    edx = MEM32(ecx * 4 + 0x5B8C00); /* 0x00419E99: mov edx, dword ptr [ecx*4 + 0x5b8c00] */
    PUSH32(esp, edx); /* 0x00419EA0: push edx */
    PUSH32(esp, eax); /* 0x00419EA1: push eax */
    PUSH32(esp, 0); /* 0x00419EA2: push 0 */
    RECOMP_CALL(sub_004435D0); /* 0x00419EA4: call 0x4435d0 */
    RECOMP_FLAGS_IN();
    SET_LO8(eax, MEM8(0x4A18E4)); /* 0x00419EA9: mov al, byte ptr [0x4a18e4] */
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    ecx = 0; /* 0x00419EAE: xor ecx, ecx */
    _cf = 0;
    _flag_k = FK_TEST;
    SET_LO8(ecx, LO8(eax)); /* 0x00419EB0: mov cl, al */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00419EB2: add esp, 0xc */
    _flag_k = FK_ADD;
    edx = MEM32(ecx * 4 + 0x5B8C00); /* 0x00419EB5: mov edx, dword ptr [ecx*4 + 0x5b8c00] */
    PUSH32(esp, edx); /* 0x00419EBC: push edx */
    PUSH32(esp, eax); /* 0x00419EBD: push eax */
    PUSH32(esp, 0); /* 0x00419EBE: push 0 */
    RECOMP_CALL(sub_00443650); /* 0x00419EC0: call 0x443650 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00419EC5: add esp, 0xc */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x00419EC8: ret  */

}

void sub_004811A0(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x004811A0u);

L_004811A0:
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esp = esp - 0x10u; /* 0x004811A0: sub esp, 0x10 */
    _flag_k = FK_CMP;
    PUSH32(esp, ebx); /* 0x004811A3: push ebx */
    PUSH32(esp, ebp); /* 0x004811A4: push ebp */
    ebp = MEM32(esp + 0x20); /* 0x004811A5: mov ebp, dword ptr [esp + 0x20] */
    PUSH32(esp, esi); /* 0x004811A9: push esi */
    PUSH32(esp, edi); /* 0x004811AA: push edi */
    MEM8(esp + 0x28) = (uint8_t)(0); /* 0x004811AB: mov byte ptr [esp + 0x28], 0 */
    esi = MEM32(ebp + (-0x8)); /* 0x004811B0: mov esi, dword ptr [ebp - 8] */
    /* cmp esi, 0x5Au */ /* 0x004811B3: cmp esi, 0x5a */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(0x5Au);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_L(_flag_a, _flag_b)) goto L_00481312; /* 0x004811B6: jl 0x481312 */

L_004811BC:
    /* cmp esi, 0x5Du */ /* 0x004811BC: cmp esi, 0x5d */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(0x5Du);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_LE(_flag_a, _flag_b)) goto L_004811D8; /* 0x004811BF: jle 0x4811d8 */

L_004811C1:
    /* cmp esi, 0x5Eu */ /* 0x004811C1: cmp esi, 0x5e */
    _flag_a = (uint32_t)(esi); _flag_b = (uint32_t)(0x5Eu);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_NE(_flag_a, _flag_b)) goto L_00481312; /* 0x004811C4: jne 0x481312 */

L_004811CA:
    SET_LO8(eax, MEM8(0x5AD924)); /* 0x004811CA: mov al, byte ptr [0x5ad924] */
    MEM8(esp + 0x28) = (uint8_t)(LO8(eax)); /* 0x004811CF: mov byte ptr [esp + 0x28], al */
    goto L_00481312; /* 0x004811D3: jmp 0x481312 */

L_004811D8:
    edx = MEM32(esp + 0x24); /* 0x004811D8: mov edx, dword ptr [esp + 0x24] */
    ecx = esp + 0x10; /* 0x004811DC: lea ecx, [esp + 0x10] */
    PUSH32(esp, ecx); /* 0x004811E0: push ecx */
    PUSH32(esp, ebp); /* 0x004811E1: push ebp */
    PUSH32(esp, edx); /* 0x004811E2: push edx */
    RECOMP_CALL(sub_00484520); /* 0x004811E3: call 0x484520 */
    RECOMP_FLAGS_IN();
    ebp = eax; /* 0x004811E8: mov ebp, eax */
    eax = MEM32(esp + 0x1C); /* 0x004811EA: mov eax, dword ptr [esp + 0x1c] */
    ecx = esi + (-0x5A); /* 0x004811EE: lea ecx, [esi - 0x5a] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x004811F1: add esp, 0xc */
    _flag_k = FK_ADD;
    /* cmp ecx, 3 */ /* 0x004811F4: cmp ecx, 3 */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(3);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    edi = eax; /* 0x004811F7: mov edi, eax */
    if (CMP_A(_flag_a, _flag_b)) goto L_00481312; /* 0x004811F9: ja 0x481312 */

L_004811FF:
    { uint32_t _jt = MEM32(ecx * 4 + 0x481334); /* 0x004811FF: jmp dword ptr [ecx*4 + 0x481334] */
    switch (_jt) {
    case 0x00481206u: goto L_00481206;
    case 0x00481250u: goto L_00481250;
    case 0x00481298u: goto L_00481298;
    case 0x004812D1u: goto L_004812D1;
    default: RECOMP_ITAIL(_jt); return;
    } }

L_00481206:
    /* test eax, eax */ /* 0x00481206: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    esi = 1; /* 0x00481208: mov esi, 1 */
    if (TEST_NZ(_flag_a, _flag_b)) goto L_00481216; /* 0x0048120D: jne 0x481216 */

L_0048120F:
    RECOMP_CALL(sub_00408A80); /* 0x0048120F: call 0x408a80 */
    RECOMP_FLAGS_IN();
    edi = esi; /* 0x00481214: mov edi, esi */

L_00481216:
    RECOMP_CALL(sub_00410EE0); /* 0x00481216: call 0x410ee0 */
    RECOMP_FLAGS_IN();
    /* test LO8(eax), LO8(eax) */ /* 0x0048121B: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    MEM8(esp + 0x28) = (uint8_t)(LO8(eax)); /* 0x0048121D: mov byte ptr [esp + 0x28], al */
    if (TEST_Z(_flag_a, _flag_b)) goto L_00481312; /* 0x00481221: je 0x481312 */

L_00481227:
    RECOMP_CALL(sub_00410EA0); /* 0x00481227: call 0x410ea0 */
    RECOMP_FLAGS_IN();
    /* test LO8(eax), LO8(eax) */ /* 0x0048122C: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    MEM8(esp + 0x28) = (uint8_t)(LO8(eax)); /* 0x0048122E: mov byte ptr [esp + 0x28], al */
    if (TEST_Z(_flag_a, _flag_b)) goto L_00481312; /* 0x00481232: je 0x481312 */

L_00481238:
    PUSH32(esp, edi); /* 0x00481238: push edi */
    RECOMP_CALL(sub_004113B0); /* 0x00481239: call 0x4113b0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x0048123E: add esp, 4 */
    _flag_k = FK_ADD;
    MEM8(esp + 0x28) = (uint8_t)(LO8(eax)); /* 0x00481241: mov byte ptr [esp + 0x28], al */
    if(edi!=autosave_slot121d) select121d(0,0);
    MEM32(0x5AD924) = esi; /* 0x00481245: mov dword ptr [0x5ad924], esi */
    goto L_00481312; /* 0x0048124B: jmp 0x481312 */

L_00481250:
    autosave_slot121d=0;
    /* test eax, eax */ /* 0x00481250: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_Z(_flag_a, _flag_b)) goto L_00481312; /* 0x00481252: je 0x481312 */

L_00481258:
    PUSH32(esp, eax); /* 0x00481258: push eax */
    RECOMP_CALL(sub_00411A60); /* 0x00481259: call 0x411a60 */
    RECOMP_FLAGS_IN();
    SET_LO8(ebx, LO8(eax)); /* 0x0048125E: mov bl, al */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00481260: add esp, 4 */
    _flag_k = FK_ADD;
    MEM8(esp + 0x28) = (uint8_t)(LO8(ebx)); /* 0x00481263: mov byte ptr [esp + 0x28], bl */
    MEM32(0x5AD924) = edi; /* 0x00481267: mov dword ptr [0x5ad924], edi */
    RECOMP_CALL(sub_00410F50); /* 0x0048126D: call 0x410f50 */
    RECOMP_FLAGS_IN();
    /* test LO8(eax), LO8(eax) */ /* 0x00481272: test al, al */
    _flag_a = (uint32_t)(LO8(eax)) << 24; _flag_b = (uint32_t)(LO8(eax)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_00481312; /* 0x00481274: je 0x481312 */

L_0048127A:
    /* test LO8(ebx), LO8(ebx) */ /* 0x0048127A: test bl, bl */
    _flag_a = (uint32_t)(LO8(ebx)) << 24; _flag_b = (uint32_t)(LO8(ebx)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_00481312; /* 0x0048127C: je 0x481312 */

L_00481282:
    select121d(edi,1);
    PUSH32(esp, 4); /* 0x00481282: push 4 */
    RECOMP_CALL(sub_0044AF00); /* 0x00481284: call 0x44af00 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00481289: add esp, 4 */
    _flag_k = FK_ADD;
    MEM32(0x5672DC) = 1; /* 0x0048128C: mov dword ptr [0x5672dc], 1 */
    goto L_00481312; /* 0x00481296: jmp 0x481312 */

L_00481298:
    if(edi==autosave_slot121d) select121d(0,0);
    /* test eax, eax */ /* 0x00481298: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004812A6; /* 0x0048129A: jne 0x4812a6 */

L_0048129C:
    RECOMP_CALL(sub_00408A80); /* 0x0048129C: call 0x408a80 */
    RECOMP_FLAGS_IN();
    edi = 1; /* 0x004812A1: mov edi, 1 */

L_004812A6:
    PUSH32(esp, edi); /* 0x004812A6: push edi */
    RECOMP_CALL(sub_00411B30); /* 0x004812A7: call 0x411b30 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004812AC: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, edi); /* 0x004812AF: push edi */
    RECOMP_CALL(sub_00408B70); /* 0x004812B0: call 0x408b70 */
    RECOMP_FLAGS_IN();
    MEM8(esp + 0x2C) = (uint8_t)(LO8(eax)); /* 0x004812B5: mov byte ptr [esp + 0x2c], al */
    eax = MEM32(0x5AD924); /* 0x004812B9: mov eax, dword ptr [0x5ad924] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004812BE: add esp, 4 */
    _flag_k = FK_ADD;
    /* cmp edi, eax */ /* 0x004812C1: cmp edi, eax */
    _flag_a = (uint32_t)(edi); _flag_b = (uint32_t)(eax);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_NE(_flag_a, _flag_b)) goto L_00481312; /* 0x004812C3: jne 0x481312 */

L_004812C5:
    MEM32(0x5AD924) = 0; /* 0x004812C5: mov dword ptr [0x5ad924], 0 */
    goto L_00481312; /* 0x004812CF: jmp 0x481312 */

L_004812D1:
    autosave_slot121d=0;
    PUSH32(esp, eax); /* 0x004812D1: push eax */
    RECOMP_CALL(sub_00411C20); /* 0x004812D2: call 0x411c20 */
    RECOMP_FLAGS_IN();
    MEM8(esp + 0x2C) = (uint8_t)(LO8(eax)); /* 0x004812D7: mov byte ptr [esp + 0x2c], al */
    select121d(edi,LO8(eax)!=0);
    eax = MEM32(0x5672E0); /* 0x004812DB: mov eax, dword ptr [0x5672e0] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004812E0: add esp, 4 */
    _flag_k = FK_ADD;
    esi = 1; /* 0x004812E3: mov esi, 1 */
    /* test eax, eax */ /* 0x004812E8: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_004812F2; /* 0x004812EA: jne 0x4812f2 */

L_004812EC:
    MEM32(0x5672E0) = esi; /* 0x004812EC: mov dword ptr [0x5672e0], esi */

L_004812F2:
    eax = MEM32(0x4A9420); /* 0x004812F2: mov eax, dword ptr [0x4a9420] */
    MEM32(0x5AD924) = edi; /* 0x004812F7: mov dword ptr [0x5ad924], edi */
    /* test eax, eax */ /* 0x004812FD: test eax, eax */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(eax);
    _cf = 0;
    _flag_k = FK_TEST;
    if (TEST_NZ(_flag_a, _flag_b)) goto L_00481307; /* 0x004812FF: jne 0x481307 */

L_00481301:
    MEM32(0x5AD924) = esi; /* 0x00481301: mov dword ptr [0x5ad924], esi */

L_00481307:
    RECOMP_CALL(sub_00408320); /* 0x00481307: call 0x408320 */
    RECOMP_FLAGS_IN();
    MEM32(0x5672E8) = esi; /* 0x0048130C: mov dword ptr [0x5672e8], esi */

L_00481312:
    ecx = MEM32(esp + 0x28); /* 0x00481312: mov ecx, dword ptr [esp + 0x28] */
    eax = MEM32(esp + 0x2C); /* 0x00481316: mov eax, dword ptr [esp + 0x2c] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(0xFFu);
    ecx = ecx & 0xFFu; /* 0x0048131A: and ecx, 0xff */
    _cf = 0;
    _flag_k = FK_TEST;
    edi = POP32_VAL(esp); /* 0x00481320: pop edi */
    MEM32(eax) = ecx; /* 0x00481321: mov dword ptr [eax], ecx */
    MEM32(eax + 0xC) = 6; /* 0x00481323: mov dword ptr [eax + 0xc], 6 */
    eax = ebp; /* 0x0048132A: mov eax, ebp */
    esi = POP32_VAL(esp); /* 0x0048132C: pop esi */
    ebp = POP32_VAL(esp); /* 0x0048132D: pop ebp */
    ebx = POP32_VAL(esp); /* 0x0048132E: pop ebx */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x10u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x10u; /* 0x0048132F: add esp, 0x10 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x00481332: ret  */

}
