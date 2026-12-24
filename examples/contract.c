/* App of the contract test (tests/contract in aivory-monitor). */
#include "aivory/monitor.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static void place_a(void) {
    const char *secret = getenv("CONTRACT_SECRET");
    char context[256];
    snprintf(context, sizeof(context), "{\"password\":\"%s\"}", secret ? secret : "");
    aivory_capture_error_with_context("contract-a", __FILE__, __LINE__, context);
}

static void place_b(void) {
    aivory_capture_error("contract-b", __FILE__, __LINE__);
}

int main(void) {
    aivory_config_t config = aivory_config_default();
    if (aivory_init(&config) != 0) return 1;
    usleep(1500000);
    place_a();
    place_b();
    abort();
}
