/*
 * GICv2 backend for generic ARMv8 boards with a memory-mapped CPU interface.
 * This is the Exynos 7904 path; it deliberately does not access ICC_*_EL1 or GICR.
 */
#include <mach/mach_types.h>
#include <kern/debug.h>
#include <kern/simple_lock.h>
#include <os/atomic_private.h>
#include <arm/cpu_data_internal.h>
#include <arm/cpu_internal.h>
#include <arm/machine_cpu.h>
#include <arm/machine_routines.h>
#include <arm/rtclock.h>
#include <arm64/psci_smp.h>
#include <pexpert/pexpert.h>
#include <pexpert/device_tree.h>
#include <pexpert/arm64/board_config.h>

#if defined(GENERIC_GIC_V2_IRQ)

#define GICD_CTLR       0x000
#define GICD_TYPER      0x004
#define GICD_IGROUPR(n) (0x080 + 4 * (n))
#define GICD_ISENABLER(n) (0x100 + 4 * (n))
#define GICD_ICENABLER(n) (0x180 + 4 * (n))
#define GICD_ICPENDR(n) (0x280 + 4 * (n))
#define GICD_ICACTIVER(n) (0x380 + 4 * (n))
#define GICD_IPRIORITYR(n) (0x400 + (n))
#define GICD_ITARGETSR(n) (0x800 + (n))
#define GICD_ICFGR(n) (0xc00 + 4 * (n))
#define GICD_SGIR       0xf00
#define GICC_CTLR       0x000
#define GICC_PMR        0x004
#define GICC_BPR        0x008
#define GICC_IAR        0x00c
#define GICC_EOIR       0x010
#define GICC_HPPIR      0x018

#define GIC_SGI_SIGNAL  0
#define GIC_SGI_STOP    1
#define GIC_INTID_VTIMER 27
#define GIC_SPI_MIN     32
#define GIC_SPURIOUS_MIN 1020
#define GIC_SPURIOUS_MAX 1023
#define GIC_SPI_SLOTS   48
#define GIC_PRIORITY_DEFAULT 0xa0
#define GIC_IAR_TAKEN   (1ULL << 63)

static vm_offset_t gicd_base, gicc_base;
static uint32_t gic_intid_most = 1019;
static uint8_t gic_cpu_target[MAX_CPUS];
static bool gic_cpu_up[MAX_CPUS];
static uint64_t gic_active_iar[MAX_CPUS];
uint64_t gic_unhandled_count;
uint32_t gic_last_unhandled;

struct gic_spi {
	uint32_t intid;
	void (*handler)(void *, uint32_t);
	void *context;
	uint32_t busy;
	uint64_t count;
};
static struct gic_spi gic_spi[GIC_SPI_SLOTS];
static decl_simple_lock_data(, gic_spi_lock);

static inline uint32_t gic_read32(vm_offset_t a) { return *(volatile uint32_t *)a; }
static inline void gic_write32(vm_offset_t a, uint32_t v) { *(volatile uint32_t *)a = v; }

uint64_t gic_irq_acknowledge(void) { return gic_read32(gicc_base + GICC_IAR); }
void gic_irq_complete(uint64_t token) {
	gic_write32(gicc_base + GICC_EOIR, (uint32_t)token);
	__builtin_arm_dsb(DSB_SY);
}
uint64_t gic_irq_pending(uint64_t *status) {
	if (status != NULL) *status = 0;
	return gicd_base == 0 ? GIC_SPURIOUS_MAX : gic_read32(gicc_base + GICC_HPPIR);
}

static void gic_mask(uint32_t id) {
	if (gicd_base && id < GIC_SPURIOUS_MIN)
		gic_write32(gicd_base + GICD_ICENABLER(id / 32), 1u << (id % 32));
}
void gic_spi_mask(uint32_t id) { if (id >= GIC_SPI_MIN) gic_mask(id); }
void gic_spi_unmask(uint32_t id) {
	if (gicd_base && id >= GIC_SPI_MIN && id <= gic_intid_most)
		gic_write32(gicd_base + GICD_ISENABLER(id / 32), 1u << (id % 32));
}

