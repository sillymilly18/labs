// src/repository/serializer.c

#include "serializer.h"
#include "json_writer.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char  *buf;
    size_t len;
    size_t cap;
} SB;

static int sb_init(SB *b) {
    b->buf = NULL;
    b->len = 0;
    b->cap = 0;
    return 1;
}

static void sb_free(SB *b) {
    free(b->buf);
    b->buf = NULL;
    b->len = 0;
    b->cap = 0;
}

static int sb_reserve(SB *b, size_t add) {
    if (!b) return 0;

    if (!b->buf) {
        b->cap = 1024;
        b->buf = (char*)malloc(b->cap);
        if (!b->buf) return 0;
        b->buf[0] = '\0';
        b->len = 0;
    }

    if (b->len + add + 1 <= b->cap) return 1;

    size_t newcap = b->cap;
    while (newcap < b->len + add + 1) newcap *= 2;

    char *nb = (char*)realloc(b->buf, newcap);
    if (!nb) return 0;

    b->buf = nb;
    b->cap = newcap;
    return 1;
}

static int sb_putc(SB *b, char c) {
    if (!sb_reserve(b, 1)) return 0;
    b->buf[b->len++] = c;
    b->buf[b->len] = '\0';
    return 1;
}

static int sb_puts(SB *b, const char *s) {
    if (!s) s = "";
    size_t n = strlen(s);
    if (!sb_reserve(b, n)) return 0;
    memcpy(b->buf + b->len, s, n);
    b->len += n;
    b->buf[b->len] = '\0';
    return 1;
}

static int sb_putf(SB *b, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);

    char tmp[128];
    int n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);

    if (n < 0) return 0;

    if ((size_t)n < sizeof(tmp)) {
        return sb_puts(b, tmp);
    }

    char *big = (char*)malloc((size_t)n + 1);
    if (!big) return 0;

    va_start(ap, fmt);
    vsnprintf(big, (size_t)n + 1, fmt, ap);
    va_end(ap);

    int ok = sb_puts(b, big);
    free(big);
    return ok;
}

static int sb_put_json_escaped(SB *b, const char *s) {
    // Переиспользуем экранирование из json_writer.c
    return json_escape_to_buf(&b->buf, &b->len, &b->cap, s ? s : "") ? 1 : 0;
}

static int serialize_into(SB *b, const DataNode *n);

static int serialize_object(SB *b, const DataNode *n) {
    if (!sb_putc(b, '{')) return 0;

    const DataNode *c = n->value.container.child;
    int first = 1;

    while (c) {
        if (!c->key) return 0;

        if (!first) { if (!sb_putc(b, ',')) return 0; }
        first = 0;

        if (!sb_put_json_escaped(b, c->key)) return 0;
        if (!sb_putc(b, ':')) return 0;
        if (!serialize_into(b, c)) return 0;

        c = c->next;
    }

    return sb_putc(b, '}');
}

static int serialize_array(SB *b, const DataNode *n) {
    if (!sb_putc(b, '[')) return 0;

    const DataNode *c = n->value.container.child;
    int first = 1;

    while (c) {
        if (!first) { if (!sb_putc(b, ',')) return 0; }
        first = 0;

        if (!serialize_into(b, c)) return 0;
        c = c->next;
    }

    return sb_putc(b, ']');
}

static int serialize_into(SB *b, const DataNode *n) {
    if (!n) return sb_puts(b, "null");

    switch (n->type) {
        case NODE_OBJECT:
            return serialize_object(b, n);

        case NODE_ARRAY:
            return serialize_array(b, n);

        case NODE_STRING:
            return sb_put_json_escaped(b, n->value.string_value ? n->value.string_value : "");

        case NODE_NUMBER:
            // %.17g — норм для double roundtrip
            return sb_putf(b, "%.17g", n->value.number_value);

        case NODE_BOOLEAN:
            return sb_puts(b, n->value.boolean_value ? "true" : "false");

        case NODE_NULL:
            return sb_puts(b, "null");

        default:
            return 0;
    }
}

char* serialize_node(const DataNode* node) {
    SB b;
    if (!sb_init(&b)) return NULL;

    if (!serialize_into(&b, node)) {
        sb_free(&b);
        return NULL;
    }

    // b.buf уже malloc/realloc — отдаём владение наружу
    return b.buf;
}

int save_file(const char* filename, const DataNode* root) {
    if (!filename) return 0;

    char *json = serialize_node(root);
    if (!json) return 0;

    FILE *f = fopen(filename, "wb");
    if (!f) {
        free(json);
        return 0;
    }

    size_t n = strlen(json);
    int ok = (fwrite(json, 1, n, f) == n);

    fclose(f);
    free(json);

    return ok ? 1 : 0;
}