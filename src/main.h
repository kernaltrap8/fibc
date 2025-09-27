// fibc Copyright (C) 2025 kernaltrap8
// This program comes with ABSOLUTELY NO WARRANTY
// This is free software, and you are welcome to redistribute it
// under certain conditions

/*
    main.h
*/

#ifndef MAIN_H
#define MAIN_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>
#include <math.h>

// Configuration constants
#define BASE 1000000000
#define BASE_DIGITS 9
#define MAX_DIGITS 5000   // maximum decimal digits we want to support
#define MAX_WORDS ((MAX_DIGITS / BASE_DIGITS) + 2)
#define MEMO_SIZE 1000    // memoization cache size

// Help banner
#define HELP_BANNER \
"Usage: fibc [OPTIONS]\n" \
"Options:\n" \
"  --print-numbers | -pN        Print Fibonacci numbers (default: only digit counts)\n" \
"  --force-full-numbers | -fN   Print full numbers instead of truncated (requires --print-numbers)\n" \
"  --to-logfile=PATH | -L=      Write output to log file instead of stdout\n" \
"  --max-iterations=N | -mI=N   Set maximum iterations (default: 1000)\n" \
"  --help | -h                  Display this help message\n"

// BigInt structure
typedef struct {
    int length;                     // number of used words
    unsigned int digits[MAX_WORDS]; // base 1e9 per element
} BigInt;

// Memoization cache structure
typedef struct {
    int n;
    BigInt fn;
    BigInt fn1;
    bool valid;
} MemoEntry;

// Global variables
extern bool g_printNumbers;
extern bool g_printFullNumbers;
extern int iterations;
extern int maxIterations;
extern FILE *g_logFile;

// Memoization cache
extern MemoEntry memo_cache[MEMO_SIZE];
extern bool memo_initialized;
extern int cached_max_safe_n;

// Inline functions for performance-critical operations
static inline void copyBigInt(BigInt *dst, const BigInt *src) {
    dst->length = src->length;
    memcpy(dst->digits, src->digits, src->length * sizeof(unsigned int));
}

// Fast digit counting lookup for most significant word
static inline int count_digits_msw(unsigned int msw) {
    if (msw >= 100000000) return 9;
    if (msw >= 10000000) return 8;
    if (msw >= 1000000) return 7;
    if (msw >= 100000) return 6;
    if (msw >= 10000) return 5;
    if (msw >= 1000) return 4;
    if (msw >= 100) return 3;
    if (msw >= 10) return 2;
    return 1;
}

// Function declarations
// Basic BigInt operations
void init(BigInt *n);
void setInt(BigInt *n, int value);
void add(BigInt *result, const BigInt *a, const BigInt *b);
void sub(BigInt *result, const BigInt *a, const BigInt *b);
void mul(BigInt *result, const BigInt *a, const BigInt *b);

// Fibonacci computation
void fibFastDoubling(BigInt *Fn, BigInt *Fn1, int n);
void Fib(BigInt *result, int N);
int maxSafeN(void);

// Memoization functions
void init_memo(void);
bool get_memo(int n, BigInt *fn, BigInt *fn1);
void set_memo(int n, const BigInt *fn, const BigInt *fn1);

// Utility functions
int numDigits(const BigInt *n);
void printBigIntFull(const BigInt *n);
void printBigIntPartial(const BigInt *n, int head, int tail);

// Command line parsing
int parse_arguments(int argc, char *argv[]);

#endif /* MAIN_H */
