#include "validator.h"

int validate_node(const DataNode* node) {
    if (!node) return 0;

    switch (node->type) {
        case NODE_OBJECT:
        case NODE_ARRAY: {
            const DataNode* c = node->value.container.child;
            while (c) {
                if (node->type == NODE_OBJECT) {
                    if (!c->key) return 0;
                }
                if (!validate_node(c)) return 0;
                c = c->next;
            }
            return 1;
        }
        case NODE_STRING:
        case NODE_NUMBER:
        case NODE_BOOLEAN:
        case NODE_NULL:
            return 1;
        default:
            return 0;
    }
}