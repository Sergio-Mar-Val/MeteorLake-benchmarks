#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double elapsed_sec(struct timespec start, struct timespec end) {
    return (double)(end.tv_sec - start.tv_sec) +
           (double)(end.tv_nsec - start.tv_nsec) * 1e-9;
}

int main(int argc, char **argv) {
    uint64_t iters = (argc > 1) ? strtoull(argv[1], NULL, 10) : 200000000ULL;
    size_t vec_len = (argc > 2) ? strtoull(argv[2], NULL, 10) : 1024;

    double *a = (double *)malloc(vec_len * sizeof(double));
    double *b = (double *)malloc(vec_len * sizeof(double));
    double *c = (double *)malloc(vec_len * sizeof(double));
    if (!a || !b || !c) {
        fprintf(stderr, "Allocation failed\n");
        return 1;
    }

    for (size_t i = 0; i < vec_len; i++) {
        a[i] = 1.0 + (double)(i % 17) * 0.01;
        b[i] = 1.000001;
        c[i] = 0.000001;
    }

    uint64_t outer = iters / (uint64_t)vec_len;
    if (outer == 0) outer = 1;

    volatile double sink = 0.0;
    struct timespec t0, t1;
    timespec_get(&t0, TIME_UTC);

    for (uint64_t r = 0; r < outer; r++) {
        for (size_t i = 0; i < vec_len; i++) {
            a[i] = a[i] * b[i] + c[i];
        }
    }

    timespec_get(&t1, TIME_UTC);

    double sum = 0.0;
    for (size_t i = 0; i < vec_len; i++) {
        sum += a[i];
    }
    sink = sum;

    double sec = elapsed_sec(t0, t1);
    double total_flops = (double)outer * (double)vec_len * 2.0;
    double gflops = total_flops / (sec * 1e9);

    printf("RESULT,fp_fma,%.4f,GFLOP/s,%.6f,s,checksum=%.6f\n",
           gflops, sec, sink);

    free(a);
    free(b);
    free(c);
    return 0;
}
