all:
	mkdir -p build
	clang -std=c99 -lm -o ./build/fibc src/main.c
