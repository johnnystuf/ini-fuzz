#ifndef INI_PARSER_H
#define INI_PARSER_H

#include <stddef.h>

/* Fixed bounds keep the parser allocation-free and easy to reason about
 * inside a fuzzing loop. */
#define INI_MAX_LINE        1024u
#define INI_MAX_SECTIONS      16u
#define INI_MAX_KEYS          64u
#define INI_MAX_SECTION_LEN   64u
#define INI_MAX_KEY_LEN      128u
#define INI_MAX_VALUE_LEN    256u

typedef struct {
    char section[INI_MAX_SECTION_LEN];
    char key[INI_MAX_KEY_LEN];
    char value[INI_MAX_VALUE_LEN];
} ini_entry;

typedef struct {
    ini_entry entries[INI_MAX_KEYS];
    size_t count;
} ini_config;

typedef enum {
    INI_OK           =  0,
    INI_ERR_SYNTAX   = -1,
    INI_ERR_TOO_LONG = -2,
    INI_ERR_OVERFLOW = -3
} ini_status;

/* Resets cfg to an empty configuration. */
void ini_config_init(ini_config *cfg);

/* Parses an INI document from a caller-owned buffer.
 * Returns INI_OK on success; on error cfg may hold a partial result. */
ini_status ini_parse(const char *data, size_t len, ini_config *cfg);

/* Looks up key in section (empty string means the top-level section).
 * Returns the value of the last matching entry, or NULL if absent. */
const char *ini_get(const ini_config *cfg, const char *section, const char *key);

const char *ini_status_str(ini_status status);

#endif /* INI_PARSER_H */
