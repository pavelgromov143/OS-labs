#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static const int TEXT_SIZE = 1 << 20;
struct timespec start, end;

double get_working_time(struct timespec *start, struct timespec *end) {
    long seconds = end->tv_sec - start->tv_sec;
    long nanoseconds = end->tv_nsec - start->tv_nsec;
    double res = seconds + nanoseconds * 1e-9;
    return res;
}

static size_t play_dice(int K, int p1_base, int p2_base, int M) {
    size_t cnt = 0;
    unsigned int seed = 12345;

    for (int i = 0; i < M; ++i) {
        int p1_score = p1_base;
        int p2_score = p2_base;

        for (int r = 0; r < K; ++r) {
            p1_score += (rand_r(&seed) % 6 + 1) + (rand_r(&seed) % 6 + 1);
            p2_score += (rand_r(&seed) % 6 + 1) + (rand_r(&seed) % 6 + 1);
        }

        if (p1_score > p2_score) {
            ++cnt;
        }
    }

    return cnt;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Incorrect agrs");
        return EXIT_FAILURE;
    }

    FILE *f = fopen(argv[1], "r");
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

    clock_gettime(CLOCK_MONOTONIC, &start);
    size_t total = play_dice(K, p1_base, p2_base, M);
    clock_gettime(CLOCK_MONOTONIC, &end);

    double res = get_working_time(&start, &end);

    printf("Result: %zu\n", total);
    printf("Working time: %.6f sec\n", res);

    fclose(f);
    return EXIT_SUCCESS;
}