#import "HardwareTestCentreViewController.h"
#import "hardware_test_registry.h"

@interface HAKHardwareTestCentreViewController ()
@property(nonatomic, strong) NSMutableArray<NSString *> *manualResults;
@end

@implementation HAKHardwareTestCentreViewController

- (void)viewDidLoad {
    [super viewDidLoad];
    self.title = @"Hardware Test Centre";
    self.tableView.rowHeight = 66.0;
    self.tableView.backgroundColor = [UIColor systemGroupedBackgroundColor];
    self.tableView.tableFooterView = [UIView new];

    self.manualResults = [NSMutableArray arrayWithCapacity:HAKIOS_TEST_COUNT];
    for (NSInteger i = 0; i < HAKIOS_TEST_COUNT; i++) {
        [self.manualResults addObject:@"Not tested"];
    }
}

- (NSString *)instructionsForTest:(hakios_hardware_test_id)test {
    switch (test) {
        case HAKIOS_TEST_TOUCHSCREEN:
            return @"Touch test: tap each corner, then the centre. Slowly drag a finger across the screen and check for missed or stuck touch areas. This is a visual/manual check; no touch-driver diagnostic is run.";
        case HAKIOS_TEST_DISPLAY:
            return @"Display test: look for flicker, lines, dead areas, unusual colours, or image retention. Change screen brightness if the normal system controls are available. No display registers are accessed.";
        case HAKIOS_TEST_AUDIO_OUTPUT:
            return @"Bluetooth audio test: connect your JBL or another Bluetooth headset using the system Bluetooth controls, play a familiar sound, and check that audio is clear and comes from the headset. This checks wireless audio only.";
        case HAKIOS_TEST_MICROPHONE:
            return @"Microphone test: if a supported recording app is available, make a short recording, play it back, and check that your voice is audible. The test centre does not secretly record audio.";
        case HAKIOS_TEST_CHARGING:
            return @"Charging test: connect a compatible charger and cable. Check whether the system shows a charging indicator and whether the battery level changes after a few minutes. Do not use damaged cables or connectors.";
        case HAKIOS_TEST_BATTERY:
            return @"Battery test: check the system battery percentage and status, then compare it again after normal use. This is a user observation, not a battery-health measurement.";
        case HAKIOS_TEST_BLUETOOTH:
            return @"Bluetooth test: open system Bluetooth settings, switch Bluetooth on, and check whether a known nearby device can be found and connected. Do not pair with an unfamiliar device.";
        case HAKIOS_TEST_WIFI:
            return @"Wi-Fi test: open system Wi-Fi settings, enable Wi-Fi, connect to a network you trust, and check whether a webpage loads. The test centre does not scan networks itself.";
        case HAKIOS_TEST_CAMERA:
            return @"Camera test: if a camera app is available, open it and check whether the preview appears and the front/rear cameras work. Take a test photo only if you want to. No camera capture is started by this screen.";
        case HAKIOS_TEST_STORAGE:
            return @"Storage test: check whether the system reports internal storage and whether you can create and open a harmless test file in your own files app. Do not delete system files.";
        case HAKIOS_TEST_SENSORS:
            return @"Sensors test: if the system exposes sensor readouts, gently rotate the tablet and check whether orientation changes are detected. Keep the tablet secure and do not shake or drop it.";
        case HAKIOS_TEST_VIBRATION:
            return @"Vibration test: if the system has a vibration setting or a supported app can request haptics, check whether the tablet responds. If it has no vibration motor, choose Can't test.";
        case HAKIOS_TEST_BUTTONS:
            return @"Buttons test: gently press the physical power and volume buttons once each and check whether the expected system response appears. Do not force or repeatedly press a stuck button.";
        default:
            return @"Follow the on-screen instructions and report only what you personally observed.";
    }
}

- (NSInteger)tableView:(UITableView *)tableView numberOfRowsInSection:(NSInteger)section {
    (void)tableView; (void)section;
    return HAKIOS_TEST_COUNT;
}

