/**
 * Removes secrets before an event leaves the process.
 */

#include "aivory/config.h"

#include <jansson.h>
#include <regex.h>
#include <stdlib.h>
#include <string.h>

#define HIDDEN "[hidden]"

static const char *SECRET_NAME =
    "pass(word|wd|phrase)?$|pwd|secret|token|api_?key|access_?key|private_?key|credential"
    "|authorization|cookie|session_?id|dsn$|connection_?string";

/* Group 1 stays before the hidden part, group "after" stays behind it. */
static const struct {
    const char *pattern;
    int flags;
    int after;
} SECRET_TEXT[] = {
    { "([a-z][a-z0-9+.-]*://[^[:space:]:/@]*:)[^[:space:]@/]+(@)", REG_ICASE, 2 },
    { "((^|[^A-Za-z0-9_])(bearer|basic)[[:space:]]+)[A-Za-z0-9._~+/=-]{8,}", REG_ICASE, 0 },
    { "((^|[^A-Za-z0-9_])(password|passwd|pwd|secret|token|api_?key)[\"']?[[:space:]]*[=:][[:space:]]*[\"']?)"
      "[^[:space:]\"'&,;}]+", REG_ICASE, 0 },
    { "(^|[^A-Za-z0-9_])eyJ[A-Za-z0-9_-]{8,}\\.[A-Za-z0-9_-]+\\.[A-Za-z0-9_-]*", 0, 0 },
    { "(^|[^A-Za-z0-9_])(sk|pk|rk|ghp|gho|ghs|glpat|xox[abpr]|aiv_mon|AKIA)[-_]?[A-Za-z0-9_-]{12,}", 0, 0 },
};

/* Appends n bytes. Frees the buffer and returns NULL when there is no memory. */
static char *append(char *out, size_t *len, const char *part, size_t n) {
    char *grown = out ? realloc(out, *len + n + 1) : NULL;
    if (!grown) {
        free(out);
        return NULL;
    }
    memcpy(grown + *len, part, n);
    *len += n;
    grown[*len] = '\0';
    return grown;
}

static char *replace_all(const char *text, const char *pattern, int flags, int after) {
    regex_t re;
    regmatch_t m[5];
    size_t len = 0;
    int eflags = 0;

    if (regcomp(&re, pattern, REG_EXTENDED | flags) != 0) return NULL;

    char *out = calloc(1, 1);
    while (out && regexec(&re, text, 5, m, eflags) == 0 && m[0].rm_eo > 0) {
        out = append(out, &len, text, m[1].rm_so >= 0 ? (size_t)m[1].rm_eo : (size_t)m[0].rm_so);
        out = append(out, &len, HIDDEN, strlen(HIDDEN));
        if (after) out = append(out, &len, text + m[after].rm_so, (size_t)(m[after].rm_eo - m[after].rm_so));
        text += m[0].rm_eo;
        eflags = REG_NOTBOL;
    }
    out = append(out, &len, text, strlen(text));

    regfree(&re);
    return out;
}

/* A private key block has no fixed end pattern, so it is cut out by hand. */
static void hide_private_keys(char *text) {
    char *begin = text;
    while ((begin = strstr(begin, "-----BEGIN ")) != NULL) {
        char *label = strstr(begin, "PRIVATE KEY-----");
        if (!label) return;
        char *end = strstr(label + 16, "PRIVATE KEY-----");
        char *rest = end ? end + 16 : begin + strlen(begin);
        if ((size_t)(rest - begin) < strlen(HIDDEN)) return;
        memcpy(begin, HIDDEN, strlen(HIDDEN));
        memmove(begin + strlen(HIDDEN), rest, strlen(rest) + 1);
        begin += strlen(HIDDEN);
    }
}

/* Returns a new string (free it), or NULL when there is no memory. */
char *aivory_scrub_text(const char *text) {
    char *current = strdup(text ? text : "");
    if (current) hide_private_keys(current);

    for (size_t i = 0; current && i < sizeof(SECRET_TEXT) / sizeof(SECRET_TEXT[0]); i++) {
        char *next = replace_all(current, SECRET_TEXT[i].pattern, SECRET_TEXT[i].flags, SECRET_TEXT[i].after);
        free(current);
        current = next;
    }
    return current;
}

static void scrub(json_t *value, const regex_t *names, int depth) {
    const char *key;
    json_t *item;
    size_t index;

    if (json_is_string(value)) {
        char *clean = aivory_scrub_text(json_string_value(value));
        if (!clean || json_string_set(value, clean) != 0) json_string_set(value, HIDDEN);
        free(clean);
    } else if (depth > 32) {
        return;
    } else if (json_is_array(value)) {
        json_array_foreach(value, index, item) scrub(item, names, depth + 1);
    } else if (json_is_object(value)) {
        json_object_foreach(value, key, item) {
            if (!json_is_null(item) && regexec(names, key, 0, NULL, 0) == 0) {
                json_object_set_new(value, key, json_string(HIDDEN));
            } else {
                scrub(item, names, depth + 1);
            }
        }
    }
}

/* Scrubs the value in place, by the names of the fields and by text patterns. */
void aivory_scrub_json(struct json_t *value) {
    regex_t names;
    if (regcomp(&names, SECRET_NAME, REG_EXTENDED | REG_ICASE | REG_NOSUB) != 0) return;
    scrub(value, &names, 0);
    regfree(&names);
}
