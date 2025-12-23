#include "session.h"
#include "json_reader.h"
#include "json_writer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SESSION_FILE_VERSION 1

static const char *SESSION_FILE = "session.json";

static int write_doc_base(FILE *f) {
    if (fputc('{', f) == EOF) return 0;

    if (!json_write_key(f, "magic")) return 0;
    if (!json_write_escaped(f, "SESS")) return 0;
    if (fputc(',', f) == EOF) return 0;

    if (!json_write_key(f, "version")) return 0;
    if (fprintf(f, "%d", SESSION_FILE_VERSION) < 0) return 0;
    if (fputc(',', f) == EOF) return 0;

    return 1;
}

int save_session(const char *username) {
    FILE *f = fopen(SESSION_FILE, "wb");
    if (!f) return 0;

    if (!write_doc_base(f)) { fclose(f); return 0; }

    if (!json_write_key(f, "username")) { fclose(f); return 0; }
    if (!json_write_escaped(f, username ? username : "")) { fclose(f); return 0; }

    if (fputc('}', f) == EOF) { fclose(f); return 0; }

    fclose(f);
    return 1;
}

int load_session(char *username, size_t size) {
    if (!username || size == 0) return 0;
    username[0] = '\0';

    size_t sz = 0;
    char *buf = json_read_entire_file(SESSION_FILE, &sz);
    if (!buf) return 0;

    const char *p = buf;

    if (!json_expect_char(&p, '{')) { free(buf); return 0; }

    char magic[8] = {0};
    int version = 0;

    char *found_username = NULL;

    while (1) {
        json_skip_ws(&p);
        if (json_expect_char(&p, '}')) break;

        char *k = NULL;
        if (!json_obj_read_key(&p, &k)) {
            free(buf);
            free(found_username);
            return 0;
        }

        if (strcmp(k, "magic") == 0) {
            char *mv = NULL;
            if (!json_parse_string_raw(&p, &mv)) {
                free(k);
                free(buf);
                free(found_username);
                return 0;
            }
            strncpy(magic, mv, sizeof(magic) - 1);
            free(mv);
        } else if (strcmp(k, "version") == 0) {
            if (!json_parse_int_raw(&p, &version)) {
                free(k);
                free(buf);
                free(found_username);
                return 0;
            }
        } else if (strcmp(k, "username") == 0) {
            free(found_username);
            found_username = NULL;
            if (!json_parse_string_or_null(&p, &found_username)) {
                free(k);
                free(buf);
                return 0;
            }
        } else {
            if (!json_skip_value(&p)) {
                free(k);
                free(buf);
                free(found_username);
                return 0;
            }
        }

        free(k);

        json_skip_ws(&p);
        if (json_expect_char(&p, ',')) continue;
        if (json_expect_char(&p, '}')) break;

        free(buf);
        free(found_username);
        return 0;
    }

    free(buf);

    if (strcmp(magic, "SESS") != 0 || version != SESSION_FILE_VERSION) {
        free(found_username);
        return 0;
    }

    if (!found_username) return 0;

    snprintf(username, size, "%s", found_username);
    free(found_username);

    return 1;
}

int clear_session(void) {
    return remove(SESSION_FILE) == 0;
}