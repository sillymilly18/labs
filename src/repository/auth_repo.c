#include "auth.h"
#include <stdio.h>
#include <string.h>

int find_user(const char *users_filename, const char *username, User *out_user) {
    FILE *f = fopen(users_filename, "rb");
    if (!f) return 0;

    User u;
    while (fread(&u, sizeof(User), 1, f) == 1) {
        if (strcmp(u.username, username) == 0) {
            if (out_user) *out_user = u;
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

unsigned int simple_hash(const char *password, unsigned int salt) {
    unsigned int hash = salt;
    for (int i = 0; password[i] != '\0'; ++i) {
        hash = (hash << 3) | (hash >> 29);
        hash ^= (unsigned char)password[i];
    }
    return hash;
}