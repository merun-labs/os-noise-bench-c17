/*
 * os_noise_bench.c — Reproducible ISO C17 Benchmark for ZND-03 (v1.2.0)
 * "Statistical Reproducibility Under OS Scheduler Noise: Quantifying
 *  Core Affinity, Tail Latencies (p50/p95/p99 vs. IQR), and
 *  Parametric Breakdown in C17 Kernels"
 *
 * Author: R. Morbeck (Merun Labs, Brasilia, DF, Brazil)
 * ORCID:  0009-0009-8291-4263
 * License: MIT
 */

#ifndef _GNU_SOURCE
  #define _GNU_SOURCE
#endif
#define _CRT_SECURE_NO_WARNINGS
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifdef _WIN32
  #define WIN32_LEAN_AND_MEAN
  #include <windows.h>
  #include <intrin.h>
#else
  #include <time.h>
  #include <unistd.h>
  #include <pthread.h>
  #include <sched.h>
#endif

#if defined(_MSC_VER)
  #define NOINLINE __declspec(noinline)
#else
  #define NOINLINE __attribute__((noinline))
#endif

static volatile uint64_t g_sink = 0;

/* Portable monotonic timer in nanoseconds */
#ifdef _WIN32
static double g_qpc_ns_per_tick = 0.0;
static void timer_init(void) {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpc_ns_per_tick = 1e9 / (double)f.QuadPart;
}
static inline double now_ns(void) {
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * g_qpc_ns_per_tick;
}
static int pin_current_thread(int core_id) {
    DWORD_PTR mask = ((DWORD_PTR)1u) << (unsigned)core_id;
    return SetThreadAffinityMask(GetCurrentThread(), mask) != 0 ? 1 : 0;
}
static int unpin_current_thread(void) {
    DWORD_PTR proc_mask = 0, sys_mask = 0;
    if (!GetProcessAffinityMask(GetCurrentProcess(), &proc_mask, &sys_mask)) return 0;
    return SetThreadAffinityMask(GetCurrentThread(), proc_mask) != 0 ? 1 : 0;
}
#else
static void timer_init(void) {}
static inline double now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e9 + (double)ts.tv_nsec;
}
static int pin_current_thread(int core_id) {
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(core_id, &set);
    return pthread_setaffinity_np(pthread_self(), sizeof(set), &set) == 0 ? 1 : 0;
}
static int unpin_current_thread(void) {
    cpu_set_t set;
    CPU_ZERO(&set);
    long ncpu = sysconf(_SC_NPROCESSORS_ONLN);
    if (ncpu < 1 || ncpu > CPU_SETSIZE) ncpu = 64;
    for (int i = 0; i < (int)ncpu; ++i) CPU_SET(i, &set);
    return pthread_setaffinity_np(pthread_self(), sizeof(set), &set) == 0 ? 1 : 0;
}
#endif

/* Controlled background contention worker (portable) */
static volatile int g_bg_stop = 0;
#ifdef _WIN32
static DWORD WINAPI bg_worker(LPVOID arg) {
    uint64_t x = 0x9e3779b97f4a7c15ULL ^ (uintptr_t)arg;
    while (!g_bg_stop) {
        for (int i = 0; i < 4096; ++i) {
            x ^= x >> 12;
            x ^= x << 25;
            x ^= x >> 27;
            x *= 0x2545F4914F6CDD1DULL;
        }
    }
    g_sink ^= x;
    return 0;
}
#else
static void *bg_worker(void *arg) {
    /* CRITICAL (v1.2): explicitly unpin worker so Linux pthread_create does NOT inherit
     * the caller's single-core affinity mask (matching Windows CreateThread semantics). */
    unpin_current_thread();
    uint64_t x = 0x9e3779b97f4a7c15ULL ^ (uintptr_t)arg;
    while (!g_bg_stop) {
        for (int i = 0; i < 4096; ++i) {
            x ^= x >> 12;
            x ^= x << 25;
            x ^= x >> 27;
            x *= 0x2545F4914F6CDD1DULL;
        }
    }
    g_sink ^= x;
    return NULL;
}
#endif

