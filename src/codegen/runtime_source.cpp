// Owner: PS/CSC/23/0208  (Phase 4, Part 9)

#include "runtime.h"

const char* runtimeSource() {
    return R"RUNTIME(#define __USE_MINGW_ANSI_STDIO 1
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif

typedef struct {
    int64_t length;
    char data[];
} MiniString;

void mini_main(void);

static double as_double(int64_t bits) {
    double d;
    memcpy(&d, &bits, sizeof d);
    return d;
}

static int64_t as_bits(double d) {
    int64_t bits;
    memcpy(&bits, &d, sizeof bits);
    return bits;
}

static void fail(int64_t line, const char* format, ...) {
    va_list args;
    printf("Runtime error at line %lld: ", (long long)line);
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    putchar('\n');
    fflush(stdout);
    exit(3);
}

void mini_print_int(int64_t value) { printf("%lld", (long long)value); }

void mini_print_float(int64_t bits) {
    char text[64];
    snprintf(text, sizeof text, "%g", as_double(bits));
    fputs(text, stdout);
    if (!strpbrk(text, ".eEn")) fputs(".0", stdout);
}

void mini_print_bool(int64_t value) { fputs(value ? "true" : "false", stdout); }

void mini_print_string(const MiniString* s) {
    if (s && s->length > 0) fwrite(s->data, 1, (size_t)s->length, stdout);
}

void mini_println(void) { putchar('\n'); }

int64_t mini_str_eq(const MiniString* a, const MiniString* b) {
    int64_t la = a ? a->length : 0;
    int64_t lb = b ? b->length : 0;
    if (la != lb) return 0;
    return la == 0 || memcmp(a->data, b->data, (size_t)la) == 0;
}

static int is_space(int c) { return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r'; }

static char* read_word(int64_t line, size_t* length) {
    int c = getchar();
    while (c != EOF && is_space(c)) c = getchar();
    if (c == EOF) fail(line, "read: no more input");
    size_t size = 16, used = 0;
    char* word = (char*)malloc(size);
    while (c != EOF && !is_space(c)) {
        if (used + 1 >= size) word = (char*)realloc(word, size *= 2);
        word[used++] = (char)c;
        c = getchar();
    }
    word[used] = '\0';
    *length = used;
    return word;
}

int64_t mini_read_int(int64_t line) {
    size_t length;
    char* word = read_word(line, &length);
    char* end;
    errno = 0;
    long long value = strtoll(word, &end, 10);
    if (end == word || *end || errno == ERANGE) fail(line, "read: expected int, got '%s'", word);
    free(word);
    return value;
}

int64_t mini_read_float(int64_t line) {
    size_t length;
    char* word = read_word(line, &length);
    char* end;
    errno = 0;
    double value = strtod(word, &end);
    if (end == word || *end || errno == ERANGE) fail(line, "read: expected float, got '%s'", word);
    free(word);
    return as_bits(value);
}

int64_t mini_read_bool(int64_t line) {
    size_t length;
    char* word = read_word(line, &length);
    int64_t value = 0;
    if (strcmp(word, "true") == 0) value = 1;
    else if (strcmp(word, "false") != 0) fail(line, "read: expected bool, got '%s'", word);
    free(word);
    return value;
}

MiniString* mini_read_string(int64_t line) {
    size_t length;
    char* word = read_word(line, &length);
    MiniString* s = (MiniString*)malloc(sizeof(MiniString) + length + 1);
    s->length = (int64_t)length;
    memcpy(s->data, word, length + 1);
    free(word);
    return s;
}

void mini_error_div_zero(int64_t line) { fail(line, "division by zero"); }

void mini_error_index(int64_t line, int64_t index, const char* name, int64_t size) {
    fail(line, "array index %lld is out of range for '%s' (size %lld)", (long long)index, name, (long long)size);
}

void mini_error_overflow(int64_t line) {
    fail(line, "stack overflow: more than 100000 nested calls (endless recursion?)");
}

void mini_error_no_return(int64_t line, const char* name) {
    fail(line, "function '%s' ended without returning a value", name);
}

#define MINI_STACK_SIZE ((size_t)256 * 1024 * 1024)

#ifdef _WIN32
static DWORD WINAPI run_program(LPVOID unused) {
    (void)unused;
    mini_main();
    return 0;
}

int main(void) {
    HANDLE thread = CreateThread(NULL, MINI_STACK_SIZE, run_program, NULL, STACK_SIZE_PARAM_IS_A_RESERVATION, NULL);
    if (thread) {
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    } else {
        run_program(NULL);
    }
    fflush(stdout);
    return 0;
}
#else
static void* run_program(void* unused) {
    (void)unused;
    mini_main();
    return NULL;
}

int main(void) {
    pthread_attr_t attr;
    pthread_t thread;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, MINI_STACK_SIZE);
    if (pthread_create(&thread, &attr, run_program, NULL) == 0) pthread_join(thread, NULL);
    else run_program(NULL);
    pthread_attr_destroy(&attr);
    fflush(stdout);
    return 0;
}
#endif
)RUNTIME";
}
