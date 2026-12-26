ARM_PREFIX ?= arm-none-eabi-
CMSIS_DEVICE ?= cmsis-device-f1/Include
CMSIS_CORE ?= CMSIS_5/CMSIS/Core/Include
BUILD_DIR ?= build

MEMORY_MAP := stm32f103c8.ld
ELF := $(BUILD_DIR)/powersync-a4.1.elf
OBJECTS := $(addprefix $(BUILD_DIR)/,startup.o main.o gprmc.o)
ARCH := -mcpu=cortex-m3 -mthumb
CPPFLAGS += -DSTM32F103xB -DHSE_VALUE=16000000U -I$(CMSIS_DEVICE) -I$(CMSIS_CORE)
CFLAGS += $(ARCH) -std=c11 -Os -g3 -ffreestanding -ffunction-sections -fdata-sections -Wall -Wextra -Werror -MMD -MP

.PHONY: all
all: $(ELF) $(ELF:.elf=.hex) $(ELF:.elf=.bin)

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	$(ARM_PREFIX)gcc $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/startup.o: startup.s | $(BUILD_DIR)
	$(ARM_PREFIX)gcc $(ARCH) -c $< -o $@

$(ELF): $(OBJECTS) $(MEMORY_MAP)
	$(ARM_PREFIX)gcc $(ARCH) -nostdlib -Wl,--gc-sections,-Map,$(@:.elf=.map) -T$(MEMORY_MAP) $(OBJECTS) -lgcc -o $@
	$(ARM_PREFIX)size $@

%.hex: %.elf
	$(ARM_PREFIX)objcopy -O ihex $< $@

%.bin: %.elf
	$(ARM_PREFIX)objcopy -O binary $< $@

-include $(OBJECTS:.o=.d)
