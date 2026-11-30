#!/usr/bin/env python3
"""STEP 122A: port the tested Linux 121I/121L autosave hook to Windows x64.

Reads the frozen 119W recompiled sources in reference/, extracts the two native
functions, applies the exact 121I slot/progress/commit corrections and writes a
strong Windows override. The original definitions are made weak by
cmake/lifted.cmake, so the ported functions replace them without touching the
protected reference tree. Also patches the Windows copies of menu115d.c and
screen114f.c for the localised notification and F8 setting.

Run from the repository root. Re-running is safe: already-patched menu/screen
files are verified and left alone.
"""
import hashlib
import json
import re
import sys
from pathlib import Path

W = Path(__file__).resolve().parents[1]
GEN = W / "engine/generated/donald"
OUT = W / "engine/analysis/step121-autosave"
MENU = W / "engine/analysis/step119-install/audit119w-adf7254u/engine/menu115d.c"
SCREEN = W / "engine/analysis/step119-install/audit119w-adf7254u/engine/screen114f.c"
SOURCE_SHA = {
    "recomp_0000.c": "03920b405e3386761aeea9aa41007da43905875934b7b492603b360e71817ddc",
    "recomp_0014.c": "16e66bd82b2968a090d13ee118992b135f1d44754715ee849006e854ce017f01",
}

HEADER = r'''#define RECOMP_GENERATED_CODE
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

'''

AUTO = r'''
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
'''


def sha_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def once(text: str, anchor: str, replacement: str) -> str:
    if text.count(anchor) != 1:
        raise RuntimeError("Unexpected anchor count: " + anchor[:120])
    return text.replace(anchor, replacement, 1)


def extract(text: str, name: str) -> str:
    m = re.search(r"^void " + name + r"\(void\) \{", text, re.M)
    if not m:
        raise RuntimeError("Missing " + name)
    end = text.index("\n}", m.end()) + 2
    return text[m.start():end] + "\n"


def patch_transition(text: str) -> str:
    text = once(text, "    RECOMP_ENTER(0x004010F0u);",
                "    int a121_general_ok=0;\n    RECOMP_ENTER(0x004010F0u);")
    text = once(text,
                '    RECOMP_CALL(sub_00410EA0); /* 0x00404CD3: call 0x410ea0 */\n    RECOMP_FLAGS_IN();',
                '    if(enabled121d()) read121g(&before121g,getenv("DONALD_SAVE_OVERLAY"));\n'
                '    RECOMP_CALL(sub_00410EA0); /* 0x00404CD3: call 0x410ea0 */\n    RECOMP_FLAGS_IN();\n'
                '    a121_general_ok=LO8(eax)!=0;')
    return once(text,
                '    RECOMP_CALL(sub_00410EE0); /* 0x00404CD8: call 0x410ee0 */\n    RECOMP_FLAGS_IN();',
                '    RECOMP_CALL(sub_00410EE0); /* 0x00404CD8: call 0x410ee0 */\n    RECOMP_FLAGS_IN();\n' + AUTO)


def patch_dispatch(text: str) -> str:
    text = once(text, "L_004812D1:\n", "L_004812D1:\n    autosave_slot121d=0;\n")
    text = once(text,
                "    MEM8(esp + 0x2C) = (uint8_t)(LO8(eax)); /* 0x004812D7: mov byte ptr [esp + 0x2c], al */",
                "    MEM8(esp + 0x2C) = (uint8_t)(LO8(eax)); /* 0x004812D7: mov byte ptr [esp + 0x2c], al */\n"
                "    select121d(edi,LO8(eax)!=0);")
    text = once(text, "L_00481250:\n", "L_00481250:\n    autosave_slot121d=0;\n")
    text = once(text, "L_00481282:\n", "L_00481282:\n    select121d(edi,1);\n")
    text = once(text, "L_00481298:\n", "L_00481298:\n    if(edi==autosave_slot121d) select121d(0,0);\n")
    return once(text,
                "    MEM8(esp + 0x28) = (uint8_t)(LO8(eax)); /* 0x00481241: mov byte ptr [esp + 0x28], al */",
                "    MEM8(esp + 0x28) = (uint8_t)(LO8(eax)); /* 0x00481241: mov byte ptr [esp + 0x28], al */\n"
                "    if(edi!=autosave_slot121d) select121d(0,0);")


