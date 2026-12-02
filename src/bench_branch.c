#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double elapsed_sec(struct timespec start, struct timespec end) {
    return (double)(end.tv_sec - start.tv_sec) +
           (double)(end.tv_nsec - start.tv_nsec) * 1e-9;
}

#if defined(__GNUC__) || defined(__clang__)
__attribute__((noinline))
#endif
static uint64_t taken_path(uint64_t acc, uint64_t i) {
    return acc + (i * 3ULL + 1ULL);
}

#if defined(__GNUC__) || defined(__clang__)
__attribute__((noinline))
#endif
static uint64_t not_taken_path(uint64_t acc, uint64_t i) {
    return acc ^ (i + 7ULL);
}

int main(int argc, char **argv) {
    uint64_t iters = (argc > 1) ? strtoull(argv[1], NULL, 10) : 100000000ULL;
    const char *mode = (argc > 2) ? argv[2] : "unpredictable";

    volatile uint64_t sink = 0;
    uint64_t acc = 0;
    struct timespec t0, t1;

    if (mode[0] == 'p') {
        /* Predictable alternating/periodic pattern */
        timespec_get(&t0, TIME_UTC);
        for (uint64_t i = 0; i < iters; i++) {
            if ((i & 3ULL) == 0) {
                acc = taken_path(acc, i);
            } else {
                acc = not_taken_path(acc, i);
            }
        }
        timespec_get(&t1, TIME_UTC);
    } else {
        /* Unpredictable PRNG-driven branch (noinline prevents cmov) */
        uint32_t rng = 0xACE1U;
        timespec_get(&t0, TIME_UTC);
        for (uint64_t i = 0; i < iters; i++) {
            rng ^= rng << 13;
            rng ^= rng >> 17;
            rng ^= rng << 5;
            if (rng & 1U) {
                acc = taken_path(acc, i);
            } else {
                acc = not_taken_path(acc, i);
            }
        }
        timespec_get(&t1, TIME_UTC);
    }

    sink = acc;
    double sec = elapsed_sec(t0, t1);
    double ns_per_branch = (sec * 1e9) / (double)iters;

    printf("RESULT,branch_%s,%.4f,ns/branch,%.6f,s,checksum=%llu\n",
           (mode[0] == 'p') ? "predictable" : "unpredictable",
           ns_per_branch, sec, (unsigned long long)sink);
    return 0;
}
