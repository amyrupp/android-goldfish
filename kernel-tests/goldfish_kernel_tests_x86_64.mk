PRODUCT_NAME := goldfish_kernel_tests_x86_64
PRODUCT_DEVICE := generic_x86_64
PRODUCT_BRAND := Android
PRODUCT_MODEL := Kernel tests for goldfish kernel

BUILD_EMULATOR := false

TARGET_NO_BOOTLOADER := true
TARGET_NO_KERNEL := true
TARGET_CPU_ABI := x86_64
TARGET_ARCH := x86_64
TARGET_ARCH_VARIANT := x86_64
TARGET_SUPPORTS_64_BIT_APPS := true
TARGET_USERIMAGES_USE_EXT4 := true
TARGET_USERIMAGES_SPARSE_EXT_DISABLED := true

BOARD_SYSTEMIMAGE_PARTITION_SIZE := 2147483648
BOARD_USERDATAIMAGE_PARTITION_SIZE := 576716800
BOARD_CACHEIMAGE_PARTITION_SIZE := 69206016
BOARD_CACHEIMAGE_FILE_SYSTEM_TYPE := ext4
BOARD_FLASH_BLOCK_SIZE := 512
BOARD_HAVE_BLUETOOTH := false

#PRODUCT_PACKAGES += \
#    ashmemd \
#    libashmemd_client \

# Host modules
#PRODUCT_PACKAGES += \
#    adb \
#

# Device modules
PRODUCT_PACKAGES += \
    libc \
    linker \
    linker64 \
    init \

#    init.environ.rc \
#    init.rc \

#    adbd \
#    libcutils \
#    qemu-props \
#    sh \
#    libbinder \
#    bootanimation \
#    debuggerd \
#    debuggerd64 \
#    dumpstate \
#    dumpsys \
#    e2fsck \
#    gzip \
#    healthd \
#    libctest \
#    libdl \
#    libhardware \
#    libhardware_legacy \
#    liblog \
#    libm \
#    libstdc++ \
#    libsysutils \
#    libutils \
#    logcat \
#    logd \
#    logwrapper \
#    mkshrc \
#    reboot \
#    service \
#    servicemanager \
#    hwservicemanager \
#    vndservice \
#    vndservicemanager \
#    toolbox \
#    toybox \
#    vold

# SELinux packages are added as dependencies of the selinux_policy
# phony package.
PRODUCT_PACKAGES += \
#    selinux_policy \

# SELinux packages
PRODUCT_PACKAGES += \
#    sepolicy \
#    file_contexts \
#    seapp_contexts \
#    property_contexts \
#    mac_permissions.xml \

PRODUCT_FULL_TREBLE_OVERRIDE := true

SRC1_ROOT_DIR := device/generic/goldfish/kernel-tests

PRODUCT_COPY_FILES += \
    $(SRC1_ROOT_DIR)/manifest.xml:$(TARGET_COPY_OUT_VENDOR)/manifest.xml \
    $(SRC1_ROOT_DIR)/init.ranchu-core.sh:$(TARGET_COPY_OUT_VENDOR)/bin/init.ranchu-core.sh \
    $(SRC1_ROOT_DIR)/init.ranchu.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/hw/init.ranchu.rc \
    $(SRC1_ROOT_DIR)/fstab.ranchu:$(TARGET_COPY_OUT_VENDOR)/etc/fstab.ranchu \
    $(SRC1_ROOT_DIR)/config.ini:config.ini \

#PRODUCT_COPY_FILES += \
#    system/core/rootdir/init.usb.rc:root/init.usb.rc \
#    system/core/rootdir/init.usb.configfs.rc:root/init.usb.configfs.rc \
#    system/core/rootdir/ueventd.rc:root/ueventd.rc \
#    system/core/rootdir/etc/hosts:system/etc/hosts \

#PRODUCT_COPY_FILES += \
#    device/generic/qemu/fstab.ranchu:root/fstab.ranchu \
#    device/generic/qemu/init.ranchu.rc:root/init.ranchu.rc \
#    device/generic/qemu/ueventd.ranchu.rc:root/ueventd.ranchu.rc \

#PRODUCT_COPY_FILES += \
#    device/generic/goldfish/data/etc/config.ini:config.ini \
#    device/generic/qemu/advancedFeatures.ini:advancedFeatures.ini \

#PRODUCT_COPY_FILES += \
#    system/core/rootdir/init.zygote32.rc:root/init.zygote32.rc

#$(call inherit-product, $(SRC_TARGET_DIR)/product/core_tiny.mk)
#ifeq ($(TARGET_CORE_JARS),)
#$(error TARGET_CORE_JARS is empty; cannot initialize PRODUCT_BOOT_JARS variable)
#endif

# The order matters
#PRODUCT_BOOT_JARS := \
#    $(TARGET_CORE_JARS) \

# The set of packages we want to force 'speed' compilation on.
PRODUCT_DEXPREOPT_SPEED_APPS := \

PRODUCT_DEFAULT_PROPERTY_OVERRIDES += \
    ro.zygote=zygote32

PRODUCT_PROPERTY_OVERRIDES += \
    ro.carrier=unknown

#$(call inherit-product, $(SRC_TARGET_DIR)/product/runtime_libart.mk)