/* Deterministic integer workload: 32 KiB working set (fits in L1D), bit-exact */
#define BUF_WORDS 4096u
static uint64_t g_buf[BUF_WORDS];

static void init_buf(void) {
    uint64_t s = 0x243f6a8885a308d3ULL;
    for (size_t i = 0; i < BUF_WORDS; ++i) {
        s ^= s >> 12;
        s ^= s << 25;
        s ^= s >> 27;
        g_buf[i] = s * 0x2545F4914F6CDD1DULL;
    }
}

NOINLINE static uint64_t kernel_mix_l1d(const uint64_t *p, size_t n, uint64_t seed) {
    uint64_t h = 0xcbf29ce484222325ULL ^ seed;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 0x100000001b3ULL;
        h ^= (h >> 33);
    }
    return h;
}

/* Identical clone for null-hypothesis A vs B comparison (true ratio == 1.000) */
NOINLINE static uint64_t kernel_mix_l1d_clone(const uint64_t *p, size_t n, uint64_t seed) {
    uint64_t h = 0xcbf29ce484222325ULL ^ seed;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 0x100000001b3ULL;
        h ^= (h >> 33);
    }
    return h;
}

static int cmp_double(const void *a, const void *b) {
    double da = *(const double *)a;
    double db = *(const double *)b;
    return (da > db) - (da < db);
}

typedef struct {
    double mean;
    double sd;
    double cv_pct;
    double p50;
    double q1;
    double q3;
    double iqr;
    double riqr_pct;
    double p95;
    double p99;
    double vmax;
    double p99_over_p50;
} stats_t;

static double pct_sorted(const double *s, size_t n, double p) {
    double idx = p * (double)(n - 1);
    size_t lo = (size_t)idx;
    size_t hi = (lo + 1 < n) ? lo + 1 : lo;
    double frac = idx - (double)lo;
    return s[lo] * (1.0 - frac) + s[hi] * frac;
}

static stats_t compute_stats(const double *raw, size_t n) {
    stats_t st;
    double *tmp = (double *)malloc(n * sizeof(double));
    memcpy(tmp, raw, n * sizeof(double));
    qsort(tmp, n, sizeof(double), cmp_double);

    double sum = 0.0;
    for (size_t i = 0; i < n; ++i) sum += raw[i];
    st.mean = sum / (double)n;

    double vsum = 0.0;
    for (size_t i = 0; i < n; ++i) {
        double d = raw[i] - st.mean;
        vsum += d * d;
    }
    st.sd = sqrt(vsum / (double)(n > 1 ? n - 1 : 1));
    st.cv_pct = (st.mean > 0.0) ? (100.0 * st.sd / st.mean) : 0.0;

    st.q1 = pct_sorted(tmp, n, 0.25);
    st.p50 = pct_sorted(tmp, n, 0.50);
    st.q3 = pct_sorted(tmp, n, 0.75);
    st.iqr = st.q3 - st.q1;
    st.riqr_pct = (st.p50 > 0.0) ? (100.0 * st.iqr / st.p50) : 0.0;
    st.p95 = pct_sorted(tmp, n, 0.95);
    st.p99 = pct_sorted(tmp, n, 0.99);
    st.vmax = tmp[n - 1];
    st.p99_over_p50 = (st.p50 > 0.0) ? (st.p99 / st.p50) : 0.0;

    free(tmp);
    return st;
}

