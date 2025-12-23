#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "deal.h"
#include "client.h"

#include "json_reader.h"
#include "json_writer.h"

#define FILE_VERSION 1

static bool parse_client_item(const char **p, Client *out, int *max_id) {
    if (!json_expect_char(p, '{')) return false;

    Client c;
    memset(&c, 0, sizeof(c));

    int got_id = 0;
    int id_val = 0;

    char *name = NULL, *company = NULL, *email = NULL, *phone = NULL, *status = NULL;

    json_skip_ws(p);
    if (json_expect_char(p, '}')) return false;

    while (1) {
        char *k = NULL;
        if (!json_obj_read_key(p, &k)) goto fail;

        if (strcmp(k, "id") == 0) {
            if (!json_parse_int_raw(p, &id_val)) { free(k); goto fail; }
            got_id = 1;
        } else if (strcmp(k, "name") == 0) {
            if (!json_parse_string_or_null(p, &name)) { free(k); goto fail; }
        } else if (strcmp(k, "company") == 0) {
            if (!json_parse_string_or_null(p, &company)) { free(k); goto fail; }
        } else if (strcmp(k, "email") == 0) {
            if (!json_parse_string_or_null(p, &email)) { free(k); goto fail; }
        } else if (strcmp(k, "phone") == 0) {
            if (!json_parse_string_or_null(p, &phone)) { free(k); goto fail; }
        } else if (strcmp(k, "status") == 0) {
            if (!json_parse_string_or_null(p, &status)) { free(k); goto fail; }
        } else {
            if (!json_skip_value(p)) { free(k); goto fail; }
        }

        free(k);

        json_skip_ws(p);
        if (json_expect_char(p, ',')) continue;
        if (json_expect_char(p, '}')) break;
        goto fail;
    }

    if (!got_id) goto fail;

    c.id = id_val;
    c.name = name;
    c.company = company;
    c.email = email;
    c.phone = phone;
    c.status = status;

    if (max_id && c.id > *max_id) *max_id = c.id;

    *out = c;
    return true;

fail:
    free(name); free(company); free(email); free(phone); free(status);
    return false;
}

bool save_clients(const ClientList *list, const char *filename) {
    FILE *f = fopen(filename, "wb");
    if (!f) return false;

    if (fputc('{', f) == EOF) { fclose(f); return false; }

    if (!json_write_key(f, "magic")) { fclose(f); return false; }
    if (!json_write_escaped(f, "CLNT")) { fclose(f); return false; }
    if (fputc(',', f) == EOF) { fclose(f); return false; }

    if (!json_write_key(f, "version")) { fclose(f); return false; }
    if (fprintf(f, "%d", FILE_VERSION) < 0) { fclose(f); return false; }
    if (fputc(',', f) == EOF) { fclose(f); return false; }

    if (!json_write_key(f, "count")) { fclose(f); return false; }
    if (fprintf(f, "%u", (unsigned int)list->count) < 0) { fclose(f); return false; }
    if (fputc(',', f) == EOF) { fclose(f); return false; }

    if (!json_write_key(f, "next_id")) { fclose(f); return false; }
    if (fprintf(f, "%d", list->next_id) < 0) { fclose(f); return false; }
    if (fputc(',', f) == EOF) { fclose(f); return false; }

    if (!json_write_key(f, "items")) { fclose(f); return false; }
    if (fputc('[', f) == EOF) { fclose(f); return false; }

    for (size_t i = 0; i < list->count; i++) {
        const Client *c = &list->data[i];
        if (i > 0) if (fputc(',', f) == EOF) { fclose(f); return false; }

        if (fputc('{', f) == EOF) { fclose(f); return false; }

        if (!json_write_key(f, "id")) { fclose(f); return false; }
        if (fprintf(f, "%d", c->id) < 0) { fclose(f); return false; }
        if (fputc(',', f) == EOF) { fclose(f); return false; }

        if (!json_write_key(f, "name")) { fclose(f); return false; }
        if (!json_write_escaped(f, c->name ? c->name : "")) { fclose(f); return false; }
        if (fputc(',', f) == EOF) { fclose(f); return false; }

        if (!json_write_key(f, "company")) { fclose(f); return false; }
        if (!json_write_escaped(f, c->company ? c->company : "")) { fclose(f); return false; }
        if (fputc(',', f) == EOF) { fclose(f); return false; }

        if (!json_write_key(f, "email")) { fclose(f); return false; }
        if (!json_write_escaped(f, c->email ? c->email : "")) { fclose(f); return false; }
        if (fputc(',', f) == EOF) { fclose(f); return false; }

        if (!json_write_key(f, "phone")) { fclose(f); return false; }
        if (!json_write_escaped(f, c->phone ? c->phone : "")) { fclose(f); return false; }
        if (fputc(',', f) == EOF) { fclose(f); return false; }

        if (!json_write_key(f, "status")) { fclose(f); return false; }
        if (!json_write_escaped(f, c->status ? c->status : "")) { fclose(f); return false; }

        if (fputc('}', f) == EOF) { fclose(f); return false; }
    }

    if (fputc(']', f) == EOF) { fclose(f); return false; }
    if (fputc('}', f) == EOF) { fclose(f); return false; }

    fclose(f);
    return true;
}

