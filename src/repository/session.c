#include "session.h"
#include <stdio.h>
#include <string.h>

static const char *SESSION_FILE = "session.dat";

int save_session(const char *username) {
    FILE *f = fopen(SESSION_FILE, "wb");
    if (!f) return 0;
    fwrite(username, 1, strlen(username) + 1, f);
    fclose(f);
    return 1;
}

int load_session(char *username, size_t size) {
    FILE *f = fopen(SESSION_FILE, "rb");
    if (!f) return 0;

    fgets(username, (int)size, f);
    fclose(f);
    return 1;
}

int clear_session(void) {
    return remove(SESSION_FILE) == 0;
}