static void run_series(const char *label, size_t samples, int iters_per_sample, int warmup_rounds) {
    double *vals = (double *)malloc(samples * sizeof(double));
    uint64_t acc = 0;
    for (int w = 0; w < warmup_rounds; ++w) {
        for (int k = 0; k < iters_per_sample; ++k) {
            acc ^= kernel_mix_l1d(g_buf, BUF_WORDS, (uint64_t)k);
        }
    }
    for (size_t i = 0; i < samples; ++i) {
        double t0 = now_ns();
        for (int k = 0; k < iters_per_sample; ++k) {
            acc ^= kernel_mix_l1d(g_buf, BUF_WORDS, (uint64_t)(k + (int)i));
        }
        double t1 = now_ns();
        vals[i] = (t1 - t0) / (double)iters_per_sample;
    }
    g_sink ^= acc;
    stats_t st = compute_stats(vals, samples);
    printf("SERIES %-22s | mean=%7.1f sd=%6.1f CV=%5.2f%% | p50=%7.1f rIQR=%5.2f%% | p95=%7.1f p99=%7.1f max=%8.1f p99/p50=%.2fx\n",
           label, st.mean, st.sd, st.cv_pct, st.p50, st.riqr_pct, st.p95, st.p99, st.vmax, st.p99_over_p50);
    free(vals);
}

