#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

static const int TEXT_SIZE = 1 << 20;
struct timespec start, end;

typedef struct {
    int K;
    int p1_base;
    int p2_base;
    size_t beg;
    size_t end;
    size_t cnt;
    unsigned int seed;
    pthread_mutex_t *print_mutex;
} ThreadArgs;

static void *work(void *_args)
{
    ThreadArgs *args = (ThreadArgs*)_args;
    size_t cnt = 0;

    for (size_t i = args->beg; i < args->end; ++i) {
        int p1_score = args->p1_base;
        int p2_score = args->p2_base;

        for (int r = 0; r < args->K; ++r) {
            p1_score += (rand_r(&args->seed) % 6 + 1) + (rand_r(&args->seed) % 6 + 1);
            p2_score += (rand_r(&args->seed) % 6 + 1) + (rand_r(&args->seed) % 6 + 1);
        }

        if (p1_score > p2_score) {
            ++cnt;
        }
    }

    args->cnt = cnt;
    return NULL;
}

double get_working_time(struct timespec *start, struct timespec *end) {
    long seconds = end->tv_sec - start->tv_sec;
    long nanoseconds = end->tv_nsec - start->tv_nsec;
    double res = seconds + nanoseconds * 1e-9;
    return res;
}

int main(int argc, char *argv[])
{
    size_t n_threads = sysconf(_SC_NPROCESSORS_ONLN);
    int opt;

    while ((opt = getopt(argc, argv, "t:")) != -1) {
        switch (opt) {
        case 't': {
            char *endptr = NULL;
            long parsed = strtol(optarg, &endptr, 10);
            if (*optarg == '\0' || *endptr != '\0' || parsed <= 0) {
                fprintf(stderr, "Invalid thread count: '%s'\n", optarg);
                return EXIT_FAILURE;
            }
            n_threads = (size_t)parsed;
            break;
        }
        default:
            return EXIT_FAILURE;
        }
    }

    if (optind != argc - 1) {
        perror("Error args");
        return EXIT_FAILURE;
    }

    FILE *f = fopen(argv[optind], "r");
    if (!f) {
        perror("Error on opening file");
        return EXIT_FAILURE;
    }

    char buf_k[TEXT_SIZE];
    char buf_p1[TEXT_SIZE];
    char buf_p2[TEXT_SIZE];
    char buf_m[TEXT_SIZE];

    if (!fgets(buf_k, sizeof(buf_k), f)) {
        perror("fgets K");
        fclose(f);
        return EXIT_FAILURE;
    }
    if (!fgets(buf_p1, sizeof(buf_p1), f)) {
        perror("fgets p1");
        fclose(f);
        return EXIT_FAILURE;
    }
    if (!fgets(buf_p2, sizeof(buf_p2), f)) {
        perror("fgets p2");
        fclose(f);
        return EXIT_FAILURE;
    }
    if (!fgets(buf_m, sizeof(buf_m), f)) {
        perror("fgets M");
        fclose(f);
        return EXIT_FAILURE;
    }

    int K       = atoi(buf_k);
    int p1_base = atoi(buf_p1);
    int p2_base = atoi(buf_p2);
    int M       = atoi(buf_m);

    size_t positions = M;

    if (n_threads > positions) {
        n_threads = positions;
    }

    clock_gettime(CLOCK_MONOTONIC, &start);

    pthread_t *threads = malloc(n_threads * sizeof(pthread_t));
    ThreadArgs *thread_args = malloc(n_threads * sizeof(ThreadArgs));
    pthread_mutex_t print_mutex = PTHREAD_MUTEX_INITIALIZER;

    size_t div = positions / n_threads;
    size_t mod  = positions % n_threads;
    size_t cur_pos  = 0;

    for (size_t i = 0; i < n_threads; ++i) {
        size_t shift = div + (i < mod ? 1 : 0);
        thread_args[i] = (ThreadArgs){
            .K = K,
            .p1_base = p1_base,
            .p2_base = p2_base,
            .beg = cur_pos,
            .end = cur_pos + shift,
            .cnt = 0,
            .seed = time(NULL) ^ (i * 1000),
            .print_mutex = &print_mutex,
        };
        cur_pos += shift;
        pthread_create(&threads[i], NULL, work, &thread_args[i]);
    }

    size_t total_found = 0;
    for (size_t i = 0; i < n_threads; ++i) {
        pthread_join(threads[i], NULL);
        total_found += thread_args[i].cnt;
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    double res = get_working_time(&start, &end);

    printf("Result: %zu (threads: %zu)\n", total_found, n_threads);
    printf("Working time: %.6f sec\n", res);

    free(threads);
    free(thread_args);
    fclose(f);
    return EXIT_SUCCESS;
}