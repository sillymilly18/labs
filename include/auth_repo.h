#pragma once
#include "auth.h"

int find_user(const char *users_filename, const char *username, User *out_user);
int add_user(const char *users_filename, const User *u);