static bool gic_spi_handle(uint32_t id) {
	for (unsigned i = 0; i < GIC_SPI_SLOTS; i++) {
		struct gic_spi *s = &gic_spi[i];
		if (os_atomic_load(&s->intid, acquire) == id) {
			os_atomic_inc(&s->busy, seq_cst);
			if (os_atomic_load(&s->intid, seq_cst) == id) {
				s->count++;
				s->handler(s->context, id);
			}
			os_atomic_dec(&s->busy, release);
			return true;
		}
	}
	return false;
}

kern_return_t gic_spi_attach(uint32_t id, bool edge,
    void (*handler)(void *, uint32_t), void *context) {
	struct gic_spi *slot = NULL;
	uint32_t shift, cfg, target;
	if (!gicd_base || id < GIC_SPI_MIN || id > gic_intid_most || handler == NULL)
		return KERN_INVALID_ARGUMENT;
	simple_lock(&gic_spi_lock, LCK_GRP_NULL);
	for (unsigned i = 0; i < GIC_SPI_SLOTS; i++) {
		if (gic_spi[i].intid == id) { simple_unlock(&gic_spi_lock); return KERN_NAME_EXISTS; }
		if (!slot && !gic_spi[i].intid && !gic_spi[i].busy) slot = &gic_spi[i];
	}
	if (!slot) { simple_unlock(&gic_spi_lock); return KERN_RESOURCE_SHORTAGE; }
	slot->handler = handler; slot->context = context; slot->count = 0;
	os_atomic_store(&slot->intid, id, release);
	gic_mask(id);
	gic_write32(gicd_base + GICD_ICPENDR(id / 32), 1u << (id % 32));
	gic_write32(gicd_base + GICD_ICACTIVER(id / 32), 1u << (id % 32));
	gic_write32(gicd_base + GICD_IGROUPR(id / 32),
	    gic_read32(gicd_base + GICD_IGROUPR(id / 32)) | (1u << (id % 32)));
	*(volatile uint8_t *)(gicd_base + GICD_IPRIORITYR(id)) = GIC_PRIORITY_DEFAULT;
	shift = (id % 16) * 2;
	cfg = gic_read32(gicd_base + GICD_ICFGR(id / 16)) & ~(3u << shift);
	gic_write32(gicd_base + GICD_ICFGR(id / 16), cfg | (edge ? 2u : 0u) << shift);
	target = gic_cpu_target[cpu_number()];
	*(volatile uint8_t *)(gicd_base + GICD_ITARGETSR(id)) = target;
	simple_unlock(&gic_spi_lock);
	__builtin_arm_dsb(DSB_SY);
	gic_spi_unmask(id);
	return KERN_SUCCESS;
}

void gic_spi_detach(uint32_t id) {
	gic_spi_mask(id);
	if (gicd_base && id >= GIC_SPI_MIN && id <= gic_intid_most)
		gic_write32(gicd_base + GICD_ICPENDR(id / 32), 1u << (id % 32));
	for (unsigned i = 0; i < GIC_SPI_SLOTS; i++) if (gic_spi[i].intid == id) {
		os_atomic_store(&gic_spi[i].intid, 0, seq_cst);
		while (os_atomic_load(&gic_spi[i].busy, seq_cst)) { }
	}
}
uint64_t gic_spi_count(uint32_t id) {
	for (unsigned i = 0; i < GIC_SPI_SLOTS; i++) if (gic_spi[i].intid == id) return gic_spi[i].count;
	return 0;
}

