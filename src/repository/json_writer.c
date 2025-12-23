#include "json_writer.h"
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

static bool buf_reserve(char **buf, size_t *len, size_t *cap, size_t add) {
    if (!buf || !len || !cap) return false;

    if (*cap == 0) {
        *cap = 1024;
        *buf = (char*)malloc(*cap);
        if (!*buf) return false;
        (*buf)[0] = '\0';
        *len = 0;
    }

    if (*len + add + 1 <= *cap) return true;

    size_t newcap = *cap;
    while (newcap < *len + add + 1) newcap *= 2;

    char *nb = (char*)realloc(*buf, newcap);
    if (!nb) return false;

    *buf = nb;
    *cap = newcap;
    return true;
}

static bool buf_putc(char **buf, size_t *len, size_t *cap, char c) {
    if (!buf_reserve(buf, len, cap, 1)) return false;
    (*buf)[(*len)++] = c;
    (*buf)[*len] = '\0';
    return true;
}

static bool buf_puts(char **buf, size_t *len, size_t *cap, const char *s) {
    if (!s) s = "";
    size_t n = strlen(s);
    if (!buf_reserve(buf, len, cap, n)) return false;
    memcpy(*buf + *len, s, n);
    *len += n;
    (*buf)[*len] = '\0';
    return true;
}

bool json_escape_to_buf(char **buf, size_t *len, size_t *cap, const char *s) {
    if (!buf || !len || !cap) return false;

    if (!buf_putc(buf, len, cap, '"')) return false;

    if (s) {
        for (const unsigned char *p = (const unsigned char*)s; *p; ++p) {
            unsigned char c = *p;
            switch (c) {
                case '"':  if (!buf_puts(buf, len, cap, "\\\"")) return false; break;
                case '\\': if (!buf_puts(buf, len, cap, "\\\\")) return false; break;
                case '\b': if (!buf_puts(buf, len, cap, "\\b"))  return false; break;
                case '\f': if (!buf_puts(buf, len, cap, "\\f"))  return false; break;
                case '\n': if (!buf_puts(buf, len, cap, "\\n"))  return false; break;
                case '\r': if (!buf_puts(buf, len, cap, "\\r"))  return false; break;
                case '\t': if (!buf_puts(buf, len, cap, "\\t"))  return false; break;
                default:
                    if (c < 0x20) {
                        char tmp[7]; // \u00XX + '\0'
                        // строго 4 hex-цифры
                        if (snprintf(tmp, sizeof(tmp), "\\u%04x", (unsigned)c) != 6) return false;
                        if (!buf_puts(buf, len, cap, tmp)) return false;
                    } else {
                        if (!buf_putc(buf, len, cap, (char)c)) return false;
                    }
            }
        }
    }

    return buf_putc(buf, len, cap, '"');
}

bool json_write_escaped(FILE *f, const char *s) {
    if (fputc('"', f) == EOF) return false;

    if (s) {
        for (const unsigned char *p = (const unsigned char *)s; *p; ++p) {
            unsigned char c = *p;
            switch (c) {
                case '"':  if (fputs("\\\"", f) < 0) return false; break;
                case '\\': if (fputs("\\\\", f) < 0) return false; break;
                case '\b': if (fputs("\\b",  f) < 0) return false; break;
                case '\f': if (fputs("\\f",  f) < 0) return false; break;
                case '\n': if (fputs("\\n",  f) < 0) return false; break;
                case '\r': if (fputs("\\r",  f) < 0) return false; break;
                case '\t': if (fputs("\\t",  f) < 0) return false; break;
                default:
                    if (c < 0x20) {
                        if (fprintf(f, "\\u%04x", (unsigned int)c) < 0) return false;
                    } else {
                        if (fputc((int)c, f) == EOF) return false;
                    }
            }
        }
    }

    return fputc('"', f) != EOF;
}

bool json_write_key(FILE *f, const char *k) {
    if (!json_write_escaped(f, k)) return false;
    return fputc(':', f) != EOF;
}