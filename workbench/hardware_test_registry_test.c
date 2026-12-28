#include <stdio.h>
#include "../components/diagnostics/hardware_test_registry.h"

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL:%d: %s\n", __LINE__, #x); return 1; } } while (0)

static int calls;
static hakios_hardware_test_result test_ok(void) { calls++; return HAKIOS_TEST_RAN; }
static hakios_hardware_test_result test_fail(void) { calls++; return HAKIOS_TEST_FAILED; }

int main(void)
{
    CHECK(HAKIOS_TEST_COUNT == 13);
    CHECK(hakios_hardware_test_name(HAKIOS_TEST_TOUCHSCREEN)[0] == 'T');
    CHECK(!hakios_hardware_test_available(HAKIOS_TEST_TOUCHSCREEN));
    CHECK(hakios_hardware_test_run(HAKIOS_TEST_TOUCHSCREEN) == HAKIOS_TEST_NOT_PORTED);
    CHECK(calls == 0); /* An unported test must never call hardware. */
    CHECK(!hakios_hardware_test_available((hakios_hardware_test_id)-1));
    CHECK(hakios_hardware_test_run((hakios_hardware_test_id)HAKIOS_TEST_COUNT) == HAKIOS_TEST_NOT_PORTED);
    CHECK(!hakios_hardware_test_register(HAKIOS_TEST_DISPLAY, 0));
    CHECK(hakios_hardware_test_register(HAKIOS_TEST_DISPLAY, test_ok));
    CHECK(hakios_hardware_test_available(HAKIOS_TEST_DISPLAY));
    CHECK(hakios_hardware_test_run(HAKIOS_TEST_DISPLAY) == HAKIOS_TEST_RAN);
    CHECK(calls == 1);
    CHECK(!hakios_hardware_test_register(HAKIOS_TEST_DISPLAY, test_fail));
    CHECK(hakios_hardware_test_run(HAKIOS_TEST_DISPLAY) == HAKIOS_TEST_RAN);
    CHECK(calls == 2);
    puts("hardware_test_registry: 13 checks, ok");
    return 0;
}