static void gic_irq_handler(__unused void *target, __unused void *refCon,
    __unused void *nub, __unused int source) {
	int cpu = cpu_number();
	for (;;) {
		uint32_t iar = gic_read32(gicc_base + GICC_IAR);
		uint32_t id = iar & 0x3ff;
		if (id >= GIC_SPURIOUS_MIN && id <= GIC_SPURIOUS_MAX) break;
		gic_active_iar[cpu] = (uint64_t)iar | GIC_IAR_TAKEN;
		if (id == GIC_INTID_VTIMER) {
			getCpuDatap()->cpu_decrementer = -1;
			rtclock_intr(TRUE);
		} else if (id == GIC_SGI_SIGNAL) {
			cpu_signal_handler();
		} else if (id == GIC_SGI_STOP) {
			psci_smp_stop_here();
		} else if (id >= GIC_SPI_MIN && gic_spi_handle(id)) {
			/* Driver handled the shared interrupt. */
		} else {
			gic_mask(id);
			gic_unhandled_count++;
			gic_last_unhandled = id;
		}
		gic_write32(gicc_base + GICC_EOIR, iar);
		__builtin_arm_dsb(DSB_SY);
		gic_active_iar[cpu] = 0;
	}
}

static uint8_t gic_discover_cpu_target(void) {
	/* ITARGETSR0 is banked for SGIs and reads back this CPU's target bit. */
	uint8_t target = (uint8_t)gic_read32(gicd_base + GICD_ITARGETSR(0));
	target &= 0xff;
	if (target == 0 || (target & (target - 1)) != 0)
		panic("gicv2: invalid banked CPU target mask 0x%x", target);
	return target;
}

void gic_irq_signal(uint32_t phys_id) {
	for (int cpu = 0; cpu < ml_get_max_cpu_number() + 1; cpu++) {
		cpu_data_t *cdp = cpu_datap(cpu);
		if (cdp && cdp->cpu_phys_id == phys_id && gic_cpu_target[cpu]) {
			gic_write32(gicd_base + GICD_SGIR,
			    ((uint32_t)gic_cpu_target[cpu] << 16) | GIC_SGI_SIGNAL);
			__builtin_arm_dsb(DSB_SY); return;
		}
	}
}
void gic_irq_signal_stop(uint32_t phys_id) {
	for (int cpu = 0; cpu < ml_get_max_cpu_number() + 1; cpu++) {
		cpu_data_t *cdp = cpu_datap(cpu);
		if (cdp && cdp->cpu_phys_id == phys_id && gic_cpu_target[cpu]) {
			gic_write32(gicd_base + GICD_SGIR,
			    ((uint32_t)gic_cpu_target[cpu] << 16) | GIC_SGI_STOP);
			__builtin_arm_dsb(DSB_SY); return;
		}
	}
}

void gic_irq_quiesce(void) {
	int cpu = cpu_number();
	if (!gicd_base) return;
	for (unsigned i = 0; i < GIC_SPI_SLOTS; i++)
		if (gic_spi[i].intid) gic_mask(gic_spi[i].intid);
	if (gic_active_iar[cpu]) {
		gic_write32(gicc_base + GICC_EOIR,
		    (uint32_t)(gic_active_iar[cpu] & ~GIC_IAR_TAKEN));
		gic_active_iar[cpu] = 0;
	}
}
void gic_irq_cpu_shutdown(void) {
	int cpu = cpu_number();
	if (!gicd_base) return;
	if (gic_active_iar[cpu]) {
		gic_write32(gicc_base + GICC_EOIR,
		    (uint32_t)(gic_active_iar[cpu] & ~GIC_IAR_TAKEN));
		gic_active_iar[cpu] = 0;
	}
	gic_write32(gicd_base + GICD_ICENABLER(0), 0xffffffffu);
	gic_write32(gicd_base + GICD_ICPENDR(0), 0xffffffffu);
	gic_write32(gicc_base + GICC_CTLR, 0);
	gic_cpu_up[cpu] = false;
	__builtin_arm_dsb(DSB_SY);
}
void gic_irq_sleep_enter(void) {
	*(volatile uint8_t *)(gicd_base + GICD_IPRIORITYR(GIC_INTID_VTIMER)) = 0;
	__builtin_arm_dsb(DSB_SY);
	gic_write32(gicc_base + GICC_PMR, 0x40);
	__builtin_arm_dsb(DSB_SY);
}
void gic_irq_sleep_exit(void) {
	*(volatile uint8_t *)(gicd_base + GICD_IPRIORITYR(GIC_INTID_VTIMER)) = GIC_PRIORITY_DEFAULT;
	__builtin_arm_dsb(DSB_SY);
	gic_write32(gicc_base + GICC_PMR, 0xff);
	__builtin_arm_dsb(DSB_SY);
}