/* Experiment 4: Sequential A->B vs Palindromic ABBA under controlled load burst */
static void run_null_drift_experiment(int n_trials) {
    int seq_mean_fp = 0, abba_raw_fp = 0, abba_gated_fp = 0, abba_noisy = 0;
    double seq_max_err = 0.0, abba_max_err = 0.0;
    double seq_errs[64], abba_errs[64];
    if (n_trials > 64) n_trials = 64;

    const int rounds = 15;
    const int iters = 160; /* >= ~0.7-1.0 ms per block to stay far above QPC 100 ns tick */

    for (int tr = 0; tr < n_trials; ++tr) {
        double a_seq[15], b_seq[15];
        double a_abba[15], b_abba[15];
        double paired_ratios[15];
        uint64_t acc = 0;

        /* Start 4 background workers mid-way during 1/3 of trials (phase B in Seq; second half in ABBA) */
        g_bg_stop = 0;
        for (int r = 0; r < rounds; ++r) {
            double t0 = now_ns();
            for (int k = 0; k < iters; ++k) acc ^= kernel_mix_l1d(g_buf, BUF_WORDS, (uint64_t)k);
            a_seq[r] = (now_ns() - t0) / (double)iters;
        }
        /* Brief contention burst on second half */
#ifdef _WIN32
        HANDLE th[4];
        int nth = (tr % 3 == 0) ? 4 : 0; /* 1/3 of CI runs experience external background burst */
        for (int t = 0; t < nth; ++t) th[t] = CreateThread(NULL, 0, bg_worker, (LPVOID)(uintptr_t)t, 0, NULL);
#else
        pthread_t th[4];
        int nth = (tr % 3 == 0) ? 4 : 0;
        for (int t = 0; t < nth; ++t) pthread_create(&th[t], NULL, bg_worker, (void *)(uintptr_t)t);
#endif
        for (int r = 0; r < rounds; ++r) {
            double t0 = now_ns();
            for (int k = 0; k < iters; ++k) acc ^= kernel_mix_l1d_clone(g_buf, BUF_WORDS, (uint64_t)k);
            b_seq[r] = (now_ns() - t0) / (double)iters;
        }
        g_bg_stop = 1;
#ifdef _WIN32
        for (int t = 0; t < nth; ++t) { WaitForSingleObject(th[t], INFINITE); CloseHandle(th[t]); }
#else
        for (int t = 0; t < nth; ++t) pthread_join(th[t], NULL);
#endif

        /* Now same burst rate during ABBA */
        g_bg_stop = 0;
        int abba_started = 0;
        for (int r = 0; r < rounds; ++r) {
            if (nth > 0 && r == rounds / 2 && !abba_started) {
                abba_started = 1;
#ifdef _WIN32
                for (int t = 0; t < nth; ++t) th[t] = CreateThread(NULL, 0, bg_worker, (LPVOID)(uintptr_t)(t + 10), 0, NULL);
#else
                for (int t = 0; t < nth; ++t) pthread_create(&th[t], NULL, bg_worker, (void *)(uintptr_t)(t + 10));
#endif
            }
            double t0, ta1, tb1, tb2, ta2;
            t0 = now_ns(); for (int k = 0; k < iters; ++k) acc ^= kernel_mix_l1d(g_buf, BUF_WORDS, (uint64_t)k); ta1 = (now_ns() - t0) / (double)iters;
            t0 = now_ns(); for (int k = 0; k < iters; ++k) acc ^= kernel_mix_l1d_clone(g_buf, BUF_WORDS, (uint64_t)k); tb1 = (now_ns() - t0) / (double)iters;
            t0 = now_ns(); for (int k = 0; k < iters; ++k) acc ^= kernel_mix_l1d_clone(g_buf, BUF_WORDS, (uint64_t)k); tb2 = (now_ns() - t0) / (double)iters;
            t0 = now_ns(); for (int k = 0; k < iters; ++k) acc ^= kernel_mix_l1d(g_buf, BUF_WORDS, (uint64_t)k); ta2 = (now_ns() - t0) / (double)iters;
            a_abba[r] = 0.5 * (ta1 + ta2);
            b_abba[r] = 0.5 * (tb1 + tb2);
            paired_ratios[r] = a_abba[r] / b_abba[r];
        }
        if (abba_started) {
            g_bg_stop = 1;
#ifdef _WIN32
            for (int t = 0; t < nth; ++t) { WaitForSingleObject(th[t], INFINITE); CloseHandle(th[t]); }
#else
            for (int t = 0; t < nth; ++t) pthread_join(th[t], NULL);
#endif
        }
        g_sink ^= acc;

        stats_t sa = compute_stats(a_seq, rounds);
        stats_t sb = compute_stats(b_seq, rounds);
        double seq_ratio = sa.mean / sb.mean;
        double seq_err = fabs(seq_ratio - 1.0) * 100.0;
        seq_errs[tr] = seq_err;
        if (seq_err > seq_max_err) seq_max_err = seq_err;
        if (seq_err > 3.0) seq_mean_fp++;

        stats_t sp = compute_stats(paired_ratios, rounds);
        double abba_err = fabs(sp.p50 - 1.0) * 100.0;
        abba_errs[tr] = abba_err;
        if (abba_err > abba_max_err) abba_max_err = abba_err;
        if (abba_err > 3.0) abba_raw_fp++;
        if (sp.riqr_pct > 5.0) abba_noisy++;
        /* Fail-closed: only report regression if rIQR <= 5% AND |ratio - 1| > 3% */
        if (sp.riqr_pct <= 5.0 && abba_err > 3.0) abba_gated_fp++;
    }

    stats_t se = compute_stats(seq_errs, (size_t)n_trials);
    stats_t ae = compute_stats(abba_errs, (size_t)n_trials);
    printf("NULL_DRIFT trials=%d | SEQ_MEAN: med_err=%.2f%% p95_err=%.2f%% max_err=%.2f%% FP(>3%%)=%d/%d (%.1f%%)\n",
           n_trials, se.p50, se.p95, seq_max_err, seq_mean_fp, n_trials, 100.0 * seq_mean_fp / n_trials);
    printf("NULL_DRIFT trials=%d | ABBA_IQR: med_err=%.2f%% p95_err=%.2f%% max_err=%.2f%% RAW_FP(>3%%)=%d/%d GATED_FP=%d/%d NOISY=%d/%d (%.1f%%)\n",
           n_trials, ae.p50, ae.p95, abba_max_err, abba_raw_fp, n_trials, abba_gated_fp, n_trials, abba_noisy, n_trials, 100.0 * abba_gated_fp / n_trials);
}

