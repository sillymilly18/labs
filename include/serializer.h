#pragma once
#include "parser.h"

char* serialize_node(const DataNode* node);
int save_file(const char* filename, const DataNode* root);