void gic_irq_cpu_init(void) {
	int cpu = cpu_number();
	uint32_t mine = 1u << GIC_INTID_VTIMER;
	if (!gicd_base) {
		DTEntry entry; const void *prop; unsigned int size;
		if (SecureDTLookupEntry(NULL, "/arm-io/gic", &entry) != kSuccess ||
		    SecureDTGetProperty(entry, "reg", &prop, &size) != kSuccess ||
		    size < 8 * sizeof(uint64_t))
			panic("gicv2: no usable /arm-io/gic reg property (four address/size pairs required)");
		const uint64_t *reg = prop;
		uint64_t soc = pe_arm_get_soc_base_phys(), dphys, cphys, end;
		if (reg[1] < 0x1000 || reg[3] < 0x1000 ||
		    __builtin_add_overflow(soc, reg[0], &dphys) ||
		    __builtin_add_overflow(dphys, reg[1], &end) ||
		    __builtin_add_overflow(soc, reg[2], &cphys) ||
		    __builtin_add_overflow(cphys, reg[3], &end))
			panic("gicv2: invalid distributor/CPU-interface ranges");
		gicd_base = ml_io_map(dphys, reg[1]);
		gicc_base = ml_io_map(cphys, reg[3]);
		if (!gicd_base || !gicc_base) panic("gicv2: cannot map controller");
		simple_lock_init(&gic_spi_lock, 0);
		uint32_t lines = gic_read32(gicd_base + GICD_TYPER) & 0x1f;
		gic_intid_most = 32 * (lines + 1) - 1;
		if (gic_intid_most > 1019) gic_intid_most = 1019;
		/* Disable and clear SPIs before selecting Group 1 and enabling the distributor. */
		for (uint32_t n = 1; n <= gic_intid_most / 32; n++) {
			gic_write32(gicd_base + GICD_ICENABLER(n), 0xffffffffu);
			gic_write32(gicd_base + GICD_ICPENDR(n), 0xffffffffu);
			gic_write32(gicd_base + GICD_IGROUPR(n), 0xffffffffu);
		}
		gic_write32(gicd_base + GICD_CTLR, 2);
	}
	if (gic_cpu_up[cpu]) return;
	gic_cpu_target[cpu] = gic_discover_cpu_target();
	if (ml_get_cpu_count() > 1) mine |= (1u << GIC_SGI_SIGNAL) | (1u << GIC_SGI_STOP);
	gic_write32(gicd_base + GICD_ICACTIVER(0), mine);
	gic_write32(gicd_base + GICD_ICPENDR(0), mine);
	gic_write32(gicd_base + GICD_IGROUPR(0),
	    gic_read32(gicd_base + GICD_IGROUPR(0)) | mine);
	for (uint32_t id = 0; id < 32; id++)
		if (mine & (1u << id))
			*(volatile uint8_t *)(gicd_base + GICD_IPRIORITYR(id)) = GIC_PRIORITY_DEFAULT;
	gic_write32(gicd_base + GICD_ISENABLER(0), mine);
	gic_write32(gicc_base + GICC_PMR, 0xff);
	gic_write32(gicc_base + GICC_BPR, 0);
	gic_write32(gicc_base + GICC_CTLR, 2);
	__builtin_arm_dsb(DSB_SY);
	__builtin_arm_isb(ISB_SY);
	gic_cpu_up[cpu] = true;
	ml_install_interrupt_handler(NULL, 0, NULL, gic_irq_handler, NULL);
	kprintf("gic: v2 distributor %p, CPU interface %p, cpu %d target 0x%x, timer PPI %d\n",
	    (void *)gicd_base, (void *)gicc_base, cpu, gic_cpu_target[cpu], GIC_INTID_VTIMER);
}

#endif /* GENERIC_GIC_V2_IRQ */
