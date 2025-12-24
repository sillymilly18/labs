#include "auth_repo.h"
#include "parser.h"
#include "serializer.h"
#include "validator.h"

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <limits.h>

#define USERS_MAGIC "USER"
#define USERS_VERSION 1

static const char* get_str(const DataNode* obj, const char* key) {
    DataNode* n = obj_get((DataNode*)obj, key);
    if (!n || n->type != NODE_STRING) return NULL;
    return n->value.string_value;
}

static int get_int(const DataNode* obj, const char* key, int* out) {
    DataNode* n = obj_get((DataNode*)obj, key);
    if (!n || n->type != NODE_NUMBER) return 0;

    double v = n->value.number_value;
    if (!isfinite(v)) return 0;

    double iv = floor(v);
    if (iv != v) return 0;

    if (iv < (double)INT_MIN || iv > (double)INT_MAX) return 0;

    *out = (int)iv;
    return 1;
}

static int get_uint(const DataNode* obj, const char* key, unsigned int* out) {
    DataNode* n = obj_get((DataNode*)obj, key);
    if (!n || n->type != NODE_NUMBER) return 0;

    double v = n->value.number_value;
    if (!isfinite(v)) return 0;

    double iv = floor(v);
    if (iv != v) return 0;

    if (iv < 0.0 || iv > (double)UINT_MAX) return 0;

    *out = (unsigned int)iv;
    return 1;
}

static DataNode* users_doc_new(void) {
    DataNode* root = node_new(NODE_OBJECT);
    if (!root) return NULL;

    if (!obj_set(root, "magic", node_new_string(USERS_MAGIC))) { free_node(root); return NULL; }
    if (!obj_set(root, "version", node_new_number((double)USERS_VERSION))) { free_node(root); return NULL; }
    if (!obj_set(root, "count", node_new_number(0.0))) { free_node(root); return NULL; }

    DataNode* items = node_new(NODE_ARRAY);
    if (!items) { free_node(root); return NULL; }

    if (!obj_set(root, "items", items)) { free_node(items); free_node(root); return NULL; }

    return root;
}

static DataNode* users_doc_load_or_new(const char* users_filename) {
    DataNode* root = parse_file(users_filename);
    if (!root) return users_doc_new();

    if (!validate_node(root) || root->type != NODE_OBJECT) { free_node(root); return users_doc_new(); }

    const char* magic = get_str(root, "magic");
    int ver = 0;
    DataNode* items = obj_get(root, "items");

    if (!magic || strcmp(magic, USERS_MAGIC) != 0) { free_node(root); return users_doc_new(); }
    if (!get_int(root, "version", &ver) || ver != USERS_VERSION) { free_node(root); return users_doc_new(); }
    if (!items || items->type != NODE_ARRAY) { free_node(root); return users_doc_new(); }

    return root;
}

static DataNode* find_user_node(DataNode* root, const char* username) {
    if (!root || root->type != NODE_OBJECT || !username) return NULL;

    DataNode* items = obj_get(root, "items");
    if (!items || items->type != NODE_ARRAY) return NULL;

    size_t n = arr_len(items);
    for (size_t i = 0; i < n; i++) {
        DataNode* o = arr_get(items, i);
        if (!o || o->type != NODE_OBJECT) continue;

        const char* u = get_str(o, "username");
        if (u && strcmp(u, username) == 0) return o;
    }

    return NULL;
}

int find_user(const char *users_filename, const char *username, User *out_user) {
    if (!users_filename || !username) return 0;

    DataNode* root = parse_file(users_filename);
    if (!root) return 0;

    if (!validate_node(root) || root->type != NODE_OBJECT) { free_node(root); return 0; }

    const char* magic = get_str(root, "magic");
    int ver = 0;
    if (!magic || strcmp(magic, USERS_MAGIC) != 0) { free_node(root); return 0; }
    if (!get_int(root, "version", &ver) || ver != USERS_VERSION) { free_node(root); return 0; }

    DataNode* uo = find_user_node(root, username);
    if (!uo) { free_node(root); return 0; }

    if (out_user) {
        User u;
        memset(&u, 0, sizeof(u));

        const char* un = get_str(uo, "username");
        if (!un) { free_node(root); return 0; }

        unsigned int mef = 0, ph = 0;
        if (!get_uint(uo, "mefedron", &mef)) { free_node(root); return 0; }
        if (!get_uint(uo, "password_hash", &ph)) { free_node(root); return 0; }

        snprintf(u.username, sizeof(u.username), "%s", un);
        u.mefedron = mef;
        u.password_hash = ph;

        *out_user = u;
    }

    free_node(root);
    return 1;
}

int add_user(const char *users_filename, const User *u) {
    if (!users_filename || !u) return 0;
    if (u->username[0] == '\0') return 0;

    DataNode* root = users_doc_load_or_new(users_filename);
    if (!root) return 0;

    if (find_user_node(root, u->username)) { free_node(root); return 0; }

    DataNode* items = obj_get(root, "items");
    if (!items || items->type != NODE_ARRAY) { free_node(root); return 0; }

    DataNode* o = node_new(NODE_OBJECT);
    if (!o) { free_node(root); return 0; }

    if (!obj_set(o, "username", node_new_string(u->username))) { free_node(o); free_node(root); return 0; }
    if (!obj_set(o, "password_hash", node_new_number((double)u->password_hash))) { free_node(o); free_node(root); return 0; }
    if (!obj_set(o, "mefedron", node_new_number((double)u->mefedron))) { free_node(o); free_node(root); return 0; }

    if (!arr_push(items, o)) { free_node(o); free_node(root); return 0; }

    DataNode* cnt = obj_get(root, "count");
    if (cnt && cnt->type == NODE_NUMBER && isfinite(cnt->value.number_value)) {
        cnt->value.number_value += 1.0;
    } else {
        obj_set(root, "count", node_new_number((double)arr_len(items)));
    }

    if (!validate_node(root)) { free_node(root); return 0; }

    int ok = save_file(users_filename, root);
    free_node(root);
    return ok ? 1 : 0;
}