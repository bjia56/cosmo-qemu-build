/* SPDX-License-Identifier: MIT */
/*
 * Minimal Hypervisor.framework interface for QEMU's HVF accelerator: only what
 * QEMU uses, written from the documented ABI. The framework cannot be linked,
 * so every hv_*() call goes through a table filled in with cosmo_dlopen()/cosmo_dlsym().
 */
#ifndef COSMO_HYPERVISOR_H
#define COSMO_HYPERVISOR_H

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <stdint.h>

typedef int32_t hv_return_t;
#define HV_SUCCESS       ((hv_return_t)0)
#define HV_ERROR         ((hv_return_t)0xfae94001)
#define HV_BUSY          ((hv_return_t)0xfae94002)
#define HV_BAD_ARGUMENT  ((hv_return_t)0xfae94003)
#define HV_NO_RESOURCES  ((hv_return_t)0xfae94005)
#define HV_NO_DEVICE     ((hv_return_t)0xfae94006)
#define HV_DENIED        ((hv_return_t)0xfae94007)
#define HV_UNSUPPORTED   ((hv_return_t)0xfae9400f)

typedef uint64_t hv_ipa_t;
typedef uint64_t hv_vcpu_t;
typedef uint64_t hv_memory_flags_t;
typedef struct hv_vm_config_s *hv_vm_config_t;
typedef struct hv_vcpu_config_s *hv_vcpu_config_t;
typedef struct hv_gic_config_s *hv_gic_config_t;
typedef struct hv_gic_state_s *hv_gic_state_t;
typedef uint16_t hv_gic_distributor_reg_t;
typedef uint32_t hv_gic_redistributor_reg_t;
typedef uint16_t hv_gic_icc_reg_t;
typedef uint16_t hv_gic_ich_reg_t;
typedef uint16_t hv_gic_intid_t;
typedef uint32_t hv_sme_z_reg_t;
typedef uint32_t hv_sme_p_reg_t;
typedef uint8_t hv_sme_zt0_uchar64_t[64];

typedef struct {
    bool streaming_sve_mode_enabled;
    bool za_storage_enabled;
} hv_vcpu_sme_state_t;

#define HV_MEMORY_READ   (1ull << 0)
#define HV_MEMORY_WRITE  (1ull << 1)
#define HV_MEMORY_EXEC   (1ull << 2)

typedef uint32_t hv_exit_reason_t;
#define HV_EXIT_REASON_CANCELED         ((hv_exit_reason_t)0)
#define HV_EXIT_REASON_EXCEPTION        ((hv_exit_reason_t)1)
#define HV_EXIT_REASON_VTIMER_ACTIVATED ((hv_exit_reason_t)2)

typedef struct {
    uint64_t syndrome;
    uint64_t virtual_address;
    hv_ipa_t physical_address;
} hv_vcpu_exit_exception_t;

typedef struct {
    hv_exit_reason_t reason;
    hv_vcpu_exit_exception_t exception;
} hv_vcpu_exit_t;

/* 128-bit SIMD&FP register, passed in a vector register by the AAPCS64 */
typedef uint8_t hv_simd_fp_uchar16_t __attribute__((vector_size(16)));

typedef uint32_t hv_reg_t;
typedef uint32_t hv_simd_fp_reg_t;
typedef uint32_t hv_sys_reg_t;
typedef uint32_t hv_feature_reg_t;
typedef uint32_t hv_interrupt_type_t;

enum {
    HV_REG_X0 = 0,
    HV_REG_X1 = 1,
    HV_REG_X2 = 2,
    HV_REG_X3 = 3,
    HV_REG_X4 = 4,
    HV_REG_X5 = 5,
    HV_REG_X6 = 6,
    HV_REG_X7 = 7,
    HV_REG_X8 = 8,
    HV_REG_X9 = 9,
    HV_REG_X10 = 10,
    HV_REG_X11 = 11,
    HV_REG_X12 = 12,
    HV_REG_X13 = 13,
    HV_REG_X14 = 14,
    HV_REG_X15 = 15,
    HV_REG_X16 = 16,
    HV_REG_X17 = 17,
    HV_REG_X18 = 18,
    HV_REG_X19 = 19,
    HV_REG_X20 = 20,
    HV_REG_X21 = 21,
    HV_REG_X22 = 22,
    HV_REG_X23 = 23,
    HV_REG_X24 = 24,
    HV_REG_X25 = 25,
    HV_REG_X26 = 26,
    HV_REG_X27 = 27,
    HV_REG_X28 = 28,
    HV_REG_X29 = 29,
    HV_REG_X30 = 30,
    HV_REG_PC = 31,
    HV_REG_FPCR = 32,
    HV_REG_FPSR = 33,
    HV_REG_CPSR = 34,
};

