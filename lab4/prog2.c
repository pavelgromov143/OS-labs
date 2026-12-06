#include <unistd.h>
#include <dlfcn.h>
#include <string.h>
#include <stdlib.h>
#include "library.h"

const int BUFSIZE = 256;

int read_line(char *buf, int max_len) {
    int i = 0;
    char c;
    
    while (i < max_len - 1) {
        ssize_t n = read(STDIN_FILENO, &c, 1);
        if (n <= 0 || c == '\n') {
            break;
        }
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
    void *lib = dlopen("./lib1.so", RTLD_LOCAL | RTLD_NOW);
    
    if (!lib) {
        const char *msg = "Error loading lib1.so\n";
        write(STDERR_FILENO, msg, strlen(msg));
        return -1;
    }

    sin_integral_func *sin_integral_ptr = (sin_integral_func *)dlsym(lib, "sin_integral");
    convert_func *convert_ptr = (convert_func *)dlsym(lib, "convert");
    int cur_lib = 1;

    if (!sin_integral_ptr || !convert_ptr) {
        const char *msg = "Error finding symbols in lib1.so\n";
        write(STDERR_FILENO, msg, strlen(msg));
        dlclose(lib);
        return -1;
    }

    const char *msg = "Program 2 (Runtime linking). Enter commands (0 - switch, 1 a b e, 2 x):\n";
    write(STDOUT_FILENO, msg, strlen(msg));
    
    char buf[BUFSIZE];
    
    while (read_line(buf, sizeof(buf)) > 0) {
        int command = buf[0] - '0';
        char *p = buf + 1;

        switch (command) {
            case 0:
            {
                dlclose(lib);
                
                if (cur_lib == 1) {
                    lib = dlopen("./lib2.so", RTLD_LOCAL | RTLD_NOW);
                    cur_lib = 2;
                    const char *m = "Changed to implementation 2 (lib2.so)\n";
                    write(STDOUT_FILENO, m, strlen(m));
                }
                else {
                    lib = dlopen("./lib1.so", RTLD_LOCAL | RTLD_NOW);
                    cur_lib = 1;
                    const char *m = "Changed to implementation 1 (lib1.so)\n";
                    write(STDOUT_FILENO, m, strlen(m));
                }

                if (!lib) {
                    const char *m = "Error changing library\n";
                    write(STDERR_FILENO, m, strlen(m));
                    return -1;
                }
                
                sin_integral_ptr = (sin_integral_func *)dlsym(lib, "sin_integral");
                convert_ptr = (convert_func *)dlsym(lib, "convert");
                break;
            }
            case 1:
            {
                float a = parse_float(&p);
                float b = parse_float(&p);
                float e = parse_float(&p);

                write_str("Result: ");
                write_float(sin_integral_ptr(a, b, e));
                write_str("\n");
                break;
            }
            case 2:
            {
                int x = parse_int(&p);
                
                char *res = convert_ptr(x);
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
                const char *m = "Incorrect command!\n";
                write(STDERR_FILENO, m, strlen(m));
                break;
            }
        }
    }

    dlclose(lib);
    return 0;
}