TARGET_KERNEL_USE ?= 5.15

KERNEL_MODULE_PATHS := \
    kernel/prebuilts/$(TARGET_KERNEL_USE)/arm64 \
    kernel/prebuilts/common-modules/virtual-device/$(TARGET_KERNEL_USE)/arm64

BOARD_VENDOR_RAMDISK_KERNEL_MODULES += \
    $(foreach _dir,$(KERNEL_MODULE_PATHS),$(wildcard $(_dir)/*.ko))

EMULATOR_KERNEL_FILE := kernel/prebuilts/$(TARGET_KERNEL_USE)/arm64/kernel-$(TARGET_KERNEL_USE)-gz
