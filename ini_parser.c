#include "ini_parser.h"

#include <string.h>

static int is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' ||
           c == '\f' || c == '\v';
}

void ini_config_init(ini_config *cfg)
{
    if (!cfg)
        return;
    memset(cfg, 0, sizeof(*cfg));
    cfg->count = 0;
}

ini_status ini_parse(const char *data, size_t len, ini_config *cfg)
{
    char cur_section[INI_MAX_SECTION_LEN];
    size_t pos = 0;

    if (!data || !cfg)
        return INI_ERR_SYNTAX;

    ini_config_init(cfg);
    cur_section[0] = '\0';

    while (pos < len) {
        size_t start = pos;
        size_t end = pos;
        size_t s, e;

        while (end < len && data[end] != '\n')
            end++;

        if (end - start >= INI_MAX_LINE)
            return INI_ERR_TOO_LONG;

        s = start;
        e = end;
        while (s < e && is_space(data[s]))
            s++;
        while (e > s && is_space(data[e - 1]))
            e--;

        if (s < e && data[s] != '#' && data[s] != ';') {
            if (data[s] == '[') {
                size_t n;

                if (data[e - 1] != ']')
                    return INI_ERR_SYNTAX;
                n = e - s - 2;
                if (n == 0)
                    return INI_ERR_SYNTAX;
                if (n >= INI_MAX_SECTION_LEN)
                    return INI_ERR_OVERFLOW;
                if (memchr(data + s + 1, '[', n) != NULL ||
                    memchr(data + s + 1, ']', n) != NULL)
                    return INI_ERR_SYNTAX;
                memcpy(cur_section, data + s + 1, n);
                cur_section[n] = '\0';
            } else {
                size_t eq = s;
                size_t ks, ke, klen, vs, ve, vlen;
                ini_entry *ent;

                while (eq < e && data[eq] != '=')
                    eq++;
                if (eq == e)
                    return INI_ERR_SYNTAX;

                ks = s;
                ke = eq;
                while (ke > ks && is_space(data[ke - 1]))
                    ke--;
                if (ke == ks)
                    return INI_ERR_SYNTAX;

                klen = ke - ks;
                if (klen >= INI_MAX_KEY_LEN)
                    return INI_ERR_OVERFLOW;
                if (cfg->count >= INI_MAX_KEYS)
                    return INI_ERR_OVERFLOW;

                vs = eq + 1;
                ve = e;
                while (vs < ve && is_space(data[vs]))
                    vs++;
                vlen = ve - vs;
                if (vlen >= INI_MAX_VALUE_LEN)
                    return INI_ERR_OVERFLOW;

                ent = &cfg->entries[cfg->count++];
                memset(ent, 0, sizeof(*ent));
                memcpy(ent->section, cur_section, strlen(cur_section) + 1);
                memcpy(ent->key, data + ks, klen);
                ent->key[klen] = '\0';
                if (vlen > 0)
                    memcpy(ent->value, data + vs, vlen);
                ent->value[vlen] = '\0';
            }
        }

        pos = (end < len) ? end + 1 : end;
    }

    return INI_OK;
}

const char *ini_get(const ini_config *cfg, const char *section, const char *key)
{
    const char *found = NULL;
    size_t i;

    if (!cfg || !section || !key)
        return NULL;

    for (i = 0; i < cfg->count; i++) {
        const ini_entry *ent = &cfg->entries[i];

        if (strcmp(ent->section, section) == 0 &&
            strcmp(ent->key, key) == 0)
            found = ent->value;
    }
    return found;
}

const char *ini_status_str(ini_status status)
{
    switch (status) {
    case INI_OK:           return "ok";
    case INI_ERR_SYNTAX:   return "syntax error";
    case INI_ERR_TOO_LONG: return "line too long";
    case INI_ERR_OVERFLOW: return "capacity exceeded";
    }
    return "unknown";
}
