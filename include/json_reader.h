#pragma once

#include <stdbool.h>
#include <stddef.h>

void  json_skip_ws(const char **p);
bool  json_match_kw(const char **p, const char *kw);
bool  json_expect_char(const char **p, char c);

bool  json_parse_string_raw(const char **p, char **out);
bool  json_parse_int_raw(const char **p, int *out);
bool  json_parse_double_raw(const char **p, double *out);
bool  json_parse_string_or_null(const char **p, char **out);

char* json_read_entire_file(const char *filename, size_t *out_sz);

bool  json_obj_read_key(const char **p, char **key_out);
bool  json_skip_value(const char **p);