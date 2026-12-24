#include "../ini_parser.h"

#include <stdio.h>
#include <string.h>

static int failures = 0;

#define CHECK(cond) do {                                              \
    if (!(cond)) {                                                    \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        failures++;                                                   \
    }                                                                 \
} while (0)

static ini_status parse_str(const char *s, ini_config *cfg)
{
    return ini_parse(s, strlen(s), cfg);
}

static void test_sections_comments_and_trimming(void)
{
    const char *doc =
        "# global comment\n"
        "root = yes\n"
        "\n"
        "; another comment\n"
        "[server]   \n"
        "host = 127.0.0.1\n"
        "port = 8080\n"
        "\n"
        "[limits]\n"
        "max_connections =   128   \n"
        "empty =\n";
    ini_config cfg;

    CHECK(parse_str(doc, &cfg) == INI_OK);
    CHECK(cfg.count == 5);
    CHECK(strcmp(ini_get(&cfg, "", "root"), "yes") == 0);
    CHECK(strcmp(ini_get(&cfg, "server", "host"), "127.0.0.1") == 0);
    CHECK(strcmp(ini_get(&cfg, "server", "port"), "8080") == 0);
    CHECK(strcmp(ini_get(&cfg, "limits", "max_connections"), "128") == 0);
    CHECK(strcmp(ini_get(&cfg, "limits", "empty"), "") == 0);
    CHECK(ini_get(&cfg, "server", "missing") == NULL);
    CHECK(ini_get(&cfg, "missing", "host") == NULL);
}

static void test_crlf_and_missing_trailing_newline(void)
{
    const char *doc = "[net]\r\nkey = value\r\nlast = one";
    ini_config cfg;

    CHECK(parse_str(doc, &cfg) == INI_OK);
    CHECK(cfg.count == 2);
    CHECK(strcmp(ini_get(&cfg, "net", "key"), "value") == 0);
    CHECK(strcmp(ini_get(&cfg, "net", "last"), "one") == 0);
}

static void test_duplicate_keys_last_wins(void)
{
    const char *doc = "key = first\nkey = second\n";
    ini_config cfg;

    CHECK(parse_str(doc, &cfg) == INI_OK);
    CHECK(cfg.count == 2);
    CHECK(strcmp(ini_get(&cfg, "", "key"), "second") == 0);
}

static void test_syntax_errors(void)
{
    static const struct {
        const char *doc;
        ini_status want;
    } cases[] = {
        { "key_without_equals\n", INI_ERR_SYNTAX },
        { "[unterminated\n", INI_ERR_SYNTAX },
        { "[section] trailing\n", INI_ERR_SYNTAX },
        { "[]\n", INI_ERR_SYNTAX },
        { " = value\n", INI_ERR_SYNTAX },
        { "[a[b]]\n", INI_ERR_SYNTAX },
        { "[a]b]\n", INI_ERR_SYNTAX },
    };
    size_t i;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        ini_config cfg;

        CHECK(parse_str(cases[i].doc, &cfg) == cases[i].want);
    }
}

static void test_value_and_key_limits(void)
{
    char doc[2048];
    char value[INI_MAX_VALUE_LEN + 1];
    ini_config cfg;

    memset(value, 'a', INI_MAX_VALUE_LEN - 1);
    value[INI_MAX_VALUE_LEN - 1] = '\0';

    /* 255-byte value fits, 256-byte value overflows. */
    snprintf(doc, sizeof(doc), "k = %s\n", value);
    CHECK(parse_str(doc, &cfg) == INI_OK);
    CHECK(cfg.count == 1);
    CHECK(strcmp(ini_get(&cfg, "", "k"), value) == 0);

    value[INI_MAX_VALUE_LEN - 1] = 'b';
    value[INI_MAX_VALUE_LEN] = '\0';
    snprintf(doc, sizeof(doc), "k = %s\n", value);
    CHECK(parse_str(doc, &cfg) == INI_ERR_OVERFLOW);
}

static void test_key_length_limit(void)
{
    char doc[512];
    char key[INI_MAX_KEY_LEN + 1];
    ini_config cfg;

    memset(key, 'k', sizeof(key) - 1);
    key[INI_MAX_KEY_LEN - 1] = '\0';
    snprintf(doc, sizeof(doc), "%s = v\n", key);
    CHECK(parse_str(doc, &cfg) == INI_OK);
    CHECK(cfg.count == 1);
    CHECK(strcmp(ini_get(&cfg, "", key), "v") == 0);

    key[INI_MAX_KEY_LEN - 1] = 'k';
    key[INI_MAX_KEY_LEN] = '\0';
    snprintf(doc, sizeof(doc), "%s = v\n", key);
    CHECK(parse_str(doc, &cfg) == INI_ERR_OVERFLOW);
}

static void test_line_length_and_entry_capacity(void)
{
    char line[INI_MAX_LINE + 8];
    char doc[4096];
    ini_config cfg;
    size_t i, len;

    /* A blank line of INI_MAX_LINE bytes hits the line limit. */
    memset(line, ' ', INI_MAX_LINE);
    line[INI_MAX_LINE] = '\n';
    line[INI_MAX_LINE + 1] = '\0';
    CHECK(parse_str(line, &cfg) == INI_ERR_TOO_LONG);

    /* One byte shorter is accepted and skipped as blank. */
    memset(line, ' ', INI_MAX_LINE - 1);
    line[INI_MAX_LINE - 1] = '\n';
    line[INI_MAX_LINE] = '\0';
    CHECK(parse_str(line, &cfg) == INI_OK);
    CHECK(cfg.count == 0);

    /* Exactly INI_MAX_KEYS entries fit; one more overflows. */
    len = 0;
    for (i = 0; i < INI_MAX_KEYS; i++)
        len += (size_t)snprintf(doc + len, sizeof(doc) - len,
                                "k%zu = v%zu\n", i, i);
    CHECK(parse_str(doc, &cfg) == INI_OK);
    CHECK(cfg.count == INI_MAX_KEYS);

    len += (size_t)snprintf(doc + len, sizeof(doc) - len, "extra = 1\n");
    CHECK(parse_str(doc, &cfg) == INI_ERR_OVERFLOW);
    CHECK(cfg.count == INI_MAX_KEYS);
}

int main(void)
{
    test_sections_comments_and_trimming();
    test_crlf_and_missing_trailing_newline();
    test_duplicate_keys_last_wins();
    test_syntax_errors();
    test_value_and_key_limits();
    test_key_length_limit();
    test_line_length_and_entry_capacity();

    if (failures != 0) {
        fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    printf("all parser edge-case checks passed\n");
    return 0;
}
