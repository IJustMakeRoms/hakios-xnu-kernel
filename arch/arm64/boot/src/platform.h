/* Part of the loader (included by loader.c, not compiled alone): struct platform: what the loader needs to know of a machine; includes the generated platforms.h. */
/* ------------------------------------------------------------------------ */
/* Platform description                                                     */

struct platform {
	const char *name;
	uint64_t io_base, io_size;       /* one window covering the SoC peripherals */
	uint64_t gic_dist, gic_redist;   /* GICv3 distributor and redistributors */
	uint64_t gic_cpu, gic_hyp, gic_vcpu; /* GICv2 CPU, hypervisor and virtual CPU interfaces */
	uint64_t gic_redist_size;        /* the redistributors' region, 0 = 1 MB (8 GICv3 frames of 128 KB) */
	uint64_t gic_redist_stride;      /* the distance between redistributors, 0 = as GICR_TYPER says */
	uint64_t uart;                   /* PL011, 0 if none */
	uint64_t ufs;                    /* the UFS host controller's registers, 0 if the SoC file does not say */
	int psci_hvc;                    /* the firmware's power interface is called with HVC, not SMC */
	int log_other_cpu;               /* keep notes in the log partition while a kernel starts on another core */
	int uefi_charger;                /* the firmware has Qualcomm's charger protocols: the battery is read through them */
	int cores;                       /* at most this many processor cores, numbered from 0 ... */
	int has_mpidrs;                  /* mpidrs[] gives each logical CPU's exact hardware affinity ID */
	uint32_t mpidrs[8];               /* indexed by logical CPU; used when has_mpidrs is set */
	int core_shift;                  /* ... in this bit of MPIDR: the phone numbers them in the second affinity field */
	uint32_t timeout_scale;          /* a kernel on several cores gets this much longer to wait for a lock, 0: as it is */
	uint32_t small_cores;            /* a bit for each of the slower cores, by number: "small-core" in the device tree */
	uint64_t fb_base;                /* the framebuffer the firmware reports (GOP): it tells this device apart */
	/*
	 * The one partition of the phone's storage a write may reach, named "darwin": the port's own. Its
	 * GPT entry as it was when the port was set up (the board file's storage { }); last_lba 0: the
	 * board names none, and nothing is ever written.
	 */
	struct {
		efi_guid type, unique;          /* the entry's two GUIDs */
		uint64_t first_lba, last_lba;   /* where it begins and ends on the first logical unit */
		uint64_t write_first;           /* the first of its blocks (of 4096) a write may reach: past what the build put there */
	} own;
};

/*
 * The generated table contains every board whose SoC has platform data. platforms[] contains only boards
 * identified automatically by a known GOP framebuffer base; platforms_by_name[] also contains boards
 * whose framebuffer or UEFI handoff is not known yet. Those boards can be selected explicitly from the
 * payload command line with hakios_board=NAME. tools/boards.py generates both tables.
 */
#include "platforms.h"

/* Exact, length-delimited lookup: the payload's board name need not be copied or NUL-terminated. */
static const struct platform *
platform_find_name(const char *name, size_t length)
{
	for (unsigned i = 0; i < sizeof(platforms_by_name) / sizeof(platforms_by_name[0]); i++) {
		const char *candidate = platforms_by_name[i]->name;
		size_t n = 0;

		while (candidate[n] != 0) {
			n++;
		}
		if (n == length && memcmp(candidate, name, length) == 0) {
			return platforms_by_name[i];
		}
	}
	return 0;
}
