#
# Copyright 2019 The Android Open-Source Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#

ifneq ($(filter generic_% generic, $(TARGET_DEVICE)),)
#ifneq ($(filter generic_x86 generic_x86_64 generic generic_arm64 generic_x86_arm, $(TARGET_DEVICE)),)
LOCAL_PATH:= $(call my-dir)

include $(CLEAR_VARS)
EMULATOR_PACKAGE_FILES += \
        $(emulator_img_source_prop) \
        $(PRODUCT_OUT)/system/build.prop \
        $(PRODUCT_OUT)/system-qemu-config.txt \
        $(INSTALLED_RAMDISK_TARGET) \

EMULATOR_PACKAGE_SOURCE := $(PRODUCT_OUT)/emulator

ifeq ($(TARGET_BUILD_VARIANT),user)
	EMULATOR_PACKAGE_FILES += device/generic/goldfish/data/etc/user/advancedFeatures.ini
else
	EMULATOR_PACKAGE_FILES += device/generic/goldfish/data/etc/advancedFeatures.ini
endif

EMULATOR_PACKAGE_FILES += device/generic/goldfish/data/etc/config.ini
EMULATOR_PACKAGE_FILES += device/generic/goldfish/data/etc/encryptionkey.img
EMULATOR_PACKAGE_FILES += device/generic/goldfish/data/etc/userdata.img

name := emu-extra-linux-system-images-$(FILE_NAME_TAG)


EMULATOR_PACKAGE_TARGET := $(PRODUCT_OUT)/$(name).zip
ifeq ($(TARGET_ARCH), x86)
EMULATOR_KERNEL_ARCH := x86_64
EMULATOR_KERNEL_DIST_NAME := kernel-ranchu-64
else
EMULATOR_KERNEL_ARCH := $(TARGET_ARCH)
EMULATOR_KERNEL_DIST_NAME := kernel-ranchu
endif

ifneq ($(filter $(TARGET_ARCH), x86 x86_64),)
EMULATOR_KERNEL_VERSION := 4.14
else
EMULATOR_KERNEL_VERSION := 3.18
endif

EMULATOR_KERNEL_FILE := prebuilts/qemu-kernel/$(EMULATOR_KERNEL_ARCH)/$(EMULATOR_KERNEL_VERSION)/kernel-qemu2

zip_name := $(TARGET_PRODUCT)-target_files-$(FILE_NAME_TAG)
intermediates := $(call intermediates-dir-for,PACKAGING,target_files)
zip_root := $(intermediates)/$(zip_name)

$(EMULATOR_PACKAGE_TARGET): $(EMULATOR_PACKAGE_FILES) $(FINAL_INSTALLED_QEMU_SYSTEMIMAGE) $(FINAL_INSTALLED_QEMU_VENDORIMAGE) $(EMULATOR_KERNEL_FILE)
	@echo "Package: $@"
	$(hide) mkdir -p $(EMULATOR_PACKAGE_SOURCE)/$(TARGET_ARCH)/prebuilts/qemu-kernel/$(TARGET_ARCH)
	$(hide) touch $(EMULATOR_PACKAGE_SOURCE)/$(TARGET_ARCH)/prebuilts/qemu-kernel/$(TARGET_ARCH)/kernel-qemu
	$(hide) $(foreach f,$(EMULATOR_PACKAGE_FILES), $(ACP) $(f) $(EMULATOR_PACKAGE_SOURCE)/$(TARGET_ARCH)/$(notdir $(f));)
	$(hide) ($(ACP) $(EMULATOR_KERNEL_FILE) $(EMULATOR_PACKAGE_SOURCE)/$(TARGET_ARCH)/${EMULATOR_KERNEL_DIST_NAME})
	$(hide) $(ACP) -r $(PRODUCT_OUT)/data $(EMULATOR_PACKAGE_SOURCE)/$(TARGET_ARCH)
	$(hide) mkdir -p $(EMULATOR_PACKAGE_SOURCE)/$(TARGET_ARCH)/system
	$(hide) ($(ACP) $(PRODUCT_OUT)/system/build.prop $(EMULATOR_PACKAGE_SOURCE)/$(TARGET_ARCH)/system)
	$(hide) ($(AVBTOOL) make_vbmeta_image --flag 2 --padding_size 4096 --output $(EMULATOR_PACKAGE_SOURCE)/$(TARGET_ARCH)/vbmeta-disabled.img)
	$(hide) (pushd $(EMULATOR_PACKAGE_SOURCE) && zip -r $(name).zip $(TARGET_ARCH) && popd && mv -f $(EMULATOR_PACKAGE_SOURCE)/$(name).zip $@)

.PHONY: emu_extra_imgs
emu_extra_imgs: $(EMULATOR_PACKAGE_TARGET)

include $(call all-makefiles-under,$(LOCAL_PATH))
endif
