#
# Copyright (C) 2023 The Android Open Source Project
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

$(call inherit-product, device/generic/goldfish/64bitonly/product/sdk_phone64_x86_64.mk)

# Overrides

# Override product info
PRODUCT_NAME := sdk_phone64_x86_64_pgagnostic
PRODUCT_MODEL := Android Page-Agnostic SDK built for x86_64

# Enable large page size support
PRODUCT_MAX_PAGE_SIZE_SUPPORTED := 65536
PRODUCT_NO_BIONIC_PAGE_SIZE_MACRO := true

# Use 16K page size kernel
TARGET_KERNEL_USE := 6.1
TARGET_KERNEL_ARCH := x86_64
KERNEL_ARTIFACTS_PATH := kernel/prebuilts/$(TARGET_KERNEL_USE)/$(TARGET_KERNEL_ARCH)/16k
VIRTUAL_DEVICE_KERNEL_MODULES_PATH := \
    kernel/prebuilts/common-modules/virtual-device/$(TARGET_KERNEL_USE)/$(subst _,-,$(TARGET_KERNEL_ARCH))/16k
