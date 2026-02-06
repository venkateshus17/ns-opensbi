platform-objs-y += platform.o
platform-objs-y += ns_aplic.o


PLATFORM_RISCV_XLEN = 64
PLATFORM_RISCV_ABI = lp64d
PLATFORM_RISCV_ISA = rv64imafdc_zicntr_zicsr_zifencei_zihpm_zba_zbb_zbs_smaia_ssaia_sstc_zicond
PLATFORM_RISCV_CODE_MODEL = medany
 
FW_TEXT_START=0x030000000000
FW_PIC=n
FW_JUMP=y
FW_JUMP_ADDR=0x030000200000

# GENFLAGS += -DSKIP_ATOMICS

ifeq ($(JUMP_IMAGE), 1)
FW_TEXT_START=0x030000000000
FW_PIC=n
FW_JUMP=y
FW_JUMP_ADDR=0x030000200000
else
# Firmware with payload configuration.
# Optional parameters are commented out. Uncomment and define these parameters
# as needed.
#
FW_PIC=n
FW_PAYLOAD=y
# This needs to be 4MB aligned for 32-bit support
# This needs to be 2MB aligned for 64-bit support
ifeq ($(PLATFORM_RISCV_XLEN), 32)
FW_PAYLOAD_OFFSET=0x400000
else 
FW_PAYLOAD_OFFSET=0x200000
endif
FW_PAYLOAD_ALIGN=0x40000
endif

 
