#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double elapsed_sec(struct timespec start, struct timespec end) {
    return (double)(end.tv_sec - start.tv_sec) +
           (double)(end.tv_nsec - start.tv_nsec) * 1e-9;
}

static uint32_t xorshift32(uint32_t *state) {
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

int main(int argc, char **argv) {
    size_t kb = (argc > 1) ? strtoull(argv[1], NULL, 10) : 64;
    const char *mode = (argc > 2) ? argv[2] : "latency";
    uint64_t accesses = (argc > 3) ? strtoull(argv[3], NULL, 10) : 50000000ULL;

    size_t bytes = kb * 1024ULL;

    if (mode[0] == 'b') {
        /* Sequential read/accumulate bandwidth */
        size_t n = bytes / sizeof(uint64_t);
        if (n == 0) n = 1;
        uint64_t *buf = (uint64_t *)malloc(n * sizeof(uint64_t));
        if (!buf) return 1;
        for (size_t i = 0; i < n; i++) buf[i] = i + 1;

        uint64_t reps = accesses / n;
        if (reps == 0) reps = 1;

        volatile uint64_t sink = 0;
        uint64_t sum = 0;
        struct timespec t0, t1;
        timespec_get(&t0, TIME_UTC);
        for (uint64_t r = 0; r < reps; r++) {
            for (size_t i = 0; i < n; i++) {
                sum += buf[i];
            }
        }
        timespec_get(&t1, TIME_UTC);
        sink = sum;

        double sec = elapsed_sec(t0, t1);
        double total_gb = ((double)reps * (double)n * (double)sizeof(uint64_t)) / 1e9;
        double gbps = total_gb / sec;
        printf("RESULT,mem_bw_%zuKB,%.4f,GB/s,%.6f,s,checksum=%llu\n",
               kb, gbps, sec, (unsigned long long)sink);
        free(buf);
    } else {
        /* Random pointer-chasing latency (64-byte stride to defeat prefetchers) */
        size_t stride = 64;
        size_t n = bytes / stride;
        if (n < 2) n = 2;

        size_t *perm = (size_t *)malloc(n * sizeof(size_t));
        uint64_t *buf = (uint64_t *)malloc(n * stride);
        if (!perm || !buf) return 1;

        for (size_t i = 0; i < n; i++) perm[i] = i;
        uint32_t rng = 0x12345678U;
        for (size_t i = n - 1; i > 0; i--) {
            size_t j = xorshift32(&rng) % (i + 1);
            size_t tmp = perm[i];
            perm[i] = perm[j];
            perm[j] = tmp;
        }

        size_t step = stride / sizeof(uint64_t);
        for (size_t i = 0; i < n - 1; i++) {
            buf[perm[i] * step] = (uint64_t)(perm[i + 1] * step);
        }
        buf[perm[n - 1] * step] = (uint64_t)(perm[0] * step);
        free(perm);

        volatile uint64_t sink = 0;
        uint64_t idx = 0;
        struct timespec t0, t1;
        timespec_get(&t0, TIME_UTC);
        for (uint64_t i = 0; i < accesses; i++) {
            idx = buf[idx];
        }
        timespec_get(&t1, TIME_UTC);
        sink = idx;

        double sec = elapsed_sec(t0, t1);
        double ns = (sec * 1e9) / (double)accesses;
        printf("RESULT,mem_lat_%zuKB,%.4f,ns/access,%.6f,s,checksum=%llu\n",
               kb, ns, sec, (unsigned long long)sink);
        free(buf);
    }
    return 0;
}
