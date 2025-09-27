// fibc Copyright (C) 2025 kernaltrap8
// This program comes with ABSOLUTELY NO WARRANTY
// This is free software, and you are welcome to redistribute it
// under certain conditions

/*
    main.c
*/

#include "main.h"

// Global variable definitions
bool g_printNumbers = false;
bool g_printFullNumbers = false;
int iterations = 0;
int maxIterations = 1000;
FILE *g_logFile = NULL;

// Memoization cache
MemoEntry memo_cache[MEMO_SIZE];
bool memo_initialized = false;
int cached_max_safe_n = -1;

void init(BigInt *n) {
    n->length = 1;
    n->digits[0] = 0;
}

void setInt(BigInt *n, int value) {
    n->length = 0;
    if (value == 0) {
        n->digits[0] = 0;
        n->length = 1;
        return;
    }
    
    while (value > 0) {
        n->digits[n->length++] = value % BASE;
        value /= BASE;
    }
}

void add(BigInt *result, const BigInt *a, const BigInt *b) {
    const BigInt *larger = (a->length >= b->length) ? a : b;
    const BigInt *smaller = (a->length >= b->length) ? b : a;
    
    unsigned long long carry = 0;
    int i;
    
    // Add overlapping digits
    for (i = 0; i < smaller->length; i++) {
        unsigned long long sum = (unsigned long long)larger->digits[i] + smaller->digits[i] + carry;
        result->digits[i] = sum % BASE;
        carry = sum / BASE;
    }
    
    // Copy remaining digits from larger number
    for (; i < larger->length; i++) {
        unsigned long long sum = (unsigned long long)larger->digits[i] + carry;
        result->digits[i] = sum % BASE;
        carry = sum / BASE;
    }
    
    // Handle final carry
    if (carry) {
        result->digits[i] = carry;
        result->length = i + 1;
    } else {
        result->length = larger->length;
    }
}

void sub(BigInt *result, const BigInt *a, const BigInt *b) {
    long long borrow = 0;
    int i;
    
    for (i = 0; i < a->length; i++) {
        long long diff = (long long)a->digits[i] - borrow;
        if (i < b->length) diff -= b->digits[i];
        
        if (diff < 0) {
            diff += BASE;
            borrow = 1;
        } else {
            borrow = 0;
        }
        result->digits[i] = (unsigned int)diff;
    }
    
    result->length = a->length;
    // Remove leading zeros
    while (result->length > 1 && result->digits[result->length - 1] == 0) {
        result->length--;
    }
}

void mul(BigInt *result, const BigInt *a, const BigInt *b) {
    // Use schoolbook multiplication for small numbers
    if (a->length <= 4 || b->length <= 4) {
        memset(result->digits, 0, (a->length + b->length) * sizeof(unsigned int));
        result->length = 0;
        
        for (int i = 0; i < a->length; i++) {
            unsigned long long carry = 0;
            for (int j = 0; j < b->length || carry; j++) {
                unsigned long long cur = result->digits[i + j] + carry;
                if (j < b->length) {
                    cur += (unsigned long long)a->digits[i] * b->digits[j];
                }
                result->digits[i + j] = cur % BASE;
                carry = cur / BASE;
            }
            if (i + b->length > result->length) {
                result->length = i + b->length;
            }
        }
        
        if (result->length == 0) result->length = 1;
        return;
    }
    
    // For larger numbers, use original implementation
    BigInt temp_result;
    memset(temp_result.digits, 0, sizeof(temp_result.digits));
    temp_result.length = a->length + b->length;
    
    for (int i = 0; i < a->length; i++) {
        unsigned long long carry = 0ULL;
        for (int j = 0; j < b->length || carry; j++) {
            unsigned long long cur = temp_result.digits[i + j] +
                (unsigned long long)a->digits[i] * (j < b->length ? b->digits[j] : 0ULL) +
                carry;
            temp_result.digits[i + j] = cur % BASE;
            carry = cur / BASE;
        }
    }
    
    while (temp_result.length > 1 && temp_result.digits[temp_result.length - 1] == 0) {
        temp_result.length--;
    }
    copyBigInt(result, &temp_result);
}

