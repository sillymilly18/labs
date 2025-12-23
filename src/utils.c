#include "utils.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

char *xstrdup(const char *s) {
    if (!s) return NULL;

    size_t n = strlen(s);
    char *r = (char *)malloc(n + 1);
    if (!r) return NULL;

    memcpy(r, s, n + 1);
    return r;
}

char *copy_string(const char *s) {
    return xstrdup(s);
}

void flush_stdin_line(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {}
}