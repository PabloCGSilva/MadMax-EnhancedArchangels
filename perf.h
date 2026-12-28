// perf.h (test builds, EA_PERF): how long the frames are and how much of them is our own work, one line every ten seconds.
#pragma once
#if EA_PERF
#include <tlhelp32.h>
#ifndef EA_PERF_IO
#define EA_PERF_IO 0             // 1: the disk reads and file openings of the game's thread are timed too (hooks in kernelbase)
#endif
#ifndef EA_PERF_LONG
#define EA_PERF_LONG 80          // ms: a frame longer than this gets a line of its own
#endif
namespace perf {
enum Part { HORN, TANKER, BIKES, PAINT, CARS, TEXT, RIG, SCREEN, PARTS };
static const char* const NAMES[PARTS] = { "horn", "tanker", "bikes", "paint", "cars", "texts", "rig", "screen" };
static volatile LONG64 g_time[PARTS]; static volatile LONG g_calls[PARTS];
static LONGLONG Now() { LARGE_INTEGER q; QueryPerformanceCounter(&q); return q.QuadPart; }
struct Scope {
    const Part part; const LONGLONG from;
    explicit Scope(Part p) : part(p), from(Now()) {}
    ~Scope() { InterlockedExchangeAdd64(&g_time[part], Now() - from); InterlockedIncrement(&g_calls[part]); }
};
// what the containers cost: every member of one goes through CResourceLoader::UpdateResourceIfCached (the hook in archangels.cpp)
static volatile LONG64 g_loadTime, g_loadBytes; static volatile LONG g_loadMembers, g_loadHere; static DWORD g_game; static char g_loadName[64];
struct Load {
    const LONGLONG from;
    Load(const char* file, unsigned size) : from(Now()) {
        __try { const size_t n = strnlen(file, 260); const char* s = file + n; while (s > file && s[-1] != '/' && s[-1] != '\\') s--; strncpy_s(g_loadName, s, _TRUNCATE); } __except (EXCEPTION_EXECUTE_HANDLER) {}
        InterlockedIncrement(&g_loadMembers); InterlockedExchangeAdd64(&g_loadBytes, size); if (GetCurrentThreadId() == g_game) InterlockedIncrement(&g_loadHere);
    }
    ~Load() { InterlockedExchangeAdd64(&g_loadTime, Now() - from); }
};
// what the game's thread reads from the disk
static LONGLONG g_readTime; static uint64_t g_readBytes; static int g_reads; static BOOL (WINAPI* Read_orig)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
static BOOL WINAPI Read_hook(HANDLE h, LPVOID to, DWORD n, LPDWORD got, LPOVERLAPPED o) {
    if (GetCurrentThreadId() != g_game) return Read_orig(h, to, n, got, o);
    const LONGLONG from = Now(); const BOOL ok = Read_orig(h, to, n, got, o); const DWORD e = GetLastError(); g_readTime += Now() - from; g_readBytes += n; g_reads++; SetLastError(e); return ok;
}
static LONGLONG g_openTime; static int g_opens; static HANDLE (WINAPI* Open_orig)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
static HANDLE WINAPI Open_hook(LPCWSTR p, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES sa, DWORD c, DWORD f, HANDLE t) {
    if (GetCurrentThreadId() != g_game) return Open_orig(p, a, s, sa, c, f, t);
    const LONGLONG from = Now(); const HANDLE h = Open_orig(p, a, s, sa, c, f, t); const DWORD e = GetLastError(); g_openTime += Now() - from; g_opens++; SetLastError(e); return h;
}
// the watch: when no frame has come for EA_PERF_STALL ms, what every busy thread of the game is doing at that moment (address, and the game's functions on its stack)
#ifndef EA_PERF_STALL
#define EA_PERF_STALL 120
#endif
static volatile LONGLONG g_frameAt; static void (*g_say)(const char*, ...);
static void Where(uintptr_t a, char* out, size_t n) {
    HMODULE m = nullptr; char path[MAX_PATH] = "?";
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)a, &m) || !m) { snprintf(out, n, "%llX", (unsigned long long)a); return; }
    if (m == GetModuleHandleA(nullptr)) { snprintf(out, n, "%llX", (unsigned long long)a); return; }
    GetModuleFileNameA(m, path, sizeof path); const char* s = strrchr(path, '\\'); snprintf(out, n, "%s+%llX", s ? s + 1 : path, (unsigned long long)(a - (uintptr_t)m));
}
static DWORD WINAPI Watch(LPVOID) {
    static uint64_t stack[2048]; static uintptr_t waits[12]; int nWaits = 0; const HMODULE nt = GetModuleHandleA("ntdll.dll");
    for (const char* w : { "NtWaitForSingleObject", "NtWaitForMultipleObjects", "NtWaitForAlertByThreadId", "NtDelayExecution", "NtWaitForWorkViaWorkerFactory", "NtRemoveIoCompletion", "NtRemoveIoCompletionEx", "NtSignalAndWaitForSingleObject", "NtWaitForKeyedEvent" })
        if (uintptr_t f = (uintptr_t)GetProcAddress(nt, w)) waits[nWaits++] = f;
    const uint8_t* exe = (const uint8_t*)GetModuleHandleA(nullptr); const uintptr_t lo = (uintptr_t)exe + 0x1000, hi = (uintptr_t)exe + ((const IMAGE_NT_HEADERS*)(exe + ((const IMAGE_DOS_HEADER*)exe)->e_lfanew))->OptionalHeader.SizeOfImage;
    LARGE_INTEGER f; QueryPerformanceFrequency(&f); LONGLONG seen = 0; int told = 0, minute = 0; ULONGLONG from = 0;
    for (;; Sleep(15)) {
        const LONGLONG at = g_frameAt; if (!at) continue;
        const double ms = (Now() - at) * 1000.0 / f.QuadPart; if (at != seen) { seen = at; told = 0; }
        if (ms < (told ? 400 : EA_PERF_STALL) || told > 1) continue;
        told++; const ULONGLONG t = GetTickCount64(); if (t - from > 60000) { from = t; minute = 0; } if (++minute > 8) continue;
        MEMORYSTATUSEX mem = { sizeof mem }; GlobalMemoryStatusEx(&mem); g_say("perf: STALL, no frame for %.0f ms; %llu MB of memory free", ms, mem.ullAvailPhys >> 20);
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0); if (snap == INVALID_HANDLE_VALUE) continue;
        THREADENTRY32 e = { sizeof e }; int lines = 0;
        for (BOOL ok = Thread32First(snap, &e); ok && lines < 14; ok = Thread32Next(snap, &e)) {
            if (e.th32OwnerProcessID != GetCurrentProcessId() || e.th32ThreadID == GetCurrentThreadId()) continue;
            HANDLE h = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, e.th32ThreadID); if (!h) continue;
            CONTEXT c = {}; c.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER; size_t n = 0; bool got = false;
            if (SuspendThread(h) != (DWORD)-1) {                                        // nothing that takes a lock between here and ResumeThread
                got = GetThreadContext(h, &c) != 0;
                MEMORY_BASIC_INFORMATION q; if (got && VirtualQuery((LPCVOID)c.Rsp, &q, sizeof q) && q.State == MEM_COMMIT) for (const size_t most = ((uintptr_t)q.BaseAddress + q.RegionSize - c.Rsp) / 8; n < _countof(stack) && n < most; n++) stack[n] = ((const uint64_t*)c.Rsp)[n];
                ResumeThread(h);
            }
            CloseHandle(h); if (!got) continue;
            const bool game = e.th32ThreadID == g_game; bool waiting = false; for (int i = 0; i < nWaits; i++) if (c.Rip - waits[i] < 0x20) waiting = true;
            if (waiting && !game) continue;
            char line[900], w[96]; Where(c.Rip, w, sizeof w); int u = snprintf(line, sizeof line, "perf:   thread %lu%s%s at %s <-", e.th32ThreadID, game ? " (the game's)" : "", waiting ? " waits" : "", w), k = 0;
            for (size_t i = 0; i < n && k < 22 && u < 780; i++) {
                const uintptr_t a = (uintptr_t)stack[i]; if (a >= lo && a < hi) { u += snprintf(line + u, sizeof line - u, " %llX", (unsigned long long)a); k++; continue; }
                if (i < 160 && a > 0x7FF000000000 && a < 0x7FFFFFFF0000) { Where(a, w, sizeof w); if (strchr(w, '+')) { u += snprintf(line + u, sizeof line - u, " %s", w); k++; } }
            }
            g_say("%s", line); lines++;
        }
        CloseHandle(snap);
    }
    return 0;
}
static int Order(const void* a, const void* b) { const float x = *(const float*)a, y = *(const float*)b; return x < y ? -1 : x > y; }
static void Frame(void (*say)(const char*, ...)) {          // once a frame, game thread
    static float ms[4096]; static int n; static LONGLONG last, since, per; const LONGLONG now = Now();
    if (!per) { LARGE_INTEGER f; QueryPerformanceFrequency(&f); per = f.QuadPart; }
    if (last && n < 4096) ms[n++] = (float)((now - last) * 1000.0 / per);
    g_frameAt = now;
    if (!g_game) { g_say = say; CloseHandle(CreateThread(nullptr, 0, Watch, nullptr, 0, nullptr)); say("perf: freezes of %d ms and more are recorded", EA_PERF_STALL); }
    if (EA_PERF_IO && !g_game) { MH_STATUS a = MH_CreateHookApi(L"kernelbase", "ReadFile", (LPVOID)Read_hook, (LPVOID*)&Read_orig); if (a == MH_OK) a = MH_EnableHook((LPVOID)GetProcAddress(GetModuleHandleW(L"kernelbase"), "ReadFile")); say("perf: reads timed: %s", MH_StatusToString(a));
        a = MH_CreateHookApi(L"kernelbase", "CreateFileW", (LPVOID)Open_hook, (LPVOID*)&Open_orig); if (a == MH_OK) a = MH_EnableHook((LPVOID)GetProcAddress(GetModuleHandleW(L"kernelbase"), "CreateFileW")); say("perf: openings timed: %s", MH_StatusToString(a)); }
    g_game = GetCurrentThreadId();
    { const LONG64 t = InterlockedExchange64(&g_loadTime, 0), size = InterlockedExchange64(&g_loadBytes, 0); const LONG k = InterlockedExchange(&g_loadMembers, 0), here = InterlockedExchange(&g_loadHere, 0);
      const double frame = last ? (now - last) * 1000.0 / per : 0; if (frame > EA_PERF_LONG) say("perf: a frame of %.0f ms; in it %ld members of containers (%ld on the game's thread, %.1f MB, %.0f ms), last %s; %d reads from the disk on the game's thread, %.1f MB, %.0f ms; %d files opened, %.0f ms", frame, k, here, size / 1e6, t * 1000.0 / per, k ? g_loadName : "-", g_reads, g_readBytes / 1e6, g_readTime * 1000.0 / per, g_opens, g_openTime * 1000.0 / per);
      g_reads = 0; g_readBytes = 0; g_readTime = 0; g_opens = 0; g_openTime = 0; }
    last = now; if (!since) since = now;
    if (now - since < 10 * per || n < 30) return;
    double all = 0; for (int i = 0; i < n; i++) all += ms[i];
    qsort(ms, n, sizeof ms[0], Order); char line[600]; int at = 0;
    for (int p = 0; p < PARTS; p++) { const LONG64 t = InterlockedExchange64(&g_time[p], 0); const LONG c = InterlockedExchange(&g_calls[p], 0); at += sprintf_s(line + at, sizeof line - at, ", %s %.1f us (%.1f calls)", NAMES[p], t * 1e6 / per / n, (double)c / n); }
    say("perf: %d frames, average %.1f ms, middle %.1f, 95%% %.1f, 99%% %.1f, worst %.0f; ours a frame%s", n, all / n, ms[n / 2], ms[n * 95 / 100], ms[n * 99 / 100], ms[n - 1], line + 1);
    n = 0; since = now;
}
}
#define PERF(part) perf::Scope perfScope_(perf::part)
#else
#define PERF(part) (void)0
#endif
