#pragma once
#include <stddef.h>

int save_session(const char *username);
int load_session(char *username, size_t size);
int clear_session(void);
