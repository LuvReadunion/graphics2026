CC := clang
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wno-deprecated-declarations
FRAMEWORKS := -framework OpenGL -framework GLUT

.PHONY: all clean
all: square cube

square: square.c
	$(CC) $(CFLAGS) $< -o $@ $(FRAMEWORKS)

cube: cube.c
	$(CC) $(CFLAGS) $< -o $@ $(FRAMEWORKS) -lm

clean:
	rm -f square cube
