#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <semaphore.h>

static char CHILD_NAME[] = "child";
static char CHILD_PATH[] = "./child";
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

int main() {
    char *filename = NULL;
    size_t cap = 0;
    const char prompt[] = "Enter filename: ";
    write(STDOUT_FILENO, prompt, sizeof(prompt) - 1);

    if (read_line(STDIN_FILENO, &filename, &cap) <= 0)
        error("error: no filename\n");

    pid_t pid = getpid();
    char shm_name[32];
    char sem_name[32];
    snprintf(shm_name, sizeof(shm_name), "/shm_%d", pid);
    snprintf(sem_name, sizeof(sem_name), "/sem_%d", pid);

    int shm_fd = shm_open(shm_name, O_CREAT | O_RDWR, 0600);
    if (shm_fd == -1)
        error("error: shm_open failed\n");

    if (ftruncate(shm_fd, sizeof(float)) == -1)
        error("error: ftruncate failed\n");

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

    sem_t *sem = sem_open(sem_name, O_CREAT, 0600, 0);
    if (sem == SEM_FAILED)
        error("error: sem_open failed\n");

    const pid_t child = fork();
    if (child == -1)
        error("error: failed to spawn new process\n");

    if (child == 0) {
        char *const args[] = {CHILD_NAME, filename, shm_name, sem_name, NULL};
        int32_t status = execv(CHILD_PATH, args);
        if (status == -1)
            error("error: failed to exec into new executable image\n");
    }

    if (sem_wait(sem) == -1)
        error("error: sem_wait failed\n");

    char buf[64];
    int len = snprintf(buf, sizeof(buf), "Sum: %f\n", *shm);

    if (write(STDOUT_FILENO, buf, len) == -1)
        error("error: failed to write to stdout\n");

    sem_close(sem);
    sem_unlink(sem_name);
    munmap(shm, sizeof(float));
    close(shm_fd);
    shm_unlink(shm_name);

    wait(NULL);
    free(filename);
    return 0;
}