enum {
    HV_SIMD_FP_REG_Q0 = 0,
    HV_SIMD_FP_REG_Q1 = 1,
    HV_SIMD_FP_REG_Q2 = 2,
    HV_SIMD_FP_REG_Q3 = 3,
    HV_SIMD_FP_REG_Q4 = 4,
    HV_SIMD_FP_REG_Q5 = 5,
    HV_SIMD_FP_REG_Q6 = 6,
    HV_SIMD_FP_REG_Q7 = 7,
    HV_SIMD_FP_REG_Q8 = 8,
    HV_SIMD_FP_REG_Q9 = 9,
    HV_SIMD_FP_REG_Q10 = 10,
    HV_SIMD_FP_REG_Q11 = 11,
    HV_SIMD_FP_REG_Q12 = 12,
    HV_SIMD_FP_REG_Q13 = 13,
    HV_SIMD_FP_REG_Q14 = 14,
    HV_SIMD_FP_REG_Q15 = 15,
    HV_SIMD_FP_REG_Q16 = 16,
    HV_SIMD_FP_REG_Q17 = 17,
    HV_SIMD_FP_REG_Q18 = 18,
    HV_SIMD_FP_REG_Q19 = 19,
    HV_SIMD_FP_REG_Q20 = 20,
    HV_SIMD_FP_REG_Q21 = 21,
    HV_SIMD_FP_REG_Q22 = 22,
    HV_SIMD_FP_REG_Q23 = 23,
    HV_SIMD_FP_REG_Q24 = 24,
    HV_SIMD_FP_REG_Q25 = 25,
    HV_SIMD_FP_REG_Q26 = 26,
    HV_SIMD_FP_REG_Q27 = 27,
    HV_SIMD_FP_REG_Q28 = 28,
    HV_SIMD_FP_REG_Q29 = 29,
    HV_SIMD_FP_REG_Q30 = 30,
    HV_SIMD_FP_REG_Q31 = 31,
};

enum {
    HV_INTERRUPT_TYPE_IRQ = 0,
    HV_INTERRUPT_TYPE_FIQ = 1,
};

/*
 * Values of the SDK's hv_feature_reg_t (macOS SDK 26.5).
 */
enum {
    HV_FEATURE_REG_ID_AA64DFR0_EL1 = 0,
    HV_FEATURE_REG_ID_AA64DFR1_EL1 = 1,
    HV_FEATURE_REG_ID_AA64ISAR0_EL1 = 2,
    HV_FEATURE_REG_ID_AA64ISAR1_EL1 = 3,
    HV_FEATURE_REG_ID_AA64MMFR0_EL1 = 4,
    HV_FEATURE_REG_ID_AA64MMFR1_EL1 = 5,
    HV_FEATURE_REG_ID_AA64MMFR2_EL1 = 6,
    HV_FEATURE_REG_ID_AA64PFR0_EL1 = 7,
    HV_FEATURE_REG_ID_AA64PFR1_EL1 = 8,
    HV_FEATURE_REG_CTR_EL0 = 9,
    HV_FEATURE_REG_CLIDR_EL1 = 10,
    HV_FEATURE_REG_DCZID_EL0 = 11,
    HV_FEATURE_REG_ID_AA64SMFR0_EL1 = 12,
    HV_FEATURE_REG_ID_AA64ZFR0_EL1 = 13,
};

#define HV_VCPU_DEFAULT 0

