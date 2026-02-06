#include <sbi/riscv_asm.h>
#include <sbi/riscv_encoding.h>
#include <sbi/sbi_const.h>
#include <sbi/sbi_types.h>
#include <sbi/sbi_platform.h>
#include <sbi/sbi_domain.h>
#include <sbi/sbi_timer.h>
#include <sbi/riscv_io.h>
#include <sbi/sbi_console.h>
#include <sbi/sbi_hart.h>
#include <sbi/sbi_ipi.h>
#include <sbi_utils/serial/uart8250.h>
#include <sbi_utils/irqchip/plic.h>
#include <ns_aplic.h>
#include <sbi/sbi_hsm.h>
#include <sbi/sbi_system.h>
#include <sbi/sbi_pmu.h>


#define LOAD_UBOOT_FROM_FLASH 	  (0)

#define ENABLE_QSPI			      (0)
#define ENABLE_XIP			      (0)

#define BAUDRATE_MIN_DIVISOR (2)
#define SPI_TRANSFER_MODE_WRITE (0x1)
#define SPI_TRANSFER_MODE_EEPROM (0x3)
#define SPI_DATA_FRAME_SIZE_8BITS (0x07)
#define SPI_DATA_FRAME_SIZE_32BITS (0x1F)
#define SPI_FRAME_FORMAT_QUAD (2)
#define SPI_TRANSFER_TYPE_ONE_FOUR_FOUR (1)
#define SPI_ADDRESS_LENGTH_ADDRESS_24BITS (6)
#define SPI_ADDRESS_LENGTH_ADDRESS_32BITS (8)
#define SPI_INSTRUCTION_LENGTH_8BIT (2)

#define SPI_WAIT_DUMMY_CYCLES (4)
#define SPI_PERFORMANCE_ENHANCE_CYCLES (2)

#define SELECT_SLAVE (1)
#define DESELECT_SLAVE (0)
// #define FLASH_COMMAND_READ_QUAD_IO (0xE7)
#define FLASH_COMMAND_READ_QUAD_IO (0xEB)
#define FLASH_COMMAND_READ_STATUS (0x05)
#define FLASH_STATUS_QE_BIT_MASK (1 << 6)

#define SPI_TRANSFER_MODE_OFFSET (8)
#define SPI_DATA_FRAME_SIZE_OFFSET (16)
#define SPI_FRAME_FORMAT_OFFSET (21)
#define SPI_TRANSFER_TYPE_OFFSET (0)
#define SPI_ADDRESS_LENGTH_OFFSET (2)
#define SPI_INSTRUCTION_LENGTH_OFFSET (8)
#define SPI_WAIT_DUMMY_CYCLES_OFFSET (11)

#define SCU_XIP_ADDR                 0x140000000     //0x8DFFD0000000UL


#define PLATFORM_QSPIM_CTRLR0     0x00000000
#define PLATFORM_QSPIM_CTRLR1     0x00000004
#define PLATFORM_QSPIM_SSIENR     0x00000008
#define PLATFORM_QSPIM_SER        0x00000010
#define PLATFORM_QSPIM_BAUDR      0x00000014
#define PLATFORM_QSPIM_RXFLR      0x00000024
#define PLATFORM_QSPIM_TXFLR      0x00000020
#define PLATFORM_QSPIM_SR 		  0x00000028
#define PLATFORM_QSPIM_IMR        0x0000002C
#define PLATFORM_QSPIM_DMACR      0x0000004C
#define PLATFORM_QSPIM_DRX        0x00000060
#define PLATFORM_QSPIM_SPI_CTRLR0 0x000000F4
#define PLATFORM_QSPIM_FIFO_DEPTH 32

/* SPIM_SR fields */
#define SPIM_SR_BUSY_BIT (0x00000001)

/*******************************************************************/

#define CONFIG_NS_APLIC (1)

#define PLATFORM_HART_COUNT 2

#define PLATFORM_MMIO_BASE 0x000100000000
#define PLATFORM_MMIO_SIZE 0x000100000000
#define PLATFORM_DDR_BASE  0x030000000000
#define PLATFORM_DDR_SIZE  0x002000000000		// Micron CXL 128 GB

#define PLATFORM_PCIE_BASE 0x000000000000
#define PLATFORM_PCIE_SIZE 0x004000000000
// #define PLATFORM_QSPIM_BASE 0x8DFF82000000
#define PLATFORM_QSPIM_BASE  0x102800000
#define PLATFORM_UART0_BASE 0x000102808000
#define PLATFORM_UART1_BASE 0x000102814000

#define PLATFORM_UART_MMIO_SIZE 0x1000
#define PLATFORM_UART_FREQ 50000000
#define PLATFORM_UART_BAUD 115200
#define PLATFORM_UART_REG_SHIFT 2
#define PLATFORM_UART_REG_WIDTH 4

