#include "library.h"
#include <math.h>
#include <stdlib.h>

float sin_integral(float a, float b, float e) {
    if (e <= 0.0f || b <= a) {
        return 0.0f;
    }
    
    float sum = 0.0f;
    float x = a;
    
    while (x < b) {
        sum += sinf(x) * e;
        x += e;
    }
    
    return sum;
}

char* convert(int x) {
    char *buf = (char*)malloc(34);
    if (!buf) return NULL;
    
    if (x == 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return buf;
    }
    
    int neg = 0;
    unsigned int ux;
    
    if (x < 0) {
        neg = 1;
        ux = (unsigned int)(-(x + 1)) + 1u;
    }
    else {
        ux = (unsigned int)x;
    }

    char tmp[33];
    int i = 0;
    
    while (ux > 0) {
        tmp[i] = '0' + (ux % 2);
        i++;
        ux /= 2;
    }

    int j = 0;
    if (neg) {
        buf[j] = '-';
        j++;
    }
    
    while (i > 0) {
        i--;
        buf[j] = tmp[i];
        j++;
    }
    
    buf[j] = '\0';
    return buf;
}