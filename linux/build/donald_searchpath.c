#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "win32hle.h"

/* Konwersja i sprawdzenie istnienia pliku.
 * Zwracamy sciezke WINDOWS, nie linuksowa.
 */
static int donald_try_path(const char *guest, char *out, size_t n) {
    char host[1024];

    if (!guest || !*guest ||
        !hle_host_path(guest, host, sizeof host))
        return 0;

    hle_guest_path(host, out, n);
    return out[0] != 0;
}

static int donald_try_dir(
    const char *dir, const char *name,
    char *out, size_t n
) {
    char candidate[2048];
    int written;

    if (!dir || !*dir)
        return donald_try_path(name, out, n);

    size_t len = strlen(dir);
    char last = dir[len - 1];

    written = snprintf(candidate, sizeof candidate,
        "%s%s%s", dir,
        last == '\\' || last == '/' ? "" : "\\",
        name);

    if (written < 0 || written >= (int)sizeof candidate)
        return 0;

    return donald_try_path(candidate, out, n);
}

/* KERNEL32 WINAPI:
 * DWORD SearchPathA(path, file, extension,
 *                   bufferLength, buffer, filePart)
 */
static void donald_SearchPathA(void) {
    const char *path = ASTR(0);
    const char *name = ASTR(1);
    const char *ext  = ASTR(2);

    uint32_t capacity = A32(3);
    uint32_t buffer_va = A32(4);
    uint32_t filepart_va = A32(5);

    char filename[1024] = {0};
    char resolved[2048] = {0};
    int found = 0;

    if (filepart_va)
        MEM32(filepart_va) = 0;

    if (!name || !*name) {
        hle_set_last_error(87); /* INVALID_PARAMETER */
        RET(0, 6);
    }

    /* Dopisujemy rozszerzenie, jezeli go brak. */
    const char *leaf = name;
    const char *a = strrchr(name, '\\');
    const char *b = strrchr(name, '/');

    if (a && a + 1 > leaf) leaf = a + 1;
    if (b && b + 1 > leaf) leaf = b + 1;

    const char *suffix =
        ext && *ext && !strchr(leaf, '.') ? ext : "";

    if (snprintf(filename, sizeof filename,
                 "%s%s", name, suffix) >= (int)sizeof filename) {
        hle_set_last_error(206); /* FILENAME_EXCED_RANGE */
        RET(0, 6);
    }

    /* Jezeli nazwa zawiera katalog lub dysk,
       sprawdzamy sciezke bez przeszukiwania PATH. */
    if (strchr(filename, '\\') ||
        strchr(filename, '/') ||
        strchr(filename, ':')) {

        found = donald_try_path(
            filename, resolved, sizeof resolved);

    } else if (path && *path) {

        /* Jawny PATH: katalogi rozdzielone srednikiem. */
        const char *p = path;

        while (*p && !found) {
            const char *end = strchr(p, ';');
            size_t len = end ? (size_t)(end - p) : strlen(p);

            char dir[1024];

            if (len < sizeof dir) {
                memcpy(dir, p, len);
                dir[len] = 0;

                found = donald_try_dir(
                    dir, filename, resolved, sizeof resolved);
            }

            if (!end) break;
            p = end + 1;
        }

    } else {
        /* Podstawowe katalogi wyszukiwania.
         * Nie jest to jeszcze pelna emulacja Windows PATH.
         */
        found = donald_try_path(
            filename, resolved, sizeof resolved);

        if (!found)
            found = donald_try_dir(
                "C:\\WINDOWS\\System32",
                filename, resolved, sizeof resolved);

        if (!found)
            found = donald_try_dir(
                "C:\\WINDOWS",
                filename, resolved, sizeof resolved);
    }

    static unsigned int calls = 0;

    if (calls++ < 40) {
        fprintf(stderr,
            "[DONALD] SearchPathA(path=\"%s\", "
            "file=\"%s\", ext=\"%s\") -> %s\n",
            path ? path : "(NULL)",
            name,
            ext ? ext : "(NULL)",
            found ? resolved : "NOT FOUND");
    }

    if (!found) {
        hle_set_last_error(2); /* FILE_NOT_FOUND */
        RET(0, 6);
    }

    size_t length = strlen(resolved);
    uint32_t required = (uint32_t)length + 1;

    /* Za maly bufor: zwroc potrzebny rozmiar
       wraz ze znakiem konca tekstu. */
    if (capacity < required) {
        hle_set_last_error(122); /* INSUFFICIENT_BUFFER */
        RET(required, 6);
    }

    if (!buffer_va) {
        hle_set_last_error(87);
        RET(0, 6);
    }

    memcpy(hle_ptr(buffer_va), resolved, required);

    if (filepart_va) {
        const char *part = strrchr(resolved, '\\');
        part = part ? part + 1 : resolved;

        MEM32(filepart_va) =
            buffer_va + (uint32_t)(part - resolved);
    }

    hle_set_last_error(0);
    RET((uint32_t)length, 6);
}

const win32hle_shim donald_searchpath_shims[] = {
    { "SearchPathA", donald_SearchPathA },
    { NULL, NULL }
};
