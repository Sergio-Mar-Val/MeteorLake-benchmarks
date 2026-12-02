#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double elapsed_sec(struct timespec start, struct timespec end) {
    return (double)(end.tv_sec - start.tv_sec) +
           (double)(end.tv_nsec - start.tv_nsec) * 1e-9;
}

int main(int argc, char **argv) {
    uint64_t iters = (argc > 1) ? strtoull(argv[1], NULL, 10) : 500000000ULL;
    const char *mode = (argc > 2) ? argv[2] : "throughput";

    volatile uint64_t sink = 0;
    struct timespec t0, t1;

    if (mode[0] == 'l') {
        /* Latency-bound: serial dependency chain (1 op/cycle max) */
        uint64_t x = 0x123456789ABCDEF0ULL;
        timespec_get(&t0, TIME_UTC);
        for (uint64_t i = 0; i < iters; i++) {
            x = x * 6364136223846793005ULL + 1442695040888963407ULL;
            x ^= x >> 17;
        }
        timespec_get(&t1, TIME_UTC);
        sink = x;
        double sec = elapsed_sec(t0, t1);
        double gops = (double)(iters * 3ULL) / (sec * 1e9);
        printf("RESULT,int_alu_latency,%.4f,Gops/s,%.6f,s,checksum=%llu\n",
               gops, sec, (unsigned long long)sink);
    } else {
        /* Throughput-bound: 8 independent accumulators to saturate ALU ports */
        uint64_t a0 = 1, a1 = 2, a2 = 3, a3 = 4;
        uint64_t a4 = 5, a5 = 6, a6 = 7, a7 = 8;
        uint64_t n = iters / 8ULL;
        timespec_get(&t0, TIME_UTC);
        for (uint64_t i = 0; i < n; i++) {
            a0 += i ^ 0x9E3779B97F4A7C15ULL;
            a1 += (i + 1) ^ 0xBF58476D1CE4E5B9ULL;
            a2 += (i + 2) ^ 0x94D049BB133111EBULL;
            a3 += (i + 3) ^ 0x517CC1B727220A95ULL;
            a4 += (i + 4) ^ 0x2545F4914F6CDD1DULL;
            a5 += (i + 5) ^ 0x85EBCA6B12345678ULL;
            a6 += (i + 6) ^ 0xC2B2AE3598765432ULL;
            a7 += (i + 7) ^ 0x27D4EB2F165667C5ULL;
        }
        timespec_get(&t1, TIME_UTC);
        sink = a0 ^ a1 ^ a2 ^ a3 ^ a4 ^ a5 ^ a6 ^ a7;
        double sec = elapsed_sec(t0, t1);
        double gops = (double)(n * 16ULL) / (sec * 1e9);
        printf("RESULT,int_alu_throughput,%.4f,Gops/s,%.6f,s,checksum=%llu\n",
               gops, sec, (unsigned long long)sink);
    }
    return 0;
}
