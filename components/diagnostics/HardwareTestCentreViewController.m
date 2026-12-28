#import <UIKit/UIKit.h>
#import "hardware_test_registry.h"

/* A selectable test remains visible even when its device driver is not ported.
 * This view never probes hardware itself: only a registered driver callback can run. */
@interface HAKHardwareTestCentreViewController : UITableViewController
@end

@implementation HAKHardwareTestCentreViewController

- (void)viewDidLoad {
    [super viewDidLoad];
    self.title = @"Hardware Test Centre";
    self.tableView.rowHeight = 62.0;
    self.tableView.backgroundColor = [UIColor systemGroupedBackgroundColor];
    self.tableView.tableFooterView = [UIView new];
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
    cell.detailTextLabel.text = available ? @"Ready to test" : @"Driver not ported yet";
    cell.detailTextLabel.textColor = available ? [UIColor secondaryLabelColor]
                                                : [UIColor tertiaryLabelColor];
    cell.selectionStyle = UITableViewCellSelectionStyledefault;
    return cell;
}

- (void)tableView:(UITableView *)tableView didSelectRowAtIndexPath:(NSIndexPath *)indexPath {
    [tableView deselectRowAtIndexPath:indexPath animated:YES];
    hakios_hardware_test_id test = (hakios_hardware_test_id)indexPath.row;
    NSString *name = [NSString stringWithUTF8String:hakios_hardware_test_name(test)];

    if (!hakios_hardware_test_available(test)) {
        UIAlertController *alert = [UIAlertController
            alertControllerWithTitle:name
            message:@"This test is selectable, but its hardware driver has not been ported. No hardware action was performed."
            preferredStyle:UIAlertControllerStyleAlert];
        [alert addAction:[UIAlertAction actionWithTitle:@"OK"
                                                  style:UIAlertActionStyledefault
                                                handler:nil]];
        [self presentViewController:alert animated:YES completion:nil];
        return;
    }

    hakios_hardware_test_result result = hakios_hardware_test_run(test);
    NSString *message = result == HAKIOS_TEST_RAN ? @"Test action completed."
                      : result == HAKIOS_TEST_FAILED ? @"The driver reported a test failure."
                      : @"The driver is not available. No hardware action was performed.";
    UIAlertController *alert = [UIAlertController alertControllerWithTitle:name
        message:message preferredStyle:UIAlertControllerStyleAlert];
    [alert addAction:[UIAlertAction actionWithTitle:@"OK"
        style:UIAlertActionStyledefault handler:nil]];
    [self presentViewController:alert animated:YES completion:nil];
    [self.tableView reloadData];
}

@end