bool load_clients(ClientList *list, const char *filename) {
    size_t sz = 0;
    char *buf = json_read_entire_file(filename, &sz);
    if (!buf) return false;

    const char *p = buf;
    if (!json_expect_char(&p, '{')) { free(buf); return false; }

    char magic[8] = {0};
    int version = 0;
    int count = -1;
    int next_id = 0;

    ClientList tmp;
    memset(&tmp, 0, sizeof(tmp));
    tmp.next_id = 1;

    int max_id = 0;

    while (1) {
        json_skip_ws(&p);
        if (json_expect_char(&p, '}')) break;

        char *k = NULL;
        if (!json_obj_read_key(&p, &k)) { free(buf); return false; }

        if (strcmp(k, "magic") == 0) {
            char *mv = NULL;
            if (!json_parse_string_raw(&p, &mv)) { free(k); free(buf); return false; }
            strncpy(magic, mv, sizeof(magic)-1);
            free(mv);
        } else if (strcmp(k, "version") == 0) {
            if (!json_parse_int_raw(&p, &version)) { free(k); free(buf); return false; }
        } else if (strcmp(k, "count") == 0) {
            if (!json_parse_int_raw(&p, &count)) { free(k); free(buf); return false; }
        } else if (strcmp(k, "next_id") == 0) {
            if (!json_parse_int_raw(&p, &next_id)) { free(k); free(buf); return false; }
        } else if (strcmp(k, "items") == 0) {
            if (!json_expect_char(&p, '[')) { free(k); free(buf); return false; }

            json_skip_ws(&p);
            if (json_expect_char(&p, ']')) {
                // empty
            } else {
                while (1) {
                    Client c;
                    memset(&c, 0, sizeof(c));

                    if (!parse_client_item(&p, &c, &max_id)) { free(k); free(buf); free_clients_list(&tmp); return false; }

                    if (!ensure_client_list_capacity(&tmp, tmp.count + 1)) {
                        free(k); free(buf); free_client(&c); free_clients_list(&tmp); return false;
                    }
                    tmp.data[tmp.count++] = c;

                    json_skip_ws(&p);
                    if (json_expect_char(&p, ',')) continue;
                    if (json_expect_char(&p, ']')) break;

                    free(k); free(buf); free_clients_list(&tmp);
                    return false;
                }
            }
        } else {
            if (!json_skip_value(&p)) { free(k); free(buf); return false; }
        }

        free(k);

        json_skip_ws(&p);
        if (json_expect_char(&p, ',')) continue;
        if (json_expect_char(&p, '}')) break;

        free(buf);
        free_clients_list(&tmp);
        return false;
    }

    free(buf);

    if (strcmp(magic, "CLNT") != 0 || version != FILE_VERSION) {
        free_clients_list(&tmp);
        return false;
    }

    free_clients_list(list);
    *list = tmp;

    if (next_id > 0) list->next_id = next_id;
    else list->next_id = max_id + 1;

    (void)count;
    return true;
}

