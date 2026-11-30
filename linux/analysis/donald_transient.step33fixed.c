#include <stdint.h>
#include <stdio.h>
#include "win32hle.h"

/* Dynamiczny kod oryginalu (13 B):
   A1 addrA / 33 05 addrB / FF E0   (mov eax,[A]; xor eax,[B]; jmp eax)
   albo ... / 50 C3                 (push eax; ret, takze tail jump)
   Przywolanie przez RECOMP_ICALL(stub) nie dziala w statycznym dispatch.
   Weryfikujemy caly szablon i kierujemy do juz zarejestrowanego shima.
   Nie wykonujemy natywnego kodu x86 z pamieci gry. */
uint32_t donald_transient_target(uint32_t stub, unsigned api, const char *label) {
    static unsigned reported[36];
    const uint32_t table = 0x004A3618u;
    if (api >= 36u || stub < 0x005BEDE0u || stub + 13u > 0x005BEDE0u + 0x464u)
        hle_fatal("donald JIT invalid address: stub=%08X index=%u", stub, api);

    const uint32_t slot = table + 76u * api;
    const uint8_t op11 = MEM8(stub + 11u), op12 = MEM8(stub + 12u);
    if (MEM8(stub) != 0xA1 || MEM8(stub + 5u) != 0x33 ||
        MEM8(stub + 6u) != 0x05 || MEM32(stub + 1u) != slot + 0x30u ||
        MEM32(stub + 7u) != slot ||
        !((op11 == 0xFF && op12 == 0xE0) || (op11 == 0x50 && op12 == 0xC3))) {
        hle_fatal("donald JIT template mismatch: stub=%08X api=%u (%s)", stub, api, label);
    }

    uint32_t va = MEM32(slot + 0x30u) ^ MEM32(slot);
    const char *name = hle_name(va);
    if (!name || !va)
        hle_fatal("donald JIT unresolved API #%u %s: target=%08X", api, label, va);

    if (reported[api]++ < 2)
        fprintf(stderr, "[DONALD JIT] #%u %-26s stub=%08X -> %08X (%s)\n",
                api, label, stub, va, name);
    return va;
}
