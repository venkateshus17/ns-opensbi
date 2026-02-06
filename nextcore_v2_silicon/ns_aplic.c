#include <sbi/riscv_asm.h>
#include <sbi/sbi_console.h>
#include <sbi/riscv_io.h>
#include <ns_aplic.h>

static inline uint32_t aplic_read(uint64_t domain, uint64_t reg)
{
    return readl((void *)(APLIC_BASE_ADDR(domain) + reg));
}

static inline void aplic_write(uint64_t domain, uint64_t reg, uint32_t value)
{
    writel(value, (void *)(APLIC_BASE_ADDR(domain) + reg));
}

static inline void aplic_set_msi_address(uint64_t domain, uint32_t core)
{
    uint64_t msicfg_reg = ((domain) ? APLIC_S_CORE0_MSICFG : APLIC_M_CORE0_MSICFG) + (core * sizeof(uint32_t));
    uint64_t msicfg_data = ((domain) ? 0x00007e08 : 0x00007e00) + (core * 0x10000);  // Core1 offset is 0x10000, not 4

    sbi_printf("  Writing MSI config: domain=%lu core=%u reg=0x%lx data=0x%lx\n",
               domain, core, msicfg_reg, msicfg_data);
    
    aplic_write(APLIC_M, msicfg_reg, msicfg_data);  // Always write via M-mode base
    
    // Enable register-driven mode (chicken bit)
    uint32_t ctrl_bit = (domain) ? BIT(8 + core) : BIT(core);  // Fixed: S-mode uses bits 8-9
    uint32_t ctrl_val = aplic_read(APLIC_M, APLIC_NS_APLIC_CTRL);
    ctrl_val |= ctrl_bit;
    aplic_write(APLIC_M, APLIC_NS_APLIC_CTRL, ctrl_val);
    
    sbi_printf("  NS_APLIC_CTRL = 0x%x (set bit %u)\n", ctrl_val, (domain) ? (8 + core) : core);
}

uint32_t aplic_get_domaincfg(uint64_t domain)
{
    return aplic_read(domain, APLIC_DOMAINCFG);
}

void aplic_set_domaincfg(uint64_t domain, uint32_t domaincfg)
{
    aplic_write(domain, APLIC_DOMAINCFG, domaincfg);
}

void aplic_enable_domain(uint64_t domain)
{
    uint32_t domaincfg = aplic_get_domaincfg(domain);

    /* enable interrupt delivery from the domain */
    domaincfg |= APLIC_DOMAINCFG_IE_BIT;
    aplic_set_domaincfg(domain, domaincfg);
}

void aplic_set_delivery_mode_direct(uint64_t domain)
{
    uint32_t domaincfg = aplic_get_domaincfg(domain);
    domaincfg &= ~APLIC_DOMAINCFG_DM_BIT;  // Clear DM bit for direct mode
    aplic_set_domaincfg(domain, domaincfg);
}

void aplic_set_delivery_mode_msi(uint64_t domain)
{
    // NextSilicon hardware uses custom NS_DOMAINCFG registers, not standard APLIC DOMAINCFG
    uint32_t reg = (domain) ? APLIC_NS_S_DOMAINCFG : APLIC_NS_M_DOMAINCFG;
    
    sbi_printf("  Setting MSI mode via NS register 0x%x (domain=%lu)\n", reg, domain);
    
    // Write to NextSilicon-specific DOMAINCFG register (always via M-mode base)
    aplic_write(APLIC_M, reg, APLIC_NS_DOMAINCFG_DM_BIT);
    
    // Read back to verify
    uint32_t readback = aplic_read(APLIC_M, reg);
    sbi_printf("  NS_DOMAINCFG[%lu] = 0x%x (expected 0x1)\n", domain, readback);
}

void aplic_set_clrip(uint64_t domain, uint64_t reg_num, uint32_t value)
{
    aplic_write(domain, APLIC_IN_CLRIP_BASE + reg_num * sizeof(uint32_t), value);
}

