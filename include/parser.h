#pragma once
#include <stddef.h>

typedef enum {
    NODE_OBJECT,
    NODE_ARRAY,
    NODE_STRING,
    NODE_NUMBER,
    NODE_BOOLEAN,
    NODE_NULL
} NodeType;

typedef struct DataNode DataNode;

struct DataNode {
    NodeType type;
    char *key;
    union {
        char *string_value;
        double number_value;
        int boolean_value;
        struct {
            DataNode *child;
            size_t count;
        } container;
    } value;
    DataNode *next;
};

DataNode* parse_file(const char* filename);
DataNode* parse_string(const char* input);

void free_node(DataNode* n);

DataNode* obj_get(DataNode* obj, const char* key);
int obj_set(DataNode* obj, const char* key, DataNode* val);

int arr_push(DataNode* arr, DataNode* val);
DataNode* arr_get(DataNode* arr, size_t idx);
size_t arr_len(DataNode* arr);

DataNode* node_new(NodeType t);
DataNode* node_new_string(const char* s);
DataNode* node_new_number(double v);
DataNode* node_new_bool(int v);
DataNode* node_new_null(void);