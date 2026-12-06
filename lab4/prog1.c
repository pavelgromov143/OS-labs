#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include "library.h"

const size_t BUFSIZE = 256;

int read_line(char *buf, int max_len) {
    int i = 0;
    char c;
    
    while (i < max_len - 1) {
        ssize_t n = read(STDIN_FILENO, &c, 1);
        if (n < 1 || c == '\n') break;
        buf[i] = c;
        i++;
    }
    
    buf[i] = '\0';
    return i;
}

void write_str(const char *s) {
    write(STDOUT_FILENO, s, strlen(s));
}

void write_int(int n) {
    if (n == 0) {
        write(STDOUT_FILENO, "0", 1);
        return;
    }
    
    if (n < 0) {
        write(STDOUT_FILENO, "-", 1);
        n = -n;
    }
    
    char buf[12];
    int i = 0;
    
    while (n > 0) {
        buf[i] = '0' + (n % 10);
        i++;
        n /= 10;
    }
    
    while (i > 0) {
        i--;
        write(STDOUT_FILENO, &buf[i], 1);
    }
}

void write_float(float f) {
    if (f < 0) {
        write(STDOUT_FILENO, "-", 1);
        f = -f;
    }
    
    int ip = (int)f;
    write_int(ip);
    write(STDOUT_FILENO, ".", 1);
    
    float frac = f - (float)ip;
    
    int i = 0;
    while (i < 6) {
        frac *= 10.0f;
        int d = (int)frac;
        char c = '0' + d;
        write(STDOUT_FILENO, &c, 1);
        frac -= (float)d;
        i++;
    }
}

float parse_float(char **p) {
    while (**p == ' ') {
        (*p)++;
    }
    
    float sign = 1.0f;
    
    if (**p == '-') {
        sign = -1.0f;
        (*p)++;
    }
    else if (**p == '+') {
        (*p)++;
    }
    
    float res = 0.0f;
    
    while (**p >= '0' && **p <= '9') {
        res = res * 10.0f + (**p - '0');
        (*p)++;
    }
    
    if (**p == '.') {
        (*p)++;
        float frac = 0.1f;
        
        while (**p >= '0' && **p <= '9') {
            res += (**p - '0') * frac;
            frac *= 0.1f;
            (*p)++;
        }
    }
    
    return sign * res;
}

int parse_int(char **p) {
    while (**p == ' ') {
        (*p)++;
    }
    
    int sign = 1;
    
    if (**p == '-') {
        sign = -1;
        (*p)++;
    }
    else if (**p == '+') {
        (*p)++;
    }
    
    int res = 0;
    
    while (**p >= '0' && **p <= '9') {
        res = res * 10 + (**p - '0');
        (*p)++;
    }
    
    return sign * res;
}

int main() {
    char buf[BUFSIZE];
    const char *msg = "Program 1 (Compile-time linking). Enter commands (1 a b e, 2 x):\n";
    write(STDOUT_FILENO, msg, strlen(msg));
    
    while (read_line(buf, sizeof(buf)) > 0) {
        int command = buf[0] - '0';
        char *p = buf + 1;
        
        switch (command) {
            case 0:
            {
                const char *m = "Changing is not available in Program 1.\n";
                write(STDOUT_FILENO, m, strlen(m));
                break;
            }
            case 1:
            {
                float a = parse_float(&p);
                float b = parse_float(&p);
                float e = parse_float(&p);
                
                write_str("Result: ");
                write_float(sin_integral(a, b, e));
                write_str("\n");
                break;
            }
            case 2:
            {
                int x = parse_int(&p);
                
                char *res = convert(x);
                if (!res) {
                    write_str("Memory error\n");
                    break;
                }
                
                write_str("Result: ");
                write_str(res);
                write_str("\n");
                free(res);
                break;
            }
            default:
            {
                const char *m = "Incorrect command.\n";
                write(STDOUT_FILENO, m, strlen(m));
                break;
            }
        }
    }
    
    return 0;
}