/*
 * In-kernel GIC (macOS 15): the register identifiers QEMU uses. The SDK's enums
 * have more members; the redistributor ones are offsets within the GICR frames.
 * The AP0R/AP1R registers are used as base + n.
 */
enum {
    HV_GIC_INT_MAINTENANCE = 25,
};
enum {
    HV_GIC_DISTRIBUTOR_REG_GICD_CTLR = 0x0000,
    HV_GIC_DISTRIBUTOR_REG_GICD_TYPER = 0x0004,
    HV_GIC_DISTRIBUTOR_REG_GICD_IGROUPR0 = 0x0080,
    HV_GIC_DISTRIBUTOR_REG_GICD_ISENABLER0 = 0x0100,
    HV_GIC_DISTRIBUTOR_REG_GICD_ICENABLER0 = 0x0180,
    HV_GIC_DISTRIBUTOR_REG_GICD_ISPENDR0 = 0x0200,
    HV_GIC_DISTRIBUTOR_REG_GICD_ICPENDR0 = 0x0280,
    HV_GIC_DISTRIBUTOR_REG_GICD_ISACTIVER0 = 0x0300,
    HV_GIC_DISTRIBUTOR_REG_GICD_ICACTIVER0 = 0x0380,
    HV_GIC_DISTRIBUTOR_REG_GICD_IPRIORITYR0 = 0x0400,
    HV_GIC_DISTRIBUTOR_REG_GICD_ICFGR0 = 0x0c00,
    HV_GIC_DISTRIBUTOR_REG_GICD_IROUTER32 = 0x6100,
};
enum {
    HV_GIC_REDISTRIBUTOR_REG_GICR_IGROUPR0 = 0x10080,
    HV_GIC_REDISTRIBUTOR_REG_GICR_ISENABLER0 = 0x10100,
    HV_GIC_REDISTRIBUTOR_REG_GICR_ICENABLER0 = 0x10180,
    HV_GIC_REDISTRIBUTOR_REG_GICR_ISPENDR0 = 0x10200,
    HV_GIC_REDISTRIBUTOR_REG_GICR_ICPENDR0 = 0x10280,
    HV_GIC_REDISTRIBUTOR_REG_GICR_ISACTIVER0 = 0x10300,
    HV_GIC_REDISTRIBUTOR_REG_GICR_ICACTIVER0 = 0x10380,
    HV_GIC_REDISTRIBUTOR_REG_GICR_IPRIORITYR0 = 0x10400,
    HV_GIC_REDISTRIBUTOR_REG_GICR_ICFGR1 = 0x10c04,
};
enum {
    HV_GIC_ICC_REG_PMR_EL1 = 0xc230,
    HV_GIC_ICC_REG_BPR0_EL1 = 0xc643,
    HV_GIC_ICC_REG_AP0R0_EL1 = 0xc644,
    HV_GIC_ICC_REG_AP1R0_EL1 = 0xc648,
    HV_GIC_ICC_REG_BPR1_EL1 = 0xc663,
    HV_GIC_ICC_REG_CTLR_EL1 = 0xc664,
    HV_GIC_ICC_REG_SRE_EL1 = 0xc665,
    HV_GIC_ICC_REG_IGRPEN0_EL1 = 0xc666,
    HV_GIC_ICC_REG_IGRPEN1_EL1 = 0xc667,
};
enum {
    HV_GIC_ICH_REG_AP0R0_EL2 = 0xe640,
    HV_GIC_ICH_REG_AP1R0_EL2 = 0xe648,
    HV_GIC_ICH_REG_HCR_EL2 = 0xe658,
    HV_GIC_ICH_REG_VMCR_EL2 = 0xe65f,
    HV_GIC_ICH_REG_LR0_EL2 = 0xe660, /* LR0..LR15 are consecutive */
};

