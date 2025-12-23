#include "data_adapter.h"

#include "utils.h"
#include "client.h"
#include "deal.h"
#include "parser.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define FILE_VERSION 1

static const char* get_str(const DataNode* obj, const char* key) {
    DataNode* n = obj_get((DataNode*)obj, key);
    if (!n || n->type != NODE_STRING) return NULL;
    return n->value.string_value;
}

static int get_int(const DataNode* obj, const char* key, int* out) {
    DataNode* n = obj_get((DataNode*)obj, key);
    if (!n) return 0;

    if (n->type == NODE_NUMBER) {
        double v = n->value.number_value;
        if (!isfinite(v)) return 0;
        *out = (int)v;
        return 1;
    }

    return 0;
}

static int get_double(const DataNode* obj, const char* key, double* out) {
    DataNode* n = obj_get((DataNode*)obj, key);
    if (!n) return 0;

    if (n->type == NODE_NUMBER) {
        *out = n->value.number_value;
        return 1;
    }

    return 0;
}

static int ensure_client(ClientList* list, size_t needed) {
    return ensure_client_list_capacity(list, needed);
}

static int ensure_deal(DealList* list, size_t needed) {
    return ensure_deal_list_capacity(list, needed);
}

static DataNode* doc_base(const char* magic, int count, int next_id) {
    DataNode* root = node_new(NODE_OBJECT);
    if (!root) return NULL;

    if (!obj_set(root, "magic", node_new_string(magic))) { free_node(root); return NULL; }
    if (!obj_set(root, "version", node_new_number(FILE_VERSION))) { free_node(root); return NULL; }
    if (!obj_set(root, "count", node_new_number((double)count))) { free_node(root); return NULL; }
    if (!obj_set(root, "next_id", node_new_number((double)next_id))) { free_node(root); return NULL; }

    DataNode* items = node_new(NODE_ARRAY);
    if (!items) { free_node(root); return NULL; }

    if (!obj_set(root, "items", items)) { free_node(items); free_node(root); return NULL; }

    return root;
}

DataNode* clients_to_json(const ClientList* list) {
    int count = list ? (int)list->count : 0;
    int next_id = list ? list->next_id : 1;

    DataNode* root = doc_base("CLNT", count, next_id);
    if (!root) return NULL;

    DataNode* items = obj_get(root, "items");
    if (!items || items->type != NODE_ARRAY) { free_node(root); return NULL; }

    if (!list) return root;

    for (size_t i = 0; i < list->count; i++) {
        const Client* c = &list->data[i];

        DataNode* o = node_new(NODE_OBJECT);
        if (!o) { free_node(root); return NULL; }

        if (!obj_set(o, "id", node_new_number((double)c->id))) { free_node(o); free_node(root); return NULL; }
        if (!obj_set(o, "name", node_new_string(c->name ? c->name : ""))) { free_node(o); free_node(root); return NULL; }
        if (!obj_set(o, "company", node_new_string(c->company ? c->company : ""))) { free_node(o); free_node(root); return NULL; }
        if (!obj_set(o, "email", node_new_string(c->email ? c->email : ""))) { free_node(o); free_node(root); return NULL; }
        if (!obj_set(o, "phone", node_new_string(c->phone ? c->phone : ""))) { free_node(o); free_node(root); return NULL; }
        if (!obj_set(o, "status", node_new_string(c->status ? c->status : ""))) { free_node(o); free_node(root); return NULL; }

        if (!arr_push(items, o)) { free_node(o); free_node(root); return NULL; }
    }

    return root;
}

