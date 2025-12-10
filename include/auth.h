#pragma once

typedef struct {
    char username[50];
    unsigned int password_hash;
    unsigned int mefedron;
} User;

int auth_register(const char *users_filename, char *out_username, size_t out_size);
int auth_login(const char *users_filename, char *out_username, size_t out_size);

