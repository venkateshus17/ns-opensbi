#ifndef __APLIC_H__
#define __APLIC_H__

#include <sbi/sbi_bitops.h>

/* Common definitions */

#define AIA_REG32_BITS_IN_REG      (32)
#define AIA_REG32_POW2_BITS_IN_REG (5)
#define AIA_REG32_BYTE_OFFSET(src) ((src >> AIA_REG32_POW2_BITS_IN_REG) * sizeof(uint32_t))
#define AIA_REG32_BIT_OFFSET(src)  (src & (AIA_REG32_BITS_IN_REG - 1))
#define AIA_REG32_WORD_OFFSET(src) ((src >> AIA_REG32_POW2_BITS_IN_REG))

#define AIA_REG64_BITS_IN_REG      (64)
#define AIA_REG64_POW2_BITS_IN_REG (6)
#define AIA_REG64_BYTE_OFFSET(src) ((src >> AIA_REG64_POW2_BITS_IN_REG) * sizeof(uint64_t))
#define AIA_REG64_BIT_OFFSET(src)  (src & (AIA_REG64_BITS_IN_REG - 1))

#define AIA_REG_BITS_IN_REG      (AIA_REG64_BITS_IN_REG)
#define AIA_REG_POW2_BITS_IN_REG (AIA_REG64_POW2_BITS_IN_REG)
#define AIA_REG_BYTE_OFFSET(src) (AIA_REG64_BYTE_OFFSET(src))
#define AIA_REG_BIT_OFFSET(src)  (AIA_REG64_BIT_OFFSET(src))

#define AIA_REG_POW2_BYTES_IN_REG (AIA_REG_POW2_BITS_IN_REG - 3)
#define AIA_REG_BYTES_IN_REG      (AIA_REG_BITS_IN_REG >> 3)

#define APLIC_M (0) /* Machine level domain */
#define APLIC_S (1) /* Supervisor level domain */

#define APLIC_SOURCE_MIN   (1)
// #define APLIC_SOURCE_MAX   (127)
#define APLIC_SOURCE_LIMIT (1023)
#define APLIC_SOURCE_MAX   (31) /*NS Core*/

#define APLIC_M_BASE_ADDR (0x160000)
#define APLIC_S_BASE_ADDR (0x600000)

#define APLIC_REG_ALL_BITS_MASK (0xFFFFFFFF)

#define APLIC_BASE_ADDR(domain) ((domain) ? APLIC_S_BASE_ADDR : APLIC_M_BASE_ADDR)

/* DOMAINCFG */
#define APLIC_DOMAINCFG (0x0000)
#define APLIC_NS_M_DOMAINCFG (0x5000) /* Domain config Delivery Mode (DM) bit for Machine mode */
#define APLIC_NS_S_DOMAINCFG (0x5004) /* Domain config Delivery Mode (DM) bit for Machine mode */

#define APLIC_NS_DOMAINCFG_DM_SHIFT    (0)   /* domaincfg[0:0] Delivery Mode (0 - direct, 1 - MSI) */
#define APLIC_NS_DOMAINCFG_DM_MASK     (0x1) /* domaincfg[0:0] Delivery Mode (0 - direct, 1 - MSI) */
#define APLIC_NS_DOMAINCFG_DM_BIT      BIT(APLIC_NS_DOMAINCFG_DM_SHIFT)

#define APLIC_DOMAINCFG_DM_SHIFT    (2)   /* domaincfg[2:2] Delivery Mode (0 - direct, 1 - MSI) */
#define APLIC_DOMAINCFG_DM_MASK     (0x1) /* domaincfg[2:2] Delivery Mode (0 - direct, 1 - MSI) */
#define APLIC_DOMAINCFG_DM_BIT      BIT(APLIC_DOMAINCFG_DM_SHIFT)
#define APLIC_DOMAINCFG_CM_SHIFT    (6)   /* domaincfg[6:6] Compatibility Mode */
#define APLIC_DOMAINCFG_CM_MASK     (0x1) /* domaincfg[6:6] Compatibility Mode */
#define APLIC_DOMAINCFG_CM_BIT      BIT(APLIC_DOMAINCFG_CM_SHIFT)
#define APLIC_DOMAINCFG_IE_SHIFT    (8)   /* domaincfg[8:8] Interrupt Enable */
#define APLIC_DOMAINCFG_IE_MASK     (0x1) /* domaincfg[8:8] Interrupt Enable */
#define APLIC_DOMAINCFG_IE_BIT      BIT(APLIC_DOMAINCFG_IE_SHIFT)
#define APLIC_DOMAINCFG_MAGIC       (0x80)
#define APLIC_DOMAINCFG_MAGIC_SHIFT (24)
#define APLIC_DOMAINCFG_MAGIC_MASK  (0xff)

