#
# Copyright 2024 Arm Ltd. All rights reserved.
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

ifneq ($(filter fvp%, $(TARGET_DEVICE)),)

SGDISK := $(HOST_OUT_EXECUTABLES)/sgdisk
SIMG2IMG := $(HOST_OUT_EXECUTABLES)/simg2img
MK_COMBINED_IMG := $(HOST_OUT_EXECUTABLES)/mk_combined_img

FVP_IMG_CONFIG := device/generic/goldfish/fvpbase/fvp-img-config.txt
INSTALLED_FULLIMAGE_TARGET := $(PRODUCT_OUT)/full.img
INSTALLED_VBMETAIMAGE_TARGET := $(PRODUCT_OUT)/vbmeta.img
INSTALLED_SUPERIMAGE_TARGET := $(PRODUCT_OUT)/super.img

SECTOR_SIZE := 512
VBMETA_OFFSET_SECTOR := 2048
SUPER_OFFSET_SECTOR := 4096

$(INSTALLED_FULLIMAGE_TARGET) : $(INSTALLED_VBMETAIMAGE_TARGET) $(INSTALLED_SUPERIMAGE_TARGET) $(FVP_IMG_CONFIG)
ifeq (,$(wildcard $(INSTALLED_FULLIMAGE_TARGET)))
	# full.img does not exist - invoke mk_combined_img to generate one.
	SGDISK=$(SGDISK) SIMG2IMG=$(SIMG2IMG) $(MK_COMBINED_IMG) -i $(FVP_IMG_CONFIG) -o $(INSTALLED_FULLIMAGE_TARGET)
else
	# full.img exists - overwrite vbmeta and super partitions, leaving GPT table and userdata partition untouched.
	@echo "Updating full.img while keeping existing userdata"
	dd if=$(INSTALLED_VBMETAIMAGE_TARGET) of=$(INSTALLED_FULLIMAGE_TARGET) conv=notrunc bs=$(SECTOR_SIZE) seek=$(VBMETA_OFFSET_SECTOR)
	dd if=$(INSTALLED_SUPERIMAGE_TARGET) of=$(INSTALLED_FULLIMAGE_TARGET) conv=notrunc bs=$(SECTOR_SIZE) seek=$(SUPER_OFFSET_SECTOR)
endif

droidcore : $(INSTALLED_FULLIMAGE_TARGET)

endif
