#include "../../step96-input-queue/donald_crt.step96.c"
#include <time.h>
#include <sys/stat.h>

/*
 * Step99: original save/load persistence.
 *
 * The original Load Game menu reads the write timestamp from a 280-byte
 * legacy _finddata_t (time_write at offset 12) and calls MSVCRT localtime on
 * that signed 32-bit time_t.  Verified at lifted callsite 0x004119B5:
 *
 *      lea  ecx, [esp+0x90]        ; &finddata.time_write
 *      push ecx
 *      call dword ptr [0x5C55DC]   ; localtime
 *      add  esp, 4                 ; __cdecl, caller cleans
 *      mov  edx, [eax+4]           ; tm_min
 *      mov  ecx, [eax+8]           ; tm_hour
 *      mov  edx, [eax+0x10]        ; tm_mon (0-based; game adds 1)
 *      mov  eax, [eax+0x0C]        ; tm_mday
 *
 * The guest is 32-bit x86; the host is 64-bit Linux.  Never copy a host
 * struct tm or host time_t into guest memory.  Fields are copied one by one
 * into a stable per-thread guest buffer.
 */

/* Nine legacy 32-bit fields, exactly the MSVCRT layout. */
#define GUEST_TM_SIZE 36u

static _Thread_local uint32_t tm_local99_va;
static _Thread_local uint32_t tm_gm99_va;

static uint32_t tm_buffer99(uint32_t *slot) {
    if (!*slot) {
        void *p = hle_heap_alloc(GUEST_TM_SIZE, 1);
        if (!p) return 0;
        *slot = hle_va(p);
    }
    return *slot;
}

/* Convert one signed 32-bit guest time_t.  The buffer belongs to the calling
 * guest thread, as MSVCRT's per-thread struct tm does; it is allocated once
 * per thread and reused, never once per call.  localtime and gmtime use
 * separate buffers (the original CRT does not require them to alias, and the
 * game only imports localtime).  Returns the guest pointer, or 0 with errno
 * set. */
static uint32_t make_tm99(uint32_t time_va, uint32_t *slot, int utc, const char *who) {
    uint32_t f[2];
    size_t page = crt75_frame(f, 2);
    (void)f;
    if (!time_va) {
        error80(22); /* EINVAL */
        return 0;
    }
    int32_t guest_time;
    transfer(time_va, &guest_time, 4, 0, page);
    time_t host_time = (time_t)guest_time;
    struct tm out;
    if ((utc ? gmtime_r(&host_time, &out) : localtime_r(&host_time, &out)) == NULL) {
        error80(22);
        static unsigned bad;
        if (bad++ < 8)
            fprintf(stderr, "[CRT99] %s(%d) -> NULL errno=EINVAL\n", who, guest_time);
        return 0;
    }
    uint32_t dest = tm_buffer99(slot);
    if (!dest) {
        error80(12); /* ENOMEM */
        return 0;
    }
    int32_t fields[9];
    fields[0] = out.tm_sec;
    fields[1] = out.tm_min;
    fields[2] = out.tm_hour;
    fields[3] = out.tm_mday;
    fields[4] = out.tm_mon;
    fields[5] = out.tm_year;
    fields[6] = out.tm_wday;
    fields[7] = out.tm_yday;
    fields[8] = out.tm_isdst;
    check_destination(dest, GUEST_TM_SIZE);
    transfer(dest, fields, GUEST_TM_SIZE, 1, page);
    static unsigned logs;
    if (logs++ < 16)
        fprintf(stderr,
                "[CRT99] %s guest=%08X time=%d -> %04d-%02d-%02d %02d:%02d:%02d "
                "wday=%d yday=%d isdst=%d buf=%08X\n",
                who, g_cur_func, guest_time,
                out.tm_year + 1900, out.tm_mon + 1, out.tm_mday,
                out.tm_hour, out.tm_min, out.tm_sec,
                out.tm_wday, out.tm_yday, out.tm_isdst, dest);
    return dest;
}