/* SME (macOS 15.2): the Z and P registers are numbered from 0 */
enum {
    HV_SME_Z_REG_0,
    HV_SME_Z_REG_1,
    HV_SME_Z_REG_2,
    HV_SME_Z_REG_3,
    HV_SME_Z_REG_4,
    HV_SME_Z_REG_5,
    HV_SME_Z_REG_6,
    HV_SME_Z_REG_7,
    HV_SME_Z_REG_8,
    HV_SME_Z_REG_9,
    HV_SME_Z_REG_10,
    HV_SME_Z_REG_11,
    HV_SME_Z_REG_12,
    HV_SME_Z_REG_13,
    HV_SME_Z_REG_14,
    HV_SME_Z_REG_15,
    HV_SME_Z_REG_16,
    HV_SME_Z_REG_17,
    HV_SME_Z_REG_18,
    HV_SME_Z_REG_19,
    HV_SME_Z_REG_20,
    HV_SME_Z_REG_21,
    HV_SME_Z_REG_22,
    HV_SME_Z_REG_23,
    HV_SME_Z_REG_24,
    HV_SME_Z_REG_25,
    HV_SME_Z_REG_26,
    HV_SME_Z_REG_27,
    HV_SME_Z_REG_28,
    HV_SME_Z_REG_29,
    HV_SME_Z_REG_30,
    HV_SME_Z_REG_31,
};
enum {
    HV_SME_P_REG_0,
    HV_SME_P_REG_1,
    HV_SME_P_REG_2,
    HV_SME_P_REG_3,
    HV_SME_P_REG_4,
    HV_SME_P_REG_5,
    HV_SME_P_REG_6,
    HV_SME_P_REG_7,
    HV_SME_P_REG_8,
    HV_SME_P_REG_9,
    HV_SME_P_REG_10,
    HV_SME_P_REG_11,
    HV_SME_P_REG_12,
    HV_SME_P_REG_13,
    HV_SME_P_REG_14,
    HV_SME_P_REG_15,
};
#define HV_ILLEGAL_GUEST_STATE ((hv_return_t)0xfae94004)

/* clang's availability attribute, used on the macOS 15.2 SME code */
#define API_AVAILABLE(...)

/* HV_SYS_REG_* are generated by scripts/lib/headers.sh from QEMU's hvf_sreg_match table */
#include "hvf-sysregs.h"

/*
 * Functions of the framework, resolved at run time. X(return type, name,
 * parameters)
 */
#define HVF_FUNCTIONS(X) \
    X(hv_return_t, hv_vm_create, (hv_vm_config_t config)) \
    X(hv_return_t, hv_vm_map, (void *addr, hv_ipa_t ipa, size_t size, hv_memory_flags_t flags)) \
    X(hv_return_t, hv_vm_unmap, (hv_ipa_t ipa, size_t size)) \
    X(hv_return_t, hv_vm_protect, (hv_ipa_t ipa, size_t size, hv_memory_flags_t flags)) \
    X(hv_vm_config_t, hv_vm_config_create, (void)) \
    X(hv_return_t, hv_vm_config_get_max_ipa_size, (uint32_t *ipa_bit_length)) \
    X(hv_return_t, hv_vm_config_get_default_ipa_size, (uint32_t *ipa_bit_length)) \
    X(hv_return_t, hv_vm_config_set_ipa_size, (hv_vm_config_t config, uint32_t ipa_bit_length)) \
    X(hv_return_t, hv_vcpu_create, (hv_vcpu_t *vcpu, hv_vcpu_exit_t **exit, hv_vcpu_config_t config)) \
    X(hv_return_t, hv_vcpu_destroy, (hv_vcpu_t vcpu)) \
    X(hv_return_t, hv_vcpu_run, (hv_vcpu_t vcpu)) \
    X(hv_return_t, hv_vcpus_exit, (hv_vcpu_t *vcpus, uint32_t vcpu_count)) \
    X(hv_return_t, hv_vcpu_get_reg, (hv_vcpu_t vcpu, hv_reg_t reg, uint64_t *value)) \
    X(hv_return_t, hv_vcpu_set_reg, (hv_vcpu_t vcpu, hv_reg_t reg, uint64_t value)) \
    X(hv_return_t, hv_vcpu_get_simd_fp_reg, (hv_vcpu_t vcpu, hv_simd_fp_reg_t reg, hv_simd_fp_uchar16_t *value)) \
    X(hv_return_t, hv_vcpu_set_simd_fp_reg, (hv_vcpu_t vcpu, hv_simd_fp_reg_t reg, hv_simd_fp_uchar16_t value)) \
    X(hv_return_t, hv_vcpu_get_sys_reg, (hv_vcpu_t vcpu, hv_sys_reg_t reg, uint64_t *value)) \
    X(hv_return_t, hv_vcpu_set_sys_reg, (hv_vcpu_t vcpu, hv_sys_reg_t reg, uint64_t value)) \
    X(hv_return_t, hv_vcpu_set_pending_interrupt, (hv_vcpu_t vcpu, hv_interrupt_type_t type, bool pending)) \
    X(hv_return_t, hv_vcpu_set_trap_debug_exceptions, (hv_vcpu_t vcpu, bool value)) \
    X(hv_return_t, hv_vcpu_set_trap_debug_reg_accesses, (hv_vcpu_t vcpu, bool value)) \
    X(hv_return_t, hv_vcpu_set_vtimer_mask, (hv_vcpu_t vcpu, bool vtimer_is_masked)) \
    X(hv_return_t, hv_vcpu_set_vtimer_offset, (hv_vcpu_t vcpu, uint64_t vtimer_offset)) \
    X(hv_return_t, hv_vcpu_get_exec_time, (hv_vcpu_t vcpu, uint64_t *time)) \
    X(hv_vcpu_config_t, hv_vcpu_config_create, (void)) \
    X(hv_return_t, hv_vcpu_config_get_feature_reg, (hv_vcpu_config_t config, hv_feature_reg_t feature_reg, uint64_t *value))