void init_memo(void) {
    if (memo_initialized) return;
    for (int i = 0; i < MEMO_SIZE; i++) {
        memo_cache[i].valid = false;
    }
    memo_initialized = true;
}

bool get_memo(int n, BigInt *fn, BigInt *fn1) {
    if (n >= MEMO_SIZE) return false;
    if (memo_cache[n].valid) {
        copyBigInt(fn, &memo_cache[n].fn);
        copyBigInt(fn1, &memo_cache[n].fn1);
        return true;
    }
    return false;
}

void set_memo(int n, const BigInt *fn, const BigInt *fn1) {
    if (n >= MEMO_SIZE) return;
    memo_cache[n].n = n;
    copyBigInt(&memo_cache[n].fn, fn);
    copyBigInt(&memo_cache[n].fn1, fn1);
    memo_cache[n].valid = true;
}

void fibFastDoubling(BigInt *Fn, BigInt *Fn1, int n) {
    if (get_memo(n, Fn, Fn1)) {
        return;
    }
    
    if (n == 0) {
        setInt(Fn, 0);
        setInt(Fn1, 1);
        set_memo(n, Fn, Fn1);
        return;
    }
    
    if (n == 1) {
        setInt(Fn, 1);
        setInt(Fn1, 1);
        set_memo(n, Fn, Fn1);
        return;
    }

    // Use local variables instead of temp pool to avoid conflicts
    BigInt a, b, c, d, temp1, temp2;
    fibFastDoubling(&a, &b, n / 2);

    // c = a * (2*b - a)
    add(&temp1, &b, &b);        // 2*b
    sub(&temp2, &temp1, &a);    // 2*b - a
    mul(&c, &a, &temp2);        // c = a * (2*b - a)

    // d = a^2 + b^2
    mul(&temp1, &a, &a);        // a^2
    mul(&temp2, &b, &b);        // b^2
    add(&d, &temp1, &temp2);    // d = a^2 + b^2

    if (n % 2 == 0) {
        copyBigInt(Fn, &c);
        copyBigInt(Fn1, &d);
    } else {
        copyBigInt(Fn, &d);
        add(Fn1, &c, &d);
    }
    
    set_memo(n, Fn, Fn1);
}

void Fib(BigInt *result, int N) {
    BigInt Fn1;
    fibFastDoubling(result, &Fn1, N);
}

int maxSafeN(void) {
    if (cached_max_safe_n != -1) return cached_max_safe_n;
    
    const double phi = (1.0 + sqrt(5.0)) / 2.0;
    double log10phi = log10(phi);
    double log10sqrt5 = log10(sqrt(5.0));
    cached_max_safe_n = (int)((MAX_DIGITS + log10sqrt5) / log10phi);
    return cached_max_safe_n;
}

int numDigits(const BigInt *n) {
    if (n->length == 0) return 1;
    
    unsigned int msw = n->digits[n->length - 1];
    int digits = count_digits_msw(msw);
    
    return digits + (n->length - 1) * BASE_DIGITS;
}

void printBigIntFull(const BigInt *n) {
    if (n->length == 0) { 
        putchar('0'); 
        putchar('\n');
        return; 
    }
    
    printf("%u", n->digits[n->length - 1]);
    for (int i = n->length - 2; i >= 0; i--) {
        printf("%09u", n->digits[i]);
    }
    putchar('\n');
}