#define PLATFORM_MTIMER_FREQ 100000000
#define PLATFORM_CSR_MTIME 0x7C7
#define PLATFORM_CSR_MTIMECMP 0x7C0

/* IMSIC (Incoming MSI Controller) for IPI - Machine Level */
#define IMSIC_M_BASE_ADDR 0x000000100000UL
#define IMSIC_HART_STRIDE 0x1000UL
#define IMSIC_SETEIPNUM_LE 0x00  /* Register to set interrupt pending */
#define IMSIC_CLREIPNUM_LE 0x04  /* Register to clear interrupt pending */
#define IMSIC_ADDR(hart) (IMSIC_M_BASE_ADDR + ((hart) * IMSIC_HART_STRIDE))

/* Alternative: APLIC GENMSI for generating MSI */
#define APLIC_GENMSI_ADDR (APLIC_M_BASE + 0x3000)
#define APLIC_GENMSI_BUSY_BIT (1 << 12)

/* IMSIC CSRs for indirect access */
#define CSR_MISELECT 0x350
#define CSR_MIREG 0x351

/* IMSIC registers (accessed via MISELECT/MIREG) */
#define IMSIC_EIP0 0x80  /* External interrupt pending */
#define IMSIC_EIE0 0xC0  /* External interrupt enable */

/* IPI uses interrupt identity 1 */
#define IMSIC_IPI_ID 1

#define PCIE_MEM_BASE           (0x010000000000)
#define PCIE_MEM_SIZE           (0x010000000000)

#define APLIC_S_BASE            (0x000000600000)
#define APLIC_S_SIZE            (0x8000)
#define APLIC_M_BASE            (0x000000160000)
#define APLIC_M_SIZE            (0x8000)

#define MTIMERCMP_ADDRH    0x00151004
#define MTIMERCMP_ADDRL    0x00151000

#define MTIMER_ADDRH       0x00150004
#define MTIMER_ADDRL       0x00150000

#define CSRS_BASE          0x000000000000
#define CSRS_SIZE          0x000000200000

#define MBOOT_PC_L_ADDR(hart) (0x00010000UL*hart+0x3e58UL)
#define MBOOT_PC_H_ADDR(hart) (0x00010000UL*hart+0x3e5CUL)

#define BOOTEN_ADDR(hart) (0x00010000UL*hart+0x3eb0)
#define CORE_RESET_STATUS_ADDR(hart) (0x00010000UL*hart+0x3e88)

static const struct {
	unsigned long base, size, align, flags;
} platform_memory_regions[] = {
	
	{ CSRS_BASE, CSRS_SIZE, CSRS_SIZE,
		SBI_DOMAIN_MEMREGION_READABLE | SBI_DOMAIN_MEMREGION_WRITEABLE | SBI_DOMAIN_MEMREGION_MMIO },

    { 0x00400000, 0x80000, 0x80000,
		SBI_DOMAIN_MEMREGION_READABLE | SBI_DOMAIN_MEMREGION_WRITEABLE | SBI_DOMAIN_MEMREGION_MMIO}, 

	{ APLIC_S_BASE, APLIC_S_SIZE, APLIC_S_SIZE,
		SBI_DOMAIN_MEMREGION_READABLE | SBI_DOMAIN_MEMREGION_WRITEABLE | SBI_DOMAIN_MEMREGION_MMIO },

	{ PLATFORM_MMIO_BASE, PLATFORM_MMIO_SIZE, PLATFORM_MMIO_SIZE,
		SBI_DOMAIN_MEMREGION_READABLE | SBI_DOMAIN_MEMREGION_WRITEABLE | SBI_DOMAIN_MEMREGION_MMIO },

	//PCIe mem+config space 	
	{ PCIE_MEM_BASE, PCIE_MEM_SIZE, PCIE_MEM_SIZE,
		SBI_DOMAIN_MEMREGION_READABLE | SBI_DOMAIN_MEMREGION_WRITEABLE | SBI_DOMAIN_MEMREGION_MMIO},
	//CXL mem space, use to mapp DDR memory
	{ PLATFORM_DDR_BASE, (PLATFORM_DDR_SIZE), (PLATFORM_DDR_SIZE),
		SBI_DOMAIN_MEMREGION_READABLE | SBI_DOMAIN_MEMREGION_WRITEABLE | SBI_DOMAIN_MEMREGION_EXECUTABLE |  SBI_DOMAIN_MEMREGION_MMODE },

	// Protect rest of region of CPU speculative access
	{ 0x0, 0xfffffffffffffff, 0xfffffffffffffff, SBI_DOMAIN_MEMREGION_MMIO | SBI_DOMAIN_MEMREGION_MMODE },

}; 