void aplic_set_clrie(uint64_t domain, uint64_t reg_num, uint32_t value)
{
    aplic_write(domain, APLIC_CLRIE_BASE + reg_num * sizeof(uint32_t), value);
}

void aplic_clear_all(uint64_t domain)
{
    /* clear pending interrupts (if possible) */
    for (int reg = APLIC_MIN_IRQ_REG; reg <= APLIC_MAX_IMPL_IRQ_REG; ++reg) {
        aplic_set_clrip(domain, reg, APLIC_REG_ALL_BITS_MASK);
        aplic_set_clrie(domain, reg, APLIC_REG_ALL_BITS_MASK);
    }
}

void aplic_set_sourcecfg(uint64_t domain, uint64_t src, uint32_t sourcecfg)
{
    aplic_write(domain, APLIC_SOURCECFG_BASE + (src - 1) * sizeof(uint32_t), sourcecfg);
}

void aplic_delegate_source(uint64_t src)
{
    uint64_t reg_addr = APLIC_SOURCECFG_BASE + (src - 1) * sizeof(uint32_t);
    
    // Read current value
    uint32_t old_val = aplic_read(APLIC_M, reg_addr);
    sbi_printf("  M-mode sourcecfg[%lu] before: 0x%x\n", src, old_val);
    
    // First clear the register completely (write 0)
    aplic_write(APLIC_M, reg_addr, 0);
    
    // Then set ONLY the delegate bit (0x400 = BIT(10))
    // This marks the source as delegated to child domain (S-mode)
    aplic_set_sourcecfg(APLIC_M, src, APLIC_SOURCECFG_D_BIT);
    
    // Read back to verify
    uint32_t new_val = aplic_read(APLIC_M, reg_addr);
    sbi_printf("  M-mode sourcecfg[%lu] after: 0x%x (expected 0x%lx)\n", 
               src, new_val, (unsigned long)APLIC_SOURCECFG_D_BIT);
}

void aplic_delegate_all(void)
{
    for (int source = APLIC_SOURCE_MIN; source <= APLIC_SOURCE_MAX; ++source) {
        aplic_delegate_source(source);
    }
}

void aplic_set_target(uint64_t domain, uint64_t src, uint32_t target)
{
    aplic_write(domain, APLIC_TARGET_BASE + (src - 1) * sizeof(uint32_t), target);
}

void aplic_set_setie(uint64_t domain, uint64_t reg_num, uint32_t value)
{
    aplic_write(domain, APLIC_SETIE_BASE + reg_num * sizeof(uint32_t), value);
}

void aplic_set_setienum(uint64_t domain, uint64_t src)
{
    aplic_write(domain, APLIC_SETIENUM, src);
}

void aplic_setup_source_mode(uint64_t domain, uint32_t source, uint64_t mode)
{
    if (domain == APLIC_S)
        aplic_set_sourcecfg(APLIC_M, source, APLIC_SOURCECFG_D_BIT);

    aplic_set_sourcecfg(domain, source, mode);
    aplic_set_setienum(domain, source);
}

int enable_aplic(void)
{
    sbi_printf("ENABLING APLIC...\n");

    // Enable M-mode domain
    sbi_printf("Configure APLIC Machine domain...\n");
    aplic_enable_domain(APLIC_M);
    
    // Set S-mode to MSI delivery mode
    sbi_printf("Setting up MSI delivery mode...\n");
    aplic_set_delivery_mode_msi(APLIC_S);
    
    // Configure MSI doorbell address for core 0
    sbi_printf("Configuring MSI doorbell address...\n");
    aplic_set_msi_address(APLIC_S, 0);
    
    // Delegate source 4 (UART) to S-mode
    // This sets the D bit in M-mode sourcecfg, allowing S-mode to control it
    sbi_printf("Delegating UART source 4 to S-mode...\n");
    aplic_delegate_source(4);
    
    // Enable S-mode domain
    sbi_printf("Configure APLIC Supervisor domain\n");
    aplic_enable_domain(APLIC_S);
    
    sbi_printf("APLIC configured successfully.\n");

    return 0;
}