bool json_to_clients(const DataNode* root, ClientList* out) {
    if (!root || root->type != NODE_OBJECT) return false;
    if (!out) return false;

    const char* magic = get_str(root, "magic");
    if (!magic || strcmp(magic, "CLNT") != 0) return false;

    int version = 0;
    if (!get_int(root, "version", &version) || version != FILE_VERSION) return false;

    int next_id = 1;
    get_int(root, "next_id", &next_id);

    DataNode* items = obj_get((DataNode*)root, "items");
    if (!items || items->type != NODE_ARRAY) return false;

    free_clients_list(out);
    out->count = 0;
    out->capacity = 0;
    out->next_id = next_id > 0 ? next_id : 1;

    size_t n = arr_len(items);
    if (n == 0) return true;

    if (!ensure_client(out, n)) return false;

    int max_id = 0;

    for (size_t i = 0; i < n; i++) {
        DataNode* o = arr_get(items, i);
        if (!o || o->type != NODE_OBJECT) continue;

        Client c;
        memset(&c, 0, sizeof(c));

        int id = 0;
        if (!get_int(o, "id", &id)) continue;

        c.id = id;
        if (c.id > max_id) max_id = c.id;

        const char* name = get_str(o, "name");
        const char* company = get_str(o, "company");
        const char* email = get_str(o, "email");
        const char* phone = get_str(o, "phone");
        const char* status = get_str(o, "status");

        c.name = copy_string(name ? name : "");
        c.company = copy_string(company ? company : "");
        c.email = copy_string(email ? email : "");
        c.phone = copy_string(phone ? phone : "");
        c.status = copy_string(status ? status : "");

        if (!c.name || !c.company || !c.email || !c.phone || !c.status) {
            free_client(&c);
            return false;
        }

        out->data[out->count++] = c;
    }

    if (out->next_id <= max_id) out->next_id = max_id + 1;
    return true;
}

DataNode* deals_to_json(const DealList* dl) {
    int count = dl ? (int)dl->count : 0;
    int next_id = dl ? dl->next_id : 1;

    DataNode* root = doc_base("DEAL", count, next_id);
    if (!root) return NULL;

    DataNode* items = obj_get(root, "items");
    if (!items || items->type != NODE_ARRAY) { free_node(root); return NULL; }

    if (!dl) return root;

    for (size_t i = 0; i < dl->count; i++) {
        const Deal* d = &dl->data[i];

        DataNode* o = node_new(NODE_OBJECT);
        if (!o) { free_node(root); return NULL; }

        if (!obj_set(o, "id", node_new_number((double)d->id))) { free_node(o); free_node(root); return NULL; }
        if (!obj_set(o, "client_id", node_new_number((double)d->client_id))) { free_node(o); free_node(root); return NULL; }
        if (!obj_set(o, "amount", node_new_number(d->amount))) { free_node(o); free_node(root); return NULL; }
        if (!obj_set(o, "status", node_new_number((double)((int)d->status)))) { free_node(o); free_node(root); return NULL; }
        if (!obj_set(o, "title", node_new_string(d->title ? d->title : ""))) { free_node(o); free_node(root); return NULL; }
        if (!obj_set(o, "description", node_new_string(d->description ? d->description : ""))) { free_node(o); free_node(root); return NULL; }

        if (!arr_push(items, o)) { free_node(o); free_node(root); return NULL; }
    }

    return root;
}

bool json_to_deals(const DataNode* root, DealList* out) {
    if (!root || root->type != NODE_OBJECT) return false;
    if (!out) return false;

    const char* magic = get_str(root, "magic");
    if (!magic || strcmp(magic, "DEAL") != 0) return false;

    int version = 0;
    if (!get_int(root, "version", &version) || version != FILE_VERSION) return false;

    int next_id = 1;
    get_int(root, "next_id", &next_id);

    DataNode* items = obj_get((DataNode*)root, "items");
    if (!items || items->type != NODE_ARRAY) return false;

    free_deals_list(out);
    out->count = 0;
    out->capacity = 0;
    out->next_id = next_id > 0 ? next_id : 1;

    size_t n = arr_len(items);
    if (n == 0) return true;

    if (!ensure_deal(out, n)) return false;

    int max_id = 0;

    for (size_t i = 0; i < n; i++) {
        DataNode* o = arr_get(items, i);
        if (!o || o->type != NODE_OBJECT) continue;

        Deal d;
        memset(&d, 0, sizeof(d));

        int id = 0, client_id = 0, st = 0;
        double amount = 0.0;

        if (!get_int(o, "id", &id)) continue;
        if (!get_int(o, "client_id", &client_id)) continue;
        if (!get_double(o, "amount", &amount)) amount = 0.0;
        if (!get_int(o, "status", &st)) st = 0;

        d.id = id;
        d.client_id = client_id;
        d.amount = amount;
        d.status = (DealStatus)st;

        const char* title = get_str(o, "title");
        const char* desc = get_str(o, "description");

        d.title = copy_string(title ? title : "");
        d.description = copy_string(desc ? desc : "");

        if (!d.title || !d.description) {
            free_deal(&d);
            return false;
        }

        out->data[out->count++] = d;
        if (d.id > max_id) max_id = d.id;
    }

    if (out->next_id <= max_id) out->next_id = max_id + 1;
    return true;
}