/*
 * Platform early initialization.
 */
static int platform_early_init(bool cold_boot)
{
	int ret;

	if (cold_boot)
	{
		// Map generic hardware events to programmable counters 3-31
		// Counter map: 0xFFFFFFF8 = counters 3-31 available
		
		// Map HPM_SEL_INST_RT_INSTRET (0x100) to SBI_PMU_HW_INSTRUCTIONS
		ret = sbi_pmu_add_raw_event_counter_map(0x100, 0xFFFF, 0xFFFFFFF8);
		if (ret)
			return ret;
		
		// Map HPM_SEL_L2_REQUEST_CACHEABLE_READ (0x1f6) to SBI_PMU_HW_CACHE_REFERENCES
		ret = sbi_pmu_add_raw_event_counter_map(0x1f6, 0xFFFF, 0xFFFFFFF8);
		if (ret)
			return ret;
		
		// Map HPM_SEL_L2_CACHE_MISS (0x201) to SBI_PMU_HW_CACHE_MISSES
		ret = sbi_pmu_add_raw_event_counter_map(0x201, 0xFFFF, 0xFFFFFFF8);
		if (ret)
			return ret;
		
		// Map HPM_SEL_BRANCHES_COMITTED (0xee) to SBI_PMU_HW_BRANCH_INSTRUCTIONS
		ret = sbi_pmu_add_raw_event_counter_map(0xee, 0xFFFF, 0xFFFFFFF8);
		if (ret)
			return ret;
		
		// Map HPM_SEL_MISPREDICTED_BRANCHES_COMITTED (0xef) to SBI_PMU_HW_BRANCH_MISSES
		ret = sbi_pmu_add_raw_event_counter_map(0xef, 0xFFFF, 0xFFFFFFF8);
		if (ret)
			return ret;

		for (unsigned int i = 0; i < array_size(platform_memory_regions); i++) {
			ret = sbi_domain_root_add_memrange(platform_memory_regions[i].base,
							platform_memory_regions[i].size,
							platform_memory_regions[i].align,
							platform_memory_regions[i].flags);
			if (ret) {
				sbi_printf("%s: Could not register memory range: base=0x%lx size=0x%lx align=0x%lx, flags=0x%lx\n",
					__func__,
					platform_memory_regions[i].base,
					platform_memory_regions[i].size,
					platform_memory_regions[i].align,
					platform_memory_regions[i].flags);
				return ret;
			}
		}
	}

	return 0;
}

/*********************************************************************************************/

#if LOAD_UBOOT_FROM_FLASH
static uint32_t platform_qspim_read(uint32_t reg)
{
    return *(volatile uint32_t *)(PLATFORM_QSPIM_BASE + reg);
}

static void platform_qspim_write(uint32_t reg, uint32_t value)
{
    *(volatile uint32_t *)(PLATFORM_QSPIM_BASE + reg) = value;
}

static void platform_qspim_eeprom_init(void)
{
	#if ENABLE_QSPI
		// spi_master_init(&g_spi_master_device, FRF_STANDARD, TMOD_TX_RX);
		// platform_qspim_write(PLATFORM_QSPIM_CTRLR0, 0x005F0300); /* flash_READ | DFS_32_FRAME_32_BITS | QUAD_SPI */
		// platform_qspim_write(PLATFORM_QSPIM_SPI_CTRLR0, (1 | (0x2 << 8) | (8 << 2) | ( 4 << 15) )); /* 1-4-4, 4 dummy cycles, , CMD lenght is 8-bit*/
		// platform_qspim_write(PLATFORM_QSPIM_BAUDR, 2);
		platform_qspim_write(PLATFORM_QSPIM_SSIENR, 0);
		platform_qspim_write(PLATFORM_QSPIM_BAUDR, 18);
	#else
		platform_qspim_write(PLATFORM_QSPIM_CTRLR0, 0x001F0300); /* flash_READ | DFS_32_FRAME_32_BITS */
		platform_qspim_write(PLATFORM_QSPIM_SPI_CTRLR0, 0);
		platform_qspim_write(PLATFORM_QSPIM_BAUDR, 2);
	#endif

    platform_qspim_write(PLATFORM_QSPIM_IMR, 0);
}

