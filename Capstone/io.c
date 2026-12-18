#define _POSIX_C_SOURCE 200809L
#include "io.h"

#include <stdarg.h>
#include <stdio.h>
#include <unistd.h>

ssize_t io_read_line(int fd, char *buffer, size_t size) {
    size_t length = 0;
    char ch;
    ssize_t result;

    if (size == 0) {
        return -1;
    }

    while ((result = read(fd, &ch, 1)) == 1 && ch != '\n') {
        if (ch != '\r' && length + 1 < size) {
            buffer[length++] = ch;
        }
    }

    buffer[length] = '\0';

    if (result == 1 || length > 0) {
        return (ssize_t)length;
    }
    return result;
}

int io_write_all(int fd, const char *data, size_t size) {
    size_t sent = 0;

    while (sent < size) {
        ssize_t result = write(fd, data + sent, size - sent);
        if (result <= 0) {
            return -1;
        }
        sent += (size_t)result;
    }
    return 0;
}

int io_write_text(int fd, const char *text) {
    size_t length = 0;

    while (text[length]) {
        ++length;
    }
    return io_write_all(fd, text, length);
}

int io_write_format(int fd, const char *format, ...) {
    char buffer[1024];
    va_list args;
    int length;

    va_start(args, format);
    length = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    if (length < 0 || (size_t)length >= sizeof(buffer)) {
        return -1;
    }
    return io_write_all(fd, buffer, (size_t)length);
}