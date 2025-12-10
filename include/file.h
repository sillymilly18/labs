#pragma once

#include "client.h"
#include "deal.h"

bool save_clients(const ClientList *list, const char *filename);
bool load_clients(ClientList *list, const char *filename);

bool save_deals(const DealList *list, const char *filename);
bool load_deals(DealList *list, const char *filename);