/* SOURCECFG */
#define APLIC_SOURCECFG_BASE (0x0004) /* sourcecfg_base[1..1023] */

#define APLIC_SOURCECFG_D_SHIFT (10)  /* sourcecfg[10:10] Delegate */
#define APLIC_SOURCECFG_D_MASK  (0x1) /* sourcecfg[10:10] Delegate */
#define APLIC_SOURCECFG_D_BIT   BIT(APLIC_SOURCECFG_D_SHIFT)

#define APLIC_SOURCECFG_CHILD_INDEX_SHIFT (0)     /* sourcecfg[8:0] (if D==1) */
#define APLIC_SOURCECFG_CHILD_INDEX_MASK  (0x1ff) /* sourcecfg[8:0] (if D==1) */

#define APLIC_SOURCECFG_SM_SHIFT    (0)   /* sourcecfg[2:0] Source Mode (if D==0) */
#define APLIC_SOURCECFG_SM_MASK     (0x7) /* sourcecfg[2:0] Source Mode (if D==0) */
#define APLIC_SOURCECFG_SM_INACTIVE (0)   /* Inactive in this domain (and not delegated) */
#define APLIC_SOURCECFG_SM_DETACH   (1)   /* Active, detached from the source wire */
#define APLIC_SOURCECFG_SM_EDGE1    (4)   /* Active, edge-sensitive; asserted on rising edge */
#define APLIC_SOURCECFG_SM_EDGE0    (5)   /* Active, edge-sensitive; asserted on falling edge */
#define APLIC_SOURCECFG_SM_LEVEL1   (6)   /* Active, level-sensitive; asserted when high */
#define APLIC_SOURCECFG_SM_LEVEL0   (7)   /* Active, level-sensitive; asserted when low */

/* MSI address configuration NS core specific */
#define APLIC_M_CORE0_MSICFG (0x5004) /* msi destination address for core0 in machine domain */
#define APLIC_M_CORE1_MSICFG (0x5008) /* msi destination address for core1 in machine domain */
#define APLIC_NS_APLIC_CTRL (0x5044)

#define APLIC_NS_APLIC_CTRL_M_CORE0_MSICFG_ADDR_BIT BIT(0) /* chicken bit for msi address: 0 - hard-coded 1 - register driven */
#define APLIC_NS_APLIC_CTRL_M_CORE1_MSICFG_ADDR_BIT BIT(1) /* chicken bit for msi address: 0 - hard-coded 1 - register driven */

#define APLIC_S_CORE0_MSICFG (0x5024) /* msi destination address for core0 in supervisor domain */
#define APLIC_S_CORE1_MSICFG (0x5028) /* msi destination address for core1 in supervisor domain */

#define APLIC_NS_APLIC_CTRL_S_CORE0_MSICFG_ADDR_BIT BIT(8) /* chicken bit for msi address: 0 - hard-coded 1 - register driven */
#define APLIC_NS_APLIC_CTRL_S_CORE1_MSICFG_ADDR_BIT BIT(9) /* chicken bit for msi address: 0 - hard-coded 1 - register driven */

#define APLIC_MSICFG_CORE_MASK (0xf << 12)
#define APLIC_MSICFG_BASE_ADDRESS_MASK (0xfffff << 12)
#define APLIC_MSICFG_ADDRESS_MASK (0xfff)

/* MSIADDRCFG (machine-level interrupt domains only) */
#define  APLIC_MMSIADDRCFG  (0x1BC0) /* mmsiaddrcfg[31:0] Low Base PPN (Physical Page Number) */
#define APLIC_MMSIADDRCFGH (0x1BC4) /* mmsiaddrcfgh */

