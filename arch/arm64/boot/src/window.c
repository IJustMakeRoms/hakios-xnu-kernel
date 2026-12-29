/* Part of the loader (included by loader.c, not compiled alone): the kernel's memory: the firmware's map and the block chosen from it. */
/* ------------------------------------------------------------------------ */
/* Running the kernel                                                       */

static efi_gop *GOP;
/* The display handed to the kernel: the firmware's, or one we set up ourselves (QEMU). base 0 = none. */
static struct {
	uint64_t base;
	uint32_t width, height, stride;
} SCREEN;
static uint64_t win_base, win_size; /* XNU's physical memory window, claimed once */
static uint64_t resident_rd_size;   /* root image kept at win_base + RESIDENT_RD_OFFSET, 0 if none */
static uint64_t download_ramdisk_patch; /* "oem ramdisk patch": where the next download goes in it */
#define RAMDISK_CRC_CHUNK (256ULL << 20)
static char last_result[64] = "idle";

/* "getvar result": what the last command that runs the kernel came to, WHAT A (decimal) B (hex), at most 63 letters */
static void
set_result(const char *what, uint64_t a, uint64_t b)
{
	format_into(last_result, sizeof(last_result), "%s %d %x", what, a, b);
}

/* Every range of the firmware's memory map of 1 MB or more, and the total of each type. */
static void
print_memory_map(void)
{
	static uint8_t map_buf[65536];
	uint64_t map_size = sizeof(map_buf), map_key, desc_size, totals[16];
	uint32_t desc_ver;

	if (EFI_ERROR(BS->get_memory_map(&map_size, map_buf, &map_key, &desc_size, &desc_ver))) {
		print("GetMemoryMap failed\n");
		return;
	}
	memset(totals, 0, sizeof(totals));
	print("memory map (type 7 = free, 1/2 = loader, 3/4 = boot services, 5/6 = runtime, 0 = reserved):\n");
	for (uint64_t off = 0; off < map_size; off += desc_size) {
		efi_memory_descriptor *d = (efi_memory_descriptor *)(map_buf + off);

		if (d->type < 16) {
			totals[d->type] += d->pages << 12;
		}
		if (d->pages >= 256) {
			print("  %x - %x  type %d  %d MB\n", d->phys_start, d->phys_start + (d->pages << 12), (uint64_t)d->type,
			    d->pages >> 8);
		}
	}
	for (int t = 0; t < 16; t++) {
		if (totals[t] != 0) {
			print("  total of type %d: %d MB\n", (uint64_t)t, totals[t] >> 20);
		}
	}
}

#define LOW_DMA_SIZE        0x8000000ULL    /* 128 MB: the sound (64 KiB), the Wi-Fi chip's firmware, its memory and rings, the driver's buffers (124 MB from 4 MB on; 60 ran out before the first receive buffers: run wifi22) */
static uint64_t low_dma;