static void spi_send_bytes(uint8_t *bytes, size_t count)
{
    platform_qspim_write(PLATFORM_QSPIM_SSIENR, 0);
    platform_qspim_write(PLATFORM_QSPIM_CTRLR0, (SPI_DATA_FRAME_SIZE_8BITS << SPI_DATA_FRAME_SIZE_OFFSET) |
                                (SPI_TRANSFER_MODE_WRITE << SPI_TRANSFER_MODE_OFFSET));
    platform_qspim_write(PLATFORM_QSPIM_SPI_CTRLR0, 0);

    /* Delay sending of commands until we explicitly desire so */
    platform_qspim_write(PLATFORM_QSPIM_SER, 0);
    platform_qspim_write(PLATFORM_QSPIM_SSIENR, 1);
    for (size_t i = 0; i < count; i++) {
        platform_qspim_write(PLATFORM_QSPIM_DRX, bytes[i]);
    }

    /* Configure slave (starts Rx/Tx). */
    platform_qspim_write(PLATFORM_QSPIM_SER, SELECT_SLAVE);

    while (platform_qspim_read(PLATFORM_QSPIM_TXFLR)) {
    }

    uint32_t sr_reg = 1;
    do {
        sr_reg = SPIM_SR_BUSY_BIT & platform_qspim_read(PLATFORM_QSPIM_SR);
    } while (sr_reg);

	platform_qspim_write(PLATFORM_QSPIM_SER, 0);
    platform_qspim_write(PLATFORM_QSPIM_SSIENR, 0);
}

// static void spi_read_bytes(uint8_t *bytes, size_t count, size_t read_bytes)
// {

// }

static int read_qe_bit(void)
{
    uint32_t contents;

    /* Configure transaction. */
    platform_qspim_write(PLATFORM_QSPIM_SSIENR, 0);
    platform_qspim_write(PLATFORM_QSPIM_CTRLR0, (SPI_DATA_FRAME_SIZE_8BITS << SPI_DATA_FRAME_SIZE_OFFSET) |
                                (SPI_TRANSFER_MODE_EEPROM << SPI_TRANSFER_MODE_OFFSET));
    platform_qspim_write(PLATFORM_QSPIM_SPI_CTRLR0, 0);
    /* This is off by one intentionally as SPIM_CTRLR1 stores frames-1 */
    platform_qspim_write(PLATFORM_QSPIM_CTRLR1, 0);

    /* Delay sending of commands until we explicitly desire so */
    platform_qspim_write(PLATFORM_QSPIM_SER, 0);
    platform_qspim_write(PLATFORM_QSPIM_SSIENR, 1);

    /* Configure SPI read status register from address. */
    platform_qspim_write(PLATFORM_QSPIM_DRX, FLASH_COMMAND_READ_STATUS);

    /* Configure slave (starts Rx/Tx). */
    platform_qspim_write(PLATFORM_QSPIM_SER, SELECT_SLAVE);

    /* Read from Rx FIFO. */
    while (!platform_qspim_read(PLATFORM_QSPIM_RXFLR)) {
        /* Wait until we received at least one byte */
    }

    // Get the status register
    contents = platform_qspim_read(PLATFORM_QSPIM_DRX);
	sbi_printf("Status 0x%X \r\n", contents );
	contents = contents & FLASH_STATUS_QE_BIT_MASK;

    /* Stop transaction and flush receive queue */
    platform_qspim_write(PLATFORM_QSPIM_SER, 0);
    platform_qspim_write(PLATFORM_QSPIM_SSIENR, 0);

    return !!contents;
}

// static int set_qe_bit(void)
// {

// }


#if ENABLE_QSPI
static uint32_t platform_qspim_eeprom_quad_read_once(uint32_t address, uint32_t *dst, uint32_t frames)
{
    uint32_t read = 0, pending;

    if (frames > PLATFORM_QSPIM_FIFO_DEPTH)
        frames = PLATFORM_QSPIM_FIFO_DEPTH;

    /* Configure transaction. */
    platform_qspim_write(PLATFORM_QSPIM_SSIENR, 0);
    platform_qspim_write(PLATFORM_QSPIM_CTRLR0, (SPI_FRAME_FORMAT_QUAD << SPI_FRAME_FORMAT_OFFSET) |
                                (SPI_DATA_FRAME_SIZE_32BITS << SPI_DATA_FRAME_SIZE_OFFSET) |
                                (SPI_TRANSFER_MODE_EEPROM << SPI_TRANSFER_MODE_OFFSET));
    platform_qspim_write(PLATFORM_QSPIM_SPI_CTRLR0,
               (SPI_TRANSFER_TYPE_ONE_FOUR_FOUR << SPI_TRANSFER_TYPE_OFFSET) |
                //    (SPI_ADDRESS_LENGTH_ADDRESS_24BITS << SPI_ADDRESS_LENGTH_OFFSET) |
					(SPI_ADDRESS_LENGTH_ADDRESS_32BITS << SPI_ADDRESS_LENGTH_OFFSET) |
                   (SPI_INSTRUCTION_LENGTH_8BIT << SPI_INSTRUCTION_LENGTH_OFFSET) |
                   (SPI_WAIT_DUMMY_CYCLES << SPI_WAIT_DUMMY_CYCLES_OFFSET));
    platform_qspim_write(PLATFORM_QSPIM_CTRLR1, frames - 1);

    /* Delay sending of commands until we explicitly desire so */
    platform_qspim_write(PLATFORM_QSPIM_SER, 0);
    platform_qspim_write(PLATFORM_QSPIM_SSIENR, 1);

    /* Configure SPI standard read from address, "one-four-four" format. */
    platform_qspim_write(PLATFORM_QSPIM_DRX, FLASH_COMMAND_READ_QUAD_IO);
	#if ENABLE_XIP
	platform_qspim_write(PLATFORM_QSPIM_DRX, (address << 8) | 0xF0);
	#else
    platform_qspim_write(PLATFORM_QSPIM_DRX, (address << 8) );
	#endif
    /* Configure slave (starts Rx/Tx). */
    platform_qspim_write(PLATFORM_QSPIM_SER, SELECT_SLAVE);

	// sbi_printf("QSPI Flash data: \r\n");
    while (read < frames) {
        pending = platform_qspim_read(PLATFORM_QSPIM_RXFLR);
        while (pending-- > 0) 
            dst[read++] = platform_qspim_read(PLATFORM_QSPIM_DRX);
			// sbi_printf("0x%X, ", dst[read++] );

	// sbi_printf("\r\n");

    }

    return read;
}

