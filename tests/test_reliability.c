/* Checks for scrub, queue and flush. tests/run_reliability.py starts the hub. */

#include "aivory/monitor.h"
#include "aivory/config.h"

#include <jansson.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failed = 0;

static void check(const char *name, bool ok) {
    printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) failed = 1;
}

int main(void) {
    char *text = aivory_scrub_text("a password=hunter2 b Bearer hunter2hunter2 postgres://u:hunter2@h/db");
    check("secrets in text are removed", text && !strstr(text, "hunter2") && strstr(text, "@h/db"));
    free(text);

    json_t *context = json_pack("{s:s, s:{s:i}}", "apiKey", "hunter2", "db", "password", 1);
    aivory_scrub_json(context);
    char *dump = json_dumps(context, JSON_COMPACT);
    check("secrets by name are removed", dump && !strstr(dump, "hunter2") && strstr(dump, "\"password\":\"[hidden]\""));
    free(dump);
    json_decref(context);

    aivory_config_t config = aivory_config_default();
    config.api_key = "key";
    config.capture_signals = false;
    aivory_init(&config);

    aivory_set_context("{\"release\":\"r-77\"}");
    aivory_set_user("u-88", NULL, "name \"quoted\"");
    aivory_capture_error_with_context("outage \"quoted\"", __FILE__, __LINE__, "{\"password\":\"hunter2\"}");
    check("flush with a dead backend returns false in time", !aivory_flush(500));

    /* The hub starts now. */
    fflush(stdout);
    check("error during the outage is sent", aivory_flush(20000));

    aivory_shutdown();
    return failed;
}
