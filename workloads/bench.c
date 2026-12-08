/* Benchmark kernels for the WALP-BP study. usage: bench <kernel> <n>
 * Branch-intensive : sort rand corr bsearch phased
 * Regular/easy     : loops
 * Branch-light     : matmul stream                                    */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* xorshift32: full period 2^32-1 in every bit. (The old LCG's low bits repeat
 * every 512 values, so "random" branches were really a 512-long pattern that
 * long-history predictors could memorise.) */
static unsigned s = 2463534242u;
static inline unsigned rnd(void) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
/* Empty asm with side effects: stops gcc turning if/else into branch-free
 * cmov/setcc code, so the branches really exist in the binary. */
#define KEEP() __asm__ volatile("" ::: "memory")

static long k_sort(int n) {                 /* insertion sort: data-dependent */
    int *a = malloc(n * sizeof(int));
    for (int i = 0; i < n; i++) a[i] = rnd() % 100000;
    for (int i = 1; i < n; i++) { int v = a[i], j = i - 1;
        while (j >= 0 && a[j] > v) { a[j + 1] = a[j]; j--; } a[j + 1] = v; }
    long c = a[n / 2]; free(a); return c; }

static long k_rand(int n) {                 /* ~random, unpredictable */
    long c = 0;
    for (int i = 0; i < n; i++) { if (rnd() & 1) { c += i; KEEP(); } else { c -= 3; KEEP(); }
        if ((rnd() & 7) < 3) { c ^= i; KEEP(); } }
    return c; }

static long k_corr(int n) {                 /* later branches depend on earlier ones */
    long c = 0;
    for (int i = 0; i < n; i++) { int a = rnd() & 1, b = rnd() & 1;
        if (a) { c++; KEEP(); } if (b) { c += 2; KEEP(); }
        if (a && b) { c += 5; KEEP(); } if (a ^ b) { c -= 1; KEEP(); } }
    return c; }

static long k_bsearch(int n) {
    int *a = malloc(n * sizeof(int)); for (int i = 0; i < n; i++) a[i] = i * 3;
    long c = 0;
    for (int q = 0; q < n * 4; q++) { int t = rnd() % (n * 3), lo = 0, hi = n - 1;
        while (lo <= hi) { int m = (lo + hi) / 2;
            if (a[m] == t) { c++; break; } else if (a[m] < t) { lo = m + 1; KEEP(); } else { hi = m - 1; KEEP(); } } }
    free(a); return c; }

static long k_loops(int n) {                /* regular, branch-heavy but easy */
    long c = 0;
    for (int i = 0; i < n; i++) for (int j = 0; j < 16; j++) { if (j % 4 == 0) c += j; else c -= 1; }
    return c; }

static long k_phased(int n) {               /* alternating easy / hard phases (workload shifts) */
    long c = 0;
    for (int i = 0; i < n; i++) {
        if (((i / 2000) & 1) == 0) { if ((i % 8) < 5) { c += i; KEEP(); } else { c -= 1; KEEP(); } }   /* easy phase */
        else                        { if (rnd() & 1) { c += i; KEEP(); } else { c -= 1; KEEP(); } }    /* hard phase */
    }
    return c; }

static long k_matmul(int n) {               /* branch-light: dense compute */
    double *A = malloc(n * n * 8), *B = malloc(n * n * 8), *C = calloc(n * n, 8);
    for (int i = 0; i < n * n; i++) { A[i] = i % 7; B[i] = i % 5; }
    for (int i = 0; i < n; i++) for (int k = 0; k < n; k++) { double x = A[i * n + k];
        for (int j = 0; j < n; j++) C[i * n + j] += x * B[k * n + j]; }
    long c = (long)C[n + 1]; free(A); free(B); free(C); return c; }

static long k_stream(int n) {               /* branch-light: streaming */
    double *a = malloc(n * 8), *b = malloc(n * 8);
    for (int i = 0; i < n; i++) { a[i] = i; b[i] = 2 * i; }
    double s2 = 0;
    for (int r = 0; r < 8; r++) for (int i = 0; i < n; i++) s2 += a[i] * b[i] + 1.5;
    free(a); free(b); return (long)s2; }

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: bench <kernel> <n>\n"); return 1; }
    int n = atoi(argv[2]); long r = 0;
    if (!strcmp(argv[1], "sort")) r = k_sort(n);
    else if (!strcmp(argv[1], "rand")) r = k_rand(n);
    else if (!strcmp(argv[1], "corr")) r = k_corr(n);
    else if (!strcmp(argv[1], "bsearch")) r = k_bsearch(n);
    else if (!strcmp(argv[1], "loops")) r = k_loops(n);
    else if (!strcmp(argv[1], "phased")) r = k_phased(n);
    else if (!strcmp(argv[1], "matmul")) r = k_matmul(n);
    else if (!strcmp(argv[1], "stream")) r = k_stream(n);
    else { fprintf(stderr, "unknown kernel %s\n", argv[1]); return 1; }
    printf("%ld\n", r); return 0; }