def write_autosave() -> str:
    OUT.mkdir(parents=True, exist_ok=True)
    pieces = []
    for filename, function, patch in (
        ("recomp_0000.c", "sub_004010F0", patch_transition),
        ("recomp_0014.c", "sub_004811A0", patch_dispatch),
    ):
        path = W / "reference/generated/donald" / filename
        raw = path.read_bytes()
        if sha_bytes(raw) != SOURCE_SHA[filename]:
            raise RuntimeError("Source SHA mismatch: " + str(path))
        pieces.append(patch(extract(raw.decode("utf-8"), function)))
    source = HEADER + "\n" + "\n".join(pieces)
    target = OUT / "autosave121d.c"
    target.write_text(source, encoding="utf-8", newline="\n")
    return sha_bytes(source.encode())


def patch_menu() -> None:
    text = MENU.read_text(encoding="utf-8")
    marker = "/* STEP 121H/121I, Windows 122A: native autosave status and F8 option. */"
    if marker in text:
        if 'autosave121h_key' not in text or 'static void a121_original_draw(void){' not in text:
            raise RuntimeError("Incomplete 122A menu patch")
        return
    helper = (W / "engine/analysis/step121-autosave/menu121_helper.inc").read_text(encoding="utf-8")
    if "void sub_004691A0(void){" not in text:
        raise RuntimeError("Unexpected menu115d.c")
    text = once(text, "void sub_004691A0(void){",
                marker + '\n#include "autosave121_policy.h"\n' + helper + "static void a121_original_draw(void){")
    text = once(text, "    ptr=c113_label(id,ptr);",
                "    ptr=c113_label(id,ptr);\n    if(id>=114&&id<=117)a121_options_ptr[id-114]=ptr;")
    old_now = """static unsigned long long r108_now(void) {
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t)) return 0;
    return (unsigned long long)t.tv_sec*1000ull+(unsigned long long)t.tv_nsec/1000000ull;
}"""
    new_now = """static unsigned long long r108_now(void) {
#ifdef _WIN32
    /* QueryPerformanceCounter via the existing Windows platform layer. */
    uint64_t f=dpc_frequency(),c=dpc_counter();
    if(!f) return 0;
    return (unsigned long long)((c/f)*1000ull+(c%f)*1000ull/f);
#else
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t)) return 0;
    return (unsigned long long)t.tv_sec*1000ull+(unsigned long long)t.tv_nsec/1000000ull;
#endif
}"""
    text = once(text, old_now, new_now)
    MENU.write_text(text, encoding="utf-8", newline="\n")


def patch_screen() -> None:
    text = SCREEN.read_text(encoding="utf-8")
    if "autosave121h_key" in text:
        return
    anchor = "            if (hle_screen_key_hook && hle_screen_key_hook((int)sc, e.type == SDL_KEYDOWN)) break;"
    text = once(text, anchor,
                "            extern int autosave121h_key(int,int);\n"
                "            if(autosave121h_key((int)sc,e.type==SDL_KEYDOWN)) break;\n" + anchor)
    SCREEN.write_text(text, encoding="utf-8", newline="\n")


def main() -> int:
    patch_menu()
    patch_screen()
    digest = write_autosave()
    manifest = {
        "step": "122A",
        "source": SOURCE_SHA,
        "autosave121d.c": digest,
        "menu115d.c": sha_bytes(MENU.read_bytes()),
        "screen114f.c": sha_bytes(SCREEN.read_bytes()),
        "menu121_helper.inc": sha_bytes((OUT / "menu121_helper.inc").read_bytes()),
        "policy": sha_bytes((W / "platform/autosave121_policy.h").read_bytes()),
    }
    (OUT / "PORT-MANIFEST.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(manifest, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
