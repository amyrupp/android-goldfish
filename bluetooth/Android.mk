# Copyright (C) 2013 The Android Open Source Project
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

LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

LOCAL_VENDOR_MODULE := true
LOCAL_MODULE := libbt-vendor
LOCAL_MODULE_RELATIVE_PATH :=
LOCAL_CFLAGS += -DHAS_BDROID_BUILDCFG -g
LOCAL_CPP_EXTENSION := .cc
LOCAL_C_INCLUDES += \
                    external/bluetooth/bluedroid/hci/include \
                    system/bt/hci/include \
                    system/core/base/include/ \
                    system/core/liblog/include/ \
                    system/core/libusbhost/include \

LOCAL_SHARED_LIBRARIES += \
                          libusbhost \
                          liblog

LOCAL_SRC_FILES := \
                 usb_fwd.cc \
                 usb_device.cc \
                 goldfish_bt_vendor.cc \



include $(BUILD_SHARED_LIBRARY)
