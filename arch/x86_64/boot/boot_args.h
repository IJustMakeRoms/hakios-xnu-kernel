/* SPDX-License-Identifier: APSL-2.0 */
/*
 * Minimal x86-64 XNU boot-argument ABI used by the HakiOS PC EFI loader.
 *
 * Keep this layout in sync with pexpert/pexpert/i386/boot.h in the pinned
 * XNU revision. All addresses in this structure are physical addresses and
 * must fit in 32 bits, as required by XNU's x86 boot_args ABI.
 */
#ifndef HAKIOS_X86_BOOT_ARGS_H
#define HAKIOS_X86_BOOT_ARGS_H

#include <stdint.h>
#include <stddef.h>

#define HAKIOS_BOOT_LINE_LENGTH 1024u
#define HAKIOS_BOOT_ARGS_REVISION 0u
#define HAKIOS_BOOT_ARGS_VERSION 2u
#define HAKIOS_BOOT_EFI_MODE_64 64u

struct hakios_boot_video_v1 {
	uint32_t base_addr;
	uint32_t display;
	uint32_t row_bytes;
	uint32_t width;
	uint32_t height;
	uint32_t depth;
};

struct hakios_boot_video {
	uint32_t display;
	uint32_t row_bytes;
	uint32_t width;
	uint32_t height;
	uint32_t depth;
	uint8_t rotate;
	uint8_t reserved_bytes[3];
	uint32_t reserved[6];
	uint64_t base_addr;
};

struct hakios_x86_boot_args {
	uint16_t revision;
	uint16_t version;
	uint8_t efi_mode;
	uint8_t debug_mode;
	uint16_t flags;

	char command_line[HAKIOS_BOOT_LINE_LENGTH];

	uint32_t memory_map;
	uint32_t memory_map_size;
	uint32_t memory_map_descriptor_size;
	uint32_t memory_map_descriptor_version;

	struct hakios_boot_video_v1 video_v1;

	uint32_t device_tree;
	uint32_t device_tree_length;
	uint32_t kernel_address;
	uint32_t kernel_size;

	uint32_t efi_runtime_services_page_start;
	uint32_t efi_runtime_services_page_count;
	uint64_t efi_runtime_services_virtual_page_start;

	uint32_t efi_system_table;
	uint32_t kernel_slide;
	uint32_t performance_data_start;
	uint32_t performance_data_size;
	uint32_t key_store_data_start;
	uint32_t key_store_data_size;

	uint64_t boot_memory_start;
	uint64_t boot_memory_size;
	uint64_t physical_memory_size;
	uint64_t fsb_frequency;
	uint64_t pci_config_space_base_address;

	uint32_t pci_config_space_start_bus;
	uint32_t pci_config_space_end_bus;
	uint32_t csr_active_config;
	uint32_t csr_capabilities;
	uint32_t boot_smc_plimit;

	uint16_t boot_progress_meter_start;
	uint16_t boot_progress_meter_end;
	struct hakios_boot_video video;

	uint32_t apfs_data_start;
	uint32_t apfs_data_size;
	uint64_t kernel_collection_headers_vaddr;

	uint64_t arv_root_hash_start;
	uint64_t arv_root_hash_size;
	uint64_t arv_manifest_start;
	uint64_t arv_manifest_size;
	uint64_t base_system_root_hash_start;
	uint64_t base_system_root_hash_size;
	uint64_t base_system_manifest_start;
	uint64_t base_system_manifest_size;

	uint32_t reserved[692];
};

#if defined(__cplusplus)
#define HAKIOS_STATIC_ASSERT static_assert
#else
#define HAKIOS_STATIC_ASSERT _Static_assert
#endif

HAKIOS_STATIC_ASSERT(sizeof(struct hakios_boot_video_v1) == 24,
    "XNU Boot_VideoV1 ABI size changed");
HAKIOS_STATIC_ASSERT(sizeof(struct hakios_boot_video) == 56,
    "XNU Boot_Video ABI size changed");
HAKIOS_STATIC_ASSERT(offsetof(struct hakios_x86_boot_args, command_line) == 8,
    "XNU boot_args CommandLine offset changed");
HAKIOS_STATIC_ASSERT(offsetof(struct hakios_x86_boot_args, memory_map) == 1032,
    "XNU boot_args MemoryMap offset changed");
HAKIOS_STATIC_ASSERT(offsetof(struct hakios_x86_boot_args, kernel_address) == 1080,
    "XNU boot_args kaddr offset changed");
HAKIOS_STATIC_ASSERT(sizeof(struct hakios_x86_boot_args) == 4096,
    "XNU x86 boot_args must remain exactly one page");

#undef HAKIOS_STATIC_ASSERT

#endif /* HAKIOS_X86_BOOT_ARGS_H */
