#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
#ifndef _WIN32
#include <sys/uio.h>
#endif
#include "win32hle.h"

/* Odczyt 4 bajtow pamieci procesu bez SIGSEGV.
   Funkcja tylko dla diagnostycznego portu Linux. */
int donald_guest_try_read32(uint32_t va, uint32_t *out) {
    if (!va || !out)
        return 0;

    uint32_t word = 0;

    #ifdef _WIN32
    ssize_t n=dpc_transfer((void*)((uintptr_t)g_mem_base+(uint64_t)va),&word,sizeof word,0)?sizeof word:-1;
    #else
    struct iovec local = {
        .iov_base = &word,
        .iov_len = sizeof word
    };

    struct iovec remote = {
        .iov_base = (void *)((uintptr_t)g_mem_base + va),
        .iov_len = sizeof word
    };

    ssize_t n = process_vm_readv(
        getpid(), &local, 1, &remote, 1, 0
    );

    #endif
    if (n == (ssize_t)sizeof word) {
        *out = word;
        return 1;
    }

    static unsigned int failures;

    if (failures < 5 || failures % 16384 == 0) {
        fprintf(stderr,
            "[DONALD PROBE] Niedostepna pamiec: "
            "0x%08X (blad nr %u)\n",
            va, failures + 1);
    }

    failures++;
    return 0;
}