int main(void) {
    timer_init();
    init_buf();

    uint64_t h1 = kernel_mix_l1d(g_buf, BUF_WORDS, 42);
    uint64_t h2 = kernel_mix_l1d_clone(g_buf, BUF_WORDS, 42);
    if (h1 != h2) {
        fprintf(stderr, "PARITY FAIL: %llx != %llx\n", (unsigned long long)h1, (unsigned long long)h2);
        return 1;
    }
    printf("PARITY_OK hash=0x%016llx buf_bytes=%u\n", (unsigned long long)h1, (unsigned)(BUF_WORDS * sizeof(uint64_t)));

    /* Experiment 1: Timer call-pair overhead & minimum non-zero delta */
    const size_t N_TMR = 10000;
    double *td = (double *)malloc(N_TMR * sizeof(double));
    double min_nz = 1e9;
    for (size_t i = 0; i < N_TMR; ++i) {
        double a = now_ns();
        double b = now_ns();
        double d = b - a;
        td[i] = d;
        if (d > 0.0 && d < min_nz) min_nz = d;
    }
    stats_t st_tmr = compute_stats(td, N_TMR);
    printf("TIMER_PROBE samples=%u | p50=%.1f ns p95=%.1f ns p99=%.1f ns min_nonzero=%.1f ns\n",
           (unsigned)N_TMR, st_tmr.p50, st_tmr.p95, st_tmr.p99, min_nz);
    free(td);

    /* Experiment 2: Cold first-call vs Warmed steady-state */
    double cold_times[30];
    uint64_t acc = 0;
    for (int i = 0; i < 30; ++i) {
        double t0 = now_ns();
        acc ^= kernel_mix_l1d(g_buf, BUF_WORDS, (uint64_t)i);
        cold_times[i] = now_ns() - t0;
    }
    g_sink ^= acc;
    stats_t st_warm = compute_stats(cold_times + 5, 25);
    printf("WARMUP_BIAS first_call=%.1f ns | steady_p50=%.1f ns | cold_inflation=%.2fx\n",
           cold_times[0], st_warm.p50, cold_times[0] / st_warm.p50);

    /* Experiment 3: Scheduler noise across 6 regimes (400 samples each, 200 iters/sample -> >=1 ms blocks) */
    unpin_current_thread();
    run_series("UNPINNED_IDLE", 400, 200, 10);

    pin_current_thread(0);
    run_series("PINNED_CORE0_IDLE", 400, 200, 10);

    pin_current_thread(2);
    run_series("PINNED_CORE2_IDLE", 400, 200, 10);

    /* Controlled OS contention: unpin BEFORE spawning 8 busy threads across host cores */
    unpin_current_thread();
    g_bg_stop = 0;
#ifdef _WIN32
    HANDLE workers[8];
    for (int t = 0; t < 8; ++t) workers[t] = CreateThread(NULL, 0, bg_worker, (LPVOID)(uintptr_t)t, 0, NULL);
#else
    pthread_t workers[8];
    for (int t = 0; t < 8; ++t) pthread_create(&workers[t], NULL, bg_worker, (void *)(uintptr_t)t);
#endif
    unpin_current_thread();
    run_series("UNPINNED_8T_LOAD", 400, 200, 10);

    pin_current_thread(0);
    run_series("PINNED_CORE0_8T_LOAD", 400, 200, 10);

    pin_current_thread(2);
    run_series("PINNED_CORE2_8T_LOAD", 400, 200, 10);

    g_bg_stop = 1;
#ifdef _WIN32
    for (int t = 0; t < 8; ++t) { WaitForSingleObject(workers[t], INFINITE); CloseHandle(workers[t]); }
#else
    for (int t = 0; t < 8; ++t) pthread_join(workers[t], NULL);
#endif

    /* Experiment 4: Sequential A->B vs ABBA under sporadic burst interference */
    pin_current_thread(2);
    run_null_drift_experiment(30);

    printf("SINK=0x%016llx\n", (unsigned long long)g_sink);
    return 0;
}
