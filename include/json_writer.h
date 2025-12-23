#pragma once
#include <stdbool.h>
#include <stdio.h>

bool json_write_escaped(FILE *f, const char *s);
bool json_write_key(FILE *f, const char *k);

bool json_escape_to_buf(char **buf, size_t *len, size_t *cap, const char *s);