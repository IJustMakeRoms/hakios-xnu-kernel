/*
 * Exynos 7904 platform configuration for the Samsung SM-T510.
 */
#ifndef _PEXPERT_ARM_EXYNOS7904_H
#define _PEXPERT_ARM_EXYNOS7904_H

#define NO_MONITOR 1
#define NO_ECORE 1
#define ARM_ARCH_TIMER 1
#define GENERIC_GIC_V2_IRQ 1
#define GENERIC_PSCI_SMP 1

#define __ARM_ARCH__ 8
#define __ARM_VMSA__ 8
#define __ARM_VFP__ 4
#define __ARM_COHERENT_CACHE__ 1
#define __ARM_DEBUG__ 7
#define __ARM64_PMAP_SUBPAGE_L1__ 1

#define MPIDR_CORETYPE_SHIFT  (16)
#define MPIDR_CORETYPE_WIDTH  (3)
#define MPIDR_CORETYPE_MASK   ((1ULL << MPIDR_CORETYPE_WIDTH) - 1)
#define MPIDR_CORETYPE_ACC_E  (0ULL)
#define MPIDR_CORETYPE_ACC_P  (1ULL)
#define MPIDR_CORETYPE_ACC_M  (4ULL)

#endif /* _PEXPERT_ARM_EXYNOS7904_H */
