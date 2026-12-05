#if !defined(_WIN32) && !defined(__APPLE__) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
/* The renderer benches' window, frame clock and the numbers a process can read about itself. */
#include "gpu_bench.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#include <intrin.h>
#define GB_CYCLES 1
#endif
#else
#include <sys/resource.h>
#include <time.h>
#endif

double gb_wall(void) {
#if defined(_WIN32)
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / (double)f.QuadPart;
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
#endif
}

/* Sleeps until the wall time t (no spinning, so the wait costs no CPU). */
static void gb_sleep_until(double t) {
    double left = t - gb_wall();
    if (left <= 0) return;
#if defined(_WIN32)
    static HANDLE timer;
    if (!timer) timer = CreateWaitableTimerExW(NULL, NULL, 0x2 /* CREATE_WAITABLE_TIMER_HIGH_RESOLUTION */, TIMER_ALL_ACCESS);
    LARGE_INTEGER due;
    due.QuadPart = -(LONGLONG)(left * 1e7);
    if (timer && SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE)) WaitForSingleObject(timer, INFINITE);
    else Sleep((DWORD)(left * 1000));
#else
    struct timespec ts = { (time_t)left, (long)((left - (double)(time_t)left) * 1e9) };
    nanosleep(&ts, NULL);
#endif
}

static double gb_cpu(void) {
#if defined(GB_CYCLES)   /* process time ticks every 15.6 ms and aliases with a 60 Hz loop: count cycles */
    static ULONG64 tsc0, cycles0;
    static LARGE_INTEGER qpc0, freq;
    static int counted = -1;
    ULONG64 cycles = 0, tsc = __rdtsc();
    LARGE_INTEGER qpc;
    QueryPerformanceCounter(&qpc);
    if (counted < 0) {
        counted = QueryProcessCycleTime(GetCurrentProcess(), &cycles0) && QueryPerformanceFrequency(&freq);
        tsc0 = tsc; qpc0 = qpc;
        if (counted) return 0;
    }
    if (counted && QueryProcessCycleTime(GetCurrentProcess(), &cycles) && tsc > tsc0)
        return (double)(cycles - cycles0) * ((double)(qpc.QuadPart - qpc0.QuadPart) / (double)freq.QuadPart) / (double)(tsc - tsc0);
#endif
#if defined(_WIN32)
    FILETIME created, exited, kernel, user;
    GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user);
    ULONGLONG k = ((ULONGLONG)kernel.dwHighDateTime << 32) | kernel.dwLowDateTime;
    ULONGLONG u = ((ULONGLONG)user.dwHighDateTime << 32) | user.dwLowDateTime;
    return (double)(k + u) * 1e-7;
#else
    struct timespec t;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t);
    return (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
#endif
}

static double gb_peak_mb(void) {
#if defined(_WIN32)
    PROCESS_MEMORY_COUNTERS pmc;
    return GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof pmc) ? (double)pmc.PeakWorkingSetSize / 1048576.0 : 0;
#else
    struct rusage ru;
    getrusage(RUSAGE_SELF, &ru);
#if defined(__APPLE__)
    return (double)ru.ru_maxrss / 1048576.0;   /* bytes */
#else
    return (double)ru.ru_maxrss / 1024.0;      /* kilobytes */
#endif
#endif
}

void gb_add(gb_samples *s, double x) {
    if (s->n == s->cap) {
        s->cap = s->cap ? s->cap * 2 : 1024;
        s->v = realloc(s->v, sizeof(double) * (size_t)s->cap);
        if (!s->v) exit(1);
    }
    s->v[s->n++] = x;
}

static int gb_compare(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return x < y ? -1 : x > y;
}

gb_summary gb_summarize(gb_samples *s) {
    gb_summary out = { 0, 0, 0, 0 };
    if (!s->n) return out;
    qsort(s->v, (size_t)s->n, sizeof(double), gb_compare);
    double sum = 0;
    for (int i = 0; i < s->n; i++) sum += s->v[i];
    out.mean = sum / s->n;
    out.p50 = s->v[(int)(0.5 * (s->n - 1) + 0.5)];
    out.p99 = s->v[(int)(0.99 * (s->n - 1) + 0.5)];
    out.max = s->v[s->n - 1];
    return out;
}

