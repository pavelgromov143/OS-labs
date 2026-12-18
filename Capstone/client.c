#define _GNU_SOURCE
#include "io.h"

#include <arpa/inet.h>
#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <unistd.h>

#define PORT 5050
#define BUFFER_SIZE 512

static int connect_server(const char *ip) {
    struct sockaddr_in address;
    int socket_fd;

    socket_fd = (int)syscall(SYS_socket, AF_INET, SOCK_STREAM, 0);
    if (socket_fd < 0) return -1;

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);

    if (inet_pton(AF_INET, ip, &address.sin_addr) != 1) {
        syscall(SYS_close, socket_fd);
        return -1;
    }

    if (syscall(SYS_connect, socket_fd, &address, sizeof(address)) < 0) {
        syscall(SYS_close, socket_fd);
        return -1;
    }

    return socket_fd;
}

int main(int argc, char **argv) {
    const char *ip = (argc > 1) ? argv[1] : "127.0.0.1";
    struct pollfd descriptors[2];
    char login[32];
    char message[64];
    char buffer[BUFFER_SIZE];
    int socket_fd;

    io_write_text(STDOUT_FILENO, "Введите логин: ");
    if (io_read_line(STDIN_FILENO, login, sizeof(login)) <= 0) return 1;

    socket_fd = connect_server(ip);
    if (socket_fd < 0) {
        io_write_text(STDERR_FILENO, "Не удалось подключиться к серверу.\n");
        return 1;
    }

    snprintf(message, sizeof(message), "LOGIN %s\n", login);
    io_write_text(socket_fd, message);

    io_write_text(STDOUT_FILENO, "Подключено. Команды: HELP, CREATE, JOIN, INVITE, ACCEPT, BOARD, FIRE, LEAVE, QUIT.\n");

    descriptors[0].fd = STDIN_FILENO;
    descriptors[0].events = POLLIN;
    descriptors[1].fd = socket_fd;
    descriptors[1].events = POLLIN;

    while (1) {
        int result = (int)syscall(SYS_poll, descriptors, 2, -1);
        if (result < 0) {
            if (errno == EINTR) continue;
            break;
        }

        if (descriptors[1].revents & (POLLIN | POLLHUP | POLLERR)) {
            ssize_t count = syscall(SYS_read, socket_fd, buffer, sizeof(buffer));
            if (count <= 0) {
                io_write_text(STDOUT_FILENO, "\nСоединение с сервером закрыто.\n");
                break;
            }
            io_write_all(STDOUT_FILENO, buffer, (size_t)count);
        }

        if (descriptors[0].revents & POLLIN) {
            ssize_t count = syscall(SYS_read, STDIN_FILENO, buffer, sizeof(buffer));
            if (count <= 0) break;
            if (io_write_all(socket_fd, buffer, (size_t)count) < 0) break;
            if (count >= 4 && memcmp(buffer, "QUIT", 4) == 0) break;
        }
    }

    syscall(SYS_close, socket_fd);
    return 0;
}