/*
 * Functions added by macOS 15 (nested virtualization, the in-kernel GIC) and
 * by macOS 15.2 (SME), resolved if present. X(return type, name, parameters,
 * arguments). They are wrapped in functions rather than macros: QEMU defines
 * function-like macros of the same names around some of them.
 */
#define HVF_MACOS15_FUNCTIONS(X) \
    X(hv_return_t, hv_vm_config_get_el2_supported, (bool *el2_supported), (el2_supported)) \
    X(hv_return_t, hv_vm_config_set_el2_enabled, (hv_vm_config_t config, bool el2_enabled), (config, el2_enabled)) \
    X(hv_gic_config_t, hv_gic_config_create, (void), ()) \
    X(hv_return_t, hv_gic_config_set_distributor_base, (hv_gic_config_t config, hv_ipa_t base), (config, base)) \
    X(hv_return_t, hv_gic_config_set_redistributor_base, (hv_gic_config_t config, hv_ipa_t base), (config, base)) \
    X(hv_return_t, hv_gic_create, (hv_gic_config_t config), (config)) \
    X(hv_return_t, hv_gic_set_spi, (uint32_t intid, bool level), (intid, level)) \
    X(hv_return_t, hv_gic_get_distributor_reg, (hv_gic_distributor_reg_t reg, uint64_t *value), (reg, value)) \
    X(hv_return_t, hv_gic_set_distributor_reg, (hv_gic_distributor_reg_t reg, uint64_t value), (reg, value)) \
    X(hv_return_t, hv_gic_get_redistributor_reg, (hv_vcpu_t vcpu, hv_gic_redistributor_reg_t reg, uint64_t *value), (vcpu, reg, value)) \
    X(hv_return_t, hv_gic_set_redistributor_reg, (hv_vcpu_t vcpu, hv_gic_redistributor_reg_t reg, uint64_t value), (vcpu, reg, value)) \
    X(hv_return_t, hv_gic_get_icc_reg, (hv_vcpu_t vcpu, hv_gic_icc_reg_t reg, uint64_t *value), (vcpu, reg, value)) \
    X(hv_return_t, hv_gic_set_icc_reg, (hv_vcpu_t vcpu, hv_gic_icc_reg_t reg, uint64_t value), (vcpu, reg, value)) \
    X(hv_return_t, hv_gic_get_ich_reg, (hv_vcpu_t vcpu, hv_gic_ich_reg_t reg, uint64_t *value), (vcpu, reg, value)) \
    X(hv_return_t, hv_gic_set_ich_reg, (hv_vcpu_t vcpu, hv_gic_ich_reg_t reg, uint64_t value), (vcpu, reg, value)) \
    X(hv_return_t, hv_gic_set_state, (const void *gic_state_data, size_t gic_state_size), (gic_state_data, gic_state_size)) \
    X(hv_gic_state_t, hv_gic_state_create, (void), ()) \
    X(hv_return_t, hv_gic_state_get_size, (hv_gic_state_t state, size_t *gic_state_size), (state, gic_state_size)) \
    X(hv_return_t, hv_gic_state_get_data, (hv_gic_state_t state, void *gic_state_data), (state, gic_state_data))