- (UITableViewCell *)tableView:(UITableView *)tableView
         cellForRowAtIndexPath:(NSIndexPath *)indexPath {
    static NSString *reuse = @"HardwareTest";
    UITableViewCell *cell = [tableView dequeueReusableCellWithIdentifier:reuse];
    if (!cell) {
        cell = [[UITableViewCell alloc] initWithStyle:UITableViewCellStyleSubtitle
                                      reuseIdentifier:reuse];
        cell.accessoryType = UITableViewCellAccessoryDisclosureIndicator;
    }

    hakios_hardware_test_id test = (hakios_hardware_test_id)indexPath.row;
    BOOL available = hakios_hardware_test_available(test);
    cell.textLabel.text = [NSString stringWithUTF8String:hakios_hardware_test_name(test)];
    NSString *driverState = available ? @"Driver check available" : @"Assisted driver check not ported";
    cell.detailTextLabel.text = [NSString stringWithFormat:@"%@ · Manual: %@",
                                 driverState, self.manualResults[indexPath.row]];
    cell.detailTextLabel.textColor = [UIColor secondaryLabelColor];
    cell.selectionStyle = UITableViewCellSelectionStyleDefault;
    return cell;
}

- (void)recordManualResult:(NSString *)result forTest:(hakios_hardware_test_id)test {
    self.manualResults[(NSUInteger)test] = result;
    [self.tableView reloadRowsAtIndexPaths:@[[NSIndexPath indexPathForRow:(NSInteger)test
                                                               inSection:0]]
                          withRowAnimation:UITableViewRowAnimationAutomatic];
}

- (void)showTest:(hakios_hardware_test_id)test {
    NSString *name = [NSString stringWithUTF8String:hakios_hardware_test_name(test)];
    BOOL driverAvailable = hakios_hardware_test_available(test);
    NSString *driverNote = driverAvailable
        ? @"\n\nA driver-assisted check is registered. You can run it separately."
        : @"\n\nThe driver-assisted check is not ported. This screen will not activate that hardware. You can still perform the manual observation above and report what you saw.";
    NSString *message = [[self instructionsForTest:test] stringByAppendingString:driverNote];

    UIAlertController *sheet = [UIAlertController alertControllerWithTitle:name
        message:message preferredStyle:UIAlertControllerStyleAlert];

    [sheet addAction:[UIAlertAction actionWithTitle:@"I passed"
        style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *action) {
            [self recordManualResult:@"User reported pass" forTest:test];
        }]];
    [sheet addAction:[UIAlertAction actionWithTitle:@"I failed"
        style:UIAlertActionStyleDestructive handler:^(__unused UIAlertAction *action) {
            [self recordManualResult:@"User reported fail" forTest:test];
        }]];
    [sheet addAction:[UIAlertAction actionWithTitle:@"Can't test"
        style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *action) {
            [self recordManualResult:@"Not testable" forTest:test];
        }]];

    if (driverAvailable) {
        [sheet addAction:[UIAlertAction actionWithTitle:@"Run driver check"
            style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *action) {
                hakios_hardware_test_result result = hakios_hardware_test_run(test);
                NSString *status = result == HAKIOS_TEST_RAN ? @"Driver check completed."
                    : result == HAKIOS_TEST_FAILED ? @"Driver reported a failure."
                    : @"Driver check unavailable. No hardware action was performed.";
                UIAlertController *resultAlert = [UIAlertController
                    alertControllerWithTitle:name message:status
                    preferredStyle:UIAlertControllerStyleAlert];
                [resultAlert addAction:[UIAlertAction actionWithTitle:@"OK"
                    style:UIAlertActionStyleDefault handler:nil]];
                [self presentViewController:resultAlert animated:YES completion:nil];
            }]];
    }

    [sheet addAction:[UIAlertAction actionWithTitle:@"Cancel"
        style:UIAlertActionStyleCancel handler:nil]];
    [self presentViewController:sheet animated:YES completion:nil];
}

- (void)tableView:(UITableView *)tableView didSelectRowAtIndexPath:(NSIndexPath *)indexPath {
    [tableView deselectRowAtIndexPath:indexPath animated:YES];
    [self showTest:(hakios_hardware_test_id)indexPath.row];
}

@end
