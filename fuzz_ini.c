#include "ini_parser.h"

#include <stdint.h>
#include <stddef.h>
#include <string.h>

/* Post-conditions checked after every successful parse. A violation is a
 * parser bug, so trap immediately and let libFuzzer capture the input. */
static void check_invariants(const ini_config *cfg)
{
    size_t i;

    for (i = 0; i < cfg->count; i++) {
        const ini_entry *ent = &cfg->entries[i];

        if (memchr(ent->key, '\0', sizeof(ent->key)) == NULL)
            __builtin_trap();
        if (memchr(ent->value, '\0', sizeof(ent->value)) == NULL)
            __builtin_trap();
        if (memchr(ent->section, '\0', sizeof(ent->section)) == NULL)
            __builtin_trap();
        if (ini_get(cfg, ent->section, ent->key) == NULL)
            __builtin_trap();
    }
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    ini_config cfg;
    ini_status st = ini_parse((const char *)data, size, &cfg);

    if (st == INI_OK)
        check_invariants(&cfg);

    return 0;
}

#ifdef STANDALONE_MAIN
#include <stdio.h>
#include <stdlib.h>

static int run_file(const char *path)
{
    unsigned char *buf = NULL;
    size_t cap = 0, len = 0;
    FILE *fp;
    ini_config cfg;
    ini_status st;
    size_t i;

    fp = fopen(path, "rb");
    if (!fp) {
        perror(path);
        return 1;
    }
    for (;;) {
        size_t n;

        if (len == cap) {
            size_t ncap = cap ? cap * 2 : 4096;
            unsigned char *nbuf = realloc(buf, ncap);

            if (!nbuf) {
                free(buf);
                fclose(fp);
                return 1;
            }
            buf = nbuf;
            cap = ncap;
        }
        n = fread(buf + len, 1, cap - len, fp);
        len += n;
        if (n == 0)
            break;
    }
    fclose(fp);

    st = ini_parse((const char *)buf, len, &cfg);
    LLVMFuzzerTestOneInput(buf, len);
    printf("%s: %s (%zu entries)\n", path, ini_status_str(st), cfg.count);
    for (i = 0; i < cfg.count; i++) {
        const ini_entry *ent = &cfg.entries[i];

        printf("  [%s] %s=%s\n", ent->section, ent->key, ent->value);
    }
    free(buf);
    return 0;
}

int main(int argc, char **argv)
{
    int i;
    int rc = 0;

    if (argc < 2) {
        fprintf(stderr, "usage: %s FILE [FILE...]\n", argv[0]);
        return 2;
    }
    for (i = 1; i < argc; i++)
        rc |= run_file(argv[i]);
    return rc;
}
#endif /* STANDALONE_MAIN */
