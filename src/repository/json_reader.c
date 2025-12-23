#include "json_reader.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void json_skip_ws(const char **p) {
    while (**p && (unsigned char)**p <= 0x20) (*p)++;
}

bool json_match_kw(const char **p, const char *kw) {
    size_t n = strlen(kw);
    if (strncmp(*p, kw, n) == 0) {
        *p += n;
        return true;
    }
    return false;
}

bool json_expect_char(const char **p, char c) {
    json_skip_ws(p);
    if (**p != c) return false;
    (*p)++;
    return true;
}

static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
}

bool json_parse_string_raw(const char **p, char **out) {
    json_skip_ws(p);
    if (**p != '"') return false;
    (*p)++;

    size_t cap = 64;
    size_t len = 0;
    char *buf = (char *)malloc(cap);
    if (!buf) return false;

    while (**p && **p != '"') {
        unsigned char c = (unsigned char)**p;

        if (c == '\\') {
            (*p)++;
            unsigned char esc = (unsigned char)**p;
            if (!esc) { free(buf); return false; }
            (*p)++;

            switch (esc) {
                case '"':  c = '"';  break;
                case '\\': c = '\\'; break;
                case '/':  c = '/';  break;
                case 'b':  c = '\b'; break;
                case 'f':  c = '\f'; break;
                case 'n':  c = '\n'; break;
                case 'r':  c = '\r'; break;
                case 't':  c = '\t'; break;
                case 'u': {
                    int h1 = hexval((*p)[0]);
                    int h2 = hexval((*p)[1]);
                    int h3 = hexval((*p)[2]);
                    int h4 = hexval((*p)[3]);
                    if (h1 < 0 || h2 < 0 || h3 < 0 || h4 < 0) { free(buf); return false; }
                    int code = (h1 << 12) | (h2 << 8) | (h3 << 4) | h4;
                    (*p) += 4;

                    if (code <= 0x7F) c = (unsigned char)code;
                    else c = '?';
                    break;
                }
                default:
                    free(buf);
                    return false;
            }
        } else {
            (*p)++;
        }

        if (len + 1 >= cap) {
            cap *= 2;
            char *nb = (char *)realloc(buf, cap);
            if (!nb) { free(buf); return false; }
            buf = nb;
        }
        buf[len++] = (char)c;
    }

    if (**p != '"') { free(buf); return false; }
    (*p)++;

    buf[len] = '\0';
    *out = buf;
    return true;
}

bool json_parse_int_raw(const char **p, int *out) {
    json_skip_ws(p);
    char *end = NULL;
    long v = strtol(*p, &end, 10);
    if (end == *p) return false;
    *p = end;
    *out = (int)v;
    return true;
}

bool json_parse_double_raw(const char **p, double *out) {
    json_skip_ws(p);
    char *end = NULL;
    double v = strtod(*p, &end);
    if (end == *p) return false;
    *p = end;
    *out = v;
    return true;
}

bool json_parse_string_or_null(const char **p, char **out) {
    json_skip_ws(p);
    if (json_match_kw(p, "null")) { *out = NULL; return true; }
    return json_parse_string_raw(p, out);
}

char* json_read_entire_file(const char *filename, size_t *out_sz) {
    FILE *f = fopen(filename, "rb");
    if (!f) return NULL;

    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long sz = ftell(f);
    if (sz < 0) { fclose(f); return NULL; }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return NULL; }

    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return NULL; }

    size_t n = fread(buf, 1, (size_t)sz, f);
    fclose(f);

    if (n != (size_t)sz) { free(buf); return NULL; }
    buf[n] = '\0';
    if (out_sz) *out_sz = n;
    return buf;
}

bool json_obj_read_key(const char **p, char **key_out) {
    if (!json_parse_string_raw(p, key_out)) return false;
    if (!json_expect_char(p, ':')) { free(*key_out); *key_out = NULL; return false; }
    return true;
}

static bool skip_string(const char **p) {
    char *tmp = NULL;
    if (!json_parse_string_raw(p, &tmp)) return false;
    free(tmp);
    return true;
}

bool json_skip_value(const char **p) {
    json_skip_ws(p);

    if (**p == '"') return skip_string(p);
    if (json_match_kw(p, "true") || json_match_kw(p, "false") || json_match_kw(p, "null")) return true;

    if (**p == '{') {
        (*p)++;
        json_skip_ws(p);
        if (**p == '}') { (*p)++; return true; }

        while (**p) {
            if (!skip_string(p)) return false;
            if (!json_expect_char(p, ':')) return false;
            if (!json_skip_value(p)) return false;

            json_skip_ws(p);
            if (**p == ',') { (*p)++; continue; }
            if (**p == '}') { (*p)++; return true; }
            return false;
        }
        return false;
    }

    if (**p == '[') {
        (*p)++;
        json_skip_ws(p);
        if (**p == ']') { (*p)++; return true; }

        while (**p) {
            if (!json_skip_value(p)) return false;

            json_skip_ws(p);
            if (**p == ',') { (*p)++; continue; }
            if (**p == ']') { (*p)++; return true; }
            return false;
        }
        return false;
    }

    {
        double dv = 0.0;
        return json_parse_double_raw(p, &dv);
    }
}