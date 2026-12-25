// perf.h (test builds, EA_PERF): how long the frames are and how much of them is our own work, one line every ten seconds.
#pragma once
#if EA_PERF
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
static int Order(const void* a, const void* b) { const float x = *(const float*)a, y = *(const float*)b; return x < y ? -1 : x > y; }
static void Frame(void (*say)(const char*, ...)) {          // once a frame, game thread
    static float ms[4096]; static int n; static LONGLONG last, since, per; const LONGLONG now = Now();
    if (!per) { LARGE_INTEGER f; QueryPerformanceFrequency(&f); per = f.QuadPart; }
    if (last && n < 4096) ms[n++] = (float)((now - last) * 1000.0 / per);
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