#if ENABLE_XIP
void enable_xip_nor_flash()
{
	uint32_t dst[5] = {0};
	platform_qspim_eeprom_quad_read_once(0, dst, 4);
	sbi_printf("Enable XIP mode 0x%X, 0x%X, 0x%X, 0x%X, 0x%X \r\n", dst[0], dst[1], dst[2], dst[3], dst[4]);

	// platform_qspim_eeprom_quad_read_once(0, dst, 4);
	// sbi_printf("Enable XIP mode 0x%X, 0x%X, 0x%X, 0x%X, 0x%X \r\n", dst[0], dst[1], dst[2], dst[3], dst[4]);
}
#endif

#else
static uint32_t platform_qspim_eeprom_read_once(uint32_t address, uint32_t *dst, uint32_t frames)
{
    uint32_t read = 0, pending;

    if (frames > PLATFORM_QSPIM_FIFO_DEPTH)
        frames = PLATFORM_QSPIM_FIFO_DEPTH;

    /* Configure transaction. */
    platform_qspim_write(PLATFORM_QSPIM_SSIENR, 0);
    platform_qspim_write(PLATFORM_QSPIM_CTRLR1, frames - 1);
    platform_qspim_write(PLATFORM_QSPIM_DMACR, 1);
    platform_qspim_write(PLATFORM_QSPIM_SSIENR, 1);
	
	/* Configure SPI standard read from address. */
	platform_qspim_write(PLATFORM_QSPIM_DRX, (0x03 << 24) | address);

    /* Configure slave (starts Rx/Tx). */
    platform_qspim_write(PLATFORM_QSPIM_SER, 1);
	sbi_printf("Flash data: \r\n");
    /* Read from Rx FIFO. */
    while (read < frames) {
        pending = platform_qspim_read(PLATFORM_QSPIM_RXFLR);
        while (pending-- > 0)
            dst[read++] = platform_qspim_read(PLATFORM_QSPIM_DRX);
			sbi_printf("0x%X, ", dst[read++] );

    }
	sbi_printf("\r\n");
    return read;
}
#endif //#if ENABLE_QSPI


static void platform_qspim_eeprom_read(uint32_t address, uint32_t *dst, uint32_t frames)
{
    uint32_t read = 0;

	sbi_printf("SPI FLASH FW CHUNK WRITE from %08x to %p %lu Bytes \n", address, (void*)dst, frames*sizeof(uint32_t));

	#if ENABLE_QSPI
		read_qe_bit();
		sbi_printf("Set QE bit \r\n");
		uint8_t sequence_wen[] = {0x06};
		uint8_t sequence_rsten[] = {0x01, 0x40, 0x07};
		spi_send_bytes(sequence_wen, sizeof(sequence_wen));
		read_qe_bit();
		spi_send_bytes(sequence_rsten, sizeof(sequence_rsten));
		read_qe_bit();

		#if ENABLE_XIP
		enable_xip_nor_flash();
		volatile uint32_t* addr = (volatile uint32_t*)(SCU_XIP_ADDR + address);
		sbi_printf("XIP \r\n");
		while (read < frames)
		{
			dst[read] = addr[read];
			// sbi_printf("[%d]=0x%X, ", read, dst[read]);
			read++;
		}
		sbi_printf("\r\n");
        // read += platform_qspim_eeprom_quad_read_once(address + read * sizeof(uint32_t), &dst[read], frames - read);

		#else
    	while (read < frames)
        read += platform_qspim_eeprom_quad_read_once(address + read * sizeof(uint32_t), &dst[read], frames - read);
		#endif
	#else
    	while (read < frames)
        read += platform_qspim_eeprom_read_once(address + read * sizeof(uint32_t), &dst[read], frames - read);
	#endif

}