bool gb_parse(int argc, char **argv, gb_options *o, const char *name, double seconds) {
    o->renderer = "gpu"; o->width = 1240; o->height = 820; o->repeat = 1; o->seconds = seconds; o->fps = 60;
    bool ok = true;
    for (int i = 1; i < argc && ok; i++) {
        const char *a = argv[i];
        if (!strcmp(a, "--renderer") && i + 1 < argc) o->renderer = argv[++i];
        else if (!strcmp(a, "--uncapped")) o->uncapped = true;
        else if (!strcmp(a, "--fps") && i + 1 < argc) o->fps = atof(argv[++i]);
        else if (!strcmp(a, "--quiet")) o->quiet = true;
        else if (!strcmp(a, "--size") && i + 1 < argc) ok = sscanf(argv[++i], "%dx%d", &o->width, &o->height) == 2;
        else if (!strcmp(a, "--repeat") && i + 1 < argc) o->repeat = atoi(argv[++i]);
        else if (!strcmp(a, "--seconds") && i + 1 < argc) o->seconds = atof(argv[++i]);
        else ok = false;
    }
    ok = ok && o->width > 0 && o->height > 0 && o->repeat > 0 && o->seconds > 0;
    if (!ok) fprintf(stderr, "usage: %s [--renderer gpu|opengl|software|auto] [--fps N] [--uncapped] [--size WxH] [--repeat N] [--seconds S] [--quiet]\n", name);
    return ok;
}

static bool gb_renderer(const char *name, cui_renderer_kind *kind) {
    if (!strcmp(name, "gpu")) *kind = CUI_RENDERER_GPU;
    else if (!strcmp(name, "opengl")) *kind = CUI_RENDERER_OPENGL;
    else if (!strcmp(name, "software")) *kind = CUI_RENDERER_SOFTWARE;
    else if (!strcmp(name, "auto")) *kind = CUI_RENDERER_AUTO;
    else return false;
    return true;
}

bool gb_open(gb_run *r, const gb_options *o, const char *title) {
    cui_renderer_kind kind;
    if (!gb_renderer(o->renderer, &kind)) { fprintf(stderr, "unknown renderer %s\n", o->renderer); return false; }
    setvbuf(stdout, NULL, _IONBF, 0);
    double created = gb_wall();
    r->app = cui_app_create(&(cui_app_desc){ .title = title, .width = o->width, .height = o->height, .continuous = true,
                                              .no_vsync = o->uncapped, .renderer = kind });
    if (!r->app) { fprintf(stderr, "could not create app\n"); return false; }
    r->startup_ms = (gb_wall() - created) * 1000;
    r->seconds = o->seconds;
    r->period = o->fps > 0 ? 1.0 / o->fps : 0;
    r->start_size = cui_app_size(r->app);
    return true;
}

cui_ctx *gb_begin(gb_run *r) {
    if (r->period > 0) {   /* a fixed rate, so every renderer does the same work in the same time */
        double now = gb_wall();
        if (r->next == 0 || now > r->next + r->period) r->next = now;
        gb_sleep_until(r->next);
        r->next += r->period;
    }
    double a = gb_wall();
    if (!cui_app_frame(r->app)) return NULL;
    r->call_ms = (gb_wall() - a) * 1000;
    if (r->timing && gb_wall() - r->wall0 > r->seconds) { r->cut = true; return NULL; }
    return cui_app_ui(r->app);
}

void gb_record(gb_run *r, double build_ms) {
    if (!r->timing) return;
    gb_add(&r->calls, r->call_ms);
    gb_add(&r->builds, build_ms);
}

void gb_start_timing(gb_run *r) {
    r->timing = true;
    r->wall0 = gb_wall();
    r->cpu0 = gb_cpu();
}

void gb_report_totals(gb_run *r, const gb_options *o) {
    double wall = gb_wall() - r->wall0, cpu = gb_cpu() - r->cpu0;
    gb_summary c = gb_summarize(&r->calls), b = gb_summarize(&r->builds);
    printf("\nrenderer asked for: %s%s, window from %.0fx%.0f points, startup %.0f ms\n", o->renderer, o->uncapped ? ", uncapped" : "",
           r->start_size.x, r->start_size.y, r->startup_ms);
    printf("%d frames in %.2f s (%.1f frames/s)%s\n", r->calls.n, wall, wall > 0 ? r->calls.n / wall : 0, r->cut ? ", cut short by --seconds" : "");
    printf("cui_app_frame ms: mean %.2f  p50 %.2f  p99 %.2f  max %.2f\n", c.mean, c.p50, c.p99, c.max);
    printf("build ms: mean %.3f\n", b.mean);
    printf("process CPU %.2f s = %.1f%% of one core; peak memory %.0f MB\n", cpu, wall > 0 ? cpu / wall * 100 : 0, gb_peak_mb());
    printf("not measured here: the GPU's load and the system compositor's (sample them from outside)\n");
}

void gb_close(gb_run *r) {
    if (r->app) cui_app_destroy(r->app);
    r->app = NULL;
    free(r->calls.v);
    free(r->builds.v);
}
