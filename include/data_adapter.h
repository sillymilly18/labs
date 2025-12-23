#pragma once
#include <stdbool.h>
#include "parser.h"
#include "client.h"
#include "deal.h"

DataNode* clients_to_json(const ClientList* list);
bool json_to_clients(const DataNode* root, ClientList* out);

DataNode* deals_to_json(const DealList* dl);
bool json_to_deals(const DataNode* root, DealList* out);