#endif //#if LOAD_UBOOT_FROM_FLASH

#define PLATFORM_flash_FIRMWARE_HEADER_ADDRESS  0x000
#define PLATFORM_flash_FIRMWARE_HEADER_MAGIC 	0x0D016E4B
#define DONE_ADDR_OFFSET 						0x100

#pragma pack(1)
struct platform_flash_firmware_header {
    uint32_t magic;
    uint32_t frames;
	uint64_t start_address;
	uint32_t last_chunk;
};

// #endif //#if LOAD_UBOOT_FROM_FLASH
/*********************************************************************************************/

void sync_timers(void)
{
	volatile uint64_t *timer0 = (volatile uint64_t *)0x6008;
	volatile uint64_t *timer1 = (volatile uint64_t *)0x16008;

	*timer1 = *timer0;
}

static int nxt_hart_stop(void)
{
	sbi_printf("Opensbi: [nxt_hart_stop]\n");
	u32 hartid = current_hartid();
	writel(0x01, (uint32_t *)(BOOTEN_ADDR(hartid)));
	writel(0x01, (uint32_t *)(CORE_RESET_STATUS_ADDR(hartid))); 
	return 0;
}

static int nxt_hart_start(u32 hartid, ulong saddr)
{
	// sbi_printf("[DEBUG] ========== nxt_hart_start CALLED ==========\n");
	// NOTE: Core 1 is already in reset from boot (HSM method)
	// We do NOT manipulate reset registers to avoid resetting Core 0
	
	// Step 1: Set the warmboot address while core is in reset
	writel((u32)(saddr&0xffffffff), (uint32_t *)(MBOOT_PC_L_ADDR(hartid)) );
	writel((u32)(saddr>>32), (uint32_t *)(MBOOT_PC_H_ADDR(hartid)));
	
	// Step 2: Enable boot - core should start at saddr
	writel(0x01UL, (uint32_t *)(BOOTEN_ADDR(hartid)));	return 0;
}

static const struct sbi_hsm_device nxt_hsm = {
	.name		= "nxt_hsm",
	.hart_start	= nxt_hart_start,
	.hart_stop	= nxt_hart_stop,
};

static int nxt_system_reset_check(u32 type, u32 reason)
{
	sbi_printf("OPENSbI: [nxt_system_reset_check] type: 0x%x\n", type);
	switch (type) {
	case SBI_SRST_RESET_TYPE_COLD_REBOOT:
		return 1;
	case SBI_SRST_RESET_TYPE_SHUTDOWN:
	case SBI_SRST_RESET_TYPE_WARM_REBOOT:
	default:
		return 0;
	}
}

static void nxt_system_reset(u32 type, u32 reason)
{
	sbi_printf("Opensbi: [nxt_system_reset] type: 0x%x \n", type);
}

static struct sbi_system_reset_device nxt_rst = {
	.name = "nextsilicon-reset",
	.system_reset_check = nxt_system_reset_check,
	.system_reset = nxt_system_reset
};

static void nxt_hsm_init(void)
{
    sbi_printf("Initializing HSM...\n");
    sbi_hsm_set_device(&nxt_hsm);
	sbi_system_reset_add_device(&nxt_rst);
}


/*
 * Platform final initialization.
 */
