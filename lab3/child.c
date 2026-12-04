#include <stdbool.h>
#include <unistd.h>
#include <fcntl.h>
#include <ctype.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <semaphore.h>

static const size_t MAX_LEN = 4096;

void error(const char *msg) {
    write(STDERR_FILENO, msg, strlen(msg));
    exit(EXIT_FAILURE);
}

ssize_t read_line(int fd, char **line, size_t *cap) {
    if (*line == NULL) {
        *cap = MAX_LEN;
        *line = malloc(*cap);
        if (*line == NULL)
            return -1;
    }

    size_t len = 0;

    while (true) {
        char c;
        ssize_t n = read(fd, &c, 1);

        if (n == -1)
            return -1;

        if (n == 0) {
            if (len == 0)
                return 0;
            break;
        }

        if (c == '\n')
            break;

        (*line)[len++] = c;
    }

    (*line)[len] = '\0';
    return (ssize_t)len;
}

int main(int argc, char **argv) {
    if (argc < 4)
        error("error: usage: child <filename> <shm_name> <sem_name>\n");

    const char *filename = argv[1];
    const char *shm_name = argv[2];
    const char *sem_name = argv[3];

    int file = open(filename, O_RDONLY);
    if (file == -1)
        error("error: failed to open file\n");

    if (dup2(file, STDIN_FILENO) == -1)
        error("error: failed dup2 stdin\n");

    close(file);

    int shm_fd = shm_open(shm_name, O_RDWR, 0600);
    if (shm_fd == -1)
        error("error: shm_open failed\n");

    float *shm = (float *)mmap(
        NULL,
        sizeof(float),
        PROT_READ | PROT_WRITE,
        MAP_SHARED,
        shm_fd,
        0
    );

    if (shm == MAP_FAILED)
        error("error: mmap failed\n");

    sem_t *sem = sem_open(sem_name, 0);
    if (sem == SEM_FAILED)
        error("error: sem_open failed\n");

    char *line = NULL;
    size_t cap = 0;
    float sum = 0.0;

    while (true) {
        ssize_t len = read_line(STDIN_FILENO, &line, &cap);

        if (len == -1)
            error("error: read failed\n");

        if (len == 0)
            break;

        char *ptr = line;

        while (*ptr) {
            while (*ptr && isspace((unsigned char)*ptr))
                ptr++;

            if (!*ptr)
                break;

            char *end;
            float val = strtof(ptr, &end);

            if (ptr == end)
                break;

            sum += val;
            ptr = end;
        }
    }

    *shm = sum;

    if (sem_post(sem) == -1)
        error("error: sem_post failed\n");

    sem_close(sem);
    munmap(shm, sizeof(float));
    close(shm_fd);
    free(line);
    return 0;
}