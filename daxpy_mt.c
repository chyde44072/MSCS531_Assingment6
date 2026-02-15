#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

typedef struct {
    double *x, *y;
    double a;
    long start, end;
} thread_arg_t;

void *daxpy_worker(void *arg) {
    thread_arg_t *t = (thread_arg_t*)arg;
    for (long i = t->start; i < t->end; ++i) {
        t->y[i] = t->a * t->x[i] + t->y[i];
    }
    return NULL;
}

int main(int argc, char **argv) {
    if (argc < 4) {
        printf("Usage: %s <N> <threads> <seed>\n", argv[0]);
        return 1;
    }
    long N = atol(argv[1]);
    int nthreads = atoi(argv[2]);
    int seed = atoi(argv[3]);

    double *x = aligned_alloc(64, N * sizeof(double));
    double *y = aligned_alloc(64, N * sizeof(double));
    double a = 2.5;

    srand(seed);
    for (long i = 0; i < N; ++i) {
        x[i] = (double)(rand()) / RAND_MAX;
        y[i] = (double)(rand()) / RAND_MAX;
    }

    pthread_t *threads = malloc(sizeof(pthread_t) * nthreads);
    thread_arg_t *args = malloc(sizeof(thread_arg_t) * nthreads);

    long chunk = N / nthreads;
    for (int t = 0; t < nthreads; ++t) {
        args[t].x = x;
        args[t].y = y;
        args[t].a = a;
        args[t].start = t * chunk;
        args[t].end = (t == nthreads-1) ? N : (t+1)*chunk;
        pthread_create(&threads[t], NULL, daxpy_worker, &args[t]);
    }

    for (int t = 0; t < nthreads; ++t) pthread_join(threads[t], NULL);

    // Simple checksum to prevent optimizing away
    double sum = 0.0;
    for (long i = 0; i < N; ++i) sum += y[i];
    printf("Checksum: %.6f\n", sum);

    free(x); free(y); free(threads); free(args);
    return 0;
}
