#ifndef __LIBRARY_H
#define __LIBRARY_H

typedef float sin_integral_func(float a, float b, float e);
typedef char* convert_func(int x);

float sin_integral(float a, float b, float e);
char* convert(int x);

#endif