static int platform_final_init(bool cold_boot)
{
#if LOAD_UBOOT_FROM_FLASH
	sbi_printf("PLATFORM_FINAL_INIT\n");

	struct platform_flash_firmware_header header = {};

	// sbi_printf("SPI pads enable 0x%X\n", *(volatile uint32_t *)(0x102802010));
	// *(volatile uint32_t *)(0x102802010) = 0x1;
	// sbi_printf("SPI pads enable 0x%X\n", *(volatile uint32_t *)(0x102802010));

	// sbi_printf("SPI spi_m_rst enable 0x%X\n", *(volatile uint32_t *)(0x10282509C));
	// *(volatile uint32_t *)(0x10282508C) = 0x10 | *(volatile uint32_t *)(0x10282508C);
	// sbi_printf("SPI spi_m_rst enable 0x%X\n", *(volatile uint32_t *)(0x10282508C));

	uint32_t* xip_lsb_addr = ((uint32_t*)0x1028020E0);
	uint32_t* spi_en_pads =((uint32_t*)(0x102802010)); 

	sbi_printf("spi_en_pads 0x%X \r\n", *spi_en_pads);
	*spi_en_pads = 1;
	sbi_printf("spi_en_pads 0x%X \r\n", *spi_en_pads);

	sbi_printf("xip_lsb_addr 0x%X \r\n", *xip_lsb_addr);
	*xip_lsb_addr = 0;
	sbi_printf("xip_lsb_addr 0x%X \r\n", *xip_lsb_addr);
	*xip_lsb_addr = 0xF;
	sbi_printf("xip_lsb_addr 0x%X \r\n", *xip_lsb_addr);

	read_qe_bit();

	uint8_t sequence_RSTEN[] = {0x66};
	uint8_t sequence_RST[] = {0x99};
	spi_send_bytes(sequence_RSTEN, sizeof(sequence_RSTEN));
	spi_send_bytes(sequence_RST, sizeof(sequence_RST));

	
	platform_qspim_eeprom_init();
	// #if ENABLE_XIP
	// enable_xip_nor_flash();
	// #endif

	platform_qspim_eeprom_read(PLATFORM_flash_FIRMWARE_HEADER_ADDRESS,
				   (uint32_t*)&header, sizeof(header) / sizeof(uint32_t));

	sbi_printf("SPI FLASH FW CHUNK HEADER: %08x %08x %08x %lx \n", header.magic, header.frames, header.last_chunk, header.start_address);

	if (header.magic != PLATFORM_flash_FIRMWARE_HEADER_MAGIC) {
		sbi_printf("%s: ERR: Invalid platform flash firmware header magic [0x%08X]\n",
			   __func__, header.magic);
		sbi_hart_hang();
	}

	volatile uint32_t *start_addr_ptr = (volatile uint32_t *)header.start_address;
	volatile uint32_t *done_addr_ptr = (volatile uint32_t *)(header.start_address-DONE_ADDR_OFFSET);

	*done_addr_ptr  = 0;

	platform_qspim_eeprom_read(PLATFORM_flash_FIRMWARE_HEADER_ADDRESS + sizeof(header),
				(uint32_t*)start_addr_ptr, header.frames);

	sbi_printf("TOTAL SPI FLASH FW CHUNK WRITE FINISHED %d BYTES \n", header.frames*4*30);

	*done_addr_ptr = 1;
#endif

	if (cold_boot)
		sbi_printf("PLATFORM_FINAL_INIT....\n");

	csr_write(CSR_MCOUNTEREN, 0xFFFFFFFF); // enable access to CYCLE and Counters for Perf
	nxt_hsm_init();

	if (cold_boot)
	{
		#if CONFIG_NS_APLIC
		enable_aplic();
		#endif
	} 
	else
	{
		sync_timers();
	}

	// uint32_t* soc_fab_config = ((uint32_t*)0x102825180);
	// sbi_printf("SoC FAB... %08x\n", *soc_fab_config);


	// volatile uint32_t* axi_cache_config = ((uint32_t*)0x103008200);
	// *axi_cache_config = 0x3f;
	// sbi_printf("AXI CACHE FOR PCIe.... %08x\n", *axi_cache_config);


	return 0;
}

/*
 * Initialize the platform console.
 */
static int platform_console_init(void)
{
	/* Only HART 0 initializes the console */
	if (current_hartid() != 0)
		return 0;
		
	return uart8250_init(PLATFORM_UART1_BASE,
			     PLATFORM_UART_FREQ,
			     PLATFORM_UART_BAUD,
			     PLATFORM_UART_REG_SHIFT,
			     PLATFORM_UART_REG_WIDTH, 0);
}

/*
 * Initialize the platform interrupt controller for current HART.
 */
static int platform_irqchip_init(bool cold_boot)
{
	unsigned long mideleg_val;
	
	if (cold_boot) {
		/*
		 * For IMSIC/AIA, we need to delegate external interrupts to S-mode.
		 * M-mode handles IPIs (EIID 1) directly, but all other EIIDs (9+)
		 * should be handled by S-mode.
		 * 
		 * Set mideleg bit 9 (MEI - Machine External Interrupt) to delegate
		 * external interrupts to S-mode.
		 */
		mideleg_val = csr_read(CSR_MIDELEG);
		mideleg_val |= (1UL << 9);  /* Delegate MEI (bit 9) to S-mode */
		csr_write(CSR_MIDELEG, mideleg_val);
		
		sbi_printf("OpenSBI: Delegated external interrupts to S-mode (mideleg=0x%lx)\n", 
			   mideleg_val);
	}
	
	return 0;
}

/*
 * Send IPI to target HART using IMSIC MSI write to SETEIPNUM_LE
 * Method: Direct IMSIC write (fastest method)
 */
