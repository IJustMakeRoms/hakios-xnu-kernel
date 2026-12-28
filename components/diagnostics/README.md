# HakiOS Hardware Test Centre

The UIKit view presents a selectable list of basic device checks: touchscreen,
display, audio output, microphone, charging, battery, Bluetooth, Wi-Fi, camera,
storage, sensors, vibration and physical buttons.

## Safe driver contract

The view does not access registers or guess that hardware exists. A device
driver registers a callback with `hakios_hardware_test_register()` only after
its own initialisation and only when its test path is safe. Selecting an
unregistered row displays **Driver not ported yet** and performs no action.
A registered callback returns `HAKIOS_TEST_RAN` or
`HAKIOS_TEST_FAILED`; it must perform a bounded, non-destructive diagnostic
and must not change charging limits, battery settings, radio state, storage
contents or other persistent device state.

Registration is expected during boot, before the UI is opened. The registry
rejects duplicate registrations and invalid IDs. The host test checks that
an unregistered selection never calls a device callback.

## SM-T510 status

No Exynos 7904 touchscreen, audio, charging/battery, Bluetooth, Wi-Fi, camera,
storage, sensor or vibration diagnostic callback is registered by this change.
Those rows remain selectable and report that their driver/test is not ported.
The Exynos display test-pattern emulator is a host utility, not a tablet
display driver, so it is not registered as a live display test.

## Integration

Add `HardwareTestCentreViewController.m` to the Settings/diagnostics app
target and present `HAKHardwareTestCentreViewController` from its Hardware
Tests entry. Each subsequently ported driver should register its own safe
callback; do not mark a test available merely because a device-tree entry
exists.