#define HVF_MACOS15_2_FUNCTIONS(X) \
    X(hv_return_t, hv_sme_config_get_max_svl_bytes, (size_t *value), (value)) \
    X(hv_return_t, hv_vcpu_get_sme_state, (hv_vcpu_t vcpu, hv_vcpu_sme_state_t *sme_state), (vcpu, sme_state)) \
    X(hv_return_t, hv_vcpu_set_sme_state, (hv_vcpu_t vcpu, const hv_vcpu_sme_state_t *sme_state), (vcpu, sme_state)) \
    X(hv_return_t, hv_vcpu_get_sme_z_reg, (hv_vcpu_t vcpu, hv_sme_z_reg_t reg, uint8_t *value, size_t length), (vcpu, reg, value, length)) \
    X(hv_return_t, hv_vcpu_set_sme_z_reg, (hv_vcpu_t vcpu, hv_sme_z_reg_t reg, const uint8_t *value, size_t length), (vcpu, reg, value, length)) \
    X(hv_return_t, hv_vcpu_get_sme_p_reg, (hv_vcpu_t vcpu, hv_sme_p_reg_t reg, uint8_t *value, size_t length), (vcpu, reg, value, length)) \
    X(hv_return_t, hv_vcpu_set_sme_p_reg, (hv_vcpu_t vcpu, hv_sme_p_reg_t reg, const uint8_t *value, size_t length), (vcpu, reg, value, length)) \
    X(hv_return_t, hv_vcpu_get_sme_za_reg, (hv_vcpu_t vcpu, uint8_t *value, size_t length), (vcpu, value, length)) \
    X(hv_return_t, hv_vcpu_set_sme_za_reg, (hv_vcpu_t vcpu, const uint8_t *value, size_t length), (vcpu, value, length)) \
    X(hv_return_t, hv_vcpu_get_sme_zt0_reg, (hv_vcpu_t vcpu, hv_sme_zt0_uchar64_t *value), (vcpu, value)) \
    X(hv_return_t, hv_vcpu_set_sme_zt0_reg, (hv_vcpu_t vcpu, const hv_sme_zt0_uchar64_t *value), (vcpu, value))

typedef struct mach_timebase_info {
    uint32_t numer;
    uint32_t denom;
} mach_timebase_info_data_t;

/* Functions from libSystem that the accelerator also uses */
#define HVF_SYSTEM_FUNCTIONS(X) \
    X(uint64_t, mach_absolute_time, (void)) \
    X(int, mach_timebase_info, (mach_timebase_info_data_t *info)) \
    X(void, os_release, (void *object))

struct HVFDispatch {
    bool loaded;
    bool macos15;   /* the HVF_MACOS15_FUNCTIONS are present */
    bool macos15_2; /* the HVF_MACOS15_2_FUNCTIONS are present */
#define HVF_MEMBER(ret, name, args) ret (*name) args;
    HVF_FUNCTIONS(HVF_MEMBER)
#define HVF_MEMBER4(ret, name, params, args) ret (*name) params;
    HVF_MACOS15_FUNCTIONS(HVF_MEMBER4)
    HVF_MACOS15_2_FUNCTIONS(HVF_MEMBER4)
#undef HVF_MEMBER4
    HVF_SYSTEM_FUNCTIONS(HVF_MEMBER)
#undef HVF_MEMBER
};

extern struct HVFDispatch hvf_dispatch;

