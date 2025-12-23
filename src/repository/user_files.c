#include "user_files.h"
#include <stdio.h>

void get_user_clients_file(const char *username, char *out, int size) {
    snprintf(out, size, "clients_%s.json", username);
}

void get_user_deals_file(const char *username, char *out, int size) {
    snprintf(out, size, "deals_%s.json", username);
}