#define APLIC_MMSIADDRCFGH_LOCKED_SHIFT                                                            \
    (31) /* mmsiaddrcfgh[31] L (Locked) affects smsiaddrcfg(h) too */
#define APLIC_MMSIADDRCFGH_LOCKED_MASK (0x1) /* mmsiaddrcfgh[31] L (Locked) */
#define APLIC_MMSIADDRCFGH_L_BIT       BIT(APLIC_MMSIADDRCFGH_LOCKED_SHIFT)
#define APLIC_MMSIADDRCFGH_HHXS_SHIFT  (24)   /* mmsiaddrcfgh[28:24] HHXS (High Hart Index Shift) */
#define APLIC_MMSIADDRCFGH_HHXS_MASK   (0x1f) /* mmsiaddrcfgh[28:24] HHXS (High Hart Index Shift) */
#define APLIC_MMSIADDRCFGH_LHXS_SHIFT  (20)   /* mmsiaddrcfgh[22:20] LHXS (Low Hart Index Shift) */
#define APLIC_MMSIADDRCFGH_LHXS_MASK   (0x7)  /* mmsiaddrcfgh[22:20] LHXS (Low Hart Index Shift) */
#define APLIC_MMSIADDRCFGH_HHXW_SHIFT  (16)   /* mmsiaddrcfgh[18:16] HHXW (High Hart Index Width) */
#define APLIC_MMSIADDRCFGH_HHXW_MASK   (0x7)  /* mmsiaddrcfgh[18:16] HHXW (High Hart Index Width) */
#define APLIC_MMSIADDRCFGH_LHXW_SHIFT  (12)   /* mmsiaddrcfgh[15:12] LHXW (Low Hart Index Width) */
#define APLIC_MMSIADDRCFGH_LHXW_MASK   (0xF)  /* mmsiaddrcfgh[15:12] LHXW (Low Hart Index Width) */
#define APLIC_MMSIADDRCFGH_HBPPN_SHIFT                                                             \
    (0) /* mmsiaddrcfgh[11:0] High Base PPN (Physical Page Number) */
#define APLIC_MMSIADDRCFGH_HBPPN_MASK                                                              \
    (0xfff) /* mmsiaddrcfgh[11:0] High Base PPN (Physical Page Number) */

#define IMSIC_MMIO_PAGE_SHIFT       (12)
#define APLIC_LHXW_M                (3)
#define APLIC_LHXS_M                (4)
#define APLIC_HHXW_M                (0)
#define APLIC_HHXS_M                (2 * IMSIC_MMIO_PAGE_SHIFT)
#define APLIC_xMSIADDRCFG_PPN_SHIFT (12)

#define APLIC_xMSIADDRCFG_PPN_HART(__lhxs)      ((1UL << (__lhxs)) - 1)
#define APLIC_xMSIADDRCFG_PPN_LHX_MASK(__lhxw)  ((1UL << (__lhxw)) - 1)
#define APLIC_xMSIADDRCFG_PPN_LHX_SHIFT(__lhxs) ((__lhxs))
#define APLIC_xMSIADDRCFG_PPN_LHX(__lhxw, __lhxs)                                                  \
    (APLIC_xMSIADDRCFG_PPN_LHX_MASK(__lhxw) << APLIC_xMSIADDRCFG_PPN_LHX_SHIFT(__lhxs))

#define APLIC_xMSIADDRCFG_PPN_HHX_MASK(__hhxw)  ((1UL << (__hhxw)) - 1)
#define APLIC_xMSIADDRCFG_PPN_HHX_SHIFT(__hhxs) ((__hhxs) + APLIC_xMSIADDRCFG_PPN_SHIFT)
#define APLIC_xMSIADDRCFG_PPN_HHX(__hhxw, __hhxs)                                                  \
    (APLIC_xMSIADDRCFG_PPN_HHX_MASK(__hhxw) << APLIC_xMSIADDRCFG_PPN_HHX_SHIFT(__hhxs))

#define APLIC_SMSIADDRCFG  (0x1BC8) /* smsiaddrcfg[31:0] Low Base PPN (Physical Page Number) */
#define APLIC_SMSIADDRCFGH (0x1BCC) /* smsiaddrcfgh */