static int
choose_window(const struct payload_info *pi)
{
	static uint8_t map_buf[65536];
	uint64_t map_size = sizeof(map_buf), map_key, desc_size;
	uint32_t desc_ver;
	uint64_t best_base = 0, best_size = 0;
	uint64_t pay_lo = PAYLOAD_BASE, pay_hi = PAYLOAD_BASE + PAYLOAD_MAX_SIZE;

	if (win_size != 0) {
		return 1;
	}
	if (EFI_ERROR(BS->get_memory_map(&map_size, map_buf, &map_key, &desc_size, &desc_ver))) {
		print("GetMemoryMap failed\n");
		return 0;
	}
	for (uint64_t off = 0; off < map_size; off += desc_size) {
		efi_memory_descriptor *d = (efi_memory_descriptor *)(map_buf + off);
		uint64_t pieces_lo[4], pieces_hi[4];
		unsigned pieces = 1;
		if (d->type != EfiConventionalMemory || d->pages > (UINT64_MAX - d->phys_start) / PAGE_SIZE_MAX) {
			continue;
		}
		pieces_lo[0] = d->phys_start;
		pieces_hi[0] = d->phys_start + (d->pages << 12);

		/* Exclude both the payload and the live GOP framebuffer. UEFI may
		 * describe either as conventional RAM, so never let XNU's window
		 * allocator claim pages that must remain visible on screen. */
		uint64_t reserve_lo[2] = { pay_lo, 0 };
		uint64_t reserve_hi[2] = { pay_hi, 0 };
		unsigned reserves = 1;
		if (GOP != NULL && GOP->mode != NULL && GOP->mode->fb_base != 0 &&
		    SCREEN.stride != 0 && SCREEN.height != 0) {
			uint64_t fb_size = (uint64_t)SCREEN.stride * SCREEN.height;
			if (fb_size / SCREEN.stride == SCREEN.height &&
			    GOP->mode->fb_base <= UINT64_MAX - fb_size) {
				reserve_lo[reserves] = GOP->mode->fb_base;
				reserve_hi[reserves++] = GOP->mode->fb_base + fb_size;
			}
		}
		for (unsigned r = 0; r < reserves; r++) {
			for (unsigned i = 0; i < pieces; i++) {
				uint64_t lo = pieces_lo[i], hi = pieces_hi[i];
				if (lo >= reserve_hi[r] || hi <= reserve_lo[r]) continue;
				if (reserve_lo[r] <= lo) {
					pieces_lo[i] = reserve_hi[r] < hi ? reserve_hi[r] : hi;
				} else if (reserve_hi[r] >= hi) {
					pieces_hi[i] = reserve_lo[r];
				} else {
					/* Split one free extent around the reserved interval. */
					if (pieces < 4) {
						pieces_lo[pieces] = reserve_hi[r];
						pieces_hi[pieces++] = hi;
					}
					pieces_hi[i] = reserve_lo[r];
				}
			}
		}
		for (unsigned i = 0; i < pieces; i++) {
			uint64_t lo = (pieces_lo[i] + BASE_ALIGN - 1) & ~(BASE_ALIGN - 1);
			uint64_t hi = pieces_hi[i] & ~(BASE_ALIGN - 1);
			if (hi > lo && hi - lo > best_size) {
				best_base = lo;
				best_size = hi - lo;
			}
		}
	}
	print("largest free block %x size %x\n", best_base, best_size);
	if (pi->forced_base != 0 && (pi->forced_base & (BASE_ALIGN - 1)) != 0) {
		/* (the kernel maps its memory in blocks of that size from its base: a base between two is none it can take) */
		print("physbase %x is not a multiple of %x: not taken\n", pi->forced_base, (uint64_t)BASE_ALIGN);
	} else if (pi->forced_base != 0) {
		uint64_t forced_hi = pi->forced_base + MAX_MEM_SIZE;
		uint64_t fb_size = (uint64_t)SCREEN.stride * SCREEN.height;
		if (forced_hi < pi->forced_base ||
		    (pi->forced_base < pay_hi && forced_hi > pay_lo) ||
		    (GOP != NULL && GOP->mode != NULL && GOP->mode->fb_base != 0 &&
		     SCREEN.stride != 0 && SCREEN.height != 0 && fb_size != 0 &&
		     GOP->mode->fb_base <= UINT64_MAX - fb_size &&
		     pi->forced_base < GOP->mode->fb_base + fb_size && forced_hi > GOP->mode->fb_base)) {
			print("physbase overlaps payload or active framebuffer: not taken\n");
		} else {
			best_base = pi->forced_base;
			best_size = MAX_MEM_SIZE;
		}
	}
	if (best_size > MAX_MEM_SIZE) {
		best_size = MAX_MEM_SIZE;
	}
	if (best_size == 0) {
		/* (said here: what a firmware answers to a claim of no pages at address 0 is its own affair) */
		print("no free range of 32 MB in the firmware's memory map: the kernel has nowhere to run (\"oem memmap\" shows the map)\n");
		return 0;
	}
	/* UEFI stays alive while the kernel runs, so the kernel must own all of its window. */
	uint64_t claim = best_base;
	efi_status s = BS->allocate_pages(AllocateAddress, EfiLoaderData, best_size >> 12, &claim);
	print("phys window %x size %x, claim status %x\n", best_base, best_size, s);
	if (EFI_ERROR(s)) {
		return 0;
	}
	win_base = best_base;
	win_size = best_size;
	/*
	 * Memory below 4 GB for devices that take only 32-bit addresses (the audio DSP's buffers): every
	 * page of the kernel's window is above. Once, kept for the kernel (UEFI stays alive), and handed to
	 * it as boot-arg lowdma=<address> (LOW_DMA_SIZE bytes).
	 */
	if (low_dma == 0) {
		uint64_t at = 0, max_addr = 0xFFFFFFFFULL;
		for (unsigned attempt = 0; attempt < 8; attempt++) {
			at = max_addr;
			if (EFI_ERROR(BS->allocate_pages(AllocateMaxAddress, EfiLoaderData,
			    LOW_DMA_SIZE >> 12, &at))) {
				at = 0;
				break;
			}
			uint64_t end = at + LOW_DMA_SIZE;
			uint64_t conflict_lo = UINT64_MAX;
			int conflict = 0;
			if (at < pay_hi && end > pay_lo) {
				conflict = 1;
				if (pay_lo < conflict_lo) conflict_lo = pay_lo;
			}
			if (win_size != 0 && win_base <= UINT64_MAX - win_size &&
			    at < win_base + win_size && end > win_base) {
				conflict = 1;
				if (win_base < conflict_lo) conflict_lo = win_base;
			}
			if (GOP != NULL && GOP->mode != NULL && GOP->mode->fb_base != 0 &&
			    SCREEN.stride != 0 && SCREEN.height != 0) {
				uint64_t fb_size = (uint64_t)SCREEN.stride * SCREEN.height;
				if (fb_size / SCREEN.stride == SCREEN.height &&
				    GOP->mode->fb_base <= UINT64_MAX - fb_size) {
					uint64_t fb_end = GOP->mode->fb_base + fb_size;
					if (at < fb_end && end > GOP->mode->fb_base) {
						conflict = 1;
						if (GOP->mode->fb_base < conflict_lo)
							conflict_lo = GOP->mode->fb_base;
					}
				}
			}
			if (!conflict) break;
			if (EFI_ERROR(BS->free_pages(at, LOW_DMA_SIZE >> 12)) ||
			    conflict_lo <= LOW_DMA_SIZE) {
				at = 0;
				break;
			}
			at = 0;
			max_addr = conflict_lo - 1;
		}
		low_dma = at;
		print("low DMA memory %x\\n", low_dma);
	}	return 1;
}
