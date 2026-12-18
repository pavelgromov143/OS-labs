#ifndef IO_H
#define IO_H

#include <stddef.h>
#include <sys/types.h>

ssize_t io_read_line(int fd, char *buffer, size_t size);
int io_write_all(int fd, const char *data, size_t size);
int io_write_text(int fd, const char *text);
int io_write_format(int fd, const char *format, ...);

#endif
