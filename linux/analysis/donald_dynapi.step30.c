#include <stdint.h>
extern uint32_t donald_cd_resolve(const char *);
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "win32hle.h"

/*
 * Donald - eksperymentalny most dynamicznych API.
 *
 * Wpisy funkcji maja po 76 bajtow.
 * Nazwa jest zakodowana w pierwszych bajtach wpisu.
 */

static int decode_api(
    uint32_t index,
    char *out,
    size_t capacity
) {
    uint32_t count = MEM32(0x5BF330);

    if (index >= count || index >= 256)
        return 0;

    uint32_t entry = 0x4A3618u + index * 76u;

    uint32_t key = MEM32(entry);
    uint32_t len = MEM8(entry + 4u);

    if (!len || len > 43u || len >= capacity)
        return 0;

    uint8_t a = (uint8_t)key;
    uint8_t b = (uint8_t)(key >> 8);
    uint8_t da = (uint8_t)(key >> 16);
    uint8_t db = (uint8_t)(key >> 24);

    for (uint32_t i = 0; i < len; i++) {
        uint8_t encoded = MEM8(entry + 5u + i);
        uint8_t decoded = (uint8_t)(
            (uint8_t)(encoded - a) ^ b
        );

        if (decoded < 33 || decoded > 126)
            return 0;

        out[i] = (char)decoded;

        a = (uint8_t)(a + da);
        b = (uint8_t)(b + db);
    }

    out[len] = '\0';
    return 1;
}

uint32_t donald_dynapi_resolve(uint32_t index) {
    char name[80];

    if (!decode_api(index, name, sizeof name)) {
        fprintf(stderr,
            "[DONALD DYNAPI] Nie mozna odszyfrowac #%u\n",
            index);
        return 0;
    }

    /* Weryfikacja znanej pozycji zerowej. */
    if (index == 0 &&
        strcmp(name, "GetModuleHandleA") != 0) {
        fprintf(stderr,
            "[DONALD DYNAPI] NIEZGODNA NAZWA #0: %s\n",
            name);
        return 0;
    }

    uint32_t va = donald_cd_resolve(name);
    if (!va) va = hle_resolve(name);

    /* Nie tworz stubow z lokalnego char name[]!
       W przeciwnym razie rejestr shimow zapisze wiszacy wskaznik.
       Nieobslugiwane API pozostaje 0 i jest jawnie raportowane. */
    if (!va) {
        fprintf(stderr,
            "[DONALD DYNAPI] NIEOBSLUGIWANE API: #%u %s\n",
            index, name);
    }

    fprintf(stderr,
        "[DONALD DYNAPI] #%u %-32s -> 0x%08X\n",
        index, name, va);

    return va;
}
