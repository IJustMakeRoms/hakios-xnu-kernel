#ifndef HAKIOS_HARDWARE_TEST_REGISTRY_H
#define HAKIOS_HARDWARE_TEST_REGISTRY_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    HAKIOS_TEST_TOUCHSCREEN = 0,
    HAKIOS_TEST_DISPLAY,
    HAKIOS_TEST_AUDIO_OUTPUT,
    HAKIOS_TEST_MICROPHONE,
    HAKIOS_TEST_CHARGING,
    HAKIOS_TEST_BATTERY,
    HAKIOS_TEST_BLUETOOTH,
    HAKIOS_TEST_WIFI,
    HAKIOS_TEST_CAMERA,
    HAKIOS_TEST_STORAGE,
    HAKIOS_TEST_SENSORS,
    HAKIOS_TEST_VIBRATION,
    HAKIOS_TEST_BUTTONS,
    HAKIOS_TEST_COUNT
} hakios_hardware_test_id;

typedef enum {
    HAKIOS_TEST_NOT_PORTED = 0,
    HAKIOS_TEST_RAN,
    HAKIOS_TEST_FAILED
} hakios_hardware_test_result;

typedef hakios_hardware_test_result (*hakios_hardware_test_fn)(void);

/* Register only after the real device driver is initialised and safe to probe.
 * Registration is expected during boot, before the test-centre UI is opened. */
int hakios_hardware_test_register(hakios_hardware_test_id id,
                                  hakios_hardware_test_fn test);
int hakios_hardware_test_available(hakios_hardware_test_id id);
hakios_hardware_test_result hakios_hardware_test_run(hakios_hardware_test_id id);
const char *hakios_hardware_test_name(hakios_hardware_test_id id);

#ifdef __cplusplus
}
#endif
#endif