/* Loads the framework; false (with a message) when it is not available */
struct Error;
bool hvf_cosmo_load(struct Error **errp);

/* Calls made before hvf_cosmo_load() succeeded are a bug */
void hvf_cosmo_not_loaded(void) __attribute__((noreturn));
static inline struct HVFDispatch *hvf_fns(void)
{
    if (!hvf_dispatch.loaded) {
        hvf_cosmo_not_loaded();
    }
    return &hvf_dispatch;
}

#ifndef HVF_NO_REDIRECT
#define hv_vm_create (hvf_fns()->hv_vm_create)
#define hv_vm_map (hvf_fns()->hv_vm_map)
#define hv_vm_unmap (hvf_fns()->hv_vm_unmap)
#define hv_vm_protect (hvf_fns()->hv_vm_protect)
#define hv_vm_config_create (hvf_fns()->hv_vm_config_create)
#define hv_vm_config_get_max_ipa_size (hvf_fns()->hv_vm_config_get_max_ipa_size)
#define hv_vm_config_get_default_ipa_size (hvf_fns()->hv_vm_config_get_default_ipa_size)
#define hv_vm_config_set_ipa_size (hvf_fns()->hv_vm_config_set_ipa_size)
#define hv_vcpu_create (hvf_fns()->hv_vcpu_create)
#define hv_vcpu_destroy (hvf_fns()->hv_vcpu_destroy)
#define hv_vcpu_run (hvf_fns()->hv_vcpu_run)
#define hv_vcpus_exit (hvf_fns()->hv_vcpus_exit)
#define hv_vcpu_get_reg (hvf_fns()->hv_vcpu_get_reg)
#define hv_vcpu_set_reg (hvf_fns()->hv_vcpu_set_reg)
#define hv_vcpu_get_simd_fp_reg (hvf_fns()->hv_vcpu_get_simd_fp_reg)
#define hv_vcpu_set_simd_fp_reg (hvf_fns()->hv_vcpu_set_simd_fp_reg)
#define hv_vcpu_get_sys_reg (hvf_fns()->hv_vcpu_get_sys_reg)
#define hv_vcpu_set_sys_reg (hvf_fns()->hv_vcpu_set_sys_reg)
#define hv_vcpu_set_pending_interrupt (hvf_fns()->hv_vcpu_set_pending_interrupt)
#define hv_vcpu_set_trap_debug_exceptions (hvf_fns()->hv_vcpu_set_trap_debug_exceptions)
#define hv_vcpu_set_trap_debug_reg_accesses (hvf_fns()->hv_vcpu_set_trap_debug_reg_accesses)
#define hv_vcpu_set_vtimer_mask (hvf_fns()->hv_vcpu_set_vtimer_mask)
#define hv_vcpu_set_vtimer_offset (hvf_fns()->hv_vcpu_set_vtimer_offset)
#define hv_vcpu_get_exec_time (hvf_fns()->hv_vcpu_get_exec_time)
/* wrappers for the functions macOS 15 and 15.2 added */
#define HVF_WRAP(ret, name, params, args) \
    static inline ret name params { return hvf_fns()->name args; }
HVF_MACOS15_FUNCTIONS(HVF_WRAP)
HVF_MACOS15_2_FUNCTIONS(HVF_WRAP)
#undef HVF_WRAP

/* QEMU's "if (__builtin_available(macOS 15.2, *))": the run-time check */
static inline bool hvf_available(const char *spec)
{
    return strstr(spec, "15.2") ? hvf_fns()->macos15_2 : hvf_fns()->macos15;
}
#define __builtin_available(...) hvf_available(#__VA_ARGS__)
#define hv_vcpu_config_create (hvf_fns()->hv_vcpu_config_create)
#define hv_vcpu_config_get_feature_reg (hvf_fns()->hv_vcpu_config_get_feature_reg)
#define mach_absolute_time (hvf_fns()->mach_absolute_time)
#define mach_timebase_info (hvf_fns()->mach_timebase_info)
#define os_release (hvf_fns()->os_release)
#endif /* HVF_NO_REDIRECT */

#endif /* COSMO_HYPERVISOR_H */
