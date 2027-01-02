/* SPDX-License-Identifier: APSL-2.0 */
/* Minimal UEFI ABI definitions for the x86-64 HakiOS PC loader. */
#ifndef HAKIOS_X86_EFI_H
#define HAKIOS_X86_EFI_H
#include <stdint.h>
#if defined(__clang__) || defined(__GNUC__)
#define EFIAPI __attribute__((ms_abi))
#else
#define EFIAPI
#endif
typedef uint64_t efi_status;
typedef void *efi_handle;
typedef uint16_t efi_char16;
typedef struct { uint64_t signature; uint32_t revision, header_size, crc32, reserved; } efi_table_header;
struct efi_text_output {
 void *reset;
 efi_status (EFIAPI *output_string)(struct efi_text_output *, const efi_char16 *);
 void *test_string, *query_mode, *set_mode, *set_attribute, *clear_screen;
 void *set_cursor_position, *enable_cursor, *mode;
};
typedef struct {
 efi_table_header hdr;
 void *raise_tpl, *restore_tpl, *allocate_pages, *free_pages, *get_memory_map;
 void *allocate_pool, *free_pool, *create_event, *set_timer, *wait_for_event;
 void *signal_event, *close_event, *check_event, *install_protocol_interface;
 void *reinstall_protocol_interface, *uninstall_protocol_interface, *handle_protocol;
 void *reserved, *register_protocol_notify, *locate_handle, *locate_device_path;
 void *install_configuration_table, *load_image, *start_image, *exit, *unload_image;
 void *exit_boot_services, *get_next_monotonic_count, *stall, *set_watchdog_timer;
 void *connect_controller, *disconnect_controller, *open_protocol, *close_protocol;
 void *open_protocol_information, *protocols_per_handle, *locate_handle_buffer;
 void *locate_protocol;
} efi_boot_services;
typedef struct {
 efi_table_header hdr;
 efi_char16 *firmware_vendor;
 uint32_t firmware_revision, padding;
 efi_handle console_in_handle;
 void *console_in;
 efi_handle console_out_handle;
 struct efi_text_output *console_out;
 efi_handle standard_error_handle;
 struct efi_text_output *standard_error;
 void *runtime_services;
 efi_boot_services *boot_services;
 uint64_t number_of_table_entries;
 void *configuration_table;
} efi_system_table;
#endif