#define APLIC_SMSIADDRCFGH_LHXS_SHIFT (20)  /* smsiaddrcfgh[22:20] LHXS (Low Hart Index Shift) */
#define APLIC_SMSIADDRCFGH_LHXS_MASK  (0x7) /* smsiaddrcfgh[22:20] LHXS (Low Hart Index Shift) */
#define APLIC_SMSIADDRCFGH_HBPPN_SHIFT                                                             \
    (0) /* smsiaddrcfgh[11:0] High Base PPN (Physical Page Number) */
#define APLIC_SMSIADDRCFGH_HBPPN_MASK                                                              \
    (0xfff) /* smsiaddrcfgh[11:0] High Base PPN (Physical Page Number) */

/* set/clear interrupt */
#define APLIC_MIN_IRQ_REG      (0)  /* relates to setip[], in_clrip[], setie[], clrie[] */
#define APLIC_MAX_IRQ_REG      (31) /* relates to setip[], in_clrip[], setie[], clrie[] */
#define APLIC_MAX_IMPL_IRQ_REG (AIA_REG32_WORD_OFFSET(APLIC_SOURCE_MAX))

#define APLIC_SETIP_BASE (0x1c00) /* setip[0..31] Set interrupt-pending bit */
#define APLIC_SETIPNUM   (0x1cdc) /* setipnum Set interrupt-pending bit by number (1..1023) */

#define APLIC_IN_CLRIP_BASE (0x1d00) /* in_clrip[0..31] */
#define APLIC_CLRIPNUM      (0x1ddc) /* clripnum */

#define APLIC_SETIE_BASE (0x1e00) /* setie[0..31] */
#define APLIC_SETIENUM   (0x1edc) /* setienum */

#define APLIC_CLRIE_BASE (0x1f00) /* clrie[0..31] */
#define APLIC_CLRIENUM   (0x1fdc) /* clrienum */

/* TARGET */
#define APLIC_TARGET_BASE (0x3004) /* target_base[1..1023] */

#define APLIC_TARGET_HART_IDX_SHIFT  (18) /* target[31:18] Hart index */
#define APLIC_TARGET_HART_IDX_MASK   (0x3fff)
#define APLIC_TARGET_IPRIO_SHIFT     (0)     /* target[7:0]   Priority (if DM==0) */
#define APLIC_TARGET_IPRIO_MASK      (0xff)  /* target[7:0]   Priority (if DM==0) */
#define APLIC_TARGET_GUEST_IDX_SHIFT (12)    /* target[17:12] Guest index (if DM==1) */
#define APLIC_TARGET_GUEST_IDX_MASK  (0x3f)  /* target[17:12] Guest index (if DM==1) */
#define APLIC_TARGET_EIID_SHIFT      (0)     /* target[10:0]  Ext Interrupt Identity (if DM==1) */
#define APLIC_TARGET_EIID_MASK       (0x7ff) /* target[10:0]  Ext Interrupt Identity (if DM==1) */

/* Interrupt delivery control (IDC) */

#define APLIC_REGION_SIZE_MIN (0x4000)
#define APLIC_IDC_BASE        (APLIC_REGION_SIZE_MIN)
#define APLIC_IDC_SIZE        (32)  /* Each IDC is 32 bytes */

#define APLIC_IDC_IDELIVERY   (0x00)  /* Interrupt delivery enable */
#define APLIC_IDC_IFORCE      (0x04)  /* Interrupt force */
#define APLIC_IDC_ITHRESHOLD  (0x08)  /* Interrupt threshold */
#define APLIC_IDC_TOPI        (0x18)  /* Top pending interrupt */
#define APLIC_IDC_CLAIMI      (0x1c)  /* Claim interrupt */

#define APLIC_IDELIVERY_ENABLE  (1)
#define APLIC_IDELIVERY_DISABLE (0)
#define APLIC_ITHRESHOLD_ENABLE (0)   /* Threshold 0 = all priorities can interrupt */
#define APLIC_ITHRESHOLD_DISABLE (1)  /* Threshold 1 = only priority 0 (none) */

int enable_aplic(void);

#endif