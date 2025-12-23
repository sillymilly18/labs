#include "parser.h"
#include "json_reader.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

DataNode* node_new(NodeType t) {
    DataNode* n = (DataNode*)calloc(1, sizeof(DataNode));
    if (!n) return NULL;
    n->type = t;
    return n;
}

DataNode* node_new_string(const char* s) {
    DataNode* n = node_new(NODE_STRING);
    if (!n) return NULL;

    n->value.string_value = copy_string(s ? s : "");
    if (!n->value.string_value) {
        free(n);
        return NULL;
    }
    return n;
}

DataNode* node_new_number(double v) {
    DataNode* n = node_new(NODE_NUMBER);
    if (!n) return NULL;
    n->value.number_value = v;
    return n;
}

DataNode* node_new_bool(int v) {
    DataNode* n = node_new(NODE_BOOLEAN);
    if (!n) return NULL;
    n->value.boolean_value = v ? 1 : 0;
    return n;
}

DataNode* node_new_null(void) {
    return node_new(NODE_NULL);
}

void free_node(DataNode* n) {
    if (!n) return;

    free(n->key);

    if (n->type == NODE_STRING) {
        free(n->value.string_value);
    } else if (n->type == NODE_OBJECT || n->type == NODE_ARRAY) {
        DataNode* c = n->value.container.child;
        while (c) {
            DataNode* nx = c->next;
            free_node(c);
            c = nx;
        }
    }

    free(n);
}

static DataNode* obj_find_pair(DataNode* obj, const char* key) {
    if (!obj || obj->type != NODE_OBJECT) return NULL;

    for (DataNode* p = obj->value.container.child; p; p = p->next) {
        if (p->key && strcmp(p->key, key) == 0) return p;
    }
    return NULL;
}

DataNode* obj_get(DataNode* obj, const char* key) {
    return obj_find_pair(obj, key);
}

int obj_set(DataNode* obj, const char* key, DataNode* val) {
    if (!obj || obj->type != NODE_OBJECT || !key || !val) return 0;

    val->key = copy_string(key);
    if (!val->key) return 0;

    DataNode** head = &obj->value.container.child;
    if (!*head) {
        *head = val;
        obj->value.container.count = 1;
        return 1;
    }

    DataNode* cur = *head;
    while (cur->next) cur = cur->next;
    cur->next = val;
    obj->value.container.count++;
    return 1;
}

int arr_push(DataNode* arr, DataNode* val) {
    if (!arr || arr->type != NODE_ARRAY || !val) return 0;

    DataNode** head = &arr->value.container.child;
    if (!*head) {
        *head = val;
        arr->value.container.count = 1;
        return 1;
    }

    DataNode* cur = *head;
    while (cur->next) cur = cur->next;
    cur->next = val;
    arr->value.container.count++;
    return 1;
}

DataNode* arr_get(DataNode* arr, size_t idx) {
    if (!arr || arr->type != NODE_ARRAY) return NULL;

    size_t i = 0;
    for (DataNode* c = arr->value.container.child; c; c = c->next) {
        if (i++ == idx) return c;
    }
    return NULL;
}

size_t arr_len(DataNode* arr) {
    if (!arr || arr->type != NODE_ARRAY) return 0;
    return arr->value.container.count;
}

static DataNode* node_new_string_take(char* s) {
    DataNode* n = node_new(NODE_STRING);
    if (!n) {
        free(s);
        return NULL;
    }

    n->value.string_value = s ? s : copy_string("");
    if (!n->value.string_value) {
        free(n);
        return NULL;
    }

    return n;
}

static DataNode* parse_value(const char** p);

static DataNode* parse_object(const char** p) {
    if (!json_expect_char(p, '{')) return NULL;

    DataNode* obj = node_new(NODE_OBJECT);
    if (!obj) return NULL;

    json_skip_ws(p);
    if (json_expect_char(p, '}')) return obj;

    for (;;) {
        char* k = NULL;
        if (!json_parse_string_raw(p, &k)) {
            free_node(obj);
            return NULL;
        }

        if (!json_expect_char(p, ':')) {
            free(k);
            free_node(obj);
            return NULL;
        }

        DataNode* v = parse_value(p);
        if (!v) {
            free(k);
            free_node(obj);
            return NULL;
        }

        v->key = k;

        if (!obj->value.container.child) {
            obj->value.container.child = v;
        } else {
            DataNode* cur = obj->value.container.child;
            while (cur->next) cur = cur->next;
            cur->next = v;
        }
        obj->value.container.count++;

        json_skip_ws(p);
        if (json_expect_char(p, '}')) break;

        if (!json_expect_char(p, ',')) {
            free_node(obj);
            return NULL;
        }
    }

    return obj;
}

static DataNode* parse_array(const char** p) {
    if (!json_expect_char(p, '[')) return NULL;

    DataNode* arr = node_new(NODE_ARRAY);
    if (!arr) return NULL;

    json_skip_ws(p);
    if (json_expect_char(p, ']')) return arr;

    for (;;) {
        DataNode* v = parse_value(p);
        if (!v) {
            free_node(arr);
            return NULL;
        }

        if (!arr_push(arr, v)) {
            free_node(v);
            free_node(arr);
            return NULL;
        }

        json_skip_ws(p);
        if (json_expect_char(p, ']')) break;

        if (!json_expect_char(p, ',')) {
            free_node(arr);
            return NULL;
        }
    }

    return arr;
}

static DataNode* parse_number(const char** p) {
    double v = 0.0;
    if (!json_parse_double_raw(p, &v)) return NULL;
    return node_new_number(v);
}

static DataNode* parse_value(const char** p) {
    json_skip_ws(p);

    char c = **p;
    if (c == '{') return parse_object(p);
    if (c == '[') return parse_array(p);

    if (c == '"') {
        char* s = NULL;
        if (!json_parse_string_raw(p, &s)) return NULL;
        return node_new_string_take(s);
    }

    if (c == '-' || (c >= '0' && c <= '9')) return parse_number(p);

    if (json_match_kw(p, "true"))  return node_new_bool(1);
    if (json_match_kw(p, "false")) return node_new_bool(0);
    if (json_match_kw(p, "null"))  return node_new_null();

    return NULL;
}

DataNode* parse_string(const char* input) {
    if (!input) return NULL;

    const char* p = input;
    DataNode* root = parse_value(&p);
    if (!root) return NULL;

    json_skip_ws(&p);
    if (*p != '\0') {
        free_node(root);
        return NULL;
    }

    return root;
}

DataNode* parse_file(const char* filename) {
    size_t sz = 0;
    char* s = json_read_entire_file(filename, &sz);
    if (!s) return NULL;

    DataNode* root = parse_string(s);
    free(s);
    return root;
}