static bool parse_deal_item(const char **p, Deal *out, int *max_id) {
    if (!json_expect_char(p, '{')) return false;

    Deal d;
    memset(&d, 0, sizeof(d));

    int got_id = 0, got_client = 0, got_amount = 0, got_status = 0;
    int id_val = 0, client_val = 0, status_val = 0;
    double amount_val = 0.0;
    char *title = NULL, *description = NULL;

    json_skip_ws(p);
    if (json_expect_char(p, '}')) return false;

    while (1) {
        char *k = NULL;
        if (!json_obj_read_key(p, &k)) goto fail;

        if (strcmp(k, "id") == 0) {
            if (!json_parse_int_raw(p, &id_val)) { free(k); goto fail; }
            got_id = 1;
        } else if (strcmp(k, "client_id") == 0) {
            if (!json_parse_int_raw(p, &client_val)) { free(k); goto fail; }
            got_client = 1;
        } else if (strcmp(k, "amount") == 0) {
            if (!json_parse_double_raw(p, &amount_val)) { free(k); goto fail; }
            got_amount = 1;
        } else if (strcmp(k, "status") == 0) {
            if (!json_parse_int_raw(p, &status_val)) { free(k); goto fail; }
            got_status = 1;
        } else if (strcmp(k, "title") == 0) {
            if (!json_parse_string_or_null(p, &title)) { free(k); goto fail; }
        } else if (strcmp(k, "description") == 0) {
            if (!json_parse_string_or_null(p, &description)) { free(k); goto fail; }
        } else {
            if (!json_skip_value(p)) { free(k); goto fail; }
        }

        free(k);

        json_skip_ws(p);
        if (json_expect_char(p, ',')) continue;
        if (json_expect_char(p, '}')) break;
        goto fail;
    }

    if (!got_id || !got_client || !got_amount || !got_status) goto fail;

    d.id = id_val;
    d.client_id = client_val;
    d.amount = amount_val;
    d.status = (DealStatus)status_val;
    d.title = title;
    d.description = description;

    if (max_id && d.id > *max_id) *max_id = d.id;

    *out = d;
    return true;

fail:
    free(title); free(description);
    return false;
}

bool save_deals(const DealList *dl, const char *filename) {
    FILE *f = fopen(filename, "wb");
    if (!f) return false;

    if (fputc('{', f) == EOF) { fclose(f); return false; }

    if (!json_write_key(f, "magic")) { fclose(f); return false; }
    if (!json_write_escaped(f, "DEAL")) { fclose(f); return false; }
    if (fputc(',', f) == EOF) { fclose(f); return false; }

    if (!json_write_key(f, "version")) { fclose(f); return false; }
    if (fprintf(f, "%d", FILE_VERSION) < 0) { fclose(f); return false; }
    if (fputc(',', f) == EOF) { fclose(f); return false; }

    if (!json_write_key(f, "count")) { fclose(f); return false; }
    if (fprintf(f, "%u", (unsigned int)dl->count) < 0) { fclose(f); return false; }
    if (fputc(',', f) == EOF) { fclose(f); return false; }

    if (!json_write_key(f, "next_id")) { fclose(f); return false; }
    if (fprintf(f, "%d", dl->next_id) < 0) { fclose(f); return false; }
    if (fputc(',', f) == EOF) { fclose(f); return false; }

    if (!json_write_key(f, "items")) { fclose(f); return false; }
    if (fputc('[', f) == EOF) { fclose(f); return false; }

    for (size_t i = 0; i < dl->count; i++) {
        const Deal *d = &dl->data[i];
        if (i > 0) if (fputc(',', f) == EOF) { fclose(f); return false; }

        if (fputc('{', f) == EOF) { fclose(f); return false; }

        if (!json_write_key(f, "id")) { fclose(f); return false; }
        if (fprintf(f, "%d", d->id) < 0) { fclose(f); return false; }
        if (fputc(',', f) == EOF) { fclose(f); return false; }

        if (!json_write_key(f, "client_id")) { fclose(f); return false; }
        if (fprintf(f, "%d", d->client_id) < 0) { fclose(f); return false; }
        if (fputc(',', f) == EOF) { fclose(f); return false; }

        if (!json_write_key(f, "amount")) { fclose(f); return false; }
        if (fprintf(f, "%.17g", d->amount) < 0) { fclose(f); return false; }
        if (fputc(',', f) == EOF) { fclose(f); return false; }

        if (!json_write_key(f, "status")) { fclose(f); return false; }
        if (fprintf(f, "%d", (int)d->status) < 0) { fclose(f); return false; }
        if (fputc(',', f) == EOF) { fclose(f); return false; }

        if (!json_write_key(f, "title")) { fclose(f); return false; }
        if (!json_write_escaped(f, d->title ? d->title : "")) { fclose(f); return false; }
        if (fputc(',', f) == EOF) { fclose(f); return false; }

        if (!json_write_key(f, "description")) { fclose(f); return false; }
        if (!json_write_escaped(f, d->description ? d->description : "")) { fclose(f); return false; }

        if (fputc('}', f) == EOF) { fclose(f); return false; }
    }

    if (fputc(']', f) == EOF) { fclose(f); return false; }
    if (fputc('}', f) == EOF) { fclose(f); return false; }

    fclose(f);
    return true;
}

