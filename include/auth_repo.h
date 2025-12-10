#pragma once
#include "auth.h"

int find_user(const char *users_filename, const char *username, User *out_user);
unsigned int simple_hash(const char *password, unsigned int salt);