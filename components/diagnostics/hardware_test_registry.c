#include "hardware_test_registry.h"

static hakios_hardware_test_fn tests[HAKIOS_TEST_COUNT];

static const char *const names[HAKIOS_TEST_COUNT] = {
    "Touchscreen", "Display", "Audio output", "Microphone",
    "Charging", "Battery", "Bluetooth", "Wi-Fi", "Camera",
    "Storage", "Sensors", "Vibration", "Buttons"
};

int
hakios_hardware_test_register(hakios_hardware_test_id id,
                              hakios_hardware_test_fn test)
{
    if ((unsigned)id >= HAKIOS_TEST_COUNT || test == 0 || tests[id] != 0) {
        return 0;
    }
    tests[id] = test;
    return 1;
}

int
hakios_hardware_test_available(hakios_hardware_test_id id)
{
    return (unsigned)id < HAKIOS_TEST_COUNT && tests[id] != 0;
}

hakios_hardware_test_result
hakios_hardware_test_run(hakios_hardware_test_id id)
{
    if (!hakios_hardware_test_available(id)) {
        return HAKIOS_TEST_NOT_PORTED;
    }
    return tests[id]();
}

const char *
hakios_hardware_test_name(hakios_hardware_test_id id)
{
    return (unsigned)id < HAKIOS_TEST_COUNT ? names[id] : "Unknown test";
}
