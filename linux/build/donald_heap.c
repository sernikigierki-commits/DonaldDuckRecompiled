#include <stdint.h>
#include <stdio.h>
#include <limits.h>
#include "win32hle.h"

/*
 * DONALD_HEAP_SHIMS
 *
 * Emulacja funkcji pamieciowych MSVCRT.
 * Wszystkie wskazniki trafiajace do Donalda
 * pochodza z 32-bitowej przestrzeni pamieci PCRecomp.
 */

static unsigned int heap_logs = 0;

static void heap_log(
    const char *name,
    uint32_t size,
    uint32_t result
) {
    if (heap_logs++ < 50 || !result) {
        fprintf(stderr,
            "[DONALD HEAP] %s size=%u -> 0x%08X\n",
            name, size, result);
    }
}

/* void * __cdecl malloc(size_t size) */
static void donald_malloc(void) {
    uint32_t size = A32(0);

    /* MSVCRT dopuszcza zerowy rozmiar.
       Przydzielamy minimalny blok. */
    void *ptr = hle_heap_alloc(size ? size : 1, 0);
    uint32_t va = hle_va(ptr);

    heap_log("malloc", size, va);

    RET(va, 0);
}

/* void __cdecl free(void *ptr) */
static void donald_free(void) {
    uint32_t va = A32(0);

    if (va) {
        void *ptr = hle_ptr(va);

        if (!hle_heap_ok(ptr)) {
            hle_fatal(
                "free: nieprawidlowy wskaznik 0x%08X",
                va);
        }

        hle_heap_free(ptr);
    }

    RETV(0);
}

/* void * __cdecl calloc(size_t count, size_t size) */
static void donald_calloc(void) {
    uint32_t count = A32(0);
    uint32_t size = A32(1);

    uint64_t total = (uint64_t)count * size;

    if (total > UINT32_MAX) {
        fprintf(stderr,
            "[DONALD HEAP] calloc overflow: %u * %u\n",
            count, size);
        RET(0, 0);
    }

    uint32_t bytes = (uint32_t)total;
    void *ptr = hle_heap_alloc(bytes ? bytes : 1, 1);
    uint32_t va = hle_va(ptr);

    heap_log("calloc", bytes, va);

    RET(va, 0);
}

/* void * __cdecl realloc(void *ptr, size_t size) */
static void donald_realloc(void) {
    uint32_t old_va = A32(0);
    uint32_t size = A32(1);

    void *old_ptr = hle_ptr(old_va);

    if (old_va && !hle_heap_ok(old_ptr)) {
        hle_fatal(
            "realloc: nieprawidlowy wskaznik 0x%08X",
            old_va);
    }

    /* realloc(ptr, 0) zwalnia stary blok. */
    if (old_va && size == 0) {
        hle_heap_free(old_ptr);
        RET(0, 0);
    }

    void *new_ptr = hle_heap_realloc(
        old_ptr, size ? size : 1, 0);

    uint32_t new_va = hle_va(new_ptr);

    heap_log("realloc", size, new_va);

    RET(new_va, 0);
}

/* size_t __cdecl _msize(void *ptr) */
static void donald_msize(void) {
    uint32_t va = A32(0);

    if (!va || !hle_heap_ok(hle_ptr(va))) {
        hle_fatal(
            "_msize: nieprawidlowy wskaznik 0x%08X",
            va);
    }

    RET(hle_heap_size(hle_ptr(va)), 0);
}

const win32hle_shim donald_heap_shims[] = {
    { "malloc",  donald_malloc },
    { "free",    donald_free },
    { "calloc",  donald_calloc },
    { "realloc", donald_realloc },
    { "_msize",  donald_msize },
    { NULL, NULL }
};
