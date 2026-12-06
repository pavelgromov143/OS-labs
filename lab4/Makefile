CC = gcc
CFLAGS = -Wall -Wextra -fPIC
LDLIBS = -ldl 
MATH = -lm

all: lib1.so lib2.so prog1 prog2

lib1.so: lib1.c library.h
	$(CC) $(CFLAGS) -shared -o lib1.so lib1.c $(MATH)

lib2.so: lib2.c library.h
	$(CC) $(CFLAGS) -shared -o lib2.so lib2.c $(MATH)

prog1: prog1.c library.h lib1.so
	$(CC) -o prog1 prog1.c -L. -l1 -Wl,-rpath,. $(MATH)

prog2: prog2.c library.h
	$(CC) -o prog2 prog2.c $(LDLIBS)

clean:
	rm -f *.so prog1 prog2