void donald_crt_localtime(void) {
    RET(make_tm99(A32(0), &tm_local99_va, 0, "localtime"), 0);
}
void donald_crt_gmtime(void) {
    RET(make_tm99(A32(0), &tm_gm99_va, 1, "gmtime"), 0);
}

/* _chmod(const char *path, int mode) __cdecl.  Reached from 0x004119A5 with
 * mode 0x180 (_S_IREAD|_S_IWRITE) for a non-empty save slot.  Windows only
 * models the read-only attribute; mirror that on the host.  Redirect through
 * the writable overlay first so the original asset tree is never modified. */
void donald_crt_chmod(void) {
    uint32_t f[3];
    size_t p = crt75_frame(f, 3);
    char path[260] = {0}, host[2048] = {0};
    int e = string87(f[1], p, path);
    if (!e) e = writable_path87(f[1], p, path);
    if (!e) {
        int exists = hle_host_path_for_write(path, host, sizeof host, 1);
        struct stat st;
        if (!exists || !*host || stat(host, &st)) {
            e = 2; /* ENOENT */
        } else {
            mode_t oldmode = st.st_mode & 07777;
            mode_t newmode;
            if (f[2] & 0x80u) newmode = oldmode | 0200u;   /* _S_IWRITE: clear read-only */
            else              newmode = oldmode & ~(mode_t)0222u;
            if ((f[2] & 0x100u) && !(newmode & 0400u)) newmode |= 0400u;
            if (chmod(host, newmode)) e = hosterror84(errno);
        }
    }
    if (e) error80(e);
    static unsigned logs;
    if (logs++ < 16)
        fprintf(stderr, "[CRT99] _chmod %s mode=%03X -> %d host=%s\n",
                path, f[2], e ? -1 : 0, host);
    RET(e ? UINT32_MAX : 0, 0);
}

/* _access(const char *path, int mode) __cdecl.  The launch shim used to be
 * the only implementation; this one shares the corrected resolver so
 * overlay-only directories (Data\SaveGame\HiddenSlot, Slot1..Slot4) report
 * consistently with _stat, _findfirst and fopen.  POSIX F_OK/R_OK/W_OK match
 * the MSVCRT mode values 0/4/2. */
void donald_crt_access(void) {
    uint32_t f[3];
    size_t p = crt75_frame(f, 3);
    char path[260] = {0}, host[2048] = {0};
    int e = string87(f[1], p, path);
    if (!e && (f[2] & ~6u)) e = 22;
    if (!e) {
        int exists = hle_host_path(path, host, sizeof host);
        if (!exists || !*host) e = 2; /* ENOENT */
        else if (access(host, (int)f[2]) != 0) e = hosterror84(errno);
    }
    if (e) error80(e);
    static unsigned logs;
    if (logs++ < 32)
        fprintf(stderr, "[CRT99] _access %s mode=%u -> %d errno=%d host=%s\n",
                path, f[2], e ? -1 : 0, *errno_ptr80(), host[0] ? host : "(none)");
    RET(e ? UINT32_MAX : 0, 0);
}

/* exit(int status) __cdecl.  Legacy CRT exit: flush stdio, run cleanup,
 * and terminate the guest.  hle_exit is idempotent (once flag) and flushes
 * stdout/stderr before leaving the guest. */
void donald_crt_exit(void) {
    hle_exit((int)A32(0));
    RETV(0);
}

/* _exit(int status) __cdecl.  Low-level termination without flushing or
 * atexit handlers.  Delegate to hle_exit for guest teardown. */
void donald_crt__exit(void) {
    hle_exit((int)A32(0));
    RETV(0);
}

static const win32hle_shim crt99[] = {
    { "localtime", donald_crt_localtime },
    { "gmtime", donald_crt_gmtime },
    { "_chmod", donald_crt_chmod },
    { "_access", donald_crt_access },
    { "exit", donald_crt_exit },
    { "_exit", donald_crt__exit },
    { NULL, NULL }
};
void donald_crt99_install(void) { win32hle_register(crt99); }