static void nxt_ipi_send(u32 target_hart)
{
	u64 imsic_addr;
	u32 ipi_id = IMSIC_IPI_ID;
	
	sbi_printf("[DEBUG] ========== nxt_ipi_send CALLED ==========\n");
	sbi_printf("[DEBUG] target_hart=%u, ipi_id=%u\n", target_hart, ipi_id);
	
	if (target_hart >= PLATFORM_HART_COUNT) {
		sbi_printf("OpenSBI: [IPI] Invalid target hart %u\n", target_hart);
		return;
	}
	
	/* Calculate IMSIC SETEIPNUM_LE address for target hart */
	imsic_addr = IMSIC_ADDR(target_hart) + IMSIC_SETEIPNUM_LE;
	sbi_printf("[DEBUG] Writing to IMSIC address: 0x%lx\n", imsic_addr);
	
	/* 
	 * Write IPI ID to IMSIC SETEIPNUM_LE register
	 * This directly sets the interrupt pending bit for the specified ID
	 */
	writel(ipi_id, (void *)imsic_addr);
	
	sbi_printf("OpenSBI: [IPI] Sent IPI ID %u to hart %u at 0x%lx\n", 
		   ipi_id, target_hart, imsic_addr);
	sbi_printf("[DEBUG] ========== nxt_ipi_send COMPLETE ==========\n");
}

/*
 * Clear IPI for current HART by writing to CLREIPNUM_LE
 */
static void nxt_ipi_clear(u32 target_hart)
{
	u32 hart_id = current_hartid();
	u64 imsic_addr;
	u32 ipi_id = IMSIC_IPI_ID;

	/* Calculate IMSIC CLREIPNUM_LE address for current hart */
	imsic_addr = IMSIC_ADDR(hart_id) + IMSIC_CLREIPNUM_LE;
	
	/* Write IPI ID to CLREIPNUM_LE to clear the pending interrupt */
	writel(ipi_id, (void *)imsic_addr);

	sbi_printf("OpenSBI: [IPI] Cleared IPI ID %u on hart %u\n", ipi_id, hart_id);
}

static const struct sbi_ipi_device nxt_ipi = {
	.name = "nextcore-imsic-ipi",
	.ipi_send = nxt_ipi_send,
	.ipi_clear = nxt_ipi_clear,
};

/*
 * Initialize IPI for current HART.
 */
static int platform_ipi_init(bool cold_boot)
{
	if (cold_boot) {
		/* Register IPI device on coldboot */
		sbi_ipi_set_device(&nxt_ipi);
		sbi_printf("OpenSBI: [IPI] Registered IMSIC IPI device\n");
	}
	
	/* Enable IPI interrupt (identity 1) in EIE0 */
	csr_write(CSR_MISELECT, IMSIC_EIE0);
	csr_write(CSR_MIREG, (1UL << IMSIC_IPI_ID));
	
	sbi_printf("OpenSBI: [IPI] Hart %u enabled IPI interrupt\n", current_hartid());
	
	return 0;
}

static u64 platform_mtimer_value(void)
{
	return csr_read(PLATFORM_CSR_MTIME);
}

void platform_mtimer_event_start(u64 next_event)
{
	csr_write(PLATFORM_CSR_MTIMECMP, next_event);
}

void platform_mtimer_event_stop(void)
{
	csr_write(PLATFORM_CSR_MTIMECMP, (u64)-1);
}

static struct sbi_timer_device platform_mtimer = {
	.name = "MTIMER",
	.timer_freq = PLATFORM_MTIMER_FREQ,
	.timer_value = platform_mtimer_value,
	.timer_event_start = platform_mtimer_event_start,
	.timer_event_stop = platform_mtimer_event_stop
};

/*
 * Initialize platform timer for current HART.
 */
static int platform_timer_init(bool cold_boot)
{
	sbi_timer_set_device(&platform_mtimer);
	return 0;
}

/*
 * Platform descriptor.
 */
const struct sbi_platform_operations platform_ops = {
	.early_init		= platform_early_init,
	.final_init		= platform_final_init,
	.console_init		= platform_console_init,
	.irqchip_init		= platform_irqchip_init,
	.ipi_init		= platform_ipi_init,
	.timer_init		= platform_timer_init,
};
const struct sbi_platform platform = {
	.opensbi_version	= OPENSBI_VERSION,
	.platform_version	= SBI_PLATFORM_VERSION(0x0U, 0x01U),
	.name			= "NextSilicon NextCORE V2 Silicon",
	.features		= SBI_PLATFORM_DEFAULT_FEATURES,
	.hart_count		= PLATFORM_HART_COUNT,
	.hart_stack_size	= SBI_PLATFORM_DEFAULT_HART_STACK_SIZE,
	.platform_ops_addr	= (unsigned long)&platform_ops
};