void printBigIntPartial(const BigInt *n, int head, int tail) {
    int total = numDigits(n);
    if (total <= head + tail) { 
        printBigIntFull(n); 
        return; 
    }

    // Print head digits
    int printed = 0;
    for (int i = n->length - 1; i >= 0 && printed < head; i--) {
        char buf[BASE_DIGITS + 1];
        if (i == n->length - 1) {
            sprintf(buf, "%u", n->digits[i]);
        } else {
            sprintf(buf, "%09u", n->digits[i]);
        }
        
        for (char *p = buf; *p && printed < head; p++, printed++) {
            putchar(*p);
        }
    }

    printf("...");

    // Print tail digits
    int tailPrinted = 0;
    for (int i = 0; i < n->length && tailPrinted < tail; i++) {
        char buf[BASE_DIGITS + 1];
        sprintf(buf, "%09u", n->digits[i]);
        
        int len = strlen(buf);
        int start = (len > tail - tailPrinted) ? len - (tail - tailPrinted) : 0;
        
        for (int j = start; j < len && tailPrinted < tail; j++, tailPrinted++) {
            putchar(buf[j]);
        }
    }
    putchar('\n');
}

int parse_arguments(int argc, char *argv[]) {
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--print-numbers") || !strncmp(argv[i], "-pN", 4)) {
            g_printNumbers = true;
        } else if (!strncmp(argv[i], "--to-logfile=", 13)) {
            const char *filename = argv[i] + 13;
            g_logFile = fopen(filename, "w");
            if (!g_logFile) {
                fprintf(stderr, "Error: cannot open log file %s\n", filename);
                return 1;
            }
        } else if (!strncmp(argv[i], "-L=", 3)) {
            const char *filename = argv[i] + 3;
            g_logFile = fopen(filename, "w");
            if (!g_logFile) {
                fprintf(stderr, "Error: cannot open log file %s\n", filename);
                return 1;
            }
        } else if (!strcmp(argv[i], "--force-full-numbers") || !strncmp(argv[i], "-fN", 4)) {
            if (!g_printNumbers) {
                fprintf(stderr, "Error: --print-numbers must be passed with --force-full-numbers\n");
                return 1;
            }
            g_printFullNumbers = true;
        } else if (!strncmp(argv[i], "--help", 7) || !strncmp(argv[i], "-h", 3)) {
            printf("%s", HELP_BANNER);
            return 0;
        } else if (!strncmp(argv[i], "--max-iterations=", 17)) {
            maxIterations = atoi(argv[i] + 17);
            if (maxIterations <= 0) {
                fprintf(stderr, "Error: invalid max iterations value\n");
                return 1;
            }
        } else if (!strncmp(argv[i], "-mI=", 4)) {
            maxIterations = atoi(argv[i] + 4);
            if (maxIterations <= 0) {
                fprintf(stderr, "Error: invalid max iterations value\n");
                return 1;
            }
        } else {
            fprintf(stderr, "Unknown option: %s\n%s", argv[i], HELP_BANNER);
            return 1;
        }
    }
    return -1; // Continue execution
}

int main(int argc, char *argv[]) {
    g_logFile = stdout;
    
    int parse_result = parse_arguments(argc, argv);
    if (parse_result != -1) {
        return parse_result;
    }

    init_memo();
    
    // Quick sanity check
    BigInt test;
    Fib(&test, 10);
    if (test.digits[0] != 55 || test.length != 1) {
        fprintf(stderr, "Error: Fibonacci function not working correctly! Fib(10) = ");
        printBigIntFull(&test);
        return 1;
    }
    
    srand(time(NULL));
    int Nmax = maxSafeN();

    clock_t start = clock();
    
    for (iterations = 0; iterations < maxIterations; iterations++) {
        int N = rand() % Nmax;
        BigInt result;
        Fib(&result, N);

        int digits = numDigits(&result);
        fprintf(g_logFile, "Fib(%d) has %d digits\n", N, digits);

        if (g_printNumbers) {
            if (g_printFullNumbers) {
                printBigIntFull(&result);
            } else {
                if (digits <= 30) {
                    printBigIntFull(&result);
                } else {
                    printBigIntPartial(&result, 10, 10);
                }
            }
        }
    }
    
    clock_t end = clock();
    double elapsed = (double)(end - start) / CLOCKS_PER_SEC;
    fprintf(g_logFile, "Time to compute %d values : %.3fs\n", iterations, elapsed);

    if (g_logFile && g_logFile != stdout) fclose(g_logFile);
    return 0;
}