bool load_deals(DealList *dl, const char *filename) {
    size_t sz = 0;
    char *buf = json_read_entire_file(filename, &sz);
    if (!buf) return false;

    const char *p = buf;
    if (!json_expect_char(&p, '{')) { free(buf); return false; }

    char magic[8] = {0};
    int version = 0;
    int count = -1;
    int next_id = 0;

    DealList tmp;
    memset(&tmp, 0, sizeof(tmp));
    tmp.next_id = 1;

    int max_id = 0;

    while (1) {
        json_skip_ws(&p);
        if (json_expect_char(&p, '}')) break;

        char *k = NULL;
        if (!json_obj_read_key(&p, &k)) { free(buf); return false; }

        if (strcmp(k, "magic") == 0) {
            char *mv = NULL;
            if (!json_parse_string_raw(&p, &mv)) { free(k); free(buf); return false; }
            strncpy(magic, mv, sizeof(magic)-1);
            free(mv);
        } else if (strcmp(k, "version") == 0) {
            if (!json_parse_int_raw(&p, &version)) { free(k); free(buf); return false; }
        } else if (strcmp(k, "count") == 0) {
            if (!json_parse_int_raw(&p, &count)) { free(k); free(buf); return false; }
        } else if (strcmp(k, "next_id") == 0) {
            if (!json_parse_int_raw(&p, &next_id)) { free(k); free(buf); return false; }
        } else if (strcmp(k, "items") == 0) {
            if (!json_expect_char(&p, '[')) { free(k); free(buf); return false; }

            json_skip_ws(&p);
            if (json_expect_char(&p, ']')) {
                // empty
            } else {
                while (1) {
                    Deal d;
                    memset(&d, 0, sizeof(d));

                    if (!parse_deal_item(&p, &d, &max_id)) { free(k); free(buf); free_deals_list(&tmp); return false; }

                    if (!ensure_deal_list_capacity(&tmp, tmp.count + 1)) {
                        free(k); free(buf); free_deal(&d); free_deals_list(&tmp); return false;
                    }
                    tmp.data[tmp.count++] = d;

                    json_skip_ws(&p);
                    if (json_expect_char(&p, ',')) continue;
                    if (json_expect_char(&p, ']')) break;

                    free(k); free(buf); free_deals_list(&tmp);
                    return false;
                }
            }
        } else {
            if (!json_skip_value(&p)) { free(k); free(buf); return false; }
        }

        free(k);

        json_skip_ws(&p);
        if (json_expect_char(&p, ',')) continue;
        if (json_expect_char(&p, '}')) break;

        free(buf);
        free_deals_list(&tmp);
        return false;
    }

    free(buf);

    if (strcmp(magic, "DEAL") != 0 || version != FILE_VERSION) {
        free_deals_list(&tmp);
        return false;
    }

    free_deals_list(dl);
    *dl = tmp;

    if (next_id > 0) dl->next_id = next_id;
    else dl->next_id = max_id + 1;

    (void)count;
    return true;
}